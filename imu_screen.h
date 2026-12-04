#pragma once
#include "wifi_ap.h"
#include "constants.h"

#define IMU_OFFLINE_MS  1000

// --- レイアウト ---
#define TAB_H       50
#define COL_W       (SCREEN_W / 3)
#define ROW_Y_START (TAB_H + 10)
#define ROW_H       120
#define CALIB_BTN_W 120
#define CALIB_BTN_H  36
#define CALIB_BTN_Y (ROW_Y_START + 4)

// タブボタン
#define TAB_SERVO_X  0
#define TAB_IMU_X    200
#define TAB_SETUP_X  400
#define TAB_W        180

// --- 相対姿勢計算 ---
// ベースのデータを基準にした差分（yawはラップアラウンド考慮）
float relAngle(float val, float base) {
    float d = val - base;
    if (d >  180.0f) d -= 360.0f;
    if (d < -180.0f) d += 360.0f;
    return d;
}

// ロール名
const char* roleLabels[] = { "NONE", "BASE", "ARM", "HAND" };

// ベースデバイスのインデックスを返す (-1=なし)
int getBaseIdx() {
    for (int i = 0; i < imuCount; i++) {
        if (imuDevices[i].role == ROLE_BASE) return i;
    }
    return -1;
}

// 役割からデバイスインデックスを返す (-1=なし)
int getDeviceByRole(ImuRole role) {
    for (int i = 0; i < imuCount; i++) {
        if (imuDevices[i].role == role) return i;
    }
    return -1;
}

// --- タブ描画 ---
void drawTabs(bool imuActive, bool setupActive) {
    // SERVO タブ
    M5.Display.fillRoundRect(TAB_SERVO_X + 4, 4, TAB_W, TAB_H - 4, 6,
        (!imuActive && !setupActive) ? TFT_CYAN : TFT_DARKGREY);
    M5.Display.setTextColor((!imuActive && !setupActive) ? TFT_BLACK : TFT_WHITE);
    M5.Display.setTextSize(3);
    M5.Display.setCursor(TAB_SERVO_X + 24, 14);
    M5.Display.print("SERVO");

    // IMU タブ
    M5.Display.fillRoundRect(TAB_IMU_X + 4, 4, TAB_W, TAB_H - 4, 6,
        imuActive ? TFT_CYAN : TFT_DARKGREY);
    M5.Display.setTextColor(imuActive ? TFT_BLACK : TFT_WHITE);
    M5.Display.setTextSize(3);
    M5.Display.setCursor(TAB_IMU_X + 40, 14);
    M5.Display.print("IMU");

    // SETUP タブ
    M5.Display.fillRoundRect(TAB_SETUP_X + 4, 4, TAB_W, TAB_H - 4, 6,
        setupActive ? TFT_CYAN : TFT_DARKGREY);
    M5.Display.setTextColor(setupActive ? TFT_BLACK : TFT_WHITE);
    M5.Display.setTextSize(3);
    M5.Display.setCursor(TAB_SETUP_X + 24, 14);
    M5.Display.print("SETUP");

    // 接続台数
    M5.Display.setTextColor(TFT_WHITE);
    M5.Display.setTextSize(2);
    M5.Display.setCursor(SCREEN_W - 200, 16);
    M5.Display.printf("%d/3 connected", imuCount);
}

