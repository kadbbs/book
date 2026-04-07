#include <iostream>
#include <memory>
#include <string>
#include <vector>

struct Node {
    std::string name;

    explicit Node(std::string n) : name(std::move(n)) {
        std::cout << "construct " << name << '\n';
    }

    ~Node() {
        std::cout << "destroy " << name << '\n';
    }
};

int main() {
    auto owner = std::make_unique<Node>("unique-owner");
    std::cout << "unique_ptr owns: " << owner->name << '\n';

    auto shared = std::make_shared<Node>("shared-owner");
    std::weak_ptr<Node> observer = shared;

    {
        auto shared2 = shared;
        std::cout << "shared use_count = " << shared.use_count() << '\n';
    }

    std::cout << "shared use_count after copy dies = " << shared.use_count() << '\n';

    if (auto locked = observer.lock()) {
        std::cout << "weak_ptr can still observe: " << locked->name << '\n';
    }

    std::vector<std::unique_ptr<Node>> nodes;
    nodes.push_back(std::make_unique<Node>("A"));
    nodes.push_back(std::make_unique<Node>("B"));

    std::cout << "vector size = " << nodes.size() << '\n';
    return 0;
}
