#pragma once
#include <stdbool.h>
#include <stdint.h>

enum { W = 16, H = 17, CAP = W * H, MAX_BODY = 64, GOAL = 10, STARS = 4, LIVES = 3 };
typedef struct { int x, y; } Point;
typedef enum { MENU, RUN, PAUSE, HURT, LOST, WIN } Phase;
typedef enum { RELAX, STEP, ARCADE, MODES } Mode;
typedef enum { NONE, WALL, STAR, EMPTY, MINE, PICKUP, LOOP } Result;
typedef struct {
    Point body[CAP], stars[STARS], fruit, mines[LIVES];
    int size, dir, score, caught, bonus, growth, lives;
    uint32_t seed;
    Mode mode;
    Phase phase;
    Result result;
} Coil;
void start(Coil *g, Mode mode, uint32_t seed);
void move_coil(Coil *g, int turn);
int pace(const Coil *g);
