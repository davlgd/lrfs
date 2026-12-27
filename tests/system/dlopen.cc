// A shared library, found while running, and an exception that comes from it.
#include <dlfcn.h>
#include <iostream>
#include <stdexcept>

int main() {
  void *plugin = dlopen("./plugin.so", RTLD_NOW);
  if (!plugin) {
    std::cout << dlerror() << "\n";
    return 1;
  }
  auto answer = reinterpret_cast<int (*)(int)>(dlsym(plugin, "answer"));
  std::cout << answer(2) << "\n";
  try {
    answer(-1);
  } catch (const std::invalid_argument &error) {
    std::cout << error.what() << "\n";
  }
  std::cout << (dlsym(plugin, "missing") == nullptr) << "\n";
  return dlclose(plugin);
}
