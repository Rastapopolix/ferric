/* SPDX-License-Identifier: GPL-3.0-only
 * A plain voice for the white keys: two-operator FM, eight notes, dry and in the middle, as it is meant for W/'s IN. After
 * Carpincho's. The tape is the effect. */
#include "ferric.h"
#ifndef FE_POOL
#define FE_POOL
#endif
#ifndef FE_HOT
#define FE_HOT
#endif
#ifndef FE_PUBLISH
#define FE_PUBLISH() __asm__ volatile("" ::: "memory")
#endif
#define NVOX 8
typedef struct { float p, q, dp, dq, a, at, dat, x; uint8_t midi, held; } vox_t;
voice_t Vo;
static vox_t vx_[NVOX]; static uint32_t vnext;
static float SRr = 44100.f, sine[1025] FE_POOL, hz[128] FE_POOL;
static volatile uint8_t kq[16]; static volatile uint32_t kw, kr;
static uint8_t tick_; static float ck_a, ck_p, ck_d;             /* the click (tape.c says when) */

void syn_boot(float sr)
{
    static const float R[12] = {8.1757989f, 8.6619572f, 9.1770240f, 9.7227182f, 10.3008612f, 10.9133822f, 11.5623257f, 12.2498574f, 12.9782718f, 13.7500000f, 14.5676175f, 15.4338532f};
    uint32_t i, k;
    SRr = sr;
    for (i = 0; i <= 256u; i++) {                              /* a quarter turn, mirrored */
        float x = (float)i * 0.0061359232f, y = x * x, s = x * (1.f - y / 6.f * (1.f - y / 20.f * (1.f - y / 42.f * (1.f - y / 72.f * (1.f - y / 110.f)))));
        sine[i] = sine[512 - i] = s; sine[512 + i] = sine[1024 - i] = -s;
    }
    for (i = 0; i < 128u; i++) { float f = R[i % 12u]; for (k = 0; k < i / 12u; k++) f *= 2.f; hz[i] = f; }
    for (i = 0; i < NVOX; i++) vx_[i].a = 0;
    ck_a = ck_p = ck_d = 0; tick_ = T.tick; kw = kr = vnext = 0; Vo.tone = 35; Vo.atk = 10; Vo.dec = 60;
}
static inline float sn(float p)
{
    int i; float f;
    p -= (float)(int)p; if (p < 0) p += 1.f;
    p *= 1024.f; i = (int)p; if (i > 1023) i = 1023; f = p - (float)i;
    return sine[i] + (sine[i + 1] - sine[i]) * f;
}
float turn_sin(float p) { return sn(p); }
void syn_key(int midi, int on) { if (kw - kr < 16u) { kq[kw & 15u] = (uint8_t)((midi & 127) | (on ? 128 : 0)); FE_PUBLISH(); kw++; } }
static void strike(int midi)
{
    vox_t *o = &vx_[0]; uint32_t i; float u;
    for (i = 0; i < NVOX; i++) { vox_t *w = &vx_[(vnext + i) % NVOX]; if (w->a < o->a) o = w; }
    vnext++;
    o->midi = (uint8_t)midi; o->held = 1; o->p = o->q = o->at = 0; o->dp = hz[midi] / SRr; o->dq = o->dp * 2.f;
    u = (float)Vo.atk * 0.01f; o->dat = 1.f / ((0.003f + 1.2f * u * u) * SRr);
    o->a = 0.26f * (1.3f - 0.005f * (float)midi); o->x = (float)Vo.tone * 0.007f;
}
FE_HOT void syn_run(float *out, uint32_t n)
{
    const float d = 1.f - (float)Vo.dec * 0.01f, slow = 1.f - (0.15f + 9.f * d * d) / SRr, off = 1.f - 5.f / SRr;
    uint32_t i, k;
    while (kr != kw) { const uint8_t e = kq[kr & 15u]; FE_PUBLISH(); kr++; if (e & 128u) strike(e & 127u); else for (k = 0; k < NVOX; k++) if (vx_[k].midi == e) vx_[k].held = 0; }
    if (T.tick != tick_) { tick_ = T.tick; ck_a = T.strong ? 0.5f : 0.3f; ck_p = 0; ck_d = (T.strong ? 1760.f : 1175.f) / SRr; }
    for (i = 0; i < n; i++) {
        float s = 0;
        if (ck_a > 0.0005f) { s = sn(ck_p) * ck_a; ck_p += ck_d; if (ck_p >= 1.f) ck_p -= 1.f; ck_a *= 1.f - 140.f / SRr; }
        for (k = 0; k < NVOX; k++) {
            vox_t *o = &vx_[k];
            if (o->a < 0.0002f) { o->a = 0; continue; }
            if (o->at < 1.f) { o->at += o->dat; if (o->at > 1.f) o->at = 1.f; } else o->a *= slow;
            if (!o->held) o->a *= off;
            s += sn(o->p + o->x * (0.4f + 2.f * o->a) * sn(o->q)) * o->a * o->at;
            o->p += o->dp; if (o->p >= 1.f) o->p -= 1.f;
            o->q += o->dq; if (o->q >= 1.f) o->q -= 1.f;
        }
        s = s > 1.5f ? 1.5f : s < -1.5f ? -1.5f : s;
        out[i] = s * (27.f + s * s) / (27.f + 9.f * s * s);
    }
}
