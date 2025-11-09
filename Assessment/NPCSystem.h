#ifndef GAME_NPCSYSTEM_H
#define GAME_NPCSYSTEM_H
#include <iostream>
#include "Common.h"
#include "GamesEngineeringBase.h"
#include <cmath>
#include <cstdlib>
#include <fstream>
#include "Freeze.h"

#ifndef NPC_MAX_COUNT
#define NPC_MAX_COUNT 50
#endif

// NPC behaviours
enum NPCBehaviour {
    NPC_BEHAVIOUR_CHASE = 0,
    NPC_BEHAVIOUR_STATIC_SHOOTER = 1
};

// NPC record
struct NPC {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float speed = 40.0f;
    bool alive = false;
    bool entered = false;      // true once it's inside the real map area
    float fireCooldown = 0.0f; // used only by static shooter
    float firePeriod = 1.5f;   // default shooting period for static shooter
    bool showCorpse = false;
    float corpseTimer = 0.0f;
    int behaviour = NPC_BEHAVIOUR_CHASE; // chase or static shooter
	
};

class NPCSystem {
    GamesEngineeringBase::Image sprite;           // chaser sprite
    int spriteW = 0, spriteH = 0;
    GamesEngineeringBase::Image staticShooter;
    int staticShooterW = 0, staticShooterH = 0;
    GamesEngineeringBase::Image corpse;
    int corpseW = 0, corpseH = 0;

    float worldW = 0.0f, worldH = 0.0f;
	float centerX = 0.0f, centerY = 0.0f; 
    int padPx = 0;
    int realW = 0, realH = 0;

    float spawnCooldown = 0.0f;
    float spawnPeriod = 1.5f;
    bool spawnSuspended = false;
    float corpseDuration = 2.0f;

    int killed = 0;

    NPC pool[NPC_MAX_COUNT];
    int countActive = 0;

    bool infiniteMode = false;

    static float urandf(float a, float b) {
        return a + (b - a) * (float(std::rand()) / float(RAND_MAX));
    }

    void addNPC(const NPC& n) {
        if (countActive < NPC_MAX_COUNT) {
            pool[countActive] = n;
            ++countActive;
        }
    }

    void compact() {
        int w = 0;
        for (int r = 0; r < countActive; ++r) {
            if (pool[r].alive || pool[r].showCorpse) {
                if (w != r) pool[w] = pool[r];
                ++w;
            }
        }
        countActive = w;
    }

public:
    NPCSystem() {
        for (int i = 0; i < NPC_MAX_COUNT; ++i) pool[i] = NPC();
        countActive = 0; killed = 0;
        infiniteMode = false;
    }

    // finite-mode configure
    void configure(float worldW_, float worldH_, int realImageW, int realImageH, int padPx_) {
        worldW = worldW_; worldH = worldH_;
        realW = realImageW; realH = realImageH; padPx = padPx_;
        infiniteMode = false;
    }

    // configure for infinite mode
    void configureInfinite(float worldW_, float worldH_) {
        worldW = worldW_; worldH = worldH_;
        realW = 0; realH = 0; padPx = 0;
        infiniteMode = true;
    }
    void setInfiniteCenter(float centerX_, float centerY_) {
        
		centerX = centerX_;
		centerY = centerY_;
        // no-op for now; could be used for spawn logic
	}

    void loadSprite(const char* filename) { sprite.load(filename); spriteW = static_cast<int>(sprite.width); spriteH = static_cast<int>(sprite.height); }
    void loadStaticSprite(const char* filename) { staticShooter.load(filename); staticShooterW = static_cast<int>(staticShooter.width); staticShooterH = static_cast<int>(staticShooter.height); }
    void loadCorpseSprite(const char* filename) { corpse.load(filename); corpseW = static_cast<int>(corpse.width); corpseH = static_cast<int>(corpse.height); }

    void setSpawnPeriod(float s) { if (s > 0.0f) spawnPeriod = s; }
    void suspendSpawning() { spawnSuspended = true; }
    void resumeSpawning() { spawnSuspended = false; }
    bool isSpawningSuspended() const { return spawnSuspended; }
    void setCorpseDuration(float s) { corpseDuration = s; }
    float getCorpseDuration() const { return corpseDuration; }
    int getCountActive() const { return countActive; }
    NPC* getPool() { return pool; }
    int getSpriteW() const { return spriteW; }
    int getSpriteH() const { return spriteH; }
    void incrementKilled() { ++killed; }
    int getKilledCount() const { return killed; }
    void resetKilled() { killed = 0; }

