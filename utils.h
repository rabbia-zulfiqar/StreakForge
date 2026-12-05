#ifndef UTILS_H
#define UTILS_H

#include <vector>
#include <string>
#include <sstream>
using namespace std;

// Function template: works for int, double, etc.
template <typename T>
T getMax(T a, T b) {
    return (a > b) ? a : b;
}

// Splits "A|B|C" into {"A","B","C"}
inline vector<string> splitLine(const string& line, char sep = '|') {
    vector<string> parts;
    string part;
    stringstream ss(line);
    while (getline(ss, part, sep)) parts.push_back(part);
    return parts;
}

#endif
