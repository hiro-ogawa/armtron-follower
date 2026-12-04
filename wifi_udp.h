#pragma once

#define WIFI_SSID       "ARMTRON"
#define WIFI_PASS       "desktop144"

#define UDP_IMU_PORT    12345   // AtomS3R -> Tab5
#define UDP_SYNC_PORT   12346   // Tab5 -> AtomS3R (時刻同期ブロードキャスト)
#define SYNC_INTERVAL   1000    // ms

// --- パケット定義 ---
struct ImuPacket {
    uint32_t timestamp;
    float roll;
    float pitch;
    float yaw;
};

struct TimeSyncPacket {
    uint32_t ms;
};

struct CmdPacket {
    uint8_t cmd;   // 0x01=キャリブレーション
    uint8_t target; // 0xFF=全台, 0-2=個別
};
