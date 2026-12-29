/*  happy-new-year.c -- a New Year's card for your terminal.
 *
 *  Three acts. First, flat drawings made of characters. Then the
 *  characters leave the page: one swarm of points flows from shape to shape,
 *  every shape a function, turned by two rotations, hidden by a depth buffer,
 *  and shaded with characters. Last, a few quiet words.
 *
 *      cc -O2 happy-new-year.c -o happy-new-year -lm && ./happy-new-year
 *      cl /O2 /utf-8 /std:c11 happy-new-year.c
 *
 *  The shading ramp and the idea of a spinning thing made of characters come
 *  from donut.c by Andy Sloane. Copyright (c) 2026 chiilabo, MIT License.
 */
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wchar.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/ioctl.h>
#include <unistd.h>
#endif

enum { N = 60000, MAXW = 400, MAXH = 150, BESIDE = 1 };   /* BESIDE: right half of a wide glyph */
#define TAU 6.2831853f
#define LEN(a) (int)(sizeof(a) / sizeof *(a))

typedef struct { float x, y, z; } Vec;
typedef struct { Vec at, normal; float tone; } Point;

static int   W = 80, H = 24;
static wchar_t glyph[MAXW * MAXH];
static float depth[MAXW * MAXH], light[MAXW * MAXH];

/* ---- small tools --------------------------------------------------------- */

