#pragma once
#include <TFT_eSPI.h>
#include "klipper.h"

class DisplayUI {
public:
    void begin();
    void render(const KlipperStatus& status);

private:
    TFT_eSPI _tft;
    TFT_eSprite _sprite{&_tft};
    String _lastState;
    float _lastProgress = -1;

    void drawHeader(const KlipperStatus& s);
    void drawProgress(const KlipperStatus& s);
    void drawTemps(const KlipperStatus& s);
    void drawInfo(const KlipperStatus& s);
    void drawDisconnected();
    String formatTime(float seconds);
    uint16_t stateColor(const String& state);
    String stateLabel(const String& state);
};
