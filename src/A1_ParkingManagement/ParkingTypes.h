#pragma once

#include <cstring>

namespace parking {

// 所有成员共享的基础常量。A 类题目不使用 STL 容器，因此使用定长数组。
const int kMaxPlateLength = 16;
const int kMaxGateNameLength = 8;

struct Vehicle {
    char plate[kMaxPlateLength];
    char gate;                 // 入口方向：N 表示北口，S 表示南口，U 表示地下通道。
    char level;                // G 表示地上，U 表示地下，W 表示仍在等待。
    int slotId;                // 地上车位号；地下和等待车辆使用 0。
    int requestMinute;         // 到达停车场的时间。
    int entryMinute;           // 真正停入车位的时间。

    Vehicle();
};

struct ParkingConfig {
    int northGroundCapacity;
    int southGroundCapacity;
    int undergroundCapacity;
    int waitingLaneCapacity;
    int freeMinutes;
    int groundHourlyFeeFen;
    int undergroundHourlyFeeFen;

    ParkingConfig();
};

// 将输入统一转成大写，并检查是否只包含数字和英文字母。
bool normalizePlate(const char* source, char* destination, int destinationSize);
bool isValidPlate(const char* plate);
void copyText(char* destination, int destinationSize, const char* source);
void formatClock(int minuteOfDay, char* buffer, int bufferSize);

}  // namespace parking

