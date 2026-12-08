/* SPDX-License-Identifier: GPL-3.0-only */
/* OberVave's platform (Dinghy's): everything an FM-1 firmware needs before it can be fun, taken unchanged from
 * SLOOP / Felucca / sloopDX and wired up here. You should not need to touch this file.
 *
 *   boot + boot guard   a firmware that crashes at boot falls back to the USB rescue, then to the ROM
 *   USB rescue          OCT- held at power-on: no audio, only the updater (the web installer still works)
 *   updater             the M-UPGRADE SysEx path: the web installer / the hub can always reach the FM-1
 *   USB-MIDI            in and out (midi_get, midi_send)
 *   USB audio           the output as a class-compliant 16-bit stereo input, 44.1 or 48 kHz
 *   keys, knobs, LEDs   fm1_in.notes / buttons, fm1_input_edges, fm1_enc_take, fm1_led_key (hal/fm1_input.h)
 *   screen              240 x 240, lcd_fill, draw_text_box with FONT_S (16 px) / FONT_L (32 px) (gfx.c)
 *   settings            one 4 KiB flash sector with a CRC (settings_load / settings_save)
 *   crash screen        the PC of a fault, then a reboot
 *
 * The app (obervave.c) includes this file first and supplies:
 *   static void app_audio(int32_t *out, uint32_t n)   audio ISR: n stereo frames, L R L R, Q15 (+-32767), out is zero
 *   static void app_main(void)                        never returns; calls platform_poll() often (every few ms)
 */
/* the panel by name: buttons (fm1_in.buttons, fm1_input_edges, fm1_led_key: bit / id), the encoders
 * (fm1_enc_take); the 27 note keys are fm1_in.notes bit 0 (F3) .. 26 (G5), LED id 14 + key */
#ifndef BOARD_SMK37
#define BOARD_SMK37 0                           /* 1: the M-Vave SMK-37 (tools/build.py BOARD=smk37; hal/fm1_cc.h) */
#endif
#if BOARD_SMK37
/* the M-Vave SMK-37 (SMK37.md): the FM-1's buttons on the SMK buttons that mean the same (the fm1-to-smk37 kit's
 * printed-name map: PATCH = HOME, PARA = EDIT, CHORD = ENV, NOTE REPEAT = LFO, SCALE = SEL, GLOBE = GLO, BT = SAVE),
 * the four extras; K1 is the MASTER pot (hal/smk_input.h), K2 SELECT, K3 ALGORITHM, K4 PRESETS, K5..K8 KNOB 1..4.
 * The note keys have no LEDs here (the pads show the steps): KEY_LED ids are past the button LEDs and do nothing */
enum { BTN_KNOB_BANK = 0, BTN_FADER_BANK = 1, BTN_LEFT = 2, BTN_RIGHT = 3, BTN_OCT_DOWN = 4, BTN_OCT_UP = 5,
       BTN_ARP = 6, BTN_LFO = 7, BTN_SEL = 8, BTN_ENV = 9, BTN_GLO = 10, BTN_SAVE = 11, BTN_HOME = 12, BTN_EDIT = 13,
       BTN_FX = 14, BTN_SEQ = 15, BTN_PLAY = 16, BTN_REC = 17 };
enum { ENC_MASTER = 0, ENC_SELECT = 1, ENC_ALGORITHM = 2, ENC_PRESETS = 3, ENC_KNOB1 = 4, ENC_KNOB2 = 5, ENC_KNOB3 = 6,
       ENC_KNOB4 = 7 };
#define KEY_LED(k) (32u + (k))
#else
enum { BTN_OCT_DOWN = 0, BTN_OCT_UP = 1, BTN_FX = 2, BTN_SEL = 3, BTN_ENV = 4, BTN_LFO = 5, BTN_EDIT = 6,
       BTN_GLO = 7, BTN_HOME = 8, BTN_SAVE = 9, BTN_ARP = 10, BTN_SEQ = 11, BTN_PLAY = 12, BTN_REC = 13 };
enum { ENC_SELECT = 0, ENC_ALGORITHM = 1, ENC_KNOB1 = 2, ENC_KNOB2 = 3, ENC_KNOB3 = 4, ENC_KNOB4 = 5, ENC_PRESETS = 6 };
#define KEY_LED(k) (14u + (k))
#endif

#ifdef OBV_HOST
#include "../../tests/host.c"                  /* on a computer: a fake FM-1 (tests/host.c) */
/* (RAIN 17) the second core on the host: OBV_CORES=2 runs its job at once where the device would hand it over, so the
 * pipeline (the effects one block behind) is the device's, bit for bit; else one core */
