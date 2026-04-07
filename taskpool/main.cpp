#include "taskpool.hpp"

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>

int main() {
    ThreadPool pool(4);

    auto f1 = pool.submit([] {
        return 1 + 2 + 3;
    });

    auto f2 = pool.submit([](std::string name) {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        return "hello, " + name;
    }, std::string("world"));

    auto f3 = pool.submit([] {
        throw std::runtime_error("task failed");
        return 0;
    });

    std::cout << "f1 = " << f1.get() << '\n';
    std::cout << "f2 = " << f2.get() << '\n';

    try {
        int value = f3.get();
        std::cout << "f3 = " << value << '\n';
    } catch (const std::exception& e) {
        std::cout << "caught exception: " << e.what() << '\n';
    }

    pool.shutdown();
    return 0;
}
