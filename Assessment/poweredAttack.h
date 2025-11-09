#ifndef GAME_POWEREDATTACK_H
#define GAME_POWEREDATTACK_H

#include <cstring>
#include <fstream>

#include "Common.h"
#include "NPCSystem.h"
#include "ProjectileSystem.h"
#include "GamesEngineeringBase.h"
#include "RotateImg.h"

class poweredAttack {
    // UI images
    GamesEngineeringBase::Image bar;
    int barW = 0, barH = 0;
    GamesEngineeringBase::Image ball;
    int ballW = 0, ballH = 0;

public:
    // Default: 30 kills to charge, 5s duration
    poweredAttack()
        : readyKills(30), localKills(0),
        lastSeenGlobalKills(0), active(false),
        duration(5.0f), timer(0.0f)
    {
        std::memset(npcStored, 0, sizeof(npcStored));
        std::memset(projStored, 0, sizeof(projStored));
    }

    // Custom thresholds
    poweredAttack(int ready, float dur)
        : readyKills(ready), localKills(0),
        lastSeenGlobalKills(0), active(false),
        duration(dur), timer(0.0f)
    {
        std::memset(npcStored, 0, sizeof(npcStored));
        std::memset(projStored, 0, sizeof(projStored));
    }

    // Load UI textures
    void loadBar(const char* filename) { bar.load(filename);  barW = (int)bar.width;   barH = (int)bar.height; }
    void loadBall(const char* filename) { ball.load(filename); ballW = (int)ball.width;  ballH = (int)ball.height; }

    // Tick: collect kills while inactive; run timer while active
    void update(float dt, NPCSystem& npcs, ProjectileSystem& npcProj) {
        (void)npcProj; // currently unused by design
        if (dt <= 0.0f) return;

        // Sync kill counter
        const int global = npcs.getKilledCount();
        if (lastSeenGlobalKills == 0) lastSeenGlobalKills = global;
        const int delta = global - lastSeenGlobalKills;

        if (delta > 0) {
            if (!active) {
                localKills += delta;
                if (localKills > readyKills) localKills = readyKills;
            }
            lastSeenGlobalKills = global;
        }

        // Handle active timer
        if (active) {
            timer -= dt;
            if (timer <= 0.0f) {
                if (gFreeze) gFreeze->pop(); // unfreeze world
                active = false;
                timer = 0.0f;
                lastSeenGlobalKills = npcs.getKilledCount();
                npcs.resumeSpawning();
            }
        }
    }

    // Draw vertical bar (left bottom), then stack up to 10 balls (each 3 kills)
    void draw(GamesEngineeringBase::Window& canvas) const {
        const int cw = (int)canvas.getWidth();
        const int ch = (int)canvas.getHeight();

        // Bar frame
        const int outerW = 20, outerH = 200;
        const int innerW = 16, innerH = 190;
        const int innerOffsetX = 2, innerOffsetY = 5;
        const int margin = 10;
        const int outerX = margin;
        const int outerY = ch - margin - outerH;

        unsigned char borderColor[4] = { 255, 255, 255, 255 };
        unsigned char innerBg[4] = { 32,  32,  32,  200 };
        unsigned char ballColor[4] = { 200, 160,   0, 255 };

        // Use texture if size matches, else draw a simple box
        if (barW == outerW && barH == outerH && barW > 0) {
            const float cx = outerX + outerW * 0.5f;
            const float cy = outerY + outerH * 0.5f;
            drawImageRotated(canvas, bar, cx, cy, 0.0f);
        }
        else {
            // Border
            for (int x = 0; x < outerW; ++x) {
                canvas.draw(outerX + x, outerY, borderColor);
                canvas.draw(outerX + x, outerY + outerH - 1, borderColor);
            }
            for (int y = 0; y < outerH; ++y) {
                canvas.draw(outerX, outerY + y, borderColor);
                canvas.draw(outerX + outerW - 1, outerY + y, borderColor);
            }
            // Inner background
            const int innerX = outerX + innerOffsetX;
            const int innerY = outerY + innerOffsetY;
            for (int y = 0; y < innerH; ++y)
                for (int x = 0; x < innerW; ++x)
                    canvas.draw(innerX + x, innerY + y, innerBg);
        }

        // Balls: 1 per 3 kills, max 10
        int balls = localKills / 3;
        if (balls > 10) balls = 10;

        const int innerX = outerX + innerOffsetX;
        const int innerY = outerY + innerOffsetY;
        const float slotH = (float)innerH / 10.0f;

        for (int i = 0; i < balls; ++i) {
            const float cy = innerY + innerH - (i * slotH) - slotH * 0.5f;
            const float cx = innerX + innerW * 0.5f;

            if (ballW > 0 && ballH > 0) {
                drawImageRotated(canvas, ball, cx, cy, 0.0f);
            }
            else {
                // Simple filled square fallback
                const int drawW = 14, drawH = 14;
                const int bx = (int)std::floor(cx - drawW * 0.5f);
                const int by = (int)std::floor(cy - drawH * 0.5f);
                for (int yy = 0; yy < drawH; ++yy)
                    for (int xx = 0; xx < drawW; ++xx)
                        canvas.draw(bx + xx, by + yy, ballColor);
            }
        }
    }

