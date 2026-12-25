#include "FeePolicy.h"
#include "ParkingLotSystem.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <iostream>

using namespace parking;

// Test_A1 直接链接 A-1 核心源码，不经过菜单。
// 这样能单独定位数据结构或业务逻辑错误；主程序测试负责验证完整输入输出流程。
namespace {

void expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "测试失败: " << message << '\n';
        std::exit(1);
    }
}

}  // namespace

int main() {
    // 使用小容量配置，方便在少量车辆内覆盖“地上满、地下满、等待”三种边界。
    ParkingConfig config;
    config.northGroundCapacity = 2;
    config.southGroundCapacity = 2;
    config.undergroundCapacity = 2;
    config.waitingLaneCapacity = 2;
    config.freeMinutes = 15;
    config.groundHourlyFeeFen = 600;
    config.undergroundHourlyFeeFen = 400;

    ParkingLotSystem system(config);
    char message[160];

    std::cout << "STAGE enter\n" << std::flush;
    // 先填满南北两个地上区，之后两辆进入地下，TESTG 只能进入等待队列。
    expect(system.enterVehicle("TESTA", 'N', 10, message, 160), "TESTA 入场");
    expect(system.enterVehicle("TESTB", 'N', 11, message, 160), "TESTB 入场");
    expect(system.enterVehicle("TESTC", 'N', 12, message, 160),
           "TESTC 在北区满后停入南区地上");
    expect(system.enterVehicle("TESTD", 'S', 13, message, 160), "TESTD 入场");
    expect(system.enterVehicle("TESTE", 'S', 14, message, 160),
           "TESTE 在两个地上区满后进入地下");
    expect(system.enterVehicle("TESTF", 'S', 15, message, 160),
           "TESTF 进入地下");
    expect(system.enterVehicle("TESTG", 'N', 16, message, 160), "TESTG 进入等待");
    expect(system.waitingCount() == 1, "等待车辆数量为 1");
    // '!' 不是字母或数字，必须被 ParkingTypes 的合法性检查拒绝。
    expect(!system.enterVehicle("bad!", 'N', 17, message, 160), "非法车牌被拒绝");

    std::cout << "STAGE exit-ground\n" << std::flush;
    Vehicle removed;
    int duration = 0;
    int fee = 0;
    system.setClock(40);
    // TESTA 停车 30 分钟，超过 15 分钟免费时长，按地上 6 元/小时收费。
    // 离场后空出北区车位，等待中的 TESTG 应立即补位。
    expect(system.exitVehicle("TESTA", 40, removed, duration, fee, message, 160),
           "TESTA 离场");
    expect(std::strcmp(removed.plate, "TESTA") == 0, "离场车辆正确");
    expect(duration == 30, "停车时长计算正确");
    expect(fee == 600, "地上停车计费正确");
    expect(system.waitingCount() == 0, "空出车位后等待车辆自动入场");

    std::cout << "STAGE exit-underground\n" << std::flush;
    // TESTE 位于地下栈底，上面还有 TESTF。
    // UndergroundStack 必须先弹出 TESTF，再删除 TESTE，最后恢复 TESTF。
    expect(system.exitVehicle("TESTE", 50, removed, duration, fee, message, 160),
           "非栈顶地下车辆可离场");
    expect(std::strcmp(removed.plate, "TESTE") == 0, "地下车辆离场正确");
    expect(system.totalRelocated() == 1, "地下车辆临时移动次数正确");

    std::cout << "STAGE save\n" << std::flush;
    // 保存后新建另一个停车场对象，用文件恢复其状态，
    // 验证保存格式不只记录车辆，还保存了区域和车位关系。
    expect(system.saveState("test_a1_state.tmp"), "状态保存");
    std::cout << "STAGE load\n" << std::flush;
    ParkingLotSystem loaded(config);
    expect(loaded.loadState("test_a1_state.tmp", message, 160), "状态载入");
    expect(loaded.groundNorthCount() == system.groundNorthCount(), "载入后北区数量一致");
    expect(loaded.undergroundCount() == system.undergroundCount(), "载入后地下数量一致");
    expect(system.exportDashboard("test_a1_visual.tmp.html"), "可视化看板导出");

    std::remove("test_a1_state.tmp");
    std::remove("test_a1_visual.tmp.html");
    std::cout << "A1_CORE_TESTS_PASS\n";
    return 0;
}