static int host_c1 = -1;
static int cpu1_on(void) { if (host_c1 < 0) { const char *e = getenv("OBV_CORES"); host_c1 = e && e[0] == '2'; } return host_c1; }
static int cpu1_run(void (*fn)(uint32_t), uint32_t arg) { if (!cpu1_on()) return 0; fn(arg); return 1; }
static int cpu1_wait(void) { return 0; }
static uint32_t c1_msg, c1_last_stage, c1_last_jobs, c1_supplies;
static uint8_t c1_tries, c1_reached;
static uint8_t cpu1_bad;                       /* (RAIN 18) OBV_C1BAD=1: as a device whose second core failed */
static void host_c1_bad(void) { const char *e = getenv("OBV_C1BAD"); cpu1_bad = e && e[0] >= '1' && e[0] <= '4' ? (uint8_t)(e[0] - '0') : 0; }
#else
#include <stdint.h>
#include "fm1_time.h"
#include "fm1_sys.h"
#include "fm1_irq.h"
#include "fm1_guard.h"
#define FM1_C1_STEP(n) do { c1_diag_step(n); } while (0)   /* (RAIN 26) waypoints in the start (the diagnosis) */
static void c1_diag_step(uint32_t n);
#include "fm1_cpu1.h"                          /* (RAIN 17) the second core: Melodee's, through X0X, SLOOP, Clipper */
#if BOARD_SMK37
#include "smk_input.h"                          /* keys with velocity, buttons, 8 encoders, LEDs, pads, faders, wheels */
static void fm1_led_key_glow(uint32_t id, int on) { (void)id; (void)on; }   /* (no key LEDs: the pads glow) */
static void fm1_led_key_bg(uint32_t id, int on) { (void)id; (void)on; }
#else
#define FM1_SETTLE_US 100u                      /* the boot scan (OCT- for the rescue): 10 us read no key on an FM-1, the tick waits 100 too */
#include "fm1_input.h"
static void fm1_led_key_glow(uint32_t id, int on)   /* as fm1_led_key, the dim layer (~1/24): "there is something here" */
{
    uint32_t p, r;
    for (p = 0; p < FM1_NCOL; p++)
        for (r = 1; r < 5u; r++)
            if (FM1_KEYMAP[r][p] == (int8_t)id) {
                if (on) fm1_led_dim[p] |= (uint8_t)(1u << r);
                else fm1_led_dim[p] &= (uint8_t)~(1u << r);
            }
}
static void fm1_led_key_bg(uint32_t id, int on)   /* (RAIN 73) the backlight layer: unlit buttons readable */
{
    uint32_t p, r;
    for (p = 0; p < FM1_NCOL; p++)
        for (r = 1; r < 5u; r++)
            if (FM1_KEYMAP[r][p] == (int8_t)id) {
                if (on) fm1_led_bg[p] |= (uint8_t)(1u << r);
                else fm1_led_bg[p] &= (uint8_t)~(1u << r);
            }
}
#endif
#include "fm1_timer.h"
#include "fm1_lcd_hw.h"
#include "fm1_audio.h"
#if !BOARD_SMK37
#include "fm1_adc.h"                            /* (SMK: smk_input.h stands in, MASTER = K1) */
#endif
#include "bootguard.h"

#ifndef APP_NAME
#define APP_NAME "OBERVAVE RAIN"
#endif
#ifndef FELUCCA_ID
#if BOARD_SMK37
#define FELUCCA_ID SMK_MODEL "_9500"            /* SMK-37 Pro_95XY (Elite, MKE-P37: SMK_MODEL), tools/build.py */
#else
#define FELUCCA_ID "FM-1_9500"                  /* package identity: 95XY = OberVave X.Y, 9500 a dev build (tools/build.py) */
#endif
#endif
#ifndef APP_VER
#define APP_VER "0.0"
#endif

bootguard_t bootguard __attribute__((section(".noinit")));
static volatile uint32_t fm1_ms;                /* milliseconds since power-on (TIMER5) */

#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#include "libc.c"
#include "lcd.c"
#define CV_MAX (240u * 120u)                    /* the biggest strip drawn at once (OberVave: the knob page) */
#include "gfx.c"

#define FS 44100u                               /* the sample rate */
#define HALF_FRAMES 256u                        /* I2S half buffer: 5.8 ms (as sloopDX: the USB audio band is set for it) */
#define HALF_WORDS (HALF_FRAMES * 2u)
#define FELUCCA_OTA 1
#define FELUCCA_CDC 0
#ifndef FELUCCA_UAC
#define FELUCCA_UAC 1                           /* USB audio to the computer (-DFELUCCA_UAC=0: MIDI only, as zp12) */
#endif
#define FELUCCA_UART (!BOARD_SMK37)             /* the FM-1's TRS MIDI IN (SMK-37: none, PH8 is a key-matrix row) */
#if BOARD_SMK37 && FELUCCA_UART
#error "BOARD_SMK37: no UART MIDI IN (RX on PH8, a key-matrix row on the SMK)"
#endif
#include "usb.c"
#if FELUCCA_UART
#include "midi_uart.c"                          /* (sloopDX's, after Felucca Salt: the ring read by content) */
#endif
#if FELUCCA_UAC
#define UAC_ONLY(x) x
#else
#define UAC_ONLY(x) ((void)0)
#endif