    bool hasActiveStaticShooter() const {
        for (int i = 0; i < countActive; ++i)
            if (pool[i].alive && pool[i].behaviour == NPC_BEHAVIOUR_STATIC_SHOOTER) return true;
        return false;
    }

    // spawn helpers (finite mode uses map bounds; infinite uses center-based)
    void spawnStatic() {
        if (hasActiveStaticShooter()) return;
        const float minX = float(padPx);
        const float maxX = float(padPx + realW);
        const float minY = float(padPx);
        const float maxY = float(padPx + realH);

        NPC n;
        n.behaviour = NPC_BEHAVIOUR_STATIC_SHOOTER;
        n.x = (minX + maxX) * 0.5f + urandf(-realW * 0.2f, realW * 0.2f);
        n.y = (minY + maxY) * 0.5f + urandf(-realH * 0.2f, realH * 0.2f);
        n.vx = n.vy = 0.0f;
        n.alive = true;
        n.entered = true;
        n.firePeriod = 3.0f;
        n.fireCooldown = 0.0f;
        n.showCorpse = false;
        n.corpseTimer = 0.0f;
        addNPC(n);
    }

    void spawnStaticAround() {
        if (hasActiveStaticShooter()) return;
        NPC n;
        n.behaviour = NPC_BEHAVIOUR_STATIC_SHOOTER;
        n.x = centerX + urandf(-500.0f, 500.0f);
        n.y = centerY + urandf(-500.0f, 500.0f);
        n.vx = n.vy = 0.0f;
        n.alive = true;
        n.entered = true;
        n.firePeriod = 3.0f;
        n.fireCooldown = 0.0f;
        n.showCorpse = false;
        n.corpseTimer = 0.0f;
        addNPC(n);
    }

    void spawnChaser() {
        const float margin = 16.0f;
        const float minX = float(padPx);
        const float maxX = float(padPx + realW);
        const float minY = float(padPx);
        const float maxY = float(padPx + realH);

        int side = std::rand() % 4;
        float sx, sy;
        switch (side) {
        case 0: sx = minX - margin; sy = urandf(minY, maxY); break;
        case 1: sx = maxX + margin; sy = urandf(minY, maxY); break;
        case 2: sx = urandf(minX, maxX); sy = minY - margin; break;
        default: sx = urandf(minX, maxX); sy = maxY + margin; break;
        }

        float tx = (minX + maxX) * 0.5f;
        float ty = (minY + maxY) * 0.5f;
        float dx = tx - sx, dy = ty - sy;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len < 1e-4f) { dx = 1.0f; dy = 0.0f; len = 1.0f; }

