/* SPDX-License-Identifier: GPL-3.0-only */
/* The parameter table: a patch is a byte per parameter plus a 10-character name. The UI, MIDI CC, the
 * randomizer and the storage all walk this table. */
enum {
    P_O1_WAVE, P_O1_PW, P_O1_LVL, P_NOISE,
    P_O2_WAVE, P_O2_PW, P_O2_LVL, P_O2_SEMI,
    P_SYNC, P_XMOD, P_ENV_O2, P_O2_FINE,
    P_CUTOFF, P_RESO, P_FENV_AMT, P_KEYTRK, P_FTYPE,
    P_DRIVE, P_VEL_FLT, P_VEL_AMP,
    P_FA, P_FD, P_FS, P_FR,
    P_AA, P_AD, P_AS, P_AR,
    P_LFO_SHAPE, P_LFO_RATE, P_LFO_DELAY, P_LFO_PHASE,
    P_LFO_PITCH, P_LFO_PWM, P_LFO_FLT, P_LFO_AMP, P_LFO_PITCH_TO, P_LFO_PWM_TO,
    P_MODE, P_UNI_N, P_UNI_DET, P_GLIDE,
    P_VINTAGE, P_SPREAD, P_BEND, P_VOLUME,
    P_MOD_DEPTH,
    P_ARP_MODE, P_ARP_DIV, P_ARP_OCT, P_ARP_GATE,
    P_FMORPH,                                   /* (appended: the MIDI CC numbers of the above stay) */
    P_CHO_RATE, P_CHO_DEPTH, P_CHO_MIX,
    P_DLY_TIME, P_DLY_FB, P_DLY_TONE, P_DLY_MIX,
    P_REV_SIZE, P_REV_DAMP, P_REV_PRE, P_REV_MIX,
    NPARAM
};
#define PATCH_NAME 10u
#define PATCH_BYTES 80u                         /* NPARAM values, the name at NPARAM, the rest spare */
/* (RAIN 51/52/54) the sub oscillator and LFO 2 live in the patch's spare bytes, after the name (the name stays where
 * it was: every sound and slot saved before reads as it did). They count only with PX_OK a magic (spare bytes held
 * spaces). (RAIN 54) packed: level, LFO 2's rate and one byte of small values; three bytes left free (PX_FREE). The
 * rain51/52 layout (PX_MAGIC1, a byte each) is still read; a sound edited is written anew */
#define PX_SUB_LVL (NPARAM + PATCH_NAME)        /* 0..127, 0 = none */
#define PX_L2_RATE (PX_SUB_LVL + 1u)            /* LFO 2's rate (as LFO's RATE) */
#define PX_FLAGS (PX_SUB_LVL + 2u)              /* bit 0 sub -2 oct, 1-2 sub wave (SQUARE, SAW, SINE), 3-5 LFO 2 shape, 6 LFO 2 KEY sync */
#define PX_FREE (PX_SUB_LVL + 3u)               /* PX_FREE .. PX_OK - 1: free for what comes */
#define PX_O1_SEMI (PX_SUB_LVL + 3u)            /* (RAIN 74) OSC 1's tuning: semitones -24..+24 and cents -100..+100, signed
                                                 * (0 = in tune: rain54+ sounds had 0 here) */
#define PX_O1_FINE (PX_SUB_LVL + 4u)
#define PX_FINE (PX_SUB_LVL + 5u)               /* (RAIN 70) bits 0-5: the envelopes' times a half step on (FA FD FR AA AD AR);
                                                 * PX_FLAGS bit 7: KEY TRK is bipolar (64 = 0) */
#define PX_OK (PATCH_BYTES - 1u)
#define PX_MAGIC 0x5Cu
#define PX_MAGIC1 0x5Bu                         /* rain51/52: 74 sub oct, 75 sub wave, 76 LFO 2 rate, 77 its shape, 78 its sync */
#if PX_FREE >= PX_OK
#error "no room for the sub oscillator and LFO 2"
#endif
#if NPARAM + PATCH_NAME > PATCH_BYTES
#error "the patch outgrew PATCH_BYTES"
#endif
#define NPROG 99u                               /* 1-64 factory sounds, 65-99 INIT; the user's saves over them */
#define NFACT 64u

