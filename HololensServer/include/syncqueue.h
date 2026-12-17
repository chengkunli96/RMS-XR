#pragma once

#include <queue>
#include <mutex>
#include <condition_variable>

template <typename T>
class SyncQueue {
 public:
    SyncQueue(int max_size): max_size_{max_size} {}

    void Push(T&& task) {
        std::unique_lock<std::mutex> lock{mutex_};
        not_full_variable_.wait(lock, [this]{ return queue_.size() < max_size_; });
        queue_.push(std::forward<T>(task));
        not_empty_variable_.notify_one();
    }

    void Push(const T& task) {
        std::unique_lock<std::mutex> lock{mutex_};
        not_full_variable_.wait(lock, [this]{ return queue_.size() < max_size_; });
        queue_.push(std::move(task));
        not_empty_variable_.notify_one();
    }

    void Pop(T& task) {
        std::unique_lock<std::mutex> lock{mutex_};
        not_empty_variable_.wait(lock, [this]{ return !queue_.empty(); });  //return false 的时候阻塞
        task = queue_.front();
        queue_.pop();
        not_full_variable_.notify_one();
    }

    void Pop(std::queue<T>& tasks) {
        std::unique_lock<std::mutex> lock{mutex_};
        not_empty_variable_.wait(lock, [this]{ return !queue_.empty(); });
        tasks = std::move(queue_);
        not_full_variable_.notify_one();
    }

    bool Empty() {
        std::lock_guard<std::mutex> lock{mutex_};
        return queue_.empty();
    }

    bool Full() {
        std::lock_guard<std::mutex> lock{mutex_};
        return max_size_ == queue_.size();
    }

    int Count() {
        std::lock_guard<std::mutex> lock{mutex_};
        return queue_.size();
    }

    void Clear() {
        std::lock_guard<std::mutex> lock{mutex_};
        std::queue<T> tmp;
        queue_.swap(tmp);
    }

 private:
    std::mutex mutex_;
    std::condition_variable not_full_variable_;
    std::condition_variable not_empty_variable_;
    std::queue<T> queue_;
    int max_size_;
};
