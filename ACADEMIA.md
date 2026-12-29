# Academia · Flipper Zero 1.5.1

Base commit 9e810dc399e027e48ce07751df72168abbb19065. Development branch academia-v1.

## Beybik Mouse

Open Apps → USB or Bluetooth → Remote → Beybik Mouse. This replaces the old Mouse Jiggler view in both Remote apps. It is not a desktop shortcut yet.

Up/down selects a row. Left/right changes the value while stopped. OK starts or stops. Back stops and exits. Settings are saved on exit separately for each Remote app. No clicks are sent. A detected disconnect stops movement until OK is pressed again.

Defaults are 10 seconds, one relative HID unit, and 30 minutes. A HID unit is not necessarily a screen pixel. The display uses ASCII Turkish labels for stock font compatibility.

## Checks before use

1. Run the Academia F7 workflow on academia-v1. Check that the test and firmware steps succeed.
2. Test both Remote apps on a spare host. Check all settings, then exit and reopen to check persistence.
3. Start with 1 second and 1 unit. Check alternating direction, no clicks, manual stop and Back.
4. Disconnect for at least one second and reconnect. Confirm no automatic restart.
5. Verify 15-minute stop, including while the backlight is off. Check other Remote modes.
6. Do not treat this build as tested on hardware until these checks are recorded.
