/*
    SameGame for Flipper Zero
    Platform layer: framebuffer, text, buttons, tunes and record storage
*/

#include <furi.h>
#include <furi_hal_rtc.h>
#include <furi_hal_speaker.h>
#include <storage/storage.h>
#include <string.h>

#include "MyArduboy.h"

#define SAVE_PATH   APP_DATA_PATH("samegame.save")
#define TUNE_VOLUME 1.0f

#define TUNE_OP_STOPNOTE 0x80
#define TUNE_OP_PLAYNOTE 0x90
#define TUNE_OP_RESTART  0xE0
#define TUNE_OP_STOP     0xF0

static const uint32_t imgFont[] = {
    0x00000000, 0x00017000, 0x000C00C0, 0x0A7CA7CA, 0x0855F542, 0x19484253, 0x1251F55E, 0x00003000,
    0x00452700, 0x001C9440, 0x0519F314, 0x0411F104, 0x00000420, 0x04104104, 0x00000400, 0x01084210,
    0x0F45145E, 0x0001F040, 0x13555559, 0x0D5D5551, 0x087C928C, 0x0D555557, 0x0D55555E, 0x010C5251,
    0x0F55555E, 0x0F555556, 0x0000A000, 0x0000A400, 0x0028C200, 0x0028A280, 0x00086280, 0x000D5040,
    0x0018E300, 0x1F24929C, 0x0D5D555F, 0x1145149C, 0x0725145F, 0x1155555F, 0x0114515F, 0x1D55545E,
    0x1F10411F, 0x0045F440, 0x07210410, 0x1D18411F, 0x1041041F, 0x1F04F05E, 0x1F04109C, 0x0F45545E,
    0x0314925F, 0x1F45D45E, 0x1B34925F, 0x0D555556, 0x0105F041, 0x0721041F, 0x0108421F, 0x0F41E41F,
    0x1D184317, 0x0109C107, 0x114D5651, 0x0045F000, 0x0001F000, 0x0001F440, 0x000C1080, 0x10410410,
};

static const uint16_t noteFrequencies[128] = {
    8,    9,    9,    10,   10,    11,    12,    12,    13,   14,   15,   15,   16,   17,   18,
    19,   21,   22,   23,   24,    26,    28,    29,    31,   33,   35,   37,   39,   41,   44,
    46,   49,   52,   55,   58,    62,    65,    69,    73,   78,   82,   87,   92,   98,   104,
    110,  117,  123,  131,  139,   147,   156,   165,   175,  185,  196,  208,  220,  233,  247,
    262,  277,  294,  311,  330,   349,   370,   392,   415,  440,  466,  494,  523,  554,  587,
    622,  659,  698,  740,  784,   831,   880,   932,   988,  1047, 1109, 1175, 1245, 1319, 1397,
    1480, 1568, 1661, 1760, 1865,  1976,  2093,  2217,  2349, 2489, 2637, 2794, 2960, 3136, 3322,
    3520, 3729, 3951, 4186, 4435,  4699,  4978,  5274,  5588, 5920, 6272, 6645, 7040, 7459, 7902,
    8372, 8870, 9397, 9956, 10548, 11175, 11840, 12544,
};

static bool audioEnabled = false;
static bool speakerOwned = false;
static bool toneActive = false;

static const uint8_t* scoreStart = NULL;
static const uint8_t* scoreCursor = NULL;
static uint32_t scoreDeadline = 0;
static uint8_t scorePriority = 0;

/*---------------------------------------------------------------------------*/
/*                                   Audio                                   */
/*---------------------------------------------------------------------------*/

static void toneOutput(uint16_t frequency) {
    if(!speakerOwned) return;

    if(frequency == 0) {
        if(toneActive) {
            furi_hal_speaker_stop();
            toneActive = false;
        }
        return;
    }

    furi_hal_speaker_start((float)frequency, TUNE_VOLUME);
    toneActive = true;
}

static void scoreStop(void) {
    scoreStart = NULL;
    scoreCursor = NULL;
    toneOutput(0);
}

void MyArduboyAudio::begin(void) {
    audioEnabled = !furi_hal_rtc_is_flag_set(FuriHalRtcFlagStealthMode);
}

bool MyArduboyAudio::enabled(void) const {
    return audioEnabled;
}

