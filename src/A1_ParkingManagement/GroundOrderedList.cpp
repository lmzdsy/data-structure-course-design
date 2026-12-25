#include "GroundOrderedList.h"

#include <cstring>

namespace parking {

GroundOrderedList::GroundOrderedList() : head_(nullptr), size_(0) {}

GroundOrderedList::~GroundOrderedList() {
    clear();
}

bool GroundOrderedList::insert(const Vehicle& vehicle) {
    if (contains(vehicle.plate)) {
        return false;
    }

    Node* node = new Node(vehicle);
    if (head_ == nullptr || std::strcmp(node->vehicle.plate, head_->vehicle.plate) < 0) {
        node->next = head_;
        head_ = node;
        ++size_;
        return true;
    }

    Node* current = head_;
    while (current->next != nullptr &&
           std::strcmp(current->next->vehicle.plate, node->vehicle.plate) < 0) {
        current = current->next;
    }
    node->next = current->next;
    current->next = node;
    ++size_;
    return true;
}

bool GroundOrderedList::remove(const char* plate, Vehicle& removed) {
    if (plate == nullptr || head_ == nullptr) {
        return false;
    }

    if (std::strcmp(head_->vehicle.plate, plate) == 0) {
        Node* target = head_;
        removed = target->vehicle;
        head_ = target->next;
        delete target;
        --size_;
        return true;
    }

    Node* previous = head_;
    while (previous->next != nullptr &&
           std::strcmp(previous->next->vehicle.plate, plate) != 0) {
        previous = previous->next;
    }
    if (previous->next == nullptr) {
        return false;
    }

    Node* target = previous->next;
    removed = target->vehicle;
    previous->next = target->next;
    delete target;
    --size_;
    return true;
}

bool GroundOrderedList::rename(const char* oldPlate, const char* newPlate) {
    Vehicle moved;
    if (!remove(oldPlate, moved)) {
        return false;
    }
    copyText(moved.plate, kMaxPlateLength, newPlate);
    return insert(moved);
}

const Vehicle* GroundOrderedList::find(const char* plate) const {
    if (plate == nullptr) {
        return nullptr;
    }
    const Node* current = head_;
    while (current != nullptr) {
        if (std::strcmp(current->vehicle.plate, plate) == 0) {
            return &current->vehicle;
        }
        current = current->next;
    }
    return nullptr;
}

const Vehicle* GroundOrderedList::findBySlot(char gate, int slotId) const {
    const Node* current = head_;
    while (current != nullptr) {
        if (current->vehicle.gate == gate && current->vehicle.slotId == slotId) {
            return &current->vehicle;
        }
        current = current->next;
    }
    return nullptr;
}

bool GroundOrderedList::contains(const char* plate) const {
    return find(plate) != nullptr;
}

int GroundOrderedList::size() const {
    return size_;
}

bool GroundOrderedList::empty() const {
    return head_ == nullptr;
}

void GroundOrderedList::print(std::ostream& out) const {
    const Node* current = head_;
    while (current != nullptr) {
        out << current->vehicle.plate << "(" << current->vehicle.gate
            << "-" << current->vehicle.slotId << ")";
        if (current->next != nullptr) {
            out << " -> ";
        }
        current = current->next;
    }
}

void GroundOrderedList::saveToStream(std::ostream& out) const {
    const Node* current = head_;
    while (current != nullptr) {
        const Vehicle& vehicle = current->vehicle;
        out << vehicle.plate << ' ' << vehicle.gate << ' ' << vehicle.slotId << ' '
            << vehicle.requestMinute << ' ' << vehicle.entryMinute << '\n';
        current = current->next;
    }
}

void GroundOrderedList::writeHtmlCards(std::ostream& out) const {
    const Node* current = head_;
    if (current == nullptr) {
        out << "<p class=\"empty\">地上暂时没有车辆</p>";
        return;
    }
    out << "<div class=\"vehicle-list\">";
    while (current != nullptr) {
        const Vehicle& vehicle = current->vehicle;
        out << "<article class=\"vehicle-card\"><strong>" << vehicle.plate
            << "</strong><span>" << vehicle.gate << " 区 " << vehicle.slotId
            << " 号位</span><small>入场 "
            << (vehicle.entryMinute / 60) << ":" << (vehicle.entryMinute % 60 < 10 ? "0" : "")
            << (vehicle.entryMinute % 60) << "</small></article>";
        current = current->next;
    }
    out << "</div>";
}

void GroundOrderedList::clear() {
    while (head_ != nullptr) {
        Node* next = head_->next;
        delete head_;
        head_ = next;
    }
    size_ = 0;
}

}  // namespace parking

