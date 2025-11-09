#ifndef GAME_HERO_H
#define GAME_HERO_H

#include "Common.h"
#include "GamesEngineeringBase.h"

class hero {
    GamesEngineeringBase::Image img; // hero sprite
public:
    hero() {}

    // Load hero image from file
    void load(const std::string& filename) { img.load(filename); }

    // Draw hero centered on the screen
    void draw(GamesEngineeringBase::Window& canvas) const {
        const int w = static_cast<int>(img.width);
        const int h = static_cast<int>(img.height);
        const int cw = static_cast<int>(canvas.getWidth());
        const int ch = static_cast<int>(canvas.getHeight());

        const int cx = cw / 2 - w / 2;
        const int cy = ch / 2 - h / 2;

        // Blit with alpha check (skip fully transparent pixels)
        for (int y = 0; y < h; ++y) {
            const int py = cy + y;
            if (py < 0 || py >= ch) continue;

            for (int x = 0; x < w; ++x) {
                const int px = cx + x;
                if (px < 0 || px >= cw) continue;

                const unsigned char* rgba = img.atUnchecked(x, y);
                if (rgba[3] == 0) continue;        // alpha == 0 -> skip
                canvas.draw(px, py, img.atUnchecked(x, y));
            }
        }
    }

    // Sprite size helpers
    int   width()  const { return static_cast<int>(img.width); }
    int   height() const { return static_cast<int>(img.height); }

    // Collision radius (half of max dimension)
    float radius() const {
        const int w = width(), h = height();
        return static_cast<float>((w > h ? w : h)) * 0.5f;
    }
};

#endif // GAME_HERO_H
