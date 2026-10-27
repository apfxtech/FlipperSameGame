/*
    SameGame for Flipper Zero
    Platform layer: framebuffer, text, buttons, tunes and record storage
*/

#pragma once

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#define WIDTH       128
#define HEIGHT      64
#define BUFFER_SIZE (WIDTH * HEIGHT / 8)

#define BLACK 0
#define WHITE 1

#define LEFT_BUTTON  0x01
#define RIGHT_BUTTON 0x02
#define UP_BUTTON    0x04
#define DOWN_BUTTON  0x08
#define A_BUTTON     0x10
#define B_BUTTON     0x20

#define EEPROM_STORAGE_SPACE_START 0
#define EEPROM_BASE_ADDR           688
#define EEPROM_SIZE                64

typedef uint8_t buffer_t;
typedef uint8_t byte;
typedef bool boolean;

uint32_t micros(void);
unsigned long millis(void);

static inline void randomSeed(unsigned long seed) {
    srand(seed);
}

#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif
#ifndef max
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif
#ifndef abs
#define abs(x) (((x) > 0) ? (x) : -(x))
#endif
#ifndef constrain
#define constrain(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))
#endif
#ifndef bitRead
#define bitRead(v, b) (((v) >> (b)) & 1)
#endif
#ifndef bitSet
#define bitSet(v, b) ((v) |= (1UL << (b)))
#endif
#ifndef bitClear
#define bitClear(v, b) ((v) &= ~(1UL << (b)))
#endif
#ifndef bitWrite
#define bitWrite(v, b, x) ((x) ? bitSet(v, b) : bitClear(v, b))
#endif
#ifndef PI
#define PI 3.1415927f
#endif
#ifndef DEG_TO_RAD
#define DEG_TO_RAD 0.017453293f
#endif
#ifndef RAD_TO_DEG
#define RAD_TO_DEG 57.29578f
#endif

static inline long random(long max) {
    return (max > 0) ? rand() % max : 0;
}

static inline long random(long min, long max) {
    return (max > min) ? min + rand() % (max - min) : min;
}

class MyArduboyAudio {
public:
    void begin(void);
    bool enabled(void) const;
    void on(void);
    void off(void);
    void toggle(void);
    void saveOnOff(void);
};

class MyArduboy {
public:
    MyArduboyAudio audio;

    void beginNoLogo(void);
    void setFrameRate(uint8_t rate);
    bool nextFrame(void);
    void display(void);

    void setButtons(uint8_t state);
    bool buttonDown(uint8_t buttons);
    bool buttonPressed(uint8_t buttons);
    bool pressed(uint8_t buttons);
    bool buttonUp(uint8_t buttons);

    uint8_t* getBuffer(void);
    void clear(void);
    void drawPixel(int16_t x, int16_t y, uint8_t color);
    void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t color);
    void drawBitmap(
        int16_t x,
        int16_t y,
        const uint8_t* bitmap,
        uint8_t w,
        uint8_t h,
        uint8_t color);
    void fillRect(int16_t x, int16_t y, uint8_t w, uint8_t h, uint8_t color);
    void fillScreen(uint8_t color);
    void drawRect(int16_t x, int16_t y, uint8_t w, uint8_t h, uint8_t color);
    void drawFastHLine(int16_t x, int16_t y, uint8_t w, uint8_t color);
    void drawFastVLine(int16_t x, int16_t y, uint8_t h, uint8_t color);
    void drawCircle(int16_t x0, int16_t y0, uint8_t r, uint8_t color);
    void fillCircle(int16_t x0, int16_t y0, uint8_t r, uint8_t color);

    void drawRect2(int16_t x, int16_t y, uint8_t w, int8_t h, uint8_t color);
    void drawFastVLine2(int16_t x, int16_t y, int8_t h, uint8_t color);
    void drawFastHLine2(int16_t x, int16_t y, uint8_t w, uint8_t color);
    void fillRect2(int16_t x, int16_t y, uint8_t w, int8_t h, uint8_t color);

    void setCursor(int16_t x, int16_t y);
    void setTextSize(uint8_t size);
    void setTextColor(uint8_t color);
    void setTextColor(uint8_t color, uint8_t bg);
    size_t print(const char* p);
    size_t print(char value);
    size_t print(int value);
    size_t print(unsigned int value);
    size_t print(long value);
    size_t print(unsigned long value);
    size_t printEx(int16_t x, int16_t y, const char* p);

    bool isAudioEnabled(void);
    void setAudioEnabled(bool on);
    void saveAudioOnOff(void);

    void setInverted(bool inverted);
    uint8_t invertMask(void);
    void setDisplayStartLine(uint8_t line);
    uint8_t displayStartLine(void);

    void playScore2(const uint8_t* score, uint8_t priority);
    void stopScore2(void);
    uint32_t updateTunes(void);

    uint8_t eepromRead(int addr);
    void eepromWrite(int addr, uint8_t value);
    void eepromCommit(void);

    void setRGBled(uint8_t red, uint8_t green, uint8_t blue);

private:
    void myDrawChar(int16_t x, int16_t y, char c, uint8_t color, uint8_t bg, uint8_t size);

    uint8_t buffer[BUFFER_SIZE];
    uint8_t eeprom[EEPROM_SIZE];
    bool eepromLoaded = false;
    bool eepromDirty = false;

    int16_t cursor_x = 0;
    int16_t cursor_y = 0;
    uint8_t textsize = 1;
    uint8_t textcolor = WHITE;
    uint8_t textbg = BLACK;

    bool inverted = false;
    uint8_t startLine = 0;
    uint8_t pendingButtonState = 0;
    uint8_t lastButtonState = 0;
    uint8_t currentButtonState = 0;
};
