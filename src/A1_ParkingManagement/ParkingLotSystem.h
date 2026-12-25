#pragma once

#include "FeePolicy.h"
#include "GroundOrderedList.h"
#include "ParkingTypes.h"
#include "UndergroundStack.h"
#include "WaitingLane.h"

#include <iostream>

namespace parking {

// 停车场总控类：把各成员负责的数据结构组合成一个完整业务系统。
//
// 阅读顺序建议：
// 1. 先看 enterVehicle()：理解“地上 -> 地下 -> 等待队列”的调度；
// 2. 再看 exitVehicle() 和 dispatchWaiting()：理解离场后如何补位；
// 3. 最后看文件保存和 HTML 导出：理解状态如何持久化、如何展示。
//
// 该类不自己重新实现栈、队列和有序表，而是调用其他成员提供的类。
class ParkingLotSystem {
public:
    explicit ParkingLotSystem(const ParkingConfig& config = ParkingConfig());
    ~ParkingLotSystem();

    // 总控类持有裸指针车位数组和链表节点，复制对象会造成重复释放，
    // 因此明确禁止拷贝，只允许创建一个长期存在的停车场对象。
    ParkingLotSystem(const ParkingLotSystem&) = delete;
    ParkingLotSystem& operator=(const ParkingLotSystem&) = delete;

    // 清空车辆、释放车位并重置统计；用于载入状态前和清空演示。
    void reset();

    // 虚拟时间是停车计费的基础。程序不需要真的等待，可以直接推进分钟数。
    void setClock(int minuteOfDay);
    void advanceClock(int minutes);
    int clock() const;

    // 入场接口。result 返回给调用者显示成功或失败原因。
    // 返回 true 不代表一定停在地上，可能已经进入地下或等待队列。
    bool enterVehicle(const char* plate, char gate, int requestMinute, char* result, int resultSize);

    // 离场接口。removed、durationMinutes、feeFen 是输出参数，
    // 分别返回离场车辆、停车时长和费用。
    bool exitVehicle(const char* plate, int exitMinute, Vehicle& removed, int& durationMinutes,
                     int& feeFen, char* result, int resultSize);

    // 等待车辆因急事离开：只在队列中删除，不产生停车费用。
    bool cancelWaiting(const char* plate, Vehicle& removed);

    // 修改车牌。如果车辆在地上，会先删除旧节点，再按新车牌重新有序插入。
    bool renameVehicle(const char* oldPlate, const char* newPlate);

    // 查询覆盖地上有序表、地下栈以及南北等待队列。
    // 返回的是容器内部车辆副本的地址，后续修改停车场后不要长期保存该指针。
    const Vehicle* queryVehicle(const char* plate) const;

    // 批量入场：每行读取“车牌 入口方向”，内部仍逐辆调用 enterVehicle()。
    bool loadBatchEntries(const char* fileName, char* error, int errorSize);

    // 状态文件保存/载入。loadState() 会先清空当前系统，再重建三类车辆。
    bool saveState(const char* fileName) const;
    bool loadState(const char* fileName, char* error, int errorSize);

    // 生成自包含 HTML 看板，浏览器打开后可以查看车位、队列、地下栈和统计。
    bool exportDashboard(const char* fileName) const;

    // 控制台界面输出函数，不改变业务数据。
    void display(std::ostream& out) const;
    void displayStatistics(std::ostream& out) const;

    // GUI 和测试通过这些只读接口获取统计信息。
    int groundNorthCount() const;
    int groundSouthCount() const;
    int undergroundCount() const;
    int waitingCount() const;
    int totalEntered() const;
    int totalExited() const;
    int totalRevenueFen() const;
    int totalRelocated() const;

    // 生成 16 辆地上车、12 辆地下车和 2 辆等待车，便于现场演示。
    void seedDemoData();

private:
    // 在所有容器和等待队列中检查车牌是否重复。
    bool containsAnywhere(const char* plate) const;

    // 在指定方向的 bool 车位数组中寻找第一个空位，找不到返回 -1。
    int findFreeGroundSlot(char gate) const;

    // 以下三个函数体现停车优先级：地上、地下、等待队列。
    bool parkInGround(const Vehicle& request, int currentMinute);
    bool parkUnderground(const Vehicle& request, int currentMinute);
    bool parkWaitingOrQueue(const Vehicle& request, int currentMinute);

    // 有车辆离场后，检查南北两个等待队首，能停入的车辆立即补位。
    void dispatchWaiting();

    // 根据入口字符选择等待队列，避免主业务代码出现重复分支。
    WaitingLane& laneForGate(char gate);
    const WaitingLane& laneForGate(char gate) const;

    // 配置和费率在构造时确定，后续业务统一使用这两个对象。
    ParkingConfig config_;
    FeePolicy feePolicy_;

    // 三种车辆容器分别对应题目要求的有序表、栈和队列。
    GroundOrderedList ground_;       // 地上车辆，按车牌升序
    UndergroundStack underground_;  // 地下尽头式单车道，后进先出
    WaitingLane northLane_;          // 北入口等待队列
    WaitingLane southLane_;          // 南入口等待队列

    // 地上车位占用表。数组下标 0 对应 1 号车位。
    // 容器负责保存车辆，bool 数组负责快速判断某个车位是否被占用，
    // 两者必须在入场、离场和载入状态时同步修改。
    bool* northSlots_;
    bool* southSlots_;

    // 虚拟时间以“当天零点后的分钟数”保存，例如 480 表示 08:00。
    int clock_;
    int totalEntered_;
    int totalExited_;
    int totalRevenueFen_;
    int totalRelocated_;
};

}  // namespace parking

