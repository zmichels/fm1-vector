#include "motion.h"
#include <stdint.h>

enum { RATE = 100, CAPACITY = 8 * RATE, PERIOD = 16 };
static struct {
    uint16_t depth[CAPACITY];
    float stride, end;
    unsigned min_ticks, max_ticks, length, cursor, count;
    int state, finish;
} m;
_Static_assert(sizeof m <= 3072, "Gesture storage exceeds 3 KiB");

void motion_clear(void) {
    m.length = m.cursor = m.count = 0;
    m.finish = 0;
    m.state = MOTION_EMPTY;
}

void motion_init(float sample_rate) {
    /* Count whole control ticks to avoid cumulative timing error. */
    m.stride = (float)(PERIOD * RATE) / sample_rate;
    m.max_ticks = (unsigned)(sample_rate * (8.f / PERIOD) + .5f);
    m.min_ticks = (unsigned)(sample_rate * (.25f / PERIOD));
    if (m.min_ticks * PERIOD < sample_rate * .25f) ++m.min_ticks;
    motion_clear();
}

static void close_loop(void) {
    if (m.length < m.min_ticks) {
        m.finish = 1;
        return;
    }
    m.cursor = 0;
    m.state = MOTION_PLAYING;
}

void motion_record(void) {
    if (m.state == MOTION_RECORDING) close_loop();
    else {
        motion_clear();
        m.state = MOTION_RECORDING;
    }
}

void motion_toggle(void) {
    if (m.state == MOTION_RECORDING) close_loop();
    else if (m.state == MOTION_PLAYING) m.state = MOTION_PAUSED;
    else if (m.state == MOTION_PAUSED) m.state = MOTION_PLAYING;
}

int motion_state(void) { return m.state; }

float motion_progress(void) {
    if (!m.length) return 0;
    return m.state == MOTION_RECORDING ? (float)m.length / m.max_ticks
                                       : (float)m.cursor / m.length;
}

float motion_seconds(void) {
    if (!m.length) return 0;
    return m.length == m.max_ticks ? 8.f : m.length * m.stride / RATE;
}

float motion_tick(float manual_depth) {
    float hand = manual_depth < 0 ? 0 : manual_depth > 1 ? 1 : manual_depth;
    if (m.state == MOTION_RECORDING) {
        if (m.count < CAPACITY && m.length * m.stride >= m.count)
            m.depth[m.count++] = (uint16_t)(hand * 65535.f + .5f);
        m.end = hand;
        ++m.length;
        if (m.length == m.max_ticks || (m.finish && m.length >= m.min_ticks))
            close_loop();
        return hand;
    }
    if (m.state != MOTION_PLAYING) return hand;

    float pos = m.cursor * m.stride;
    unsigned i = (unsigned)pos;
    float a = m.depth[i] * (1.f / 65535.f);
    float b = i + 1 < m.count ? m.depth[i + 1] * (1.f / 65535.f) : a;
    float target = a + (b - a) * (pos - i);

    /* Arrive at the actual hand position even if recording ended between
       stored samples. Ease out of it over the first 80 ms on every pass.
       Playback still takes exactly the number of ticks that was recorded. */
    float tail = (m.length - 1 - m.cursor) * m.stride;
    float w = pos < 8.f ? pos * .125f : tail < 1.f ? tail : 1.f;
    w = w * w * (3.f - 2.f * w);
    if (++m.cursor == m.length) m.cursor = 0;
    return m.end + (target - m.end) * w;
}
