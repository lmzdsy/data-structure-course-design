#include "ParkingLotSystem.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <iostream>
#include <limits>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

using namespace parking;

// 本文件只负责命令行界面：
// - 显示菜单；
// - 接收用户输入；
// - 调用 ParkingLotSystem 的公共接口；
// - 把返回值转换成用户能看懂的文本。
// 真正的停车场业务不写在这里。
namespace {

// Windows 控制台默认可能使用 GBK 代码页，切换到 UTF-8 后中文菜单和车牌提示
// 才不会显示成乱码。
void configureConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

// 当 cin 读取整数失败时，输入流会进入错误状态。
// 必须先 clear() 清除错误标志，再忽略这一行剩余字符。
void clearInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

// 菜单编号与 main() 中的 switch case 一一对应。
// 新增业务时应同时修改菜单、case 分支和 ParkingLotSystem 接口。
void printMenu() {
    std::cout << "\n========== A-1 立体化停车场管理 ==========\n"
              << " 1. 手动车辆入场\n"
              << " 2. 车辆离场并计费\n"
              << " 3. 按车牌查询车辆\n"
              << " 4. 修改车辆车牌\n"
              << " 5. 等待车辆取消/急事离开\n"
              << " 6. 设置或推进虚拟时间\n"
              << " 7. 随机生成一批业务\n"
              << " 8. 从文件批量入场\n"
              << " 9. 载入演示数据\n"
              << "10. 查看停车场状态\n"
              << "11. 查看统计与性能数据\n"
              << "12. 保存当前状态\n"
              << "13. 载入保存状态\n"
              << "14. 导出停车场可视化看板(HTML)\n"
              << " 0. 退出\n"
              << "请选择: ";
}

// 入口只接受 N 或 S；toupper 让用户输入小写 n/s 也能正常使用。
char readGate() {
    char gate;
    std::cout << "入口方向(N北/S南): ";
    std::cin >> gate;
    gate = static_cast<char>(std::toupper(static_cast<unsigned char>(gate)));
    return gate;
}

// Vehicle 中同时保存到达时间和入场时间：
// - 等待车辆看 requestMinute；
// - 已停车辆看 entryMinute。
// 这样排队时间不会被误算成停车收费时间。
void printVehicle(const Vehicle* vehicle, int currentMinute) {
    if (vehicle == nullptr) {
        std::cout << "未找到车辆。\n";
        return;
    }
    char clockText[16];
    formatClock(vehicle->entryMinute, clockText, 16);
    std::cout << "车牌: " << vehicle->plate
              << " | 状态: " << (vehicle->level == 'G' ? "地上" :
                                 vehicle->level == 'U' ? "地下" : "等待")
              << " | 入口/方向: " << vehicle->gate
              << " | 车位: ";
    if (vehicle->slotId == 0) {
        std::cout << "无";
    } else {
        std::cout << vehicle->slotId;
    }
    std::cout
              << " | 入场/到达: " << clockText;
    if (vehicle->level == 'G' || vehicle->level == 'U') {
        std::cout << " | 已停 " << currentMinute - vehicle->entryMinute << " 分钟";
    } else {
        std::cout << " | 已等待 " << currentMinute - vehicle->requestMinute << " 分钟";
    }
    std::cout << '\n';
}


// 使用标准随机数生成不同车牌、入口和业务数据。
// 生成前查询车牌是否已存在，避免随机值重复导致入场失败。
void randomBatch(ParkingLotSystem& system) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    for (int i = 0; i < 10; ++i) {
        char plate[kMaxPlateLength];
        do {
            std::snprintf(plate, kMaxPlateLength, "R%06d",
                          std::rand() % 1000000);
        } while (system.queryVehicle(plate) != nullptr);

        const char gate = (std::rand() % 2 == 0) ? 'N' : 'S';
        char message[128];
        system.enterVehicle(plate, gate, system.clock(), message, 128);
        std::cout << plate << ": " << message << '\n';
        system.advanceClock(2);
    }
}

}  // namespace

