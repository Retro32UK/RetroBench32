# The n00b's guide to Amiga performance

What do all those numbers mean? No question is too silly here.

## The one-minute version

- **Is my Amiga fast?** Look at the overall score. A 68060 with FPU at 100 MHz gets about 1000.
- **Will it play Doom and demos well?** Look at the 3D score and at **Fast to chip**.
- **Is something wrong with it?** Compare it with the same processor at the same clock in the [ranking](https://bench32.retro32.com). Somewhat different is normal. Half as fast is not.

## The words

**MHz (the clock)**
How many times a second the processor's heart beats. A 68060 does far more per beat than a 68000, so only compare MHz between two of the same processor.

**MIPS**
Millions of instructions per second. It sounds exact, but nobody agrees on which instructions to count. On the Amiga it is simply the Dhrystones divided by a fixed number, so it tells you the same thing in smaller figures. The old joke: Meaningless Indication of Processor Speed.

**Dhrystones**
A small test program from 1984 that does what ordinary programs do: copy text, compare, call small routines, a little sums. The figure says how many times a second the processor gets through it. The name is a pun on Whetstone, an older test for sums with decimals. More is better.

**FPU and MFLOPS**
The FPU is the part that does sums with decimals. MFLOPS says how many millions of those it manages in a second. Ray tracers need it; most games never touch it. No FPU? Nothing is broken, many Amigas have none.

**Chip memory**
The memory that the graphics and sound chips can see. Every picture has to end up there. It is slow, and even the best accelerator cannot make it much faster.

**Fast memory**
Memory that belongs to the processor alone. For many Amigas it is the best upgrade there is: a stock A1200 gets nearly twice as fast from it.

**Slow memory**
The A500's trapdoor memory. It is called fast, but it is as slow as chip memory.

**Fast to chip**
How quickly a finished picture gets from fast memory to where the screen can show it. This often decides how smooth a game or demo is, however quick the processor may be.

**Cache**
A tiny, very quick memory inside the processor for what it used last. Small programs fit into it and fly. Big ones do not, which is why we measure memory as well.

**Random access, in ns**
How long the processor waits for one single value from somewhere in memory. The one figure here where **less is better**.

**fps**
Pictures a second. 50 is as smooth as a PAL Amiga gets, 25 is fine, under 10 is a slide show.

**C2P (chunky to planar)**
Rearranging a picture from the way 3D games draw it to the way the Amiga shows it. PCs never had to do that.

**KB/s from a drive**
How much a drive delivers in a second. 1,000 KB/s is a floppy disk's worth in under a second.

## Two kinds of Dhrystones, and why we show both

SysInfo and xSysInfo each have a Dhrystone test, but not the same one. So the same healthy Amiga gets two different figures. It is like miles and kilometres: both right, never to be mixed.

RetroBench32 1.21 measures both, one after the other:

| | What it is | What it is for |
|---|---|---|
| **Dhrystones, as SysInfo** | the mix of instructions of SysInfo 4.4 | our score and the ranking, as in every version before |
| **Dhrystones 2.1, as xSysInfo** | the original Dhrystone 2.1, built to do the same work as in xSysInfo 0.12.0 | to compare with xSysInfo. It is in no score |

The second figure is **really measured**, not worked out from the first. You can check us: run xSysInfo on the same Amiga. We did, in the same emulated machines:

| Machine (FS-UAE) | xSysInfo 0.12.0 | RetroBench32 |
|---|---|---|
| A500 Plus, 68000, chip memory only | 1,494 | 1,441 |
| A1200, stock | 3,369 | 3,191 |
| A1200 with 8 MB of fast memory | 5,753 | 5,501 |

That is within about 5 %. A few per cent are normal between two programs, or even between two runs. If yours are much further apart, please [tell us](https://github.com/Retro32UK/RetroBench32/issues).

The source of both is here for anyone to read: `source/parts.s` and `source/main.c` for ours, [`source/dhry21.c`](source/dhry21.c) for Dhrystone 2.1.
