#pragma once

#include "ParkingTypes.h"

namespace parking {

// 计费模块只关心“区域、停车分钟数、费率”，不负责查找车辆或修改车位。
// 这样调整价格时不需要修改停车场主控逻辑。
class FeePolicy {
public:
    explicit FeePolicy(const ParkingConfig& config);

    // 返回值单位为“分”，避免 float 计算金额时出现 0.3000000004 一类误差。
    // level 为 'G' 表示地上，'U' 表示地下。
    int calculateFeeFen(char level, int durationMinutes) const;

    // 根据区域返回每小时费率。
    int hourlyRateFen(char level) const;

    // 供界面显示免费时长。
    int freeMinutes() const;

private:
    // 保存一份停车配置副本，保证计费模块可以独立工作。
    ParkingConfig config_;
};

}  // namespace parking

