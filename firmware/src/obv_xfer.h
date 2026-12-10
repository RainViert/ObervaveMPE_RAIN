/* SPDX-License-Identifier: GPL-3.0-only */
/* (RAIN 86) SEND: one FM-1 hands its sounds and memory slots to another, over USB-MIDI through a computer or a USB-MIDI
 * host box (two FM-1s are both USB devices: a cable between them alone does nothing). The sender speaks the backup
 * page's protocol (obv_backup.h) to the other one, as the page would, and one more request of its own:
 *   8 PROG n, pack7 (patch 80 bytes, its matrix MM_N x 3)  -> 8, n, rc   (the receiver keeps it as its program n + 1,
 *     with its matrix, saved when quiet; tracks on that program, unedited, hear it at once)
 * MEMORY, action SEND, KNOB 1: SLOT 1-8 (the slot as saved, into the other's same slot), SOUNDS (the 99 programs), ALL
 * (the programs and the eight slots). A slot goes as its flash sectors (ERASE, WRITE, DONE: the other one starts again
 * and reads them); its settings stay its own (MPE channels, sync, ENGINE). HELLO first: the other one must be an
 * OberVave with the same storage. Every request waits for its answer (so both directions must be routed); no answer
 * twice: the send stops and says so.
 * Replies and commands tell apart by their length (an echo of our own requests is never taken for an answer). */

#define XF_NSEL (NPAT + 2u)                     /* KNOB 1 on SEND: slot 1-8, SOUNDS, ALL */
enum { XF_IDLE, XF_HELLO, XF_PROG, XF_ERASE, XF_WRITE, XF_DONE, XF_WAIT };
static uint32_t xf_st, xf_t, xf_tries, xf_prog, xf_slot, xf_slots, xf_sect, xf_off, xf_reboot, xf_n, xf_total;
static char xf_msg[32];

static void xf_say(const char *a, uint32_t num, const char *b)
{
    xf_msg[0] = 0; scat(xf_msg, a);
    if (num != 0xFFFFFFFFu) fmt_u(xf_msg + slen(xf_msg), num);
    scat(xf_msg, b);
    say(xf_msg);
}

#if defined(OBV_HOST)
static int xf_poll(void) { return 0; }
static void xf_start(void) { say("SEND: ONLY ON THE FM-1"); }
#else
static uint8_t xf_out[8 + 3 + 300 + 8], xf_raw[256];

static int xf_send(uint32_t w) { return usb.config && !ota_wire_send(xf_out, w) ? 0 : -1; }
static uint32_t xf_head(uint32_t cmd) { xf_out[0] = 0xF0; xf_out[1] = BK_HDR0; xf_out[2] = BK_HDR1; xf_out[3] = BK_HDR2; xf_out[4] = (uint8_t)cmd; return 5; }

static uint32_t xf_addr(void) { return SLOTS_AT + (xf_slot * SLOT_SECT + xf_sect) * 0x1000u; }

static void xf_request(void)                    /* the request of the state we are in (again, after no answer) */
{
    uint32_t w;
    xf_t = fm1_ms;
    switch (xf_st) {
    case XF_HELLO: w = xf_head(0); break;
    case XF_PROG: {
        patch_t p;
        uint8_t raw[PATCH_BYTES + MM_N * 3u];
        uint32_t i;
        prog_get(xf_prog, &p);
        memcpy(raw, p.v, PATCH_BYTES);
        for (i = 0; i < MM_N; i++) {
            raw[PATCH_BYTES + 3u * i] = set.mm_prog[xf_prog][i].src;
            raw[PATCH_BYTES + 3u * i + 1u] = set.mm_prog[xf_prog][i].dst;
            raw[PATCH_BYTES + 3u * i + 2u] = (uint8_t)set.mm_prog[xf_prog][i].amt;
        }
        w = xf_head(8);
        xf_out[w++] = (uint8_t)xf_prog;
        w += bk_pack7(xf_out + w, raw, sizeof raw);
        break;
    }
    case XF_ERASE: w = xf_head(2); w += bk_put_addr(xf_out + w, xf_addr()); break;
    case XF_WRITE:
        w = xf_head(3); w += bk_put_addr(xf_out + w, xf_addr() + xf_off);
        w += bk_pack7(xf_out + w, xf_raw, 256u);
        break;
    default: w = xf_head(4); break;
    }
    xf_out[w++] = 0xF7;
    if (xf_send(w)) xf_t = fm1_ms - 10000u;     /* (not out: counts as no answer) */
}

