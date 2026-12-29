#include "hid.h"
#include "views.h"
#include "talk_clock.h"
#include <notification/notification_messages.h>
#include <stdio.h>

typedef struct {
    TalkClock clock;
    bool connected;
} TalkModel;

static const NotificationSequence triple = {
    &message_vibro_on, &message_delay_100, &message_vibro_off, &message_delay_100,
    &message_vibro_on, &message_delay_100, &message_vibro_off, &message_delay_100,
    &message_vibro_on, &message_delay_100, &message_vibro_off, NULL};
static const NotificationSequence finish = {
    &message_vibro_on, &message_delay_500, &message_vibro_off, NULL};

static bool talk_connected(Hid* app) {
#ifdef HID_TRANSPORT_USB
    UNUSED(app);
    return furi_hal_hid_is_connected();
#else
    return app->linked;
#endif
}

static void talk_draw(Canvas* canvas, void* context) {
    TalkModel* m = context;
    TalkClock* t = &m->clock;
    char s[20];
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 1, 9, m->connected ? "SLAYT  <  >" : "Baglanti yok");
    snprintf(s, sizeof(s), "%u dk", (unsigned)t->minutes);
    canvas_draw_str_aligned(canvas, 127, 9, AlignRight, AlignBottom, s);
    canvas_set_font(canvas, FontBigNumbers);
    snprintf(s, sizeof(s), "%02lu:%02lu", (unsigned long)(t->left / 60), (unsigned long)(t->left % 60));
    canvas_draw_str_aligned(canvas, 64, 24, AlignCenter, AlignCenter, s);
    canvas_draw_frame(canvas, 2, 36, 124, 5);
    uint32_t width = (122U * t->left) / (60U * t->minutes);
    if(width) canvas_draw_box(canvas, 3, 37, width, 3);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, 51, AlignCenter, AlignBottom,
        t->running ? "OK  Duraklat" : (t->left ? "OK  Baslat / devam" : "Bitti  |  OK tekrar"));
    canvas_draw_str_aligned(canvas, 64, 63, AlignCenter, AlignBottom,
        t->running ? "Geri  Cikis" : "Yukari / Asagi  Sure");
}

static void talk_refresh(void* context) {
    Hid* app = context;
    if(!app->presenting) return;
    unsigned alert = 0;
    bool redraw = false;
    with_view_model(app->presenter, TalkModel * m, {
        uint32_t old = m->clock.left;
        alert = talk_tick(&m->clock, furi_get_tick(), furi_kernel_get_tick_frequency());
        bool linked = talk_connected(app);
        redraw = old != m->clock.left || m->connected != linked;
        m->connected = linked;
    }, redraw);
    if(alert) {
        const NotificationSequence* signals[] = {
            NULL, &sequence_single_vibro, &sequence_double_vibro, &triple, &finish};
        notification_message(app->notifications, signals[alert]);
    }
}

static bool talk_input(InputEvent* e, void* context) {
    Hid* app = context;
    if(e->key == InputKeyBack) return false;
    if(e->type != InputTypeShort) return true;
    if(e->key == InputKeyLeft || e->key == InputKeyRight) {
        if(talk_connected(app)) {
            uint16_t code = e->key == InputKeyLeft ? HID_KEYBOARD_LEFT_ARROW : HID_KEYBOARD_RIGHT_ARROW;
            hid_hal_keyboard_press(app, code);
            hid_hal_keyboard_release(app, code);
        }
    } else {
        with_view_model(app->presenter, TalkModel * m, {
            TalkClock* t = &m->clock;
            if(e->key == InputKeyOk) {
                talk_toggle(t, furi_get_tick(), furi_kernel_get_tick_frequency());
            } else if(!t->running) {
                int minutes = t->minutes + (e->key == InputKeyUp ? 5 : -5);
                talk_reset(t, minutes < 5 ? 90 : (minutes > 90 ? 5 : minutes));
            }
        }, true);
    }
    return true;
}

static void talk_enter(void* context) {
    Hid* app = context;
    with_view_model(app->presenter, TalkModel * m, {
        talk_reset(&m->clock, 15);
        m->connected = talk_connected(app);
    }, true);
    app->presenting = true;
}

static void talk_exit(void* context) {
    Hid* app = context;
    app->presenting = false;
}

void presenter_init(Hid* app) {
    app->presenting = false;
    app->linked = false;
    app->presenter = view_alloc();
    view_allocate_model(app->presenter, ViewModelTypeLocking, sizeof(TalkModel));
    view_set_context(app->presenter, app);
    view_set_draw_callback(app->presenter, talk_draw);
    view_set_input_callback(app->presenter, talk_input);
    view_set_enter_callback(app->presenter, talk_enter);
    view_set_exit_callback(app->presenter, talk_exit);
    view_dispatcher_add_view(app->view_dispatcher, HidViewPresenter, app->presenter);
    view_dispatcher_set_tick_event_callback(app->view_dispatcher, talk_refresh, furi_ms_to_ticks(250));
}

void presenter_destroy(Hid* app) {
    view_dispatcher_remove_view(app->view_dispatcher, HidViewPresenter);
    view_free(app->presenter);
}
