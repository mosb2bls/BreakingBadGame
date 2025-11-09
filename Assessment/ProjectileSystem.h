#ifndef GAME_PROJECTILE_H
#define GAME_PROJECTILE_H



#include <iostream>
#include <cmath>
#include <algorithm>
#include <fstream>

#include "Common.h"              // extern Freeze* gFreeze;
#include "GamesEngineeringBase.h"
#include "NPCSystem.h"           // needed for NPC auto-fire
#include "RotateImg.h"           // drawImageRotated

// Maximum number of active projectiles kept in the pool.
// Tune to avoid overflow and keep performance predictable.
#ifndef PROJECTILE_MAX_COUNT
#define PROJECTILE_MAX_COUNT 256
#endif

// -----------------------------------------------------------------------------
/** @brief POD describing a single projectile in world space. */
struct Projectile {
    float x = 0.0f;   ///< world X
    float y = 0.0f;   ///< world Y
    float vx = 0.0f;   ///< velocity X (pixels/sec)
    float vy = 0.0f;   ///< velocity Y (pixels/sec)
    float speed = 0.0f;   ///< cached |v| for convenience
    bool  alive = false;  ///< active flag (eligible for update/draw)
    int   owner = 0;      ///< 0 = hero, 1 = NPC (used by freeze & collision)
    float angle = 0.0f;   ///< render angle (radians, screen-convention)
};

// -----------------------------------------------------------------------------
/**
 * @brief Fixed-pool projectile manager.
 *
 * Responsibilities:
 *  - Spawning hero/NPC bullets with normalized direction
 *  - Updating movement with dt and culling outside world bounds
 *  - Drawing rotated sprites
 *  - Compacting the pool to remove dead entries
 *  - Freeze behavior: when frozen, NPC projectiles stop moving (remain alive)
 */
class ProjectileSystem {
    // --- Rendering resources
    GamesEngineeringBase::Image sprite{};
    int  spriteW = 0;
    int  spriteH = 0;

    // --- World bounds (used for culling)
    float worldW = 0.0f;
    float worldH = 0.0f;

    // --- Projectile pool (no dynamic allocations)
    Projectile pool[PROJECTILE_MAX_COUNT];
    int        countActive = 0;

    // --- Hero auto-fire state
    float heroFireCooldown = 0.0f;       ///< seconds until next hero shot
    float heroFirePeriod = 0.2f;       ///< seconds between hero shots

	// --- Infinite mode
	bool infiniteMode = false;
	float centerX = 0.0f, centerY = 0.0f;

    // --- Helpers -------------------------------------------------------------

    static float length(float x, float y) {
        return std::sqrt(x * x + y * y);
    }

	
 

    // Adds a projectile if there is capacity.
    void addProjectile(const Projectile& p) {
        if (countActive < PROJECTILE_MAX_COUNT) {
            pool[countActive] = p;
            ++countActive;
        }
        // else: silently drop if pool is full (keeps behavior deterministic)
    }

    // Compacts alive projectiles toward the front of the pool.
    void compact() {
        int w = 0;
        for (int r = 0; r < countActive; ++r) {
            if (pool[r].alive) {
                if (w != r) pool[w] = pool[r];
                ++w;
            }
        }
        countActive = w;
    }

    // Maps direction vector -> screen angle.
    // Keeps original mapping used elsewhere (atan2(nx, -ny)).
    static float dirToAngle(float dirX, float dirY) {
        const float len = std::sqrt(dirX * dirX + dirY * dirY);
        if (len < 1e-4f) return 0.0f;
        const float nx = dirX / len;
        const float ny = dirY / len;
        return std::atan2(nx, -ny);
    }

public:
    // --- Lifecycle -----------------------------------------------------------

    ProjectileSystem() {
        for (int i = 0; i < PROJECTILE_MAX_COUNT; ++i) pool[i] = Projectile();
        countActive = 0;
    }

    // Configure world-space bounds for culling (usually map/world size).
    void configureWorld(float w, float h) {
        worldW = w;
        worldH = h;
    }

    // configure for infinite mode
    void configInfiniteCenter(float centerX_, float centerY_) {
        infiniteMode = true;
        centerX = centerX_;
        centerY = centerY_;
    }

