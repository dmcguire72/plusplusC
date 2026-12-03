#ifndef DEFINES_H
#define DEFINES_H

#define FP 8
#define GEM_SLOTS 3
#define GOLD_BAR_SLOTS 1

static inline i32 ex(Entity *e) { return e->x >> FP; }
static inline i32 ey(Entity *e) { return e->y >> FP; }

static inline i32 isqrt(i32 n)
{
    i32 r = 0;
    while ((r + 1) * (r + 1) <= n) r++;
    return r;
}

static inline i32 isin(i32 deg)
{
    deg %= 360; if (deg < 0) deg += 360;
    i32 sign = 1;
    if (deg >= 180) { deg -= 180; sign = -1; }
    i32 t = deg * (180 - deg);
    return sign * (4 * t * 1000) / (40500 - t);
}

static inline i32 imin(i32 a, i32 b) { return a < b ? a : b; }

static inline u8 lift8(u8 c, u32 amount) { return (u8)(c + ((255 - c) * amount) / 255); }

static u32 rng_state = 0x2468ACE1;
static inline i32 rnd(i32 lo, i32 hi)
{
    rng_state = rng_state * 1664525u + 1013904223u;
    return lo + (i32)((rng_state >> 8) % (u32)(hi - lo + 1));
}

static inline void disc(Platform *d, i32 cx, i32 cy, i32 r, u32 c)
{
    for (i32 dy = -r; dy <= r; dy++)
    {
        i32 dx = isqrt(r * r - dy * dy);
        CALL(d, fill_rect, cx - dx, cy + dy, 2 * dx + 1, 1, c);
    }
}

#endif /* DEFINES_H */