        NPC n;
        n.behaviour = NPC_BEHAVIOUR_CHASE;
        n.x = sx; n.y = sy;
        n.speed = 40.0f;
        float spd = n.speed * urandf(0.85f, 1.15f);
        n.vx = spd * (dx / len);
        n.vy = spd * (dy / len);
        n.alive = true;
        n.entered = false;
        n.firePeriod = 0.0f;
        n.fireCooldown = 0.0f;
        n.showCorpse = false;
        n.corpseTimer = 0.0f;
        addNPC(n);
    }

    void spawnChaserAround(float centerX, float centerY) {
        float dist = urandf(220.0f, 420.0f);
        float ang = urandf(0.0f, 3.14159265f * 2.0f);
        float sx = centerX + std::cosf(ang) * dist;
        float sy = centerY + std::sinf(ang) * dist;

        float tx = centerX;
        float ty = centerY;
        float dx = tx - sx, dy = ty - sy;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len < 1e-4f) { dx = 1.0f; dy = 0.0f; len = 1.0f; }

        NPC n;
        n.behaviour = NPC_BEHAVIOUR_CHASE;
        n.x = sx; n.y = sy;
        n.speed = 40.0f;
        float spd = n.speed * urandf(0.85f, 1.15f);
        n.vx = spd * (dx / len);
        n.vy = spd * (dy / len);
        n.alive = true;
        n.entered = false;
        n.firePeriod = 0.0f;
        n.fireCooldown = 0.0f;
        n.showCorpse = false;
        n.corpseTimer = 0.0f;
        addNPC(n);
    }

    // autoSpawnChasers now takes center coords (for infinite mode)
    void autoSpawnChasers(float dt, float centerX, float centerY) {
        if (gFreeze && gFreeze->isFrozen()) return; // freeze respect
        if (spawnSuspended) return;
        spawnCooldown -= dt;
        while (spawnCooldown <= 0.0f) {
            if (infiniteMode) spawnChaserAround(centerX, centerY);
            else spawnChaser();
            spawnCooldown += spawnPeriod;
        }
    }

    // update NPCs: movement, corpse timers and culling
    void update(float dt, float targetX, float targetY) {
        if (gFreeze && gFreeze->isFrozen()) return; // freeze respect
        if (dt <= 0.0f) return;

        const float minX = float(padPx);
        const float maxX = float(padPx + realW);
        const float minY = float(padPx);
        const float maxY = float(padPx + realH);

        for (int i = 0; i < countActive; ++i) {
            NPC& n = pool[i];
            if (!n.alive) {
                if (n.showCorpse && n.corpseTimer > 0.0f) {
                    n.corpseTimer -= dt;
                    if (n.corpseTimer <= 0.0f) n.showCorpse = false;
                }
                continue;
            }
            if (n.behaviour == NPC_BEHAVIOUR_CHASE) {
                float dx = targetX - n.x;
                float dy = targetY - n.y;
                float len = std::sqrt(dx * dx + dy * dy);
                if (len < 1e-4f) { dx = 1.0f; dy = 0.0f; len = 1.0f; }
                float spd = n.speed;
                n.vx = spd * (dx / len);
                n.vy = spd * (dy / len);
                n.x += n.vx * dt;
                n.y += n.vy * dt;
            }

            if (!infiniteMode) {
                if (n.x >= minX && n.x <= maxX && n.y >= minY && n.y <= maxY) n.entered = true;
                else if (n.entered) n.alive = false;

                if (n.x < -256.0f || n.y < -256.0f || n.x > worldW + 256.0f || n.y > worldH + 256.0f) n.alive = false;
            }
            else {
				if (n.x < centerX - 1000.0f || n.y < centerY - 1000.0f || n.x > centerX + 1000.0f || n.y > centerY + 1000.0f)
                    n.alive = false;
            }
        }

        compact();

        if (!hasActiveStaticShooter() && !spawnSuspended) {
            if (infiniteMode) {
              
                spawnStaticAround();
            }
            else {
				spawnStatic();
            }

            
        }
    }

    // draw NPCs (including corpse frames)
    void draw(GamesEngineeringBase::Window& canvas, float offX, float offY) const {
        const int cw = static_cast<int>(canvas.getWidth());
        const int ch = static_cast<int>(canvas.getHeight());

        for (int i = 0; i < countActive; ++i) {
            const NPC& n = pool[i];
            if (n.showCorpse) {
                if (corpseW <= 0 || corpseH <= 0) continue;
                float sx_f = n.x - offX - corpseW * 0.5f;
                float sy_f = n.y - offY - corpseH * 0.5f;
                int sx = static_cast<int>(std::floor(sx_f)), sy = static_cast<int>(std::floor(sy_f));
                if (sx + corpseW < 0 || sy + corpseH < 0 || sx >= cw || sy >= ch) continue;
                for (int y = 0; y < corpseH; ++y) {
                    int py = sy + y; if (py < 0 || py >= ch) continue;
                    for (int x = 0; x < corpseW; ++x) {
                        int px = sx + x; if (px < 0 || px >= cw) continue;
                        const unsigned char* p = corpse.atUnchecked(x, y);
                        if (p[3] == 0) continue;
                        canvas.draw(px, py, corpse.atUnchecked(x, y));
                    }
                }
                continue;
            }
            if (!n.alive) continue;
            const GamesEngineeringBase::Image* img = &sprite;
            int w = spriteW, h = spriteH;
            if (n.behaviour == NPC_BEHAVIOUR_STATIC_SHOOTER && staticShooterW > 0 && staticShooterH > 0) {
                img = &staticShooter; w = staticShooterW; h = staticShooterH;
            }
            float sx_f = n.x - offX - w * 0.5f;
            float sy_f = n.y - offY - h * 0.5f;
            int sx = static_cast<int>(std::floor(sx_f)), sy = static_cast<int>(std::floor(sy_f));
            if (sx + w < 0 || sy + h < 0 || sx >= cw || sy >= ch) continue;
            for (int y = 0; y < h; ++y) {
                int py = sy + y; if (py < 0 || py >= ch) continue;
                for (int x = 0; x < w; ++x) {
                    int px = sx + x; if (px < 0 || px >= cw) continue;
                    const unsigned char* p = img->atUnchecked(x, y);
                    if (p[3] == 0) continue;
                    canvas.draw(px, py, img->atUnchecked(x, y));
                }
            }
        }
    }

    // serialization
    void serialize(std::ofstream& ofs) const {
        ofs.write(reinterpret_cast<const char*>(&countActive), sizeof(countActive));
        ofs.write(reinterpret_cast<const char*>(&killed), sizeof(killed));
        for (int i = 0; i < countActive; ++i) {
            const NPC& n = pool[i];
            ofs.write(reinterpret_cast<const char*>(&n.x), sizeof(n.x));
            ofs.write(reinterpret_cast<const char*>(&n.y), sizeof(n.y));
            ofs.write(reinterpret_cast<const char*>(&n.vx), sizeof(n.vx));
            ofs.write(reinterpret_cast<const char*>(&n.vy), sizeof(n.vy));
            ofs.write(reinterpret_cast<const char*>(&n.speed), sizeof(n.speed));
            ofs.write(reinterpret_cast<const char*>(&n.alive), sizeof(n.alive));
            ofs.write(reinterpret_cast<const char*>(&n.entered), sizeof(n.entered));
            ofs.write(reinterpret_cast<const char*>(&n.fireCooldown), sizeof(n.fireCooldown));
            ofs.write(reinterpret_cast<const char*>(&n.firePeriod), sizeof(n.firePeriod));
            ofs.write(reinterpret_cast<const char*>(&n.showCorpse), sizeof(n.showCorpse));
            ofs.write(reinterpret_cast<const char*>(&n.corpseTimer), sizeof(n.corpseTimer));
            ofs.write(reinterpret_cast<const char*>(&n.behaviour), sizeof(n.behaviour));
        }
    }

    bool deserialize(std::ifstream& ifs) {
        if (!ifs.good()) return false;
        ifs.read(reinterpret_cast<char*>(&countActive), sizeof(countActive));
        ifs.read(reinterpret_cast<char*>(&killed), sizeof(killed));
        if (countActive < 0 || countActive > NPC_MAX_COUNT) return false;
        for (int i = 0; i < countActive; ++i) {
            NPC& n = pool[i];
            ifs.read(reinterpret_cast<char*>(&n.x), sizeof(n.x));
            ifs.read(reinterpret_cast<char*>(&n.y), sizeof(n.y));
            ifs.read(reinterpret_cast<char*>(&n.vx), sizeof(n.vx));
            ifs.read(reinterpret_cast<char*>(&n.vy), sizeof(n.vy));
            ifs.read(reinterpret_cast<char*>(&n.speed), sizeof(n.speed));
            ifs.read(reinterpret_cast<char*>(&n.alive), sizeof(n.alive));
            ifs.read(reinterpret_cast<char*>(&n.entered), sizeof(n.entered));
            ifs.read(reinterpret_cast<char*>(&n.fireCooldown), sizeof(n.fireCooldown));
            ifs.read(reinterpret_cast<char*>(&n.firePeriod), sizeof(n.firePeriod));
            ifs.read(reinterpret_cast<char*>(&n.showCorpse), sizeof(n.showCorpse));
            ifs.read(reinterpret_cast<char*>(&n.corpseTimer), sizeof(n.corpseTimer));
            ifs.read(reinterpret_cast<char*>(&n.behaviour), sizeof(n.behaviour));
        }
        return true;
    }
};

#endif // GAME_NPCSYSTEM_H
