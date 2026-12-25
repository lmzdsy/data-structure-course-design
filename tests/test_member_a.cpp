#include "Queue.h"
#include "ScoreInput.h"
#include "WaitingLane.h"

#include <iostream>
#include <string>
#include <vector>

using namespace parking;
using namespace scorechart;

namespace {

void expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "Member A test failed: " << message << '\n';
        std::exit(1);
    }
}

Vehicle makeVehicle(const char* plate, int minute) {
    Vehicle vehicle;
    copyText(vehicle.plate, kMaxPlateLength, plate);
    vehicle.level = 'W';
    vehicle.requestMinute = minute;
    return vehicle;
}

}  // namespace

// 组员A验收：环形队列、等待通道取消和成绩输入解析。
int main() {
    Queue<int> queue(2);
    expect(queue.enqueue(10), "first enqueue");
    expect(queue.enqueue(20), "second enqueue");
    expect(!queue.enqueue(30), "full queue rejected");
    int removedNumber = 0;
    expect(queue.removeAt(0, removedNumber) && removedNumber == 10,
           "remove queue head");
    expect(queue.at(0) == 20, "remaining queue order");

    WaitingLane lane('N', 3);
    expect(lane.enqueue(makeVehicle("WAIT001", 1)), "enqueue WAIT001");
    expect(lane.enqueue(makeVehicle("WAIT002", 2)), "enqueue WAIT002");
    expect(lane.enqueue(makeVehicle("WAIT003", 3)), "enqueue WAIT003");
    Vehicle removedVehicle;
    expect(lane.cancel("WAIT002", removedVehicle), "cancel middle waiter");
    expect(lane.size() == 2, "waiter count after cancel");
    Vehicle frontVehicle;
    expect(lane.front(frontVehicle), "read waiting front");
    expect(std::string(frontVehicle.plate) == "WAIT001", "waiting order preserved");

    std::vector<int> scores;
    std::vector<int> invalid;
    expect(ScoreInput::parseLine("90, 80，75", scores, invalid),
           "parse Chinese and English commas");
    expect(scores.size() == 3, "three scores parsed");
    expect(invalid.empty(), "no invalid token");

    std::cout << "MEMBER_A_ACCEPTANCE_PASS\n";
    return 0;
}

