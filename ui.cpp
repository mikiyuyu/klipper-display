#include "ui.h"

void DisplayUI::begin() {
    _tft.init();
    _tft.setRotation(0);
    _tft.fillScreen(TFT_BLACK);
    _tft.setSwapBytes(true);

    pinMode(7, OUTPUT);
    digitalWrite(7, HIGH);

    _tft.setTextColor(TFT_WHITE, TFT_BLACK);
    _tft.setTextSize(2);
    _tft.drawString("Klipper", 70, 100);
    _tft.setTextSize(1);
    _tft.drawString("Connecting...", 70, 130);

    _sprite.createSprite(240, 240);
}

String DisplayUI::formatTime(float seconds) {
    if (seconds <= 0) return "--:--";
    int h = (int)seconds / 3600;
    int m = ((int)seconds % 3600) / 60;
    char buf[16];
    if (h > 0) snprintf(buf, sizeof(buf), "%dh%02dm", h, m);
    else snprintf(buf, sizeof(buf), "%dm%02ds", m, (int)seconds % 60);
    return String(buf);
}

uint16_t DisplayUI::stateColor(const String& state) {
    if (state == "printing") return TFT_GREEN;
    if (state == "paused") return TFT_YELLOW;
    if (state == "error") return TFT_RED;
    if (state == "complete") return TFT_BLUE;
    return TFT_DARKGREY;
}

String DisplayUI::stateLabel(const String& state) {
    if (state == "printing") return "Printing";
    if (state == "paused")  return "Paused";
    if (state == "ready")   return "Idle";
    if (state == "error")   return "ERROR";
    if (state == "complete")return "Done";
    return state;
}

void DisplayUI::drawHeader(const KlipperStatus& s) {
    _sprite.setTextSize(2);
    _sprite.setTextColor(TFT_WHITE, TFT_BLACK);
    _sprite.setCursor(6, 4);
    _sprite.print("KLIPPER");

    uint16_t sc = stateColor(s.state);
    _sprite.setTextSize(1);
    _sprite.setTextColor(sc, TFT_BLACK);
    _sprite.setCursor(160, 6);
    _sprite.print(stateLabel(s.state));

    if (s.state == "printing" || s.state == "paused") {
        _sprite.setTextColor(TFT_WHITE, TFT_BLACK);
        _sprite.setCursor(160, 18);
        _sprite.print("D:");
        _sprite.print(formatTime(s.print_time));
    }

    _sprite.drawFastHLine(0, 34, 240, TFT_DARKGREY);
}

void DisplayUI::drawProgress(const KlipperStatus& s) {
    int barX = 10, barY = 42, barW = 220, barH = 24, r = 5;

    _sprite.fillRoundRect(barX, barY, barW, barH, r, TFT_DARKGREY);

    if (s.progress > 0.01f) {
        int fillW = (int)(barW * s.progress);
        if (fillW > r * 2) {
            uint16_t c = (s.state == "printing") ? 0x06E0 : TFT_YELLOW;
            _sprite.fillRoundRect(barX, barY, fillW, barH, r, c);
        }
    }

    _sprite.setTextSize(2);
    _sprite.setTextColor(TFT_WHITE);
    char pct[8];
    snprintf(pct, sizeof(pct), "%.0f%%", s.progress * 100);
    int tw = strlen(pct) * 12;
    _sprite.setCursor(barX + (barW - tw) / 2, barY + 4);
    _sprite.print(pct);
}

void DisplayUI::drawTemps(const KlipperStatus& s) {
    int y = 74;
    char buf[32];

    // 喷头
    _sprite.setTextSize(2);
    _sprite.setTextColor(TFT_RED, TFT_BLACK);
    _sprite.setCursor(8, y);
    _sprite.print("E");

    snprintf(buf, sizeof(buf), "%.0f/%.0f", s.nozzle_temp[0], s.nozzle_target[0]);
    _sprite.setTextColor(TFT_WHITE, TFT_BLACK);
    _sprite.setCursor(30, y);
    _sprite.print(buf);

    _sprite.setTextSize(1);
    _sprite.setCursor(30, y + 18);
    _sprite.print("C");

    // 热床
    _sprite.setTextSize(2);
    _sprite.setTextColor(TFT_ORANGE, TFT_BLACK);
    _sprite.setCursor(130, y);
    _sprite.print("B");

    snprintf(buf, sizeof(buf), "%.0f/%.0f", s.bed_temp, s.bed_target);
    _sprite.setTextColor(TFT_WHITE, TFT_BLACK);
    _sprite.setCursor(152, y);
    _sprite.print(buf);

    _sprite.setTextSize(1);
    _sprite.setCursor(152, y + 18);
    _sprite.print("C");

    _sprite.drawFastHLine(8, y + 32, 224, TFT_DARKGREY);
}

void DisplayUI::drawInfo(const KlipperStatus& s) {
    int y = 112;

    // 文件信息
    _sprite.setTextSize(1);
    _sprite.setTextColor(TFT_LIGHTGREY, TFT_BLACK);

    String fname = s.filename.length() > 0 ? s.filename : "(no file)";
    if (fname.length() > 32) fname = fname.substring(0, 29) + "...";
    _sprite.setCursor(8, y);
    _sprite.print("File: ");
    _sprite.print(fname);

    _sprite.drawFastHLine(8, y + 14, 224, TFT_DARKGREY);

    // 时间信息
    y = y + 22;
    _sprite.setTextSize(2);
    _sprite.setTextColor(TFT_CYAN, TFT_BLACK);
    _sprite.setCursor(8, y);
    _sprite.print("T:");
    _sprite.setTextColor(TFT_WHITE, TFT_BLACK);
    _sprite.setCursor(32, y);
    _sprite.print(formatTime(s.print_time));

    _sprite.setTextSize(2);
    _sprite.setTextColor(TFT_MAGENTA, TFT_BLACK);
    _sprite.setCursor(130, y);
    _sprite.print("R:");
    _sprite.setTextColor(TFT_WHITE, TFT_BLACK);
    _sprite.setCursor(154, y);
    _sprite.print(formatTime(s.remaining_time));

    _sprite.drawFastHLine(8, y + 24, 224, TFT_DARKGREY);

    // WiFi
    y = 210;
    _sprite.setTextSize(1);
    int rssi = WiFi.RSSI();
    _sprite.setTextColor(TFT_DARKGREY, TFT_BLACK);
    _sprite.setCursor(8, y);
    _sprite.print("WiFi:");
    _sprite.print(rssi);
    _sprite.print("dBm  ");
    // IP 地址
    _sprite.setCursor(120, y);
    _sprite.print(WiFi.localIP().toString());
}

void DisplayUI::drawDisconnected() {
    _sprite.fillScreen(TFT_BLACK);
    _sprite.setTextColor(TFT_RED, TFT_BLACK);
    _sprite.setTextSize(2);
    _sprite.setCursor(40, 90);
    _sprite.print("NO CONNECTION");
    _sprite.setTextSize(1);
    _sprite.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
    _sprite.setCursor(30, 120);
    _sprite.print("Check WiFi & Printer IP");
    _sprite.setCursor(40, 140);
    _sprite.print(WiFi.localIP().toString());
    _sprite.pushSprite(0, 0);
}

void DisplayUI::render(const KlipperStatus& s) {
    if (!s.connected) {
        drawDisconnected();
        return;
    }

    _sprite.fillScreen(TFT_BLACK);
    _sprite.setTextColor(TFT_WHITE, TFT_BLACK);

    drawHeader(s);
    drawProgress(s);
    drawTemps(s);
    drawInfo(s);

    _sprite.pushSprite(0, 0);
}
