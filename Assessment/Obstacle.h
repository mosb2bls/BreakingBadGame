#ifndef GAME_OBSTACLE_H
#define GAME_OBSTACLE_H



#include <iostream>
#include <cmath>
#include "Common.h"              // expects mapSize and shared declarations
#include "GamesEngineeringBase.h"

// -----------------------------------------------------------------------------
// Finite obstacle: world has a pad around the tile map.
// -----------------------------------------------------------------------------
class obstacle {
    // Pointer to a mapSize x mapSize tile grid. Not owned.
    const int (*grid)[mapSize] = nullptr;

    // Tile constants (pixels and padding).
    static constexpr int kTileSize = 32;         // 1 tile = 32x32 px
    static constexpr int kPadTiles = 8;          // outer pad tiles around map
    static constexpr int kPadPx = kPadTiles * kTileSize;

    // Tiles considered "blocked". Adjust to match your tileset semantics.
    static inline bool isBlockedValue(int v) {
        return (v >= 14 && v <= 22);
    }

    // Returns true if the given world-space position is blocked.
    // Finite version subtracts padding before converting to tile indices.
    bool isBlockedWorld(float worldX, float worldY) const {
        if (!grid) return false;

        // Account for left/top padding before mapping to tile indices.
        const float srcXf = worldX - static_cast<float>(kPadPx);
        const float srcYf = worldY - static_cast<float>(kPadPx);

        const int tx = static_cast<int>(std::floor(srcXf / static_cast<float>(kTileSize)));
        const int ty = static_cast<int>(std::floor(srcYf / static_cast<float>(kTileSize)));

        // Outside the finite grid => treat as not blocked (clamped by caller).
        if (tx < 0 || ty < 0 || tx >= static_cast<int>(mapSize) || ty >= static_cast<int>(mapSize))
            return false;

        return isBlockedValue(grid[ty][tx]);
    }

public:
    obstacle() = default;

    // Provide the level grid (mapSize x mapSize).
    void setGrid(int (*arr)[mapSize]) { grid = arr; }

    /**
     * @brief Clamp proposed camera movement against blocked tiles.
     *
     * @param curDX,curDY Current camera offset (top-left in world).
     * @param newDX,newDY Proposed camera offset (modifiable; will be clamped).
     * @param canvasW,canvasH Screen size to locate hero at the center.
     *
     * Behavior:
     *  - If full movement is free, accept it.
     *  - Else try X-only, then Y-only.
     *  - Else stay at current position.
     */
    void update(float& curDX, float& curDY,
        float& newDX, float& newDY,
        int canvasW, int canvasH) const
    {
        const float heroX_full = newDX + canvasW / 2.0f;
        const float heroY_full = newDY + canvasH / 2.0f;

        if (!isBlockedWorld(heroX_full, heroY_full)) {
            return; // both axes allowed
        }

        // Try X-only
        const float heroX_only = newDX + canvasW / 2.0f;
        const float heroY_keep = curDY + canvasH / 2.0f;
        if (!isBlockedWorld(heroX_only, heroY_keep)) {
            newDY = curDY;
            return;
        }

        // Try Y-only
        const float heroX_keep = curDX + canvasW / 2.0f;
        const float heroY_only = newDY + canvasH / 2.0f;
        if (!isBlockedWorld(heroX_keep, heroY_only)) {
            newDX = curDX;
            return;
        }

        // Neither axis is free -> cancel move.
        newDX = curDX;
        newDY = curDY;
    }
};

// -----------------------------------------------------------------------------
// Infinite obstacle: grid repeats infinitely via modular addressing.
// -----------------------------------------------------------------------------
class obstacleInfinite {
    const int (*grid)[mapSize] = nullptr;
    static constexpr int kTileSize = 32;

    static inline bool isBlockedValue(int v) {
        return (v >= 14 && v <= 22);
    }

    // Positive modulo for tiles.
    static int imod(int a, int b) {
        int r = a % b;
        if (r < 0) r += b;
        return r;
    }

    // Map world coords -> repeating tile indices, then test blockage.
    bool isBlockedWorld(float worldX, float worldY) const {
        if (!grid) return false;

        const int globalTx = static_cast<int>(std::floor(worldX / static_cast<float>(kTileSize)));
        const int globalTy = static_cast<int>(std::floor(worldY / static_cast<float>(kTileSize)));

        const int localTx = imod(globalTx, static_cast<int>(mapSize));
        const int localTy = imod(globalTy, static_cast<int>(mapSize));

        return isBlockedValue(grid[localTy][localTx]);
    }

public:
    obstacleInfinite() = default;

    void setGrid(int (*arr)[mapSize]) { grid = arr; }

    /**
     * @brief Same movement clamping strategy as finite version,
     *        but with repeating (wrapped) tile sampling.
     */
    void update(float& curDX, float& curDY,
        float& newDX, float& newDY,
        int canvasW, int canvasH) const
    {
        const float heroX_full = newDX + canvasW / 2.0f;
        const float heroY_full = newDY + canvasH / 2.0f;

        if (!isBlockedWorld(heroX_full, heroY_full)) {
            return; // both axes allowed
        }

        // Try X-only
        const float heroX_only = newDX + canvasW / 2.0f;
        const float heroY_keep = curDY + canvasH / 2.0f;
        if (!isBlockedWorld(heroX_only, heroY_keep)) {
            newDY = curDY;
            return;
        }

        // Try Y-only
        const float heroX_keep = curDX + canvasW / 2.0f;
        const float heroY_only = newDY + canvasH / 2.0f;
        if (!isBlockedWorld(heroX_keep, heroY_only)) {
            newDX = curDX;
            return;
        }

        // Neither axis is free -> cancel move.
        newDX = curDX;
        newDY = curDY;
    }
};

#endif // GAME_OBSTACLE_H
