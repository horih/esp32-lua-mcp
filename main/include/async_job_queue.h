#ifndef MAIN_INCLUDE_ASYNC_JOB_QUEUE_H_
#define MAIN_INCLUDE_ASYNC_JOB_QUEUE_H_

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <queue>
#include <string>

class AsyncJobQueue {
 public:
  void Push(const std::string& script) {
    std::lock_guard<std::mutex> lock(mutex_);
    queue_.push(script);
    cv_.notify_one();
  }

  std::string Pop() {
    std::unique_lock<std::mutex> lock(mutex_);
    cv_.wait(lock, [this] { return !queue_.empty(); });
    std::string script = queue_.front();
    queue_.pop();
    return script;
  }

  bool Pop(std::string* script, std::chrono::milliseconds timeout) {
    std::unique_lock<std::mutex> lock(mutex_);
    if (cv_.wait_for(lock, timeout, [this] { return !queue_.empty(); })) {
      *script = queue_.front();
      queue_.pop();
      return true;
    }
    return false;
  }

 private:
  std::queue<std::string> queue_;
  std::mutex mutex_;
  std::condition_variable cv_;
};

#endif