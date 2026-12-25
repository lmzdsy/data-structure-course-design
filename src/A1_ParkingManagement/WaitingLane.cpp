#include "WaitingLane.h"

#include <cstring>

namespace parking {

WaitingLane::WaitingLane(char gate, int capacity)
    : gate_(gate), queue_(capacity) {}

bool WaitingLane::enqueue(const Vehicle& vehicle) {
    Vehicle copy = vehicle;
    copy.gate = gate_;
    copy.level = 'W';
    copy.slotId = 0;
    copy.entryMinute = 0;
    return queue_.enqueue(copy);
}

bool WaitingLane::dequeue(Vehicle& vehicle) {
    return queue_.dequeue(vehicle);
}

bool WaitingLane::front(Vehicle& vehicle) const {
    return queue_.front(vehicle);
}

bool WaitingLane::cancel(const char* plate, Vehicle& removed) {
    if (plate == nullptr) {
        return false;
    }

    const int count = queue_.size();
    for (int i = 0; i < count; ++i) {
        if (std::strcmp(queue_.at(i).plate, plate) == 0) {
            return queue_.removeAt(i, removed);
        }
    }
    return false;
}

bool WaitingLane::rename(const char* oldPlate, const char* newPlate) {
    if (oldPlate == nullptr || newPlate == nullptr) {
        return false;
    }
    const int count = queue_.size();
    bool renamed = false;
    for (int i = 0; i < count; ++i) {
        Vehicle value;
        queue_.dequeue(value);
        if (std::strcmp(value.plate, oldPlate) == 0) {
            copyText(value.plate, kMaxPlateLength, newPlate);
            renamed = true;
        }
        queue_.enqueue(value);
    }
    return renamed;
}

bool WaitingLane::contains(const char* plate) const {
    return find(plate) != nullptr;
}

const Vehicle* WaitingLane::find(const char* plate) const {
    if (plate == nullptr) {
        return nullptr;
    }
    const int count = queue_.size();
    for (int i = 0; i < count; ++i) {
        if (std::strcmp(queue_.at(i).plate, plate) == 0) {
            return &queue_.at(i);
        }
    }
    return nullptr;
}

bool WaitingLane::empty() const {
    return queue_.empty();
}

bool WaitingLane::full() const {
    return queue_.full();
}

int WaitingLane::size() const {
    return queue_.size();
}

int WaitingLane::capacity() const {
    return queue_.capacity();
}

char WaitingLane::gate() const {
    return gate_;
}

void WaitingLane::print(std::ostream& out, int currentMinute) const {
    out << "  " << gate_ << " 口等待队列 [" << size() << "/" << capacity() << "]: ";
    if (empty()) {
        out << "空\n";
        return;
    }

    const int count = queue_.size();
    for (int i = 0; i < count; ++i) {
        out << queue_.at(i).plate;
        if (i + 1 < count) {
            out << " -> ";
        }
    }
    out << "  (队首等待 " << currentMinute - queue_.at(0).requestMinute << " 分钟)";
}

void WaitingLane::saveToStream(std::ostream& out) const {
    const int count = queue_.size();
    for (int i = 0; i < count; ++i) {
        const Vehicle& vehicle = queue_.at(i);
        out << gate_ << ' ' << vehicle.plate << ' ' << vehicle.requestMinute << '\n';
    }
}

void WaitingLane::writeHtml(std::ostream& out, int currentMinute) const {
    out << "<div class=\"queue-block\"><div class=\"queue-title\"><strong>" << gate_
        << " 口等待通道</strong><span>" << size() << " / " << capacity()
        << "</span></div>";
    if (empty()) {
        out << "<p class=\"empty\">通道空闲</p></div>";
        return;
    }
    out << "<div class=\"queue-line\">";
    for (int i = 0; i < queue_.size(); ++i) {
        const Vehicle& vehicle = queue_.at(i);
        out << "<span class=\"queue-car\"><b>" << vehicle.plate
            << "</b><small>" << currentMinute - vehicle.requestMinute
            << " 分钟</small></span>";
        if (i + 1 < queue_.size()) {
            out << "<span class=\"queue-arrow\">→</span>";
        }
    }
    out << "</div></div>";
}

}  // namespace parking

