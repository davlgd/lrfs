// Loaded by dlopen.cc. The exception goes through both programs.
#include <stdexcept>
#include <string>

static int loaded;
__attribute__((constructor)) static void start() { loaded = 40; }

extern "C" int answer(int n) {
  if (n < 0) throw std::invalid_argument("negative: " + std::to_string(n));
  return loaded + n;
}
