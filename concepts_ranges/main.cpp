#include <concepts>
#include <iostream>
#include <ranges>
#include <vector>

template <std::integral T>
T add(T lhs, T rhs) {
    return lhs + rhs;
}

int main() {
    std::vector<int> values{1, 2, 3, 4, 5, 6};

    auto even_squares = values
        | std::views::filter([](int x) { return x % 2 == 0; })
        | std::views::transform([](int x) { return x * x; });

    std::cout << "add(3, 4) = " << add(3, 4) << '\n';
    std::cout << "even squares:";
    for (int value : even_squares) {
        std::cout << ' ' << value;
    }
    std::cout << '\n';
    return 0;
}
