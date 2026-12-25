#include "BarChartRenderer.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace scorechart {

namespace {

std::string gradeForScore(int score) {
    if (score >= 90) {
        return "优";
    }
    if (score >= 80) {
        return "良";
    }
    if (score >= 70) {
        return "中";
    }
    if (score >= 60) {
        return "及格";
    }
    return "不及格";
}

}  // namespace

void BarChartRenderer::render(const ScoreBST& tree, std::ostream& out, int barWidth) {
    if (tree.empty()) {
        out << "当前没有成绩数据。\n";
        return;
    }

    const auto rows = tree.frequenciesAscending();
    int maxFrequency = 0;
    for (const auto& row : rows) {
        maxFrequency = std::max(maxFrequency, row.second);
    }

    out << "\n学生成绩条形图\n";
    out << "样本数=" << tree.totalCount() << "，不同分值=" << tree.distinctCount()
        << "，纵轴按分数升序\n";
    out << "分数 | 频数 | 条形\n";
    out << "-----+------+" << std::string(barWidth + 8, '-') << '\n';

    for (const auto& row : rows) {
        const int length = maxFrequency == 0
                               ? 0
                               : std::max(1, row.second * barWidth / maxFrequency);
        out << std::setw(4) << row.first << " | "
            << std::setw(4) << row.second << " | "
            << std::string(length, '#') << '\n';
    }
    out << '\n';
}

void BarChartRenderer::renderSummary(const ScoreBST& tree, std::ostream& out) {
    if (tree.empty()) {
        out << "当前没有成绩数据。\n";
        return;
    }

    out << "\n==================== 成绩统计 ====================\n";
    out << "样本数        : " << tree.totalCount() << '\n';
    out << "不同分值      : " << tree.distinctCount() << '\n';
    out << "最低分 / 最高分: " << tree.minScore() << " / " << tree.maxScore() << '\n';
    out << std::fixed << std::setprecision(2);
    out << "平均分        : " << tree.average() << '\n';
    out << "中位数        : " << tree.median() << '\n';
    out << "众数          : " << tree.mode()
        << "（出现 " << tree.frequency(tree.mode()) << " 次）\n";
    out << "及格率(>=60)  : " << tree.passRate(60) << "%\n";
    out << "==================================================\n";
}

void BarChartRenderer::renderGradeBands(const ScoreBST& tree, std::ostream& out) {
    if (tree.empty()) {
        out << "当前没有成绩数据。\n";
        return;
    }

    const char* names[] = {"不及格", "及格", "中", "良", "优"};
    int counts[5] = {0, 0, 0, 0, 0};
    for (const auto& row : tree.frequenciesAscending()) {
        const int score = row.first;
        int index = 0;
        if (score >= 90) {
            index = 4;
        } else if (score >= 80) {
            index = 3;
        } else if (score >= 70) {
            index = 2;
        } else if (score >= 60) {
            index = 1;
        }
        counts[index] += row.second;
    }

    out << "\n等级分布\n";
    for (int i = 0; i < 5; ++i) {
        const double percent = tree.totalCount() == 0
                                   ? 0.0
                                   : counts[i] * 100.0 / tree.totalCount();
        out << std::setw(6) << std::left << names[i] << std::right
            << std::setw(4) << counts[i] << " 人  "
            << std::fixed << std::setprecision(1) << std::setw(5) << percent << "%\n";
    }
}

bool BarChartRenderer::saveFrequencyFile(const ScoreBST& tree, const std::string& fileName,
                                         std::string& errorMessage) {
    std::ofstream output(fileName);
    if (!output) {
        errorMessage = "无法创建频数输出文件。";
        return false;
    }

    output << "score,frequency,grade\n";
    for (const auto& row : tree.frequenciesAscending()) {
        output << row.first << ',' << row.second << ',' << gradeForScore(row.first) << '\n';
    }
    errorMessage = "频数文件保存成功。";
    return true;
}

