#pragma once
#include <esp_now.h>
#include <WiFi.h>
#include <esp_mac.h>

// --- パケット定義 ---
struct ImuPacket {
    float roll;
    float pitch;
    float yaw;
};

struct CmdPacket {
    uint8_t cmd;  // 0x01=キャリブレーション
};

// --- IMUデバイス管理 ---
#define MAX_IMU 3

enum ImuRole { ROLE_NONE = 0, ROLE_BASE, ROLE_ARM, ROLE_HAND };
const char* roleNames[] = { "未割当", "ベース", "アーム", "ハンド" };

struct ImuDevice {
    uint8_t  mac[6];
    ImuRole  role;
    ImuPacket data;
    uint32_t lastSeen;
    bool     active;
};

ImuDevice imuDevices[MAX_IMU];
int imuCount = 0;

// --- ESP-NOW 受信コールバック ---
static void (*onImuReceived)(int idx) = nullptr;

void espnowOnReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
    if (len != sizeof(ImuPacket)) return;

    // 既知デバイスか確認
    int idx = -1;
    for (int i = 0; i < imuCount; i++) {
        if (memcmp(imuDevices[i].mac, info->src_addr, 6) == 0) {
            idx = i;
            break;
        }
    }

    // 新規デバイス
    if (idx == -1) {
        if (imuCount >= MAX_IMU) return;
        idx = imuCount++;
        memcpy(imuDevices[idx].mac, info->src_addr, 6);
        imuDevices[idx].role   = ROLE_NONE;
        imuDevices[idx].active = true;
        Serial.printf("New IMU[%d]: %02X:%02X:%02X:%02X:%02X:%02X\n", idx,
            info->src_addr[0], info->src_addr[1], info->src_addr[2],
            info->src_addr[3], info->src_addr[4], info->src_addr[5]);
    }

    memcpy(&imuDevices[idx].data, data, sizeof(ImuPacket));
    imuDevices[idx].lastSeen = millis();

    if (onImuReceived) onImuReceived(idx);
}

// --- コマンド送信 ---
void sendCmd(int idx, uint8_t cmd) {
    if (idx < 0 || idx >= imuCount) return;
    CmdPacket pkt = { cmd };

    // Peerに未登録なら登録
    if (!esp_now_is_peer_exist(imuDevices[idx].mac)) {
        esp_now_peer_info_t peer = {};
        memcpy(peer.peer_addr, imuDevices[idx].mac, 6);
        peer.channel = 0;
        peer.encrypt = false;
        esp_now_add_peer(&peer);
    }
    esp_now_send(imuDevices[idx].mac, (uint8_t*)&pkt, sizeof(pkt));
}

// --- ESP-NOW 初期化 ---
void initEspNow(void (*callback)(int)) {
    onImuReceived = callback;
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    esp_now_init();
    esp_now_register_recv_cb(espnowOnReceive);

    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    Serial.printf("Tab5 MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
        mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}
