#include "BarChartRenderer.h"
#include "ScoreBST.h"
#include "ScoreInput.h"

#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

using namespace scorechart;

// B-8 主菜单负责协调三个成员模块：
// ScoreInput 读取和清洗成绩，ScoreBST 保存频数并计算统计量，
// BarChartRenderer 把统计结果转成文字条形图、CSV 或 HTML。
namespace {

// 将管道输出设置成 UTF-8，避免 MSVC/MinGW 控制台中文乱码。
void configureConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

// 清空 cin 的错误状态和当前行，防止非法输入导致菜单不断循环。
void clearInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

// 菜单编号与 main() 的 switch case 一一对应。
void printMenu() {
    std::cout << "\n========== B-8 学生成绩条形图统计 ==========\n"
              << " 1. 输入一组学生成绩\n"
              << " 2. 从文本文件导入成绩\n"
              << " 3. 随机生成一组成绩\n"
              << " 4. 增加一个成绩\n"
              << " 5. 删除一个成绩\n"
              << " 6. 查询某分数出现次数\n"
              << " 7. 显示条形图\n"
              << " 8. 显示统计摘要\n"
              << " 9. 显示等级分布\n"
              << "10. 保存频数 CSV\n"
              << "11. 载入演示成绩\n"
              << "12. 清空成绩\n"
              << "13. 导出可视化 HTML 图表\n"
              << " 0. 退出\n"
              << "请选择: ";
}

// 输入模块给出的 candidates 只表示“解析出的候选整数”；
// 这里还要调用 ScoreBST::add() 检查 0~100 范围，合法后才真正写入二叉排序树。
void insertScores(ScoreBST& tree, const std::vector<int>& candidates) {
    int added = 0;
    int invalid = 0;
    for (int score : candidates) {
        if (tree.add(score)) {
            ++added;
        } else {
            ++invalid;
        }
    }
    std::cout << "成功加入 " << added << " 个成绩";
    if (invalid > 0) {
        std::cout << "，拒绝 " << invalid << " 个非法值（合法范围0-100）";
    }
    std::cout << "。\n";
}

// 50 个演示成绩已预先设计成常见分布，包含重复分数、低分和高分，
// 便于演示频数、众数、中位数和等级分布，而不只是一个理想平均分。
void seedDemo(ScoreBST& tree) {
    tree.clear();
    const int demo[] = {
        55, 58, 61, 62, 64, 65, 66, 68, 70, 71,
        72, 73, 74, 75, 75, 76, 76, 77, 78, 78,
        79, 80, 80, 81, 82, 82, 83, 84, 85, 85,
        86, 87, 87, 88, 89, 90, 90, 91, 92, 92,
        93, 94, 95, 95, 96, 97, 98, 99, 100, 100
    };
    for (int score : demo) {
        tree.add(score);
    }
    std::cout << "已载入50个演示成绩。\n";
}

}  // namespace

int main() {
    configureConsole();

    // 一个 ScoreBST 对象代表当前统计表；菜单 2、3、4 都围绕它工作。
    ScoreBST tree;
    bool running = true;

    while (running) {
        printMenu();
        int choice = -1;
        if (!(std::cin >> choice)) {
            clearInput();
            std::cout << "请输入数字菜单项。\n";
            continue;
        }
        // 读取菜单编号后立即清掉行尾换行，后面 case 1 才能 getline 整行成绩。
        clearInput();

        switch (choice) {
            case 1: {
                // parseLine 只负责拆分文本；范围校验在 insertScores -> ScoreBST::add 中完成。
                std::cout << "输入成绩（空格或逗号分隔）: ";
                std::string line;
                std::getline(std::cin, line);
                std::vector<int> scores;
                std::vector<int> invalidTokens;
                if (!ScoreInput::parseLine(line, scores, invalidTokens)) {
                    std::cout << "没有解析到成绩。\n";
                } else {
                    insertScores(tree, scores);
                    if (!invalidTokens.empty()) {
                        std::cout << "另有 " << invalidTokens.size()
                                  << " 个非数字片段被忽略。\n";
                    }
                }
                break;
            }
            case 2: {
                // 文件路径相对于 VS Code 工作目录，默认样例在 src/B8_ScoreChart/data/。
                std::cout << "成绩文件路径[data/sample_scores.txt]: ";
                std::string fileName;
                std::getline(std::cin, fileName);
                if (fileName.empty()) {
                    fileName = "data/sample_scores.txt";
                }
                std::vector<int> scores;
                std::string message;
                if (ScoreInput::loadFile(fileName, scores, message)) {
                    insertScores(tree, scores);
                }
                std::cout << message << '\n';
                break;
            }
            case 3: {
                // 随机成绩使用正态分布生成，再截断到 0~100。
                int count = 50;
                std::cout << "随机成绩数量[50]: ";
                std::string input;
                std::getline(std::cin, input);
                if (!input.empty()) {
                    count = std::max(1, std::min(500, std::atoi(input.c_str())));
                }
                insertScores(tree, ScoreInput::randomScores(count));
                break;
            }
            case 4: {
                int score = 0;
                std::cout << "成绩: ";
                if (!(std::cin >> score)) {
                    clearInput();
                    std::cout << "成绩必须是整数。\n";
                } else {
                    clearInput();
                    std::cout << (tree.add(score) ? "增加成功。\n"
                                                  : "增加失败：成绩范围为0-100。\n");
                }
                break;
            }
            case 5: {
                // 删除一个样本，而不是删除整个分数键；频数减到 0 时 ScoreBST 自动删节点。
                int score = 0;
                std::cout << "要删除的成绩: ";
                std::cin >> score;
                clearInput();
                std::cout << (tree.removeOne(score) ? "已删除一个对应成绩。\n"
                                                    : "未找到该成绩。\n");
                break;
            }
            case 6: {
                int score = 0;
                std::cout << "查询分数: ";
                std::cin >> score;
                clearInput();
                std::cout << score << " 分出现 " << tree.frequency(score) << " 次。\n";
                break;
            }
            case 7:
                // 终端条形图按分数升序输出，顺序直接来自 std::map 的中序遍历。
                BarChartRenderer::render(tree, std::cout);
                break;
            case 8:
                // 摘要中的所有指标都从同一个 ScoreBST 读取，避免不同模块数据不一致。
                BarChartRenderer::renderSummary(tree, std::cout);
                break;
            case 9:
                BarChartRenderer::renderGradeBands(tree, std::cout);
                break;
            case 10: {
                std::string fileName = "score_frequency.csv";
                std::cout << "输出文件路径[" << fileName << "]: ";
                std::string input;
                std::getline(std::cin, input);
                if (!input.empty()) {
                    fileName = input;
                }
                std::string message;
                BarChartRenderer::saveFrequencyFile(tree, fileName, message);
                std::cout << message << '\n';
                break;
            }
            case 11:
                seedDemo(tree);
                break;
            case 12:
                tree.clear();
                std::cout << "成绩已清空。\n";
                break;
            case 13: {
                // 交互式 HTML 与命令行文字条形图共用同一棵 ScoreBST。
                std::string fileName = "score_visual.html";
                std::cout << "可视化文件路径[" << fileName << "]: ";
                std::string input;
                std::getline(std::cin, input);
                if (!input.empty()) {
                    fileName = input;
                }
                std::string message;
                BarChartRenderer::saveVisualHtml(tree, fileName, message);
                std::cout << message;
                if (message.find("已生成") != std::string::npos) {
                    std::cout << " 请用浏览器打开。";
                }
                std::cout << '\n';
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

