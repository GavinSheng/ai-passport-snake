#include "scene.h"
#include "bsp_display.h"
#include "bsp_button.h"
#include "bsp_audio.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "nvs.h"

typedef struct { bsp_btn_t key; bsp_btn_ev_t event; } Input;
static QueueHandle_t events;
static Scene state, screen;
static nvs_handle_t prefs;
static const char *keys[]={"arcade","step"};

static void button(bsp_btn_t key, bsp_btn_ev_t event, void *arg) {
    (void)arg;
    if (key==BSP_BTN_OK ? event==BSP_BTN_PRESS : event!=BSP_BTN_PRESS) return;
    Input in={key,event};
    xQueueSend(events,&in,0);
}

static void tone(int hz) {
    static bool ready;
    static int16_t pcm[1280];
    if (!ready) {
        if (bsp_audio_init()!=ESP_OK || bsp_audio_set_format(16000,16,1)!=ESP_OK) return;
        bsp_audio_set_volume(32);
        ready=true;
    }
    for (int i=0;i<1280;i++)
        pcm[i]=((i*hz/8000)%2 ? 1:-1)*(1280-i)*3;
    bsp_audio_write(pcm,sizeof pcm);
}

static void record(void) {
    Coil *g=&state.game;
    if (g->score<=state.best[g->step]) return;
    state.best[g->step]=g->score;
    if (prefs && (nvs_set_i32(prefs,keys[g->step],g->score)!=ESP_OK || nvs_commit(prefs)!=ESP_OK))
        ESP_LOGW("coil","Score save failed");
}

static void render(void) {
    if (bsp_lvgl_lock(1000)) {
        screen=state;
        lv_obj_invalidate(lv_screen_active());
        bsp_lvgl_unlock();
    }
}

static int64_t now(void) { return esp_timer_get_time()/1000; }

static void play(void *arg) {
    (void)arg;
    Coil *g=&state.game;
    int64_t next=0;
    int turn=0;
    for (;;) {
        Input in;
        bool timed=g->phase==RUN && !g->step;
        int64_t left=next-now();
        TickType_t wait=timed ? (left>0 ? pdMS_TO_TICKS(left)+1 : 0) : portMAX_DELAY;
        bool advance=false;
        int old=g->score;
        if (xQueueReceive(events,&in,wait)==pdTRUE) {
            if (in.event==BSP_BTN_LONG) {
                if (g->phase==MENU) state.english=!state.english;
                else { record(); g->phase=MENU; }
                turn=0;
            } else if (in.key==BSP_BTN_OK) {
                if (g->phase==MENU || g->phase==LOST || g->phase==WIN) {
                    start(g,g->step,esp_random());
                    next=now()+1300;
                    turn=0;
                } else if (g->step) advance=true;
                else {
                    g->phase=g->phase==RUN ? PAUSE : RUN;
                    next=now()+750;
                    turn=0;
                }
            } else if (g->phase==MENU) g->step=!g->step;
            else if (g->phase==RUN) {
                turn=in.key==BSP_BTN_UP ? -1 : 1;
                if (!g->step) continue;
                advance=true;
            }
        } else advance=true;
        if (advance) {
            move_coil(g,turn);
            turn=0;
            if (old!=g->score) record();
            next=now()+pace(g);
        }
        render();
        if (advance && (g->phase==LOST || old!=g->score))
            tone(g->phase==LOST ? 165 : g->bonus ? 880 : 554);
    }
}

void app_main(void) {
    state.game.step=true;
#ifdef STAR_COIL_EN
    state.english=true;
#endif
    if (nvs_flash_init()==ESP_OK && nvs_open("starcoil",NVS_READWRITE,&prefs)==ESP_OK) {
        for (int i=0;i<2;i++) {
            int32_t v=0;
            if (nvs_get_i32(prefs,keys[i],&v)==ESP_OK) state.best[i]=v;
        }
    }
    if (bsp_display_init()!=ESP_OK || !bsp_lvgl_init() || !bsp_lvgl_lock(1000)) return;
    screen=state;
    lv_obj_add_event_cb(lv_screen_active(),paint,LV_EVENT_DRAW_MAIN,&screen);
    lv_obj_invalidate(lv_screen_active());
    bsp_lvgl_unlock();
    bsp_display_backlight(80);
    events=xQueueCreate(12,sizeof(Input));
    if (!events || bsp_button_init(button,NULL)!=ESP_OK ||
        xTaskCreate(play,"coil",6144,NULL,5,NULL)!=pdPASS)
        ESP_LOGE("coil","Game input unavailable");
}
