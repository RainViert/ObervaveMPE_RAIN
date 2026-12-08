/* SPDX-License-Identifier: GPL-3.0-only */
/* The effects after the output stage: a stereo chorus, two mono delays (RAIN 3; was a ping-pong) in note values of
 * the tempo or in ms, and a
 * plate reverb (J. Dattorro's figure-of-eight tank, 1997). All lines are int16 in one .pool buffer; the
 * signals are Q15 as the output stage leaves them. Integers only.
 * (RAIN 57) the reverb's rate: rv_div below (full with two cores, half with one). */
/* (RAIN 57) the reverb at the full rate when the second core runs (its time is there), at half the rate on one core
 * (RAIN 7's saving). Its lines are sized for the full rate and wrap by a test (not powers of two: 77 KB, was 54 at
 * half rate in powers of two); the half rate uses half of each. rv_div follows the cores per block (a change clears) */
#define RVR(x) ((uint32_t)((x) * 44100u / 29761u))   /* the paper's 29761 Hz lengths at our full rate */
#define DLY_MAX 32768u                          /* (the ping-pong's old halves; RAIN 56: the lines are longer now) */
/* (RAIN 56) the delays' lines are no longer powers of two (a read wraps by a test), from the RAM rain54 freed.
 * (RAIN 57) DELAY 1 1.05 s (rain56: 1.2), DELAY 2 743 ms again: room for the reverb's full rate, the spring and the
 * second core's voices */
#define DL1_N 46300u
#define DL2_N 32768u
#define CHO_N 1024u
#define REV_PRE_N 5216u                         /* up to 118 ms of pre-delay at the full rate */
enum { T_IN1, T_IN2, T_IN3, T_IN4, T_AP1, T_D1, T_AP2, T_D2, T_AP3, T_D3, T_AP4, T_D4,
       T_L266, T_L2974, T_L1913, T_L1996, T_L1990, T_L187, T_L1066, T_L353, T_L3627, T_L1228, T_L2673, T_L2111, T_L335, T_L121, NRT };
static const uint16_t RV_RAW[NRT] = {142, 107, 379, 277, 672, 4453, 1800, 3720, 908, 4217, 2656, 3163,
                                     266, 2974, 1913, 1996, 1990, 187, 1066, 353, 3627, 1228, 2673, 2111, 335, 121};
#define REV_N (REV_PRE_N + RVR(142) + RVR(107) + RVR(379) + RVR(277) + RVR(672) + 16u + RVR(4453) + RVR(1800) + RVR(3720) + \
               RVR(908) + 16u + RVR(4217) + RVR(2656) + RVR(3163))
#define P2(x) ((x) <= 64u ? 64u : (x) <= 128u ? 128u : (x) <= 256u ? 256u : (x) <= 512u ? 512u : (x) <= 1024u ? 1024u : \
               (x) <= 2048u ? 2048u : (x) <= 4096u ? 4096u : (x) <= 8192u ? 8192u : (x) <= 16384u ? 16384u : 32768u)
#define FX_MEM_N (P2(CHO_N) + DL1_N + DL2_N + REV_N)

typedef struct { int16_t *b; uint32_t len, w, n; int32_t e; } line_t;   /* w: where the next sample goes; len a power of two
                                                 * (the buffer), n the length asked for (an allpass's delay); e (RAIN 78):
                                                 * what the last write rounded away, Q8 (dline_write8) */
static int16_t fx_mem[FX_MEM_N] __attribute__((section(".pool")));
static uint32_t fx_used;

static inline int32_t sat16(int32_t v) { return (uint32_t)(v + 32767) <= 65534u ? v : v < 0 ? -32767 : 32767; }   /* (one test in range) */
/* (RAIN 6) a soft knee instead of the hard rail: linear to +-24576 (-2.5 dB), above it rounds off by tanh towards
 * +-32767, as a tape echo saturates (the delays' feedback and the effects' sum no longer scratch when they run hot) */
static inline __attribute__((always_inline)) int32_t soft16(int32_t v)
{
    int32_t a = v < 0 ? -v : v, y;
    if (a <= 24576) return v;
    y = 24576 + softclip((a - 24576) * 4) / 4;
    return v < 0 ? -y : y;
}
static void line_init(line_t *l, uint32_t len) { l->b = fx_mem + fx_used; l->n = len; l->len = P2(len); l->w = 0; fx_used += l->len; }
/* (RAIN 56) a line of any length (the delays'): len = n, the index wraps by a test */
static void dline_init(line_t *l, uint32_t len) { l->b = fx_mem + fx_used; l->n = l->len = len; l->w = 0; fx_used += len; }
static inline __attribute__((always_inline)) int32_t dline_read(const line_t *l, uint32_t back)   /* 1 <= back <= len */
{
    int32_t i = (int32_t)l->w - (int32_t)back;
    return l->b[i < 0 ? i + (int32_t)l->len : i];
}
static inline __attribute__((always_inline)) void dline_write(line_t *l, int32_t v)
{
    l->b[l->w] = (int16_t)sat16(v);
    if (++l->w >= l->len) l->w = 0;
}
/* (RAIN 78) a write of a value with 8 bits below the sample's (Q8): rounded to the line's 16 bits, what was rounded away
 * goes into the next write (error feedback: the rounding's noise pushed up to the top octave, where the loops' damping
 * takes it). The feedback loops' tails fade smoothly instead of graining and freezing a few steps above silence */
static inline __attribute__((always_inline)) void dline_write8(line_t *l, int32_t v8)
{
    int32_t t = v8 + l->e, q = sat16((t + 128) >> 8);
    l->e = clampi(t - (q << 8), -255, 255);
    l->b[l->w] = (int16_t)q;
    if (++l->w >= l->len) l->w = 0;
}
static inline __attribute__((always_inline)) int32_t line_read(const line_t *l, uint32_t back)   /* 1 <= back <= len */
{
    return l->b[(l->w - back) & (l->len - 1u)];
}
static inline __attribute__((always_inline)) void line_write(line_t *l, int32_t v)
{
    l->b[l->w] = (int16_t)sat16(v);
    l->w = (l->w + 1u) & (l->len - 1u);
}
/* Dattorro's allpass: the line holds the inner node, the output is tapped from it. g Q15, signed */
static inline __attribute__((always_inline)) int32_t ap_step(line_t *l, int32_t in, int32_t g)
{
    int32_t d = dline_read(l, l->n), v = in - ((d * g) >> 15);
    dline_write(l, v);
    return d + ((v * g) >> 15);
}
/* the same with the delay swaying by e (Q8 samples, |e| <= 8 << 8) around base; the line is base + 16 long */
static inline __attribute__((always_inline)) int32_t ap_mod(line_t *l, int32_t in, int32_t g, uint32_t base, int32_t e)
{
    uint32_t back = (uint32_t)((int32_t)base + (e >> 8));
    int32_t f = e & 255, a = dline_read(l, back), b = dline_read(l, back + 1u), d = a + (((b - a) * f) >> 8), v;
    v = in - ((d * g) >> 15);
    dline_write(l, v);
    return d + ((v * g) >> 15);
}
/* (RAIN 78) the same in Q8 (in and out): the plate's tank keeps its fractions */
static inline __attribute__((always_inline)) int32_t ap_step8(line_t *l, int32_t in8, int32_t g)
{
    int32_t d = dline_read(l, l->n), v8 = in8 - ((d * g) >> 7);
    dline_write8(l, v8);
    return (d << 8) + (int32_t)(((int64_t)v8 * g) >> 15);
}
static inline __attribute__((always_inline)) int32_t ap_mod8(line_t *l, int32_t in8, int32_t g, uint32_t base, int32_t e)
{
    uint32_t back = (uint32_t)((int32_t)base + (e >> 8));
    int32_t f = e & 255, a = dline_read(l, back), b = dline_read(l, back + 1u), d8 = (a << 8) + (b - a) * f, v8;
    v8 = in8 - (int32_t)(((int64_t)d8 * g) >> 15);
    dline_write8(l, v8);
    return d8 + (int32_t)(((int64_t)v8 * g) >> 15);
}
static inline int32_t tri_q(uint32_t ph)        /* a triangle -2048..2047 (so Q8 = +-8 samples) */
{
    int32_t t = (int32_t)(ph >> 19);            /* 0..8191 */
    return t < 4096 ? t - 2048 : 6143 - t;
}

