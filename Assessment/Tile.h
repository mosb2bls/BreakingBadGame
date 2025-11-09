#ifndef GAME_TILE_H
#define GAME_TILE_H

#include "Common.h"
#include "GamesEngineeringBase.h"
#include <cmath>

class tile {
    GamesEngineeringBase::Image image;
    GamesEngineeringBase::Image padImg;
    static constexpr int tileSize = 32;
    static constexpr int padTiles = 8;
    static constexpr int padPx = padTiles * tileSize;

public:
    tile() {}

    // load main chunk image
    void load(const std::string& filename) { image.load(filename); }

    // load pad/tile image used for repeating edges
    void loadPad(const std::string& filename) { padImg.load(filename); }

    int width() const { return static_cast<int>(image.width); }
    int height() const { return static_cast<int>(image.height); }

    // world size includes padding on both sides
    float worldWidth() const { return static_cast<float>(image.width) + 2.0f * static_cast<float>(padPx); }
    float worldHeight() const { return static_cast<float>(image.height) + 2.0f * static_cast<float>(padPx); }

    // Draw the world to the canvas using an offset (offX, offY) in world coords.
    // Offsets are in pixels and represent the top-left world coordinate to show at screen (0,0).
    void draw(GamesEngineeringBase::Window& canvas, float offX, float offY) const {
        const int cw = static_cast<int>(canvas.getWidth());
        const int ch = static_cast<int>(canvas.getHeight());
        const int padW = static_cast<int>(padImg.width);
        const int padH = static_cast<int>(padImg.height);

        for (int y = 0; y < ch; ++y) {
            float worldY = static_cast<float>(y) + offY;
            int srcY = static_cast<int>(std::floor(worldY - static_cast<float>(padPx)));
            for (int x = 0; x < cw; ++x) {
                float worldX = static_cast<float>(x) + offX;
                int srcX = static_cast<int>(std::floor(worldX - static_cast<float>(padPx)));
                if (srcX >= 0 && srcY >= 0 && srcX < static_cast<int>(image.width) && srcY < static_cast<int>(image.height)) {
                    canvas.draw(x, y, image.atUnchecked(srcX, srcY));
                    continue;
                }
                if (padW > 0 && padH > 0) {
                    int worldXi = static_cast<int>(std::floor(worldX));
                    int worldYi = static_cast<int>(std::floor(worldY));
                    int tx = worldXi % padW; if (tx < 0) tx += padW;
                    int ty = worldYi % padH; if (ty < 0) ty += padH;
                    canvas.draw(x, y, padImg.atUnchecked(tx, ty));
                }
            }
        }
    }

    // drawAt: place chunk image at a screen position (used by chunked infinite mode)
    void drawAt(GamesEngineeringBase::Window& canvas, int screenX, int screenY) const {
        const int cw = static_cast<int>(canvas.getWidth());
        const int ch = static_cast<int>(canvas.getHeight());
        const int w = static_cast<int>(image.width);
        const int h = static_cast<int>(image.height);
        for (int y = 0; y < h; ++y) {
            int py = screenY + y;
            if (py < 0 || py >= ch) continue;
            for (int x = 0; x < w; ++x) {
                int px = screenX + x;
                if (px < 0 || px >= cw) continue;
                canvas.draw(px, py, image.atUnchecked(x, y));
            }
        }
    }
};

#endif // GAME_TILE_H
