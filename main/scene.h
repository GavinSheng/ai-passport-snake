#pragma once
#include "lvgl.h"
#include "coil.h"
typedef struct {
    Coil game;
    int best[MODES];
    int battery;
    bool english;
} Scene;
void paint(lv_event_t *e);
