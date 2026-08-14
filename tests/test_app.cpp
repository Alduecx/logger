#include <atomic>
#include <iostream>
#include <thread>
#include <vector>

#include "levels.h"
#include "task_queue.h"

namespace {

int failures = 0;

#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      std::cerr << "FAIL: " #cond " (line " << __LINE__ << ")"            \
                << std::endl;                                             \
      ++failures;                                                         \
    } else {                                                              \
      std::cout << "PASS: " #cond << std::endl;                           \
    }                                                                     \
  } while (0)

void TestParseLevel() {
  CHECK(app::parseLevel("info") == logger::LogLevel::INFO);
  CHECK(app::parseLevel("warning") == logger::LogLevel::WARNING);
  CHECK(app::parseLevel("error") == logger::LogLevel::ERROR);
  CHECK(!app::parseLevel("debug").has_value());
  CHECK(!app::parseLevel("WARNING").has_value());
}

void TestErrorDescription() {
  CHECK(!app::errorDescription(logger::ErrorCode::SUCCESS).empty());
  CHECK(!app::errorDescription(logger::ErrorCode::ERR_WRITE_FILE).empty());
}

void TestTaskQueueFifo() {
  TaskQueue<int> queue;
  for (int i = 1; i <= 3; ++i) {
    queue.Push(i);
  }
  queue.Stop();

  int value = 0;
  int expected = 1;
  while (queue.Pop(value)) {
    CHECK(value == expected);
    ++expected;
  }
  CHECK(expected == 4);
}

void TestTaskQueueBlocksUntilPush() {
  TaskQueue<int> queue;
  std::thread pusher([&queue] {
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    queue.Push(42);
    queue.Stop();
  });

  int value = 0;
  CHECK(queue.Pop(value));
  CHECK(value == 42);
  CHECK(!queue.Pop(value));

  pusher.join();
}

void TestTaskQueueDrainOnStop() {
  TaskQueue<int> queue;
  queue.Push(1);
  queue.Push(2);
  queue.Stop();

  int value = 0;
  CHECK(queue.Pop(value));
  CHECK(value == 1);
  CHECK(queue.Pop(value));
  CHECK(value == 2);
  CHECK(!queue.Pop(value));
}

void TestTaskQueueStress() {
  constexpr int kProducers = 4;
  constexpr int kItemsPerProducer = 1000;
  constexpr int kTotal = kProducers * kItemsPerProducer;

  TaskQueue<int> queue;
  std::atomic<int> received{0};

  std::vector<std::thread> producers;
  for (int p = 0; p < kProducers; ++p) {
    producers.emplace_back([&queue, p] {
      for (int i = 0; i < kItemsPerProducer; ++i) {
        queue.Push(p);
      }
    });
  }
  for (auto& t : producers) {
    t.join();
  }
  queue.Stop();

  std::thread consumer([&queue, &received] {
    int value;
    while (queue.Pop(value)) {
      ++received;
    }
  });
  consumer.join();

  CHECK(received == kTotal);
}

}  // namespace

int main() {
  TestParseLevel();
  TestErrorDescription();
  TestTaskQueueFifo();
  TestTaskQueueBlocksUntilPush();
  TestTaskQueueDrainOnStop();
  TestTaskQueueStress();

  if (failures == 0) {
    std::cout << "All tests passed" << std::endl;
    return 0;
  }
  std::cerr << failures << " test(s) failed" << std::endl;
  return 1;
}
