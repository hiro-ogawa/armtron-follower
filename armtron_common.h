#pragma once
#include "armtron_credentials.h"
#define UDP_IMU_PORT   12345
#define UDP_SYNC_PORT  12346
#define SYNC_INTERVAL  1000    // ms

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
    uint8_t cmd;    // 0x01=キャリブレーション
    uint8_t target; // 0xFF=全台, 0-2=個別
};
