#include "FeePolicy.h"

namespace parking {

// 构造时复制费率配置。ParkingConfig 很小，复制比长期保存引用更安全。
FeePolicy::FeePolicy(const ParkingConfig& config) : config_(config) {}

int FeePolicy::calculateFeeFen(char level, int durationMinutes) const {
    // 免费时长内不收费，包括恰好等于免费时长的边界情况。
    if (durationMinutes <= config_.freeMinutes) {
        return 0;
    }

    // 只对超过免费时长的部分收费。
    const int chargedMinutes = durationMinutes - config_.freeMinutes;

    // 整数向上取整公式：ceil(a / 60) = (a + 59) / 60。
    // 例如 61 分钟得到 2 小时；120 分钟得到 2 小时。
    const int hours = (chargedMinutes + 59) / 60;  // 不足一小时按一小时计。
    return hours * hourlyRateFen(level);
}

int FeePolicy::hourlyRateFen(char level) const {
    // 地下停车费率单独配置；传入其他字符时按地上费率处理。
    return level == 'U' ? config_.undergroundHourlyFeeFen : config_.groundHourlyFeeFen;
}

int FeePolicy::freeMinutes() const {
    return config_.freeMinutes;
}

}  // namespace parking