/* ---- the state */
static line_t cho, dl, dr, rv_pre, rv_in[4], rv_ap1, rv_d1, rv_ap2, rv_d2, rv_ap3, rv_d3, rv_ap4, rv_d4;
static uint32_t cho_ph, cho_inc, rv_ph1, rv_ph2;
static int32_t cho_depth_k, cho_mix, rev_mix, rev_decay, rev_damp_k;
static int32_t rv_lp_in, rv_lpl, rv_lpr, rv_yl, rv_yr;   /* (RAIN 78: the three one-poles Q8) */
static int32_t rv_hold;
static uint32_t rev_pre_n = 1, rev_active;
static uint32_t rv_div = 2, rvt[NRT];          /* (RAIN 57) the reverb's rate divider now, its lengths and taps at it */
/* (RAIN 58) the SPRING type, instead of the plate (in the plate's lines: no memory of its own but the allpasses'):
 * two springs (L, R, 34 / 39 ms a round trip), each a loop of a delay, a cascade of SP_M stretched first-order
 * allpasses (z^-1 -> z^-SP_K: the chirp, the "boing", more with every round trip; Valimaki, Parker, Abel 2010) and a
 * low-pass at fs / 2K above which a spring passes nothing. SIZE = the decay, DAMP = the tone, PRE-DLY, MIX as the plate's */
#define SP_M 24u
#define SP_K 5u
#define SP_NL 1490u
#define SP_NR 1709u
static volatile uint32_t ctl_rv_spring;         /* (main loop writes) the type: 0 PLATE, 1 SPRING, 2 REVERSE (RAIN 63) */
static uint32_t rv_spring, sp_j;
static int32_t sp_st[2][SP_M * SP_K] __attribute__((section(".pool")));   /* (RAIN 76: out of the 64 KB) */
/* (RAIN 63) the REVERSE type (as the hardware halls do it live: the future cannot be had): the send, diffused by four
 * allpasses, into a window of up to 0.72 s chained through the plate's eight long lines; 32 taps across it whose
 * levels rise with their delay, so the sound swells after the note and stops dead at the window's end (SIZE: 0.1 ..
 * 0.72 s). Taps even left, odd right, each a little off the grid (no comb). DAMP the tone, PRE-DLY, MIX as the others */
#define RR_T 32u
static line_t *const RR_SEG[8] = {&rv_d1, &rv_d2, &rv_d3, &rv_d4, &rv_ap2, &rv_ap4, &rv_ap1, &rv_ap3};
static uint8_t rr_seg[RR_T];
static uint16_t rr_back[RR_T];
static int32_t rr_g[RR_T], rr_lp[2], rr_out = 32767;
static const int8_t RR_JIT[RR_T] = {3, -7, 5, -2, 8, -5, 1, -8, 6, -3, 7, -6, 2, -4, 9, -1, -5, 4, -9, 6, -2, 7, -7, 3, 5, -6, 8, -3, -8, 2, 4, -4};
static void rr_taps(uint32_t size)              /* (fx_block) the taps for a window of SIZE */
{
    uint32_t tot = 0, i, j, w;
    for (i = 0; i < 8u; i++) tot += RR_SEG[i]->len;
    w = 4410u + size * (tot - 4410u - 64u) / 127u;
    rr_out = 16384 + (int32_t)(size * 16383u / 127u);   /* (a short window packs its taps: half as loud) */
    for (j = 0; j < RR_T; j++) {
        int32_t d = (int32_t)(w * (j + 1u) / RR_T) + RR_JIT[j] * (int32_t)(w / 1024u + 1u), r;
        uint32_t k = 0;
        if (d < 1) d = 1;
        if ((uint32_t)d > tot) d = (int32_t)tot;
        r = d;
        while (k < 7u && (uint32_t)r > RR_SEG[k]->len) { r -= (int32_t)RR_SEG[k]->len; k++; }
        rr_seg[j] = (uint8_t)k; rr_back[j] = (uint16_t)r;
        rr_g[j] = (int32_t)((j + 1u) * (j + 1u) * 8192u / (RR_T * RR_T));   /* (rising: the square of the time, 1/4 at the end) */
    }
}
static int32_t sp_hp, sp_l1[2], sp_l2[2], sp_h[2], sp_g = 20000, sp_k = 12000;
static int32_t rv_bw = 24000;
static void rv_rate(uint32_t div)               /* (RAIN 57) the lengths for a rate; the lines from silence */
{
    uint32_t i;
    line_t *ls[] = {&rv_pre, &rv_in[0], &rv_in[1], &rv_in[2], &rv_in[3], &rv_ap1, &rv_d1, &rv_ap2, &rv_d2, &rv_ap3, &rv_d3, &rv_ap4, &rv_d4};
    rv_div = div;
    for (i = 0; i < NRT; i++) rvt[i] = (uint32_t)RV_RAW[i] * 44100u / 29761u / div;
    rv_in[0].n = rvt[T_IN1]; rv_in[1].n = rvt[T_IN2]; rv_in[2].n = rvt[T_IN3]; rv_in[3].n = rvt[T_IN4];
    rv_ap2.n = rvt[T_AP2]; rv_ap4.n = rvt[T_AP4];
    rv_bw = div == 2u ? 24000 : 16700;          /* the input's one-pole: ~5 kHz either way */
    for (i = 0; i < sizeof ls / sizeof ls[0]; i++) {
        uint32_t k;
        for (k = 0; k < ls[i]->len; k++) ls[i]->b[k] = 0;
        ls[i]->w = 0;
    }
    rv_lp_in = rv_lpl = rv_lpr = rv_yl = rv_yr = 0;
    for (i = 0; i < SP_M * SP_K; i++) sp_st[0][i] = sp_st[1][i] = 0;   /* (RAIN 58) */
    sp_j = 0; sp_hp = sp_l1[0] = sp_l1[1] = sp_l2[0] = sp_l2[1] = sp_h[0] = sp_h[1] = 0;
    rr_lp[0] = rr_lp[1] = 0;                    /* (RAIN 63) */
}
/* (RAIN) the delay's RATE: the lines run at the full rate (0: 743 ms a side) or at 1/2, 1/4, 1/8 of it (1.5, 3, 6 s a
 * side in the same memory, the repeats darker each step). 2^sh samples are averaged into an entry; the output glides
 * between two entries. Main loop writes ctl_dly_sh, the ISR takes it (the lines cleared: no old echoes at the new speed) */
static volatile uint32_t ctl_dly_sh;
static volatile uint32_t ctl_dly_ms;            /* (RAIN 2) 0: the note value of the tempo; else the time in ms */
/* (RAIN 3) two mono delays instead of the ping-pong, each on one of its lines (so each keeps the full time): DELAY 1 the
 * patch's numbers as before, DELAY 2 the settings' (ctl_d2_*), fed by its own sends; both returns in the middle */
