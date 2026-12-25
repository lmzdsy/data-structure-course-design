#pragma once

namespace parking {

// 环形队列。通过保留一个空单元区分队满和队空，避免额外状态位。
template <typename T>
class Queue {
public:
    explicit Queue(int capacity = 1)
        : data_(nullptr), capacity_(capacity + 1), front_(0), rear_(0) {
        data_ = new T[capacity_];
    }

    ~Queue() {
        delete[] data_;
    }

    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    bool enqueue(const T& value) {
        if (full()) {
            return false;
        }
        data_[rear_] = value;
        rear_ = (rear_ + 1) % capacity_;
        return true;
    }

    bool dequeue(T& value) {
        if (empty()) {
            return false;
        }
        value = data_[front_];
        front_ = (front_ + 1) % capacity_;
        return true;
    }

    bool front(T& value) const {
        if (empty()) {
            return false;
        }
        value = data_[front_];
        return true;
    }

    // 只读访问第 index 个逻辑元素。index=0 表示队首，便于打印和查询。
    const T& at(int logicalIndex) const {
        return data_[(front_ + logicalIndex) % capacity_];
    }

    bool removeAt(int logicalIndex, T& removed) {
        if (logicalIndex < 0 || logicalIndex >= size()) {
            return false;
        }

        const int currentSize = size();
        for (int i = 0; i < currentSize; ++i) {
            T value;
            dequeue(value);
            if (i == logicalIndex) {
                removed = value;
            } else {
                enqueue(value);
            }
        }
        return true;
    }

    bool empty() const {
        return front_ == rear_;
    }

    bool full() const {
        return (rear_ + 1) % capacity_ == front_;
    }

    int size() const {
        return (rear_ - front_ + capacity_) % capacity_;
    }

    int capacity() const {
        return capacity_ - 1;
    }

    void clear() {
        front_ = 0;
        rear_ = 0;
    }

private:
    T* data_;
    int capacity_;
    int front_;
    int rear_;
};

}  // namespace parking

