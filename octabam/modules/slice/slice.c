/* SLICER -- FLEX-SLICE: a FLEX machine for sample chains, the Digitakt's slice machine's way.
 *
 * A MACHINES client (octabam modules/machines, docs/specs/MACHINES.md): a FLEX track signed 'S','L',1.
 * It plays FLEX's sample slot, with FLEX's own slicing: SLIC is ON (SETUP, hidden), so STRT picks the
 * slice, shown as SLCE: NOTE (STRT 0: the notes pick slices), then the slice number. LEN is hidden (the whole slice plays). RTRG becomes GLID, RTIM is hidden:
 *
 *   PTCH  SLCE  ----  RATE  GLID  MODE        (SRC; MODE build 36)
 *   ----  ----  ----  ----  ----  ----        (SRC SETUP; timestretch OFF, build 23: slices play whole;
 *                                              LOOP is MODE's since build 36)
 *
 * MODE (build 36, the Digitakt's play modes): FWD (once; the default since build 37), LOOP (forward,
 * looping, as LOOP ON before), PIPO (ping-pong). It lives in RTIM's byte, so it locks per step and saves
 * with the Part; the renderer wrapper sets the live lane's LOOP (0x80000830 + 72t: 0 OFF, 2 ON, 3 PIPO) from
 * it each frame. Reverse waits: a backwards RATE at a trig plays nothing (the voice starts at the slice's
 * start and runs out at once; emulator, build 36), so REV needs the voice started at the slice's end.
 *
 * SLCE runs NOTE, then 1 to the sample's slice count (its slot's record, 0x100b14f0 + 1096 slot,
 * the count at +1092; SAMPLE_SAVE.md 8.1), or to 64 when it has none (build 23).
 *
 * GLID OFF: stock, instant. GLID 1..127: every new note glides from the last note's pitch, the glide
 * 5 ms (1) to 2 s (127), a portamento; a pitch change between notes (a lock, an LFO, the knob) glides too.
 * GLID lives in RTRG's byte (so it locks per step and saves with the Part); the
 * renderer wrapper below hands the stock renderer RTRG 0 (no retrigs) for a SLICE track.
 *
 * How (the kind table's FLEX entry, a SymbolRef to sl_render; ANALOG BD's ab_render and Tim Hastie's
 * sy_sample are the references): the stock renderer 0x40004008 (track, ping, start, end) is called twice a
 * frame, the second call with end == 16 rebuilds the increment from the CF record (*0x800062a8), whose
 * halfwords are the PLAYBACK knobs as value << 8 with locks and LFOs applied: PTCH +0 (5 a semitone,
 * 0x4000 neutral), STRT +2, LEN +4, RATE +6, RTRG +8, RTIM +10. The renderer's retrig engine reads RTRG's
 * byte at +8 (0x4000414a) and RTIM at +10 (0x4000407a). A voice starts this frame when bit 4 of
 * 0x46104d0c + track is set.
 */
#include <stdint.h>
#include "port_k.h"

#define U8(a)  (*(volatile uint8_t *)(uintptr_t)(a))
#define U32(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define BANK        0x46c82456u
#define PART_IDX    0x100b14cfu
#define PART_OFF    0x8ed80u
#define PART_STRIDE 0x18b2u
#define SIG         60u                 /* NEIGHBOR's PLAYBACK column: Part + 0x2a + 18 + 30t */
#define DESC_SRC    0x400d3176u         /* the FLEX PLAYBACK descriptor's block (E; P = E + 0x38) */
#define DESC_SIZE   0x1cau
#define STOCK_RENDER 0x40004008u
#define FP_PTR      0x800062a8u
#define NIBBLE      0x46104d0cu
#define FLEX_REC    0x100b14f0u         /* the Flex slots' records, 1096 bytes each */
#define REC_SIZE    1096u
#define REC_SLICES  1092u               /* the slice count (u32), as the .ot's */
#define SLOT_FLEX   0x2cbu
#define LIVE_LOOP   0x80000830u         /* PLAYBACK page 2 live, LOOP: + 72t (0 OFF, 1 AUTO, 2 ON, 3 PIPO) */              /* Part + 0x2ca + 5t + 1: track t's Flex slot (0-based) */

