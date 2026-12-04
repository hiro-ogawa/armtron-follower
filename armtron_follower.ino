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

// --- UI 定数 ---
// セット0: ch0=旋回, ch1=左右, ch2=上下
// セット1: ch3=旋回, ch4=左右, ch5=上下
#define SET_W        (SCREEN_W / 2)
#define LEVER_MARGIN 40
#define TWIST_LABEL_H 24
#define LEVER_SIZE   ((SCREEN_H - TAB_H - TWIST_H - TWIST_LABEL_H - LEVER_MARGIN * 2) * 9 / 10)
#define LEVER_X(s)   ((s)*SET_W + (SET_W - LEVER_SIZE) / 2)
#define LEVER_Y      (TAB_H + TWIST_H + TWIST_LABEL_H + LEVER_MARGIN)
#define TWIST_H      80
#define TWIST_W      (SET_W - LEVER_MARGIN * 2)
#define TWIST_X(s)   ((s)*SET_W + LEVER_MARGIN)
#define TWIST_Y      (TAB_H + LEVER_MARGIN)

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

// 十字レバー: chLR=左右軸, chUD=上下軸  (下部に配置)
void drawLever(int s, bool full) {
  int lx = LEVER_X(s), ly = LEVER_Y;
  int cx = lx + LEVER_SIZE / 2, cy = ly + LEVER_SIZE / 2;
  int chLR = s * 3 + 1, chUD = s * 3 + 2;

  if (full) {
    M5.Display.fillRect(lx, ly, LEVER_SIZE, LEVER_SIZE, TFT_BLACK);
    M5.Display.drawRoundRect(lx, ly, LEVER_SIZE, LEVER_SIZE, 12, TFT_DARKGREY);
    M5.Display.drawLine(cx, ly + 8, cx, ly + LEVER_SIZE - 8, TFT_DARKGREY);
    M5.Display.drawLine(lx + 8, cy, lx + LEVER_SIZE - 8, cy, TFT_DARKGREY);
    M5.Display.setTextColor(TFT_DARKGREY);
    M5.Display.setTextSize(2);
    M5.Display.setCursor(lx + 4, ly + 4);
    M5.Display.printf("SET%d", s + 1);
  } else {
    M5.Display.fillRect(lx + 1, ly + 1, LEVER_SIZE - 2, LEVER_SIZE - 2, TFT_BLACK);
    M5.Display.drawLine(cx, ly + 8, cx, ly + LEVER_SIZE - 8, TFT_DARKGREY);
    M5.Display.drawLine(lx + 8, cy, lx + LEVER_SIZE - 8, cy, TFT_DARKGREY);
  }

  // 描画はタッチ変位そのまま(右=正、上=正)
  int range = LEVER_SIZE / 2 - 36;
  int nx = cx + (int)(servoAngle[chLR] * range / 90.0f);
  int ny = cy - (int)(servoAngle[chUD] * range / 90.0f);
  M5.Display.fillCircle(nx, ny, 30, TFT_CYAN);

  M5.Display.fillRect(lx, ly - 30, LEVER_SIZE, 28, TFT_BLACK);
  M5.Display.setTextColor(TFT_CYAN);
  M5.Display.setTextSize(2);
  M5.Display.setCursor(lx + 4, ly - 26);
  M5.Display.printf("LR:%4d  UD:%4d", servoAngle[chLR], servoAngle[chUD]);
}

// 旋回スライダ (横、上部に配置)
void drawTwist(int s, bool full) {
  int tx = TWIST_X(s), ty = TWIST_Y;
  int chTW = s * 3;

  if (full) {
    M5.Display.fillRect(tx, ty, TWIST_W, TWIST_H, TFT_BLACK);
    M5.Display.fillRoundRect(tx, ty + TWIST_H/2 - 8, TWIST_W, 16, 4, TFT_DARKGREY);
    M5.Display.setTextColor(TFT_DARKGREY);
    M5.Display.setTextSize(2);
    M5.Display.setCursor(tx + 4, ty + 4);
    M5.Display.print("TWIST");
  } else {
    M5.Display.fillRect(tx, ty, TWIST_W, TWIST_H, TFT_BLACK);
    M5.Display.fillRoundRect(tx, ty + TWIST_H/2 - 8, TWIST_W, 16, 4, TFT_DARKGREY);
  }

  // ハンドル位置: angle -90(左)~+90(右)
  float norm = (servoAngle[chTW] + 90.0f) / 180.0f;
  int hx = tx + (int)(norm * (TWIST_W - TWIST_H));
  M5.Display.fillRoundRect(hx, ty, TWIST_H, TWIST_H, 8, TFT_ORANGE);

  M5.Display.setTextColor(TFT_ORANGE);
  M5.Display.setTextSize(2);
  M5.Display.setCursor(tx + TWIST_W / 2 - 24, ty + TWIST_H + 4);
  M5.Display.printf("%4d", servoAngle[chTW]);
}

