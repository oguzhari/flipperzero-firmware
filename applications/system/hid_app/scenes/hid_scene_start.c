#include "../hid.h"
#include "../views.h"

enum HidSubmenuIndex {
    HidSubmenuIndexPresenter,
    HidSubmenuIndexKeynote,
    HidSubmenuIndexKeynoteVertical,
    HidSubmenuIndexKeyboard,
    HidSubmenuIndexMedia,
    HidSubmenuIndexTikTok,
    HidSubmenuIndexMouse,
    HidSubmenuIndexMouseClicker,
    HidSubmenuIndexMouseJiggler,
    HidSubmenuIndexRemovePairing,
    HidSubmenuIndexDers,
    HidSubmenuIndexMakale,
    HidSubmenuIndexToplanti,
    HidSubmenuIndexTez,
};

static void hid_scene_start_submenu_callback(void* context, uint32_t index) {
    furi_assert(context);
    Hid* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void hid_scene_start_on_enter(void* context) {
    Hid* app = context;
    submenu_add_item(
        app->submenu, "Akademik Sunum", HidSubmenuIndexPresenter, hid_scene_start_submenu_callback, app);
    submenu_add_item(
        app->submenu, "Keynote", HidSubmenuIndexKeynote, hid_scene_start_submenu_callback, app);
    submenu_add_item(
        app->submenu,
        "Keynote Vertical",
        HidSubmenuIndexKeynoteVertical,
        hid_scene_start_submenu_callback,
        app);
    submenu_add_item(
        app->submenu, "Keyboard", HidSubmenuIndexKeyboard, hid_scene_start_submenu_callback, app);
    submenu_add_item(
        app->submenu, "Media", HidSubmenuIndexMedia, hid_scene_start_submenu_callback, app);
    submenu_add_item(
        app->submenu, "Mouse", HidSubmenuIndexMouse, hid_scene_start_submenu_callback, app);
#ifdef HID_TRANSPORT_BLE
    submenu_add_item(
        app->submenu,
        "TikTok Controller",
        HidSubmenuIndexTikTok,
        hid_scene_start_submenu_callback,
        app);
#endif
    submenu_add_item(
        app->submenu,
        "Mouse Clicker",
        HidSubmenuIndexMouseClicker,
        hid_scene_start_submenu_callback,
        app);
    submenu_add_item(
        app->submenu,
        "Beybik Mouse",
        HidSubmenuIndexMouseJiggler,
        hid_scene_start_submenu_callback,
        app);
#ifdef HID_TRANSPORT_BLE
    submenu_add_item(
        app->submenu,
        "Bluetooth Unpairing",
        HidSubmenuIndexRemovePairing,
    HidSubmenuIndexDers,
    HidSubmenuIndexMakale,
    HidSubmenuIndexToplanti,
    HidSubmenuIndexTez,
        hid_scene_start_submenu_callback,
        app);
#endif

    const char* shortcuts[] = {"F5  Ders", "F6  Makale", "F7  Toplanti", "F8  Tez"};
    for(unsigned i = 0; i < 4; i++) {
        submenu_add_item(app->submenu, shortcuts[i], HidSubmenuIndexDers + i,
                         hid_scene_start_submenu_callback, app);
    }
    submenu_set_selected_item(
        app->submenu, scene_manager_get_scene_state(app->scene_manager, HidSceneStart));
    view_dispatcher_switch_to_view(app->view_dispatcher, HidViewSubmenu);
}

bool hid_scene_start_on_event(void* context, SceneManagerEvent event) {
    Hid* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event >= HidSubmenuIndexDers && event.event <= HidSubmenuIndexTez) {
            const uint16_t codes[] = {
                HID_KEYBOARD_F5, HID_KEYBOARD_F6, HID_KEYBOARD_F7, HID_KEYBOARD_F8};
            uint16_t code = codes[event.event - HidSubmenuIndexDers];
            hid_hal_keyboard_press(app, code);
            hid_hal_keyboard_release(app, code);
        } else if(event.event == HidSubmenuIndexRemovePairing) {
            scene_manager_next_scene(app->scene_manager, HidSceneUnpair);
        } else {
            HidView view_id;

            switch(event.event) {
            case HidSubmenuIndexPresenter:
                view_id = HidViewPresenter;
                break;
            case HidSubmenuIndexKeynote:
                view_id = HidViewKeynote;
                hid_keynote_set_orientation(app->hid_keynote, false);
                break;
            case HidSubmenuIndexKeynoteVertical:
                view_id = HidViewKeynote;
                hid_keynote_set_orientation(app->hid_keynote, true);
                break;
            case HidSubmenuIndexKeyboard:
                view_id = HidViewKeyboard;
                break;
            case HidSubmenuIndexMedia:
                view_id = HidViewMedia;
                break;
            case HidSubmenuIndexTikTok:
                view_id = BtHidViewTikTok;
                break;
            case HidSubmenuIndexMouse:
                view_id = HidViewMouse;
                break;
            case HidSubmenuIndexMouseClicker:
                view_id = HidViewMouseClicker;
                break;
            case HidSubmenuIndexMouseJiggler:
                view_id = HidViewMouseJiggler;
                break;
            default:
                furi_crash();
            }

            scene_manager_set_scene_state(app->scene_manager, HidSceneMain, view_id);
            scene_manager_next_scene(app->scene_manager, HidSceneMain);
        }

        scene_manager_set_scene_state(app->scene_manager, HidSceneStart, event.event);
        consumed = true;
    }

    return consumed;
}

void hid_scene_start_on_exit(void* context) {
    Hid* app = context;
    submenu_reset(app->submenu);
}
