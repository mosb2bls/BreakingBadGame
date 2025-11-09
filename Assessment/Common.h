#ifndef GAME_COMMON_H
#define GAME_COMMON_H

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <fstream>


static const unsigned int mapSize = 42;


class Freeze;

// Global freeze pointer
extern Freeze* gFreeze;

#endif // GAME_COMMON_H