static uint8_t sl_desc[DESC_SIZE] = {0};
uint32_t sl_desc_ok = 0;
uint32_t sl_cur[8] = {0};          /* the pitch word now, << 8 */
uint8_t sl_valid[8] = {0};         /* a note has sounded since boot */

/* The 12 knob bytes a track gets when it first becomes SLICE: PTCH SLCE LEN RATE GLID PORT,
 * LOOP SLIC LEN RATE TSTR TSNS: SLCE 1, LEN off, GLID OFF, RTIM unused; LOOP ON, SLIC ON, TSTR OFF. */
const uint8_t sl_mc_defaults[12] = { 64, 0, 0, 127, 0, 0, 2, 1, 0, 0, 0, 64 };

static volatile uint8_t *part_base(void)
{
    return (volatile uint8_t *)(uintptr_t)(U32(BANK) + PART_OFF + (U8(PART_IDX) & 3u) * PART_STRIDE);
}

static unsigned signed_track(const volatile uint8_t *part, unsigned t)
{
    const volatile uint8_t *s = part + SIG + 30u * t;
    return t < 8 && part[0x22 + t] == 1 && s[0] == 'S' && s[1] == 'L' && s[2] == 1;
}

/* for OCTASEQ: is track t a SLICE track, and its SLCE knob (STRT) */
int sl_track_slce(unsigned t)
{
    uint32_t b = U32(BANK);
    volatile uint8_t *part;
    if (b < 0x40000000u || b >= 0x48000000u || t >= 8)
        return -1;
    part = part_base();
    if (!signed_track(part, t))
        return -1;
    return part[0x2a + 30u * t + 6u + 1u];     /* FLEX's PLAYBACK column, STRT */
}

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v;
}

static void text(uint8_t *p, const char *s, unsigned n)
{
    unsigned i = 0;
    for (; i + 1 < n && s[i]; ++i)
        p[i] = (uint8_t)s[i];
    for (; i < n; ++i)
        p[i] = 0;
}

static const char *const sl_mode_names[3] = { "FWD", "LOOP", "PIPO" };   /* 5 characters at most */
static const uint8_t sl_mode_loop[3] = { 0, 2, 3 };         /* the lane's LOOP: OFF, ON, PIPO */
void sl_mode_fmt(char *out, int value)
{
    unsigned v = value < 0 ? 0u : (unsigned)value;
    text((uint8_t *)out, sl_mode_names[v > 2u ? 2u : v], 5);
}

void sl_glid_fmt(char *out, int value)
{
    unsigned v = value < 0 ? 0u : (unsigned)value, i = 0;
    char d[4];
    if (!v) {
        text((uint8_t *)out, "OFF", 4);
        return;
    }
    do { d[i++] = (char)('0' + v % 10u); v /= 10u; } while (v && i < 3);
    while (i)
        *out++ = d[--i];
    *out = 0;
}

/* SLCE: NOTE before slice 1 (the Digitakt's slice machine's way). STRT 0 is NOTE: the notes (CHROMATIC's keys,
 * the arp, OCTASEQ) pick the slices, slice 1 when none does; 1 and up are slices as stock's STRT has them
 * (2 values a slice, STRT / 2 + 1; STRT 1 plays slice 1 as STRT 0 does), and the notes play the slice's pitch.
 * The sound engine is stock's: only the name changes. */
void sl_slce_fmt(char *out, int value)
{
    unsigned v = value < 0 ? 0u : (unsigned)value, i = 0;
    char d[4];
    if (!v) {
        text((uint8_t *)out, "NOTE", 5);
        return;
    }
    v = v / 2u + 1u;
    do { d[i++] = (char)('0' + v % 10u); v /= 10u; } while (v && i < 3);
    while (i)
        *out++ = d[--i];
    *out = 0;
}