    // Load projectile sprite; caches pixel size for convenience.
    void loadSprite(const char* filename) {
        sprite.load(filename);
        spriteW = static_cast<int>(sprite.width);
        spriteH = static_cast<int>(sprite.height);
    }

    // Set hero auto-fire cadence; clamps to a minimal period to avoid zero/neg.
    void setHeroFirePeriod(float seconds) {
        heroFirePeriod = (seconds <= 0.0f ? 0.05f : seconds);
    }

    // --- Spawning ------------------------------------------------------------

    /**
     * @brief Spawns a projectile at (worldX, worldY) moving in (dirX, dirY).
     * @param owner 0 = hero, 1 = NPC
     * @note Direction is normalized internally; zero-length input is ignored.
     * @note When frozen, NPC bullets are blocked; hero bullets still spawn.
     */
    void spawn(float worldX, float worldY,
        float dirX, float dirY,
        int owner, float projSpeed)
    {
        // Freeze logic: disallow NPC shots while frozen; allow hero shots.
        if (gFreeze && gFreeze->isFrozen() && owner != 0) return;

        const float len = length(dirX, dirY);
        if (len < 1e-4f) return;

        const float nx = dirX / len;
        const float ny = dirY / len;

        Projectile p;
        // Offset to render the bullet slightly ahead of the muzzle/origin.
        constexpr float kSpawnOffsetPx = 18.0f;
        p.x = worldX + nx * kSpawnOffsetPx;
        p.y = worldY + ny * kSpawnOffsetPx;
        p.speed = projSpeed;
        p.vx = nx * p.speed;
        p.vy = ny * p.speed;
        p.alive = true;
        p.owner = owner;
        p.angle = dirToAngle(dirX, dirY);

        addProjectile(p);
    }

    /**
     * @brief Hero auto-fire helper. Spawns a bullet in the provided direction
     *        when cooldown elapses. Defaults to "up" if (dirX,dirY) == (0,0).
     */
    void autoFireHero(float dt,
        float heroWorldX, float heroWorldY,
        float dirX, float dirY)
    {
        heroFireCooldown -= dt;
        if (heroFireCooldown > 0.0f) return;

        // Default fire direction: upwards.
        if (dirX == 0.0f && dirY == 0.0f) {
            dirX = 0.0f;
            dirY = -1.0f;
        }

        constexpr float kHeroBulletSpeed = 500.0f;
        spawn(heroWorldX, heroWorldY, dirX, dirY, /*owner=*/0, kHeroBulletSpeed);

        heroFireCooldown += heroFirePeriod;
    }

    /**
     * @brief Auto-fire for static-shooter NPCs aimed at (targetX, targetY).
     * @note Respects Freeze (no NPC fire when frozen) and NPC spawn suspend.
     */
    void autoFireFromNPCs(NPCSystem& npcs, float dt,
        float targetX, float targetY,
        int owner = 1, float projSpeed = 120.0f)
    {
        if (gFreeze && gFreeze->isFrozen()) return;
        if (dt <= 0.0f) return;
        if (npcs.isSpawningSuspended()) return;

        NPC* npcPool = npcs.getPool();
        const int npcCount = npcs.getCountActive();

        for (int i = 0; i < npcCount; ++i) {
            NPC& n = npcPool[i];
            if (!n.alive)   continue;
            if (!n.entered) continue;
            if (n.behaviour != NPC_BEHAVIOUR_STATIC_SHOOTER) continue;

            n.fireCooldown -= dt;
            if (n.fireCooldown > 0.0f) continue;

            float dx = targetX - n.x;
            float dy = targetY - n.y;
            float L = std::sqrt(dx * dx + dy * dy);
            if (L < 1e-4f) { dx = 1.0f; dy = 0.0f; L = 1.0f; }

            spawn(n.x, n.y, dx, dy, owner, projSpeed);
            n.fireCooldown += n.firePeriod;
        }
    }

    // --- Update & Draw -------------------------------------------------------