    // Consume charge and start the effect (freeze + stop spawning)
    bool tryActivate(NPCSystem& npcs, ProjectileSystem& npcProj) {
        (void)npcProj; // currently unused by design
        if (active) return false;
        if (localKills < readyKills) return false;
        activate(npcs);
        return true;
    }

    // Queries
    bool  isActive()     const { return active; }
    float getTimeLeft()  const { return active ? timer : 0.0f; }
    int   getBalls()     const { return localKills / 3; }
    int   getLocalKills()const { return localKills; }

    // Save/Load current state
    void serialize(std::ofstream& ofs) const {
        ofs.write(reinterpret_cast<const char*>(&localKills), sizeof(localKills));
        ofs.write(reinterpret_cast<const char*>(&lastSeenGlobalKills), sizeof(lastSeenGlobalKills));
        ofs.write(reinterpret_cast<const char*>(&active), sizeof(active));
        ofs.write(reinterpret_cast<const char*>(&timer), sizeof(timer));
    }
    bool deserialize(std::ifstream& ifs) {
        if (!ifs.good()) return false;
        ifs.read(reinterpret_cast<char*>(&localKills), sizeof(localKills));
        ifs.read(reinterpret_cast<char*>(&lastSeenGlobalKills), sizeof(lastSeenGlobalKills));
        ifs.read(reinterpret_cast<char*>(&active), sizeof(active));
        ifs.read(reinterpret_cast<char*>(&timer), sizeof(timer));
        return true;
    }

private:
    // Config/state
    const int readyKills;         // kills needed to charge
    int  localKills;              // kills collected since last activation
    int  lastSeenGlobalKills;     // snapshot of NPCSystem::killed

    bool  active;                 // effect on/off
    float duration;               // total duration
    float timer;                  // time left

    // Kept for compatibility 
    float prevNpcVx[NPC_MAX_COUNT];
    float prevNpcVy[NPC_MAX_COUNT];
    float prevNpcSpeed[NPC_MAX_COUNT];
    float prevNpcFirePeriod[NPC_MAX_COUNT];
    float prevNpcFireCooldown[NPC_MAX_COUNT];
    bool  npcStored[NPC_MAX_COUNT];

    float prevProjVx[PROJECTILE_MAX_COUNT];
    float prevProjVy[PROJECTILE_MAX_COUNT];
    bool  projStored[PROJECTILE_MAX_COUNT];

    // Start effect: freeze gameplay and pause NPC spawning
    void activate(NPCSystem& npcs) {
        if (gFreeze) gFreeze->push();
        npcs.suspendSpawning();
        localKills = 0;
        lastSeenGlobalKills = npcs.getKilledCount();
        active = true;
        timer = duration;
    }
};

#endif // GAME_POWEREDATTACK_H
