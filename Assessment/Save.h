#ifndef GAME_SAVE_H
#define GAME_SAVE_H

#include "Common.h"
#include "NPCSystem.h"
#include "ProjectileSystem.h"
#include "LifeSystem.h"
#include "PoweredAttack.h"
#include <string>
#include <fstream>

class Save {
    std::string filename; // default save file path
public:
    explicit Save(const std::string& fn = "save.bin") : filename(fn) {}

    // Save full game state to a file (binary)
    bool save(const std::string& fn,
        float dX, float dY, float dirX, float dirY,
        NPCSystem& npcs, ProjectileSystem& proj, ProjectileSystem& npcProj,
        LifeSystem& life, poweredAttack& power)
    {
        std::ofstream ofs(fn, std::ios::binary);
        if (!ofs.is_open()) return false;

        // Camera offset + bullet direction
        ofs.write(reinterpret_cast<const char*>(&dX), sizeof(dX));
        ofs.write(reinterpret_cast<const char*>(&dY), sizeof(dY));
        ofs.write(reinterpret_cast<const char*>(&dirX), sizeof(dirX));
        ofs.write(reinterpret_cast<const char*>(&dirY), sizeof(dirY));

        // Subsystems serialize themselves
        npcs.serialize(ofs);
        proj.serialize(ofs);
        npcProj.serialize(ofs);
        life.serialize(ofs);
        power.serialize(ofs);

        ofs.close();
        return true;
    }

    // Load full game state from a file (binary)
    bool load(const std::string& fn,
        float& dX, float& dY, float& dirX, float& dirY,
        NPCSystem& npcs, ProjectileSystem& proj, ProjectileSystem& npcProj,
        LifeSystem& life, poweredAttack& power)
    {
        std::ifstream ifs(fn, std::ios::binary);
        if (!ifs.is_open()) return false;

        // Camera offset + bullet direction
        ifs.read(reinterpret_cast<char*>(&dX), sizeof(dX));
        ifs.read(reinterpret_cast<char*>(&dY), sizeof(dY));
        ifs.read(reinterpret_cast<char*>(&dirX), sizeof(dirX));
        ifs.read(reinterpret_cast<char*>(&dirY), sizeof(dirY));

        // Deserialize subsystems; fail fast on error
        if (!npcs.deserialize(ifs)) { ifs.close(); return false; }
        if (!proj.deserialize(ifs)) { ifs.close(); return false; }
        if (!npcProj.deserialize(ifs)) { ifs.close(); return false; }
        if (!life.deserialize(ifs)) { ifs.close(); return false; }
        if (!power.deserialize(ifs)) { ifs.close(); return false; }

        ifs.close();
        return true;
    }

    // Save to preset filename
    bool autosave(float dX, float dY, float dirX, float dirY,
        NPCSystem& npcs, ProjectileSystem& proj, ProjectileSystem& npcProj,
        LifeSystem& life, poweredAttack& power)
    {
        return save(filename, dX, dY, dirX, dirY, npcs, proj, npcProj, life, power);
    }

    // Load from preset filename
    bool autoload(float& dX, float& dY, float& dirX, float& dirY,
        NPCSystem& npcs, ProjectileSystem& proj, ProjectileSystem& npcProj,
        LifeSystem& life, poweredAttack& power)
    {
        return load(filename, dX, dY, dirX, dirY, npcs, proj, npcProj, life, power);
    }

    // Filename helpers
    void setFilename(const std::string& fn) { filename = fn; }
    const std::string& getFilename() const { return filename; }
};

#endif // GAME_SAVE_H
