#ifndef GAME_LIFESYSTEM_H
#define GAME_LIFESYSTEM_H

#include "Common.h"
#include "GamesEngineeringBase.h"
#include <fstream>
#include <algorithm>

class LifeSystem {
    GamesEngineeringBase::Image heartImg;
    int heartW = 14, heartH = 14;
    int lives;
    int maxLives;
    float invulnTimer;
    float invulnDuration;

public:
    // startLives: initial number of lives, invulnSec: invulnerability length after hit
    LifeSystem(int startLives = 5, float invulnSec = 1.0f)
        : heartW(14), heartH(14), lives(startLives), maxLives(startLives),
        invulnTimer(0.0f), invulnDuration(invulnSec)
    {
    }

    // load custom heart sprite (RGBA). If loading succeeds the heart dimensions are used.
    void loadHeart(const char* filename) {
        heartImg.load(filename);
        if (heartImg.width > 0 && heartImg.height > 0) {
            heartW = static_cast<int>(heartImg.width);
            heartH = static_cast<int>(heartImg.height);
        }
    }

    // reset lives to new value (and reset invulnerability)
    void reset(int newLives = 5) {
        maxLives = newLives;
        lives = newLives;
        invulnTimer = 0.0f;
    }

    // update timers
    void update(float dt) {
        if (invulnTimer > 0.0f) {
            invulnTimer -= dt;
            if (invulnTimer < 0.0f) invulnTimer = 0.0f;
        }
    }

    // attempt to take a hit; returns true if life actually decremented
    bool hit() {
        if (invulnTimer > 0.0f) return false;
        if (lives <= 0) return false;
        --lives;
        invulnTimer = invulnDuration;
        return true;
    }

    int getLives() const { return lives; }
    int getMaxLives() const { return maxLives; }
    bool isDead() const { return lives <= 0; }
    bool isInvulnerable() const { return invulnTimer > 0.0f; }
    float getInvulnLeft() const { return invulnTimer; }

    // draw hearts top-right of the canvas
    void draw(GamesEngineeringBase::Window& canvas) const {
        const int margin = 10;
        const int spacing = 4;
        int cw = static_cast<int>(canvas.getWidth());
        int heartX = cw - margin - heartW;
        int heartY = margin;
        unsigned char red[4] = { 200,20,20,255 };

        for (int i = 0; i < lives && i < maxLives; ++i) {
            int bx = heartX - i * (heartW + spacing);
            int by = heartY;
            float cx = static_cast<float>(bx + heartW / 2);
            float cy = static_cast<float>(by + heartH / 2);
            if (heartImg.width > 0 && heartImg.height > 0) {
                drawImageRotated(canvas, heartImg, cx, cy, 0.0f);
            }
            else {
                for (int yy = 0; yy < heartH; ++yy)
                    for (int xx = 0; xx < heartW; ++xx)
                        canvas.draw(bx + xx, by + yy, red);
            }
        }
    }

    // binary serialization 
    void serialize(std::ofstream& ofs) const {
        ofs.write(reinterpret_cast<const char*>(&lives), sizeof(lives));
        ofs.write(reinterpret_cast<const char*>(&invulnTimer), sizeof(invulnTimer));
    }

    // read from ifs; returns false on failure
    bool deserialize(std::ifstream& ifs) {
        if (!ifs.good()) return false;
        ifs.read(reinterpret_cast<char*>(&lives), sizeof(lives));
        ifs.read(reinterpret_cast<char*>(&invulnTimer), sizeof(invulnTimer));
        if (lives < 0) lives = 0;
        return true;
    }
};

#endif // GAME_LIFESYSTEM_H
