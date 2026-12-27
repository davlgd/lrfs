import std;
int main() { std::println("import std: {}", std::views::iota(1, 5) | std::ranges::to<std::vector>()); }
