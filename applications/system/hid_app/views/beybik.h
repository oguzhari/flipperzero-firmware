#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t interval;
    uint8_t distance;
    uint8_t limit;
} BeybikSettings;

static const uint8_t intervals[] = {1, 5, 10, 30, 60};
static const int8_t distances[] = {1, 2, 5, 10};
static const uint8_t limits[] = {0, 15, 30, 60, 120};

typedef struct {
    BeybikSettings cfg;
    uint32_t started;
    uint32_t last;
    uint32_t seconds;
    bool running;
    bool negative;
} Beybik;

static inline bool beybik_valid(BeybikSettings s) {
    return s.interval < sizeof(intervals) && s.distance < sizeof(distances) &&
           s.limit < sizeof(limits);
}

static inline void beybik_start(Beybik* b, uint32_t now) {
    b->started = b->last = now;
    b->seconds = 0;
    b->negative = false;
    b->running = true;
}

// Unsigned differences tolerate a tick counter rollover. Skip missed movements.
static inline int8_t beybik_update(Beybik* b, bool connected, uint32_t now, uint32_t hz) {
    if(!b->running) return 0;
    b->seconds = (now - b->started) / hz;
    uint32_t limit = limits[b->cfg.limit] * 60U;
    if(!connected || (limit && b->seconds >= limit)) {
        b->running = false;
        return 0;
    }
    if(now - b->last < intervals[b->cfg.interval] * hz) return 0;
    b->last = now;
    b->negative = !b->negative;
    int8_t step = distances[b->cfg.distance];
    return b->negative ? -step : step;
}
