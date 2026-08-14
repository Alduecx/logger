#pragma once

#include <condition_variable>
#include <mutex>
#include <queue>
#include <utility>

template <typename T>
class TaskQueue {
 public:
  void Push(T task) {
    {
      std::lock_guard lock(mtx_);
      queue_.push(std::move(task));
    }
    cv_.notify_one();
  }

  bool Pop(T& task) {
    std::unique_lock lock(mtx_);
    cv_.wait(lock, [this] { return !queue_.empty() || stopped_; });

    if (queue_.empty()) {
      return false;
    }

    task = std::move(queue_.front());
    queue_.pop();
    return true;
  }

  void Stop() {
    {
      std::lock_guard lock(mtx_);
      stopped_ = true;
    }
    cv_.notify_all();
  }

 private:
  std::queue<T> queue_;
  std::mutex mtx_;
  std::condition_variable cv_;
  bool stopped_ = false;
};