static float hash(int i, int k)                        /* repeatable 0..1 */
{
    unsigned n = (unsigned)i * 374761393u + (unsigned)k * 668265263u;
    n = (n ^ n >> 13) * 1274126177u;
    n = (n ^ n >> 15) * 2246822519u;
    return (float)((n ^ n >> 16) & 0xffffff) / 16777216.f;
}
static float clamp(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static float ease(float x)  { x = clamp(x); return x * x * (3 - 2 * x); }
static float mix(float a, float b, float k) { return a + (b - a) * k; }
static Vec blend(Vec a, Vec b, float k)
{
    return (Vec){ mix(a.x, b.x, k), mix(a.y, b.y, k), mix(a.z, b.z, k) };
}
static Vec turn(Vec p, float yaw, float pitch)         /* Rx(pitch) Ry(yaw) */
{
    float s = sinf(yaw), c = cosf(yaw), x = p.x * c + p.z * s, z = p.z * c - p.x * s;
    s = sinf(pitch), c = cosf(pitch);
    return (Vec){ x, p.y * c - z * s, p.y * s + z * c };
}
static Vec direction(float u, float v)                 /* even over a sphere */
{
    float y = 1 - 2 * u, r = sqrtf(1 - y * y);
    return (Vec){ r * cosf(TAU * v), y, r * sinf(TAU * v) };
}

/* ---- shapes -------------------------------------------------------------- */

static const struct { char c; unsigned char row[7]; } font[] = {   /* 5 x 7 */
    { '0', { 14, 17, 17, 17, 17, 17, 14 } }, { '2', { 14, 17,  1,  6,  8, 16, 31 } },
    { '6', { 14, 16, 16, 30, 17, 17, 14 } }, { '7', { 31,  1,  2,  4,  8,  8,  8 } },
    { 'A', { 14, 17, 17, 31, 17, 17, 17 } }, { 'E', { 31, 16, 16, 30, 16, 16, 31 } },
    { 'H', { 17, 17, 17, 31, 17, 17, 17 } }, { 'N', { 17, 25, 21, 19, 17, 17, 17 } },
    { 'P', { 30, 17, 17, 30, 16, 16, 16 } }, { 'R', { 30, 17, 17, 30, 20, 18, 17 } },
    { 'W', { 17, 17, 17, 21, 21, 27, 17 } }, { 'Y', { 17, 17, 10,  4,  4,  4,  4 } },
};
static int lit(char c, int x, int y)
{
    int f = 0;
    while (f < LEN(font) && font[f].c != c) f++;
    return f < LEN(font) && x >= 0 && x < 5 && y >= 0 && y < 7 && font[f].row[y] >> (4 - x) & 1;
}
/* Letters built of cubes: choose a letter, a lit cube, a face, a spot on it. */
static Point word(int i, const char *s, float size, float y0, float thick)
{
    int n = (int)strlen(s), k = i % n, x = 0, y = 0;
    while (s[k] == ' ') k = (k + 1 + i / n % (n - 1)) % n;
    for (int j = 5; j < 60; j++) {
        x = (int)(hash(i, j) * 5), y = (int)(hash(i, j + 60) * 7);
        if (lit(s[k], x, y)) break;
    }
    float a = hash(i, 1), b = hash(i, 2), side = hash(i, 3);
    Vec p = { a, b, thick }, m = { 0, 0, 1 };
    if      (side > .9f) p = (Vec){ a, b, -thick },                      m = (Vec){ 0, 0, -1 };
    else if (side > .8f) p = (Vec){ side > .85f ? 1.f : 0, a, (2 * b - 1) * thick }, m = (Vec){ side > .85f ? 1.f : -1.f, 0, 0 };
    else if (side > .7f) p = (Vec){ a, side > .75f ? 1.f : 0, (2 * b - 1) * thick }, m = (Vec){ 0, side > .75f ? -1.f : 1.f, 0 };
    return (Point){ { (k * 6 + x + p.x - (n * 6 - 1) / 2.f) * size,
                      y0 + (3.5f - y - p.y) * size, p.z * size }, m, 1.35f };
}
static Point last_year(int i, float t) { (void)t; return word(i, "2026", .135f, 0, 1.3f); }
static Point this_year(int i, float t) { (void)t; return word(i, "2027", .135f, 0, 1.3f); }

/* 2027 is a year of the sheep: puffs of wool and a few ellipsoids. */
static Point sheep(int i, float t)
{
    float open = fabsf(fmodf(t, 1.7f) - 1.3f) < .08f ? .25f : 1, flap = .05f * sinf(t * 14) * (sinf(t * 2) > 0);
    const float part[][7] = {                           /* centre, radii, tone */
        { 0, .20f, .22f, .47f, .37f, .32f, .16f },                              /* face  */
        { -.22f, .24f, .50f, .045f, .095f * open, .05f, 9 }, { .22f, .24f, .50f, .045f, .095f * open, .05f, 9 },
        { -.06f, .13f, .55f, .028f, .026f, .03f, 9 }, { .06f, .13f, .55f, .028f, .026f, .03f, 9 }, /* Y */
        { 0, .05f, .55f, .022f, .065f, .03f, 9 },
        { -.74f, .17f + flap, .05f, .2f, .1f, .1f, .8f }, { .74f, .17f + flap, .05f, .2f, .1f, .1f, .8f },
        { -.2f, -.42f, .46f, .1f, .08f, .1f, 1.3f }, { .2f, -.42f, .46f, .1f, .08f, .1f, 1.3f },
        { -.24f, -.80f, .25f, .16f, .09f, .17f, 1.2f }, { .24f, -.80f, .25f, .16f, .09f, .17f, 1.2f },
    };
    Vec   d = direction(hash(i, 1), hash(i, 2)), c, r = { .2f, .2f, .2f }, core = { 0, 0, 0 };
    float pick = hash(i, 4), tone = .85f;
    if (pick < .34f) {                                  /* body */
        c = direction((i % 14 + .5f) / 14, i % 14 * .618034f), core.y = -.5f;
        c = (Vec){ c.x * .36f, c.y * .16f - .5f, c.z * .26f };
    } else if (pick < .68f) {                           /* curls around the face */
        float a = TAU * (i % 12) / 12;
        c = (Vec){ .5f * cosf(a), .24f + .36f * sinf(a), .02f }, core.y = .24f;
        if (hash(i, 5) < .3f) c = (Vec){ .23f * (i % 3 - 1), .57f, .3f }, r = (Vec){ .15f, .13f, .12f }, tone = 1.1f;
    } else {
        const float *e = part[pick < .78f ? 0 : i % LEN(part)];
        c = (Vec){ e[0], e[1], e[2] }, r = (Vec){ e[3], e[4], e[5] }, tone = e[6], core = c;
    }
    Vec   at = { c.x + d.x * r.x, c.y + d.y * r.y, c.z + d.z * r.z };
    Vec   n = { d.x / r.x * .1f + (at.x - core.x) * .8f, d.y / r.y * .1f + (at.y - core.y) * .8f, d.z / r.z * .1f + (at.z - core.z) * .8f };
    float l = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z) + 1e-6f;
    return (Point){ at, { n.x / l, n.y / l, n.z / l }, tone };
}

