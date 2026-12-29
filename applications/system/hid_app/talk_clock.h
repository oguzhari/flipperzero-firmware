#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint32_t start;
    uint32_t accumulated;
    uint32_t left;
    uint8_t minutes;
    bool running;
} TalkClock;

static inline void talk_reset(TalkClock* t, uint8_t minutes) {
    t->minutes = minutes;
    t->left = minutes * 60U;
    t->accumulated = 0;
    t->running = false;
}

static inline unsigned talk_tick(TalkClock* t, uint32_t now, uint32_t hz) {
    if(!t->running) return 0;
    uint32_t old = t->left;
    uint32_t duration = t->minutes * 60U;
    uint32_t elapsed = (t->accumulated + (now - t->start)) / hz;
    if(elapsed >= duration) {
        t->left = 0;
        t->running = false;
        return 4;
    }
    t->left = duration - elapsed;
    if(old > 60 && t->left <= 60) return 3;
    if(old > 120 && t->left <= 120) return 2;
    if(old > 300 && t->left <= 300) return 1;
    return 0;
}

static inline void talk_toggle(TalkClock* t, uint32_t now, uint32_t hz) {
    if(t->running) {
        talk_tick(t, now, hz);
        t->accumulated += now - t->start;
        t->running = false;
    } else {
        if(!t->left) talk_reset(t, t->minutes);
        t->start = now;
        t->running = true;
    }
}