// --- 1列分のIMUデータ描画 ---
void drawImuCol(int col, ImuRole role) {
    int x = col * COL_W;
    int baseIdx = getBaseIdx();
    int idx = getDeviceByRole(role);
    bool online = (idx >= 0 && (millis() - imuDevices[idx].lastSeen < IMU_OFFLINE_MS));

    // ヘッダ背景（静的部分）
    uint16_t headerCol = online ? TFT_DARKGREY : 0x2104;
    M5.Display.fillRect(x, ROW_Y_START, COL_W - 2, 44, headerCol);
    M5.Display.setTextSize(3);
    M5.Display.setTextColor(online ? TFT_WHITE : TFT_DARKGREY);
    M5.Display.setCursor(x + 10, ROW_Y_START + 6);
    M5.Display.print(roleLabels[role]);
    M5.Display.fillCircle(x + COL_W - 24, ROW_Y_START + 22, 10, online ? TFT_GREEN : TFT_RED);

    // CALIBボタン
    int cbx = x + COL_W - CALIB_BTN_W - 38;
    M5.Display.fillRoundRect(cbx, CALIB_BTN_Y, CALIB_BTN_W, CALIB_BTN_H, 6,
        online ? TFT_ORANGE : TFT_DARKGREY);
    M5.Display.setTextColor(TFT_BLACK);
    M5.Display.setTextSize(2);
    M5.Display.setCursor(cbx + 14, CALIB_BTN_Y + 8);
    M5.Display.print("CALIB");

    // データ領域をクリアして数値を描画
    M5.Display.fillRect(x, ROW_Y_START + 44, COL_W - 2, SCREEN_H - ROW_Y_START - 44, TFT_BLACK);

    if (idx < 0 || !online) {
        M5.Display.setTextColor(TFT_DARKGREY);
        M5.Display.setTextSize(2);
        M5.Display.setCursor(x + 10, ROW_Y_START + 60);
        M5.Display.print("OFFLINE");
        return;
    }

    ImuPacket& d = imuDevices[idx].data;

    M5.Display.setTextColor(TFT_DARKGREY);
    M5.Display.setTextSize(2);
    M5.Display.setCursor(x + 10, ROW_Y_START + 50);
    M5.Display.print(imuDevices[idx].ip.toString().c_str());

    M5.Display.setTextColor(TFT_WHITE);
    M5.Display.setTextSize(2);
    int y = ROW_Y_START + 80;
    M5.Display.setCursor(x + 10, y);      M5.Display.printf("R %+7.1f", d.roll);
    M5.Display.setCursor(x + 10, y + 28); M5.Display.printf("P %+7.1f", d.pitch);
    M5.Display.setCursor(x + 10, y + 56); M5.Display.printf("Y %+7.1f", d.yaw);

    if (role != ROLE_BASE && baseIdx >= 0) {
        ImuPacket& b = imuDevices[baseIdx].data;
        M5.Display.setTextColor(TFT_CYAN);
        int ry = y + 100;
        M5.Display.setCursor(x + 10, ry);      M5.Display.printf("dR%+7.1f", relAngle(d.roll,  b.roll));
        M5.Display.setCursor(x + 10, ry + 28); M5.Display.printf("dP%+7.1f", relAngle(d.pitch, b.pitch));
        M5.Display.setCursor(x + 10, ry + 56); M5.Display.printf("dY%+7.1f", relAngle(d.yaw,   b.yaw));
    }
}

// --- IMU画面タッチ処理 ---
void handleImuTouch() {
    auto t = M5.Touch.getDetail();
    if (!t.wasPressed()) return;
    int tx = t.x, ty = t.y;
    if (ty < ROW_Y_START || ty > ROW_Y_START + CALIB_BTN_H) return;

    const ImuRole roles[] = { ROLE_BASE, ROLE_ARM, ROLE_HAND };
    for (int col = 0; col < 3; col++) {
        int x = col * COL_W;
        int cbx = x + COL_W - CALIB_BTN_W - 36;
        if (tx < cbx || tx > cbx + CALIB_BTN_W) continue;
        int idx = getDeviceByRole(roles[col]);
        if (idx >= 0) sendCmd(idx, 0x01);
        break;
    }
}

// --- IMU画面全体描画 ---
void drawImuScreen() {
    M5.Display.fillScreen(TFT_BLACK);
    drawTabs(true, false);
    M5.Display.drawFastVLine(COL_W,     TAB_H, SCREEN_H - TAB_H, TFT_DARKGREY);
    M5.Display.drawFastVLine(COL_W * 2, TAB_H, SCREEN_H - TAB_H, TFT_DARKGREY);
    drawImuCol(0, ROLE_BASE);
    drawImuCol(1, ROLE_ARM);
    drawImuCol(2, ROLE_HAND);
}

// --- IMU画面更新（データ受信時に呼ぶ）---
void updateImuScreen(int idx) {
    ImuRole role = imuDevices[idx].role;
    if (role == ROLE_NONE) return;
    int col = (role == ROLE_BASE) ? 0 : (role == ROLE_ARM) ? 1 : 2;
    drawImuCol(col, role);
    // 相対値はARMとHANDに影響するのでベース更新時は全列再描画
    if (role == ROLE_BASE) {
        drawImuCol(1, ROLE_ARM);
        drawImuCol(2, ROLE_HAND);
    }
}