/* A box with a ribbon. It rattles, the lid flies off, and somebody is in. */
#define POP 1.8f
static Point gift(int i, float t)
{
    float u = t - POP, a = 2 * hash(i, 1) - 1, b = 2 * hash(i, 2) - 1, pick = hash(i, 7);
    if (hash(i, 6) < .7f) {
        Point p = sheep(i, t);
        float k = .45f + .43f * ease(u / .6f), bounce = u > .9f ? .16f * fabsf(sinf((u - .9f) * TAU / 1.8f)) : 0;
        float jump = -.3f * (1 - ease(u / .4f)) + .26f * sinf(clamp(u / .9f) * TAU / 2) + bounce - .03f;
        p.at = (Vec){ p.at.x * k, p.at.y * k + jump, p.at.z * k };
        if (u < 0) p.tone = 0;
        return p;
    }
    Point p;
    int   side = (int)(hash(i, 3) * 4);
    float s = side & 1 ? 1.f : -1.f, band = fabsf(a) < .17f ? 2.f : .5f;
    if (pick < .85f) {                                  /* sides of the box, or of the lid */
        int   lid = pick > .58f;
        float w = lid ? .62f : .55f, y = lid ? .24f + .09f * b : -.3f + .45f * b;
        p = side < 2 ? (Point){ { a * w, y, s * w }, { 0, 0, s }, band } : (Point){ { s * w, y, a * w }, { s, 0, 0 }, band };
        if (pick > .68f) p = (Point){ { a * w, .33f, b * w }, { 0, 1, 0 }, fabsf(b) < .17f ? 2 : band };
    } else {                                            /* bow */
        float q = TAU * hash(i, 1), v = TAU * hash(i, 2), r = .15f + .05f * cosf(v);
        p = (Point){ { s * .18f + r * cosf(q), .48f + .8f * r * sinf(q), .05f * sinf(v) }, { cosf(v) * cosf(q), cosf(v) * sinf(q), sinf(v) }, 1.6f };
    }
    float shake = .1f * sinf(t * 42) * (t > 1 && u < 0), x = p.at.x;
    p.at.x += shake * (p.at.y + .75f), p.at.y += fabsf(shake) * .6f;
    if (u > 0 && pick > .58f) {                         /* off goes the lid */
        float c = cosf(3 * u), q = sinf(3 * u), y = p.at.y - .33f;
        p.at.x = x * c - y * q + 1.7f * u, p.at.y = x * q + y * c + .33f + 2.6f * u - .9f * u * u;
        p.tone *= 1 - ease((u - .4f) / .5f);
    } else if (u > .3f) p.at.y -= 2.4f * ease((u - .3f) / .8f);
    return p;
}
static Point fireworks(int i, float t)                 /* five shells, 26 rays each */
{
    int shell = i % 5, ray = shell * 26 + i / 5 % 26;
    float age = t - .3f * shell, a = age > 0 ? age : 0;
    float r = (shell ? .62f : 1.05f) * (1 - expf(-3 * a)) * (1 - .7f * hash(i, 3) * clamp(a));
    Vec d = direction(hash(ray, 1), hash(ray, 2));
    return (Point){ { shell ? 1.05f * cosf(shell * 2.2f) + d.x * r : d.x * r,
                      (shell ? .42f * sinf(shell * 2.4f) : 0) + d.y * r - .13f * a * a, d.z * r },
                    { 0, 0, 1 }, age < 0 ? 0 : 1.5f * clamp(1.25f - a * .42f) * (1 - ease((t - 1.5f) / .9f)) };
}

