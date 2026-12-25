#include "BarChartRenderer.h"
#include "ParkingTypes.h"
#include "ScoreBST.h"

#include <cstdio>
#include <iostream>
#include <string>

using namespace parking;
using namespace scorechart;

namespace {

void expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "Member C test failed: " << message << '\n';
        std::exit(1);
    }
}

}  // namespace

// 组员C验收：车辆合法性校验、图表摘要、CSV和HTML输出。
int main() {
    char normalized[kMaxPlateLength];
    expect(normalizePlate(" ab123 ", normalized, kMaxPlateLength),
           "normalize valid plate");
    expect(std::string(normalized) == "AB123", "plate converted to uppercase");
    expect(!normalizePlate("A-123", normalized, kMaxPlateLength),
           "reject plate with punctuation");
    expect(!normalizePlate("1234", normalized, kMaxPlateLength),
           "reject too-short plate");

    ScoreBST tree;
    const int scores[] = {90, 90, 80, 70, 100, 60};
    for (int score : scores) {
        tree.add(score);
    }
    expect(tree.totalCount() == 6, "sample count");
    expect(tree.distinctCount() == 5, "distinct score count");
    expect(tree.mode() == 90, "mode");

    std::string message;
    expect(BarChartRenderer::saveFrequencyFile(
               tree, "member_c_frequency.tmp.csv", message),
           "save CSV");
    expect(BarChartRenderer::saveVisualHtml(
               tree, "member_c_visual.tmp.html", message),
           "save visual HTML");
    std::remove("member_c_frequency.tmp.csv");
    std::remove("member_c_visual.tmp.html");

    std::cout << "MEMBER_C_ACCEPTANCE_PASS\n";
    return 0;
}