int main() {
    configureConsole();

    // 整个程序只创建一个停车场对象，所有菜单操作都修改这个对象的状态。
    ParkingLotSystem system;

    bool running = true;
    while (running) {
        printMenu();
        int choice = -1;

        // 输入非数字时不能让程序卡死。clearInput() 清掉错误输入后重新显示菜单。
        if (!(std::cin >> choice)) {
            clearInput();
            std::cout << "请输入数字菜单项。\n";
            continue;
        }

        switch (choice) {
            case 1: {
                // 手动入场：车牌和入口由用户提供，时间使用当前虚拟时间。
                char plate[32];
                std::cout << "车牌(5-12位字母数字): ";
                std::cin >> plate;
                const char gate = readGate();
                char message[160];
                if (system.enterVehicle(plate, gate, system.clock(), message, 160)) {
                    std::cout << message << '\n';
                } else {
                    std::cout << "入场失败: " << message << '\n';
                }
                break;
            }
            case 2: {
                // 离场：业务函数通过输出参数返回车辆、时长和费用。
                char plate[32];
                std::cout << "离场车牌: ";
                std::cin >> plate;
                Vehicle removed;
                int duration = 0;
                int fee = 0;
                char message[160];
                if (system.exitVehicle(plate, system.clock(), removed, duration, fee,
                                       message, 160)) {
                    std::cout << message << '\n';
                } else {
                    std::cout << "离场失败: " << message << '\n';
                }
                break;
            }
            case 3: {
                char plate[32];
                std::cout << "查询车牌: ";
                std::cin >> plate;
                printVehicle(system.queryVehicle(plate), system.clock());
                break;
            }
            case 4: {
                char oldPlate[32];
                char newPlate[32];
                std::cout << "原车牌: ";
                std::cin >> oldPlate;
                std::cout << "新车牌: ";
                std::cin >> newPlate;
                std::cout << (system.renameVehicle(oldPlate, newPlate)
                                  ? "修改成功。\n"
                                  : "修改失败：车牌格式错误、目标已存在或车辆不存在。\n");
                break;
            }
            case 5: {
                // 取消等待与正式离场不同：不产生停车费用。
                char plate[32];
                std::cout << "取消等待的车牌: ";
                std::cin >> plate;
                Vehicle removed;
                if (system.cancelWaiting(plate, removed)) {
                    std::cout << "车辆 " << removed.plate << " 已从等待通道直接离开。\n";
                } else {
                    std::cout << "未找到等待车辆。\n";
                }
                break;
            }
            case 6: {
                // 虚拟时间用于演示跨时段计费，不需要真的等待。
                std::cout << "1. 设置时间  2. 推进分钟数: ";
                int mode = 0;
                std::cin >> mode;
                if (mode == 1) {
                    int hour = 0;
                    int minute = 0;
                    std::cout << "输入 HH MM: ";
                    std::cin >> hour >> minute;
                    system.setClock(hour * 60 + minute);
                    std::cout << "时间已设置。\n";
                } else {
                    int minutes = 0;
                    std::cout << "推进分钟数: ";
                    std::cin >> minutes;
                    system.advanceClock(minutes);
                    std::cout << "时间已推进。\n";
                }
                break;
            }
            case 7:
                randomBatch(system);
                break;
            case 8: {
                // 批量文件每行两个字段：车牌 入口方向。
                char fileName[128];
                std::cout << "批量入场文件路径: ";
                std::cin >> fileName;
                char message[160];
                system.loadBatchEntries(fileName, message, 160);
                std::cout << message << '\n';
                break;
            }
            case 9:
                system.seedDemoData();
                std::cout << "演示数据已载入。\n";
                break;
            case 10:
                system.display(std::cout);
                break;
            case 11:
                system.displayStatistics(std::cout);
                break;
            case 12: {
                // 保存状态时允许用户直接回车使用默认文件名。
                char fileName[128] = "parking_state.txt";
                std::cout << "保存文件路径[" << fileName << "]: ";
                clearInput();
                std::cin.getline(fileName, 128);
                if (fileName[0] == '\0') {
                    copyText(fileName, 128, "parking_state.txt");
                }
                std::cout << (system.saveState(fileName) ? "保存成功。\n" : "保存失败。\n");
                break;
            }
            case 13: {
                char fileName[128];
                std::cout << "状态文件路径: ";
                std::cin >> fileName;
                char message[160];
                std::cout << (system.loadState(fileName, message, 160)
                                  ? "载入成功。\n"
                                  : "载入失败。\n");
                std::cout << message << '\n';
                break;
            }
            case 14: {
                // 可视化文件是当前状态快照，导出后再用浏览器打开。
                char fileName[128] = "parking_visual.html";
                std::cout << "可视化文件路径[" << fileName << "]: ";
                clearInput();
                std::cin.getline(fileName, 128);
                if (fileName[0] == '\0') {
                    copyText(fileName, 128, "parking_visual.html");
                }
                if (system.exportDashboard(fileName)) {
                    std::cout << "可视化看板已生成：" << fileName
                              << "。请用浏览器打开。\n";
                } else {
                    std::cout << "可视化文件生成失败。\n";
                }
                break;
            }
            case 0:
                running = false;
                break;
            default:
                std::cout << "无效菜单项。\n";
                break;
        }
    }

    std::cout << "程序结束。\n";
    return 0;
}

