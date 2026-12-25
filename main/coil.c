#include "coil.h"
#include <string.h>

static bool same(Point a, Point b) { return a.x == b.x && a.y == b.y; }

static bool occupied(const Coil *g, Point p) {
    for (int i = 0; i < g->size; ++i)
        if (same(g->body[i], p)) return true;
    for (int i = 0; i < STARS; ++i)
        if (same(g->stars[i], p)) return true;
    if (g->mode==RELAX)
        for (int i=0;i<LIVES;i++)
            if (same(g->mines[i],p)) return true;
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

void start(Coil *g, Mode mode, uint32_t seed) {
    *g = (Coil){.phase=RUN, .mode=mode, .lives=LIVES, .mines={{2,2},{13,9},{4,15}}, .seed=seed, .size=22,
                .stars={{6,7},{12,3},{11,13},{2,11}}, .fruit={11,5}};
    for (int i=0; i<6; ++i) g->body[i]=(Point){9-i,5};
    for (int i=1; i<=5; ++i) g->body[5+i]=(Point){4,5+i};
    for (int i=1; i<=5; ++i) g->body[10+i]=(Point){4+i,10};
    for (int i=1; i<=4; ++i) g->body[15+i]=(Point){9,10+i};
    g->body[20]=(Point){8,14}; g->body[21]=(Point){7,14};
}

// Unwrap each unit edge before ray casting. A path winding all the way
// around the board has no inside. Count a star only once across copies.
static int unwrap(int d, int span) {
    return d==span-1 ? -1 : d==1-span ? 1 : d;
}

static bool enclosed(const Coil *g, int hit, Point p) {
    if (p.x < 0 || p.y < 0) return false;
    Point a=g->body[0];
    uint32_t crossings=0;
    for (int i=0; i<=hit; ++i) {
        Point u=g->body[i], v=g->body[i==hit ? 0 : i+1];
        Point b={a.x+unwrap(v.x-u.x,W), a.y+unwrap(v.y-u.y,H)};
        if (a.y!=b.y) {
            int y=a.y<b.y ? a.y : b.y;
            int dy=y-p.y;
            if (dy%H==0) {
                // A 64-cell loop extends at most two boards in either axis.
                // Track each (kx, ky) torus copy independently so vertical wraps
                // cannot XOR-cancel each other.
                int ky=dy/H;
                if (ky>=-2 && ky<=2) {
                    unsigned row=(unsigned)(ky+2)*5u;
                    for (int x=-2; x<=2; ++x)
                        if (a.x>p.x+x*W) crossings^=1u<<(row+(unsigned)(x+2));
                }
            }
        }
        a=b;
    }
    return same(a,g->body[0]) && crossings!=0;
}

int pace(const Coil *g) {
    return g->mode==RELAX ? 740-g->caught*20 : 540-g->caught*22;
}

static void crash(Coil *g, Result reason) {
    g->phase=LOST;
    g->result=reason;
}

void move_coil(Coil *g, int turn) {
    if (g->phase != RUN) return;
    static const Point delta[]={{1,0},{0,1},{-1,0},{0,-1}};
    int dir=(g->dir+turn+4)%4;
    Point p={g->body[0].x+delta[dir].x,g->body[0].y+delta[dir].y};
    g->bonus=0;
    g->result=NONE;
    if (g->mode==RELAX) {
        p.x=(p.x+W)%W;
        p.y=(p.y+H)%H;
        for (int i=0;i<LIVES;i++) {
            if (!same(p,g->mines[i])) continue;
            g->mines[i]=(Point){-1,-1};
            g->result=MINE;
            g->phase=--g->lives ? HURT : LOST;
            return;
        }
    } else if (p.x<0 || p.x>=W || p.y<0 || p.y>=H) {
        crash(g,WALL);
        return;
    }
    int pickup=-1;
    for (int i=0; i<STARS; ++i) {
        if (!same(g->stars[i],p)) continue;
        if (g->mode!=RELAX) { crash(g,STAR); return; }
        pickup=i;
    }

    // A blocked turn must not change heading on resume.
    g->dir=dir;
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
        if (!n && g->mode!=RELAX) { crash(g,EMPTY); return; }
        g->result=n ? LOOP : EMPTY;
        // Reuse the loop as the new body, discarding any trailing segments.
        g->size=n ? hit+1 : hit;
        g->bonus=100*n*n;
        g->score+=g->bonus;
        g->caught+=n;
        g->growth=n && g->size<MAX_BODY ? g->growth+3 : 0;
        memmove(g->body+1,g->body,(g->size-1)*sizeof(Point));
        g->body[0]=p;
        for (int i=0; i<STARS; ++i)
            if (take[i]) spawn(g,&g->stars[i],true);
        if (g->caught>=GOAL) g->phase=WIN;
        return;
    }
    if (eat) { g->growth+=4; g->score+=10; }
    if (g->growth && g->size<MAX_BODY) { ++g->size; --g->growth; }
    if (g->size>=MAX_BODY) g->growth=0;
    memmove(g->body+1,g->body,(g->size-1)*sizeof(Point));
    g->body[0]=p;
    if (eat) spawn(g,&g->fruit,false);
    if (pickup>=0) {
        g->result=PICKUP;
        g->bonus=30;
        g->score+=g->bonus;
        spawn(g,&g->stars[pickup],true);
        if (++g->caught>=GOAL) g->phase=WIN;
    }
}
