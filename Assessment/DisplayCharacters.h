#ifndef GAME_DISPLAYCHARACTERS_H
#define GAME_DISPLAYCHARACTERS_H

#include "Common.h"
#include "GamesEngineeringBase.h"

#include <cctype>
#include <cstdint>
#include <string>

class DisplayCharacters {
    // compact 5x7 glyphs
    struct Glyph { char ch; uint8_t bits[5]; };

    
    inline static const Glyph glyphs[] = {
        {'0', {0x3E, 0x51, 0x49, 0x45, 0x3E}},
        {'1', {0x00, 0x42, 0x7F, 0x40, 0x00}},
        {'2', {0x42, 0x61, 0x51, 0x49, 0x46}},
        {'3', {0x21, 0x41, 0x45, 0x4B, 0x31}},
        {'4', {0x18, 0x14, 0x12, 0x7F, 0x10}},
        {'5', {0x27, 0x45, 0x45, 0x45, 0x39}},
        {'6', {0x3C, 0x4A, 0x49, 0x49, 0x30}},
        {'7', {0x01, 0x71, 0x09, 0x05, 0x03}},
        {'8', {0x36, 0x49, 0x49, 0x49, 0x36}},
        {'9', {0x06, 0x49, 0x49, 0x29, 0x1E}},
        {':', {0x00,0x36,0x36,0x00,0x00}},
        {'.', {0x00,0x40,0x60,0x00,0x00}},
        {',', {0x00,0x80,0x60,0x00,0x00}},
        {'-', {0x08,0x08,0x08,0x08,0x08}},
        {' ', {0x00,0x00,0x00,0x00,0x00}},
        {'A', {0x7E,0x11,0x11,0x11,0x7E}},
        {'B', {0x7F,0x49,0x49,0x49,0x36}},
        {'C', {0x3E,0x41,0x41,0x41,0x22}},
        {'D', {0x7F,0x41,0x41,0x22,0x1C}},
        {'E', {0x7F,0x49,0x49,0x49,0x41}},
        {'F', {0x7F,0x09,0x09,0x09,0x01}},
        {'G', {0x3E,0x41,0x49,0x49,0x7A}},
        {'H', {0x7F,0x08,0x08,0x08,0x7F}},
        {'I', {0x00,0x41,0x7F,0x41,0x00}},
        {'J', {0x20,0x40,0x41,0x3F,0x01}},
        {'K', {0x7F,0x08,0x14,0x22,0x41}},
        {'L', {0x7F,0x40,0x40,0x40,0x40}},
        {'M', {0x7F,0x02,0x04,0x02,0x7F}},
        {'N', {0x7F,0x04,0x08,0x10,0x7F}},
        {'O', {0x3E,0x41,0x41,0x41,0x3E}},
        {'P', {0x7F,0x09,0x09,0x09,0x06}},
        {'Q', {0x3E,0x41,0x51,0x21,0x5E}},
        {'R', {0x7F,0x09,0x19,0x29,0x46}},
        {'S', {0x46,0x49,0x49,0x49,0x31}},
        {'T', {0x01,0x01,0x7F,0x01,0x01}},
        {'U', {0x3F,0x40,0x40,0x40,0x3F}},
        {'V', {0x1F,0x20,0x40,0x20,0x1F}},
        {'W', {0x7F,0x20,0x10,0x20,0x7F}},
        {'X', {0x63,0x14,0x08,0x14,0x63}},
        {'Y', {0x07,0x08,0x70,0x08,0x07}},
        {'Z', {0x61,0x51,0x49,0x45,0x43}}
    };

    inline static const int glyphCount = static_cast<int>(sizeof(glyphs) / sizeof(glyphs[0]));

public:
    DisplayCharacters() = default;

    
    inline void drawString(GamesEngineeringBase::Window& canvas, int x, int y,
        const std::string& s, int sizePx = 1,
        const unsigned char color_in[4] = nullptr) const
    {
        unsigned char defaultColor[4] = { 255,255,255,255 };
        unsigned char workingColor[4];
        if (color_in) {
            workingColor[0] = color_in[0]; workingColor[1] = color_in[1];
            workingColor[2] = color_in[2]; workingColor[3] = color_in[3];
        }
        else {
            workingColor[0] = defaultColor[0]; workingColor[1] = defaultColor[1];
            workingColor[2] = defaultColor[2]; workingColor[3] = defaultColor[3];
        }

        int cx = x;
        for (char cc : s) {
            char c = cc;
            if (c >= 'a' && c <= 'z') c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            const uint8_t* g = findGlyph(c);
            if (!g) {
               
                for (int yy = 0; yy < 7 * sizePx; ++yy)
                    for (int xx = 0; xx < 5 * sizePx; ++xx)
                        canvas.draw(cx + xx, y + yy, workingColor);
                cx += (5 + 1) * sizePx;
                continue;
            }
            for (int col = 0; col < 5; ++col) {
                uint8_t columnBits = g[col];
                for (int row = 0; row < 7; ++row) {
                    if (((columnBits >> row) & 0x1) == 0) continue;
                    int px = cx + col * sizePx;
                    int py = y + row * sizePx;
                    for (int sy = 0; sy < sizePx; ++sy)
                        for (int sx = 0; sx < sizePx; ++sx)
                            canvas.draw(px + sx, py + sy, workingColor);
                }
            }
            cx += (5 + 1) * sizePx;
        }
    }

private:
    // return pointer to glyph bit array for char c, or nullptr if not found
    inline const uint8_t* findGlyph(char c) const {
        for (int i = 0; i < glyphCount; ++i) {
            if (glyphs[i].ch == c) return glyphs[i].bits;
        }
        return nullptr;
    }
};

#endif