enum { K_NUM, K_BIP, K_ONOFF, K_WAVE, K_FTYPE, K_MODE, K_LSHAPE, K_LPHASE, K_TO, K_ARP, K_DIV, K_SEMI, K_MS, K_HZ,
       K_PCT, K_CUT, K_OCT, K_MORPH, K_DDIV, K_LDLY };   /* (RAIN 71: K_LDLY the LFO's delay in ms) */
enum { W_OFF, W_SAW, W_PLS, W_BOTH, W_SIN, W_TRI, W_MRP, NWAVE };   /* (RAIN 51: SINE, = OSC_SIN's bit; RAIN 79: TRI, MORPH) */
enum { F_LP12, F_HP12, F_BP12, F_NOTCH, F_LP24, F_SEM, NFTYPE };   /* SEM: LP .. notch .. HP by MORPH */
enum { M_POLY, M_DUAL, M_UNISON, M_MONO, M_KIT, M_SKIT };   /* (RAIN 28) KIT: each key its own drum; (RAIN 30) SNDKIT: five keys, a program each */
enum { L_TRI, L_SAW, L_RAMP, L_SQR, L_SH, L_RND };
enum { LP_SYNC, LP_FREE, LP_SPREAD };
enum { TO_O1, TO_O2, TO_BOTH };
enum { A_OFF, A_UP, A_DOWN, A_UPDN, A_RND, A_PLAY, NARPMODE };
enum { D_4, D_8, D_8T, D_16, D_16T, D_32, D_32T, NDIV };
enum { DD_16, DD_8T, DD_8, DD_8D, DD_4, DD_4D, DD_2, DD_2D, DD_1, DD_32, DD_16T, DD_4T, DD_2T, NDDIV };   /* the delay's note values
                                                 * (RAIN: + 1/2., 1/1; RAIN 66: + 1/32, 1/16T, 1/4T, 1/2T, at the end: saved ones keep theirs) */
/* (RAIN 66) the SYNC knob's values, in time order (the user's list; 1/8. and 1/4. stay for what was saved, not offered) */
static const uint8_t DDIV_ORD[11] = {DD_32, DD_16T, DD_16, DD_8T, DD_8, DD_4T, DD_4, DD_2T, DD_2, DD_2D, DD_1};

