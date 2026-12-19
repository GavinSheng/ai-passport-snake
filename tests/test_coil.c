#include "coil.h"
#include <assert.h>
#include <stdio.h>
static void close_ring(Coil *g) {
    move_coil(g,1);
    for (int i=0;i<4;i++) move_coil(g,0);
}
int main(void) {
    Coil g;
    start(&g,true,1);
    close_ring(&g);
    assert(g.caught==1 && g.score==100 && g.phase==RUN);
    start(&g,false,2);
    g.stars[1]=(Point){8,6};
    g.caught=8;
    close_ring(&g);
    assert(g.score==400 && g.phase==WIN);
    start(&g,true,5);
    g.stars[0]=(Point){10,7};
    close_ring(&g);
    assert(g.phase==LOST && !g.score);
    start(&g,true,6);
    move_coil(&g,0); move_coil(&g,0);
    assert(g.score==10 && g.size==23);
    g.phase=PAUSE;
    move_coil(&g,1);
    assert(g.body[0].x==11 && g.dir==0);
    g.phase=RUN;
    for(int i=0;i<6;i++) move_coil(&g,0);
    assert(g.phase==LOST);
    start(&g,false,7);
    g.stars[0]=(Point){10,5};
    move_coil(&g,0);
    assert(g.phase==LOST);
    // Replay a complete game without moving any stars by hand.
    const char *route =
        "SRSRLSSRLLSSRRLSLSLSSLRRLRLSSSSSRSRSRSSSRLRSRSSRSSSRLRR"
        "SSLSLSLRLSSRRSLSRLSRSRSSRSSLSLRSLSLSSSSSSLRSLSRSRSRS";
    start(&g,true,1);
    for (int i=0; route[i]; ++i) {
        assert(g.phase==RUN);
        move_coil(&g,(route[i]=='R')-(route[i]=='L'));
        for (int j=0; j<g.size; ++j) {
            assert(g.body[j].x>=0 && g.body[j].x<W);
            assert(g.body[j].y>=0 && g.body[j].y<H);
            for (int k=0; k<j; ++k)
                assert(g.body[j].x!=g.body[k].x || g.body[j].y!=g.body[k].y);
        }
    }
    assert(g.phase==WIN && g.caught==10 && g.score==1210);
    puts("Star Coil tests passed");
}
