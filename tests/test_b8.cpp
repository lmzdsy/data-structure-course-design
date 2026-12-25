#include "ScoreBST.h"
#include "BarChartRenderer.h"

#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>

using namespace scorechart;

// Test_B8 直接测试 ScoreBST，不依赖菜单输入。
// 测试数据同时覆盖频数、非法范围、平均数、中位数和删除操作。
namespace {

void expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "测试失败: " << message << '\n';
        std::exit(1);
    }
}

bool near(double left, double right) {
    return std::fabs(left - right) < 1e-9;
}

}  // namespace

int main() {
    // 插入 90、80、90、100：
    // 总分 360，样本数 4，平均数 90；
    // 排序后中间两个数都是 90，所以中位数也是 90。
    ScoreBST tree;
    expect(tree.add(90), "加入 90");
    expect(tree.add(80), "加入 80");
    expect(tree.add(90), "再次加入 90");
    expect(tree.add(100), "加入 100");
    // 输入格式正确不代表业务范围正确，ScoreBST 必须再次检查 0~100。
    expect(!tree.add(101), "拒绝 101");
    expect(!tree.add(-1), "拒绝 -1");

    expect(tree.totalCount() == 4, "总数为 4");
    expect(tree.distinctCount() == 3, "不同分值数为 3");
    expect(tree.frequency(90) == 2, "90 分出现 2 次");
    expect(tree.minScore() == 80 && tree.maxScore() == 100, "最值正确");
    expect(tree.mode() == 90, "众数正确");
    expect(near(tree.average(), 90.0), "平均分正确");
    expect(near(tree.median(), 90.0), "中位数正确");
    expect(near(tree.passRate(60), 100.0), "及格率正确");

    // removeOne 只删除一个样本，90 的频数应从 2 变成 1。
    expect(tree.removeOne(90), "删除一个 90");
    expect(tree.frequency(90) == 1, "删除后频数正确");
    // eraseScore 删除整个分数键，适合“清除某个分值”的业务语义。
    expect(tree.eraseScore(80), "删除 80 的全部记录");
    expect(tree.frequency(80) == 0, "删除后 80 不存在");
    std::string visualMessage;
    expect(BarChartRenderer::saveVisualHtml(tree, "test_b8_visual.tmp.html", visualMessage),
           "可视化 HTML 导出");
    std::remove("test_b8_visual.tmp.html");

    std::cout << "B8_CORE_TESTS_PASS\n";
    return 0;
}