/* ---- flash: read anywhere; erase / program only the update's staging area and the settings sector */
#if BOARD_SMK37
#include "smk_store.h"                          /* the SMK-37 layout: settings, patterns, owner tag in the store window */
#else
#define SETTINGS_AT 0x000FC000u                 /* one 4 KiB sector of Felucca's globals area */
#define SETTINGS_MAX (4096u - 12u)              /* the sector minus the header (OberVave keeps 32 programs in it) */
#define BLOBS_AT 0x000F4000u                    /* OberVave's sequencer patterns: 8 sectors below the settings, free on the FM-1 */
#define NBLOB 8u
#define PSECT_AT 0x00097000u                    /* the 99 programs: 2 sectors at the start of Felucca's store (FL_DATA) */
#define NPSECT 2u
#define SLOTS_AT 0x00099000u                    /* (3.0) the patterns of four tracks: NBLOB slots of SLOT_SECT sectors, after the
                                                 * programs in FL_DATA (0x99000..0xB8FFF) */
#define SLOT_SECT 4u
#define FL_RANGE_OK(off, n) (FL_IN(off, n, FL_OTA_LO, FL_OTA_HI) || FL_IN(off, n, SETTINGS_AT, SETTINGS_AT + 0x1000u) || \
                             FL_IN(off, n, BLOBS_AT, BLOBS_AT + NBLOB * 0x1000u) || FL_IN(off, n, PSECT_AT, PSECT_AT + NPSECT * 0x1000u) || \
                             FL_IN(off, n, SLOTS_AT, SLOTS_AT + NBLOB * SLOT_SECT * 0x1000u))
#endif
#include "fm1_flash.h"
static uint8_t flash_ok;
static int st_read(uint32_t off, void *dst, uint32_t n)
{
    uint8_t *d = dst;
    while (n) {
        uint32_t k = n > 256u ? 256u : n, f = irq_save();
        int rc = FL_FAR(fl_read_ram)(off, d, k);
        irq_restore(f);
        if (rc)
            return rc;
        off += k;
        d += k;
        n -= k;
    }
    return 0;
}

static uint8_t recovery_active;
#if BOARD_SMK37
#define OTA_IDENTITY (recovery_active ? SMK_MODEL "_000" : FELUCCA_ID)
#else
#define OTA_IDENTITY (recovery_active ? "FM-1_000" : FELUCCA_ID)
#endif
#include "ota.c"
static void recovery_poll(void);
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void)
{
    fm1_wdt_feed();
    if (recovery_active) recovery_poll();
}
static int ota_in_area(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    uint32_t took;
    if (!ota_in_area(off, 0x1000u) || (off & 0xFFFu))
        return -8;
    return fl_erase4k(off, &took);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!ota_in_area(off, n))
        return -8;
    return fl_write(off, p, n);
}
static int ota_fread(uint32_t off, void *p, uint32_t n) { return st_read(off, p, n); }
static void ota_show(uint32_t step, int32_t code)
{
#if BOARD_SMK37   /* step 5 stays on screen while the loader writes the flash: say so */
    static const char *const STEP[] = {"", "PACKAGE", "CHECK HEAD", "LOADER", "CONFIRM", "UPDATING..."};
#else
    static const char *const STEP[] = {"", "PACKAGE", "CHECK HEAD", "LOADER", "CONFIRM", "RESTART"};
#endif
    if (recovery_active) return;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(0, 92, 240, &FONT_S, "UPDATE", C_WHITE, 1);
    if (step < 9u)
        draw_text_box(0, 124, 240, &FONT_S, STEP[step < 6u ? step : 0], C_WHITE, 1);
    else
        draw_text_box(0, 124, 240, &FONT_S, code == 1 ? "DRY RUN OK" : "FAILED", C_WHITE, 1);
}
static void ota_commit(const uint8_t *parm)
{
    bootguard_clear(&bootguard);
    usb_detach();
    fm1_delay_ms(30);
    fm1_enter_update(parm);
}
#include "recovery.c"

/* ---- settings: [magic][length][crc32] then the bytes; settings_save erases the sector (~50 ms with
 * the interrupts off: the sound drops out), so save when nothing plays, not on every knob step */
#define SETTINGS_MAGIC 0x59474E44u              /* "DNGY" */
static uint32_t crc32(const uint8_t *p, uint32_t n)
{
    uint32_t c = 0xFFFFFFFFu, k;
    while (n--) {
        c ^= *p++;
        for (k = 0; k < 8u; k++)
            c = c & 1u ? (c >> 1) ^ 0xEDB88320u : c >> 1;
    }
    return ~c;
}
static int sector_load(uint32_t at, void *p, uint32_t n)   /* 0: loaded; else p is untouched */
{
    static uint8_t buf[SETTINGS_MAX] __attribute__((section(".lowram")));   /* (RAIN 54; RAIN 56: the low RAM) */
    uint32_t h[3];
    if (!flash_ok || n > sizeof buf || st_read(at, h, sizeof h) || h[0] != SETTINGS_MAGIC || h[1] != n)
        return -1;
    if (st_read(at + sizeof h, buf, n) || crc32(buf, n) != h[2])
        return -1;
    memcpy(p, buf, n);
    return 0;
}
static int sector_save(uint32_t at, const void *p, uint32_t n)   /* p in RAM, n <= SETTINGS_MAX */
{
    uint32_t h[3] = {SETTINGS_MAGIC, n, 0}, took;
    int rc;
    if (!flash_ok || n > SETTINGS_MAX)
        return -1;
    h[2] = crc32(p, n);
    if ((rc = fl_erase4k(at, &took)) != 0)
        return rc;
    if ((rc = fl_write(at + sizeof h, p, n)) != 0)
        return rc;
    return fl_write(at, (const uint8_t *)h, sizeof h);   /* the header last: a cut save stays invalid */
}
static int settings_load(void *p, uint32_t n) { return sector_load(SETTINGS_AT, p, n); }
static int settings_save(const void *p, uint32_t n) { return sector_save(SETTINGS_AT, p, n); }
/* blob i (0..NBLOB-1): one more sector each, the same format (OberVave: a sequencer pattern) */
static int blob_load(uint32_t i, void *p, uint32_t n) { return i < NBLOB ? sector_load(BLOBS_AT + i * 0x1000u, p, n) : -1; }
static int blob_save(uint32_t i, const void *p, uint32_t n) { return i < NBLOB ? sector_save(BLOBS_AT + i * 0x1000u, p, n) : -1; }
/* slot i (0..NBLOB-1): SLOT_SECT sectors for something bigger than one (OberVave 3.0: a pattern of four tracks and
 * its sounds), two pieces one after the other: [magic][a's length][b's length][crc32 of both] then a, then b.
 * slot_load reads straight into a and b (no buffer that big): on -1 they hold rubbish, the caller starts afresh */
