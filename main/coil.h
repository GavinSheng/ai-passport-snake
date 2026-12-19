#pragma once
#include <stdbool.h>
#include <stdint.h>

enum { W = 16, H = 17, CAP = W * H, STARS = 4 };
typedef struct { int x, y; } Point;
typedef enum { MENU, RUN, PAUSE, LOST, WIN } Phase;
typedef struct {
    Point body[CAP], stars[STARS], fruit;
    int size, dir, score, caught, bonus, growth;
    uint32_t seed;
    bool step;
    Phase phase;
} Coil;
void start(Coil *g, bool step, uint32_t seed);
void move_coil(Coil *g, int turn);
int pace(const Coil *g);
