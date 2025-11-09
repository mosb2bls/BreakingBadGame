#ifndef GAME_FILE_H
#define GAME_FILE_H

#include "Common.h"
#include <fstream>
#include <string>
#include <cstdlib>

class File {
    int t[mapSize][mapSize];   // tile indices
    std::string line;
    bool inLayer0 = false;     // true once "layer 0" is found

public:
    // Parse tiles after the line starting with "layer 0".
    // Returns pointer to internal [mapSize][mapSize] matrix.
    int (*read(const std::string& filename))[mapSize] {
        // reset state each call
        inLayer0 = false;

        // zero-init matrix
        for (unsigned int r = 0; r < mapSize; ++r)
            for (unsigned int c = 0; c < mapSize; ++c)
                t[r][c] = 0;

        std::ifstream in(filename);
        if (!in.is_open()) return t;

        int r = 0;
        while (std::getline(in, line)) {
            // Seek the "layer 0" marker first
            if (!inLayer0) {
                // tolerate leading spaces
                if (line.size() >= 7) {
                    // quick trim-left for spaces/tabs
                    size_t p = line.find_first_not_of(" \t");
                    if (p != std::string::npos && line.compare(p, 7, "layer 0") == 0)
                        inLayer0 = true;
                }
                continue;
            }

            if (r >= static_cast<int>(mapSize)) break;

            // CSV parse this row into t[r][*]
            int c = 0;
            std::string token;
            for (size_t i = 0; i < line.size() && c < static_cast<int>(mapSize); ++i) {
                char ch = line[i];
                if (ch == ',') {
                    if (!token.empty()) {
                        t[r][c++] = std::stoi(token);
                        token.clear();
                    }
                }
                else {
                    // skip whitespace; collect digits/signs
                    if (ch != ' ' && ch != '\r' && ch != '\t')
                        token.push_back(ch);
                }
            }
            // last token (no trailing comma)
            if (!token.empty() && c < static_cast<int>(mapSize)) {
                t[r][c++] = std::stoi(token);
            }

            ++r;
        }

        in.close();
        return t;
    }
};

#endif // GAME_FILE_H