static void xf_stop(const char *why) { xf_st = XF_IDLE; say(why); dirty_page = dirty_steps = 1; }

static int xf_blank(void)                       /* the 256 bytes all erased (0xFF): nothing to write */
{
    uint32_t i;
    for (i = 0; i < 256u; i++) if (xf_raw[i] != 0xFFu) return 0;
    return 1;
}

static void xf_next_write(void)                 /* the next 256 bytes of the slot's sectors that hold something */
{
    for (;;) {
        if (xf_off >= 0x1000u) {                /* the sector written: the next one, the next slot, the end */
            xf_off = 0;
            if (++xf_sect >= SLOT_SECT) {
                xf_sect = 0;
                do xf_slot++; while (xf_slot < NPAT && !(xf_slots >> xf_slot & 1u));
                if (xf_slot >= NPAT) { xf_st = XF_DONE; xf_request(); return; }
            }
            xf_st = XF_ERASE; xf_request(); return;
        }
        if (!flash_ok || st_read(xf_addr() + xf_off, xf_raw, 256u)) { xf_stop("SEND: CANNOT READ MY FLASH"); return; }
        if (!xf_blank()) { xf_st = XF_WRITE; xf_request(); return; }
        xf_off += 256u;
    }
}

static void xf_after_progs(void)                /* the programs sent: the slots, or the end */
{
    if (xf_slots && xf_st == XF_PROG) {        /* (RAIN 89) ALL: the other one writes the 99 programs to its flash
                                                 * 2 s after the last one; a slot's erase would stop it before that
                                                 * (RESTORE: no saving) and its answer was lost in the save (34 %) */
        xf_st = XF_WAIT; xf_t = fm1_ms;
        say("SOUNDS SENT: THE OTHER ONE SAVES");
        return;
    }
    if (xf_slots) {
        xf_slot = 0;
        while (!(xf_slots >> xf_slot & 1u)) xf_slot++;
        xf_sect = 0; xf_off = 0; xf_reboot = 1;
        xf_st = XF_ERASE; xf_request();
    } else xf_stop("99 SOUNDS SENT");
}

static void xf_answer(const uint8_t *p, uint32_t n)   /* a reply from the other one (header included, no F0 F7) */
{
    uint32_t rc;
    if (p[3] == 0) {                            /* HELLO: the same kind of FM-1, the same storage? */
        uint32_t i, ok = n >= 7u && p[5] == (BOARD_SMK37 ? 1u : 0u) && p[6] == BK_NREG && n >= 7u + 4u * BK_NREG;
        for (i = 0; ok && i < BK_NREG; i++)
            ok = bk_addr(p + 7u + 4u * i) == BK_REG[i].at && p[10u + 4u * i] == BK_REG[i].sectors;
        if (!ok) { xf_stop("SEND: THE OTHER ONE DIFFERS"); return; }
        xf_tries = 0;
        if (xf_sel == NPAT || xf_sel == NPAT + 1u) { xf_prog = 0; xf_st = XF_PROG; xf_request(); }
        else xf_after_progs();
        return;
    }
    rc = p[n - 1u];
    if (rc) { xf_stop(rc == 1u ? "SEND: REFUSED (NOT ITS AREA)" : "SEND: ITS FLASH FAILED"); return; }
    xf_tries = 0; xf_n++;
    if (xf_total) xf_say("SENDING ", xf_n * 100u / xf_total, "%");
    switch (xf_st) {
    case XF_PROG:
        if (++xf_prog < NPROG) xf_request();
        else xf_after_progs();
        break;
    case XF_ERASE: xf_off = 0; xf_next_write(); break;
    case XF_WRITE: xf_off += 256u; xf_next_write(); break;
    case XF_DONE: xf_stop(xf_sel < NPAT ? "SLOT SENT: THE OTHER ONE RESTARTS" : "ALL SENT: THE OTHER ONE RESTARTS"); break;
    default: break;
    }
}