    /**
     * @brief Moves active projectiles and culls them outside world bounds.
     * @note When frozen, NPC projectiles remain alive but do not move.
     */
    void update(float dt) {
        if (dt <= 0.0f) return;

        const bool frozen = (gFreeze && gFreeze->isFrozen());

        for (int i = 0; i < countActive; ++i) {
            Projectile& p = pool[i];
            if (!p.alive) continue;

            // Freeze behavior: stop non-hero projectiles in-place
            if (frozen && p.owner != 0) {
                continue;
            }

            p.x += p.vx * dt;
            p.y += p.vy * dt;

            // Cull with a small padding to avoid popping near the edge
            constexpr float kCullPad = 64.0f;

            if (!infiniteMode) {
                if (p.x < -worldW - kCullPad || p.y < -worldH - kCullPad ||
                    p.x >  worldW + kCullPad || p.y >  worldH + kCullPad) {
                    p.alive = false;
                }
            }
            else {
                if(p.x < centerX -2000.0f || p.y < centerY -2000.0f ||
					p.x > centerX + 2000.0f || p.y > centerY + 2000.0f) {
                    p.alive = false;
                }
            }
            
        }

        // Keep array dense to reduce iteration cost
        compact();
    }

    /**
     * @brief Draws all on-screen projectiles with rotation.
     * @param offX,offY world->screen origin (usually camera dX/dY)
     */
    void draw(GamesEngineeringBase::Window& canvas, float offX, float offY) const {
        const int cw = static_cast<int>(canvas.getWidth());
        const int ch = static_cast<int>(canvas.getHeight());

        for (int i = 0; i < countActive; ++i) {
            const Projectile& p = pool[i];
            if (!p.alive) continue;

            const float screenX = p.x - offX;
            const float screenY = p.y - offY;

            // Quick on-screen test with padding
            constexpr float kScreenPad = 64.0f;
            if (screenX < -kScreenPad || screenY < -kScreenPad ||
                screenX > cw + kScreenPad || screenY > ch + kScreenPad)
                continue;

            // Provided by RotateImg.h
            drawImageRotated(canvas, sprite, screenX, screenY, p.angle);
        }
    }

    // --- Accessors -----------------------------------------------------------
    int          count()           const { return countActive; }
    Projectile* getPool() { return pool; }
    int          getCountActive()  const { return countActive; }
    int          getSpriteW()      const { return spriteW; }
    int          getSpriteH()      const { return spriteH; }

    // --- Serialization -------------------------------------------------------

    // Saves only the active slice [0, countActive).
    void serialize(std::ofstream& ofs) const {
        ofs.write(reinterpret_cast<const char*>(&countActive), sizeof(countActive));
        for (int i = 0; i < countActive; ++i) {
            const Projectile& p = pool[i];
            ofs.write(reinterpret_cast<const char*>(&p.x), sizeof(p.x));
            ofs.write(reinterpret_cast<const char*>(&p.y), sizeof(p.y));
            ofs.write(reinterpret_cast<const char*>(&p.vx), sizeof(p.vx));
            ofs.write(reinterpret_cast<const char*>(&p.vy), sizeof(p.vy));
            ofs.write(reinterpret_cast<const char*>(&p.speed), sizeof(p.speed));
            ofs.write(reinterpret_cast<const char*>(&p.alive), sizeof(p.alive));
            ofs.write(reinterpret_cast<const char*>(&p.owner), sizeof(p.owner));
            ofs.write(reinterpret_cast<const char*>(&p.angle), sizeof(p.angle));
        }
    }

    // Loads into the pool; rejects obviously invalid counts.
    bool deserialize(std::ifstream& ifs) {
        if (!ifs.good()) return false;

        ifs.read(reinterpret_cast<char*>(&countActive), sizeof(countActive));
        if (countActive < 0 || countActive > PROJECTILE_MAX_COUNT) return false;

        for (int i = 0; i < countActive; ++i) {
            Projectile& p = pool[i];
            ifs.read(reinterpret_cast<char*>(&p.x), sizeof(p.x));
            ifs.read(reinterpret_cast<char*>(&p.y), sizeof(p.y));
            ifs.read(reinterpret_cast<char*>(&p.vx), sizeof(p.vx));
            ifs.read(reinterpret_cast<char*>(&p.vy), sizeof(p.vy));
            ifs.read(reinterpret_cast<char*>(&p.speed), sizeof(p.speed));
            ifs.read(reinterpret_cast<char*>(&p.alive), sizeof(p.alive));
            ifs.read(reinterpret_cast<char*>(&p.owner), sizeof(p.owner));
            ifs.read(reinterpret_cast<char*>(&p.angle), sizeof(p.angle));
        }
        return true;
    }
};

#endif // GAME_PROJECTILE_H
