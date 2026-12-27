// C++23: expected, generator, ranges, print, jthread, 16-byte atomic numbers (libatomic).
#include <atomic>
#include <expected>
#include <generator>
#include <mutex>
#include <print>
#include <ranges>
#include <string>
#include <thread>
#include <vector>

std::generator<int> squares(int n) {
  for (int i = 1; i <= n; i++) co_yield i * i;
}

std::expected<int, std::string> parse(const std::string &text) {
  try {
    return std::stoi(text);
  } catch (const std::invalid_argument &error) {
    return std::unexpected(error.what());
  }
}

struct Pair {
  long a, b;
};

int main() {
  int sum = 0;
  for (int x : squares(10) | std::views::filter([](int x) { return x % 2; })) sum += x;
  std::println("squares {} parse {} {}", sum, parse("42").value(), parse("x").error());

  long total = 0;
  std::mutex lock;
  std::atomic<Pair> pair{};
  {
    std::vector<std::jthread> threads;
    for (int i = 0; i < 8; i++)
      threads.emplace_back([&] {
        for (int k = 0; k < 10000; k++) {
          std::lock_guard guard(lock);
          total++;
        }
        for (int k = 0; k < 10000; k++) {
          Pair old = pair.load();
          while (!pair.compare_exchange_weak(old, Pair{old.a + 1, old.b - 1})) {}
        }
      });
  }
  std::println("threads {} atomic {} {}", total, pair.load().a, pair.load().b);
}
