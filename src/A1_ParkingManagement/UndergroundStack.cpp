#include "UndergroundStack.h"

#include <cstring>

namespace parking {

UndergroundStack::UndergroundStack(int capacity) : stack_(capacity) {}

bool UndergroundStack::push(const Vehicle& vehicle) {
    Vehicle copy = vehicle;
    copy.gate = 'U';
    copy.level = 'U';
    copy.slotId = 0;
    return stack_.push(copy);
}

bool UndergroundStack::removeByPlate(const char* plate, Vehicle& removed, int& movedCount) {
    movedCount = 0;
    if (plate == nullptr || empty()) {
        return false;
    }

    DynamicStack<Vehicle> temporary(stack_.capacity());
    bool found = false;

    while (!stack_.empty()) {
        Vehicle current;
        stack_.pop(current);
        if (!found && std::strcmp(current.plate, plate) == 0) {
            removed = current;
            found = true;
            break;
        }
        temporary.push(current);
        ++movedCount;
    }

    while (!temporary.empty()) {
        Vehicle current;
        temporary.pop(current);
        stack_.push(current);
    }
    return found;
}

bool UndergroundStack::rename(const char* oldPlate, const char* newPlate) {
    bool renamed = false;
    for (int i = 0; i < stack_.size(); ++i) {
        Vehicle& current = const_cast<Vehicle&>(stack_.atFromBottom(i));
        if (std::strcmp(current.plate, oldPlate) == 0) {
            copyText(current.plate, kMaxPlateLength, newPlate);
            renamed = true;
        }
    }
    return renamed;
}

bool UndergroundStack::contains(const char* plate) const {
    return find(plate) != nullptr;
}

const Vehicle* UndergroundStack::find(const char* plate) const {
    if (plate == nullptr) {
        return nullptr;
    }
    for (int i = 0; i < stack_.size(); ++i) {
        if (std::strcmp(stack_.atFromBottom(i).plate, plate) == 0) {
            return &stack_.atFromBottom(i);
        }
    }
    return nullptr;
}

bool UndergroundStack::empty() const {
    return stack_.empty();
}

bool UndergroundStack::full() const {
    return stack_.full();
}

int UndergroundStack::size() const {
    return stack_.size();
}

int UndergroundStack::capacity() const {
    return stack_.capacity();
}

void UndergroundStack::printTopToBottom(std::ostream& out) const {
    for (int i = stack_.size() - 1; i >= 0; --i) {
        const Vehicle& vehicle = stack_.atFromBottom(i);
        out << "[" << (stack_.size() - i) << "] " << vehicle.plate;
        if (i > 0) {
            out << " | ";
        }
    }
}

const Vehicle& UndergroundStack::atFromBottom(int index) const {
    return stack_.atFromBottom(index);
}

void UndergroundStack::saveBottomToTop(std::ostream& out) const {
    for (int i = 0; i < stack_.size(); ++i) {
        const Vehicle& vehicle = stack_.atFromBottom(i);
        out << vehicle.plate << ' ' << vehicle.requestMinute << ' '
            << vehicle.entryMinute << '\n';
    }
}

void UndergroundStack::writeHtml(std::ostream& out) const {
    if (empty()) {
        out << "<p class=\"empty\">地下暂时没有车辆</p>";
        return;
    }
    out << "<div class=\"stack-list\"><div class=\"stack-head\">出口方向</div>";
    for (int i = stack_.size() - 1; i >= 0; --i) {
        const Vehicle& vehicle = stack_.atFromBottom(i);
        out << "<div class=\"stack-car\"><span>" << vehicle.plate
            << "</span><small>" << (stack_.size() - i)
            << " 号栈位</small></div>";
    }
    out << "<div class=\"stack-tail\">入口方向</div></div>";
}

void UndergroundStack::clear() {
    stack_.clear();
}

}  // namespace parking