typedef struct {
    const char *name;                           /* 8 characters at most (the knob label) */
    uint8_t max, def, kind, cc;                 /* cc: a fixed MIDI CC, 0 = taken from 20 up in table order */
} pdef_t;
static const pdef_t PDEF[NPARAM] = {
    [P_O1_WAVE] = {"WAVE", NWAVE - 1, W_SAW, K_WAVE, 0},
    [P_O1_PW] = {"PW", 127, 64, K_PCT, 0},
    [P_O1_LVL] = {"LEVEL", 127, 110, K_NUM, 0},
    [P_NOISE] = {"NOISE", 127, 0, K_NUM, 0},
    [P_O2_WAVE] = {"WAVE", NWAVE - 1, W_SAW, K_WAVE, 0},
    [P_O2_PW] = {"PW", 127, 64, K_PCT, 0},
    [P_O2_LVL] = {"LEVEL", 127, 100, K_NUM, 0},
    [P_O2_SEMI] = {"SEMI", 48, 24, K_SEMI, 0},
    [P_SYNC] = {"SYNC", 1, 0, K_ONOFF, 0},
    [P_XMOD] = {"X-MOD", 127, 0, K_NUM, 0},
    [P_ENV_O2] = {"ENV>O2", 127, 64, K_BIP, 0},
    [P_O2_FINE] = {"FINE", 127, 70, K_BIP, 0},
    [P_CUTOFF] = {"CUTOFF", 127, 80, K_CUT, 74},
    [P_RESO] = {"RESO", 127, 20, K_NUM, 71},
    [P_FENV_AMT] = {"ENV AMT", 127, 90, K_BIP, 0},
    [P_KEYTRK] = {"KEY TRK", 127, 64, K_PCT, 0},
    [P_FTYPE] = {"TYPE", NFTYPE - 1, F_LP24, K_FTYPE, 0},
    [P_DRIVE] = {"DRIVE", 127, 0, K_NUM, 0},
    [P_VEL_FLT] = {"VEL>FLT", 127, 40, K_NUM, 0},
    [P_VEL_AMP] = {"VEL>AMP", 127, 60, K_NUM, 0},
    [P_FA] = {"ATTACK", 127, 20, K_MS, 0},
    [P_FD] = {"DECAY", 127, 70, K_MS, 0},
    [P_FS] = {"SUSTAIN", 127, 40, K_NUM, 0},
    [P_FR] = {"RELEASE", 127, 60, K_MS, 0},
    [P_AA] = {"ATTACK", 127, 10, K_MS, 73},
    [P_AD] = {"DECAY", 127, 70, K_MS, 0},
    [P_AS] = {"SUSTAIN", 127, 100, K_NUM, 0},
    [P_AR] = {"RELEASE", 127, 60, K_MS, 72},
    [P_LFO_SHAPE] = {"SHAPE", 5, L_TRI, K_LSHAPE, 0},
    [P_LFO_RATE] = {"RATE", 127, 70, K_HZ, 0},
    [P_LFO_DELAY] = {"DELAY", 127, 0, K_LDLY, 0},   /* (RAIN 71: in ms) */
    [P_LFO_PHASE] = {"PHASE", 2, LP_FREE, K_LPHASE, 0},
    [P_LFO_PITCH] = {"PITCH", 127, 0, K_NUM, 0},
    [P_LFO_PWM] = {"PWM", 127, 0, K_NUM, 0},
    [P_LFO_FLT] = {"FILTER", 127, 0, K_NUM, 0},
    [P_LFO_AMP] = {"AMP", 127, 0, K_NUM, 0},
    [P_LFO_PITCH_TO] = {"PITCH>", 2, TO_BOTH, K_TO, 0},
    [P_LFO_PWM_TO] = {"PWM>", 2, TO_BOTH, K_TO, 0},
    [P_MODE] = {"MODE", 5, M_POLY, K_MODE, 0},
    [P_UNI_N] = {"VOICES", 8, 4, K_NUM, 0},
    [P_UNI_DET] = {"DETUNE", 127, 30, K_NUM, 0},
    [P_GLIDE] = {"GLIDE", 127, 0, K_MS, 5},
    [P_VINTAGE] = {"VINTAGE", 127, 30, K_NUM, 0},
    [P_SPREAD] = {"SPREAD", 127, 60, K_NUM, 0},
    [P_BEND] = {"BEND", 24, 2, K_NUM, 0},
    [P_VOLUME] = {"VOLUME", 127, 100, K_NUM, 0},
    [P_MOD_DEPTH] = {"MOD DPT", 127, 0, K_NUM, 1},
    [P_ARP_MODE] = {"ARP", 5, A_OFF, K_ARP, 0},
    [P_ARP_DIV] = {"DIV", 6, D_16, K_DIV, 0},
    [P_ARP_OCT] = {"OCTAVES", 4, 1, K_OCT, 0},
    [P_ARP_GATE] = {"GATE", 127, 64, K_PCT, 0},
    [P_FMORPH] = {"MORPH", 127, 0, K_MORPH, 0},
    [P_CHO_RATE] = {"RATE", 127, 40, K_NUM, 0},
    [P_CHO_DEPTH] = {"DEPTH", 127, 50, K_NUM, 0},
    [P_CHO_MIX] = {"MIX", 127, 0, K_NUM, 0},
    [P_DLY_TIME] = {"TIME", NDDIV - 1, DD_8D, K_DDIV, 0},
    [P_DLY_FB] = {"FEEDBK", 127, 50, K_NUM, 0},
    [P_DLY_TONE] = {"TONE", 127, 70, K_NUM, 0},
    [P_DLY_MIX] = {"MIX", 127, 0, K_NUM, 0},
    [P_REV_SIZE] = {"SIZE", 127, 80, K_NUM, 0},
    [P_REV_DAMP] = {"DAMP", 127, 60, K_NUM, 0},
    [P_REV_PRE] = {"PRE-DLY", 127, 20, K_NUM, 0},
    [P_REV_MIX] = {"MIX", 127, 0, K_NUM, 0},
};

