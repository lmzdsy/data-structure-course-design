#pragma once

#include "ScoreBST.h"

#include <iosfwd>
#include <string>

namespace scorechart {

// 负责将统计树中的有序频数转换为终端条形图、等级分布和汇总数据。
class BarChartRenderer {
public:
    static void render(const ScoreBST& tree, std::ostream& out, int barWidth = 40);
    static void renderSummary(const ScoreBST& tree, std::ostream& out);
    static void renderGradeBands(const ScoreBST& tree, std::ostream& out);
    static bool saveFrequencyFile(const ScoreBST& tree, const std::string& fileName,
                                  std::string& errorMessage);
    static bool saveVisualHtml(const ScoreBST& tree, const std::string& fileName,
                               std::string& errorMessage);
};

}  // namespace scorechart