typedef struct {
    line_t *ln;
    uint32_t time, cur;                         /* Q16 entries (cur slews like a tape; RAIN 66: unsigned, the lines are longer
                                                 * than 32768 since rain56: a slew across 743 ms wrapped the long way round) */
    int32_t lp, fb, tk, mix;                    /* tk the tone's one-pole */
    uint32_t sh, n, active;                     /* the rate in use; samples into the current entry */
    int32_t acc, y0, y1;
    uint32_t pp;                                /* (RAIN 66) the MODE: 0 MONO, 1 PINGPONG (on its line's two halves, hl hr),
                                                 * 2 TAPE (wow, flutter, saturation), 3 REVERSE (two heads read the last
                                                 * stretch backwards, crossfaded). Was: D1 ping-pong, D2 reverse */
    line_t hl, hr;                              /* (RAIN 66) the halves, for the ping-pong */
    uint32_t wph, fph;                          /* (RAIN 66) TAPE: wow and flutter */
    int32_t rk, inv;                            /* (RAIN 13) reverse: the heads' place in the stretch, 2^30 / its length */
    int32_t lpr, y0r, y1r;
} dly_t;
static dly_t dly1 = {&dl}, dly2 = {&dr};
static volatile uint32_t ctl_dly_pp;            /* (RAIN 66) DELAY 1's MODE (0..3) */
static volatile int32_t ctl_dtime_mod;          /* (RAIN 69) the MATRIX on DELAY 1's TIME, Q15 (+-100 % = x0 .. x2; the engine) */
static uint32_t fx_lat;                         /* (RAIN 17) frames the effects run behind (the second core: one block)
                                                 * taken off the delays' times and the chorus' base, so they sound as before */
static uint32_t fx_has_d1 = 1, fx_has_d2 = 1;   /* (RAIN 5) a track sends into it (the engine sets them per block) */
static volatile uint32_t ctl_d2_rev;            /* (RAIN 13) DELAY 2 reverse; (RAIN 66) its MODE (0..3) */
static volatile uint32_t ctl_d2_div = 3, ctl_d2_fb = 60, ctl_d2_tone = 90, ctl_d2_mix, ctl_d2_sh, ctl_d2_ms;   /* (mix 0 until the
                                                 * settings: the sound starts before fx_init, so must every delay) */
static uint32_t fx_ready;                       /* (RAIN 5) fx_init done: the lines exist (rain4 crashed at boot without it) */
static uint32_t fx_odd;

static void fx_init(void)
{
    line_init(&cho, CHO_N);
    dline_init(&dl, DL1_N);
    dline_init(&dr, DL2_N);
    dline_init(&rv_pre, REV_PRE_N);              /* (RAIN 57) sized for the full rate */
    dline_init(&rv_in[0], RVR(142)); dline_init(&rv_in[1], RVR(107)); dline_init(&rv_in[2], RVR(379)); dline_init(&rv_in[3], RVR(277));
    dline_init(&rv_ap1, RVR(672) + 16u); dline_init(&rv_d1, RVR(4453)); dline_init(&rv_ap2, RVR(1800)); dline_init(&rv_d2, RVR(3720));
    dline_init(&rv_ap3, RVR(908) + 16u); dline_init(&rv_d3, RVR(4217)); dline_init(&rv_ap4, RVR(2656)); dline_init(&rv_d4, RVR(3163));
    rv_rate(fx_lat ? 1u : 2u);
    dly1.cur = dly1.time = dly2.cur = dly2.time = 11025 << 16;
    {   dly_t *ds[2] = {&dly1, &dly2}; uint32_t j;   /* (RAIN 66) each delay its halves, for the ping-pong */
        for (j = 0; j < 2u; j++) {
            line_t *l = ds[j]->ln;
            ds[j]->hl.b = l->b; ds[j]->hl.len = ds[j]->hl.n = l->len / 2u; ds[j]->hl.w = 0;
            ds[j]->hr.b = l->b + l->len / 2u; ds[j]->hr.len = ds[j]->hr.n = l->len / 2u; ds[j]->hr.w = 0;
        } }
    fx_ready = 1;
}

/* (RAIN 11) a return's level (Q8) from MIX 0..127: as before up to 64 (0.35 of the dry), then rising faster to twice
 * the old top at 127 (1.4 of the dry; the delays' mono return -3 dB under it). The soft knee after the effects keeps it */
static inline int32_t wet_q8(int32_t v)
{
    int32_t d = v > 64 ? v - 64 : 0;
    return ((v * 180) >> 7) + ((d * d * 46) >> 10);
}

static void dly_setup(dly_t *d, uint32_t div, int32_t fbv, int32_t tv, int32_t mv, uint32_t sh, uint32_t ms, uint32_t quarter, uint32_t pp, uint32_t fed)
{
    uint32_t samples, mx = (pp == 1u || pp == 3u ? d->ln->len / 2u : d->ln->len) - 4u;   /* (RAIN 66) ping-pong, reverse: half */
    if (!fx_ready) { d->active = 0; return; }   /* (RAIN 5) no line yet */
    d->mix = wet_q8(mv);                        /* (RAIN 11) wet up to 1.4 of the dry (Q8), was 0.7 */
    d->fb = fbv * 250;                          /* up to 0.97 */
    d->tk = clampi(((tv * tv) >> 6) + 8, 8, 256);
    if ((sh & 7u) != d->sh || pp != d->pp) {    /* (RAIN) a new RATE (or ping-pong / mono): from silence */
        uint32_t i;
        d->sh = sh & 7u; d->pp = pp;
        for (i = 0; i < d->ln->len; i++) d->ln->b[i] = 0;
        d->hl.w = d->hr.w = 0;
        d->n = 0; d->acc = d->lp = d->y0 = d->y1 = d->lpr = d->y0r = d->y1r = 0; d->rk = 0;
        d->cur = 0;                             /* (below: straight to the time, the line is empty: no tape slew) */
    }
    samples = ms ? (ms * (FS / 100u) / 10u) >> d->sh   /* (RAIN 2) a time of its own */
                 : (quarter * DDIV_NUM[div % NDDIV] / DDIV_DEN[div % NDDIV]) >> d->sh;   /* in the line's entries */
    if (d == &dly1 && ctl_dtime_mod)            /* (RAIN 69) the MATRIX on DELAY 1's TIME: x0 .. x2 (the glide makes it a tape's) */
        samples = (uint32_t)(((uint64_t)samples * (uint32_t)(32768 + clampi(ctl_dtime_mod, -32000, 32767))) >> 15);
    if (fx_lat && samples > (fx_lat >> d->sh) + 64u) samples -= fx_lat >> d->sh;   /* (RAIN 17) */
    if (samples > mx) samples = mx;
    if (samples < 64u) samples = 64u;
    d->time = samples << 16;
    d->inv = (int32_t)((1u << 30) / samples);   /* (RAIN 13) for the reverse's crossfade */
    if (!d->cur) d->cur = d->time;
    if (d->mix && fed) d->active = 12u * FS; else if (d->active > HALF_FRAMES) d->active -= HALF_FRAMES; else d->active = 0;
}