void MyArduboyAudio::on(void) {
    audioEnabled = true;
}

void MyArduboyAudio::off(void) {
    audioEnabled = false;
    scoreStop();
}

void MyArduboyAudio::toggle(void) {
    if(audioEnabled) {
        off();
    } else {
        on();
    }
}

void MyArduboyAudio::saveOnOff(void) {
}

bool MyArduboy::isAudioEnabled(void) {
    return audioEnabled;
}

void MyArduboy::setAudioEnabled(bool on) {
    if(on) {
        audio.on();
    } else {
        audio.off();
    }
}

void MyArduboy::saveAudioOnOff(void) {
}

void MyArduboy::setInverted(bool value) {
    inverted = value;
}

uint8_t MyArduboy::invertMask(void) {
    return inverted ? 0x00 : 0xFF;
}

void MyArduboy::setDisplayStartLine(uint8_t line) {
    startLine = (uint8_t)(line & (HEIGHT - 1));
}

uint8_t MyArduboy::displayStartLine(void) {
    return startLine;
}

void MyArduboy::playScore2(const uint8_t* score, uint8_t priority) {
    if(!audioEnabled || !score) return;
    if(scoreCursor && priority > scorePriority) return;

    scorePriority = priority;
    scoreStart = score;
    scoreCursor = score;
    scoreDeadline = furi_get_tick();
    updateTunes();
}

void MyArduboy::stopScore2(void) {
    scoreStop();
}

uint32_t MyArduboy::updateTunes(void) {
    if(!scoreCursor) return UINT32_MAX;

    for(;;) {
        const int32_t remaining = (int32_t)(scoreDeadline - furi_get_tick());
        if(remaining > 0) return (uint32_t)remaining;

        const uint8_t command = *scoreCursor++;

        if(command < 0x80) {
            const uint16_t duration = (uint16_t)((command << 8) | *scoreCursor++);
            scoreDeadline += duration;
            continue;
        }

        switch(command & 0xF0) {
        case TUNE_OP_PLAYNOTE:
            toneOutput(noteFrequencies[*scoreCursor++ & 0x7F]);
            break;
        case TUNE_OP_STOPNOTE:
            toneOutput(0);
            break;
        case TUNE_OP_RESTART:
            scoreCursor = scoreStart;
            scoreDeadline = furi_get_tick();
            break;
        default:
            scoreStop();
            return UINT32_MAX;
        }
    }
}

/*---------------------------------------------------------------------------*/
/*                                  Storage                                  */
/*---------------------------------------------------------------------------*/

uint8_t MyArduboy::eepromRead(int addr) {
    if(!eepromLoaded) {
        memset(eeprom, 0x00, EEPROM_SIZE);
        eepromLoaded = true;

        Storage* storage = (Storage*)furi_record_open(RECORD_STORAGE);
        File* file = storage_file_alloc(storage);

        if(storage_file_open(file, SAVE_PATH, FSAM_READ, FSOM_OPEN_EXISTING)) {
            storage_file_read(file, eeprom, EEPROM_SIZE);
            storage_file_close(file);
        }

        storage_file_free(file);
        furi_record_close(RECORD_STORAGE);
    }

    addr -= EEPROM_BASE_ADDR;
    return ((unsigned)addr < EEPROM_SIZE) ? eeprom[addr] : 0;
}

void MyArduboy::eepromWrite(int addr, uint8_t value) {
    eepromRead(addr);

    addr -= EEPROM_BASE_ADDR;
    if((unsigned)addr < EEPROM_SIZE && eeprom[addr] != value) {
        eeprom[addr] = value;
        eepromDirty = true;
    }
}

void MyArduboy::eepromCommit(void) {
    if(!eepromLoaded || !eepromDirty) return;
    eepromDirty = false;

    Storage* storage = (Storage*)furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);

    if(storage_file_open(file, SAVE_PATH, FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
        storage_file_write(file, eeprom, EEPROM_SIZE);
        storage_file_close(file);
    }

    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
}

/*---------------------------------------------------------------------------*/
/*                                  System                                   */
/*---------------------------------------------------------------------------*/

void MyArduboy::beginNoLogo(void) {
    memset(buffer, 0x00, BUFFER_SIZE);
    speakerOwned = furi_hal_speaker_acquire(100);
    audio.begin();
}