static const char *const WAVE_NAME[NWAVE] = {"OFF", "SAW", "PULSE", "SAW+PLS", "SINE", "TRI", "MORPH"};
static const char *const FTYPE_NAME[NFTYPE] = {"LP 12", "HP 12", "BP 12", "NOTCH", "LP 24", "SEM"};
static const char *const MODE_NAME[6] = {"POLY", "DUAL", "UNISON", "MONO", "KIT", "SNDKIT"};
static const char *const LSHAPE_NAME[6] = {"TRI", "SAW", "RAMP", "SQUARE", "S&H", "RANDOM"};
static const char *const LPHASE_NAME[3] = {"SYNC", "FREE", "SPREAD"};
static const char *const TO_NAME[3] = {"OSC1", "OSC2", "BOTH"};
static const char *const ARP_NAME[NARPMODE] = {"OFF", "UP", "DOWN", "UP/DN", "RANDOM", "PLAYED"};
static const char *const DIV_NAME[NDIV] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T"};
static const uint8_t DIV_PER_QUARTER[NDIV] = {1, 2, 3, 4, 6, 8, 12};
static const char *const DDIV_NAME[NDDIV] = {"1/16", "1/8T", "1/8", "1/8.", "1/4", "1/4.", "1/2", "3/4", "1/1", "1/32", "1/16T", "1/4T", "1/2T"};
static const uint8_t DDIV_NUM[NDDIV] = {1, 1, 1, 3, 1, 3, 2, 3, 4, 1, 1, 2, 4}, DDIV_DEN[NDDIV] = {4, 3, 2, 4, 1, 2, 1, 1, 1, 8, 6, 3, 3};   /* of a quarter */
static uint32_t ddiv_step(uint32_t d, int32_t s)   /* (RAIN 66) the next / previous SYNC value in time order */
{
    uint32_t i, best = d % NDDIV;
    for (i = 0; i < 11u; i++) {
        uint32_t c = DDIV_ORD[s > 0 ? i : 10u - i];
        uint32_t a = (uint32_t)DDIV_NUM[c] * DDIV_DEN[d % NDDIV], b = (uint32_t)DDIV_NUM[d % NDDIV] * DDIV_DEN[c];
        if (s > 0 ? a > b : a < b) return c;
    }
    return best;
}

/* the pages: four knobs each (-1 = no knob) */
typedef struct { const char *title; int8_t p[4]; } page_t;
/* (RAIN 65) ENV: AMP ENV, FILTER ENV, AUX ENV; FX: REVERB, DELAY 1, DELAY 2, PHASER (was CHORUS, first) */
enum { PG_PERFORM, PG_OSC1, PG_OSC2, PG_SUB, PG_OSCMIX, PG_VOICE, PG_OSCMOD, PG_FILTER, PG_FILTER2, PG_AENV, PG_FENV, PG_XENV, PG_LFO, PG_LFODEST,
       PG_LFO2, PG_LFOB, PG_MATRIX, PG_ARP, PG_REVERB, PG_REVB, PG_DELAY, PG_DELAY2, PG_DLY2, PG_DLY2P, PG_PHASER, PG_PHAB, PG_DRIVE, PG_OUTPUT, PG_MPE, PG_MPE2, PG_ENGINE, PG_RECSET, PG_GLOBAL,   /* (3.3, as native 3.2) VOICE under EDIT, after OSC 2; (RAIN) DELAY +, MPE, MPE + CH */
       PG_MIXER, PG_SEQ, NPAGE };              /* the mixer (VIBE), the sequencer's step view: drawn by hand */
