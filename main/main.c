#include "scene.h"
#include "bsp_pins.h"
#include "controls.h"
#include "bsp_i2c.h"
#include "bsp_display.h"
#include "bsp_button.h"
#include "bsp_audio.h"
#include "bsp_battery.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "nvs.h"

enum {
    AUDIO_IDLE_SLEEP_MS = 30000,
    BATTERY_POLL_MS     = 30000,
    OK_RECOVER_MS       = BSP_BTN_LONG_PRESS_MS + 250,
};

typedef enum { SFX_EAT, SFX_PICKUP, SFX_LOOP, SFX_WIN, SFX_EMPTY, SFX_HIT } Sfx;
typedef struct {
    bool is_battery;
    bsp_btn_t key;
    bsp_btn_ev_t event;
    int64_t time;
    int soc;
} Input;

static const char *TAG = "coil";
static QueueHandle_t events, sounds;
static Scene state, screen;
static nvs_handle_t prefs;
static bool best_dirty[MODES];
static volatile bool battery_ready;
static const char *keys[]={"relax","step","arcade"};

static int64_t now(void) { return esp_timer_get_time()/1000; }

static void button(bsp_btn_t key, bsp_btn_ev_t event, void *arg) {
    (void)arg;
    if (event!=BSP_BTN_PRESS &&
        !(key==BSP_BTN_OK && (event==BSP_BTN_RELEASE || event==BSP_BTN_LONG))) return;
    Input in={.key=key,.event=event,.time=now()};
    xQueueSend(events,&in,0);
}

static void play_tone(int hz, int samples) {
    static int16_t pcm[1280];
    if (samples>1280) samples=1280;
    for (int i=0;i<samples;i++) {
        int env=samples-i;
        if (i<32) env=(env*i)/32;
        pcm[i]=(int16_t)(((i*hz/8000)%2 ? 1:-1)*env*3);
    }
    bsp_audio_write(pcm,(size_t)samples*sizeof(int16_t));
}

static void audio_task(void *arg) {
    (void)arg;
    bool ready=false, sleeping=false;
    for (;;) {
        Sfx sfx;
        TickType_t wait=(ready && !sleeping) ? pdMS_TO_TICKS(AUDIO_IDLE_SLEEP_MS) : portMAX_DELAY;
        if (xQueueReceive(sounds,&sfx,wait)!=pdTRUE) {
            if (ready && !sleeping && bsp_audio_sleep()==ESP_OK) sleeping=true;
            continue;
        }
        if (!ready) {
            if (bsp_audio_init()!=ESP_OK) continue;
            bsp_audio_set_volume(32);
            if (bsp_audio_set_format(16000,16,1)!=ESP_OK) continue;
            ready=true;
        } else if (sleeping) {
            if (bsp_audio_wake()!=ESP_OK) continue;
            sleeping=false;
        }
        switch (sfx) {
            case SFX_EAT:    play_tone(523,800); break;
            case SFX_PICKUP: play_tone(784,1120); break;
            case SFX_LOOP:   play_tone(659,800); play_tone(880,1120); break;
            case SFX_WIN:    play_tone(587,800); play_tone(784,800); play_tone(1047,1280); break;
            case SFX_EMPTY:  play_tone(262,960); break;
            case SFX_HIT:    play_tone(220,960); play_tone(147,1280); break;
        }
    }
}

static void battery_init_task(void *arg) {
    (void)arg;
    if (bsp_battery_init()==ESP_OK) {
        battery_ready=true;
        Input in={.is_battery=true,.soc=bsp_battery_soc()};
        if (events) xQueueSend(events,&in,pdMS_TO_TICKS(200));
    }
    vTaskDelete(NULL);
}

static void record_score(void) {
    Coil *g=&state.game;
    if (g->score<=state.best[g->mode]) return;
    state.best[g->mode]=g->score;
    best_dirty[g->mode]=true;
}

