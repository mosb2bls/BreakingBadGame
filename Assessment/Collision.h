#ifndef GAME_COLLISION_H
#define GAME_COLLISION_H

#include "Common.h"
#include "ProjectileSystem.h"
#include "NPCSystem.h"
#include "Hero.h"


class Collision {
public:
    // circle vs circle
    static bool circleCollision(float x1, float y1, float r1, float x2, float y2, float r2) {
        float dx = x2 - x1; float dy = y2 - y1;
        float dist2 = dx * dx + dy * dy;
        float rr = r1 + r2;
        return dist2 <= rr * rr;
    }

    // check hero vs npc; returns first colliding NPC index or -1
    static int heroNPC(float heroWorldX, float heroWorldY, const hero& h, NPCSystem& npcs) {
        float hr = h.radius();
        NPC* npcPool = npcs.getPool();
        int nCount = npcs.getCountActive();
        float npcR = static_cast<float>(max(1, npcs.getSpriteW())) * 0.5f;
        for (int i = 0; i < nCount; ++i) {
            if (!npcPool[i].alive) continue;
            if (circleCollision(heroWorldX, heroWorldY, hr, npcPool[i].x, npcPool[i].y, npcR)) return i;
        }
        return -1;
    }

    // hero projectiles vs NPCs — hero projectiles destroy NPCs, mark corpse and increment killed
    static void projectileNPC(ProjectileSystem& projSys, NPCSystem& npcs) {
        Projectile* pool = projSys.getPool();
        int pCount = projSys.getCountActive();
        NPC* npcPool = npcs.getPool();
        int nCount = npcs.getCountActive();
        float npcR = static_cast<float>(max(1, npcs.getSpriteW())) * 0.5f;
        float projR = static_cast<float>(max(1, projSys.getSpriteW())) * 0.5f;

        for (int pi = 0; pi < pCount; ++pi) {
            Projectile& p = pool[pi];
            if (!p.alive) continue;
            if (p.owner != 0) continue; // only hero projectiles
            for (int ni = 0; ni < nCount; ++ni) {
                NPC& n = npcPool[ni];
                if (!n.alive) continue;
                if (circleCollision(p.x, p.y, projR, n.x, n.y, npcR)) {
                    p.alive = false;
                    n.alive = false;
                    n.showCorpse = true;
                    float d = npcs.getCorpseDuration();
                    if (d <= 0.0f) n.corpseTimer = -1.0f; else n.corpseTimer = d;
                    npcs.incrementKilled();
                    break;
                }
            }
        }
    }

    // NPC projectiles vs hero — sets heroHit true if hit (and kills projectile)
    static void projectileHero(ProjectileSystem& projSys, float heroWorldX, float heroWorldY, hero& h, bool& heroHit) {
        Projectile* pool = projSys.getPool();
        int pCount = projSys.getCountActive();
        float projR = static_cast<float>(max(1, projSys.getSpriteW())) * 0.5f;
        float hr = h.radius();
        heroHit = false;
        for (int pi = 0; pi < pCount; ++pi) {
            Projectile& p = pool[pi];
            if (!p.alive) continue;
            if (p.owner != 1) continue; // only NPC projectiles
            if (circleCollision(p.x, p.y, projR, heroWorldX, heroWorldY, hr)) {
                p.alive = false;
                heroHit = true;
            }
        }
    }
};

#endif // GAME_COLLISION_H