#define SLOT_MAGIC 0x544F4C53u                  /* "SLOT" */
#define SLOT_MAX (SLOT_SECT * 0x1000u - 16u)
static uint32_t crc32_more(uint32_t c, const uint8_t *p, uint32_t n)   /* (crc32's inner loop, to go on over b) */
{
    uint32_t k;
    c = ~c;
    while (n--) {
        c ^= *p++;
        for (k = 0; k < 8u; k++)
            c = c & 1u ? (c >> 1) ^ 0xEDB88320u : c >> 1;
    }
    return ~c;
}
static int slot_load(uint32_t i, void *a, uint32_t na, void *b, uint32_t nb)
{
    uint32_t h[4], at = SLOTS_AT + i * SLOT_SECT * 0x1000u;
    if (!flash_ok || i >= NBLOB || na + nb > SLOT_MAX || st_read(at, h, sizeof h) || h[0] != SLOT_MAGIC || h[1] != na || h[2] != nb)
        return -1;
    if (st_read(at + sizeof h, a, na) || st_read(at + sizeof h + na, b, nb))
        return -1;
    return crc32_more(crc32_more(0, a, na), b, nb) == h[3] ? 0 : -1;
}
static int slot_save(uint32_t i, const void *a, uint32_t na, const void *b, uint32_t nb)   /* a, b in RAM */
{
    uint32_t h[4] = {SLOT_MAGIC, na, nb, 0}, at = SLOTS_AT + i * SLOT_SECT * 0x1000u, k, took;
    int rc;
    if (!flash_ok || i >= NBLOB || na + nb > SLOT_MAX)
        return -1;
    h[3] = crc32_more(crc32_more(0, a, na), b, nb);
    for (k = 0; k < SLOT_SECT; k++) {
        fm1_wdt_feed();                         /* (~50 ms an erase) */
        if ((rc = fl_erase4k(at + k * 0x1000u, &took)) != 0)
            return rc;
    }
    if ((rc = fl_write(at + sizeof h, a, na)) != 0 || (rc = fl_write(at + sizeof h + na, b, nb)) != 0)
        return rc;
    return fl_write(at, (const uint8_t *)h, sizeof h);   /* the header last: a cut save stays invalid */
}
/* program sector i (0..NPSECT-1): the same format (OberVave: 50 user programs each) */
static int psect_load(uint32_t i, void *p, uint32_t n) { return i < NPSECT ? sector_load(PSECT_AT + i * 0x1000u, p, n) : -1; }
static int psect_save(uint32_t i, const void *p, uint32_t n)
{
    if (i >= NPSECT) return -1;
    fm1_wdt_feed();                             /* (one save may erase several sectors in a row) */
    return sector_save(PSECT_AT + i * 0x1000u, p, n);
}
#if BOARD_SMK37
/* the store's owner (the kit's convention, smk_store.h): our tag, load as ever; anything else (the stock settings,
 * another port's data) is cleared once and the tag written, before the audio starts */
static uint8_t smk_store_cleared, smk_trim_ok;   /* (the panel check shows them) */
static uint32_t smk_jedec;
static void smk_owner_check(void)
{
    uint8_t tag[16], want[16];
    uint32_t i, ours = 1, took;
    if (!flash_ok)
        return;
    smk_owner_tag(want);
    if (st_read(OWNER_AT, tag, 16))
        return;
    for (i = 0; i < 16u; i++)
        ours &= tag[i] == want[i];
    if (ours)
        return;
    fl_erase4k(SETTINGS_AT, &took);
    for (i = 0; i < NBLOB; i++) {
        fm1_wdt_feed();                         /* (~50 ms an erase) */
        fl_erase4k(BLOBS_AT + i * 0x1000u, &took);
    }
    for (i = 0; i < NPSECT; i++) {
        fm1_wdt_feed();
        fl_erase4k(PSECT_AT + i * 0x1000u, &took);
    }
    for (i = 0; i < NBLOB; i++) {               /* (3.0: each pattern slot's head; another firmware's samples go) */
        fm1_wdt_feed();
        fl_erase4k(SLOTS_AT + i * SLOT_SECT * 0x1000u, &took);
    }
    fl_erase4k(OWNER_AT, &took);
    fl_write(OWNER_AT, want, 16);
    smk_store_cleared = 1;
}
/* the factory key / pad velocity curves (USRTRIM 0xC1000, read only; smk_input.h checks them, else its defaults) */
static void smk_trim_read(void)
{
    static uint8_t rec[0x22Cu];
    if (flash_ok && !st_read(SMK_TRIM_FLASH, rec, sizeof rec))
        smk_trim_ok = (uint8_t)smk_trim_load(rec);
}
#endif

