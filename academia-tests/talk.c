#include <assert.h>
#include "../applications/system/hid_app/talk_clock.h"
int main(void) {
    TalkClock t = {0};
    talk_reset(&t, 15);
    assert(t.left == 900 && !t.running);
    talk_toggle(&t, 0, 1000);
    assert(talk_tick(&t, 600000, 1000) == 1);
    assert(talk_tick(&t, 600100, 1000) == 0);
    talk_toggle(&t, 601000, 1000);
    assert(!t.running && t.left == 299);
    talk_toggle(&t, 611000, 1000);
    assert(talk_tick(&t, 790000, 1000) == 2);
    assert(talk_tick(&t, 850000, 1000) == 3);
    assert(talk_tick(&t, 910000, 1000) == 4);
    assert(!t.running && t.left == 0);
    talk_toggle(&t, UINT32_MAX - 499, 1000);
    assert(talk_tick(&t, 500, 1000) == 0 && t.left == 899);
    return 0;
}
