#include <array>
#include <iostream>

constexpr int square(int x) {
    return x * x;
}

consteval int cube(int x) {
    return x * x * x;
}

template <int N>
struct FixedTable {
    std::array<int, N> values{};
};

int main() {
    constexpr int a = square(5);
    constexpr int b = cube(3);
    FixedTable<square(4)> table{};

    std::cout << "square(5) = " << a << '\n';
    std::cout << "cube(3) = " << b << '\n';
    std::cout << "table size = " << table.values.size() << '\n';
    return 0;
}
