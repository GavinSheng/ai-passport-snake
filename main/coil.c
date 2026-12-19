#include "coil.h"
#include <string.h>

static bool same(Point a, Point b) { return a.x == b.x && a.y == b.y; }

static bool occupied(const Coil *g, Point p) {
    for (int i = 0; i < g->size; ++i)
        if (same(g->body[i], p)) return true;
    for (int i = 0; i < STARS; ++i)
        if (same(g->stars[i], p)) return true;
    return same(g->fruit, p);
}

static void spawn(Coil *g, Point *item, bool interior) {
    // Reservoir sampling terminates even when the board is nearly full.
    *item = (Point){-1,-1};
    unsigned count = 0;
    for (int y = interior; y < H - interior; ++y) {
        for (int x = interior; x < W - interior; ++x) {
            Point p = {x,y};
            if (occupied(g,p)) continue;
            g->seed = g->seed * 1664525u + 1013904223u;
            if ((g->seed >> 8) % ++count == 0) *item = p;
        }
    }
}

void start(Coil *g, bool step, uint32_t seed) {
    *g = (Coil){.phase=RUN, .step=step, .seed=seed, .size=22,
                .stars={{6,7},{12,3},{11,13},{2,11}}, .fruit={11,5}};
    for (int i=0; i<6; ++i) g->body[i]=(Point){9-i,5};
    for (int i=1; i<=5; ++i) g->body[5+i]=(Point){4,5+i};
    for (int i=1; i<=5; ++i) g->body[10+i]=(Point){4+i,10};
    for (int i=1; i<=4; ++i) g->body[15+i]=(Point){9,10+i};
    g->body[20]=(Point){8,14}; g->body[21]=(Point){7,14};
}

// The new head closes a simple orthogonal polygon at body[hit].
// Only vertical edges spanning the ray's half-open y interval count.
static bool enclosed(const Coil *g, int hit, Point p) {
    bool in = false;
    for (int i=0; i<=hit; ++i) {
        Point a=g->body[i], b=g->body[i==hit ? 0 : i+1];
        if ((a.y>p.y)!=(b.y>p.y) && a.x>p.x) in=!in;
    }
    return in;
}

int pace(const Coil *g) {
    return 420 - g->caught * 20;
}

void move_coil(Coil *g, int turn) {
    if (g->phase != RUN) return;
    static const Point delta[]={{1,0},{0,1},{-1,0},{0,-1}};
    g->dir=(g->dir+turn+4)%4;
    Point p={g->body[0].x+delta[g->dir].x,g->body[0].y+delta[g->dir].y};
    g->bonus=0;
    if (p.x<0 || p.x>=W || p.y<0 || p.y>=H) { g->phase=LOST; return; }
    for (int i=0; i<STARS; ++i)
        if (same(g->stars[i],p)) { g->phase=LOST; return; }

    int hit=1;
    while (hit<g->size && !same(g->body[hit],p)) ++hit;
    bool eat=same(p,g->fruit);
    if (hit<g->size) {
        bool take[STARS];
        int n=0;
        for (int i=0; i<STARS; ++i) {
            take[i]=enclosed(g,hit,g->stars[i]);
            n+=take[i];
        }
        if (!n) { g->phase=LOST; return; }
        // Reuse the loop as the new body, discarding any trailing segments.
        g->size=hit+1;
        g->bonus=100*n*n;
        g->score+=g->bonus;
        g->caught+=n;
        g->growth+=3;
        memmove(g->body+1,g->body,hit*sizeof(Point));
        g->body[0]=p;
        for (int i=0; i<STARS; ++i)
            if (take[i]) spawn(g,&g->stars[i],true);
        if (g->caught>=10) g->phase=WIN;
        return;
    }
    if (eat) { g->growth+=4; g->score+=10; }
    if (g->growth && g->size<64) { ++g->size; --g->growth; }
    if (g->size==64) g->growth=0;
    memmove(g->body+1,g->body,(g->size-1)*sizeof(Point));
    g->body[0]=p;
    if (eat) spawn(g,&g->fruit,false);
}