/* ---- MIDI over USB: 4-byte USB-MIDI packets, cable 0 */
static int midi_get(uint8_t *st, uint8_t *d1, uint8_t *d2)   /* 1: a message (status, data 1, data 2) */
{
    uint32_t pk;
    if (mi_r == mi_w)
        return 0;
    pk = midi_in_q[mi_r % MQ];
    mi_r++;
    *st = (uint8_t)(pk >> 8);
    *d1 = (uint8_t)(pk >> 16);
    *d2 = (uint8_t)(pk >> 24);
    return 1;
}
static void midi_send(uint32_t st, uint32_t d1, uint32_t d2)   /* from the main loop only */
{
    midi_out_event((st >> 4) | st << 8 | (d1 & 0x7Fu) << 16 | (d2 & 0x7Fu) << 24);
}

/* ---- the timer: 10 kHz key scan, milliseconds, USB at 2 kHz. It outranks the audio ISR; nested in a
 * render it only scans, counts and feeds the USB audio stream (as sloopDX main.c) */
static volatile uint8_t in_audio;
void fm1_timer5_irq(void)
{
    static uint32_t sub, owed, last, acc;
    uint32_t t0 = fm1_ticks(), usb_due = sub % 5u == 0u;
    fm1_timer5_ack();
    fm1_input_tick();
    acc += t0 - last;
    last = t0;
    while (acc >= 1000u * FM1_TICKS_PER_US) {
        acc -= 1000u * FM1_TICKS_PER_US;
        fm1_ms++;
    }
    if (usb_due)
        owed |= 1u;
#if FELUCCA_UART
    if (sub % 5u == 2u)
        owed |= 2u;                             /* 2 kHz: <= ~7 bytes per call at 31250 baud */
#endif
    if (++sub == 10u)
        sub = 0;
#if !FELUCCA_UAC                                /* MIDI only: the USB poll keeps its 2 kHz, nested in a render too (as zp12,
                                                   whose MIDI out works on the device; OberVave's babbled with the poll put off) */
    if (usb_due)
        usb_poll();
#if FELUCCA_UART
    if (owed & 2u)
        uart_midi_poll();
#endif
    owed = 0;
    return;
#endif
    if (in_audio) {
        if (usb_due)
            UAC_ONLY(uac_service());
        return;
    }
    if (owed & 1u)
        usb_poll();
#if FELUCCA_UART
    if (owed & 2u)
        uart_midi_poll();
#endif
    owed = 0;
}
extern void isr_timer5(void);

/* ---- the sound: ALNK0 I2S, two halves; the app renders, the MASTER knob scales, Q15 -> 24 bit (-6 dBFS ceiling) */
static int32_t abuf[2u * HALF_WORDS] __attribute__((aligned(4)));
static volatile int32_t master_q12 = 2048;
static void app_audio(int32_t *out, uint32_t n);
static void app_main(void);

void fm1_alnk0_irq(void)                       /* via isr_alnk0 (hal/fm1_isr.S) */
{
    uint8_t p;
    in_audio = 1;
    p = fm1_audio_pending();
    fm1_audio_ack_aux(p);
    if (p & FM1_AUDIO_HALF) {
        int32_t *o = &abuf[fm1_audio_free_half() * HALF_WORDS];
        uint32_t i, b;
        for (i = 0; i < HALF_WORDS; i++)
            o[i] = 0;
        UAC_ONLY(uac_render_start());
        app_audio(o, HALF_FRAMES);
        {   /* (RAIN 78) the speaker's DAC takes 7 bits below the 16 (the <<7): MASTER's gain keeps them (before, a quiet
             * MASTER cut the resolution: a 16-bit value scaled down and rounded); a DC blocker (~3 Hz) takes away the
             * offset the effects' tails leave (~-70 dB) below ~1 Hz; USB gets the 16 bits with a triangular dither of one step */
            static int64_t dc[2];               /* Q25: the blocker's state (Q12 << 13: no dead band) */
            static uint32_t rnd = 0x9E3779B9u;
            int32_t m = master_q12;
            for (i = 0; i < HALF_WORDS; i++) {
                int32_t v = o[i] * m;           /* Q12 (the limits there: +-(32767 << 7) is a ROM address's pattern) */
                int64_t *z = &dc[i & 1u];
                v = v > (32767 << 12) ? 32767 << 12 : v < -(32767 << 12) ? -(32767 << 12) : v;
                *z += v - (int32_t)(*z >> 13);
                v -= (int32_t)(*z >> 13);
                v = v > (32767 << 12) ? 32767 << 12 : v < -(32767 << 12) ? -(32767 << 12) : v;
                o[i] = v >> 5;                  /* Q7 */
            }
#if FELUCCA_UAC
            for (b = 0; b < HALF_FRAMES; b += 32u) {
                int32_t u[64];
                for (i = 0; i < 64u; i++) {
                    int32_t d;
                    rnd ^= rnd << 13; rnd ^= rnd >> 17; rnd ^= rnd << 5;
                    d = (int32_t)(rnd & 127u) + (int32_t)(rnd >> 25) - 127;   /* triangular, +-1 step (Q7) */
                    d = (o[2u * b + i] + d + 64) >> 7;
                    u[i] = d > 32767 ? 32767 : d < -32767 ? -32767 : d;
                }
                uac_tap(u, 32u);                /* the computer records what the speaker plays */
            }
#else
            (void)rnd; (void)b;
#endif
        }
        fm1_audio_ack_half();
    }
    in_audio = 0;
}
extern void isr_alnk0(void);

