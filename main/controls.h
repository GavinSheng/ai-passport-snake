#pragma once
#include <stdbool.h>
#include <stdint.h>

enum {
    IDLE_PAUSE_MS = 60000,
    IDLE_DIM_MS   = 30000,
    IDLE_OFF_MS   = 90000,
    BRIGHT_ACTIVE = 80,
    BRIGHT_DIM    = 15,
    BRIGHT_OFF    = 0,
};

typedef enum { IDLE, TAP, HOLD } Action;
typedef enum { SCREEN_ON, SCREEN_DIM, SCREEN_OFF } ScreenPower;

typedef struct {
    bool down;
    int64_t since;
    int turns[4];
    unsigned count;
} Controls;

typedef struct {
    int64_t last_input;
    ScreenPower screen;
} IdlePower;

static inline void ok_down(Controls *c, int64_t time) {
    c->down=true;
    c->since=time;
}

// A hold consumes its release, even if the button driver groups rapid taps.
static inline Action ok_end(Controls *c, int64_t time, bool held, int threshold) {
    if (!c->down) return IDLE;
    c->down=false;
    return held || time-c->since>=threshold ? HOLD : TAP;
}

// Clear a stranded press if a release/long event is ever dropped.
static inline bool ok_recover(Controls *c, int64_t time, int timeout) {
    if (!c->down || time-c->since<timeout) return false;
    c->down=false;
    return true;
}

static inline void queue_turn(Controls *c, int dir) {
    if (c->count<sizeof(c->turns)/sizeof(c->turns[0])) c->turns[c->count++]=dir;
}

static inline int next_turn(Controls *c) {
    if (!c->count) return 0;
    int dir=c->turns[0];
    --c->count;
    for (unsigned i=0;i<c->count;i++) c->turns[i]=c->turns[i+1];
    return dir;
}

static inline void idle_init(IdlePower *p, int64_t time) {
    p->last_input=time;
    p->screen=SCREEN_ON;
}

// Returns true when the wake-up press should be consumed instead of acting on the game.
static inline bool idle_wake(IdlePower *p, int64_t time, uint8_t *brightness, bool *changed) {
    p->last_input=time;
    bool consume=p->screen==SCREEN_OFF;
    *changed=p->screen!=SCREEN_ON;
    p->screen=SCREEN_ON;
    *brightness=BRIGHT_ACTIVE;
    return consume;
}

// Advance idle screen state when not auto-ticking. Returns milliseconds until the
// next transition, or -1 if already in SCREEN_OFF.
static inline int64_t idle_step(IdlePower *p, int64_t time, bool timed,
                                uint8_t *brightness, bool *changed, bool *auto_pause) {
    int64_t elapsed=time-p->last_input;
    if (elapsed<0) elapsed=0;
    *changed=false;
    *auto_pause=false;
    if (timed) {
        if (elapsed>=IDLE_PAUSE_MS) {
            *auto_pause=true;
            p->last_input=time;
            return IDLE_DIM_MS;
        }
        return IDLE_PAUSE_MS-elapsed;
    }
    ScreenPower target=elapsed>=IDLE_OFF_MS ? SCREEN_OFF
                     : elapsed>=IDLE_DIM_MS ? SCREEN_DIM : SCREEN_ON;
    if (target!=p->screen) {
        p->screen=target;
        *changed=true;
    }
    *brightness=p->screen==SCREEN_OFF ? BRIGHT_OFF
              : p->screen==SCREEN_DIM ? BRIGHT_DIM : BRIGHT_ACTIVE;
    if (p->screen==SCREEN_ON) return IDLE_DIM_MS-elapsed;
    if (p->screen==SCREEN_DIM) return IDLE_OFF_MS-elapsed;
    return -1;
}
