#ifndef GAME_FREEZE_H
#define GAME_FREEZE_H

#include <cstdint>

class Freeze {
    int counter = 0;
public:
    Freeze() : counter(0) {}
    void push() { ++counter; }
    void pop() { if (counter > 0) --counter; }
    bool isFrozen() const { return counter > 0; }
    void reset() { counter = 0; }
};

#endif 