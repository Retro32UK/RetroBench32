RETROBENCH32  version 1.12
==========================
Karl @ Retro32, retro32.com                 made with Claude Code

RetroBench32.adf      the whole benchmark, with the particle demo
particles.adf         the particle demo with music, on its own disk
host.mjs              runs a disk in a Copperline web build and times the host
source/               everything needed to build both disks

Both disks boot by themselves on a PAL Amiga with 1 MB, Kickstart 1.3 or
newer, from the A500 to accelerated AGA machines. They use a 68020 or better,
an FPU, AGA and fast RAM if they are there. No system is running during the
tests. The floppy is never written to, and hard drives only if you ask for it: see
HARD DRIVES below.
On an NTSC Amiga everything runs too, but the bottom lines of the pages are cut
off.

LOADING takes about half a minute from a real drive. A bar that particles fly
to, a percentage and a line of text say how far it is:
    0          looking for memory
    1 to 89    loading the program, the data and the music, and unpacking
   90          preparing the program
   92          looking at cards and hard drives, while the system still runs
   94          the system is switched off
   95, 96      setting up the machine, and the processor
   97          the program starts
   98          timing the processor
   99          listing what is in this Amiga
If it stops, the screen says at how many per cent and why: how much memory was
missing, the track and side that could not be read, or the number of the
processor's fault and where. A picture of that is all that is needed to look
into it. Before the bar is there: a red screen means no chip memory, a yellow one
that the disk could not be read at all.

THE TESTS
Floppy             reading tracks one after another
Processor          clock; Dhrystones and MIPS with the same mix of
                   instructions as SysInfo 4.4, so that the two can be compared
FPU                MFLOPS and a Mandelbrot, only with an FPU
Memory             reading chip RAM; copies chip-chip, fast-chip, fast-fast
                   fast RAM: reading, writing, random reads in nanoseconds,
                   and reading out of the cache; reading the Kickstart ROM
                   (as fast as fast RAM if it has been copied there)
Hard disk          the fastest of the drives, see HARD DRIVES
Unpack             LZ data, as every crunched game does
C2P 320x200        chunky to 8 planes (Doom and friends)
Texture mapping    a rotating, zooming texture
Tunnel             every point looked up in a table, then chunky to planar
Fire               a blur that feeds on itself, then chunky to planar
Mixing 16 voices   software mixing; 1 x live is just fast enough
MP3                44.1 kHz stereo, 128 kbit/s. First how many times faster
                   than live it is decoded; a machine that can do it then
                   plays 30 seconds and says how busy the processor was
CDXL               a film with sound, as fast as it goes and then at a steady
                   25 or 12.5 fps with the processor load. It is played from
                   memory: the speed of the playing, not of a CD or hard disk
   32 colours      160x96  320x200  320x240     (five planes, OCS and up)
   HAM6            160x96  176x144  320x136  320x200  320x240
   HAM8            160x96  320x136  320x200  320x240     (AGA)
Blitter copy, bobs, filled vectors, blitter lines
Copper plasma      40 x 49 colours rewritten by the processor (copper chunky)
Bus left           what the processor still gets while the Copper, 8 planes
                   (or hires on OCS and ECS) or sprites are busy
Particles          a 3D cloud that grows with each run. The frame rate of the last
                   run stays on the screen

RetroBench3D       everything is drawn by the processor, 320 x 200
   The scene       28 seconds round a 3D Retro32 logo, a steam train and a liner
                   that sinks beside the ship it hit: about 600 faces, textures,
                   clipping. Every Amiga sees the same film, a slow one with
                   fewer pictures
   The ring        400 triangles, flat, Gouraud shaded and environment mapped
   Landscape       a flight over hills (voxel space)
   Ray tracing     a ball and three mirrors over polished tiles, with shadows and
                   up to three reflections: first coarse, then finer
   Path tracing    a room lit by its lamp and by the light that the walls throw
                   back, one random path after the other
                   Both use whole numbers only, no FPU, and time the tracing
                   without the way to the screen. They are not in the score,
                   so that it can be compared with that of 1.11
   The score       from the scene, the three rings and the landscape (harmonic
                   mean): an A1200 as it was sold has 100. The A1200 and the A500
                   it is compared with were measured in an emulator (Copperline),
                   not on real machines

HARD DRIVES
If there are any, a page comes up while the system is still running. Every
partition that is not on a floppy is read for a second, 64 KB at a time.
Just wait, or press the left button, and nothing is written at all.
Hold the RIGHT button for two seconds to have writing measured too:
  - what is written is exactly what was just read from the same place. It is
    read twice first, and left alone if the two differ
  - it is read back and compared afterwards
  - it goes past the file system: no files are made, no free space is needed,
    a full drive is as good as an empty one
  - drives without partitions, write-protected ones and partitions under 4 MB
    are only read