/* ---- act one: flat -------------------------------------------------------- */

#define WALK 3.6f
#define STAR 5.7f                                       /* the first shooting star */
#define LIFT 9.9f                                       /* the stars gather */

static int wide(wchar_t c) { return c > 0xff && !(c >= 0xff61 && c <= 0xff9f); }

/* Draws rows of text; what lies between a row's ends hides the sky. */
static void picture(const wchar_t **row, int rows, int x0, int y0, float shown, float glow)
{
    for (int y = 0; y < rows; y++) {
        int x = x0, begun = 0;
        for (const wchar_t *c = row[y]; *c; x += 1 + wide(*c++)) {
            int i = (y0 + y) * W + x;
            begun |= *c != ' ';
            if (!begun || y0 + y < 0 || y0 + y >= H || x < 0 || x + wide(*c) >= W) continue;
            if (y + (x - x0) / 44.f > shown) break;     /* still printing */
            glyph[i] = *c, light[i] = glow;
            if (wide(*c)) glyph[i + 1] = BESIDE, light[i + 1] = glow;
        }
    }
}
static float sky(int x, int y, float t)                 /* ever more shooting stars */
{
    float k = clamp((t - STAR) / (LIFT - STAR - .3f)), best = 0;
    int   lane = x + 2 * y;
    for (int n = 0; n < 3; n++) {
        float trip = H * (1.5f + n * .4f), run = (t - STAR) * (30 + 26 * hash(lane, n)) - trip * hash(lane, n + 3) * (1 - .3f * k);
        int   lap = (int)floorf(run / trip);
        float tail = run - lap * trip - y, len = 7 + 40 * k * k * k;
        if (lap < 0 || hash(lane * 7 + lap, n + 6) > .012f + .9f * k * k * k || tail < 0 || tail > len) continue;
        best = fmaxf(best, 1 - tail / len);
    }
    return best;
}
static void flat(float t)
{
    static const wchar_t *sitting[] = {
        L"            ,.-⌒ヽ⌒ヽ⌒-.,",
        L"         ,ｼ                  ﾐ,",
        L"       ミ                      彡",
        L"        ﾐ,  (⌒ヽ⌒ヽ⌒ヽ⌒)  ,ｼ",
        L"   ,.---､ ｼ                  ﾐ ,---.,",
        L" (      ) |  ●          ●  | (      )",
        L" `-.,_ノ  ! 〃     Ｙ     〃 !  ヽ_,.-'",
        L"          ヽ,              ,ノ",
        L"        ,ｼ⌒`ｰ-.,______,.-ｰ'⌒ﾐ,",
        L"      ミ                        彡",
        L"     ﾐ      (_,つ      ⊂,_)      ｼ",
        L"      ミ                        彡",
        L"       ヾ,                    ,ソ",
        L"          `-(__⌒)~~~~(⌒__)-'",
    };
    static const wchar_t *feet[] = { L"               `∪-∪ｰｰ∪-∪'", L"               `-∪∪ｰｰ-∪∪'" };
    static const wchar_t *face[] = { L"(_,|  0 Ｙ 0  |,_)             彡)", L"(_,|  - Ｙ -  |,_)             彡)", L"(_,|  0 ▽ 0  |,_)             彡)" };
    static const wchar_t *trot[] = { L"  `ｰ∪∪ｰ-∪∪'", L"  `∪ｰ∪-∪ｰ∪'" };

    if (t < WALK) {
        const wchar_t *now[LEN(sitting)];
        memcpy((void *)now, sitting, sizeof now);
        if (fabsf(t - 1.95f) < .08f || fabsf(t - 2.25f) < .08f) now[5] = L" (      ) |  －          －  | (      )";
        if (t > 2.5f && (int)(t * 6) % 2)
            now[4] = L"  ,.---.  ｼ                  ﾐ  ,.---.", now[9] = L"      ミ    (_,つ      ⊂,_)    彡", now[10] = L"     ﾐ                            ｼ";
        picture(now, LEN(now), W / 2 - 20, H / 2 - 7, t < 1.5f ? t / 1.5f * 15 : 99, .8f);
        return;
    }
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W && t > STAR; x++) {
            float v = sky(x, y, t);
            if (v > 0) glyph[y * W + x] = "..-/+*#@"[(int)(v * 7.99f)], light[y * W + x] = .15f + .85f * v;
        }
    float dim = 1 - ease((t - 8) / 1.1f), go = (t - WALK) * 40, stop = W - W * .28f;
    int   walking = go < stop, step = (int)(t * 7) % 2, x = W - (int)(walking ? go : stop), y = H - 12;
    int   joy = t > 6.6f, hop = joy && step;
    if (dim < .1f) return;
    for (int i = 2; i < W && t < STAR + 2; i += 3)      /* a little grass */
        if (hash(i, 40) < .5f && glyph[(y + 7) * W + i] == ' ') glyph[(y + 7) * W + i] = "_.,\""[(int)(hash(i, 41) * 4)], light[(y + 7) * W + i] = .3f * dim;
    const wchar_t *ewe[] = {
        L"    ,-⌒ヽ⌒-､  ,-⌒ヽ⌒ヽ⌒-､", L"  ミ          ミ'             ﾐ", face[joy ? 2 : fabsf(t - 4.7f) < .1f || fabsf(t - 6.2f) < .08f],
        L"    ヽ,____,ノ                 ｼ", L"              ヾ,           ,ソ", feet[walking && step] };
    picture(ewe, LEN(ewe), x, y - hop, 99, .85f * dim);
    for (int k = 0; k < 3; k++) {
        int up = (int)(t * 8 + k * 1.3f) % 2;
        const wchar_t *lamb[] = { L"  ,⌒ヽ⌒ヽ⌒､", joy ? L"(・▽・)      ミ" : L"(・Ｙ・)      ミ", trot[walking && up] };
        picture(lamb, LEN(lamb), x + 37 + k * 18, y + 3 - (joy && up), 99, .75f * dim);
    }
}
static Point paper(int i, float t)                      /* the same sky, as points */
{
    int   x = (int)(W * hash(i, 1)), y = (int)(H * hash(i, 2));
    float unit = (W / 3.56f < H ? W / 3.56f : (float)H) / 2;
    (void)t;
    return (Point){ { (x + .5f - W / 2.f) / unit / 2, (H / 2.f - y - .5f) / unit, 0 }, { 0, 0, 1 }, .06f + 1.2f * sky(x, y, LIFT) };
}

