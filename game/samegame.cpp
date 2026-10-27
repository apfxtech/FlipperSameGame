#include "common.h"
#include "samegame.h"

/*  Defines  */

#define callInitFunc(idx)   moduleTable[idx].initFunc()
#define callUpdateFunc(idx) moduleTable[idx].updateFunc()
#define callDrawFunc(idx)   moduleTable[idx].drawFunc()

/*  Typedefs  */

typedef struct {
    void (*initFunc)(void);
    MODE_T (*updateFunc)(void);
    void (*drawFunc)(void);
} MODULE_FUNCS;

/*  Local Variables  */

static const MODULE_FUNCS moduleTable[] = {
    {initLogo, updateLogo, drawLogo},
    {initTitle, updateTitle, drawTitle},
    {initGame, updateGame, drawGame},
    {initEditor, updateEditor, drawEditor},
};

static MODE_T mode;

/*---------------------------------------------------------------------------*/

void samegame_start(void) {
    arduboy.beginNoLogo();
    arduboy.setFrameRate(FPS);
    //arduboy.setTextColor(WHITE, WHITE);
    mode = MODE_LOGO;
    callInitFunc(mode);
}

void samegame_update(uint8_t buttons) {
    arduboy.setButtons(buttons);
    if(!(arduboy.nextFrame())) return;
    MODE_T nextMode = callUpdateFunc(mode);
    callDrawFunc(mode);
    arduboy.display();
    if(mode != nextMode) {
        mode = nextMode;
        callInitFunc(mode);
    }
}
