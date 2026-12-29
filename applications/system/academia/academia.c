#include <furi.h>
#include <furi_hal_rtc.h>
#include <gui/gui.h>
#include <gui/view_port.h>
#include <loader/loader.h>
#include <storage/storage.h>
#include <toolbox/saved_struct.h>
#include <stdio.h>
#include <string.h>

#define ROOT EXT_PATH("academia")
#define USB_REMOTE EXT_PATH("apps/USB/hid_usb.fap")
#define BLE_REMOTE EXT_PATH("apps/Bluetooth/hid_ble.fap")

typedef enum { Home, Observe, Snapshot, Inventory, Focus } Screen;
typedef enum { Slides, Mouse, Log, Room, Tags, Server, Desk, Sessions, Count } Item;
static const char* const items[] = {
    "Sunum", "Beybik Mouse", "Gozlem", "Derslik IR", "NFC envanter",
    "Proxmox", "Ofis", "Calisma"};
static const char* const events[] = {"head", "movement", "speech", "cough", "interrupt"};
static const uint8_t periods[] = {45, 25, 15, 5};
static const char* const modes[] = {"Ders", "Odak", "Kongre", "Mola"};

typedef struct {
    Screen screen;
    uint8_t selected;
    uint8_t mode;
    bool ble;
    bool error;
    bool splash;
    uint32_t start;
    uint32_t session;
    uint32_t count;
    uint32_t elapsed;
    uint8_t last;
    char lines[4][24];
} Panel;

typedef struct {
    FuriMessageQueue* queue;
    FuriMutex* lock;
    Panel panel;
} Academia;

static void draw(Canvas* c, void* context) {
    Academia* app = context;
    furi_mutex_acquire(app->lock, FuriWaitForever);
    Panel p = app->panel;
    furi_mutex_release(app->lock);
    char buf[40];
    canvas_clear(c);
    canvas_set_font(c, FontPrimary);
    if(p.splash) {
        canvas_draw_frame(c, 3, 3, 122, 58);
        canvas_draw_str_aligned(c, 64, 25, AlignCenter, AlignCenter, "ACADEMIA");
        canvas_set_font(c, FontSecondary);
        canvas_draw_str_aligned(c, 64, 42, AlignCenter, AlignCenter, "Flipper Zero  /  1.5.1");
        return;
    }
    canvas_draw_str(c, 2, 10, p.screen == Home ? "Academia" : items[p.selected]);
    canvas_set_font(c, FontSecondary);
    canvas_draw_line(c, 0, 13, 127, 13);
    if(p.screen == Home) {
        canvas_draw_str_aligned(c, 126, 10, AlignRight, AlignBottom, p.ble ? "BT" : "USB");
        for(unsigned i = 0; i < 3; ++i) {
            unsigned index = (p.selected + Count + i - 1) % Count;
            if(i == 1) {
                canvas_draw_box(c, 0, 26, 128, 12);
                canvas_set_color(c, ColorWhite);
            }
            canvas_draw_str(c, 5, 24 + 12 * i, items[index]);
            canvas_set_color(c, ColorBlack);
        }
        const char* hint = "OK  Ac";
        if(p.selected == Slides || p.selected == Mouse || p.selected == Desk) hint = "< > USB / BT    OK Ac";
        if(p.selected == Sessions) {
            snprintf(buf, sizeof(buf), "< %s %u dk >   OK", modes[p.mode], (unsigned)periods[p.mode]);
            hint = buf;
        }
        canvas_draw_str(c, 2, 62, hint);
    } else if(p.screen == Observe) {
        snprintf(buf, sizeof(buf), "%lus  #%lu", (unsigned long)p.elapsed, (unsigned long)p.count);
        canvas_draw_str_aligned(c, 127, 10, AlignRight, AlignBottom, buf);
        canvas_draw_str(c, 1, 24, "Yukari Bas   Asagi Hareket");
        canvas_draw_str(c, 1, 36, "Sol Ses     Sag Oksuruk");
        canvas_draw_str(c, 1, 48, "OK Kesinti   Geri Bitir");
        canvas_draw_str(c, 1, 62, p.error ? "SD yazma hatasi" : (p.count ? events[p.last] : "Kayit acik"));
    } else if(p.screen == Focus) {
        uint32_t total = periods[p.mode] * 60U;
        uint32_t left = total > p.elapsed ? total - p.elapsed : 0;
        snprintf(buf, sizeof(buf), "%02lu:%02lu", (unsigned long)(left / 60), (unsigned long)(left % 60));
        canvas_set_font(c, FontBigNumbers);
        canvas_draw_str_aligned(c, 64, 31, AlignCenter, AlignCenter, buf);
        canvas_set_font(c, FontSecondary);
        canvas_draw_str(c, 2, 59, left ? modes[p.mode] : "Sure doldu");
        canvas_draw_str_aligned(c, 126, 59, AlignRight, AlignBottom, "Geri  Cik");
    } else {
        for(unsigned i = 0; i < 4; i++) canvas_draw_str(c, 1, 24 + i * 10, p.lines[i]);
        canvas_draw_str(c, 1, 64, p.screen == Inventory ? "OK NFC oku   Geri Cik" : "OK Yenile   Geri Cik");
    }
}