/* (RAIN 65) the PHASER, in place of the chorus (on its send, its RATE DEPTH MIX): a chain of first-order allpasses
 * swept together by a triangle, added to the dry so their phase makes notches. TYPE 90: four stages (two notches),
 * as the small orange pedal of the 70s (the "Stranglehold" bass), a gentle sweep ~200 Hz .. 2 kHz, a touch of
 * feedback; MOOG 12: twelve stages (six notches), lower and wider, FEEDBACK up to its resonance. Right sweeps a
 * quarter turn behind left (width). It runs on core 0 in its own block: no lag, or the notches would be a comb */
#define PHA_ST 12u
static volatile uint32_t ctl_pha_type, ctl_pha_fb;   /* (main loop) 0 90, 1 MOOG 12; feedback 0..127 */
static uint32_t pha_ph;
static int32_t pha_x[2][PHA_ST], pha_y[2][PHA_ST], pha_last[2];
static int32_t pha_coef(int32_t semi8)          /* the allpass' a (Q15) at a pitch, Q8 semitones */
{
    int32_t i, g;
    semi8 = clampi(semi8, 0, 135 << 8);
    i = semi8 >> 8;
    g = SVF_G[i] + (((SVF_G[i + 1] - SVF_G[i]) * (semi8 & 255)) >> 8);   /* Q12 tan(pi f / fs) */
    return (int32_t)((((int64_t)(g - 4096)) << 15) / (g + 4096));
}
static void pha_process(int32_t *out, const int32_t *in, uint32_t n, const patch_t *p)
{
    uint32_t i, s, c, d = p->v[P_CHO_RATE], ns = ctl_pha_type ? PHA_ST : 4u;
    int32_t mix = p->v[P_CHO_MIX], dep = p->v[P_CHO_DEPTH], base = ctl_pha_type ? 50 << 8 : 55 << 8;
    int32_t fb = ctl_pha_type ? (int32_t)ctl_pha_fb * 220 : (int32_t)ctl_pha_fb * 110 + 3000;   /* Q15 */
    uint32_t inc = (uint32_t)(5 + ((d * d * 800) >> 14)) * 974u;   /* 0.05 .. 8 Hz */
    int32_t span = (ctl_pha_type ? 60 : 40) * dep * 2;   /* Q8 semitones over the sweep: 90 up to ~3.3 octaves, MOOG ~5 */
    if (!mix) { if (pha_last[0] | pha_last[1]) { memset(pha_x, 0, sizeof pha_x); memset(pha_y, 0, sizeof pha_y); pha_last[0] = pha_last[1] = 0; } return; }
    for (i = 0; i < n; i += CTL) {
        int32_t a[2];
        uint32_t e = i + CTL > n ? n : i + CTL, k;
        for (c = 0; c < 2u; c++) {
            uint32_t ph = pha_ph + (c ? 0x40000000u : 0u);
            int32_t tri = (int32_t)(ph >> 16); tri = tri < 32768 ? tri : 65535 - tri;   /* 0 .. 32767 */
            a[c] = pha_coef(base + (int32_t)(((int64_t)tri * span) >> 15));
        }
        pha_ph += inc * (e - i);
        for (k = i; k < e; k++)
            for (c = 0; c < 2u; c++) {
                int32_t x = in[k] + (int32_t)(((int64_t)pha_last[c] * fb) >> 15), y = 0;
                for (s = 0; s < ns; s++) {      /* y = a x + x1 - a y1 */
                    y = (int32_t)(((int64_t)a[c] * (x - pha_y[c][s])) >> 15) + pha_x[c][s];
                    pha_x[c][s] = x; pha_y[c][s] = y;
                    x = y;
                }
                pha_last[c] = clampi(y, -65536, 65535);
                out[2u * k + c] += (y * mix) >> 7;
            }
    }
}

/* the patch's numbers, once per ISR call. quarter: frames per quarter note (the arp's clock) */
static void fx_block(const patch_t *p, uint32_t quarter)
{
    int32_t d;
    uint32_t div = p->v[P_DLY_TIME] % NDDIV;
    d = p->v[P_CHO_RATE]; cho_inc = (uint32_t)(10 + ((d * d * 590) >> 14)) * 974u;   /* 0.1 .. 5.9 Hz */
    cho_depth_k = p->v[P_CHO_DEPTH] * 67;       /* x the triangle's +-2048 = Q16 samples: up to +-6 ms */
    cho_mix = 0;                                /* (RAIN 65) no chorus: its send and its three knobs are the phaser's (pha_process) */
    rev_mix = wet_q8(p->v[P_REV_MIX]);          /* (RAIN 11) up to 1.4 of the dry, was 0.7 */
    d = p->v[P_REV_SIZE]; rev_decay = 12000 + ((d * d * 19500) >> 14);   /* 0.37 .. 0.96: the top is a near-freeze */
    d = p->v[P_REV_DAMP]; rev_damp_k = 32768 - d * d * 2;   /* the one-pole's k at the half rate */
    if (fx_ready && ((fx_lat ? 1u : 2u) != rv_div || ctl_rv_spring != rv_spring)) {   /* (RAIN 57) the cores changed;
                                                 * (RAIN 58) or the type: from silence */
        rv_spring = ctl_rv_spring;
        rv_rate(fx_lat ? 1u : 2u);
    }
    if (rv_spring == 2u) rr_taps(p->v[P_REV_SIZE]);   /* (RAIN 63) */
    d = p->v[P_REV_SIZE]; sp_g = 22938 + ((d * 9339) >> 7);   /* (RAIN 58) the spring: 0.70 .. 0.985 a round trip */
    d = p->v[P_REV_DAMP]; sp_k = 15270 - d * 60;               /* ~4.4 .. 1.4 kHz, twice */
    if (rv_div == 1u) {                        /* the same corner at the full rate: k' = 1 - sqrt(1 - k) */
        uint32_t x = (uint32_t)(32768 - rev_damp_k) << 15, r = 0, bit = 1u << 15;
        for (; bit; bit >>= 1)
            if ((r + bit) * (r + bit) <= x) r += bit;
        rev_damp_k = 32768 - (int32_t)r;
    }
    rev_pre_n = 1u + (uint32_t)p->v[P_REV_PRE] * (rv_spring ? 41u : 41u / rv_div);   /* (RAIN 58: the spring at the full rate) */
    dly_setup(&dly1, div, p->v[P_DLY_FB], p->v[P_DLY_TONE], p->v[P_DLY_MIX], ctl_dly_sh, ctl_dly_ms, quarter, ctl_dly_pp & 3u, fx_has_d1);
    dly_setup(&dly2, ctl_d2_div, (int32_t)ctl_d2_fb, (int32_t)ctl_d2_tone, (int32_t)ctl_d2_mix, ctl_d2_sh, ctl_d2_ms, quarter, ctl_d2_rev & 3u, fx_has_d2);
    if (rev_mix) rev_active = 24u * FS; else if (rev_active > HALF_FRAMES) rev_active -= HALF_FRAMES; else rev_active = 0;
}

static inline __attribute__((always_inline)) int32_t line_read_q16(const line_t *l, int32_t back_q16)
{
    uint32_t b = (uint32_t)back_q16 >> 16;
    int32_t f = (back_q16 >> 8) & 255, a = line_read(l, b), c = line_read(l, b + 1u);
    return a + (((c - a) * f) >> 8);
}
static inline __attribute__((always_inline)) int32_t dline_read_q16(const line_t *l, int32_t back_q16)   /* (RAIN 56) */
{
    uint32_t b = (uint32_t)back_q16 >> 16;
    int32_t f = (back_q16 >> 8) & 255, a = dline_read(l, b), c = dline_read(l, b + 1u);
    return a + (((c - a) * f) >> 8);
}
/* 4-point Hermite for a tap that is always moving (no treble loss between the samples; RAIN 13: the chorus reads
 * linearly now, half the reads, for CPU time) */
