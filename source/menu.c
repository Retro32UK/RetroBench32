/* SPDX-License-Identifier: GPL-3.0-or-later
   The first page: what this Amiga is, and what to do with it. Included by main.c. */
enum { G_CPU = 1, G_SOUND = 2, G_FILM = 4, G_CHIPS = 8, G_3D = 16 };
static const struct { void (*run)(void); u8 sect, group; } TESTS[] = { { t_sys, 0, G_CPU }, { t_mem, 1, G_CPU }, { t_unpack, 2, G_CPU }, { t_c2p, 3, G_CPU }, { t_roto, 4, G_CPU }, { t_fpu, 5, G_CPU }, { t_tunnel, 5, G_CPU }, { t_fire, 5, G_CPU }, { t_mix, 6, G_SOUND }, { t_mp3, 7, G_SOUND }, { t_mono, 7, G_SOUND }, { t_film, 10, G_FILM },
    { t_blit, 30, G_CHIPS }, { t_bobs, 31, G_CHIPS }, { t_vec, 32, G_CHIPS }, { t_lines, 32, G_CHIPS }, { t_plasma, 32, G_CHIPS }, { t_idle, 33, G_CHIPS }, { t_copper, 34, G_CHIPS }, { t_planes, 35, G_CHIPS }, { t_sprites, 36, G_CHIPS }, { t_parts, 40, G_CHIPS }, { t_rays, 50, G_3D }, { t_paths, 50, G_3D }, { t_scene, 50, G_3D }, { t_flat, 50, G_3D }, { t_gouraud, 50, G_3D }, { t_envmap, 50, G_3D }, { t_burn, 50, G_3D }, { t_land, 50, G_3D } };
#include "oc.c"
#include "savepage.c"
#ifdef DEBUGDISK
#include "debug.c"
#define DEMONAME "DEBUG: QUESTION THIS AMIGA"
#define DEMO debug()
#else
#define DEMONAME "PARTICLE DEMO"
#define DEMO if (options(0)) demo()
#endif
#define ITEMS (11 + (STEPS || tfold))
static void item(int i, int on) { static const char *const name[12] = { "RUN ALL TESTS", "PROCESSOR AND MEMORY", "SOUND AND MP3", "CDXL FILMS", "CUSTOM CHIPS AND PARTICLES", "RETROBENCH3D", "RESULTS", DEMONAME, "HARDWARE, CARDS AND DRIVES", "SAVE RESULTS TO DISK", "CREDITS", "PROCESSOR SPEED (OVERCLOCK)" }; int h = 8, y = (ITEMS > 11 ? 41 : 45) + i * h; box(338, y, 284, h, on ? EDGE : PANEL); txt(352, y, name[i], on ? INK : i ? SOFT : GOLD); }
static void credits(void) {
    static const struct { u8 x, y, size, c; const char *s; } L[] = { { 4, 42, 1, SOFT, "RetroBench32 was made by" }, { 4, 54, 2, GOLD, "KARL @ RETRO32" }, { 4, 82, 1, SOFT, "with thanks to THE SPAG A TEAM" }, { 4, 94, 2, INK, "MIC  *  JAMES  *  JON" }, { 4, 122, 1, SOFT, "for the TF tools and the cards that burn" }, { 4, 134, 2, HOT, "TERRIBLEFIRE HIMSELF" }, { 4, 162, 1, SOFT, "and, for the emulator Copperline," }, { 4, 174, 2, COOL, "ANDREW HUTCHINGS" }, { 4, 196, 1, SOFT, "Origin-m68k for testing, ideas and fixes," }, { 4, 208, 1, SOFT, "and everybody who sends results:  bench32.retro32.com" } }; int i;
    header("CREDITS"); panel(8, 34, 624, 188, 0); for (i = 0; i < (int)(sizeof L / sizeof *L); i++) big2(L[i].x * 8, L[i].y, L[i].s, L[i].c, L[i].size); if (tfcard) tficon(560, 130);
    txt(24, 243, "CLICK, ESC: MENU", INK); right(616, 243, "Made with Claude Code", SOFT); pagelist(1); released(); while (!(input() & (I_BACK | I_GO))) { u32 f = frames; while (frames == f) ; } released();
}
static void results(int page) {
    u32 v = frames; int e, still = 0; released(); early = 0; summary(page);
    for (;;) { u32 f = frames; while (frames == f) ; e = early | input(); early = 0; if (e & I_BACK) break; if (e & (I_GO | I_LEFT | I_RIGHT)) still = 1; else if (still || !page || frames - v < (u32)hz * 14) continue; page = (page + (e & I_LEFT ? 7 : 1)) & 7; summary(page); v = frames; }     /* they take turns until somebody chooses; the one for the photo waits */
    released();
}
static void menu(void) {
    int at = 0, i, e;
    
#ifdef DEBUGDISK
    titlepicture();
#endif
    tffind(); canglow(); /* it draws: before anything is on show */ for (;;) {
        hush(); header("RetroBench32"); spec(); if (tfcard) tficon(258, 62); panel(328, 34, 304, 109, 0); for (i = 0; i < ITEMS; i++) item(i, i == at); panel(8, 146, 624, 88, "HOW TO USE IT");
        txt(24, 168, "Choose with the mouse, joystick or cursor keys; click, fire or RETURN", SOFT); txt(24, 181, "While testing:  press ESC or hold the right button to come back", SOFT); txt(24, 194, "Results:        LEFT and RIGHT turn the pages, ESC comes back here", SOFT);
        txt(24, 221, "Thanks to TerribleFire for letting us use the TF tools", SOFT); txt(24, 209, "Karl @ Retro32   retro32.com   BBS: bbs.retro32.com port 1337", GOLD); txt(24, 243, "Version " VERSION KIND, SOFT); right(616, 243, "Made with Claude Code", SOFT); pagelist(1); released(); sputs("#MENU\r\n");
        for (;;) { u32 f = frames; while (frames == f) ; e = input(); i = at; if (e & I_UP) at = at ? at - 1 : ITEMS - 1; if (e & I_DOWN) at = at == ITEMS - 1 ? 0 : at + 1; if (i != at) { item(i, 0); item(at, 1); } if (e & I_GO) break; }
        released(); if (at == 7) { DEMO; at = 6; } else if (at == 6) results(0); else if (at == 8) results(5); else if (at == 9) saveresults(); else if (at == 10) credits(); else if (at == 11) tfspeed();
        else { int which = at ? 1 << (at - 1) : 31; paged = 0; count = 0; for (i = 0; i < (int)(sizeof TESTS / sizeof *TESTS); i++) if (TESTS[i].group & which) { sect = TESTS[i].sect; TESTS[i].run(); if (!(W16(0x16) & 0x400) || (ikeys | khit) & I_BACK) break; }
            if (which == 31 && i == sizeof TESTS / sizeof *TESTS) { u32 was = mhz; look(); unsteady = mhz + was / 20 < was || mhz > was + was / 20; mhz = was; }      /* is it still the processor that it was? */
            sputs("#DONE\r\n"); if (i == sizeof TESTS / sizeof *TESTS) results(at == 2 || at == 3 ? 3 : at == 4 ? 2 : at == 5 ? 4 : 0); }
    }
}
