#include <assert.h>
#include "../applications/system/hid_app/views/beybik.h"

int main(void) {
    Beybik b = {.cfg = {2, 0, 2}};
    assert(beybik_valid(b.cfg));
    assert(!beybik_valid((BeybikSettings){5, 0, 0}));
    assert(!beybik_valid((BeybikSettings){0, 4, 0}));
    assert(!beybik_valid((BeybikSettings){0, 0, 5}));
    assert(beybik_update(&b, true, 10000, 1000) == 0);
    beybik_start(&b, 0);
    assert(beybik_update(&b, true, 9999, 1000) == 0);
    assert(beybik_update(&b, true, 10000, 1000) == -1);
    assert(beybik_update(&b, true, 20000, 1000) == 1);
    assert(beybik_update(&b, true, 1800000, 1000) == 0);
    assert(!b.running && b.seconds == 1800);
    beybik_start(&b, 0);
    assert(beybik_update(&b, false, 10000, 1000) == 0);
    assert(!b.running);
    assert(beybik_update(&b, true, 20000, 1000) == 0);
    b.cfg = (BeybikSettings){0, 3, 0};
    beybik_start(&b, UINT32_MAX - 499);
    assert(beybik_update(&b, true, 500, 1000) == -10);
    assert(beybik_update(&b, true, 9000000, 1000) == 10);
    assert(b.running);
    return 0;
}
