/* ff12_cheatmenu.c - the cheats of the core's pause menu (hle_pack_cheats, core hle_vita_pad.c): gil and LP.
 *
 * Both live in the game's save block at 0x547F00 (the save file is a plain image of it): gil u32 at +0x08; the character
 * records at +0x2208 + i * 0x1C4 (0..5 = Vaan, Ashe, Fran, Balthier, Basch, Penelo), LP u32 at +0x190 of a record, its
 * flags at +0 (bits 0x18 = in the party: 0x1C, or 0x18 as Reks in the prologue; 0x04 alone = defined only), its level at +0x1C1. The public codes write the same words ("Max Gil" 20547F08, "Max LP"
 * 2054A298 / 2054A45C / ...). LP goes to each of the six who has joined. Called while the game is paused only.
 */
#include <stdint.h>
#include <string.h>
#include "hle.h"

#define SAVE 0x547F00u
#define GIL (SAVE + 0x08u)
#define REC(i) (SAVE + 0x2208u + (uint32_t)(i) * 0x1C4u)
#define GIL_MAX 99999999                          /* (the public codes' values) */
#define LP_MAX 99999

static void put32(uint32_t a, uint32_t v) { memcpy(hle_ram + a, &v, 4); }
static int joined(int i)
{
    const uint32_t r = REC(i);
    const uint8_t lv = gb(r + 0x1C1u);
    return (gw(r) & 0x18u) == 0x18u && gw(r + 4) == (uint32_t)i && lv >= 1 && lv <= 99 && gw(r + 0x190u) <= LP_MAX;
}
static int gil_value(void) { const uint32_t g = gw(GIL); return g <= GIL_MAX ? (int)g : -1; }
static int gil_add(int d)
{
    const int g = gil_value();
    if (g < 0 || g + d < 0 || g + d > GIL_MAX) return 0;
    put32(GIL, (uint32_t)(g + d));
    return 1;
}
/* shown: the LP of the first who has joined */
static int lp_value(void)
{
    for (int i = 0; i < 6; i++) if (joined(i)) return (int)gw(REC(i) + 0x190u);
    return -1;
}
static int lp_add(int d)                          /* everyone or no one: taking it back is exact */
{
    int n = 0;
    for (int i = 0; i < 6; i++) {
        if (!joined(i)) continue;
        const int v = (int)gw(REC(i) + 0x190u) + d;
        if (v < 0 || v > LP_MAX) return 0;
        n++;
    }
    for (int i = 0; i < 6; i++) if (joined(i)) put32(REC(i) + 0x190u, gw(REC(i) + 0x190u) + (uint32_t)d);
    return n > 0;
}
const HlePackCheat hle_pack_cheats[] = {
    {"GIL", 10000, gil_value, gil_add},
    {"LP (PARTY)", 100, lp_value, lp_add},
    {NULL, 0, NULL, NULL},
};
