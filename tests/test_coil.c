#include "coil.h"
#include "controls.h"
#include <assert.h>
#include <stdio.h>
static void close_ring(Coil *g) {
    move_coil(g,1);
    for (int i=0;i<4;i++) move_coil(g,0);
}
static void test_controls(void) {
    Controls c={0};
    for (int i=0;i<5;++i) {
        ok_down(&c,100*i);
        assert(ok_end(&c,100*i+50,false,500)==TAP);
    }
    ok_down(&c,600);
    assert(ok_end(&c,1100,true,500)==HOLD);
    assert(ok_end(&c,1200,false,500)==IDLE);
    ok_down(&c,1400);
    assert(ok_end(&c,1950,false,500)==HOLD);
    ok_down(&c,2000);
    assert(!ok_recover(&c,2700,750));
    assert(c.down);
    assert(ok_recover(&c,2750,750));
    assert(!c.down);
    assert(ok_end(&c,2800,false,500)==IDLE);
    queue_turn(&c,1);
    queue_turn(&c,-1);
    queue_turn(&c,-1);
    assert(next_turn(&c)==1);
    assert(next_turn(&c)==-1);
    assert(next_turn(&c)==-1);
    assert(!next_turn(&c));

    IdlePower p;
    uint8_t bright=BRIGHT_ACTIVE;
    bool changed=false, auto_pause=false;
    idle_init(&p,1000);
    assert(idle_step(&p,31000,true,&bright,&changed,&auto_pause)==30000);
    assert(!changed && !auto_pause);
    assert(idle_step(&p,61000,true,&bright,&changed,&auto_pause)==IDLE_DIM_MS);
    assert(auto_pause && p.last_input==61000);
    assert(idle_step(&p,80000,false,&bright,&changed,&auto_pause)==11000);
    assert(!changed && p.screen==SCREEN_ON && bright==BRIGHT_ACTIVE);
    assert(idle_step(&p,91000,false,&bright,&changed,&auto_pause)==60000);
    assert(changed && p.screen==SCREEN_DIM && bright==BRIGHT_DIM);
    assert(!idle_wake(&p,92000,&bright,&changed));
    assert(changed && p.screen==SCREEN_ON && bright==BRIGHT_ACTIVE);
    assert(idle_step(&p,182000,false,&bright,&changed,&auto_pause)==-1);
    assert(changed && p.screen==SCREEN_OFF && bright==BRIGHT_OFF);
    assert(idle_wake(&p,185000,&bright,&changed));
    assert(changed && p.screen==SCREEN_ON && bright==BRIGHT_ACTIVE);
    assert(!idle_wake(&p,186000,&bright,&changed));
    assert(!changed);
}

