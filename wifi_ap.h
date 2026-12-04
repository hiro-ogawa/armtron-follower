#pragma once
#include <WiFi.h>
#include <WiFiUdp.h>
#include <esp_mac.h>
#include "armtron_common.h"

// --- IMUデバイス管理 ---
#define MAX_IMU 3

enum ImuRole { ROLE_NONE = 0, ROLE_BASE, ROLE_ARM, ROLE_HAND };
const char* roleNames[] = { "未割当", "ベース", "アーム", "ハンド" };

struct ImuDevice {
    IPAddress    ip;
    ImuRole      role;
    ImuPacket    data;
    uint32_t     lastSeen;
    bool         active;
};

ImuDevice imuDevices[MAX_IMU];
int imuCount = 0;

// 前回設定の保存
struct SavedImu { IPAddress ip; ImuRole role; };
static SavedImu savedImu[MAX_IMU];
static int savedCount = 0;

void saveImuSettings() {
    savedCount = imuCount;
    for (int i = 0; i < imuCount; i++) {
        savedImu[i] = { imuDevices[i].ip, imuDevices[i].role };
    }
}

static WiFiUDP udpImu;
static WiFiUDP udpSync;
static void (*onImuReceived)(int idx) = nullptr;

// --- デバイス検索 ---
int findOrAddDevice(IPAddress ip) {
    for (int i = 0; i < imuCount; i++) {
        if (imuDevices[i].ip == ip) return i;
    }
    if (imuCount >= MAX_IMU) return -1;
    int idx = imuCount++;
    imuDevices[idx].ip       = ip;
    imuDevices[idx].role     = ROLE_NONE;
    for (int i = 0; i < savedCount; i++) {
        if (savedImu[i].ip == ip) { imuDevices[idx].role = savedImu[i].role; break; }
    }
    imuDevices[idx].active   = true;
    imuDevices[idx].lastSeen = millis();
    Serial.printf("New IMU[%d]: %s\n", idx, ip.toString().c_str());
    return idx;
}

// --- UDP受信処理 ---
void udpUpdate() {
    int size = udpImu.parsePacket();
    if (size == sizeof(ImuPacket)) {
        ImuPacket pkt;
        udpImu.read((uint8_t*)&pkt, sizeof(pkt));
        int idx = findOrAddDevice(udpImu.remoteIP());
        if (idx < 0) return;
        imuDevices[idx].data     = pkt;
        imuDevices[idx].lastSeen = millis();
        if (onImuReceived) onImuReceived(idx);
    }
}

// --- 時刻同期ブロードキャスト ---
void sendTimeSync() {
    static uint32_t lastSync = 0;
    if (millis() - lastSync < SYNC_INTERVAL) return;
    lastSync = millis();
    TimeSyncPacket pkt = { millis() };
    udpSync.beginPacket(IPAddress(192, 168, 4, 255), UDP_SYNC_PORT);
    udpSync.write((uint8_t*)&pkt, sizeof(pkt));
    udpSync.endPacket();
}

// --- コマンド送信 ---
void sendCmd(int idx, uint8_t cmd) {
    if (idx < 0 || idx >= imuCount) return;
    CmdPacket pkt = { cmd, (uint8_t)idx };
    udpSync.beginPacket(imuDevices[idx].ip, UDP_SYNC_PORT);
    udpSync.write((uint8_t*)&pkt, sizeof(pkt));
    udpSync.endPacket();
}

// --- WiFi AP + UDP 初期化 ---
void initWiFiAP(void (*callback)(int)) {
    onImuReceived = callback;
    WiFi.softAP(WIFI_SSID, WIFI_PASS);
    Serial.printf("AP: %s  IP: %s\n", WIFI_SSID, WiFi.softAPIP().toString().c_str());

    udpImu.begin(UDP_IMU_PORT);
    udpSync.begin(UDP_SYNC_PORT);
}
