/* SPDX-License-Identifier: GPL-3.0-or-later
   What is known about the Amiga from the time while there was a system: filled in by hd.c, shown by page.c */
#define MAXDRIVES 12
#define MAXBOARDS 9
#define MAXMEMS 7
enum { W_NOTASKED, W_DONE, W_PROTECTED, W_UNSURE, W_FAILED, W_NOTHERE };
struct drive { char name[10], dev[20]; u8 unit, parted, answers, wrote, fast; u32 mb, read, write; };
struct board { u16 maker; u8 product, type; u32 addr, size; };
struct mem { u32 lower, upper, free; u16 attr; };
struct known { struct drive drive[MAXDRIVES]; struct board board[MAXBOARDS]; struct mem mem[MAXMEMS]; u16 drives, boards, mems, floppies, clock, cd32, cdtv, execver, execrev, done, on; char host[40]; };
enum { ON_UNKNOWN, ON_UAE, ON_COPPERLINE, ON_PISTORM, ON_OTHER, ON_PI4000, ON_PIALL, ON_BIGMIG };       /* what gave itself away. ON_PIALL: a PiStorm that emulates the custom chips as well (AGA-Storm). ON_BIGMIG: MiSTer's BigMig, the chips in an FPGA and Emu68 as the processor */
extern struct known known;
struct where { u32 start, blocks, mask; int shift, near; }; extern struct where where[MAXDRIVES];
