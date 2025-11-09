#ifndef GAME_AOE_H
#define GAME_AOE_H

#include "Common.h"
#include "NPCSystem.h"
#include "GamesEngineeringBase.h"
#include "RotateImg.h"
#include <iostream> // optional debug prints

class AOE {
    // Sprite
    GamesEngineeringBase::Image img;
    int   imgW = 0, imgH = 0;

    // Gameplay params
    float radiusPx = 112.0f; // kill radius
    float cooldown = 20.0f;  // seconds
    float cooldownTimer = 0.0f;

    float duration = 3.0f;   // active time
    float activeTimer = 0.0f;
    bool  active = false;

    float tickPeriod = 0.25f;  // repeated pulses while active
    float tickTimer = 0.0f;

public:
    AOE() {}

    // Assets
    void load(const char* filename) {
        img.load(filename);
        imgW = (int)img.width;
        imgH = (int)img.height;
    }

    // Tuning
    void setRadius(float r) { radiusPx = r; }
    void setCooldown(float c) { cooldown = c; }
    void setDuration(float d) { duration = d; }
    void setTickPeriod(float t) { tickPeriod = t; }

    // Try to activate at hero position
    bool Activate(float heroWorldX, float heroWorldY, NPCSystem& npcs) {
        if (cooldownTimer > 0.0f) return false;
        if (active) return false;
        if (gFreeze && gFreeze->isFrozen()) return false;

        active = true;
        activeTimer = duration;
        cooldownTimer = cooldown;
        tickTimer = 0.0f;

        Effect(npcs, heroWorldX, heroWorldY); // first pulse immediately
        return true;
    }

    // Kill all alive NPCs within radius (spawns corpse, counts kill)
    void Effect(NPCSystem& npcs, float heroWorldX, float heroWorldY) {
        NPC* pool = npcs.getPool();
        int   nCount = npcs.getCountActive();
        float r2 = radiusPx * radiusPx;
        float corpseDur = npcs.getCorpseDuration();

        int killedLocal = 0;
        for (int i = 0; i < nCount; ++i) {
            NPC& n = pool[i];
            if (!n.alive) continue;

            float dx = n.x - heroWorldX;
            float dy = n.y - heroWorldY;
            if (dx * dx + dy * dy <= r2) {
                n.alive = false;
                n.vx = n.vy = 0.0f;
                n.showCorpse = true;
                n.entered = true;
                n.corpseTimer = (corpseDur <= 0.0f) ? -1.0f : corpseDur;
                npcs.incrementKilled();
                ++killedLocal;
            }
        }
        if (killedLocal > 0) std::cout << "[AOE] killed " << killedLocal << " NPC(s)\n";
    }

    // Timers + repeated pulses while active
    void update(float dt, NPCSystem& npcs, float heroWorldX, float heroWorldY) {
        if (dt > 0.0f && cooldownTimer > 0.0f) cooldownTimer -= dt;
        if (!active) return;

        activeTimer -= dt;
        if (activeTimer <= 0.0f) {
            active = false;
            activeTimer = 0.0f;
            return;
        }

        if (tickPeriod <= 0.0f) {
            // continuous effect
            Effect(npcs, heroWorldX, heroWorldY);
        }
        else {
            // pulse effect
            tickTimer -= dt;
            while (tickTimer <= 0.0f) {
                Effect(npcs, heroWorldX, heroWorldY);
                tickTimer += tickPeriod;
            }
        }
    }

    // Draw AOE centered on hero
    void draw(GamesEngineeringBase::Window& canvas,
        float offX, float offY,
        float heroWorldX, float heroWorldY) const
    {
        if (!active) return;
        if (imgW <= 0 || imgH <= 0) return;

        const float sx = heroWorldX - offX;
        const float sy = heroWorldY - offY;
        drawImageRotated(canvas, img, sx, sy, 0.0f);
    }

    // UI helpers
    float getCooldownTimer() const { return cooldownTimer; }
    bool  isActive()        const { return active; }
};

#endif // GAME_AOE_H