/* ---- act three: a few words ----------------------------------------------- */

static void whisper(float t)
{
    static const struct { const char *text; float at; int column, row; } say[] = {
        { "HAPPY", 22.05f, -29, -12 }, { "NEW", 22.95f, -47, -3 }, { "YEAR", 23.4f, 1, -3 }, { "2027", 24.3f, -23, 6 },
    };
    int q = W / 100 < H / 27 ? W / 100 : H / 27;
    if (q < 1) q = 1;
    for (int k = 0; k < LEN(say); k++)
        for (int y = 0; y < 7 * q; y++)
            for (int x = 0; x < 60 * q; x++) {
                int   c = x / q / 12, X = W / 2 + say[k].column * q + x, Y = H / 2 + say[k].row * q + y;
                float glow = ease((t - say[k].at - .06f * c) / .7f);
                if (glow <= 0 || c >= (int)strlen(say[k].text) || X < 0 || Y < 0 || X >= W || Y >= H) continue;
                if (!lit(say[k].text[c], x / q % 12 / 2, y / q)) continue;
                glyph[Y * W + X] = ".:=*#"[(int)(glow * 4.99f)], light[Y * W + X] = .15f + .75f * glow;
            }
}

/* ---- the show ------------------------------------------------------------ */

static const struct { float start; Point (*shape)(int, float); float yaw, sway, pitch, tumble; } show[] = {
    {  0.0f, paper,      0,     0,    0,    0    },
    {  LIFT, last_year,  0,     .30f, .08f, 0    },
    { 12.6f, this_year,  0,     .42f, .08f, 0    },
    { 15.3f, gift,       0,     .38f, .20f, 0    },
    { 19.8f, fireworks,  0,     0,    0,    0    },
};
#define END 27.f