static void flush_best(void) {
    if (!prefs) return;
    bool need_commit=false;
    for (int i=0;i<MODES;i++) {
        if (!best_dirty[i]) continue;
        if (nvs_set_i32(prefs,keys[i],state.best[i])==ESP_OK) {
            best_dirty[i]=false;
            need_commit=true;
        } else {
            ESP_LOGW(TAG,"Score save failed for %s",keys[i]);
        }
    }
    if (need_commit && nvs_commit(prefs)!=ESP_OK)
        ESP_LOGW(TAG,"Score commit failed");
}

static void save_lang(void) {
    if (!prefs) return;
    if (nvs_set_u8(prefs,"lang",state.english ? 1 : 0)!=ESP_OK || nvs_commit(prefs)!=ESP_OK)
        ESP_LOGW(TAG,"Language save failed");
}

static void render(void) {
    if (bsp_lvgl_lock(1000)) {
        screen=state;
        lv_obj_invalidate(lv_screen_active());
        bsp_lvgl_unlock();
    }
}

static int64_t min_wait(int64_t current, int64_t candidate) {
    if (candidate<0) return current;
    if (current<0 || candidate<current) return candidate;
    return current;
}

static void play(void *arg) {
    (void)arg;
    Coil *g=&state.game;
    int64_t next=0, next_batt=0;
    Controls controls={0};
    IdlePower idle;
    idle_init(&idle,now());
    for (;;) {
        int64_t t=now();
        if (ok_recover(&controls,t,OK_RECOVER_MS)) next=t+500;

        bool timed=g->phase==RUN && g->mode!=STEP;
        uint8_t bright=BRIGHT_ACTIVE;
        bool bright_changed=false, auto_pause=false;
        int64_t idle_left=idle_step(&idle,t,timed && !controls.down,&bright,&bright_changed,&auto_pause);
        if (auto_pause) {
            g->phase=PAUSE;
            controls.count=0;
            flush_best();
            render();
            continue;
        }
        if (bright_changed) bsp_display_backlight(bright);

        if (battery_ready && idle.screen!=SCREEN_OFF && t>=next_batt) {
            int soc=bsp_battery_soc();
            next_batt=t+BATTERY_POLL_MS;
            if (soc!=state.battery) {
                state.battery=soc;
                render();
            }
        }

        bool auto_tick=timed && !controls.down;
        int64_t tick_left=auto_tick ? next-t : -1;
        int64_t wait_ms=-1;
        if (auto_tick) wait_ms=min_wait(wait_ms,tick_left>0 ? tick_left : 0);
        if (controls.down) {
            int64_t hold_left=(controls.since+OK_RECOVER_MS)-t;
            wait_ms=min_wait(wait_ms,hold_left>0 ? hold_left : 1);
        }
        wait_ms=min_wait(wait_ms,idle_left);
        if (battery_ready && idle.screen!=SCREEN_OFF) {
            int64_t batt_left=next_batt-t;
            wait_ms=min_wait(wait_ms,batt_left>0 ? batt_left : 1);
        }

        TickType_t wait=wait_ms<0 ? portMAX_DELAY : (wait_ms>0 ? pdMS_TO_TICKS(wait_ms)+1 : 0);
        Input in;
        bool advance=false, dirty=false;
        int old=g->score;
        int turn=0;
        if ((!auto_tick || tick_left>0) && xQueueReceive(events,&in,wait)==pdTRUE) {
            if (in.is_battery) {
                next_batt=now()+BATTERY_POLL_MS;
                if (in.soc!=state.battery) {
                    state.battery=in.soc;
                    render();
                }
                continue;
            }
            bool consume=idle_wake(&idle,in.time,&bright,&bright_changed);
            if (bright_changed) bsp_display_backlight(bright);
            if (consume) continue;

            if (in.key==BSP_BTN_OK) {
                if (in.event==BSP_BTN_PRESS) {
                    ok_down(&controls,in.time);
                    continue;
                }
                Action action=ok_end(&controls,in.time,in.event==BSP_BTN_LONG,BSP_BTN_LONG_PRESS_MS);
                if (action==IDLE) continue;
                controls.count=0;
                if (action==HOLD) {
                    if (g->phase==MENU) {
                        state.english=!state.english;
                        save_lang();
                    } else {
                        g->phase=MENU;
                        flush_best();
                    }
                    dirty=true;
                } else if (g->phase==MENU || g->phase==LOST || g->phase==WIN) {
                    start(g,g->mode,esp_random());
                    next=now()+1800;
                    dirty=true;
                } else if (g->mode==STEP) {
                    advance=true;
                } else if (g->phase==RUN) {
                    g->phase=PAUSE;
                    flush_best();
                    dirty=true;
                } else {
                    g->phase=RUN;
                    next=now()+1200;
                    dirty=true;
                }
            } else if (g->phase==MENU) {
                g->mode=(g->mode+(in.key==BSP_BTN_UP ? MODES-1 : 1))%MODES;
                dirty=true;
            } else if (g->phase==RUN) {
                turn=in.key==BSP_BTN_UP ? -1 : 1;
                if (g->mode!=STEP) {
                    queue_turn(&controls,turn);
                    continue;
                }
                advance=true;
            }
        } else if (auto_tick && now()>=next) {
            turn=next_turn(&controls);
            advance=true;
        }
        if (advance) {
            move_coil(g,turn);
            if (g->phase!=RUN) controls.count=0;
            if (old!=g->score) record_score();
            if (g->phase!=RUN || g->bonus>0) flush_best();
            next=now()+pace(g);
            if (sounds) {
                Sfx sfx;
                bool send=true;
                if (g->phase==WIN) sfx=SFX_WIN;
                else if (g->phase==LOST || g->phase==HURT) sfx=SFX_HIT;
                else if (g->result==LOOP) sfx=SFX_LOOP;
                else if (g->result==PICKUP) sfx=SFX_PICKUP;
                else if (g->result==EMPTY) sfx=SFX_EMPTY;
                else if (old!=g->score) sfx=SFX_EAT;
                else send=false;
                if (send) xQueueSend(sounds,&sfx,0);
            }
            dirty=true;
        }
        if (dirty) render();
    }
}

