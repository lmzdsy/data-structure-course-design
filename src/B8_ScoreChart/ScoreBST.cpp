#include "ScoreBST.h"

#include <algorithm>
#include <stdexcept>

namespace scorechart {

bool ScoreBST::isValidScore(int score) {
    return score >= 0 && score <= 100;
}

bool ScoreBST::add(int score) {
    if (!isValidScore(score)) {
        return false;
    }
    ++frequency_[score];
    return true;
}

bool ScoreBST::removeOne(int score) {
    auto it = frequency_.find(score);
    if (it == frequency_.end()) {
        return false;
    }
    if (--it->second <= 0) {
        frequency_.erase(it);
    }
    return true;
}

bool ScoreBST::eraseScore(int score) {
    return frequency_.erase(score) > 0;
}

void ScoreBST::clear() {
    frequency_.clear();
}

int ScoreBST::frequency(int score) const {
    auto it = frequency_.find(score);
    return it == frequency_.end() ? 0 : it->second;
}

int ScoreBST::distinctCount() const {
    return static_cast<int>(frequency_.size());
}

int ScoreBST::totalCount() const {
    int total = 0;
    for (const auto& item : frequency_) {
        total += item.second;
    }
    return total;
}

bool ScoreBST::empty() const {
    return frequency_.empty();
}

int ScoreBST::minScore() const {
    if (frequency_.empty()) {
        throw std::logic_error("empty score tree has no minimum");
    }
    return frequency_.begin()->first;
}

int ScoreBST::maxScore() const {
    if (frequency_.empty()) {
        throw std::logic_error("empty score tree has no maximum");
    }
    return frequency_.rbegin()->first;
}

int ScoreBST::mode() const {
    if (frequency_.empty()) {
        throw std::logic_error("empty score tree has no mode");
    }

    int bestScore = -1;
    int bestCount = -1;
    for (const auto& item : frequency_) {
        if (item.second > bestCount) {
            bestScore = item.first;
            bestCount = item.second;
        }
    }
    return bestScore;
}

double ScoreBST::average() const {
    const int total = totalCount();
    if (total == 0) {
        return 0.0;
    }

    long long sum = 0;
    for (const auto& item : frequency_) {
        sum += static_cast<long long>(item.first) * item.second;
    }
    return static_cast<double>(sum) / total;
}

double ScoreBST::median() const {
    const int total = totalCount();
    if (total == 0) {
        return 0.0;
    }

    const int leftIndex = (total - 1) / 2;
    const int rightIndex = total / 2;
    int running = 0;
    int leftValue = 0;
    int rightValue = 0;

    for (const auto& item : frequency_) {
        const int next = running + item.second;
        if (running <= leftIndex && leftIndex < next) {
            leftValue = item.first;
        }
        if (running <= rightIndex && rightIndex < next) {
            rightValue = item.first;
            break;
        }
        running = next;
    }
    return (leftValue + rightValue) / 2.0;
}

double ScoreBST::passRate(int passLine) const {
    const int total = totalCount();
    if (total == 0) {
        return 0.0;
    }

    int passed = 0;
    for (const auto& item : frequency_) {
        if (item.first >= passLine) {
            passed += item.second;
        }
    }
    return static_cast<double>(passed) / total * 100.0;
}

std::vector<int> ScoreBST::scoresAscending() const {
    std::vector<int> result;
    result.reserve(totalCount());
    for (const auto& item : frequency_) {
        for (int i = 0; i < item.second; ++i) {
            result.push_back(item.first);
        }
    }
    return result;
}

std::vector<std::pair<int, int>> ScoreBST::frequenciesAscending() const {
    return std::vector<std::pair<int, int>>(frequency_.begin(), frequency_.end());
}

}  // namespace scorechart