static void input(InputEvent* event, void* context) {
    Academia* app = context;
    if(event->type == InputTypeShort) furi_message_queue_put(app->queue, event, 0);
}

static bool record_event(Storage* storage, Panel* p, const char* label, uint32_t tick) {
    char line[96];
    uint32_t ms = (uint64_t)(tick - p->start) * 1000 / furi_kernel_get_tick_frequency();
    snprintf(line, sizeof(line), "%lu,%lu,%lu,%s\n", (unsigned long)p->session,
             (unsigned long)p->start, (unsigned long)ms, label);
    File* file = storage_file_alloc(storage);
    bool ok = storage_file_open(file, ROOT "/events.csv", FSAM_WRITE, FSOM_OPEN_APPEND);
    if(ok) {
        ok = storage_file_write(file, line, strlen(line)) == strlen(line) && storage_file_sync(file);
        storage_file_close(file);
    }
    storage_file_free(file);
    return ok;
}

static void read_panel(Storage* storage, Panel* p) {
    char data[128] = {0};
    memset(p->lines, 0, sizeof(p->lines));
    File* file = storage_file_alloc(storage);
    const char* path = p->screen == Inventory ? ROOT "/inventory.txt" : ROOT "/server.txt";
    if(storage_file_open(file, path, FSAM_READ, FSOM_OPEN_EXISTING)) {
        storage_file_read(file, data, sizeof(data) - 1);
        storage_file_close(file);
    }
    storage_file_free(file);
    if(!data[0]) {
        snprintf(p->lines[0], sizeof(p->lines[0]), "Companion ile esitle");
        return;
    }
    unsigned row = 0;
    unsigned col = 0;
    for(unsigned i = 0; data[i] && row < 4; i++) {
        if(data[i] == '\n') {
            row++;
            col = 0;
        } else if(data[i] >= ' ' && data[i] <= '~' && col < 21) {
            p->lines[row][col++] = data[i];
        }
    }
}

static void launch(const char* path, const char* args) {
    Loader* loader = furi_record_open(RECORD_LOADER);
    loader_enqueue_launch(loader, path, args, LoaderDeferredLaunchFlagGui);
    furi_record_close(RECORD_LOADER);
}