static const page_t PAGE[NPAGE] = {
    [PG_PERFORM] = {"PERFORM", {-1, -1, P_FENV_AMT, P_AR}},   /* (RAIN 71) CUTOFF +- and RESO +-: the track's offsets, by hand */   /* (ALGORITHM picks the track now, as sloopDX) */
    [PG_OSC1] = {"OSC 1", {P_O1_WAVE, P_O1_PW, -1, -1}},   /* (RAIN 74) + SEMI, FINE (the sound's spare bytes, by hand) */
    [PG_OSC2] = {"OSC 2", {P_O2_WAVE, P_O2_PW, P_O2_SEMI, P_O2_FINE}},   /* (RAIN 74: FINE from OSC MOD, LEVEL to OSC MIX) */
    [PG_OSCMIX] = {"OSC MIX", {P_O1_LVL, P_O2_LVL, P_NOISE, -1}},   /* (RAIN 74) */
    [PG_SUB] = {"SUB OSC", {-1, -1, -1, -1}},   /* (RAIN 51) WAVE, OCTAVE, LEVEL: in the patch's spare bytes */
    [PG_OSCMOD] = {"OSC MOD", {P_SYNC, P_XMOD, P_ENV_O2, -1}},
    [PG_FILTER] = {"FILTER", {P_CUTOFF, P_RESO, P_FENV_AMT, P_KEYTRK}},   /* (RAIN 71: + CUTOFF; TYPE to FILTER +) */
    [PG_FILTER2] = {"FILTER +", {P_FTYPE, P_FMORPH, P_DRIVE, P_VEL_FLT}},   /* (RAIN 71: VEL>AMP to VOICE) */
    [PG_FENV] = {"FILTER ENV", {P_FA, P_FD, P_FS, P_FR}},
    [PG_AENV] = {"AMP ENV", {P_AA, P_AD, P_AS, P_AR}},
    [PG_XENV] = {"AUX ENV", {-1, -1, -1, -1}},  /* (RAIN 65) a third envelope per track, for the MATRIX: the settings' */
    [PG_LFO] = {"LFO", {P_LFO_SHAPE, P_LFO_RATE, P_LFO_DELAY, P_LFO_PHASE}},
    [PG_LFODEST] = {"LFO DEST", {P_LFO_PITCH, P_LFO_PWM, P_LFO_FLT, P_LFO_AMP}},
    [PG_LFO2] = {"LFO +", {P_LFO_PITCH_TO, P_LFO_PWM_TO, -1, -1}},
    [PG_LFOB] = {"LFO 2", {-1, -1, -1, -1}},   /* (RAIN 52) SHAPE, RATE, SYNC: in the patch's spare bytes; aimed by the MATRIX */
    [PG_MATRIX] = {"MATRIX", {-1, -1, -1, -1}},   /* (RAIN 9) the modulation matrix: the settings', drawn by hand */
    [PG_VOICE] = {"VOICE", {P_MODE, P_UNI_N, P_UNI_DET, P_VEL_AMP}},   /* (RAIN 71: VEL>AMP for GLIDE, which went to SUB OSC) */
    [PG_OUTPUT] = {"OUTPUT", {P_VINTAGE, P_SPREAD, P_BEND, P_VOLUME}},
    [PG_ARP] = {"ARP", {P_ARP_MODE, P_ARP_DIV, P_ARP_OCT, P_ARP_GATE}},
    [PG_PHASER] = {"PHASER", {P_CHO_RATE, P_CHO_DEPTH, P_CHO_MIX, -1}},   /* (RAIN 65) the chorus' three, a phaser's now */
    [PG_PHAB] = {"PHASER +", {-1, -1, -1, -1}},   /* (RAIN 65) TYPE 90 / MOOG 12, FEEDBACK: the settings' */
    [PG_DELAY] = {"DELAY 1", {-1, P_DLY_FB, P_DLY_TONE, P_DLY_MIX}},   /* (RAIN 66) TIME in seconds, FEEDBACK, TONE, MIX: drawn by hand */
    [PG_DELAY2] = {"DELAY 1 +", {-1, -1, -1, -1}},   /* (RAIN 66) TIME/SYNC, SYNC, MODE, RATE: the settings', drawn by hand */
    [PG_DLY2] = {"DELAY 2", {-1, -1, -1, -1}},     /* (RAIN 3) the second delay: the settings', drawn by hand */
    [PG_DLY2P] = {"DELAY 2 +", {-1, -1, -1, -1}},
    [PG_MPE] = {"MPE", {-1, -1, -1, -1}},       /* (RAIN) MPE, PRESSURE, AMOUNT, SLIDE: the settings' */
    [PG_MPE2] = {"MPE + CHANNELS", {-1, -1, -1, -1}},   /* (RAIN) SLIDE AMOUNT, the MIDI channels of B, C, D */
    [PG_ENGINE] = {"ENGINE", {-1, -1, -1, -1}},   /* (RAIN 78) QUALITY NORMAL / HQ, CORES 1 / 2, the VOICES now: the settings' */
    [PG_RECSET] = {"RECORD", {-1, -1, -1, -1}},   /* (RAIN 38) REC OVERDUB / REPLACE, MPE REC NOTES / TRACK: the settings' */
    [PG_REVERB] = {"REVERB", {P_REV_SIZE, P_REV_DAMP, P_REV_PRE, P_REV_MIX}},
    [PG_REVB] = {"REVERB +", {-1, -1, -1, -1}},   /* (RAIN 58) TYPE PLATE / SPRING: the settings' (d1_pp bit 2) */
    [PG_DRIVE] = {"DRIVE", {-1, -1, -1, -1}},   /* (VIBE) the drive send: TYPE, DRIVE, TONE, MIX – the settings', drawn by hand */
    [PG_GLOBAL] = {"GLOBAL", {-1, -1, -1, -1}},   /* tempo, MIDI channel, tune, CPU: globals, drawn by hand */
    [PG_MIXER] = {"MIXER", {-1, -1, -1, -1}},   /* level, pan, send per track (VIBE): drawn by hand */
    [PG_SEQ] = {"SEQUENCER", {-1, -1, -1, -1}},   /* length, note value, swing, transpose; a held step: its own four */
};

