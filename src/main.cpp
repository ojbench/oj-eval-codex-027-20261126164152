#include "basic.hpp"

#include <iostream>

int main() {
    basic::Runtime runtime;
    std::string line;
    while (std::getline(std::cin, line)) {
        try {
            if (!runtime.process(basic::parse(line))) break;
        } catch (const std::runtime_error& error) {
            std::cout << error.what() << '\n';
        }
    }
}
