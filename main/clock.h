#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
typedef struct {
    int64_t due;
    unsigned bpm, frac, pulse;
    int bend;
} timeline;
// BPM, bend and deltas are integer hundredths. One MIDI pulse spans 250000000 / bpm us.
static inline unsigned rate(const timeline *t){
    int v=(int)t->bpm+t->bend;
    return v<4000?4000:v>24000?24000:(unsigned)v;
}
static inline void pitch_bend(timeline *t,int offset,int64_t now){
    if(offset==t->bend) return;
    unsigned old=rate(t);
    t->bend=offset;
    unsigned next=rate(t);
    if(old==next) return;
    // Scale only the fraction of a pulse still outstanding, including short touches.
    if(t->due>now) t->due=now+((t->due-now)*old+next/2)/next;
    t->frac=0;
}
static inline void advance(timeline *t) {
    // 60e6 / 24, carry the fractional microseconds across ticks.
    unsigned n = 250000000u + t->frac;
    t->due += n / rate(t);
    t->frac = n % rate(t);
    t->pulse++;
}
static inline void tempo(timeline *t, int delta) {
    int b = (int)t->bpm + delta;
    t->bpm = b < 4000 ? 4000 : b > 24000 ? 24000 : b;
    t->frac = 0;
}
static inline unsigned encode(uint8_t *out, int64_t us, uint8_t command, bool tick) {
    unsigned ms = (us / 1000) & 8191;
    unsigned n = 0;
    out[n++] = 0x80 | (ms >> 7);
    if (command) {
        out[n++] = 0x80 | (ms & 127);
        out[n++] = command;
    }
    if (tick) {
        out[n++] = 0x80 | (ms & 127);
        out[n++] = 0xf8;
    }
    return n;
}
static inline bool target_name(const uint8_t *s, unsigned len) {
    return len == 10 && s && !memcmp(s, "JIANT FM-1", 10);
}