static void draw(float t)
{
    static const char ramp[] = ".,-~:;=!*#$@";
    int s = LEN(show) - 1;
    while (s && t < show[s].start) s--;
    int   q = s ? s - 1 : 0;
    float a = t - show[s].start, b = t - show[q].start, k = s ? ease(a / 1.2f) : 1;
    float yaw = mix(show[q].yaw + show[q].sway * sinf(b * 1.5f), show[s].yaw + show[s].sway * sinf(a * 1.5f), k)
              + (s > 1 ? TAU * k : 0);
    float pitch = mix(show[q].pitch + show[q].tumble * b, show[s].pitch + show[s].tumble * a, k);
    Vec   sun = { -.45f, .55f, .70f };
    float unit = (W / 3.56f < H ? W / 3.56f : (float)H) / 2;

    for (int i = 0; i < W * H; i++) depth[i] = -9, light[i] = 0, glyph[i] = ' ';
    if (!s) { flat(t); return; }

    for (int i = 0; i < N; i++) {
        Point p = show[s].shape(i, a);
        float m = s ? ease((a - .5f * hash(i, 9)) / .9f) : 1;
        if (m < 1) {
            Point o = show[q].shape(i, b);
            float puff = 1 + .45f * sinf(m * TAU / 2) * hash(i, 8);
            p.at = blend(o.at, p.at, m), p.normal = blend(o.normal, p.normal, m), p.tone = mix(o.tone, p.tone, m);
            p.at.x *= puff, p.at.y *= puff;
        }
        if (p.tone < .05f) continue;
        Vec   v = turn(p.at, yaw, pitch), n = turn(p.normal, yaw, pitch);
        float zoom = 5 / (5 - v.z) * unit;
        int   x = (int)floorf(W / 2.f + 2 * v.x * zoom), y = (int)floorf(H / 2.f - v.y * zoom);
        if (x < 0 || y < 0 || x >= W || y >= H || v.z <= depth[y * W + x]) continue;
        float glow = n.x * sun.x + n.y * sun.y + n.z * sun.z;
        glow = .10f + .95f * (glow > 0 ? glow : 0);
        glow = clamp(mix(.8f, glow, ease((t - LIFT) / 1.2f)) * p.tone);
        depth[y * W + x] = v.z, light[y * W + x] = .2f + .8f * glow;
        glyph[y * W + x] = ramp[(int)(glow * 11.99f)];
    }

    float wet = ease((t - LIFT) / 2) * ease((22 - t) / 1.6f);
    for (int x = 0; x < W && wet > .05f; x += 2) {                    /* digital rain behind */
        float len = H * (.3f + .5f * hash(x, 1)), lap = H * 1.4f + len;
        float head = fmodf(t * H * (.25f + .4f * hash(x, 2)) + hash(x, 3) * lap, lap);
        for (int y = 0; y < H; y++) {
            float tail = head - y;
            if (hash(x, 4) > .55f || tail < 0 || tail > len || depth[y * W + x] > -9) continue;
            glyph[y * W + x] = (wchar_t)(33 + 93 * hash(x * MAXH + y, (int)(t * 3 + 9 * hash(x, y))));
            light[y * W + x] = (tail < 1 ? .42f : .24f * (1 - tail / len)) * wet;
        }
    }
    whisper(t);
}

