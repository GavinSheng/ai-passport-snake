#include "scene.h"
#include <stdio.h>
LV_FONT_DECLARE(star_font);

enum { NAVY=0x0a1026, PANEL=0x172549, MINT=0x55ffd2, GOLD=0xffd668,
       ICE=0xe9f5ff, SOFT=0xabc3eb, PINK=0xff678c, VIOLET=0x6860c9 };

static void box(lv_layer_t *l,int x,int y,int w,int h,int r,int color) {
    lv_area_t a={x,y,x+w-1,y+h-1};
    if (a.y2 < l->_clip_area.y1 || a.y1 > l->_clip_area.y2) return;
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color=lv_color_hex(color);
    d.radius=r;
    lv_draw_rect(l,&d,&a);
}

static void line(lv_layer_t *l,int y,int color,const char *s) {
    lv_draw_label_dsc_t d;
    lv_draw_label_dsc_init(&d);
    d.font=&star_font;
    d.color=lv_color_hex(color);
    d.align=LV_TEXT_ALIGN_CENTER;
    d.text=s;
    d.text_local=1;
    lv_area_t a={6,y,233,y+23};
    lv_draw_label(l,&d,&a);
}

static void star(lv_layer_t *l,int x,int y) {
    box(l,x+2,y+2,9,9,4,0xa7642e);
    box(l,x+5,y,3,13,1,GOLD);
    box(l,x,y+5,13,3,1,GOLD);
    box(l,x+3,y+3,7,7,2,GOLD);
    box(l,x+5,y+5,3,3,1,ICE);
}

static void board(lv_layer_t *l,const Coil *g) {
    box(l,12,44,216,229,9,VIOLET);
    box(l,14,46,212,225,7,0x101b39);
    for(int i=0;i<42;i++) {
        int x=19+(i*71)%201, y=52+(i*43)%212;
        box(l,x,y,2,2,0,0x354675);
    }
    for(int i=0;i<STARS;i++) star(l,16+13*g->stars[i].x,48+13*g->stars[i].y);
    int x=16+13*g->fruit.x,y=48+13*g->fruit.y;
    box(l,x+2,y+3,10,10,4,PINK);
    box(l,x+6,y,5,3,1,MINT);
    box(l,x+4,y+5,2,2,1,ICE);
    for(int i=g->size-1;i>=0;i--) {
        x=16+13*g->body[i].x;
        y=48+13*g->body[i].y;
        int c=i==0?ICE:i%4==0?0x22b6ab:MINT;
        if(i) {
            int dx=g->body[i-1].x-g->body[i].x,dy=g->body[i-1].y-g->body[i].y;
            box(l,x+3+dx*6,y+3+dy*6,7,7,1,c);
        }
        box(l,x+1,y+1,11,11,3,c);
        if(!i) {
            int dx=(g->dir==0)-(g->dir==2),dy=(g->dir==1)-(g->dir==3);
            for(int k=-1;k<=1;k+=2) box(l,x+5+2*dx+k*3*dy,y+5+2*dy+k*3*dx,3,3,1,NAVY);
        }
    }
}

#define T(zh,en) (scene->english ? (en) : (zh))
void paint(lv_event_t *e) {
    const Scene *scene=lv_event_get_user_data(e);
    const Coil *g=&scene->game;
    lv_layer_t *l=lv_event_get_layer(e);
    char buf[64];
    box(l,0,0,240,320,0,NAVY);
    if(g->phase==MENU) {
        for(int i=0;i<25;i++) box(l,14+i*53%210,20+i*37%112,2,2,0,SOFT);
        for(int i=0;i<15;i++) {
            int x=i<5?145-13*i:i<10?80:80+13*(i-9);
            int y=i<5?28:i<10?28+(i-5)*13:80;
            box(l,x,y,12,12,4,i%3?MINT:0x2fc2ab);
        }
        box(l,145,28,14,14,4,ICE);
        box(l,154,30,3,3,1,NAVY);
        box(l,154,37,3,3,1,NAVY);
        star(l,113,53);
        star(l,48,73);
        star(l,179,35);
        line(l,104,GOLD,T("星 环 蛇   /   STAR COIL","S T A R   C O I L"));
        line(l,133,ICE,T("咬住蛇身，圈住星星","Loop around stars"));
        box(l,24,170,192,36,12,MINT);
        line(l,177,NAVY,g->step?T("<   逐步模式   >","<   Step Mode   >"):T("<   自动模式   >","<   Arcade   >"));
        snprintf(buf,sizeof buf,T("最高分  %d","Best  %d"),scene->best[g->step]);
        line(l,216,GOLD,buf);
        line(l,252,ICE,T("上下切换   确定开始","Up/Down   OK to play"));
        line(l,280,SOFT,T("长按确定切换英文","Hold OK for Chinese"));
        return;
    }
    board(l,g);
    snprintf(buf,sizeof buf,T("星  %02d/10     得分  %04d","Stars %02d/10   %04d"),g->caught,g->score);
    line(l,13,GOLD,buf);
    if(g->phase==RUN) {
        if(g->bonus) {
            snprintf(buf,sizeof buf,T("收星 +%d","Loop +%d"),g->bonus);
            line(l,282,GOLD,buf);
        } else line(l,282,ICE,g->step?T("上左转 下右转 确定直走","L: Up   R: Down   OK: Go"):T("上左转 下右转 确定暂停","Up: L   Down: R   OK: II"));
        return;
    }
    box(l,25,98,190,120,15,VIOLET);
    box(l,27,100,186,116,14,PANEL);
    line(l,114,g->phase==LOST?PINK:GOLD,g->phase==LOST?T("航行结束","Flight over"):
         g->phase==WIN?T("星图完成","Sky complete"):T("已暂停","Paused"));
    snprintf(buf,sizeof buf,T("最高分  %d","Best  %d"),scene->best[g->step]);
    line(l,147,ICE,buf);
    line(l,181,MINT,g->phase==PAUSE?T("确定继续","OK to resume"):T("确定再来","OK to retry"));
    line(l,282,SOFT,T("长按确定返回","Hold OK for menu"));
}