static inline __attribute__((always_inline)) int32_t line_read_q16_h(const line_t *l, int32_t back_q16)
{
    uint32_t b = (uint32_t)back_q16 >> 16;
    int32_t f = (back_q16 >> 8) & 255, p0 = line_read(l, b - 1u), p1 = line_read(l, b), p2 = line_read(l, b + 1u), p3 = line_read(l, b + 2u);
    int32_t c1 = (p2 - p0) >> 1, c2 = p0 - ((5 * p1) >> 1) + 2 * p2 - (p3 >> 1), c3 = ((p3 - p0) >> 1) + ((3 * (p1 - p2)) >> 1);
    return p1 + ((f * (c1 + ((f * (c2 + ((f * c3) >> 8))) >> 8))) >> 8);
}

/* (RAIN 58) one spring sample: in the send (pre-delayed, high-passed), out L and R */
static inline void spring_tick(int32_t in, int32_t *ol, int32_t *or_)
{
    uint32_t s, m, j = sp_j;
    int32_t x, y[2];
    dline_write(&rv_pre, in);
    x = dline_read(&rv_pre, rev_pre_n);
    sp_hp += ((x << 8) - sp_hp) >> 6;           /* ~110 Hz: a spring has no bass (Q8 state: no DC left behind) */
    x -= sp_hp >> 8;
    for (s = 0; s < 2u; s++) {
        line_t *dl_ = s ? &rv_d3 : &rv_d1;
        int32_t *st = sp_st[s] + j, a = s ? 23593 : 22938, v;   /* (0.72, 0.70: the two springs a little apart; the
                                                 * highs near 4.4 kHz ~12 ms behind the mids each trip) */
        y[s] = dline_read(dl_, s ? SP_NR : SP_NL);
        v = x + ((y[s] * sp_g + 16384) >> 15);
        for (m = 0; m < SP_M; m++, st += SP_K) {   /* the stretched allpasses: w = v - a w[n-K], out a w + w[n-K] */
            int32_t wk = *st, wn = v - ((a * wk + 16384) >> 15);   /* (rounded: no DC creeps round the loop) */
            v = ((a * wn + 16384) >> 15) + wk;
            *st = wn;
        }
        sp_l1[s] += ((v - sp_l1[s]) * sp_k + 16384) >> 15;   /* the tone in the loop: one pole (each trip darker) */
        sp_h[s] += ((sp_l1[s] << 8) - sp_h[s]) >> 6;   /* ~110 Hz high-pass in the loop, Q8: a spring keeps no bass, no DC */
        dline_write(dl_, soft16(sp_l1[s] - (sp_h[s] >> 8)));
        sp_l2[s] += ((y[s] - sp_l2[s]) * sp_k + 16384) >> 15;   /* and one at the pickup */
        y[s] = sp_l2[s];
    }
    sp_j = j + 1u >= SP_K ? 0u : j + 1u;
    *ol = (y[0] * 3 + (y[1] >> 1)) >> 1;        /* (a little of the other: one tank, two pickups; x1.5: as loud as the plate) */
    *or_ = (y[1] * 3 + (y[0] >> 1)) >> 1;
}

/* (RAIN 63) one REVERSE sample */
static inline int32_t rr_ap(line_t *l, int32_t x)   /* an allpass, g 0.6, of the whole line */
{
    int32_t t = dline_read(l, l->len), u = x + ((t * 19661) >> 15);
    dline_write(l, u);
    return t - ((u * 19661) >> 15);
}
static inline void reverse_tick(int32_t in, int32_t *ol, int32_t *or_)
{
    uint32_t i;
    int32_t x, s[2] = {0, 0};
    dline_write(&rv_pre, in);
    x = dline_read(&rv_pre, rev_pre_n);
    x = rr_ap(&rv_in[0], rr_ap(&rv_in[1], rr_ap(&rv_in[2], rr_ap(&rv_in[3], x))));
    for (i = 0; i < RR_T; i++) s[i & 1u] += (dline_read(RR_SEG[rr_seg[i]], rr_back[i]) * rr_g[i]) >> 13;
    for (i = 0; i < 8u; i++) {                  /* the window: each line hands its oldest on to the next */
        int32_t o = dline_read(RR_SEG[i], RR_SEG[i]->len);
        dline_write(RR_SEG[i], x);
        x = o;
    }
    rr_lp[0] += ((s[0] - rr_lp[0]) * sp_k + 16384) >> 15;   /* DAMP (the spring's two-pole tone, once) */
    rr_lp[1] += ((s[1] - rr_lp[1]) * sp_k + 16384) >> 15;
    *ol = (rr_lp[0] * rr_out) >> 15;
    *or_ = (rr_lp[1] * rr_out) >> 15;
}

/* one reverb sample at the half rate: in -> pre-delay -> bandwidth -> 4 diffusers -> the two tank halves */
static inline void rev_tick(int32_t in)
{
    int32_t x, a, b, e1 = tri_q(rv_ph1), e2 = tri_q(rv_ph2), dec = rev_decay, dk = rev_damp_k;
    rv_ph1 += 97391u * rv_div;                 /* ~1.0 Hz and ~0.7 Hz: the tank's sway against metallic rings */
    rv_ph2 += 68174u * rv_div;
    dline_write(&rv_pre, in);
    x = dline_read(&rv_pre, rev_pre_n);
    /* (RAIN 78) Q8 from here into the tank: the states and the lines' writes keep their fractions (dline_write8) */
    rv_lp_in += (int32_t)(((int64_t)((x << 8) - rv_lp_in) * rv_bw) >> 15);
    x = ap_step8(&rv_in[0], rv_lp_in, 24576);
    x = ap_step8(&rv_in[1], x, 24576);
    x = ap_step8(&rv_in[2], x, 20480);
    x = ap_step8(&rv_in[3], x, 20480);
    /* left half, fed by the right's end */
    a = x + ((dline_read(&rv_d4, rvt[T_D4]) * dec) >> 7);
    a = ap_mod8(&rv_ap1, a, -22938, rvt[T_AP1], e1);
    dline_write8(&rv_d1, a);
    b = dline_read(&rv_d1, rvt[T_D1]);
    rv_lpl += (int32_t)(((int64_t)((b << 8) - rv_lpl) * dk) >> 15);
    b = ap_step8(&rv_ap2, (int32_t)(((int64_t)rv_lpl * dec) >> 15), 16384);
    dline_write8(&rv_d2, b);
    /* right half, fed by the left's end */
    a = x + ((dline_read(&rv_d2, rvt[T_D2]) * dec) >> 7);
    a = ap_mod8(&rv_ap3, a, -22938, rvt[T_AP3], e2);
    dline_write8(&rv_d3, a);
    b = dline_read(&rv_d3, rvt[T_D3]);
    rv_lpr += (int32_t)(((int64_t)((b << 8) - rv_lpr) * dk) >> 15);
    b = ap_step8(&rv_ap4, (int32_t)(((int64_t)rv_lpr * dec) >> 15), 16384);
    dline_write8(&rv_d4, b);
    /* the output taps (the paper's), x 0.6 */
    a = dline_read(&rv_d3, rvt[T_L266]) + dline_read(&rv_d3, rvt[T_L2974]) - dline_read(&rv_ap4, rvt[T_L1913]) + dline_read(&rv_d4, rvt[T_L1996])
      - dline_read(&rv_d1, rvt[T_L1990]) - dline_read(&rv_ap2, rvt[T_L187]) - dline_read(&rv_d2, rvt[T_L1066]);
    b = dline_read(&rv_d1, rvt[T_L353]) + dline_read(&rv_d1, rvt[T_L3627]) - dline_read(&rv_ap2, rvt[T_L1228]) + dline_read(&rv_d2, rvt[T_L2673])
      - dline_read(&rv_d3, rvt[T_L2111]) - dline_read(&rv_ap4, rvt[T_L335]) - dline_read(&rv_d4, rvt[T_L121]);
    rv_yl = (a * 19661) >> 15;
    rv_yr = (b * 19661) >> 15;
}

