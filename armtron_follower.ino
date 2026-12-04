// M5Stack Tab5 で ARMTRON を制御するコード

#include <M5Unified.h>
#include "constants.h"
#include "wifi_ap.h"
#include "setup_screen.h"
#include "imu_screen.h"

// Grove コネクタ (TX=53, RX=54)
#define MAESTRO_TX 53
#define MAESTRO_RX 54
HardwareSerial MaestroSerial(1);

// --- UI 定数 (constants.h 参照) ---

const int SLOT_W  = SCREEN_W / NUM_SERVOS;
const int TRACK_H = SCREEN_H - SLIDER_TOP - SLIDER_BOTTOM;
const int TRACK_Y = SLIDER_TOP;

// --- 画面モード ---
enum AppMode { MODE_SETUP, MODE_SERVO, MODE_IMU };
AppMode appMode = MODE_SETUP;

// --- 状態 ---
int8_t servoAngle[NUM_SERVOS] = {0};

// --- Maestro Compact Protocol: Set Target ---
// angle: -90~+90 -> pulse: 1000~2000us -> Maestro unit: us*4
void setServo(uint8_t ch, int8_t angle) {
  uint16_t us = map(angle, -90, 90, 500, 2500);
  uint16_t target = us * 4;
  MaestroSerial.write(0x84);
  MaestroSerial.write(ch);
  MaestroSerial.write(target & 0x7F);
  MaestroSerial.write((target >> 7) & 0x7F);
}

// --- Maestro 通信確認 (Get Errors) ---
void checkMaestro() {
  while (MaestroSerial.available()) MaestroSerial.read();  // バッファクリア

  MaestroSerial.write(0xA1);  // Get Errors
  delay(50);

  int bytes = MaestroSerial.available();
  Serial.printf("Maestro Get Errors: %d bytes received\n", bytes);

  String result;
  if (bytes >= 2) {
    uint8_t lo = MaestroSerial.read();
    uint8_t hi = MaestroSerial.read();
    uint16_t err = lo | (hi << 8);
    result = err == 0 ? "OK (no errors)" : "ERR=0x" + String(err, HEX);
  } else {
    result = "No response";
  }

  Serial.println("Maestro: " + result);
}

// --- 描画ヘルパー ---
void drawSlider(int idx, bool full) {
  int tx = idx * SLOT_W + SLOT_W / 2 - SLIDER_W / 2;
  int ty = TRACK_Y;

  if (full) {
    M5.Display.fillRect(idx * SLOT_W, TAB_H, SLOT_W, SCREEN_H - TAB_H, TFT_BLACK);
    M5.Display.setTextColor(TFT_LIGHTGREY);
    M5.Display.setTextSize(2);
    M5.Display.setCursor(idx * SLOT_W + SLOT_W / 2 - 10, TAB_H + 8);
    M5.Display.printf("S%d", idx + 1);
    M5.Display.fillRoundRect(tx, ty, SLIDER_W, TRACK_H, 4, TFT_DARKGREY);
  }

  // ハンドル位置: angle -90 -> 下端, +90 -> 上端
  float norm = (servoAngle[idx] + 90.0f) / 180.0f;   // 0.0(下) ~ 1.0(上)
  int handleY = ty + (int)((1.0f - norm) * (TRACK_H - SLIDER_W));

  // ハンドル再描画（はみ出し分を含めてトラック全体を消去してから描く）
  M5.Display.fillRect(tx - 4, ty, SLIDER_W + 8, TRACK_H, TFT_BLACK);
  M5.Display.fillRoundRect(tx, ty, SLIDER_W, TRACK_H, 4, TFT_DARKGREY);
  M5.Display.fillRoundRect(tx - 4, handleY, SLIDER_W + 8, SLIDER_W, 6, TFT_CYAN);

  // 数値 + 0度ボタン
  M5.Display.fillRect(idx * SLOT_W, TRACK_Y + TRACK_H, SLOT_W, SLIDER_BOTTOM, TFT_BLACK);
  int labelY = TRACK_Y + TRACK_H + 16;
  M5.Display.setTextColor(TFT_CYAN);
  M5.Display.setTextSize(4);
  M5.Display.setCursor(idx * SLOT_W + SLOT_W / 2 - 36, labelY);
  M5.Display.printf("%4d", servoAngle[idx]);

  // 0度ボタン
  int bx = idx * SLOT_W + 10;
  int by = TRACK_Y + TRACK_H + 80;
  int bw = SLOT_W - 20;
  int bh = 60;
  M5.Display.fillRoundRect(bx, by, bw, bh, 8, TFT_DARKGREY);
  M5.Display.setTextColor(TFT_WHITE);
  M5.Display.setTextSize(3);
  M5.Display.setCursor(bx + bw / 2 - 18, by + 14);
  M5.Display.print("0");
}