/* track t's Flex slot's slice count, 0 when none (or no bank) */
static unsigned slices_of(unsigned t)
{
    uint32_t b = U32(BANK);
    unsigned slot, n;
    if (b < 0x40000000u || b >= 0x48000000u || t >= 8)
        return 0;
    slot = part_base()[SLOT_FLEX + 5u * t];
    if (slot >= 128u)
        return 0;
    n = U32(FLEX_REC + REC_SIZE * slot + REC_SLICES);
    return n <= 64u ? n : 0;
}

/* SLCE's dial: the stock knob, its position SLCE over its own range (NOTE at the left, the last slice at
 * the right), not over 0..127 (build 38); the range is the active track's (0x80000000) slices. */
typedef void (*sl_widget_t)(int, int, int, int, int, int, int);
void sl_slce_widget(int a, int b, int c, int value, int e, int f, int g)
{
    if (value > 0) {
        unsigned n = slices_of(U8(0x80000000u) & 7u), max = n ? 2u * n - 1u : 127u, v = (unsigned)value;
        if (v > max)
            v = max;
        value = (int)((v * 127u + max / 2u) / max);
    }
    ((sl_widget_t)0x400479b4u)(a, b, c, value, e, f, g);
}

/* SLICE's page: FLEX's descriptor, three knobs renamed, the rest hidden; SLCE's range the slices */
uint32_t sl_mc_page(const volatile uint8_t *type_ptr)
{
    if (!sl_desc_ok) {
        const volatile uint8_t *src = (const volatile uint8_t *)(uintptr_t)DESC_SRC;
        uint8_t *d = sl_desc;
        unsigned i;
        for (i = 0; i < DESC_SIZE; ++i)
            d[i] = src[i];
        text(d + 0x4e + 6 * 1, "SLCE", 6);
        text(d + 0x4e + 6 * 4, "GLID", 6);
        text(d + 0x4e + 6 * 5, "MODE", 6);
        for (i = 0; i < 12; ++i)
            d[0x96 + i] = sl_mc_defaults[i];
        put32(d + 0xd2 + 4 * 4, 128);                               /* GLID: OFF, 1..127 */
        put32(d + 0x102 + 4 * 4, (uint32_t)(uintptr_t)sl_glid_fmt);
        put32(d + 0x132 + 4 * 4, 0);                                /* GLID: a knob */
        put32(d + 0xd2 + 4 * 5, 3);                                 /* MODE: three */
        put32(d + 0x102 + 4 * 5, (uint32_t)(uintptr_t)sl_mode_fmt);
        put32(d + 0x132 + 4 * 5, 0);
        put32(d + 0x162 + 4 * 5, 0);                                /* MODE: the plain stepper (RTIM's is a time's) */
        put32(d + 0x102 + 4 * 1, (uint32_t)(uintptr_t)sl_slce_fmt);   /* SLCE: NOTE, then the slices */
        put32(d + 0x132 + 4 * 1, (uint32_t)(uintptr_t)sl_slce_widget);   /* SLCE: its dial over the slices */
        /* drawn knobs (PARAM_PAGES.md 3b; p0..p7 at P+0x18e, p8..p11 at P+0x18a, low nibble first):
         * PTCH SLCE - RATE GLID MODE; page 2 empty (MODE plays LOOP's part). No links on page 1. */
        put32(d + 0x1c6, 0x00111011u);
        put32(d + 0x1c2, 0x00000000u);                              /* SETUP: RATE, TSTR, TSNS hidden */
        sl_desc_ok = 1;
    }
    {   /* SLCE: NOTE (0), then 2 values a slice: the last slice's value is 2n - 1 */
        unsigned n = 0, max = 127u;
        uint32_t pb = U32(BANK);
        if (type_ptr && pb >= 0x40000000u && pb < 0x48000000u) {
            const volatile uint8_t *mb = part_base() + 0x22;
            if (type_ptr >= mb && type_ptr < mb + 8)
                n = slices_of((unsigned)(type_ptr - mb));
        }
        if (n)
            max = 2u * n - 1u;
        put32(sl_desc + 0xd2 + 4 * 1, max + 1u);
    }
    return (uint32_t)(uintptr_t)(sl_desc + 0x38);
}