/* the three effects side by side, each fed by its send bus; out gets their returns, MIX = the return's level.
 * DRIVE, the 4th send: the tracks' drive sends distorted, its return beside the dry sound (parallel: the dry keeps its
 * punch). Types OVERDRIVE (soft), DIST (harder, uneven), FUZZ (square), CRUSH (fewer bits, held samples); TONE a
 * low-pass after it, MIX the return. Fixed point (VIBE's is float): tanh by the softclip table */
enum { DV_OVERDRIVE, DV_DIST, DV_FUZZ, DV_CRUSH, NDV };
static volatile uint8_t ctl_dv_type, ctl_dv_amt = 60, ctl_dv_tone = 90, ctl_dv_mix = 127;
static int32_t dv_lp, dv_hold;                  /* Q15 */
static uint32_t dv_n;
static void drive_process(int32_t *out, const int32_t *vs, uint32_t n)
{
    uint32_t i, ty = ctl_dv_type % NDV, amt = ctl_dv_amt;
    int32_t pre = 256 + (int32_t)(24u * 256u * amt / 127u);   /* Q8: 1 .. 25 */
    int32_t k = 1311 + (int32_t)(31457u * ctl_dv_tone * ctl_dv_tone / 16129u);   /* Q15: 0.04 .. 1 */
    int32_t ret = (int32_t)(ctl_dv_mix * 4000u / 127u);   /* (MIX full: the return about as loud as the dry sound) */
    if (!ctl_dv_mix) return;
    for (i = 0; i < n; i++) {
        int32_t x = (vs[i] * pre) >> 9, y;      /* softclip(x) = tanh(the drive's x), Q15 */
        if (ty == DV_OVERDRIVE) y = softclip(x);
        else if (ty == DV_DIST) y = x > 0 ? softclip(x * 8 / 5) : (softclip(x * 7 / 10) * 4) / 5;
        else if (ty == DV_FUZZ) y = clampi(x * 40, -32767, 32767);   /* (20 x the drive's x, square beyond 1/20) */
        else {                                  /* CRUSH: 16 steps, a sample held for 2..12 */
            if (!dv_n--) { dv_n = 2u + amt * 10u / 127u; dv_hold = softclip(x) * 8 / 32768 * 4096; }
            y = dv_hold;
        }
        dv_lp += ((y - dv_lp) * k) >> 15;
        {
            int32_t v = (dv_lp * ret + 16384) >> 15;   /* (rounded: the one-pole's -1 it settles on stays silent) */
            out[2u * i] = sat16(out[2u * i] + v);
            out[2u * i + 1u] = sat16(out[2u * i + 1u] + v);
        }
    }
}

/* MASTER, the sum after the effects: DJ filter (one knob: below the middle low-pass, above high-pass), drive,
 * compressor, volume, and a soft limiter above -2 dB that never lets it clip. Fixed point: the compressor's gain in
 * log2 per control block (its level follower per sample), a line between blocks */
static volatile uint8_t ctl_m_vol = 100, ctl_m_dj = 64, ctl_m_drive, ctl_m_comp;   /* (main loop writes) volume (100 =
                                                 * unity), DJ filter (64 off, below LP, above HP), drive, compressor */
static volatile uint32_t ui_out_peak;           /* the output's peak, for the MASTER row's meter (the UI takes it) */
static svf_coef_t m_c;
static svf_state_t m_fl, m_fr;
static int32_t m_dj_was = 0x7FFF, m_env, m_g = 1 << 14;   /* m_env: the level follower Q23; m_g: the gain now, Q14 */

static int32_t log2_q16(uint32_t x)             /* x > 0 -> log2(x) in Q16 (+-0.01) */
{
    int32_t e = 31, f;
    if (!x) return -(32 << 16);
    while (!(x >> e)) e--;
    f = (int32_t)(e >= 16 ? x >> (e - 16) : x << (16 - e)) - 65536;   /* the mantissa - 1, Q16 */
    return (e << 16) + f + (int32_t)(((int64_t)f * (65536 - f) * 22713) >> 32);   /* log2(1+f) ~ f + 0.3466 f (1-f) */
}
static int32_t exp2_q14(int32_t l)              /* 2^(l / 65536) in Q14, l within +-14 octaves */
{
    int32_t e = l >> 16, f = l & 0xFFFF, m;
    m = 16384 + ((f * 10756) >> 16) + (int32_t)(((int64_t)f * f * 5628) >> 32);   /* 2^f ~ 1 + 0.6565 f + 0.3435 f^2 */
    return e >= 0 ? (e > 14 ? 0x7FFFFFFF : m << e) : (e < -14 ? 0 : m >> -e);
}

