#include "hid_mouse_jiggler.h"
#include "../hid.h"
#include "beybik.h"
#include <toolbox/saved_struct.h>
#include <stdio.h>

#define BEYBIK_PATH APP_DATA_PATH("beybik.bin")
#define BEYBIK_MAGIC 0xB7
#define BEYBIK_VERSION 1

struct HidMouseJiggler {
    View* view;
    Hid* hid;
    FuriTimer* timer;
};

typedef struct {
    Beybik mouse;
    bool connected;
    bool dirty;
    uint8_t row;
} HidMouseJigglerModel;

static void hid_mouse_jiggler_draw_callback(Canvas* canvas, void* context) {
    HidMouseJigglerModel* m = context;
    Beybik* b = &m->mouse;
    char text[32];
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 1, 10, "Beybik Mouse");
    canvas_set_font(canvas, FontSecondary);
    snprintf(text, sizeof(text), "%02lu:%02lu", (unsigned long)(b->seconds / 60),
             (unsigned long)(b->seconds % 60));
    canvas_draw_str_aligned(canvas, 127, 10, AlignRight, AlignBottom, text);
    canvas_draw_line(canvas, 0, 13, 127, 13);
    const char* labels[] = {"Aralik", "Adim", "Oto durdur"};
    for(uint8_t i = 0; i < 3; i++) {
        uint8_t y = 24 + i * 11;
        bool selected = !b->running && m->row == i;
        if(selected) {
            canvas_draw_box(canvas, 0, y - 9, 128, 11);
            canvas_set_color(canvas, ColorWhite);
        }
        canvas_draw_str(canvas, 3, y, labels[i]);
        if(i == 0) {
            snprintf(text, sizeof(text), "< %u sn >", (unsigned)intervals[b->cfg.interval]);
        } else if(i == 1) {
            snprintf(text, sizeof(text), "< %u >", (unsigned)distances[b->cfg.distance]);
        } else if(b->cfg.limit) {
            snprintf(text, sizeof(text), "< %u dk >", (unsigned)limits[b->cfg.limit]);
        } else {
            snprintf(text, sizeof(text), "< Kapali >");
        }
        canvas_draw_str_aligned(canvas, 125, y, AlignRight, AlignBottom, text);
        canvas_set_color(canvas, ColorBlack);
    }
    canvas_draw_line(canvas, 0, 51, 127, 51);
    canvas_draw_str(canvas, 1, 62, !m->connected ? "Baglanti yok" :
                    (b->running ? "OK: Durdur" : "OK: Baslat"));
    canvas_draw_str_aligned(canvas, 127, 62, AlignRight, AlignBottom, "Geri: Cik");
}

static bool beybik_connected(HidMouseJigglerModel* m) {
#ifdef HID_TRANSPORT_USB
    UNUSED(m);
    return furi_hal_hid_is_connected();
#else
    return m->connected;
#endif
}

static void hid_mouse_jiggler_timer_callback(void* context) {
    HidMouseJiggler* app = context;
    bool redraw = false;
    with_view_model(app->view, HidMouseJigglerModel * m, {
        bool connected = beybik_connected(m);
        redraw = m->mouse.running || m->connected != connected;
        m->connected = connected;
        int8_t dx = beybik_update(
            &m->mouse, m->connected, furi_get_tick(), furi_kernel_get_tick_frequency());
        if(dx) hid_hal_mouse_move(app->hid, dx, 0);
    }, redraw);
}

static void hid_mouse_jiggler_enter_callback(void* context) {
    HidMouseJiggler* app = context;
    BeybikSettings cfg = {0};
    if(!saved_struct_load(BEYBIK_PATH, &cfg, sizeof(cfg), BEYBIK_MAGIC, BEYBIK_VERSION) ||
       !beybik_valid(cfg)) {
        cfg = (BeybikSettings){.interval = 2, .distance = 0, .limit = 2};
    }
    with_view_model(app->view, HidMouseJigglerModel * m, {
        m->mouse = (Beybik){.cfg = cfg};
        m->dirty = false;
        m->row = 0;
    }, true);
    furi_timer_start(app->timer, furi_ms_to_ticks(250));
}

