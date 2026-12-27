// The C++ library: exceptions, streams, containers, threads, files, regular expressions.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <functional>
#include <future>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <numeric>
#include <random>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <variant>
#include <vector>
#include <ext/pb_ds/assoc_container.hpp>

struct Noisy {
  const char *name;
  ~Noisy() { std::cout << "end of " << name << "\n"; }
};

struct Shape {
  virtual ~Shape() = default;
  virtual double area() const = 0;
};
struct Square : Shape {
  double side = 3;
  double area() const override { return side * side; }
};
struct Disc : Shape {
  double area() const override { return 3.25; }
};

static Noisy global{"global"};
thread_local int per_thread = 5;

int deep(int n) {
  Noisy local{n % 2 ? "odd" : "even"};
  if (!n) throw std::out_of_range("bottom");
  return deep(n - 1) + 1;
}

template <typename... Args> auto sum(Args... args) { return (args + ...); }

int main() {
  try {
    deep(3);
  } catch (const std::logic_error &error) {
    std::cout << "caught " << error.what() << "\n";
  }
  try {
    try {
      (void)std::vector<int>().at(4);
    } catch (...) {
      std::throw_with_nested(std::runtime_error("outer"));
    }
  } catch (const std::exception &error) {
    std::cout << error.what() << "\n";
    try {
      std::rethrow_if_nested(error);
    } catch (const std::exception &inner) {
      std::cout << inner.what() << "\n";
    }
  }

  std::unique_ptr<Shape> shape = std::make_unique<Square>();
  std::cout << shape->area() << " " << (dynamic_cast<Disc *>(shape.get()) == nullptr) << "\n";
  std::cout << std::setprecision(12) << std::fixed << 1.0 / 7 << " " << std::hex << 255 << std::dec
            << "\n";

  std::map<std::string, int> words;
  std::istringstream input("the cat and the dog and the bird");
  for (std::string word; input >> word;) words[word]++;
  for (auto &[word, count] : words) std::cout << word << "=" << count << " ";
  std::cout << "\n";

  std::mt19937_64 random(42);
  std::vector<unsigned long> values(1000);
  std::generate(values.begin(), values.end(), std::ref(random));
  std::sort(values.begin(), values.end());
  std::cout << values.front() << " " << values.back() << " " << sum(1, 2.5, 3) << "\n";

  std::atomic<long> counter{0};
  std::vector<std::thread> threads;
  for (int i = 0; i < 4; i++)
    threads.emplace_back([&] {
      per_thread++;
      for (int j = 0; j < 50000; j++) counter += per_thread;
    });
  for (auto &thread : threads) thread.join();
  auto future = std::async(std::launch::async, []() -> int { throw std::runtime_error("task"); });
  try {
    future.get();
  } catch (const std::runtime_error &error) {
    std::cout << counter << " " << per_thread << " " << error.what() << "\n";
  }

  __gnu_pbds::gp_hash_table<int, int> table;
  for (int i = 0; i < 100; i++) table[i * 7] = i;
  std::cout << table.size() << " " << table[63] << "\n";

  std::regex regex("(\\w+)@(\\w+)\\.org");
  std::smatch match;
  std::string address = "write to someone@example.org";
  std::cout << std::regex_search(address, match, regex) << " " << match[2] << "\n";

  namespace fs = std::filesystem;
  fs::path directory = fs::temp_directory_path() / "lrfs-cxx";
  fs::create_directories(directory / "sub");
  std::ofstream(directory / "file") << "content";
  std::cout << fs::file_size(directory / "file") << " " << fs::remove_all(directory) << "\n";

  std::variant<int, std::string> variant = "text";
  std::visit([](auto &value) { std::cout << value << "\n"; }, variant);
  return 0;
}
