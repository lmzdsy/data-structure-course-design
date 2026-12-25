#pragma once

#include "DynamicStack.h"
#include "ParkingTypes.h"

#include <iostream>

namespace parking {

// 本类模拟的是地下“尽头式单车道”，不是整个标准地下车库。
// 该车道不能超车和掉头，车辆按进入顺序向里排列，因此使用后进先出的栈。
// 中间车辆离场时，程序假设入口附近存在临时调车缓冲区：
// 把外侧车辆暂存到辅助栈，目标车辆离开后再按原顺序放回。
class UndergroundStack {
public:
    explicit UndergroundStack(int capacity);

    bool push(const Vehicle& vehicle);
    bool removeByPlate(const char* plate, Vehicle& removed, int& movedCount);
    bool rename(const char* oldPlate, const char* newPlate);
    bool contains(const char* plate) const;
    const Vehicle* find(const char* plate) const;

    bool empty() const;
    bool full() const;
    int size() const;
    int capacity() const;

    void printTopToBottom(std::ostream& out) const;
    const Vehicle& atFromBottom(int index) const;
    void saveBottomToTop(std::ostream& out) const;
    void writeHtml(std::ostream& out) const;
    void clear();

private:
    DynamicStack<Vehicle> stack_;
};

}  // namespace parking