/* every main-loop pass, before backup_poll: 1 = a send is under way (its answers are taken here) */
static int xf_poll(void)
{
    const uint8_t *p;
    uint32_t n;
    if (xf_st == XF_IDLE) return 0;
    if (xf_st == XF_WAIT) {                     /* (RAIN 89) */
        if (fm1_ms - xf_t > 3000u) { xf_st = XF_ERASE; xf_after_progs(); }
        if (ota_frame_get(&p, &n)) ota_frame_done();
        return 1;
    }
    if (ota_frame_get(&p, &n)) {
        if (n >= 5u && p[0] == BK_HDR0 && p[1] == BK_HDR1 && p[2] == BK_HDR2) {
            uint32_t c = p[3], want = xf_st == XF_HELLO ? 0u : xf_st == XF_PROG ? 8u : xf_st == XF_ERASE ? 2u : xf_st == XF_WRITE ? 3u : 4u;
            uint32_t len_ok = c == 0u ? n > 8u : c == 8u ? n == 6u : c == 2u || c == 3u ? n == 8u : n == 5u;   /* (replies' lengths) */
            if (c == want && len_ok) xf_answer(p, n);
        }
        ota_frame_done();                       /* (everything else while we send: dropped) */
    }
    if (xf_st != XF_IDLE && fm1_ms - xf_t > (xf_st == XF_ERASE ? 2500u : 1200u)) {
        if (++xf_tries > 4u || (xf_st == XF_HELLO && xf_tries > 2u)) xf_stop(xf_n ? "SEND STOPPED: NO ANSWER" : "NO ANSWER: OTHER FM-1 CONNECTED BOTH WAYS?");
        else xf_request();
    }
    return xf_st != XF_IDLE;
}

static void xf_start(void)                      /* SAVE on SEND: what KNOB 1 chose */
{
    uint32_t s, k;
    if (!usb.config) { say("SEND: CONNECT USB"); return; }
    if (pend_slot) { say("STOP ONCE: A SAVE WAITS"); return; }
    xf_slots = xf_sel < NPAT ? 1u << xf_sel : xf_sel == NPAT + 1u ? (1u << NPAT) - 1u : 0u;
    xf_total = (xf_sel >= NPAT ? NPROG : 0u) + 1u;
    for (s = 0; s < NPAT; s++)                  /* (the requests a slot takes: its erases and the writes of what it holds) */
        if (xf_slots >> s & 1u)
            for (k = 0; k < SLOT_SECT * 16u; k++) {
                if (!(k % 16u)) xf_total++;
                if (flash_ok && !st_read(SLOTS_AT + s * SLOT_SECT * 0x1000u + k * 256u, xf_raw, 256u) && !xf_blank()) xf_total++;
            }
    xf_n = 0; xf_tries = 0; xf_reboot = 0;
    xf_st = XF_HELLO; xf_request();
    say("SEND: ASKING THE OTHER FM-1");
}
#endif

#ifndef OBV_HOST
/* the receiving side of PROG (the other requests are the backup page's: obv_backup.h); 1 = taken */
static int xf_rx_prog(const uint8_t *p, uint32_t n, uint8_t *out, uint32_t *w)
{
    uint8_t raw[PATCH_BYTES + MM_N * 3u + 8u];
    uint32_t prog, i, t;
    int k;
    patch_t q;
    if (n < 10u || p[3] != 8u) return 0;        /* (a reply is 6 long: not a request) */
    prog = p[4];
    k = bk_unpack7(raw, sizeof raw, p + 5, n - 5u);
    out[(*w)++] = (uint8_t)prog;
    if (prog >= NPROG || k != (int)(PATCH_BYTES + MM_N * 3u)) { out[(*w)++] = 1; return 1; }
    memcpy(q.v, raw, PATCH_BYTES);
    prog_put(prog, &q);
    for (i = 0; i < MM_N; i++) {
        set.mm_prog[prog][i].src = raw[PATCH_BYTES + 3u * i];
        set.mm_prog[prog][i].dst = raw[PATCH_BYTES + 3u * i + 1u];
        set.mm_prog[prog][i].amt = (int8_t)raw[PATCH_BYTES + 3u * i + 2u];
    }
    set_dirty = 1; set_t = fm1_ms;              /* (RAIN 89) saved 2 s after the last one (was: after each) */
    for (t = 0; t < NTRK; t++)                  /* (a track on that program, unchanged: it hears it at once) */
        if (trk_prog[t] == prog && !trk_edited[t]) {
            live_p[t] = q; if (!t) fx_keep(&live_p[0]);
            memcpy(set.mm[t], set.mm_prog[prog], sizeof set.mm[t]);
        }
    rain_apply();
    xf_say("RECEIVED SOUND ", prog + 1u, "");
    dirty_page = dirty_hdr = 1;
    out[(*w)++] = 0;
    return 1;
}
#endif
