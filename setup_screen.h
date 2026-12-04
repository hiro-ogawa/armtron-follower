#pragma once
#include "constants.h"
#include "wifi_ap.h"
#include "imu_screen.h"

#define SETUP_ROW_X    20
#define SETUP_ROW_Y    70
#define SETUP_ROW_H    80
#define SETUP_ROLE_X   500
#define SETUP_ROLE_W   160
#define SETUP_CONFIRM_X  900
#define SETUP_CONFIRM_Y   60
#define SETUP_CONFIRM_W  340
#define SETUP_CONFIRM_H   60

void drawConfirmButton(bool enabled) {
    uint16_t col = enabled ? TFT_BLUE : TFT_DARKGREY;
    M5.Display.fillRoundRect(SETUP_CONFIRM_X, SETUP_CONFIRM_Y, SETUP_CONFIRM_W, SETUP_CONFIRM_H, 8, col);
    M5.Display.setTextColor(TFT_WHITE);
    M5.Display.setTextSize(3);
    M5.Display.setCursor(SETUP_CONFIRM_X + 16, SETUP_CONFIRM_Y + 14);
    M5.Display.print("CONFIRM");
}

void drawImuRow(int idx) {
    int y = SETUP_ROW_Y + idx * SETUP_ROW_H;
    M5.Display.fillRect(SETUP_ROW_X, y, SCREEN_W - SETUP_ROW_X * 2, SETUP_ROW_H - 4, TFT_DARKGREY);

    char addr[16];
    snprintf(addr, sizeof(addr), "%s", imuDevices[idx].ip.toString().c_str());
    M5.Display.setTextColor(TFT_WHITE);
    M5.Display.setTextSize(3);
    M5.Display.setCursor(SETUP_ROW_X + 10, y + 20);
    M5.Display.print(addr);

    const char* rnames[] = { "NONE", "BASE", "ARM", "HAND" };
    for (int r = 0; r < 4; r++) {
        int bx = SETUP_ROLE_X + r * (SETUP_ROLE_W + 8);
        bool selected = (imuDevices[idx].role == r);
        M5.Display.fillRoundRect(bx, y + 8, SETUP_ROLE_W, SETUP_ROW_H - 20, 6,
            selected ? TFT_CYAN : TFT_BLACK);
        M5.Display.setTextColor(selected ? TFT_BLACK : TFT_WHITE);
        M5.Display.setTextSize(2);
        M5.Display.setCursor(bx + 10, y + 22);
        M5.Display.print(rnames[r]);
    }
}

void drawSetupScreen() {
    M5.Display.fillScreen(TFT_BLACK);
    drawTabs(false, true);
    bool allAssigned = true;
    for (int i = 0; i < imuCount; i++) {
        if (imuDevices[i].role == ROLE_NONE) { allAssigned = false; break; }
    }
    drawConfirmButton(allAssigned);
    for (int i = 0; i < imuCount; i++) drawImuRow(i);
}

bool handleSetupTouch() {
    auto t = M5.Touch.getDetail();
    if (!t.wasPressed()) return false;
    int tx = t.x, ty = t.y;

    // 確定ボタン
    if (tx >= SETUP_CONFIRM_X && tx <= SETUP_CONFIRM_X + SETUP_CONFIRM_W &&
        ty >= SETUP_CONFIRM_Y && ty <= SETUP_CONFIRM_Y + SETUP_CONFIRM_H) {
        for (int i = 0; i < imuCount; i++) {
            if (imuDevices[i].role == ROLE_NONE) return false;
        }
        return true;
    }

    // 役割ボタン
    for (int i = 0; i < imuCount; i++) {
        int y = SETUP_ROW_Y + i * SETUP_ROW_H;
        if (ty < y || ty > y + SETUP_ROW_H) continue;
        for (int r = 0; r < 4; r++) {
            int bx = SETUP_ROLE_X + r * (SETUP_ROLE_W + 8);
            if (tx >= bx && tx <= bx + SETUP_ROLE_W) {
                imuDevices[i].role = (ImuRole)r;
                drawImuRow(i);
                bool allAssigned = (imuCount > 0);
                for (int j = 0; j < imuCount; j++) {
                    if (imuDevices[j].role == ROLE_NONE) { allAssigned = false; break; }
                }
                drawConfirmButton(allAssigned);
                break;
            }
        }
    }
    return false;
}

void onImuDetectedSetup(int idx) {
    drawImuRow(idx);
    bool allAssigned = true;
    for (int i = 0; i < imuCount; i++) {
        if (imuDevices[i].role == ROLE_NONE) { allAssigned = false; break; }
    }
    drawConfirmButton(allAssigned);
}