void drawAll() {
  M5.Display.fillScreen(TFT_BLACK);
  drawTabs(false, false);
  for (int i = 0; i < NUM_SERVOS; i++) drawSlider(i, true);
}

void handleTabTouch() {
  auto t = M5.Touch.getDetail();
  if (!t.wasPressed()) return;
  int tx = t.x, ty = t.y;
  if (ty > TAB_H) return;
  if (tx >= TAB_SERVO_X && tx <= TAB_SERVO_X + TAB_W && appMode != MODE_SERVO) {
    appMode = MODE_SERVO;
    drawAll();
  } else if (tx >= TAB_IMU_X && tx <= TAB_IMU_X + TAB_W && appMode != MODE_IMU) {
    appMode = MODE_IMU;
    drawImuScreen();
  } else if (tx >= TAB_SETUP_X && tx <= TAB_SETUP_X + TAB_W && appMode != MODE_SETUP) {
    saveImuSettings();
    imuCount = 0;
    appMode = MODE_SETUP;
    drawSetupScreen();
  }
}

void onImuDetected(int idx) {
  if (appMode == MODE_IMU) {
    updateImuScreen(idx);
  } else if (appMode == MODE_SETUP) {
    onImuDetectedSetup(idx);
  }
}

// --- タッチ処理 (ドラッグで微調整) ---
static int  touchIdx   = -1;
static int  touchPrevY = 0;
static float touchAngle = 0.0f;  // float で累積

void handleTouch() {
  auto t = M5.Touch.getDetail();

  if (t.wasPressed()) {
    int idx = t.x / SLOT_W;
    if (idx >= 0 && idx < NUM_SERVOS) {
      // 0度ボタン判定
      int by = TRACK_Y + TRACK_H + 80;
      if (t.y >= by && t.y <= by + 60) {
        servoAngle[idx] = 0;
        touchAngle = 0.0f;
        setServo(idx, 0);
        drawSlider(idx, false);
        return;
      }
      touchIdx   = idx;
      touchPrevY = t.y;
      touchAngle = servoAngle[idx];
    }
    return;
  }

  if (!t.isPressed() || touchIdx < 0) {
    touchIdx = -1;
    return;
  }

  int dy = touchPrevY - t.y;  // 上方向が正
  if (dy == 0) return;

  // TRACK_H ピクセルで 180度
  touchAngle += dy * 180.0f / TRACK_H;
  touchAngle  = constrain(touchAngle, -90.0f, 90.0f);
  touchPrevY  = t.y;

  int8_t angle = (int8_t)touchAngle;
  if (angle != servoAngle[touchIdx]) {
    servoAngle[touchIdx] = angle;
    setServo(touchIdx, angle);
    drawSlider(touchIdx, false);
  }
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("=== ARMTRON booting ===");

  MaestroSerial.begin(9600, SERIAL_8N1, MAESTRO_RX, MAESTRO_TX);
  Serial.printf("Maestro UART: TX=%d RX=%d 9600bps\n", MAESTRO_TX, MAESTRO_RX);

  auto cfg = M5.config();
  M5.begin(cfg);

  M5.Display.setRotation(1);
  initWiFiAP(onImuDetected);
  appMode = MODE_SERVO;
  drawAll();
  for (int i = 0; i < NUM_SERVOS; i++) setServo(i, 0);
}

void loop() {
  M5.update();
  udpUpdate();
  sendTimeSync();
  if (appMode == MODE_SETUP) {
    handleSetupTouch();
  } else {
    handleTabTouch();
    if (appMode == MODE_SERVO) handleTouch();
    else if (appMode == MODE_IMU) handleImuTouch();
  }
}