/* ---- terminal ------------------------------------------------------------ */

static volatile sig_atomic_t quit;
static void stop(int sig) { (void)sig; quit = 1; }

static double now(void)
{
    struct timespec s;
    timespec_get(&s, TIME_UTC);
    return s.tv_sec + s.tv_nsec * 1e-9;
}
static void nap(void)
{
#ifdef _WIN32
    Sleep(15);
#else
    usleep(15000);
#endif
}
static void fit(void)
{
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO c;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &c))
        W = c.srWindow.Right - c.srWindow.Left + 1, H = c.srWindow.Bottom - c.srWindow.Top + 1;
#else
    struct winsize c;
    if (!ioctl(1, TIOCGWINSZ, &c) && c.ws_col) W = c.ws_col, H = c.ws_row;
#endif
    W = W < 2 ? 2 : W > MAXW ? MAXW : W, H = H < 2 ? 2 : H > MAXH ? MAXH : H;
}
static char *utf8(char *o, unsigned c)
{
    if (c < 0x80) return *o++ = (char)c, o;
    if (c < 0x800) return *o++ = (char)(0xc0 | c >> 6), *o++ = (char)(0x80 | (c & 63)), o;
    return *o++ = (char)(0xe0 | c >> 12), *o++ = (char)(0x80 | (c >> 6 & 63)), *o++ = (char)(0x80 | (c & 63)), o;
}

static void show_frame(void)
{
    static char out[MAXW * MAXH * 40];
    char *o = out + sprintf(out, "\x1b[H");
    for (int y = 0, old = -1; y < H; y++) {
        for (int x = 0; x < W; x++) {
            int i = y * W + x, l = (int)(light[i] * 15.99f);
            float v = l / 15.f, hot = v > .75f ? (v - .75f) * 4 : 0;
            if (glyph[i] != ' ' && l != old)
                o += sprintf(o, "\x1b[38;2;%d;%d;%dm", (int)(70 * v * v + 110 * hot), (int)(30 + 225 * v), (int)(90 * v * v + 90 * hot)), old = l;
            if (wide(glyph[i])) *o++ = ' ', *o++ = ' ', o += sprintf(o, "\x1b[%dG", x + 1), o = utf8(o, glyph[i]), o += sprintf(o, "\x1b[%dG", ++x + 2);
            else o = utf8(o, glyph[i] == BESIDE ? ' ' : glyph[i]);
        }
        if (y < H - 1) *o++ = '\r', *o++ = '\n';
    }
    fwrite(out, 1, (size_t)(o - out), stdout);
    fflush(stdout);
}

int main(int argc, char **argv)
{
    if (argc == 3 && !strcmp(argv[1], "--film")) {      /* 24 fps, for the video */
        FILE *f = fopen(argv[2], "wb");
        if (!f) return perror(argv[2]), 1;
        W = 128, H = 36;
        for (int n = 0; n < END * 24; n++) {
            draw(n / 24.f);
            for (int i = 0; i < W * H; i++) fputc(glyph[i] & 255, f), fputc(glyph[i] >> 8 & 255, f);
            for (int i = 0; i < W * H; i++) fputc((int)(light[i] * 255), f);
        }
        return fclose(f) ? 1 : 0;
    }
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    system("");                                         /* wakes up ANSI colours */
#endif
    signal(SIGINT, stop);
    printf("\x1b[?25l\x1b[2J");
    for (double start = now(), t = 0; !quit && t < END; t = now() - start) fit(), draw((float)t), show_frame(), nap();
    printf("\x1b[0m\x1b[?25h\n");
    return 0;
}
