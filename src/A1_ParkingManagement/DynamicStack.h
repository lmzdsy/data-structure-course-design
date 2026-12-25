#pragma once

namespace parking {

// A 类题目要求手写数据结构，因此这里实现定长顺序栈，而不是使用 std::stack。
template <typename T>
class DynamicStack {
public:
    explicit DynamicStack(int capacity = 0)
        : data_(nullptr), capacity_(capacity), size_(0) {
        if (capacity_ > 0) {
            data_ = new T[capacity_];
        }
    }

    ~DynamicStack() {
        delete[] data_;
    }

    DynamicStack(const DynamicStack&) = delete;
    DynamicStack& operator=(const DynamicStack&) = delete;

    bool push(const T& value) {
        if (size_ >= capacity_) {
            return false;
        }
        data_[size_++] = value;
        return true;
    }

    bool pop(T& value) {
        if (size_ <= 0) {
            return false;
        }
        value = data_[--size_];
        return true;
    }

    bool peek(T& value) const {
        if (size_ <= 0) {
            return false;
        }
        value = data_[size_ - 1];
        return true;
    }

    bool empty() const {
        return size_ == 0;
    }

    bool full() const {
        return size_ >= capacity_;
    }

    int size() const {
        return size_;
    }

    int capacity() const {
        return capacity_;
    }

    // 按“从栈底到栈顶”的物理顺序访问元素，主要用于只读显示。
    const T& atFromBottom(int index) const {
        return data_[index];
    }

    void clear() {
        size_ = 0;
    }

private:
    T* data_;
    int capacity_;
    int size_;
};

}  // namespace parking