void MyArduboy::setFrameRate(uint8_t rate) {
    (void)rate;
}

bool MyArduboy::nextFrame(void) {
    lastButtonState = currentButtonState;
    currentButtonState = pendingButtonState;
    return true;
}

void MyArduboy::display(void) {
    eepromCommit();
}

void MyArduboy::setRGBled(uint8_t red, uint8_t green, uint8_t blue) {
    (void)red;
    (void)green;
    (void)blue;
}

/*---------------------------------------------------------------------------*/
/*                                  Buttons                                  */
/*---------------------------------------------------------------------------*/

void MyArduboy::setButtons(uint8_t state) {
    pendingButtonState = state;
}

bool MyArduboy::buttonDown(uint8_t buttons) {
    return currentButtonState & ~lastButtonState & buttons;
}

bool MyArduboy::buttonPressed(uint8_t buttons) {
    return currentButtonState & buttons;
}

bool MyArduboy::pressed(uint8_t buttons) {
    return currentButtonState & buttons;
}

bool MyArduboy::buttonUp(uint8_t buttons) {
    return ~currentButtonState & lastButtonState & buttons;
}

/*---------------------------------------------------------------------------*/
/*                                  Drawing                                  */
/*---------------------------------------------------------------------------*/

uint8_t* MyArduboy::getBuffer(void) {
    return buffer;
}

void MyArduboy::clear(void) {
    memset(buffer, 0x00, BUFFER_SIZE);
}

void MyArduboy::drawPixel(int16_t x, int16_t y, uint8_t color) {
    if((uint16_t)x >= WIDTH || (uint16_t)y >= HEIGHT) return;

    uint8_t* p = &buffer[x + (y / 8) * WIDTH];
    uint8_t d = 1 << (y & 7);

    if(color == BLACK) {
        *p &= ~d;
    } else {
        *p |= d;
    }
}