static void hid_mouse_jiggler_exit_callback(void* context) {
    HidMouseJiggler* app = context;
    furi_timer_stop(app->timer);
    BeybikSettings cfg;
    bool dirty;
    with_view_model(app->view, HidMouseJigglerModel * m, {
        m->mouse.running = false;
        cfg = m->mouse.cfg;
        dirty = m->dirty;
    }, false);
    if(dirty && !saved_struct_save(BEYBIK_PATH, &cfg, sizeof(cfg), BEYBIK_MAGIC, BEYBIK_VERSION)) {
        FURI_LOG_W("Beybik", "Settings save failed");
    }
}

static bool hid_mouse_jiggler_input_callback(InputEvent* event, void* context) {
    HidMouseJiggler* app = context;
    if(event->type != InputTypeShort) return false;
    with_view_model(app->view, HidMouseJigglerModel * m, {
        Beybik* b = &m->mouse;
        if(event->key == InputKeyBack) {
            b->running = false;
        } else if(event->key == InputKeyOk) {
            if(b->running) {
                b->running = false;
            } else if(beybik_connected(m)) {
                beybik_start(b, furi_get_tick());
            }
        } else if(!b->running) {
            if(event->key == InputKeyUp || event->key == InputKeyDown) {
                m->row = (m->row + (event->key == InputKeyUp ? 2 : 1)) % 3;
            } else if(event->key == InputKeyLeft || event->key == InputKeyRight) {
                uint8_t* value = m->row == 0 ? &b->cfg.interval :
                                 (m->row == 1 ? &b->cfg.distance : &b->cfg.limit);
                uint8_t n = m->row == 0 ? sizeof(intervals) :
                            (m->row == 1 ? sizeof(distances) : sizeof(limits));
                *value = (*value + (event->key == InputKeyRight ? 1 : n - 1)) % n;
                m->dirty = true;
            }
        }
    }, true);
    return event->key != InputKeyBack;
}

HidMouseJiggler* hid_mouse_jiggler_alloc(Hid* hid) {
    HidMouseJiggler* hid_mouse_jiggler = malloc(sizeof(HidMouseJiggler));

    hid_mouse_jiggler->view = view_alloc();
    view_set_context(hid_mouse_jiggler->view, hid_mouse_jiggler);
    view_allocate_model(
        hid_mouse_jiggler->view, ViewModelTypeLocking, sizeof(HidMouseJigglerModel));
    view_set_draw_callback(hid_mouse_jiggler->view, hid_mouse_jiggler_draw_callback);
    view_set_input_callback(hid_mouse_jiggler->view, hid_mouse_jiggler_input_callback);
    view_set_enter_callback(hid_mouse_jiggler->view, hid_mouse_jiggler_enter_callback);
    view_set_exit_callback(hid_mouse_jiggler->view, hid_mouse_jiggler_exit_callback);

    hid_mouse_jiggler->hid = hid;

    hid_mouse_jiggler->timer = furi_timer_alloc(
        hid_mouse_jiggler_timer_callback, FuriTimerTypePeriodic, hid_mouse_jiggler);

    return hid_mouse_jiggler;
}

void hid_mouse_jiggler_free(HidMouseJiggler* hid_mouse_jiggler) {
    furi_assert(hid_mouse_jiggler);

    furi_timer_stop(hid_mouse_jiggler->timer);
    furi_timer_free(hid_mouse_jiggler->timer);

    view_free(hid_mouse_jiggler->view);

    free(hid_mouse_jiggler);
}

View* hid_mouse_jiggler_get_view(HidMouseJiggler* hid_mouse_jiggler) {
    furi_assert(hid_mouse_jiggler);
    return hid_mouse_jiggler->view;
}

void hid_mouse_jiggler_set_connected_status(HidMouseJiggler* hid_mouse_jiggler, bool connected) {
    furi_assert(hid_mouse_jiggler);
    with_view_model(
        hid_mouse_jiggler->view,
        HidMouseJigglerModel * model,
        { model->connected = connected; if(!connected) model->mouse.running = false; },
        true);
}