static void test_relax(void) {
    Coil g;
    start(&g,RELAX,1);
    assert(g.lives==3 && pace(&g)==740);
    close_ring(&g);
    assert(g.caught==1 && g.bonus==100 && g.phase==RUN);
    start(&g,RELAX,1);
    g.stars[0]=(Point){10,5};
    move_coil(&g,0);
    assert(g.score==30 && g.caught==1 && g.phase==RUN);
    for (int i=0;i<6;i++) move_coil(&g,0);
    assert(g.body[0].x==0 && g.lives==3);
    for (int i=0;i<4;i++) move_coil(&g,0);
    assert(g.phase==RUN && g.result==EMPTY && g.lives==3 && g.size<22);
    start(&g,RELAX,1);
    // Shift the opening loop over both seams.
    g.mines[0]=(Point){5,6};
    for(int i=0;i<g.size;i++) {
        g.body[i].x=(g.body[i].x+W-7)%W;
        g.body[i].y=(g.body[i].y+H-8)%H;
    }
    g.stars[0]=(Point){W-1,H-1};
    close_ring(&g);
    assert(g.caught==1 && g.score==100);
    start(&g,RELAX,1);
    for(int i=0;i<LIVES;i++) {
        g.mines[i]=(Point){10,5};
        move_coil(&g,0);
        assert(g.lives==LIVES-i-1 && g.result==MINE);
        assert(g.phase==(g.lives ? HURT : LOST));
        move_coil(&g,0);
        assert(g.body[0].x==9);
        if(g.lives) g.phase=RUN;
    }
    start(&g,RELAX,1);
    g.mines[0]=(Point){9,6};
    move_coil(&g,1);
    assert(g.phase==HURT && g.dir==0 && g.lives==2);
    g.phase=RUN;
    move_coil(&g,1);
    assert(g.body[0].x==9 && g.body[0].y==6 && g.size==22);
    start(&g,RELAX,1);
    g.caught=9;
    g.stars[0]=(Point){10,5};
    move_coil(&g,0);
    assert(g.phase==WIN);

    // Unspawned star sentinel (-1, -1) must never count as enclosed.
    start(&g,RELAX,1);
    for (int i=0; i<STARS; ++i) g.stars[i]=(Point){-1,-1};
    close_ring(&g);
    assert(g.caught==0 && g.result==EMPTY);

    // Build a 62-cell perimeter loop and verify growth increments below MAX_BODY.
    start(&g,RELAX,1);
    g.growth=5;
    int idx=0;
    for (int x=1; x<=15; ++x) g.body[idx++]=(Point){x,0};
    for (int y=1; y<=16; ++y) g.body[idx++]=(Point){15,y};
    for (int x=14; x>=0; --x) g.body[idx++]=(Point){x,16};
    for (int y=15; y>=0; --y) g.body[idx++]=(Point){0,y};
    g.size=idx;
    g.dir=2; // heading left from (1,0) -> (0,0) = body[61]
    g.stars[0]=(Point){7,7};
    for (int i=1; i<STARS; ++i) g.stars[i]=(Point){-1,-1};
    for (int i=0; i<LIVES; ++i) g.mines[i]=(Point){-1,-1};
    g.fruit=(Point){-1,-1};
    move_coil(&g,0);
    assert(g.caught==1 && g.size==62 && g.growth==8);

    // Build an exact 64-cell simple loop to verify growth resets at MAX_BODY.
    start(&g,RELAX,1);
    idx=0;
    for (int x=1; x<=15; ++x) g.body[idx++]=(Point){x,0};   // 15
    for (int y=1; y<=16; ++y) g.body[idx++]=(Point){15,y};  // 16 (31)
    for (int x=14; x>=0; --x) g.body[idx++]=(Point){x,16};  // 15 (46)
    for (int y=15; y>=4; --y) g.body[idx++]=(Point){0,y};   // 12 (58)
    g.body[idx++]=(Point){1,4}; // 59
    g.body[idx++]=(Point){1,3}; // 60
    g.body[idx++]=(Point){0,3}; // 61
    g.body[idx++]=(Point){0,2}; // 62
    g.body[idx++]=(Point){0,1}; // 63
    g.body[idx++]=(Point){0,0}; // 64
    assert(idx==MAX_BODY);
    g.size=MAX_BODY;
    g.growth=4;
    g.dir=2; // (1,0) -> (0,0) = body[63]
    g.stars[0]=(Point){7,7};
    for (int i=1; i<STARS; ++i) g.stars[i]=(Point){-1,-1};
    for (int i=0; i<LIVES; ++i) g.mines[i]=(Point){-1,-1};
    g.fruit=(Point){-1,-1};
    move_coil(&g,0);
    assert(g.caught==1 && g.size==MAX_BODY && g.growth==0);
}

int main(void) {
    test_controls();
    test_relax();
    Coil g;
    start(&g,STEP,1);
    close_ring(&g);
    assert(g.caught==1 && g.score==100 && g.phase==RUN);
    start(&g,ARCADE,2);
    g.stars[1]=(Point){8,6};
    g.caught=8;
    close_ring(&g);
    assert(g.score==400 && g.phase==WIN);
    start(&g,STEP,5);
    g.stars[0]=(Point){10,7};
    close_ring(&g);
    assert(g.phase==LOST && g.result==EMPTY);
    start(&g,STEP,6);
    move_coil(&g,0); move_coil(&g,0);
    assert(g.score==10 && g.size==23);
    g.phase=PAUSE;
    move_coil(&g,1);
    assert(g.body[0].x==11 && g.dir==0);
    g.phase=RUN;
    for(int i=0;i<6;i++) move_coil(&g,0);
    assert(g.phase==LOST && g.result==WALL);
    start(&g,ARCADE,7);
    g.stars[0]=(Point){10,5};
    move_coil(&g,0);
    assert(g.phase==LOST && g.result==STAR);
    // Replay a complete game without moving any stars by hand.
    const char *route =
        "SRSRLSSRLLSSRRLSLSLSSLRRLRLSSSSSRSRSRSSSRLRSRSSRSSSRLRR"
        "SSLSLSLRLSSRRSLSRLSRSRSSRSSLSLRSLSLSSSSSSLRSLSRSRSRS";
    start(&g,STEP,1);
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
