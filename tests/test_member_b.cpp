#include "GroundOrderedList.h"
#include "ScoreBST.h"
#include "UndergroundStack.h"

#include <iostream>
#include <string>

using namespace parking;
using namespace scorechart;

namespace {

void expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "Member B test failed: " << message << '\n';
        std::exit(1);
    }
}

Vehicle makeVehicle(const char* plate, char level) {
    Vehicle vehicle;
    copyText(vehicle.plate, kMaxPlateLength, plate);
    vehicle.level = level;
    vehicle.gate = level == 'U' ? 'U' : 'N';
    vehicle.entryMinute = 10;
    return vehicle;
}

}  // namespace

// 组员B验收：地下栈、辅助栈取车、有序表和STL统计树。
int main() {
    UndergroundStack stack(4);
    expect(stack.push(makeVehicle("STACKA", 'U')), "stack A");
    expect(stack.push(makeVehicle("STACKB", 'U')), "stack B");
    expect(stack.push(makeVehicle("STACKC", 'U')), "stack C");

    Vehicle removed;
    int moved = 0;
    expect(stack.removeByPlate("STACKB", removed, moved), "remove middle stack car");
    expect(moved == 1, "one upper car moved");
    expect(stack.size() == 2, "stack size after removal");

    GroundOrderedList ground;
    Vehicle groundA = makeVehicle("ORDERC", 'G');
    groundA.slotId = 1;
    Vehicle groundB = makeVehicle("ORDERA", 'G');
    groundB.slotId = 2;
    Vehicle groundC = makeVehicle("ORDERB", 'G');
    groundC.slotId = 3;
    expect(ground.insert(groundA), "insert ORDERC");
    expect(ground.insert(groundB), "insert ORDERA");
    expect(ground.insert(groundC), "insert ORDERB");
    expect(std::string(ground.findBySlot('N', 2)->plate) == "ORDERA",
           "find ordered-list node by slot");

    ScoreBST tree;
    expect(tree.add(90) && tree.add(80) && tree.add(90), "add score samples");
    expect(tree.totalCount() == 3, "score count");
    expect(tree.frequency(90) == 2, "score frequency");
    expect(tree.removeOne(90), "remove one score");
    expect(tree.frequency(90) == 1, "score frequency after delete");

    std::cout << "MEMBER_B_ACCEPTANCE_PASS\n";
    return 0;
}