int32_t academia_app(void* arg) {
    UNUSED(arg);
    Gui* gui = furi_record_open(RECORD_GUI);
    Storage* storage = furi_record_open(RECORD_STORAGE);
    storage_common_mkdir(storage, ROOT);
    Academia* app = malloc(sizeof(Academia));
    app->lock = furi_mutex_alloc(FuriMutexTypeNormal);
    app->queue = furi_message_queue_alloc(8, sizeof(InputEvent));
    Panel p = {.splash = true};
    uint8_t pref = 0;
    if(saved_struct_load(ROOT "/profile.bin", &pref, 1, 0xAC, 1) && pref < 8) {
        p.mode = pref % 4;
        p.ble = pref >= 4;
    }
    app->panel = p;
    ViewPort* port = view_port_alloc();
    view_port_draw_callback_set(port, draw, app);
    view_port_input_callback_set(port, input, app);
    gui_add_view_port(gui, port, GuiLayerFullscreen);
    bool active = true;
    while(active) {
        InputEvent e;
        bool pressed = furi_message_queue_get(app->queue, &e, furi_ms_to_ticks(p.splash ? 600 : 250)) == FuriStatusOk;
        uint32_t now = furi_get_tick();
        uint32_t elapsed = (now - p.start) / furi_kernel_get_tick_frequency();
        if(p.splash) {
            p.splash = false;
        } else if(!pressed) {
            if((p.screen != Observe && p.screen != Focus) || elapsed == p.elapsed) continue;
            p.elapsed = elapsed;
        } else if(e.key == InputKeyBack) {
            if(p.screen == Home) active = false;
            if(p.screen == Observe && !record_event(storage, &p, "end", now) && !p.error) {
                p.error = true;
            } else {
                p.screen = Home;
            }
        } else if(p.screen == Home) {
            if(e.key == InputKeyUp || e.key == InputKeyDown) {
                p.selected = (p.selected + (e.key == InputKeyUp ? Count - 1 : 1)) % Count;
            } else if(e.key == InputKeyLeft || e.key == InputKeyRight) {
                if(p.selected == Sessions) p.mode = (p.mode + (e.key == InputKeyLeft ? 3 : 1)) % 4;
                if(p.selected == Slides || p.selected == Mouse || p.selected == Desk) p.ble = !p.ble;
            } else if(e.key == InputKeyOk) {
                p.elapsed = 0;
                p.start = now;
                if(p.selected == Log) {
                    p.session = furi_hal_rtc_get_timestamp();
                    p.count = 0;
                    p.screen = Observe;
                    p.error = !record_event(storage, &p, "start", now);
                } else if(p.selected == Sessions) {
                    p.screen = Focus;
                } else if(p.selected == Server || p.selected == Tags) {
                    p.screen = p.selected == Server ? Snapshot : Inventory;
                    read_panel(storage, &p);
                } else {
                    if(p.selected == Room) launch("Infrared", NULL);
                    else launch(p.ble ? BLE_REMOTE : USB_REMOTE,
                                p.selected == Mouse ? "beybik" : (p.selected == Slides ? "present" : NULL));
                    active = false;
                }
            }
        } else if(p.screen == Observe) {
            unsigned index = e.key == InputKeyUp ? 0 : e.key == InputKeyDown ? 1 :
                             e.key == InputKeyLeft ? 2 : e.key == InputKeyRight ? 3 : 4;
            p.error = !record_event(storage, &p, events[index], now);
            if(!p.error) {
                p.count++;
                p.last = index;
            }
        } else if(p.screen == Inventory && e.key == InputKeyOk) {
            launch("NFC", NULL);
            active = false;
        } else if(p.screen == Snapshot && e.key == InputKeyOk) {
            read_panel(storage, &p);
        }
        furi_mutex_acquire(app->lock, FuriWaitForever);
        app->panel = p;
        furi_mutex_release(app->lock);
        view_port_update(port);
    }
    view_port_enabled_set(port, false);
    gui_remove_view_port(gui, port);
    view_port_free(port);
    furi_message_queue_free(app->queue);
    furi_mutex_free(app->lock);
    free(app);
    uint8_t value = p.mode + (p.ble ? 4 : 0);
    if(value != pref) saved_struct_save(ROOT "/profile.bin", &value, 1, 0xAC, 1);
    furi_record_close(RECORD_STORAGE);
    furi_record_close(RECORD_GUI);
    return 0;
}