/* the kind table's FLEX entry: SLICE tracks glide and never retrig; every other FLEX track is stock */
int sl_render(unsigned track, unsigned ping, unsigned start, unsigned end)
{
    typedef int (*render_t)(unsigned, unsigned, unsigned, unsigned);
    volatile uint16_t *fp;
    uint16_t rtrg, rtim;
    int r;
    if (track >= 8 || !signed_track(part_base(), track))
        return ((render_t)(uintptr_t)STOCK_RENDER)(track, ping, start, end);
    fp = (volatile uint16_t *)(uintptr_t)U32(FP_PTR);
    rtrg = fp[4];
    rtim = fp[5];
    {   /* MODE (RTIM's byte, locks applied): the lane's LOOP */
        unsigned m = (rtim >> 8) & 127u;
        if (m > 2u)
            m = 2u;
        if (U8(LIVE_LOOP + 72u * track) != sl_mode_loop[m])
            U8(LIVE_LOOP + 72u * track) = sl_mode_loop[m];
    }
    if (end == 16) {
        uint32_t tgt = (uint32_t)fp[0] << 8, cur = sl_cur[track];
        unsigned glid = (rtrg >> 8) & 127u;     /* 0 OFF, else the glide's time */
        if (U8(NIBBLE + track) & 16) {          /* a note starts: glide from the last one, or snap */
            if (!glid || !sl_valid[track])
                cur = tgt;
            sl_valid[track] = 1;
        }
        if (!glid) {
            cur = tgt;
        } else if (cur != tgt) {
            uint32_t m = tgt > cur ? tgt - cur : cur - tgt;
            uint32_t step = ((m >> 8) * sl_port_k[glid]) >> 8;
            if (!step)
                step = 1;
            if (step > m)
                step = m;
            cur = tgt > cur ? cur + step : cur - step;
        }
        sl_cur[track] = cur;
        fp[0] = (uint16_t)(cur >> 8);
    }
    fp[4] = 0;                                  /* no retrigs: RTRG's byte is GLID's */
    fp[5] = 0;
    r = ((render_t)(uintptr_t)STOCK_RENDER)(track, ping, start, end);
    fp[4] = rtrg;
    fp[5] = rtim;
    return r;
}
/* MACHINES' first signing of a track (both copies of the Part): SLICER's AMP HOLD starts at its
 * minimum (the first AMP byte after ATK: Part + 0x11a + 24t + 6 + 1). */
void mc_first_signed(volatile uint8_t *part, unsigned t, int client)
{
    const volatile uint8_t *s = part + SIG + 30u * t;
    (void)client;
    if (t < 8 && s[0] == 'S' && s[1] == 'L' && s[2] == 1)
        part[0x11au + 24u * t + 6u + 1u] = 0;
}

/* The UI tick (MACHINES' client tick): a SLICER track's SLIC stays ON, in the Part (both copies)
 * and in the live lane the engine plays from (PLAYBACK page 2 at 0x80000830 + 72t, SLIC slot 1, as
 * SETUP's editor writes it). With the lane OFF the track played from the sample's start, until SLIC
 * was turned off and on (build 25; the parked WIP wrote +0x24, the wrong byte). */
#define SRAM_PART  0x100a4eceu
#define LIVE_SLIC  0x80000831u      /* PLAYBACK page 2 live: 0x80000830 + 72t + slot (PARAM_PAGES.md 5b) */
void sl_mc_tick(void)
{
    uint32_t b = U32(BANK);
    volatile uint8_t *part, *sram;
    unsigned t;
    if (b < 0x40000000u || b >= 0x48000000u)
        return;
    part = part_base();
    sram = (volatile uint8_t *)(uintptr_t)(SRAM_PART + (uint32_t)(part - (volatile uint8_t *)(uintptr_t)(b + PART_OFF)));
    for (t = 0; t < 8; ++t) {
        if (!signed_track(part, t))
            continue;
        if (part[0x1e1u + 30u * t] != 1)
            part[0x1e1u + 30u * t] = 1;
        if (sram[0x1e1u + 30u * t] != 1)
            sram[0x1e1u + 30u * t] = 1;
        if (U8(LIVE_SLIC + 72u * t) != 1)
            U8(LIVE_SLIC + 72u * t) = 1;
    }
}
