#include "ScoreInput.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <random>
#include <sstream>

namespace scorechart {

namespace {

void replaceAll(std::string& text, const std::string& from, const std::string& to) {
    if (from.empty()) {
        return;
    }
    std::size_t position = 0;
    while ((position = text.find(from, position)) != std::string::npos) {
        text.replace(position, from.size(), to);
        position += to.size();
    }
}

}  // namespace

bool ScoreInput::parseLine(const std::string& line, std::vector<int>& scores,
                           std::vector<int>& invalidValues) {
    std::string normalized = line;
    // 中文标点由多个字节组成，先整体替换，避免逐字节比较产生编码问题。
    replaceAll(normalized, "，", " ");
    replaceAll(normalized, "；", " ");
    replaceAll(normalized, ";", " ");
    replaceAll(normalized, ",", " ");
    std::istringstream input(normalized);
    std::string token;
    bool found = false;

    while (input >> token) {
        std::istringstream tokenStream(token);
        std::string part;
        while (tokenStream >> part) {
            bool validNumber = !part.empty();
            for (char ch : part) {
                if (!std::isdigit(static_cast<unsigned char>(ch))) {
                    validNumber = false;
                    break;
                }
            }

            if (validNumber) {
                try {
                    const int score = std::stoi(part);
                    scores.push_back(score);
                    found = true;
                } catch (...) {
                    invalidValues.push_back(-1);
                }
            } else {
                // 非数字输入统一记录为 -1，条形图模块不接触脏数据。
                invalidValues.push_back(-1);
            }
        }
    }
    return found;
}

bool ScoreInput::loadFile(const std::string& fileName, std::vector<int>& scores,
                          std::string& errorMessage) {
    std::ifstream input(fileName);
    if (!input) {
        errorMessage = "无法打开成绩文件。";
        return false;
    }

    std::string line;
    int lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        const std::size_t first = line.find_first_not_of(" \t\r\n");
        if (first == std::string::npos || line[first] == '#') {
            continue;
        }
        std::vector<int> invalid;
        parseLine(line, scores, invalid);
    }
    errorMessage = "文件读取完成，共 " + std::to_string(scores.size()) + " 个候选成绩。";
    return !scores.empty();
}

std::vector<int> ScoreInput::randomScores(int count, unsigned int seed) {
    std::vector<int> scores;
    scores.reserve(count);
    std::mt19937 generator(seed == 0 ? std::random_device{}() : seed);
    std::normal_distribution<double> distribution(76.0, 12.0);
    std::uniform_int_distribution<int> edgeBoost(0, 9);

    for (int i = 0; i < count; ++i) {
        int score = static_cast<int>(distribution(generator));
        score = std::max(0, std::min(100, score));
        if (edgeBoost(generator) == 0) {
            score = 100;
        }
        scores.push_back(score);
    }
    return scores;
}

}  // namespace scorechart