typedef struct { uint8_t v[PATCH_BYTES]; } patch_t;   /* v[0..NPARAM) the parameters, v[NPARAM..] the name */
static uint32_t px_on(const patch_t *p) { return p->v[PX_OK] == PX_MAGIC || p->v[PX_OK] == PX_MAGIC1; }   /* (RAIN 54) */
static uint32_t px_sub_lvl(const patch_t *p) { return px_on(p) && p->v[PX_SUB_LVL] <= 127u ? p->v[PX_SUB_LVL] : 0u; }
static uint32_t px_sub_oct(const patch_t *p) { return p->v[PX_OK] == PX_MAGIC ? p->v[PX_FLAGS] & 1u : p->v[PX_OK] == PX_MAGIC1 && p->v[PX_SUB_LVL + 1u] ? 1u : 0u; }
static uint32_t px_sub_wave(const patch_t *p) { return p->v[PX_OK] == PX_MAGIC ? (p->v[PX_FLAGS] >> 1 & 3u) % 3u : p->v[PX_OK] == PX_MAGIC1 ? p->v[PX_SUB_LVL + 2u] % 3u : 0u; }
static uint32_t px_l2_rate(const patch_t *p) { return p->v[PX_OK] == PX_MAGIC ? p->v[PX_L2_RATE] & 127u : p->v[PX_OK] == PX_MAGIC1 ? p->v[PX_SUB_LVL + 3u] & 127u : 40u; }
static uint32_t px_l2_shape(const patch_t *p) { return p->v[PX_OK] == PX_MAGIC ? (p->v[PX_FLAGS] >> 3 & 7u) % 6u : p->v[PX_OK] == PX_MAGIC1 ? p->v[PX_SUB_LVL + 4u] % 6u : 0u; }
static uint32_t px_l2_sync(const patch_t *p) { return p->v[PX_OK] == PX_MAGIC ? p->v[PX_FLAGS] >> 6 & 1u : p->v[PX_OK] == PX_MAGIC1 && p->v[PX_SUB_LVL + 5u] == 1u; }
static void px_set(patch_t *p, uint32_t lvl, uint32_t oct, uint32_t wave, uint32_t rate, uint32_t shape, uint32_t sync)
{                                               /* (RAIN 54) written always in the packed layout */
    p->v[PX_SUB_LVL] = (uint8_t)(lvl & 127u);
    p->v[PX_L2_RATE] = (uint8_t)(rate & 127u);
    uint32_t keep = p->v[PX_OK] == PX_MAGIC;    /* (RAIN 70) a packed one keeps its fine bits and the KEY TRK flag */
    uint32_t b7 = keep ? p->v[PX_FLAGS] & 0x80u : 0u;
    p->v[PX_FLAGS] = (uint8_t)((oct & 1u) | (wave % 3u) << 1 | (shape % 6u) << 3 | (sync & 1u) << 6 | b7);
    if (!keep) p->v[PX_FREE] = p->v[PX_FREE + 1u] = p->v[PX_FREE + 2u] = 0;
    p->v[PX_OK] = PX_MAGIC;
}

