#include <iostream>
#include <string>
#include <utility>
#include <vector>

class Buffer {
public:
    Buffer() = default;

    explicit Buffer(std::string text) : data_(std::move(text)) {}

    Buffer(const Buffer& other) : data_(other.data_) {
        std::cout << "copy constructor\n";
    }

    Buffer(Buffer&& other) noexcept : data_(std::move(other.data_)) {
        std::cout << "move constructor\n";
    }

    Buffer& operator=(const Buffer& other) {
        std::cout << "copy assignment\n";
        data_ = other.data_;
        return *this;
    }

    Buffer& operator=(Buffer&& other) noexcept {
        std::cout << "move assignment\n";
        data_ = std::move(other.data_);
        return *this;
    }

    const std::string& value() const noexcept {
        return data_;
    }

private:
    std::string data_;
};

Buffer make_buffer() {
    Buffer tmp("temporary payload");
    return tmp;
}

int main() {
    Buffer a("hello");
    Buffer b = a;
    Buffer c = std::move(a);

    std::vector<Buffer> vec;
    vec.reserve(2);
    vec.push_back(b);
    vec.push_back(make_buffer());

    std::cout << "b = " << b.value() << '\n';
    std::cout << "c = " << c.value() << '\n';
    std::cout << "vec size = " << vec.size() << '\n';
    return 0;
}