/* ---- the main loop's duties: watchdog, USB, the installer's update request, the MASTER knob */
static void platform_poll(void)
{
    static int32_t knob_avg = 512 * 16;
    int32_t a;
    fm1_wdt_feed();
    usb_retry(fm1_ms);
    ota_service();
    if (usb.ota_req) {
        usb.ota_req = 0;
        if (flash_ok)
            ota_session();                      /* returns only if nothing was committed */
    }
    if (usb.uboot_req) {
        fm1_audio_stop();
        lcd_fill(0, 0, 240, 240, C_BLACK);
        draw_text_box(0, 110, 240, &FONT_S, "UBOOT (USB)", C_WHITE, 1);
        usb_detach();
        fm1_delay_ms(30);
        bootguard.pending = 0;
        fm1_enter_uboot();
    }
    if (fm1_ms >= 30000u && bootguard.pending)
        bootguard_clear(&bootguard);            /* 30 s up: this firmware boots */
    if ((a = fm1_adc_read(FM1_ADC_MASTER)) >= 0) {
        uint32_t k10;
        knob_avg += (a * 16 - knob_avg) / 8;
        k10 = (uint32_t)(knob_avg / 16);
        master_q12 = (int32_t)((k10 * k10) >> 8);
    }
}

static void fm1_fault(const fm1_crash_t *c)
{
    char b[12];
    uint32_t i, t0, v[6] = {c->vec, c->pc, c->rets, c->emu, c->dbg, c->sp};   /* (RAIN 5) + the cause bits and sp */
    fm1_cpu1_halt();                            /* (RAIN 18) the second core held first: it cannot meet the screen or the reset */
    fm1_audio_stop();
    lcd_fill(0, 0, 240, 240, RGB(160, 0, 0));
    draw_text_box(0, 20, 240, &FONT_S, APP_NAME " CRASH", C_WHITE, 1);
    for (i = 0; i < 6u; i++) {
        uint32_t k;
        for (k = 0; k < 8u; k++) b[k] = "0123456789ABCDEF"[(v[i] >> (28u - 4u * k)) & 15u];
        b[8] = 0;
        draw_text_box(10, 60 + i * 20, 220, &FONT_S, b, C_WHITE, 0);
    }
    /* (RAIN 18) 8 s by the timer, but never longer than a counted bound: rain17 crashed in the second core's start
     * with the timer most likely stopped, this loop fed the watchdog for good and the red screen stayed half an
     * hour. The count (each pass a P33 access, ~1 us) ends it within some seconds whatever the timer does */
    t0 = fm1_ticks();
    for (i = 0; i < 16000000u && (uint32_t)(fm1_ticks() - t0) < 8000u * 1000u * FM1_TICKS_PER_US; i++)
        fm1_wdt_feed();
    fm1_reboot();
}

/* (RAIN 17) the second core for the effects (obv_engine.h): started at power-on before the audio, proved with a
 * self-test job; a unit whose core 1 does not answer, answers wrong or once runs late plays on one core (the
 * effects back on core 0, as before) until power-off */
enum { C1_OFF, C1_NOSTART, C1_FAILED, C1_OK };
static uint8_t c1_state;
static int obv_cores_wanted(void);              /* (RAIN 18) obervave.c: the saved settings ask for two cores */
static uint32_t c1_msg;
static uint8_t c1_tries, c1_reached;           /* (RAIN 21) the start's tries, how far core 1 got (the CHANNELS page) */
static uint8_t cpu1_bad;                        /* (RAIN 18) the second core failed, now or in a start before this boot: the
                                                 * app switches its setting off (obervave.c) */
static volatile uint32_t c1_test_out;
static uint32_t c1_lcg(uint32_t x) { uint32_t i; for (i = 0; i < 64u; i++) x = x * 1664525u + 1013904223u; return x; }
static void c1_selftest(uint32_t a) { c1_test_out = c1_lcg(a); }
/* (RAIN 25) the diagnosis: how far the second core got, kept through a reset (.noinit). stage 1 start called, 2 it
 * answered, 3 a job in RAM done, 4 the self-test in flash done, 5 running the effects; jobs = blocks it finished */