void drawAll() {
  M5.Display.fillScreen(TFT_BLACK);
  drawTabs(false, false);
  // 中央区切り線
  M5.Display.drawLine(SET_W, TAB_H, SET_W, SCREEN_H, TFT_DARKGREY);
  for (int s = 0; s < 2; s++) {
    drawLever(s, true);
    drawTwist(s, true);
  }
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

// --- タッチ処理 ---
// touchZone: 0=なし, 1=レバー(セット0), 2=レバー(セット1), 3=旋回(セット0), 4=旋回(セット1)
static int   touchZone  = 0;
static int   touchStartX = 0, touchStartY = 0;

// タッチ離脱時にゼロ復帰
void resetSet(int s) {
  for (int c = s * 3; c < s * 3 + 3; c++) {
    servoAngle[c] = 0;
    setServo(c, 0);
  }
  drawLever(s, false);
  drawTwist(s, false);
}

void handleTouch() {
  auto t = M5.Touch.getDetail();

  if (t.wasPressed()) {
    touchStartX = t.x;
    touchStartY = t.y;
    // レバー判定
    for (int s = 0; s < 2; s++) {
      int lx = LEVER_X(s), ly = LEVER_Y;
      if (t.x >= lx && t.x <= lx + LEVER_SIZE && t.y >= ly && t.y <= ly + LEVER_SIZE) {
        touchZone = 1 + s;
        return;
      }
      if (t.x >= TWIST_X(s) && t.x <= TWIST_X(s) + TWIST_W && t.y >= TWIST_Y && t.y <= TWIST_Y + TWIST_H + 24) {
        touchZone = 3 + s;
        return;
      }
    }
    touchZone = 0;
    return;
  }

  if (t.wasReleased()) {
    if (touchZone >= 1 && touchZone <= 2) resetSet(touchZone - 1);
    else if (touchZone >= 3 && touchZone <= 4) {
      int s = touchZone - 3;
      servoAngle[s * 3] = 0;
      setServo(s * 3, 0);
      drawTwist(s, false);
    }
    touchZone = 0;
    return;
  }

  if (!t.isPressed() || touchZone == 0) return;

  int dx = t.x - touchStartX;  // 右が正
  int dy = touchStartY - t.y;  // 上が正

  if (touchZone <= 2) {
    int s = touchZone - 1;
    int chLR = s * 3 + 1, chUD = s * 3 + 2;
    // LEVER_SIZE/2 ピクセルで 90度
    int8_t aLR = (int8_t)constrain(dx * 90.0f / (LEVER_SIZE / 2), -90, 90);
    int8_t aUD = (int8_t)constrain(dy * 90.0f / (LEVER_SIZE / 2), -90, 90);
    bool changed = (aLR != servoAngle[chLR] || aUD != servoAngle[chUD]);
    servoAngle[chLR] = aLR;
    servoAngle[chUD] = aUD;
    if (changed) { setServo(chLR, -aLR); setServo(chUD, aUD); drawLever(s, false); }  // LRはサーボ方向反転
  } else {
    int s = touchZone - 3;
    int chTW = s * 3;
    // 旋回は横スライダ: 右が正
    int8_t aTW = (int8_t)constrain(dx * 90.0f / (TWIST_W / 2), -90, 90);
    if (aTW != servoAngle[chTW]) {
      servoAngle[chTW] = aTW;
      setServo(chTW, -aTW);  // 旋回サーボ方向反転
      drawTwist(s, false);
    }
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