void app_main(void) {
    state.game.mode=RELAX;
    state.battery=-1;
#ifdef STAR_COIL_EN
    state.english=true;
#endif
    esp_err_t nvs_err=nvs_flash_init();
    if (nvs_err!=ESP_OK) {
        ESP_LOGW(TAG,"NVS init failed (%s); scores will not persist",esp_err_to_name(nvs_err));
    } else if (nvs_open("starcoil",NVS_READWRITE,&prefs)!=ESP_OK) {
        ESP_LOGW(TAG,"NVS open failed; scores will not persist");
    } else {
        for (int i=0;i<MODES;i++) {
            int32_t v=0;
            if (nvs_get_i32(prefs,keys[i],&v)==ESP_OK && v>0) state.best[i]=v;
        }
        uint8_t lang=0;
        if (nvs_get_u8(prefs,"lang",&lang)==ESP_OK) state.english=lang!=0;
    }

    // Initialize shared I2C0 once before spawning audio and battery workers.
    if (bsp_i2c_init()!=ESP_OK)
        ESP_LOGW(TAG,"Shared I2C unavailable; audio and battery disabled");

    if (bsp_display_init()!=ESP_OK || !bsp_lvgl_init() || !bsp_lvgl_lock(1000)) return;
    screen=state;
    lv_obj_add_event_cb(lv_screen_active(),paint,LV_EVENT_DRAW_MAIN,&screen);
    lv_obj_invalidate(lv_screen_active());
    bsp_lvgl_unlock();
    bsp_display_backlight(BRIGHT_ACTIVE);

    sounds=xQueueCreate(4,sizeof(Sfx));
    if (sounds && xTaskCreate(audio_task,"effects",6144,NULL,4,NULL)!=pdPASS) {
        vQueueDelete(sounds);
        sounds=NULL;
    }
    events=xQueueCreate(24,sizeof(Input));
    if (!events || bsp_button_init(button,NULL)!=ESP_OK ||
        xTaskCreate(play,"coil",6144,NULL,5,NULL)!=pdPASS)
        ESP_LOGE(TAG,"Game input unavailable");

    if (xTaskCreate(battery_init_task,"battery",3072,NULL,2,NULL)!=pdPASS)
        ESP_LOGW(TAG,"Battery monitor task unavailable");
}
