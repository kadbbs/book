#include <algorithm>
#include <iostream>
#include <ranges>
#include <string>
#include <vector>

int main() {
    std::vector<std::string> words{"thread", "lambda", "concept", "range", "coroutine"};

    std::ranges::sort(words, [](const auto& lhs, const auto& rhs) {
        return lhs.size() < rhs.size();
    });

    int long_word_count = std::ranges::count_if(words, [](const auto& word) {
        return word.size() >= 6;
    });

    std::string suffix = "!";
    std::ranges::for_each(words, [suffix](const auto& word) {
        std::cout << word << suffix << '\n';
    });

    std::cout << "long_word_count = " << long_word_count << '\n';
    return 0;
}