bool BarChartRenderer::saveVisualHtml(const ScoreBST& tree, const std::string& fileName,
                                      std::string& errorMessage) {
    std::ofstream out(fileName);
    if (!out) {
        errorMessage = "无法创建可视化 HTML 文件。";
        return false;
    }
    if (tree.empty()) {
        errorMessage = "成绩树为空，请先输入成绩。";
        return false;
    }

    int gradeCounts[5] = {0, 0, 0, 0, 0};
    int maxFrequency = 0;
    for (const auto& row : tree.frequenciesAscending()) {
        maxFrequency = std::max(maxFrequency, row.second);
        const int score = row.first;
        int index = 0;
        if (score >= 90) {
            index = 4;
        } else if (score >= 80) {
            index = 3;
        } else if (score >= 70) {
            index = 2;
        } else if (score >= 60) {
            index = 1;
        }
        gradeCounts[index] += row.second;
    }

    out << "<!doctype html><html lang=\"zh-CN\"><head><meta charset=\"utf-8\">"
        << "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
        << "<title>B-8 学生成绩可视化</title><style>"
        << ":root{--bg:#f5f8fc;--panel:#fff;--text:#162538;--muted:#60748a;"
        << "--line:#dbe5f0;--blue:#2878d0;--green:#16a085;--amber:#e0a32e;"
        << "--red:#d95d70;--violet:#7b61b5;--shadow:0 16px 40px rgba(35,67,105,.10)}"
        << "*{box-sizing:border-box}body{margin:0;background:linear-gradient(160deg,#eef5ff 0,#f7fafc 45%,#f4f8f4 100%);"
        << "color:var(--text);font-family:'Microsoft YaHei','PingFang SC',sans-serif;min-height:100vh}"
        << "main{max-width:1240px;margin:0 auto;padding:32px 24px 50px}"
        << ".top{display:flex;justify-content:space-between;align-items:flex-end;gap:20px;margin-bottom:22px}"
        << "h1{margin:0 0 6px;font-size:30px}.sub{color:var(--muted);font-size:14px}.tag{background:#e4effd;color:#2468af;padding:7px 12px;border-radius:999px;font-size:12px}"
        << ".stats{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:14px;margin-bottom:18px}"
        << ".stat{background:var(--panel);border:1px solid var(--line);border-radius:12px;padding:18px;box-shadow:var(--shadow)}"
        << ".stat span{display:block;color:var(--muted);font-size:13px;margin-bottom:7px}.stat strong{font-size:30px}.stat small{color:var(--muted)}"
        << ".panel{background:var(--panel);border:1px solid var(--line);border-radius:12px;padding:20px;box-shadow:var(--shadow);margin-bottom:18px}"
        << ".panel h2{font-size:18px;margin:0 0 14px}.meta{display:flex;gap:22px;flex-wrap:wrap;color:var(--muted);font-size:13px}.meta b{color:var(--text)}"
        << ".grade-strip{display:flex;height:28px;border-radius:7px;overflow:hidden;margin:8px 0 14px;background:#edf2f7}"
        << ".grade-strip span{display:block;min-width:2px}.g0{background:var(--red)}.g1{background:var(--amber)}.g2{background:#88a934}.g3{background:var(--green)}.g4{background:var(--blue)}"
        << ".legend{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:10px}.legend div{font-size:12px;color:var(--muted)}.legend b{display:block;font-size:16px;color:var(--text);margin-bottom:3px}"
        << ".chart-scroll{overflow-x:auto;padding:8px 2px 4px}"
        << ".column-chart{display:flex;align-items:flex-end;gap:7px;height:330px;min-width:max-content;"
        << "padding:28px 12px 38px;border-left:1px solid var(--line);border-bottom:1px solid var(--line);"
        << "background:repeating-linear-gradient(to top,transparent 0,transparent 81px,var(--line) 82px)}"
        << ".column{position:relative;width:22px;height:100%;display:flex;flex-direction:column;"
        << "justify-content:flex-end;align-items:center;flex:0 0 22px}"
        << ".column-bar{width:16px;min-height:4px;border-radius:4px 4px 0 0;"
        << "background:linear-gradient(180deg,#73b7ff,#2878d0)}"
        << ".column-score{position:absolute;bottom:-29px;font-size:10px;color:var(--muted);"
        << "transform:rotate(-45deg);transform-origin:center;white-space:nowrap}"
        << ".chart-axis-note{display:flex;justify-content:space-between;color:var(--muted);font-size:11px;margin-top:7px}"
        << ".foot{text-align:center;color:var(--muted);font-size:12px;margin-top:24px}"
        << "@media(max-width:900px){.stats{grid-template-columns:repeat(2,1fr)}.legend{grid-template-columns:repeat(3,1fr)}}"
        << "@media(max-width:560px){main{padding:20px 14px}.top{display:block}.tag{display:inline-block;margin-top:10px}.stats{grid-template-columns:1fr 1fr}.legend{grid-template-columns:repeat(2,1fr)}}"
        << "</style></head><body><main>";

    out << "<header class=\"top\"><div><h1>学生成绩条形图</h1>"
        << "<div class=\"sub\">分数频数 · 集中趋势 · 等级分布</div></div>"
        << "<span class=\"tag\">STL 二叉排序树</span></header>";

    out << "<section class=\"stats\">"
        << "<div class=\"stat\"><span>样本数</span><strong>" << tree.totalCount()
        << "</strong><small> 人</small></div>"
        << "<div class=\"stat\"><span>不同分值</span><strong>" << tree.distinctCount()
        << "</strong><small> 个</small></div>"
        << "<div class=\"stat\"><span>平均分</span><strong>"
        << std::fixed << std::setprecision(1) << tree.average()
        << "</strong><small> 分</small></div>"
        << "<div class=\"stat\"><span>及格率</span><strong>"
        << std::setprecision(1) << tree.passRate(60)
        << "</strong><small> %</small></div></section>";

    out << "<section class=\"panel\"><h2>等级构成</h2><div class=\"grade-strip\">";
    const char* gradeClasses[] = {"g0", "g1", "g2", "g3", "g4"};
    const char* gradeNames[] = {"不及格", "及格", "中", "良", "优"};
    for (int i = 0; i < 5; ++i) {
        const double percent = gradeCounts[i] * 100.0 / tree.totalCount();
        if (percent > 0.0) {
            out << "<span class=\"" << gradeClasses[i] << "\" style=\"width:"
                << std::setprecision(2) << percent << "%\" title=\"" << gradeNames[i]
                << " " << gradeCounts[i] << " 人\"></span>";
        }
    }
    out << "</div><div class=\"legend\">";
    for (int i = 0; i < 5; ++i) {
        out << "<div><b>" << gradeCounts[i] << "</b>" << gradeNames[i] << "</div>";
    }
    out << "</div></section>";

    out << "<section class=\"panel\"><h2>分布摘要</h2><div class=\"meta\">"
        << "<span>最低分 <b>" << tree.minScore() << "</b></span>"
        << "<span>最高分 <b>" << tree.maxScore() << "</b></span>"
        << "<span>中位数 <b>" << std::setprecision(2) << tree.median() << "</b></span>"
        << "<span>众数 <b>" << tree.mode() << "</b>（" << tree.frequency(tree.mode())
        << " 次）</span></div></section>";

    out << "<section class=\"panel\"><h2>分数频数条形图</h2>"
        << "<div class=\"chart-scroll\"><div class=\"column-chart\" role=\"img\" "
        << "aria-label=\"按分数升序排列的频数柱状图\">";
    for (const auto& row : tree.frequenciesAscending()) {
        const double width = maxFrequency == 0 ? 0.0 : row.second * 100.0 / maxFrequency;
        out << "<div class=\"column\" title=\"" << row.first << " 分，出现 "
            << row.second << " 次\">"
            << "<div class=\"column-bar\" style=\"height:"
            << std::setprecision(1) << width << "%\"></div>"
            << "<span class=\"column-score\">" << row.first << "</span></div>";
    }
    out << "</div></div><div class=\"chart-axis-note\">"
        << "<span>横轴：分数（升序）</span><span>纵轴：出现频数</span></div></section>";
    out << "<div class=\"foot\">由 B8_ScoreChart 生成 · 可直接用浏览器打开进行展示</div>"
        << "</main></body></html>";
    errorMessage = "可视化 HTML 已生成：" + fileName;
    return true;
}

}  // namespace scorechart

