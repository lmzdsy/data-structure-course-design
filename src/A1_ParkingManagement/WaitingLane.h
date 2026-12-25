#pragma once

#include "Queue.h"
#include "ParkingTypes.h"

#include <iostream>

namespace parking {

// 地上入口前的单车道等待通道。队列保证先到先服务，同时允许急事车辆中途离开。
class WaitingLane {
public:
    explicit WaitingLane(char gate = 'N', int capacity = 8);

    bool enqueue(const Vehicle& vehicle);
    bool dequeue(Vehicle& vehicle);
    bool front(Vehicle& vehicle) const;
    bool cancel(const char* plate, Vehicle& removed);
    bool rename(const char* oldPlate, const char* newPlate);
    bool contains(const char* plate) const;
    const Vehicle* find(const char* plate) const;

    bool empty() const;
    bool full() const;
    int size() const;
    int capacity() const;
    char gate() const;

    void print(std::ostream& out, int currentMinute) const;
    void saveToStream(std::ostream& out) const;
    void writeHtml(std::ostream& out, int currentMinute) const;

private:
    char gate_;
    Queue<Vehicle> queue_;
};

}  // namespace parking

