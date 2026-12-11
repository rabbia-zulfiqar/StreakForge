#ifndef COMMON_UTILS_H
#define COMMON_UTILS_H

#include <sstream>
#include <string>
#include <vector>

// Function template: highest of two values (points or streak)
template <typename T>
T getMax(T a, T b) {
    return (a > b) ? a : b;
}

// Splits "A|B|C" into {"A", "B", "C"}
inline std::vector<std::string> splitLine(const std::string& line, char sep = '|') {
    std::vector<std::string> parts;
    std::string part;
    std::stringstream ss(line);
    while (std::getline(ss, part, sep)) parts.push_back(part);
    return parts;
}

#endif