Do not switch off or reset while it says WRITING: as with any writing, a drive
that loses its power in the middle can damage the block it is at. As always, have
a backup of what you cannot lose.

THE MENU comes first: nothing runs until you choose it, all tests or one group.
Choose with the mouse, joystick or cursor keys; click, fire or RETURN starts.
While testing, press ESC or hold the right mouse button to come back to the
menu when that test is over.
Fire held while the disk starts goes straight to the particle demo.

THE RESULTS are seven pages: the machine and its Dhrystones; all figures; CDXL
and MP3; the RetroBench3D score, with the system, processor, memory and cards it
was measured on; the hardware, in the words and the order of WhichAmiga 1.3.3;
cards and memory; hard drives. The last three are also in the menu. LEFT and
RIGHT, a click or fire turn the pages; right button or ESC
goes back to the menu. Left alone they take turns.
The Dhrystones of the other Amigas are those that SysInfo 4.4 lists for real
machines.
Only cards that announce themselves (AUTOCONFIG) can be listed. Many accelerators
and trapdoor memories do not: what they bring is under MEMORY.
The model is worked out from the chips. An A500, A1000 and A2000 with the same
chips cannot be told apart.
"Program at" says which memory the benchmark runs in; Kickstart chooses it.
"slow" (the A500's trapdoor) and "chip" hold a fast processor back.
"Data cache" says whether a 68030 or better reads the same few bytes faster
than a long piece of fast memory. "no effect" on a real machine means that the
cache is not working on that memory.

THE PARTICLE DEMO
Effect             all, one after the other, or one to begin with
Change             every 5, 10, 20, 30 or 60 seconds, or only on a click
Music              on, off: a slow chillhop beat, 75 to the minute. A 68040, 68060 or
                   fast 68030 mixes it in stereo, the sound chip plays it on others
Pictures           as suits the machine, 50 a second, or 17 with more particles
Show info          off, FPS, or name, number of particles and FPS
Mouse, joystick or cursor keys choose. particles.adf begins by itself after
8 seconds. During the show:
  click, fire, SPACE                    next effect
  F                                     show info
  right button, ESC, fire held for 1 s  back
A fast AGA Amiga with fast RAM gets glowing light in 256 shades and 29
effects, all others dots and 26 effects. The number of particles goes up until
the machine is full.
DANCE TO THE BEAT and MIC'S PARTICLE EFFECTS follow the music note by note: the
bass drum, the snare, the hi-hat, the bass, the chords and the tune each move
something else. They do so with the music off, too.

THE SERIAL PORT
9600 baud, 8N1; one line each, so that a script can read it:
#M machine    #S a test begins    #R name: value unit    #E it ends
#W hardware    #B card maker/product size    #H drive
#MENU it waits for a choice    #DONE    #CRASH at address

FOR EMULATORS
The Amiga's own figures say whether the timing is right; they do not say how
fast the emulator is. host.mjs does: it prints how long the host needed for a
picture in every test. For example:
  node host.mjs pkg A1200 kick31.rom RetroBench32.adf
FLOPPY=800 in the environment loads faster (the Floppy figure is then not a
real one). You need your own Kickstart; none is included.

BUILDING
  cd source && python3 build.py
needs gcc-m68k-linux-gnu, gcc, python3 with numpy and Pillow, and ffmpeg.

LICENCES
The benchmark is GPL-3.0-or-later (LICENSE.txt). source/ext/libmad is
Underbit's MPEG audio decoder, GPL-2.0-or-later. font8x8_basic.h is in the
public domain. The names of the cards are from identify.library by Richard
Koerber, LGPL-3.0 (source/ext/ID_Database.s, its licence beside it). How the
chips are told apart follows xSysInfo by Stefan Reinauer (BSD-2-Clause, notice
at the end). The film was made by source/assets.py, the demo's music by
source/lofi.py and lofi.c; use the film, the music and its sounds as you like.
Not under the GPL: 30 seconds of the song "Only Amiga Makes It Possible" on
RetroBench32.adf (only the MP3 test plays it), and the names and logos of
Retro32, SPAG (Stamford Peterborough Amiga Group, spagamiga.co.uk), Nivrig
Games, Amiga Addict, NetSupport, 247 Connect, JMC and Claude (Anthropic). They
belong to their owners. The name and logo of OutRun belong to Sega;
the road and the car are drawn anew. The song is not in
source/: put any MP3 (44.1 kHz stereo, 128 kbit/s, over 60 seconds) there as
song.mp3, or the disk is built with its own tune.

xSysInfo:
BSD 2-Clause License

Copyright (c) 2025, xsysinfo contributors
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