#define C1D_MAGIC 0x43314447u
struct { uint32_t magic, stage, jobs, spare; } c1_diag __attribute__((section(".noinit.c1diag")));
static uint32_t c1_last_stage, c1_last_jobs, c1_supplies;   /* the record as this boot found it (the CHANNELS page) */
__attribute__((section(".c1_text.t"))) static void c1_ramtest(uint32_t a) { c1_test_out = a ^ 0x5A5A5A5Au; }
static void c1_stage(uint32_t st) { c1_diag.magic = C1D_MAGIC; c1_diag.stage = st; fm1_cpu1_sync(); }
static void c1_diag_step(uint32_t n) { c1_stage(n); }
static void cpu1_boot(void)
{
    uint32_t p3 = fm1_boot.p3_rst;
    c1_last_stage = c1_diag.magic == C1D_MAGIC ? c1_diag.stage : 0u;
    c1_last_jobs = c1_diag.magic == C1D_MAGIC ? c1_diag.jobs : 0u;
    c1_diag.magic = C1D_MAGIC; c1_diag.stage = 0; c1_diag.jobs = 0;
    c1_supplies = fm1_vdc14() << 8 | fm1_sysvdd();   /* (RAIN 27) VDC14 7 = 1.60 V, SYSVDD 15 = 1.38 V (Clipper's ABOUT) */
    if ((p3 & 1u) && !(p3 & (4u | 0x40u)))     /* (RAIN 25) a real power-on: no mark from before counts (the RAM keeps
                                                 * them through a short one) */
        fm1_c1_bar.barred = 0;
    if (fm1_c1_bar.magic == FM1_C1_BAR_MAGIC && fm1_c1_bar.barred == 3u) {   /* (RAIN 25) 5: it ran, then a reset */
        fm1_c1_bar.barred = 0;
        c1_state = C1_NOSTART; cpu1_bad = 5; return;
    }
    if (fm1_c1_bar.magic == FM1_C1_BAR_MAGIC && fm1_c1_bar.barred) {   /* (RAIN 17.1) 1: a start before crashed */
        fm1_c1_bar.barred = 0;                  /* (RAIN 23) read once: the RAM keeps it through a short power-off and an
                                                 * update, so rain22 saw rain21's and never tried. The app switches the
                                                 * setting off (saved): the next try is the user's */
        c1_state = C1_NOSTART; cpu1_bad = 1; return;
    }
    fm1_c1_bar.magic = FM1_C1_BAR_MAGIC;        /* (RAIN 17.1) 2 = starting: a crash or reset in the start leaves it, the next
                                                 * boot plays on one core (power-off clears it; fm1_cpu1_start refuses only 1) */
    fm1_c1_bar.barred = 2;
    {   /* (RAIN 21) Clipper starts it seconds after the supplies were raised (its splash comes first), rain17-19 a few
         * ms after: core 1 crashed (17) or never answered (19, 1C-2) on a unit where Clipper's runs. So: the supplies
         * get 300 ms to settle, then up to three tries 100 ms apart */
        uint32_t t0 = fm1_ticks(), tries;
        int rc = -1;
        while ((uint32_t)(fm1_ticks() - t0) < 3000u * 1000u * FM1_TICKS_PER_US)   /* (RAIN 27) 3 s, as Clipper's splash */
            fm1_wdt_feed();
        c1_diag.spare = fm1_vdc14() << 8 | fm1_sysvdd();   /* (RAIN 27) the supplies as the start finds them */
        for (tries = 0; tries < 3u && rc != 0; tries++) {
            if (tries) {
                t0 = fm1_ticks();
                while ((uint32_t)(fm1_ticks() - t0) < 100u * 1000u * FM1_TICKS_PER_US)
                    fm1_wdt_feed();
            }
            fm1_guard_pc_open();                /* (it boots through the chip's ROM: the PC limits open while it starts) */
            fm1_guard_bus_pause();              /* (RAIN 17.1) */
            c1_stage(1);
            rc = fm1_cpu1_start();
            c1_msg |= fm1_guard_msg();              /* (RAIN 22) what the paused bus guard saw during the start */
            fm1_guard_bus_resume();
            fm1_guard_enable(FM1_GUARD_PC);
            c1_tries = (uint8_t)(tries + 1u);
            c1_reached = (fm1_c1_trace >> 24) == 0xC1u ? (uint8_t)(fm1_c1_trace & 3u) : 0u;   /* 0 never ran, 1 its
                                                                                                 * entry, 2 its loop */
        }
        if (rc != 0) { fm1_c1_bar.barred = 0; c1_state = C1_NOSTART; cpu1_bad = 2; return; }   /* 2: never answered (no crash:
                                                 * (RAIN 23) no mark left) */
    }
    c1_test_out = 0;
    c1_stage(2);
    c1_test_out = 0;                            /* (RAIN 25) a job in RAM first: does it run at all */
    if (!fm1_cpu1_run(c1_ramtest, 0x12345678u) || fm1_cpu1_wait() != 0 || c1_test_out != (0x12345678u ^ 0x5A5A5A5Au)) {
        fm1_cpu1_hold();
        c1_state = C1_FAILED;
        cpu1_bad = 6;                           /* 6: a job in RAM wrong */
        return;
    }
    c1_stage(3);
    if (!fm1_cpu1_run(c1_selftest, 20261123u) || fm1_cpu1_wait() != 0 || c1_test_out != c1_lcg(20261123u)) {
        fm1_cpu1_hold();
        c1_state = C1_FAILED;
        cpu1_bad = 3;                           /* 3: the self-test wrong */
        return;
    }
    c1_stage(4);
    c1_state = C1_OK;
    fm1_c1_bar.barred = 3;                      /* (RAIN 25) running: a reset from now on (not a power-on) means it took
                                                 * the FM-1 down: the next boot plays on one core and switches it off */
}
static int cpu1_on(void) { return c1_state == C1_OK && fm1_c1_on; }
static int cpu1_run(void (*fn)(uint32_t), uint32_t arg) { return cpu1_on() ? fm1_cpu1_run(fn, arg) : 0; }
static int cpu1_wait(void) { if (fm1_cpu1_wait() == 0) return 0; c1_state = C1_FAILED; cpu1_bad = 4; return -1; }   /* 4: late */