/* (RAIN 70) the envelopes' times in half steps (0..255): the value * 2 + its fine bit */
static const uint8_t ENV_FP[6] = {P_FA, P_FD, P_FR, P_AA, P_AD, P_AR};
static int32_t env_fine_i(uint32_t p) { uint32_t i; for (i = 0; i < 6u; i++) if (ENV_FP[i] == p) return (int32_t)i; return -1; }
static uint32_t env_t2(const patch_t *p, uint32_t prm)
{
    int32_t i = env_fine_i(prm);
    uint32_t v = p->v[prm] & 127u;
    return v * 2u + (i >= 0 && p->v[PX_OK] == PX_MAGIC && v < 127u ? p->v[PX_FINE] >> i & 1u : 0u);
}
static int32_t px_o1_semi(const patch_t *p) { return p->v[PX_OK] == PX_MAGIC ? (int32_t)(int8_t)p->v[PX_O1_SEMI] : 0; }   /* (RAIN 74) */
static int32_t px_o1_fine(const patch_t *p) { return p->v[PX_OK] == PX_MAGIC ? (int32_t)(int8_t)p->v[PX_O1_FINE] : 0; }
static int32_t keytrk_of(const patch_t *p)       /* (RAIN 70) KEY TRK -128..126 (bipolar) or 0..127 (as saved before) */
{
    return p->v[PX_OK] == PX_MAGIC && (p->v[PX_FLAGS] & 0x80u) ? ((int32_t)(p->v[P_KEYTRK] & 127u) - 64) * 2 : (int32_t)(p->v[P_KEYTRK] & 127u);
}
static void patch_defaults(patch_t *p)
{
    uint32_t i;
    for (i = 0; i < NPARAM; i++) p->v[i] = PDEF[i].def;
    for (; i < PATCH_BYTES; i++) p->v[i] = ' ';
}

/* a factory patch: a name and a list of (parameter, value) pairs over the defaults, ended by 255 */
typedef struct { const char *name; const uint8_t *set; } factory_t;
static void patch_from_factory(patch_t *p, const factory_t *f)
{
    const uint8_t *s = f->set;
    uint32_t i;
    patch_defaults(p);
    while (s[0] != 255u) { p->v[s[0]] = s[1]; s += 2; }
    for (i = 0; i < PATCH_NAME && f->name[i]; i++) p->v[NPARAM + i] = (uint8_t)f->name[i];
}
