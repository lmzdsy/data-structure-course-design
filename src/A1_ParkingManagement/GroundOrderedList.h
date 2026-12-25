#pragma once

#include "ParkingTypes.h"

#include <iostream>

namespace parking {

// 地上车辆按车牌升序保存在链表中，形成有序表。
// 同时保留车辆所在的入口和车位号，便于直接驶离。
class GroundOrderedList {
public:
    GroundOrderedList();
    ~GroundOrderedList();

    GroundOrderedList(const GroundOrderedList&) = delete;
    GroundOrderedList& operator=(const GroundOrderedList&) = delete;

    bool insert(const Vehicle& vehicle);
    bool remove(const char* plate, Vehicle& removed);
    bool rename(const char* oldPlate, const char* newPlate);
    const Vehicle* find(const char* plate) const;
    const Vehicle* findBySlot(char gate, int slotId) const;
    bool contains(const char* plate) const;

    int size() const;
    bool empty() const;

    void print(std::ostream& out) const;
    void saveToStream(std::ostream& out) const;
    void writeHtmlCards(std::ostream& out) const;
    void clear();

private:
    struct Node {
        Vehicle vehicle;
        Node* next;

        explicit Node(const Vehicle& value) : vehicle(value), next(nullptr) {}
    };

    Node* head_;
    int size_;
};

}  // namespace parking

