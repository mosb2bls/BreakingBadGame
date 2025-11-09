#ifndef GAME_CHUNK_H
#define GAME_CHUNK_H

#include "Common.h"
#include "Tile.h"
#include <cmath>
#include <cstdlib>

// How many chunks to keep around the player
static constexpr int CHUNK_RADIUS = 2;    
static constexpr int MAX_CHUNKS = 49;    

// One chunk slot in the pool
struct ChunkSlot {
    bool active = false;
    int  gx = 0;    // chunk grid X
    int  gy = 0;    // chunk grid Y
    tile t;         // tile image for this chunk
};

// Positive modulo (handles negatives)
inline int imod_int(int a, int b) {
    int r = a % b;
    if (r < 0) r += b;
    return r;
}

// Find chunk index by (gx, gy); -1 if not found
inline int findChunk(ChunkSlot pool[], int poolSize, int gx, int gy) {
    for (int i = 0; i < poolSize; ++i) {
        if (pool[i].active && pool[i].gx == gx && pool[i].gy == gy)
            return i;
    }
    return -1;
}

// Ensure a chunk exists for (gx, gy). Use free slot or replace farthest.
// Returns index of the slot used.
inline int createChunk(ChunkSlot pool[], int poolSize, int gx, int gy, const char* filename) {
    // First try a free slot
    for (int i = 0; i < poolSize; ++i) {
        if (!pool[i].active) {
            pool[i].active = true;
            pool[i].gx = gx;
            pool[i].gy = gy;
            pool[i].t.load(filename);
            return i;
        }
    }
    // Replace farthest by Manhattan distance
    int farIdx = 0, farDist = -1;
    for (int i = 0; i < poolSize; ++i) {
        const int d = std::abs(pool[i].gx - gx) + std::abs(pool[i].gy - gy);
        if (d > farDist) { farDist = d; farIdx = i; }
    }
    pool[farIdx].active = true;
    pool[farIdx].gx = gx;
    pool[farIdx].gy = gy;
    pool[farIdx].t.load(filename);
    return farIdx;
}

// Deactivate chunks beyond |keepRadius| from (centerGX, centerGY)
inline void removeFarChunks(ChunkSlot pool[], int poolSize,
    int centerGX, int centerGY, int keepRadius)
{
    const int maxDist = keepRadius + 1; // small buffer to avoid thrash
    for (int i = 0; i < poolSize; ++i) {
        if (!pool[i].active) continue;
        const int dx = std::abs(pool[i].gx - centerGX);
        const int dy = std::abs(pool[i].gy - centerGY);
        if (dx > maxDist || dy > maxDist)
            pool[i].active = false;
    }
}

// Pick first non-blocked tile and center camera so hero starts there
inline void findSafeStart(int (*tiles)[mapSize],
    float& dX, float& dY,
    int canvasW, int canvasH)
{
    constexpr int tileSize = 32;
    for (int r = 0; r < static_cast<int>(mapSize); ++r) {
        for (int c = 0; c < static_cast<int>(mapSize); ++c) {
            const int v = tiles[r][c];
            if (!(v >= 14 && v <= 22)) { // not blocked
                const float worldX = c * tileSize + tileSize * 0.5f;
                const float worldY = r * tileSize + tileSize * 0.5f;
                dX = worldX - static_cast<float>(canvasW) * 0.5f;
                dY = worldY - static_cast<float>(canvasH) * 0.5f;
                return;
            }
        }
    }
    // Fallback
    dX = 0.0f;
    dY = 0.0f;
}

#endif // GAME_CHUNK_H
