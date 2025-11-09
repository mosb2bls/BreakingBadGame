// main.cpp
#define _CRT_SECURE_NO_WARNINGS

// Project headers (game systems & utilities)
#include "Common.h"
#include "Freeze.h"            // Freeze class definition (global pointer declared in Common.h)
#include "File.h"
#include "Obstacle.h"
#include "Chunk.h"
#include "Tile.h"
#include "Hero.h"
#include "NPCSystem.h"
#include "ProjectileSystem.h"
#include "AOE.h"
#include "PoweredAttack.h"
#include "LifeSystem.h"
#include "Save.h"
#include "Collision.h"
#include "RotateImg.h"
#include "DisplayCharacters.h"

#include "GamesEngineeringBase.h"

// Standard headers
#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <cstring>
#include <cctype>
#include <cstdio>

using namespace std;

// Global freeze pointer used across modules (declared extern in Common.h)
Freeze* gFreeze = nullptr;

// -----------------------------------------------------------------------------
// Main entry point
// - Initializes systems and resources
// - Presents a start menu (finite / infinite)
// - Runs a single main game loop handling input, update, collision, and rendering
// -----------------------------------------------------------------------------
int main() {
    // Seed RNG
    srand(static_cast<unsigned int>(time(nullptr)));

    // Create window and timer
    GamesEngineeringBase::Window canvas;
    canvas.create(544, 544, "BreakingBad");
    GamesEngineeringBase::Timer timer;

    // Freeze manager (used to pause / resume game)
    Freeze freeze;
    gFreeze = &freeze;

    // Utility systems
    DisplayCharacters displayChars;          // text rendering helper
    Save saver("save.bin");                  // save/load helper

    // Load main tile / map resources
    tile map;
    map.load("Resources/landscape.png");
    map.loadPad("Resources/Tiles/14.png");   // pad for outside-edge tiles

    // Hero sprite (hero is always drawn in centre of the window)
    hero h;
    h.load("Resources/Hank.png");

    // Read tile index matrix from file (42x42 expected from your File class)
    File f;
    int (*tiles)[mapSize] = f.read("Resources/tiles.txt");

    // Obstacle systems: finite and infinite versions
    obstacle obs;
    obs.setGrid(tiles);
    obstacleInfinite obsInf;
    obsInf.setGrid(tiles);

    // NPC system: load sprites and configure spawn behavior (settings may be tuned elsewhere)
    NPCSystem npcs;
    npcs.configure(map.worldWidth(), map.worldHeight(), map.width(), map.height(), 8 * 32);
    npcs.loadSprite("Resources/npc.png");
    npcs.loadStaticSprite("Resources/tuco.png");
    npcs.loadCorpseSprite("Resources/Corpse.png");
    npcs.setSpawnPeriod(1.0f);
    npcs.setCorpseDuration(2.0f);

    // Projectile systems (hero and NPC projectiles)
    ProjectileSystem projectiles;
    projectiles.configureWorld(map.worldWidth(), map.worldHeight());
    projectiles.loadSprite("Resources/bullet.png");
    projectiles.setHeroFirePeriod(0.2f);

    ProjectileSystem npcProjectiles;
    npcProjectiles.configureWorld(map.worldWidth(), map.worldHeight());
    npcProjectiles.loadSprite("Resources/ice.png");

    // Life system (lives and hearts)
    LifeSystem life(5, 1.0f);
    life.loadHeart("Resources/heart.png");

    // AOE system (area of effect)
    AOE aoe;
    aoe.load("Resources/aoe.png");
    aoe.setRadius(112.0f);
    aoe.setCooldown(20.0f);
    aoe.setDuration(3.0f);

    // Powered attack (special ability)
    poweredAttack power(30, 10.0f);   // charge kills required, duration or other param
    power.loadBar("Resources/bar.png");
    power.loadBall("Resources/ball.png");

    // World offset: top-left world coordinate that corresponds to screen (dX,dY)
    float dX = 928.0f, dY = 928.0f;

    // Direction in which hero's bullets will be fired (arrow keys set this)
    float dirX = 0.0f, dirY = 0.0f;

    // Game state flags
    bool gameStarted = false;
    bool paused = false;

    // Start paused (menu) — freeze stack used to block updates/physics where needed
    freeze.reset();
    freeze.push();

    float fps = 0.0f;
    int selectedMode = 0; // 0 = finite, 1 = infinite

    // Chunk pool used by infinite map mode
    static ChunkSlot pool[MAX_CHUNKS];
    for (int i = 0; i < MAX_CHUNKS; ++i) pool[i].active = false;

    // A sample tile to read chunk pixel size (width/height of a chunk)
    tile sample;
    sample.load("Resources/landscape.png");
    const int CHUNK_W = sample.width();
    const int CHUNK_H = sample.height();

    // Infinite map bookkeeping
    bool infiniteInitialized = false;
    int centerGX = 0, centerGY = 0;

    // -------------------------------------------------------------------------
    // Main game loop
    // - Runs until explicit break (game over or program exit)
    // -------------------------------------------------------------------------
    while (true) {
        // Poll input and compute frame dt
        canvas.checkInput();
        float dt = timer.dt();
        if (dt < 0.0f) dt = 0.0f;
        if (dt > 1.0f) dt = 1.0f; // clamp extreme dt
        if (dt > 0.0f) fps = 1.0f / dt;

        // Gather commonly used key states (non-blocking checks)
        bool enterPressed = canvas.keyPressed(VK_RETURN);
        bool f9Pressed = canvas.keyPressed(VK_F9);
        bool escPressed = canvas.keyPressed(VK_ESCAPE);
        bool f5Pressed = canvas.keyPressed(VK_F5);
        bool onePressed = canvas.keyPressed('1');
        bool twoPressed = canvas.keyPressed('2');

        // ---------------------------
        // Start/menu screen (before gameStarted)
        // ---------------------------
        if (!gameStarted) {
            // Select mode using 1/2 keys
            if (onePressed) selectedMode = 0;
            if (twoPressed) selectedMode = 1;

            // Start game when Enter is pressed
            if (enterPressed) {
                gameStarted = true;
                freeze.pop(); // unfreeze

                if (selectedMode == 1) {
                    // INFINITE mode initialization
                    // findSafeStart sets dX/dY so the hero spawns on a safe tile
                    findSafeStart(tiles, dX, dY, (int)canvas.getWidth(), (int)canvas.getHeight());

                    // Compute central chunk coordinates and create surrounding chunks
                    float centerWorldX = dX + canvas.getWidth() / 2.0f;
                    float centerWorldY = dY + canvas.getHeight() / 2.0f;
                    centerGX = (int)floor(centerWorldX / (float)CHUNK_W);
                    centerGY = (int)floor(centerWorldY / (float)CHUNK_H);
                    for (int gy = centerGY - CHUNK_RADIUS; gy <= centerGY + CHUNK_RADIUS; ++gy) {
                        for (int gx = centerGX - CHUNK_RADIUS; gx <= centerGX + CHUNK_RADIUS; ++gx) {
                            createChunk(pool, MAX_CHUNKS, gx, gy, "Resources/landscape.png");
                        }
                    }

                    // Configure NPC/projectile systems to effectively use an 'infinite' world
                    npcs.configureInfinite(1e9f, 1e9f);
                    npcs.setInfiniteCenter(centerWorldX, centerWorldY);
                    projectiles.configureWorld(1e9f, 1e9f);
					projectiles.configInfiniteCenter(centerWorldX, centerWorldY);
                    npcProjectiles.configureWorld(1e9f, 1e9f);
                    infiniteInitialized = true;
                }
                else {
                    // FINITE mode: normal configuration based on map size
                    npcs.configure(map.worldWidth(), map.worldHeight(), map.width(), map.height(), 8 * 32);
                    projectiles.configureWorld(map.worldWidth(), map.worldHeight());
                    npcProjectiles.configureWorld(map.worldWidth(), map.worldHeight());
                }
            }

            // Draw menu background and UI text
            canvas.clear();
            map.draw(canvas, dX, dY);

            unsigned char yellow[4] = { 255, 200, 20, 255 };
            string title = "SELECT MODE";
            displayChars.drawString(canvas, (int)canvas.getWidth() / 2 - 6 * (int)title.size(), 40, title, 2, yellow);

            string opt1 = (selectedMode == 0 ? ">1 FINITE MAP" : " 1 FINITE MAP");
            string opt2 = (selectedMode == 1 ? ">2 INFINITE MAP" : " 2 INFINITE MAP");
            displayChars.drawString(canvas, 80, 100, opt1, 2, yellow);
            displayChars.drawString(canvas, 80, 140, opt2, 2, yellow);

            displayChars.drawString(canvas, 40, 220, "PRESS ENTER TO START", 1, yellow);
            displayChars.drawString(canvas, 40, 240, "PRESS F9 TO LOAD SAVE (FINITE ONLY)", 1, yellow);
            displayChars.drawString(canvas, 40, 260, "PRESS P TO ACTIVATE AOE", 1, yellow);
            displayChars.drawString(canvas, 40, 280, "PRESS X TO ACTIVATE POWERD ATTACK", 1, yellow);
            displayChars.drawString(canvas, 40, 300, "USE DIRECTION BUTTON TO CHANGE BULLET DIRECTION", 1, yellow);
            displayChars.drawString(canvas, 40, 320, "PRESS ESC TO PAUSE", 1, yellow);

            canvas.present();

            // Quick-save / quick-load handling on start screen
            if (f9Pressed) {
                bool ok = saver.autoload(dX, dY, dirX, dirY, npcs, projectiles, npcProjectiles, life, power);
                if (ok) {
                    std::cout << "[Save] Loaded save file (finite).\n";
                    gameStarted = true;
                    freeze.pop();
                    selectedMode = 0;
                }
                else {
                    std::cout << "[Save] No save or failed to load.\n";
                }
            }

            continue; // go to next frame while still in menu
        } // end menu handling

        // ---------------------------
        // Pause toggle (ESC) handling
        // ---------------------------
        static bool escPrevState = false;
        if (escPressed && !escPrevState) {
            if (!paused) {
                freeze.push();
                paused = true;
            }
            else {
                freeze.pop();
                paused = false;
            }
        }
        escPrevState = escPressed;

        // If paused: render pause overlay + allow F5 save (finite)
        if (paused) {
            if (f5Pressed && selectedMode == 0) {
                bool ok = saver.autosave(dX, dY, dirX, dirY, npcs, projectiles, npcProjectiles, life, power);
                if (ok) std::cout << "[Save] Game saved.\n"; else std::cout << "[Save] Failed to save.\n";
            }

            // Draw world underneath pause UI (finite or infinite)
            canvas.clear();
            if (selectedMode == 0) {
                // FINITE: draw tilemap and actors
                map.draw(canvas, dX, dY);
                projectiles.draw(canvas, dX, dY);
                npcProjectiles.draw(canvas, dX, dY);
                npcs.draw(canvas, dX, dY);
                aoe.draw(canvas, dX, dY, dX + canvas.getWidth() / 2.0f, dY + canvas.getHeight() / 2.0f);
                h.draw(canvas);
            }
            else {
                // INFINITE: draw active chunks and actors
                for (int i = 0; i < MAX_CHUNKS; ++i) {
                    if (!pool[i].active) continue;
                    int gx = pool[i].gx;
                    int gy = pool[i].gy;
                    float chunkWorldX = (float)(gx * CHUNK_W);
                    float chunkWorldY = (float)(gy * CHUNK_H);
                    int screenX = (int)std::floor(chunkWorldX - dX);
                    int screenY = (int)std::floor(chunkWorldY - dY);
                    pool[i].t.drawAt(canvas, screenX, screenY);
                }
                projectiles.draw(canvas, dX, dY);
                npcProjectiles.draw(canvas, dX, dY);
                npcs.draw(canvas, dX, dY);
                aoe.draw(canvas, dX, dY, dX + canvas.getWidth() / 2.0f, dY + canvas.getHeight() / 2.0f);
                h.draw(canvas);
            }

            // Draw overlay box for pause menu text
            unsigned char overlay[4] = { 0, 0, 0, 180 };
            int cw = (int)canvas.getWidth(), ch = (int)canvas.getHeight();
            int boxW = cw - 80, boxH = 120, bx = 40, by = ch / 2 - boxH / 2;
            for (int yy = 0; yy < boxH; ++yy)
                for (int xx = 0; xx < boxW; ++xx)
                    canvas.draw(bx + xx, by + yy, overlay);

            unsigned char white[4] = { 255, 255, 255, 255 };
            displayChars.drawString(canvas, bx + 12, by + 12, "GAME IS PAUSED", 2, white);
            displayChars.drawString(canvas, bx + 12, by + 44, "PRESS F5 TO SAVE GAME (FINITE)", 1, white);
            displayChars.drawString(canvas, bx + 12, by + 64, "PRESS ESC TO CONTINUE", 1, white);

            canvas.present();
            continue; // skip update step while paused
        }

        // ---------------------------
        // Gameplay update
        // ---------------------------

        canvas.clear();

        // Determine hero world coordinates (hero drawn centered in window)
        float heroWorldX = dX + canvas.getWidth() / 2.0f;
        float heroWorldY = dY + canvas.getHeight() / 2.0f;

        // Auto-spawn logic uses hero's world position to spawn chasers
        npcs.autoSpawnChasers(dt, heroWorldX, heroWorldY);

        // Update NPCs (AI, movement) using delta time
        npcs.update(dt, heroWorldX, heroWorldY);

        // Map movement input (map pans when player presses WASD)
        float move = 0.5f;
        float temDx = dX, temDy = dY;
        if (canvas.keyPressed('W')) temDy -= move;
        if (canvas.keyPressed('S')) temDy += move;
        if (canvas.keyPressed('A')) temDx -= move;
        if (canvas.keyPressed('D')) temDx += move;

        // Finite mode: clamp dX/dY to map bounds and update obstacles accordingly
        if (selectedMode == 0) {
            float maxX = max(0.0f, map.worldWidth() - (float)canvas.getWidth());
            float maxY = max(0.0f, map.worldHeight() - (float)canvas.getHeight());
            temDy = max(0.0f, temDy); temDy = min(temDy, maxY);
            temDx = max(0.0f, temDx); temDx = min(temDx, maxX);
            obs.update(dX, dY, temDx, temDy, (int)canvas.getWidth(), (int)canvas.getHeight());
        }
        else {
            // Infinite mode obstacle update (infinite world partitioning)
            obsInf.update(dX, dY, temDx, temDy, (int)canvas.getWidth(), (int)canvas.getHeight());
        }

        // Directional keys set projectile direction (arrow keys)
        if (canvas.keyPressed(VK_UP)) { dirX = 0.0f; dirY = -1.0f; }
        else if (canvas.keyPressed(VK_DOWN)) { dirX = 0.0f; dirY = 1.0f; }
        else if (canvas.keyPressed(VK_LEFT)) { dirX = -1.0f; dirY = 0.0f; }
        else if (canvas.keyPressed(VK_RIGHT)) { dirX = 1.0f; dirY = 0.0f; }

        // Powered attack activation (X key) - trigger on key down (edge detect)
        static bool xPrev = false;
        bool xPressedNow = canvas.keyPressed('X');
        if (xPressedNow && !xPrev) {
            if (power.tryActivate(npcs, npcProjectiles)) {
                std::cout << "Frozen power activated!\n";
            }
            else {
                std::cout << "Frozen power not ready.\n";
            }
        }
        xPrev = xPressedNow;

        // Hero & NPC auto-fire mechanics (set up new projectiles if needed)
        projectiles.autoFireHero(dt, heroWorldX, heroWorldY, dirX, dirY);
        npcProjectiles.autoFireFromNPCs(npcs, dt, heroWorldX, heroWorldY);

        // Update life system (timers, animations)
        life.update(dt);

        // Update projectile physics / movement / culling
        projectiles.update(dt);
        npcProjectiles.update(dt);

        // Collision handling
        Collision::projectileNPC(projectiles, npcs); // hero projectiles -> NPCs
        bool heroWasHit = false;
        Collision::projectileHero(npcProjectiles, heroWorldX, heroWorldY, h, heroWasHit); // NPC projectiles -> hero

        // Hero <-> NPC physical collision (touching)
        int collidedNPC = Collision::heroNPC(heroWorldX, heroWorldY, h, npcs);
        bool lostLife = false;
        if (heroWasHit) {
            if (life.hit()) {
                lostLife = true;
                std::cout << "Hero hit by NPC projectile! Lives: " << life.getLives() << "\n";
            }
        }
        if (collidedNPC >= 0) {
            if (life.hit()) {
                lostLife = true;
                std::cout << "Hero collided with NPC index " << collidedNPC << ". Lives: " << life.getLives() << "\n";
            }
            // mark NPC as dead and set corpse timer
            NPC* poolNPC = npcs.getPool();
            NPC& n = poolNPC[collidedNPC];
            n.alive = false;
            n.showCorpse = true;
            float d = npcs.getCorpseDuration();
            n.corpseTimer = (d <= 0.0f) ? -1.0f : d;
            npcs.incrementKilled();
        }
        if (life.isDead()) {
            std::cout << "Game Over\n";
            break;
        }

        // AOE activation (P key) - edge detect
        static bool pPrev = false;
        bool pPressedNow = canvas.keyPressed('P');
        if (pPressedNow && !pPrev) {
            if (aoe.Activate(heroWorldX, heroWorldY, npcs)) {
                std::cout << "AOE activated!\n";
            }
            else {
                std::cout << "AOE on cooldown: " << aoe.getCooldownTimer() << "s\n";
            }
        }
        pPrev = pPressedNow;

        // Update systems that manage timers / effects / animations
        aoe.update(dt, npcs, heroWorldX, heroWorldY);
        power.update(dt, npcs, npcProjectiles);

        // ---------------------------
        // Rendering
        // ---------------------------
        if (selectedMode == 0) {
            // FINITE world: draw map and actors using dX/dY offset
            map.draw(canvas, dX, dY);
            projectiles.draw(canvas, dX, dY);
            npcProjectiles.draw(canvas, dX, dY);
            npcs.draw(canvas, dX, dY);
            aoe.draw(canvas, dX, dY, heroWorldX, heroWorldY);
            power.draw(canvas);
            life.draw(canvas);
            h.draw(canvas);
        }
        else {
            // INFINITE world: ensure chunks around player are created / removed
            float centerWorldX = dX + canvas.getWidth() / 2.0f;
            float centerWorldY = dY + canvas.getHeight() / 2.0f;
            int newCenterGX = (int)floor(centerWorldX / (float)CHUNK_W);
            int newCenterGY = (int)floor(centerWorldY / (float)CHUNK_H);
            if (newCenterGX != centerGX || newCenterGY != centerGY) {
                centerGX = newCenterGX;
                centerGY = newCenterGY;
            }

            // Create missing chunks within radius
            for (int gy = centerGY - CHUNK_RADIUS; gy <= centerGY + CHUNK_RADIUS; ++gy) {
                for (int gx = centerGX - CHUNK_RADIUS; gx <= centerGX + CHUNK_RADIUS; ++gx) {
                    if (findChunk(pool, MAX_CHUNKS, gx, gy) == -1)
                        createChunk(pool, MAX_CHUNKS, gx, gy, "Resources/landscape.png");
                }
            }

            // Remove chunks far from player
            removeFarChunks(pool, MAX_CHUNKS, centerGX, centerGY, CHUNK_RADIUS);

            // Draw all active chunks
            for (int i = 0; i < MAX_CHUNKS; ++i) {
                if (!pool[i].active) continue;
                int gx = pool[i].gx;
                int gy = pool[i].gy;
                float chunkWorldX = (float)(gx * CHUNK_W);
                float chunkWorldY = (float)(gy * CHUNK_H);
                int screenX = (int)std::floor(chunkWorldX - dX);
                int screenY = (int)std::floor(chunkWorldY - dY);
                pool[i].t.drawAt(canvas, screenX, screenY);
            }

            // Draw projectiles / NPCs / UI on top of chunks
            projectiles.draw(canvas, dX, dY);
            npcProjectiles.draw(canvas, dX, dY);
            npcs.draw(canvas, dX, dY);
            aoe.draw(canvas, dX, dY, heroWorldX, heroWorldY);
            power.draw(canvas);
            life.draw(canvas);
            h.draw(canvas);
        }

        // ---------------------------
        // HUD: kill count (top center) and FPS (top-right)
        // ---------------------------
        int kills = npcs.getKilledCount();
        char kbuf[32];
        std::sprintf(kbuf, "KILLS:%d", kills);

        // Center the kill text using a fixed glyph width heuristic
        const int sizePx = 2;
        const int glyphW = 5 + 1; // glyph width + spacing (heuristic for your bitmap font)
        int textLen = (int)std::strlen(kbuf);
        int textWidth = glyphW * sizePx * textLen;
        int x = (int)canvas.getWidth() / 2 - textWidth / 2;
        int y = 8; // top padding
        unsigned char killColor[4] = { 255, 200, 20, 255 }; // yellow
        displayChars.drawString(canvas, x, y, kbuf, sizePx, killColor);

        // FPS display (rounded)
        char fpsStr[32];
        std::sprintf(fpsStr, "FPS:%d", (int)round(fps));
        unsigned char cyan[4] = { 180, 255, 255, 255 };
        displayChars.drawString(canvas, (int)canvas.getWidth() - 150, 8, fpsStr, 1, cyan);

        // Present the composed frame to the screen
        canvas.present();

        // Commit movement / camera offset after all collisions and validation
        dX = temDx;
        dY = temDy;
    }

    return 0;
}