static void master_process(int32_t *out, uint32_t n)
{
    int32_t dj = (int32_t)ctl_m_dj - 64, mode = dj <= -2 ? 1 : dj >= 2 ? 2 : 0, ad = dj < 0 ? -dj : dj;
    uint32_t d = ctl_m_drive, cm = ctl_m_comp, i, b, pk = 0;
    int32_t pre = 256 + (int32_t)(8u * 256u * d / 127u), post = (int32_t)(4096u * (127u + d) * 256u / (127u * (uint32_t)pre));
    int32_t vol = (int32_t)(ctl_m_vol * ctl_m_vol * 4096u / 10000u);   /* Q12, 100 = unity, the square law */
    if (dj != m_dj_was) {                       /* LP 18 kHz .. 60 Hz, HP 20 Hz .. 6 kHz, Q 1.1 */
        svf_coef(&m_c, mode == 1 ? 34099 - ad * 395 : 3968 + ad * 395, 3724);
        if (!mode || (m_dj_was <= -2) != (dj <= -2)) m_fl.ic1 = m_fl.ic2 = m_fr.ic1 = m_fr.ic2 = 0;
        m_dj_was = dj;
    }
    for (b = 0; b < n; b += CTL) {
        int32_t g0 = m_g, g1 = 1 << 14;
        if (cm) {                               /* the gain at this block's end: from the level so far */
            int32_t ex = (int32_t)(65536u * 5u * cm / (127u + 5u * cm));   /* Q16: the ratio's 1 - 1/r, 0 .. 0.83 */
            int32_t thr = -(int32_t)((508u + 20u * cm) * 857u / 10u);      /* log2 Q16 of -4 .. -24 dB */
            int32_t lv = log2_q16((uint32_t)(m_env >> 8) + 1u) - (15 << 16);   /* the level, log2 of full scale */
            int32_t gl = (int32_t)(((int64_t)(-thr) * ex * 29491) >> 32);  /* make-up: (1/thr)^(0.45 ex) */
            if (lv > thr) gl -= (int32_t)(((int64_t)(lv - thr) * ex) >> 16);
            g1 = exp2_q14(gl);
        }
        m_g = g1;
        for (i = b; i < b + CTL && i < n; i++) {
            int32_t l = out[2u * i], r = out[2u * i + 1u], g = g0 + (((g1 - g0) * (int32_t)(i - b)) >> 4);
            uint32_t al, ar;
            if (mode && !(l | r) && (uint32_t)(m_fl.ic1 + 8) < 16u && (uint32_t)(m_fl.ic2 + 8) < 16u
                && (uint32_t)(m_fr.ic1 + 8) < 16u && (uint32_t)(m_fr.ic2 + 8) < 16u)
                m_fl.ic1 = m_fl.ic2 = m_fr.ic1 = m_fr.ic2 = 0;   /* (silence stays silence: no rounding hum of the states) */
            else if (mode) {                    /* (at half the level: the filter's band-pass state stays linear) */
                int32_t lp, bp, hp;
                svf_step(&m_c, &m_fl, l >> 1, &lp, &bp, &hp); l = (mode == 1 ? lp : hp) << 1;
                svf_step(&m_c, &m_fr, r >> 1, &lp, &bp, &hp); r = (mode == 1 ? lp : hp) << 1;
            }
            if (d) { l = (softclip((l * pre) >> 9) * post) >> 12; r = (softclip((r * pre) >> 9) * post) >> 12; }
            if (cm) {                           /* the level follower: 3 ms up, 150 ms down */
                int32_t p = (l < 0 ? -l : l) > (r < 0 ? -r : r) ? (l < 0 ? -l : l) : (r < 0 ? -r : r);
                int32_t e = clampi(p, 0, 65535) << 8;
                m_env += e > m_env ? (int32_t)(((int64_t)(e - m_env) * 495) >> 16) : (int32_t)(((int64_t)(e - m_env) * 10) >> 16);
                l = (int32_t)(((int64_t)l * g) >> 14); r = (int32_t)(((int64_t)r * g) >> 14);
            }
            l = (l * vol) >> 12; r = (r * vol) >> 12;
            al = (uint32_t)(l < 0 ? -l : l); ar = (uint32_t)(r < 0 ? -r : r);
            if (al > 26214u) { int32_t y = 26214 + softclip(((int32_t)al - 26214) * 5 / 2) / 5; l = l < 0 ? -y : y; }
            if (ar > 26214u) { int32_t y = 26214 + softclip(((int32_t)ar - 26214) * 5 / 2) / 5; r = r < 0 ? -y : y; }
            if (al > pk) pk = al;
            if (ar > pk) pk = ar;
            out[2u * i] = l; out[2u * i + 1u] = r;
        }
    }
    if (pk > ui_out_peak) ui_out_peak = pk;
}

/* one delay, one sample: in the send, out the return (MIX applied). At 1 / 2^sh of the rate 2^sh samples are averaged
 * into an entry, the feedback's tone one-pole steps with the line, the output glides between the last two entries */
/* (RAIN 13) the reverse: over a stretch of L entries (the delay time), head A reads back 2k+1 at step k, i.e. the
 * stretch just written, backwards; head B the same half a stretch later. Each fades in and out as a triangle, the two
 * sum to one: no click where a head jumps back. The line holds 2L (so the reverse has half the time) */
static inline __attribute__((always_inline)) int32_t rev_read(dly_t *d)
{
    int32_t L = (int32_t)(d->time >> 16), k = d->rk, kb, ta, tb, ra, rb;
    if (k >= L) k = 0;
    kb = k + (L >> 1);
    if (kb >= L) kb -= L;
    ra = dline_read(d->ln, 2u * (uint32_t)k + 1u);
    rb = dline_read(d->ln, 2u * (uint32_t)kb + 1u);
    ta = (int32_t)(((int64_t)k * d->inv) >> 15); ta = 32767 - clampi(2 * ta - 32767 < 0 ? 32767 - 2 * ta : 2 * ta - 32767, 0, 32767);
    tb = (int32_t)(((int64_t)kb * d->inv) >> 15); tb = 32767 - clampi(2 * tb - 32767 < 0 ? 32767 - 2 * tb : 2 * tb - 32767, 0, 32767);
    d->rk = k + 1;
    return ((ra * ta) >> 15) + ((rb * tb) >> 15);
}

/* (RAIN 69) the time changes as on a band echo: the head glides to the new place (~0.2 s), as fast as it has
 * to go (the repeats sing down when the time grows, up when it shrinks), never faster than 0.75 entries a step
 * (was a fixed half entry a sample: a straight line, the same small bend for any change) */
static inline void dly_glide(dly_t *d, uint32_t sh)
{
    int64_t diff = (int64_t)d->time - (int64_t)d->cur, st;
    if (!diff) return;
    if (diff > -256 && diff < 256) { d->cur = d->time; return; }
    st = diff >> (13 - sh);
    if (st > (3 << 14)) st = 3 << 14;
    if (st < -(3 << 14)) st = -(3 << 14);
    if (!st) st = diff > 0 ? 1 : -1;
    d->cur = (uint32_t)((int64_t)d->cur + st);
}
/* (RAIN 66) TAPE: the read head wanders (wow ~0.6 Hz, +-0.2 %; flutter ~6 Hz, +-0.05 %), the feedback saturates sooner */
static inline int32_t tri_s(uint32_t ph) { int32_t t = (int32_t)(ph >> 16); return (t < 32768 ? t : 65535 - t) * 2 - 32767; }
static inline int32_t tape_pos(dly_t *d, uint32_t cur, uint32_t steps)
{
    int64_t p, top = (int64_t)(d->ln->len - 3u) << 16;
    d->wph += 58435u * steps; d->fph += 584351u * steps;
    p = (int64_t)cur + ((((int64_t)tri_s(d->wph) * (d->time >> 9)) >> 15) + (((int64_t)tri_s(d->fph) * (d->time >> 11)) >> 15));
    if (p < (2 << 16)) p = 2 << 16;
    if (p > top) p = top;
    return (int32_t)(uint32_t)p;
}
static inline int32_t tape_sat(int32_t x) { return (soft16(x + (x >> 1)) * 2) / 3; }
/* (RAIN 78) the delays' feedback in Q8: the tone's one-pole (lp, lpr: Q8 now) no longer stops a few steps short of
 * the signal (its dead band let long dark repeats end in a hanging hum), the write keeps its fractions */
