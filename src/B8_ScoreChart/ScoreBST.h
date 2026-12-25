#pragma once

#include <map>
#include <utility>
#include <vector>

namespace scorechart {

// B 类要求使用 STL 二叉排序树。std::map 的典型实现是红黑树，
// 键为分数，值为该分数出现的次数，因此天然支持有序中序遍历。
class ScoreBST {
public:
    bool add(int score);
    bool removeOne(int score);
    bool eraseScore(int score);
    void clear();

    int frequency(int score) const;
    int distinctCount() const;
    int totalCount() const;
    bool empty() const;

    int minScore() const;
    int maxScore() const;
    int mode() const;
    double average() const;
    double median() const;
    double passRate(int passLine = 60) const;

    std::vector<int> scoresAscending() const;
    std::vector<std::pair<int, int>> frequenciesAscending() const;

    static bool isValidScore(int score);

private:
    std::map<int, int> frequency_;
};

}  // namespace scorechart

