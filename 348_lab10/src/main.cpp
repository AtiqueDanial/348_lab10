#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include "string_calc.hpp"

int main() {
    std::ifstream fin("data/input.txt");
    if (!fin.is_open()) {
        std::cerr << "Error: could not open data/input.txt\n";
        return 1;
    }

    std::string line;
    while (std::getline(fin, line)) {
        if (line.size() == 0) continue; // skip blank lines

        std::vector<std::string> nums = splitTwoTokens(line);

        if (nums.size() != 2) {
            std::cout << "Invalid line format: " << line << "\n";
            continue;
        }

        std::string a = nums[0];
        std::string b = nums[1];

        bool va = isValidDoubleString(a);
        bool vb = isValidDoubleString(b);

        if (va && vb) {
            std::string sum = addStringDoubles(a, b);
            std::cout << a << " + " << b << " = " << sum << "\n";
        } else {
            std::cout << "Invalid input: " << a << " " << b << "\n";
        }
    }

    return 0;
}
