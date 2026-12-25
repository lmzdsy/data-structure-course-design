#pragma once

#include <string>
#include <vector>

namespace scorechart {

// 输入解析与合法性检查独立成模块，避免主程序混入大量字符处理逻辑。
class ScoreInput {
public:
    static bool parseLine(const std::string& line, std::vector<int>& scores,
                          std::vector<int>& invalidValues);
    static bool loadFile(const std::string& fileName, std::vector<int>& scores,
                         std::string& errorMessage);
    static std::vector<int> randomScores(int count, unsigned int seed = 0);
};

}  // namespace scorechart