void fm1_cstart(void)
{
    extern uint32_t _data_start[], _data_end[], _data_load[], _bss_start[], _bss_end[];
    extern uint32_t _pool_start[], _pool_end[], _lr_start[], _lr_end[], _rt_start[], _rt_end[], _rt_load[], _c1_start[], _c1_end[], _c1_load[];
    uint32_t *s, *d, p3, boot_mode, boot_keys;
    fm1_cpu1_halt();                            /* (RAIN 17) a second core left running by a reset must not read the RAM
                                                 * cleared below */
    fm1_time_init();
    fm1_supplies_stock();                       /* (RAIN 17) VDC14 1.60 V, SYSVDD 1.38 V as M-VAVE's own firmware: with two
                                                 * cores some units read the flash and SRAM wrong at the boot loader's */
    fm1_reset_reason();
    p3 = fm1_boot.p3_rst;
    fm1_wdt_arm(0x0D);
    if ((p3 & 1u) && !(p3 & (4u | 0x40u)))
        bootguard_clear(&bootguard);
    boot_mode = bootguard_begin(&bootguard);
    if (boot_mode == BOOT_ROM)
        fm1_enter_uboot();
    fm1_irq_init();
    for (d = _bss_start; d < _bss_end; d++) *d = 0;
    for (d = _pool_start; d < _pool_end; d++) *d = 0;
    for (d = _lr_start; d < _lr_end; d++) *d = 0;   /* (RAIN 56) the low RAM's buffers too (core 1 is halted: its stack) */
    for (s = _data_load, d = _data_start; d < _data_end; s++, d++) *d = *s;
    for (s = _rt_load, d = _rt_start; d < _rt_end; s++, d++) *d = *s;
    for (s = _c1_load, d = _c1_start; d < _c1_end; s++, d++) *d = *s;   /* (RAIN 17) core 1's waiting loop */
    fm1_mailbox_clear();
    fm1_guard_enable(FM1_GUARD_STACK | FM1_GUARD_WRITE | FM1_GUARD_BUS | FM1_GUARD_PC);
    fm1_boot.p3_rst = (uint8_t)p3;
    if (boot_mode == BOOT_RECOVERY || recovery_key())
        recovery_main();                        /* OCT- at power-on: the USB rescue */
    boot_keys = fm1_in.buttons;                 /* (RAIN 18) the keys held at power-on (recovery_key read them) */
#if BOARD_SMK37
    smk_jedec = FL_FAR(fl_jedec_ram)();         /* (the panel check shows it: units may carry another part) */
    flash_ok = FL_JEDEC_OK(smk_jedec);
#else
    flash_ok = FL_JEDEC_OK(FL_FAR(fl_jedec_ram)());
#endif
    if (!(boot_keys & 1u << FM1_BTN_OCT_UP) && obv_cores_wanted())
        cpu1_boot();                            /* (RAIN 17) before the audio and the timers (started later, X0X's never
                                                 * reached its entry). (RAIN 18) only when the settings ask for it (off by
                                                 * default) and OCT+ is not held: one core else, as rain16 */
    ota_boot_cleanup();
    lcd_init();
    lcd_fill(0, 0, 240, 240, C_BLACK);
    fm1_input_init();
    fm1_adc_init();
#if BOARD_SMK37
    smk_trim_read();                            /* (after fm1_input_init: it sets the defaults first) */
    smk_owner_check();
#endif
    /* (RAIN 26) cpu1_boot moved up: before the screen, the inputs and the ADC (the diagnosis: does what runs before
     * it matter) */                            /* (RAIN 17) before the audio and the timers (started later, X0X's never
                                                 * reached its entry). (RAIN 18) only when the settings ask for it (off by
                                                 * default) and OCT+ is not held: one core else, as rain16 */
    fm1_audio_init(abuf, HALF_WORDS, isr_alnk0, 3);   /* (abuf is zero: .bss) */
    usb_start();
#if FELUCCA_UART
    uart_midi_init();                           /* before TIMER5: PORTH read-modify-write */
#endif
    fm1_timer5_start(isr_timer5, 4);
    fm1_guard_lock_top();
    fm1_irq_enable_all();
    app_main();
    for (;;)
        platform_poll();
}
#endif