void MyArduboy::drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t color) {
    int16_t dx = (x1 > x0) ? x1 - x0 : x0 - x1;
    int16_t dy = -((y1 > y0) ? y1 - y0 : y0 - y1);
    int16_t sx = (x0 < x1) ? 1 : -1;
    int16_t sy = (y0 < y1) ? 1 : -1;
    int16_t err = dx + dy;

    for(;;) {
        drawPixel(x0, y0, color);
        if(x0 == x1 && y0 == y1) break;

        int16_t e2 = err * 2;
        if(e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if(e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void MyArduboy::drawBitmap(
    int16_t x,
    int16_t y,
    const uint8_t* bitmap,
    uint8_t w,
    uint8_t h,
    uint8_t color) {
    if(!bitmap || x + w <= 0 || x >= WIDTH || y + h <= 0 || y >= HEIGHT) return;

    uint8_t pages = (h + 7) / 8;

    for(uint8_t page = 0; page < pages; page++) {
        int16_t pageY = y + page * 8;
        const uint8_t* column = bitmap + page * w;

        for(uint8_t i = 0; i < w; i++) {
            uint8_t d = column[i];
            if(d == 0) continue;

            int16_t dx = x + i;
            if((uint16_t)dx >= WIDTH) continue;

            int16_t row = pageY >> 3;
            uint8_t shift = pageY & 7;

            if((uint16_t)row < HEIGHT / 8) {
                uint8_t* p = &buffer[row * WIDTH + dx];
                uint8_t low = d << shift;
                if(color == BLACK) {
                    *p &= ~low;
                } else {
                    *p |= low;
                }
            }
            if(shift && (uint16_t)(row + 1) < HEIGHT / 8) {
                uint8_t* p = &buffer[(row + 1) * WIDTH + dx];
                uint8_t high = d >> (8 - shift);
                if(color == BLACK) {
                    *p &= ~high;
                } else {
                    *p |= high;
                }
            }
        }
    }
}

void MyArduboy::fillRect(int16_t x, int16_t y, uint8_t w, uint8_t h, uint8_t color) {
    fillRect2(x, y, w, (int8_t)h, color);
}

void MyArduboy::fillScreen(uint8_t color) {
    memset(buffer, (color == BLACK) ? 0x00 : 0xFF, BUFFER_SIZE);
}

void MyArduboy::drawRect(int16_t x, int16_t y, uint8_t w, uint8_t h, uint8_t color) {
    drawRect2(x, y, w, (int8_t)h, color);
}

void MyArduboy::drawFastHLine(int16_t x, int16_t y, uint8_t w, uint8_t color) {
    drawFastHLine2(x, y, w, color);
}

void MyArduboy::drawFastVLine(int16_t x, int16_t y, uint8_t h, uint8_t color) {
    drawFastVLine2(x, y, (int8_t)h, color);
}

void MyArduboy::drawCircle(int16_t x0, int16_t y0, uint8_t r, uint8_t color) {
    int16_t f = 1 - r;
    int16_t ddF_x = 1;
    int16_t ddF_y = -2 * r;
    int16_t x = 0;
    int16_t y = r;

    drawPixel(x0, y0 + r, color);
    drawPixel(x0, y0 - r, color);
    drawPixel(x0 + r, y0, color);
    drawPixel(x0 - r, y0, color);

    while(x < y) {
        if(f >= 0) {
            y--;
            ddF_y += 2;
            f += ddF_y;
        }
        x++;
        ddF_x += 2;
        f += ddF_x;

        drawPixel(x0 + x, y0 + y, color);
        drawPixel(x0 - x, y0 + y, color);
        drawPixel(x0 + x, y0 - y, color);
        drawPixel(x0 - x, y0 - y, color);
        drawPixel(x0 + y, y0 + x, color);
        drawPixel(x0 - y, y0 + x, color);
        drawPixel(x0 + y, y0 - x, color);
        drawPixel(x0 - y, y0 - x, color);
    }
}

void MyArduboy::fillCircle(int16_t x0, int16_t y0, uint8_t r, uint8_t color) {
    int16_t f = 1 - r;
    int16_t ddF_x = 1;
    int16_t ddF_y = -2 * r;
    int16_t x = 0;
    int16_t y = r;

    drawFastVLine2(x0, y0 - r, 2 * r + 1, color);

    while(x < y) {
        if(f >= 0) {
            y--;
            ddF_y += 2;
            f += ddF_y;
        }
        x++;
        ddF_x += 2;
        f += ddF_x;

        drawFastVLine2(x0 + x, y0 - y, 2 * y + 1, color);
        drawFastVLine2(x0 - x, y0 - y, 2 * y + 1, color);
        drawFastVLine2(x0 + y, y0 - x, 2 * x + 1, color);
        drawFastVLine2(x0 - y, y0 - x, 2 * x + 1, color);
    }
}

void MyArduboy::drawRect2(int16_t x, int16_t y, uint8_t w, int8_t h, uint8_t color) {
    drawFastHLine2(x, y, w, color);
    drawFastHLine2(x, y + h - 1, w, color);
    drawFastVLine2(x, y + 1, h - 2, color);
    drawFastVLine2(x + w - 1, y + 1, h - 2, color);
}

void MyArduboy::drawFastVLine2(int16_t x, int16_t y, int8_t h, uint8_t color) {
    if(y < 0) {
        if(h <= -y) return;
        h += y;
        y = 0;
    }
    if(h <= 0 || y >= HEIGHT || x < 0 || x >= WIDTH) return;
    if(y + h > HEIGHT) h = HEIGHT - y;

    uint8_t yOdd = y & 7;
    uint8_t d = 0xFF << yOdd;
    y -= yOdd;
    h += yOdd;

    for(uint8_t* p = buffer + x + (y / 8) * WIDTH; h > 0; h -= 8, p += WIDTH) {
        if(h < 8) d &= 0xFF >> (8 - h);
        if(color == BLACK) {
            *p &= ~d;
        } else {
            *p |= d;
        }
        d = 0xFF;
    }
}

void MyArduboy::drawFastHLine2(int16_t x, int16_t y, uint8_t w, uint8_t color) {
    if(x < 0) {
        if(w <= -x) return;
        w += x;
        x = 0;
    }
    if(w <= 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;
    if(x + w > WIDTH) w = WIDTH - x;

    uint8_t d = 1 << (y & 7);
    uint8_t* p = buffer + x + (y / 8) * WIDTH;

    if(color == BLACK) {
        for(uint8_t i = w; i > 0; i--)
            *p++ &= ~d;
    } else {
        for(uint8_t i = w; i > 0; i--)
            *p++ |= d;
    }
}

void MyArduboy::fillRect2(int16_t x, int16_t y, uint8_t w, int8_t h, uint8_t color) {
    if(x < 0) {
        if(w <= -x) return;
        w += x;
        x = 0;
    }
    if(y < 0) {
        if(h <= -y) return;
        h += y;
        y = 0;
    }
    if(w <= 0 || x >= WIDTH || h <= 0 || y >= HEIGHT) return;
    if(x + w > WIDTH) w = WIDTH - x;
    if(y + h > HEIGHT) h = HEIGHT - y;

    uint8_t yOdd = y & 7;
    uint8_t d = 0xFF << yOdd;
    y -= yOdd;
    h += yOdd;

    for(uint8_t* p = buffer + x + (y / 8) * WIDTH; h > 0; h -= 8, p += WIDTH) {
        if(h < 8) d &= 0xFF >> (8 - h);
        uint8_t m = (color == BLACK) ? (uint8_t)~d : d;
        for(uint8_t i = w; i > 0; i--, p++) {
            if(color == BLACK) {
                *p &= m;
            } else {
                *p |= m;
            }
        }
        p -= w;
        d = 0xFF;
    }
}

/*---------------------------------------------------------------------------*/
/*                                    Text                                   */
/*---------------------------------------------------------------------------*/

void MyArduboy::setCursor(int16_t x, int16_t y) {
    cursor_x = x;
    cursor_y = y;
}

void MyArduboy::setTextSize(uint8_t size) {
    textsize = (size > 0) ? size : 1;
}

void MyArduboy::setTextColor(uint8_t color) {
    setTextColor(color, (color == BLACK) ? WHITE : BLACK);
}

void MyArduboy::setTextColor(uint8_t color, uint8_t bg) {
    textcolor = color;
    textbg = bg;
}

void MyArduboy::myDrawChar(int16_t x, int16_t y, char c, uint8_t color, uint8_t bg, uint8_t size) {
    bool drawBg = bg != color;

    if(x >= WIDTH || y >= HEIGHT || x + 5 * size < 0 || y + 6 * size < 0) return;

    uint32_t ptn = imgFont[c - ' '];
    for(int8_t i = 0; i < 6; i++) {
        for(int8_t j = 0; j < 6; j++) {
            bool drawFg = ptn & 0x1;
            if(drawFg || drawBg) {
                if(size == 1) {
                    drawPixel(x + i, y + j, (drawFg) ? color : bg);
                } else {
                    fillRect(x + i * size, y + j * size, size, size, (drawFg) ? color : bg);
                }
            }
            ptn >>= 1;
        }
    }
}

size_t MyArduboy::print(const char* p) {
    size_t count = 0;

    for(; *p; p++) {
        char c = *p;
        if(c == '\n') {
            cursor_y += 6 * textsize;
            cursor_x = 0;
        } else if(c >= ' ' && c <= '_') {
            myDrawChar(cursor_x, cursor_y, c, textcolor, textbg, textsize);
            cursor_x += 6 * textsize;
        }
        count++;
    }

    return count;
}

size_t MyArduboy::print(char value) {
    char buf[2] = {value, '\0'};
    return print(buf);
}

size_t MyArduboy::print(unsigned long value) {
    char buf[11];
    uint8_t pos = sizeof(buf);

    buf[--pos] = '\0';
    do {
        buf[--pos] = (char)('0' + value % 10);
        value /= 10;
    } while(value > 0);

    return print(&buf[pos]);
}

size_t MyArduboy::print(long value) {
    if(value < 0) {
        print("-");
        return print((unsigned long)(-value)) + 1;
    }
    return print((unsigned long)value);
}

size_t MyArduboy::print(int value) {
    return print((long)value);
}

size_t MyArduboy::print(unsigned int value) {
    return print((unsigned long)value);
}

uint32_t micros(void) {
    return furi_get_tick() * 1000;
}

unsigned long millis(void) {
    return furi_get_tick();
}

size_t MyArduboy::printEx(int16_t x, int16_t y, const char* p) {
    setCursor(x, y);
    return print(p);
}
