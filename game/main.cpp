/*
    SameGame for Flipper Zero
    Application shell: viewport, input, timing
*/

#include <furi.h>
#include <furi_hal_speaker.h>
#include <gui/gui.h>
#include <input/input.h>

#include <string.h>

#include "MyArduboy.h"
#include "common.h"
#include "samegame.h"

#define FRAME_RATE_HZ     60
#define BACK_EXIT_HOLD_MS 800

typedef struct {
    FuriMutex* mutex;
    FuriMessageQueue* input_queue;
    ViewPort* view_port;
    Gui* gui;

    uint8_t held;
    uint8_t press_latch;
    bool back_down;
    bool back_as_a;
    uint32_t back_tick;
    bool exit_requested;
} SamegameApp;

static void draw_callback(Canvas* canvas, void* context) {
    SamegameApp* app = (SamegameApp*)context;

    uint8_t* target = canvas_get_buffer(canvas);
    size_t size = canvas_get_buffer_size(canvas);
    if(size > BUFFER_SIZE) size = BUFFER_SIZE;

    furi_mutex_acquire(app->mutex, FuriWaitForever);

    const uint8_t* source = arduboy.getBuffer();
    const uint8_t mask = arduboy.invertMask();
    const uint8_t start = arduboy.displayStartLine();

    if(start == 0) {
        for(size_t i = 0; i < size; i++) {
            target[i] = (uint8_t)(source[i] ^ mask);
        }
    } else {
        const uint8_t page = (uint8_t)(start >> 3);
        const uint8_t shift = (uint8_t)(start & 7);
        for(uint8_t p = 0; p < HEIGHT / 8; p++) {
            for(uint8_t x = 0; x < WIDTH; x++) {
                const uint8_t lo = source[((p + page) & 7) * WIDTH + x];
                const uint8_t hi = source[((p + page + 1) & 7) * WIDTH + x];
                const uint8_t v = (uint8_t)((lo >> shift) | (uint8_t)(hi << (8 - shift)));
                target[p * WIDTH + x] = (uint8_t)(v ^ mask);
            }
        }
    }

    furi_mutex_release(app->mutex);
}

static void input_callback(InputEvent* event, void* context) {
    SamegameApp* app = (SamegameApp*)context;
    furi_message_queue_put(app->input_queue, event, 0);
}

static uint8_t button_from_key(InputKey key) {
    switch(key) {
    case InputKeyUp:
        return UP_BUTTON;
    case InputKeyDown:
        return DOWN_BUTTON;
    case InputKeyLeft:
        return LEFT_BUTTON;
    case InputKeyRight:
        return RIGHT_BUTTON;
    case InputKeyOk:
        return B_BUTTON;
    case InputKeyBack:
        return A_BUTTON;
    default:
        return 0;
    }
}

static void back_becomes_a(SamegameApp* app) {
    if(app->back_as_a) return;
    app->back_as_a = true;
    app->held |= A_BUTTON;
    app->press_latch |= A_BUTTON;
}

static void input_apply(SamegameApp* app, const InputEvent* event) {
    if(event->key == InputKeyBack) {
        if(event->type == InputTypePress) {
            app->back_down = true;
            app->back_as_a = false;
            app->back_tick = furi_get_tick();
            if(app->held != 0) back_becomes_a(app);
        } else if(event->type == InputTypeRelease) {
            if(app->back_down && !app->back_as_a) app->press_latch |= A_BUTTON;
            app->held &= (uint8_t)~A_BUTTON;
            app->back_down = false;
            app->back_as_a = false;
        }
        return;
    }

    const uint8_t bit = button_from_key(event->key);
    if(!bit) return;

    if(event->type == InputTypePress) {
        app->held |= bit;
        app->press_latch |= bit;
        if(app->back_down) back_becomes_a(app);
    } else if(event->type == InputTypeRepeat) {
        app->held |= bit;
    } else if(event->type == InputTypeRelease) {
        app->held &= (uint8_t)~bit;
    }
}

static void back_gesture_check(SamegameApp* app) {
    if(!app->back_down || app->back_as_a) return;

    const uint32_t hold = furi_get_tick() - app->back_tick;
    if(hold >= furi_kernel_get_tick_frequency() * BACK_EXIT_HOLD_MS / 1000) {
        app->exit_requested = true;
    }
}

static void frame_advance(SamegameApp* app) {
    furi_mutex_acquire(app->mutex, FuriWaitForever);

    const uint8_t buttons = (uint8_t)(app->held | app->press_latch);
    app->press_latch = 0;
    samegame_update(buttons);

    furi_mutex_release(app->mutex);
}

extern "C" int32_t samegame_app(void* p) {
    UNUSED(p);

    SamegameApp* app = (SamegameApp*)malloc(sizeof(SamegameApp));
    memset(app, 0, sizeof(SamegameApp));

    app->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    app->input_queue = furi_message_queue_alloc(16, sizeof(InputEvent));

    samegame_start();

    app->view_port = view_port_alloc();
    view_port_draw_callback_set(app->view_port, draw_callback, app);
    view_port_input_callback_set(app->view_port, input_callback, app);

    app->gui = (Gui*)furi_record_open(RECORD_GUI);
    gui_add_view_port(app->gui, app->view_port, GuiLayerFullscreen);

    const uint32_t period = furi_kernel_get_tick_frequency() / FRAME_RATE_HZ;
    uint32_t next_frame = furi_get_tick() + period;

    while(!app->exit_requested) {
        const uint32_t tune_wait = arduboy.updateTunes();

        int32_t remaining = (int32_t)(next_frame - furi_get_tick());
        if(remaining < 0) remaining = 0;

        uint32_t wait = (uint32_t)remaining;
        if(tune_wait < wait) wait = tune_wait;

        InputEvent event;
        if(wait > 0 && furi_message_queue_get(app->input_queue, &event, wait) == FuriStatusOk) {
            input_apply(app, &event);
            back_gesture_check(app);
            continue;
        }

        back_gesture_check(app);
        if(app->exit_requested) break;

        if((int32_t)(furi_get_tick() - next_frame) < 0) continue;

        next_frame += period;
        if((int32_t)(furi_get_tick() - next_frame) > (int32_t)period) {
            next_frame = furi_get_tick() + period;
        }

        frame_advance(app);
        view_port_update(app->view_port);
    }

    gui_remove_view_port(app->gui, app->view_port);
    furi_record_close(RECORD_GUI);
    view_port_free(app->view_port);

    arduboy.stopScore2();
    if(furi_hal_speaker_is_mine()) furi_hal_speaker_release();

    furi_message_queue_free(app->input_queue);
    furi_mutex_free(app->mutex);

    free(app);

    return 0;
}
