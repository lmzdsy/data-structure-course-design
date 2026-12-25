#include "ParkingLotSystem.h"
#include "ScoreBST.h"

#include <iostream>

using namespace parking;
using namespace scorechart;

namespace {

void expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "Liu integration test failed: " << message << '\n';
        std::exit(1);
    }
}

}  // namespace

// 组长验收：A1主控集成和B8统计集成。
int main() {
    ParkingConfig config;
    config.northGroundCapacity = 1;
    config.southGroundCapacity = 1;
    config.undergroundCapacity = 2;
    config.waitingLaneCapacity = 2;

    ParkingLotSystem parking(config);
    char message[200];
    expect(parking.enterVehicle("LIU001", 'N', 0, message, 200), "enter LIU001");
    expect(parking.enterVehicle("LIU002", 'S', 1, message, 200), "enter LIU002");
    expect(parking.enterVehicle("LIU003", 'N', 2, message, 200),
           "LIU003 enters underground after ground is full");
    expect(parking.enterVehicle("LIU004", 'S', 3, message, 200),
           "LIU004 enters underground");
    expect(parking.enterVehicle("LIU005", 'N', 4, message, 200),
           "LIU005 waits after ground and underground are full");
    expect(parking.waitingCount() == 1, "one waiting car");

    Vehicle removed;
    int duration = 0;
    int fee = 0;
    expect(parking.exitVehicle("LIU001", 20, removed, duration, fee, message, 200),
           "exit ground car");
    expect(fee == 600, "ground fee");
    expect(parking.waitingCount() == 0, "waiting car dispatched");

    ScoreBST scores;
    scores.add(90);
    scores.add(80);
    scores.add(90);
    expect(scores.totalCount() == 3, "score integration count");
    expect(scores.frequency(90) == 2, "score integration frequency");

    std::cout << "LIU_ACCEPTANCE_PASS\n";
    return 0;
}