static inline __attribute__((always_inline)) void dly_lp8(int32_t *lp8, int32_t w, int32_t tk) { *lp8 += (int32_t)(((int64_t)((w << 8) - *lp8) * tk) >> 8); }
static inline __attribute__((always_inline)) int32_t dly_fb8(int32_t lp8, int32_t fb) { return (int32_t)(((int64_t)lp8 * fb) >> 15); }
static inline __attribute__((always_inline)) void dline_put8(line_t *l, int32_t v8, uint32_t tape)   /* soft16 / tape_sat, then as dline_write8 */
{
    int32_t t = v8 + l->e, q = (t + 128) >> 8;
    q = tape ? tape_sat(q) : soft16(q);
    l->e = clampi(t - (q << 8), -255, 255);
    l->b[l->w] = (int16_t)sat16(q);
    if (++l->w >= l->len) l->w = 0;
}
static inline __attribute__((always_inline)) int32_t dly_run(dly_t *d, int32_t in)
{
    int32_t w;
    if (d->pp == 3u) {                          /* (RAIN 13) reverse (RAIN 66: either delay) */
        if (!d->sh) { w = rev_read(d); dly_lp8(&d->lp, w, d->tk); dline_put8(d->ln, (in << 8) + dly_fb8(d->lp, d->fb), 0); }
        else {
            uint32_t m = (1u << d->sh) - 1u;
            d->acc += in;
            if ((d->n & m) == m) {
                int32_t tk = d->tk << d->sh;
                if (tk > 256) tk = 256;
                w = rev_read(d);
                dly_lp8(&d->lp, w, tk);
                dline_put8(d->ln, ((d->acc << 8) >> d->sh) + dly_fb8(d->lp, d->fb), 0);
                d->acc = 0;
                d->y0 = d->y1; d->y1 = w;
            }
            w = d->y0 + (((d->y1 - d->y0) * (int32_t)((d->n + 1u) & m)) >> d->sh);
            d->n++;
        }
        return (((w * d->mix) >> 8) * 23170) >> 15;
    }
    if (!d->sh) {
        dly_glide(d, 0);
        w = dline_read_q16(d->ln, d->pp == 2u ? tape_pos(d, d->cur, 1u) : (int32_t)d->cur);
        dly_lp8(&d->lp, w, d->tk);
        dline_put8(d->ln, (in << 8) + dly_fb8(d->lp, d->fb), d->pp == 2u);
    } else {
        uint32_t m = (1u << d->sh) - 1u;
        d->acc += in;
        if ((d->n & m) == m) {
            int32_t tk = d->tk << d->sh;
            if (tk > 256) tk = 256;
            dly_glide(d, d->sh);
            if (d->cur < (2u << 16)) d->cur = 2u << 16;
            w = dline_read_q16(d->ln, d->pp == 2u ? tape_pos(d, d->cur, m + 1u) : (int32_t)d->cur);
            dly_lp8(&d->lp, w, tk);
            dline_put8(d->ln, ((d->acc << 8) >> d->sh) + dly_fb8(d->lp, d->fb), d->pp == 2u);
            d->acc = 0;
            d->y0 = d->y1; d->y1 = w;
        }
        w = d->y0 + (((d->y1 - d->y0) * (int32_t)((d->n + 1u) & m)) >> d->sh);
        d->n++;
    }
    return (((w * d->mix) >> 8) * 23170) >> 15;   /* (RAIN 6: -3 dB, the mono return is on both sides) */
}

/* (RAIN 4) DELAY 1 as the ping-pong it was: the input enters left, the feedback crosses; on the halves of its line */
static inline __attribute__((always_inline)) void dly_run_pp(dly_t *d, int32_t in, int32_t *ol, int32_t *or_)
{
    int32_t wl, wr;
    if (!d->sh) {
        dly_glide(d, 0);
        wl = dline_read_q16(&d->hl, (int32_t)d->cur);
        wr = dline_read_q16(&d->hr, (int32_t)d->cur);
        dly_lp8(&d->lp, wr, d->tk);
        dly_lp8(&d->lpr, wl, d->tk);
        dline_put8(&d->hl, (in << 8) + dly_fb8(d->lp, d->fb), 0);
        dline_put8(&d->hr, dly_fb8(d->lpr, d->fb), 0);
    } else {
        uint32_t m = (1u << d->sh) - 1u;
        int32_t f;
        d->acc += in;
        if ((d->n & m) == m) {
            int32_t tk = d->tk << d->sh;
            if (tk > 256) tk = 256;
            dly_glide(d, d->sh);
            if (d->cur < (2u << 16)) d->cur = 2u << 16;
            wl = dline_read_q16(&d->hl, (int32_t)d->cur);
            wr = dline_read_q16(&d->hr, (int32_t)d->cur);
            dly_lp8(&d->lp, wr, tk);
            dly_lp8(&d->lpr, wl, tk);
            dline_put8(&d->hl, ((d->acc << 8) >> d->sh) + dly_fb8(d->lp, d->fb), 0);
            dline_put8(&d->hr, dly_fb8(d->lpr, d->fb), 0);
            d->acc = 0;
            d->y0 = d->y1; d->y1 = wl;
            d->y0r = d->y1r; d->y1r = wr;
        }
        f = (int32_t)((d->n + 1u) & m);
        wl = d->y0 + (((d->y1 - d->y0) * f) >> d->sh);
        wr = d->y0r + (((d->y1r - d->y0r) * f) >> d->sh);
        d->n++;
    }
    *ol = (wl * d->mix) >> 8;
    *or_ = (wr * d->mix) >> 8;
}

static void fx_process(int32_t *out, const int32_t *cs, const int32_t *ds, const int32_t *ds2, const int32_t *rs, uint32_t n,
                       uint32_t knee)        /* (RAIN 17) knee 0: out holds the returns only (core 1); the caller rounds */
{
    int32_t cb = (529 - (int32_t)(fx_lat < 400u ? fx_lat : 400u)) << 16;   /* (RAIN 17) the chorus' base: 12 ms all told */
    uint32_t i, do_d1 = dly1.active != 0 && fx_ready, do_d2 = dly2.active != 0 && fx_ready, do_rev = rev_active != 0;
    int32_t cm = cho_mix, rm = rev_mix;
    for (i = 0; i < n; i++) {
        int32_t l = out[2u * i], r = out[2u * i + 1u];
        if (cm) {                               /* two taps a quarter turn apart on one line, around 12 ms */
            int32_t bl = cb + tri_q(cho_ph) * cho_depth_k, br = cb + tri_q(cho_ph + 0x40000000u) * cho_depth_k;
            cho_ph += cho_inc;
            line_write(&cho, cs[i]);
            l += (line_read_q16(&cho, bl) * cm) >> 8;
            r += (line_read_q16(&cho, br) * cm) >> 8;
        }
        if (do_d1 && dly1.pp == 1u) { int32_t wl, wr; dly_run_pp(&dly1, ds[i], &wl, &wr); l += wl; r += wr; }
        else if (do_d1) { int32_t w = dly_run(&dly1, ds[i]); l += w; r += w; }
        if (do_d2 && dly2.pp == 1u) { int32_t wl, wr; dly_run_pp(&dly2, ds2[i], &wl, &wr); l += wl; r += wr; }   /* (RAIN 66) */
        else if (do_d2) { int32_t w = dly_run(&dly2, ds2[i]); l += w; r += w; }
        if (do_rev) {
            if (rv_spring) {                    /* (RAIN 58) the spring; (RAIN 63) the reverse */
                int32_t yl, yr;
                if (rv_spring == 2u) reverse_tick(rs[i], &yl, &yr);
                else spring_tick(rs[i], &yl, &yr);
                l += (yl * rm) >> 8;
                r += (yr * rm) >> 8;
            } else if (rv_div == 2u) {          /* half rate: a pair in, the output interpolated between ticks */
            int32_t pl = rv_yl, pr = rv_yr, din = rs[i] * 2;
            if (!(fx_odd ^= 1u)) {
                rev_tick((rv_hold + din) >> 2);
                l += (((pl + rv_yl) >> 1) * rm) >> 8;
                r += (((pr + rv_yr) >> 1) * rm) >> 8;
            } else {
                l += (rv_yl * rm) >> 8;
                r += (rv_yr * rm) >> 8;
            }
            rv_hold = din;
            } else {
            rev_tick(rs[i]);
            l += (rv_yl * rm) >> 8;
            r += (rv_yr * rm) >> 8;
            }
        }
        if (knee) { out[2u * i] = sat16(soft16(l)); out[2u * i + 1u] = sat16(soft16(r)); }   /* (RAIN 6: soft, was the hard rail) */
        else { out[2u * i] = l; out[2u * i + 1u] = r; }
    }
}
