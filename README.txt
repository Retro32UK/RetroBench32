RETROBENCH32  version 1.23
==========================
Karl @ Retro32, retro32.com                 made with Claude Code

RetroBench32-1.23.adf the whole benchmark, with the particle demo
RetroBench32-1.23.lha the same as a program for a hard drive, with an icon
particles-1.23.adf    the particle demo with music, on its own disk
host.mjs              runs a disk in a Copperline web build and times the host
source/               everything needed to build all of it

Both disks boot by themselves on a PAL Amiga with 1 MB, Kickstart 1.3 or
newer, from the A500 to accelerated AGA machines. They use a 68020 or better,
an FPU, AGA and fast RAM if they are there. No system is running during the
tests. Nothing is written to any disk or drive unless you ask for it: see
HARD DRIVES and SAVE RESULTS TO DISK below.
On an NTSC Amiga everything runs too, but the bottom lines of the pages are cut
off.

IF THE HARD DRIVE STARTS INSTEAD: a disk in DF1: comes after the hard drive. With
Kickstart 2.0 or newer, hold both mouse buttons while switching on, then choose
Boot Options, DF1, Use, Boot. This has to be done each time, and changes nothing
on the hard drive.

FROM A HARD DRIVE: unpack RetroBench32-1.23.lha on the Amiga and start RetroBench32
with its icon, or in the Shell ("RetroBench32 now" does not ask). It needs about
900 KB of free memory, 256 KB of it chip memory in one piece. It is the same
benchmark, with these differences:
  - It takes over the whole Amiga: save your work first. A restart (CTRL and both
    Amiga keys) is the way back
  - Before it takes over, every file system is asked to write what it still has
    and then to stop, so that nothing is left half written
  - The tests only read drives. To measure writing, start from the disk. The one
    thing it can write is the text file of SAVE RESULTS TO DISK
  - The floppy is not measured
For figures to compare with others, the disk is the better way: a Workbench with
many extras can leave slower memory for the program ("Program at" in the menu).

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
into it. Before the bar is there: a red message or screen means too little chip
memory in one piece, a yellow screen that the disk could not be read at all. Each
floppy drive takes some chip memory: switch off those you do not need.

EVERY TEST: WHAT IT DOES, WHY, AND WHAT IT SHOWS
Times are seconds on the screen, without preparing. More is better in every
test but "Fast memory, random" and "MP3 busy".

Processor and memory
--------------------
The base for everything else. No system is running, interrupts are nearly all
off, and times come from the Amiga's own timer chip.

Clock (MHz)  (1/4 s)
  What   Counts how many plain additions the processor gets through.
  Why    Boards are sold by their clock, and it is the first thing that is
         wrong if a jumper or a crystal is.
  Shows  The clock the processor really runs at. It is worked out again every
         time the disk starts, and after changing the speed of a TerribleFire
         card.

Dhrystones and MIPS  (5 s)
  What   The mix of instructions that SysInfo 4.4 uses: copying, comparing,
         calling, dividing whole numbers.
  Why    Every Amiga owner knows these two figures, and this makes them
         comparable with 30 years of SysInfo screenshots.
  Shows  General processor speed. It mostly fits into the cache of a 68040 or
         68060, so it flatters a fast processor with slow memory: look at the
         memory figures as well. MIPS is the same measurement divided by 958.

Dhrystones 2.1  (3 s)
  What   The original Dhrystone 2.1 of 1988, doing the same work as in
         xSysInfo 0.12.0. The gold line under SPEED.
  Why    xSysInfo and SysInfo have different Dhrystone tests. Both are right,
         they use different scales. With both on the screen you can check
         RetroBench32 against either of them.
  Shows  What xSysInfo should say about this Amiga, give or take some per
         cent. It is really measured, not worked out from the other figure,
         and it is in no score and no ranking: those go by the Dhrystones of
         SysInfo, as always. Its MIPS are the Dhrystones divided by 1757.

MFLOPS  (5 s)
  What   Additions and multiplications in the FPU.
  Why    Ray tracers and maths programs lived on the FPU.
  Shows  Millions of FPU operations a second. The photo page says FAILED
         without an FPU, as on a 68LC040, 68LC060 or a stock A1200.

Chip read  (3 s)
  What   The processor reads a long piece of chip memory.
  Why    Pictures and sound have to be in chip memory, and the processor
         shares it with the custom chips.
  Shows  The width of the door between processor and chipset. A stock AGA
         machine is far ahead of an A500 here, and an accelerator cannot make
         it much wider.

Copy chip-chip, fast-chip, fast-fast  (3 s each)
  What   Copies blocks from one kind of memory to the other.
  Why    Fast to chip is what every game and demo does that draws in fast
         memory and then shows the result.
  Shows  If fast to chip is low, 3D on that machine is held back by this and
         not by its processor. With trapdoor memory (A500) the names say slow
         instead of fast.

Fast read, Fast write  (3 s each)
  What   Reads and writes long pieces of fast memory, longer than any cache.
  Why    This is the memory your accelerator brought, and boards with the same
         processor differ a lot.
  Shows  How well the board is made. Writing and reading can be very
         different.

Fast memory, random  (2 s)
  What   Follows a chain of pointers through 64 KB in an order that no cache
         or burst can guess.
  Why    Real programs jump about in memory; long reads hide that.
  Shows  The wait for one single value in nanoseconds. Less is better: the
         only figure in this group where that is so.

Fast 4 MB: read, write, random  (2, 2 and 1 s)
  What   The same three with a piece of 4 MB instead of 64 KB. Only with a
         piece of 12 MB of fast memory free.
  Why    64 KB fit into the second cache of a PiStorm's processor. 4 MB do not.
  Shows  What the memory itself does when the cache cannot help. On a real
         68030, 68040 or 68060 it should be much like the figures above. It is
         on the page of cards and memory.

Memory score
  What   Fast read, write, copy and random, and fast to chip, which counts
         twice. A harmonic mean: one very good figure cannot hide a bad one.
  Why    Memory decides a lot in games and demos, fast to chip most of all.
  Shows  100 is a real 68030 at 50 MHz, an accelerator in an Amiga 2000. It
         needs fast or slow memory, is on the page of cards and memory, and is
         not in the overall score, so that the scores of 1.18 to 1.23 can still
         be compared.

Data cache read  (2 s)
  What   Reads the same few bytes again and again (68020 or better).
  Why    Shows whether the cache is switched on and working.
  Shows  On a 68030 or better it should be well above Fast read. If it is the
         same, the cache does not work on that memory. A 68020 has no data
         cache.

Kickstart ROM read  (2 s)
  What   Reads the Kickstart.
  Why    The system spends much of its time in there.
  Shows  If it is as slow as chip memory, Kickstart runs from the ROM chips.
         If it is as fast as fast memory, the board has copied it there.

Unpack  (5 s)
  What   Unpacks LZ data into memory.
  Why    Nearly every game and demo is crunched, so this is a part of every
         loading time.
  Shows  KB a second coming out. A good all-round figure: small steps, many
         decisions, much memory.

Drives
------
Drives are only read, unless you ask for the write test. See Hard drives
below.

Floppy, sequential  (while loading)
  What   Times the tracks of this disk as they are loaded.
  Why    A tired drive or a Gotek shows here first.
  Shows  A real drive that is well gives about the same figure on every Amiga.
         A Gotek or an emulator can differ.

Hard disk read  (1 s a partition)
  What   Reads every partition 64 KB at a time.
  Why    Loading times, and whether a CompactFlash or SCSI card gives what it
         promises.
  Shows  The fastest partition goes into the results, all of them are on the
         drives page.
         INTO on that page says which memory it was read into. If it says chip,
         chip memory holds a fast drive back. Fast memory is used if the Mask of
         the partition allows it (HDToolBox: 0x7FFFFFFE, not 0xFFFFFF) and the
         controller proves that it reaches it: one piece is read both ways and
         compared before anything is measured. Before version 1.21 every Amiga
         without AGA with only 32 bit fast memory was read into chip memory.

Doom and demo pictures
----------------------
The processor works out a 320 x 200 picture of bytes and then turns it into
the Amiga's bitplanes. AGA machines get 256 colours, OCS and ECS machines 32,
so compare like with like.

C2P 320x200  (6 s)
  What   Only the turning into bitplanes (chunky to planar).
  Why    This is the extra work that a PC never had, and why Doom on an Amiga
         needs so much more.
  Shows  The highest frame rate that any chunky game can reach on this Amiga,
         before it has drawn anything.

Texture mapping  (6 s)
  What   A turning and zooming texture, then chunky to planar.
  Why    The inner loop of every textured game: read a point, step on, write a
         point.
  Shows  Compare it with C2P: if the two are close, chip memory is the brake;
         if this is much lower, it is the processor.

Tunnel  (5 s)
  What   Two values looked up in a big table for every point, then chunky to
         planar.
  Why    The demo classic. The table is 128 KB, so it needs memory more than
         calculating.
  Shows  How a machine does with large tables. Boards with good random reads
         shine.

Fire  (5 s)
  What   Every point becomes the average of its neighbours, over and over.
  Why    Blurs, glows and feedback in demos all work like this.
  Shows  Reading and writing memory close together, with a little arithmetic.

FPU Mandelbrot  (6 s)
  What   A zoom into the Mandelbrot set, calculated by the FPU.
  Why    MFLOPS on its own is dry; this is the same FPU doing something to
         look at.
  Shows  How much of the FPU's speed arrives in a real loop. Without an FPU
         the processor works out every number itself, and it shows: many times
         slower.

Custom chips
------------
What the Blitter, Copper and sprites do. An accelerator helps little here:
Amigas with the same chipset are close to each other.

Blitter copy  (5 s)
  What   The Blitter copies picture data in chip memory.
  Why    Scrolling and moving large pieces on every classic game.
  Shows  The Blitter's own speed. It is the same on a stock A500 and an A1200,
         because the Blitter never got faster.

Bobs a second  (6 s)
  What   Shaded balls of 32 x 32 in 16 colours, with masks, as many as fit
         into one picture.
  Why    This is how Amiga games put things on the screen.
  Shows  Divide it by 50 to get the number of large bobs that a game can move
         at full speed.

Filled vectors  (6 s)
  What   A turning cube, its lines and filling done by the Blitter.
  Why    The 3D of the late eighties.
  Shows  Pictures a second, never more than the screen shows.

Blitter lines  (5 s)
  What   128 lines a picture.
  Why    Wire frames and vector balls.
  Shows  Lines a second. The processor prepares every line, so a faster one
         helps a little.

Copper plasma  (5 s)
  What   The processor rewrites the colours of 40 x 49 blocks, which the
         Copper shows.
  Why    "Copper chunky": colour effects without any bitplanes, used in many
         demos.
  Shows  How fast the processor can write to chip memory while the Copper is
         busy there.

Bus left: no load, Copper, planes, sprites  (1 to 5 s each)
  What   The processor reads chip memory while nothing, the Copper, a full 640
         x 200 screen (8 planes on AGA, 4 on others) or 88 sprites are busy.
  Why    On an Amiga the chips and the processor take turns at the same
         memory.
  Shows  Compare each with "no load". What is missing is what that effect
         costs the processor. "Nothing at all" also sleeps for 3 seconds: that
         is only there to see how emulators idle.

Sound and film
--------------

Mixing 16 voices  (3 s)
  What   Mixes 16 instruments to 22 kHz in the processor.
  Why    Trackers with more than 4 channels do this all the time.
  Shows  2 x live means that it takes half of the processor while music plays;
         under 1 it cannot be done live.

MP3 decoding, MP3 busy  (up to 45 s)
  What   Decodes a 128 kbit/s stereo MP3 (44.1 kHz file, played at half that
         rate). A machine that is fast enough plays 30 seconds of it.
  Why    "Can my Amiga play MP3s?" is one of the first questions about an
         accelerator.
  Shows  Above 1 x live it can. "Busy" says how much of the processor that
         takes: at 47 % the other half is free for other things.

Mono MP3 11 kHz, Mono MP3 busy  (up to 15 s)
  What   Decodes the same MP3 to one channel at 11025 Hz. A machine that is
         fast enough plays 10 seconds of it.
  Why    It is the least there is to an MP3: only the lowest quarter of the
         sound is worked out.
  Shows  Above 1 x live the machine can play an MP3 at all, if not a good one.

CDXL films  (2 to 7 s each)
  What   A film with sound in up to twelve sizes: 32 colours on all, HAM6 on
         all, HAM8 on AGA. First as fast as it goes, then at a steady 25 or
         12.5 pictures a second.
  Why    The film format of the CDTV and CD32. It shows the largest size that
         is worth converting your films to.
  Shows  Above 25 fps the size plays smoothly. It plays from memory, so it
         shows the Amiga and not the CD or hard drive; the KB/s below the
         picture is what your drive would have to deliver.

Particles
---------

Particles a second, at 50 fps  (about 3 s a step)
  What   A turning 3D cloud that gets bigger each step, from 50 points up to
         43,000 if there is memory, until it drops below 15 pictures a second.
  Why    Turning points in 3D and setting single dots: multiplying, table
         reads and chip memory all at once.
  Shows  "At 50 fps" is how many particles a demo could use at full speed (60
         fps on NTSC). The frame rate of the last step stays on the screen.

RetroBench3D
------------
Everything is drawn by the processor, 320 x 200, on every Amiga from the 68000
up. The scene, the three rings and the landscape make the score.

The scene  (28 s)
  What   A camera flight round a 3D Retro32 logo, a steam train and a liner
         sinking beside the ship it hit: about 600 faces with textures and
         clipping.
  Why    The closest to a real 3D game: many small and large faces, sorting,
         texturing.
  Shows  Average pictures a second. Every Amiga sees the same film, a slow one
         with fewer pictures.

Flat shaded ring  (5 s)
  What   400 triangles, each in one colour.
  Why    The cheapest way to draw 3D, as in early polygon games.
  Shows  Mostly the corners: turning, sorting and setting up triangles.

Gouraud shaded ring  (5 s)
  What   The same ring with light flowing over every triangle.
  Why    The look of the first 3D consoles.
  Shows  Next to the flat ring: the price of working out a value for each
         point.

Environment mapped ring  (5 s)
  What   The same ring, shiny, with a picture mirrored in it.
  Why    The "chrome" of nineties demos.
  Shows  Next to Gouraud: the price of reading a texture for each point.

Landscape  (5 s)
  What   A flight over hills made of columns (voxel space, as in Comanche).
  Why    A different kind of 3D, without a single triangle.
  Shows  Table reads and drawing from top to bottom, which is hard on memory.

TerribleFire, burning  (10 s)
  What   TerribleFire's logo, solid and spinning, thrown into a real-time
         fire: whatever is drawn burns in the next picture, and so do 72
         sparks and the ground.
  Why    It is epic. And it puts polygons, reading and writing all over
         memory, and chunky to planar into one picture, as demos do.
  Shows  Pictures a second for a whole effect rather than for one part of it.
         Not in the score, so that scores of all versions can be compared.

RetroBench3D score
  What   The five results against those of a stock A1200, as a harmonic mean.
  Why    One figure to compare Amigas with.
  Shows  A stock A1200 has 100, twice as fast is 200. The harmonic mean means
         that one very good test cannot hide a weak one. The A1200 it is
         compared with was measured in an emulator (Copperline), not on a real
         machine.

Ray tracing  (10 s)
  What   A boing ball and three mirrored balls over polished tiles, with
         shadows and up to three reflections. Coarse at first, then finer.
  Why    The picture that made the Amiga famous in 1986, and it took an hour
         then.
  Shows  Rays a second. Pure calculating with whole numbers, no FPU. The way
         to the screen is not counted, and it is not part of the score.

Path tracing  (10 s)
  What   A room lit by its lamp and by the light its walls throw back, one
         random path after the other. Noise that slowly clears.
  Why    How films are made today, on a computer from 1987.
  Shows  Paths a second. Also whole numbers only and outside the score.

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

THE PHOTO PAGE comes up after RUN ALL TESTS, and first under RESULTS. The square
is a QR code with every result, the processor, Kickstart, chips, memory, cards
and drives. One photo of it is all that is needed:
  - scan it with your phone: it opens https://bench32.retro32.com, the world
    ranking, where you type a name and send it. The results are in the link
    itself; they are listed only once you have sent them
  - or send the photo to Karl. source/decode.py turns photos into a table
SCORE beside it is the overall score: 40 % 3D, 30 % Dhrystones, 10 % reading
memory, 20 % the FPU. A processor without an FPU gets nothing for that part.
Memory gives 1000 points at most. About 1000 for a 68060 with FPU at 100 MHz. It needs the results of RUN ALL TESTS.
The names of your drives' partitions (up to 6 letters) and the kind of cards are
in it, but nothing about you.

SAVE RESULTS TO DISK writes everything that was measured to a text file:
  - From the floppy: put in a formatted 880 KB AmigaDOS disk of your own (OFS or
    FFS). A new file is added in free blocks only, and read back. Nothing is
    written to a disk that is full, write protected, not validated or odd in any
    way, nor to the RetroBench32 disk
  - From a hard drive: AmigaDOS makes the file, in the drawer RetroBench32 was
    started from, if there is enough space
  - No file is ever replaced: they are called RetroBench32-1.txt, -2 and so on

PROCESSOR SPEED (OVERCLOCK) is in the menu if a TerribleFire card whose clock can
be set is there: TF360 and TF1260 (products 130 and 131), 50 to 100 MHz in 11
steps (50, 58.3, 60, 62.5, 66.7, 75, 78.1, 80, 83.3, 93.8 and 100), and TF4060
(product 148), 50 to 100 MHz in 13 steps. The TerribleFire flame beside
"THIS AMIGA" appears for every TerribleFire card that announces itself.
Product 130 is a card with the firmware of 2021. Newer versions of cpuspeed only
ask for an upgrade there; this disk sets its clock as the cpuspeed of December
2021 does, which was made for it. Cards older than that (129) are left alone.
  - WE ARE NOT RESPONSIBLE FOR A "TERRIBLE FIRE" ON YOUR TERRIBLEFIRE CARD. Make
    sure that you have enough cooling and that you know what you are doing. The
    disk asks you to confirm this before it sets anything above 50 MHz
  - The speed you choose is set at once, without steps in between, and then tested
    there for 20 seconds: unpacking, multiplying, dividing, the FPU if there is
    one, fast and chip memory, all with known results. One wrong bit, or ESC,
    takes it back to 50 MHz
  - 20 seconds are a start, not a proof. RUN ALL TESTS afterwards is a longer one
  - If it freezes, that speed is too fast: switch off and on. A reset also brings
    back 50 MHz
  - Your drives are safe from it: once the menu is there, nothing is written to a
    hard drive any more. SAVE RESULTS TO DISK goes back to 50 MHz for as long as
    it writes to your floppy; started from a hard drive, it does not save at all
    after overclocking, until the next restart
What was measured before is forgotten, so that results of two speeds are never
mixed, and the ranking shows such results as overclocked. The setting is gone
after a reset: for your Workbench use cpuspeed from TerribleFire's own tools,
https://github.com/terriblefire/tftools, which this follows.
Real TF1260 cards of both kinds (products 130 and 131) are in the ranking at 100.9
MHz. The TF4060 has only been tested with an imitation of the card.

THE RESULTS are eight pages: the photo page; the machine and its
Dhrystones; all figures; CDXL and MP3; the RetroBench3D score, with the system,
processor, memory and cards it was measured on; the hardware, in the words and
the order of WhichAmiga 1.3.3;
cards and memory; hard drives. The last three are also in the menu. LEFT and
RIGHT, a click or fire turn the pages; right button or ESC
goes back to the menu. Left alone they take turns, but the photo page stays.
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

IF IT SAYS "INTERRUPTS THAT WENT ASTRAY"
50 or 60 times a second the picture interrupts the processor. A plain 68000 then
reads a number from the end of the Kickstart ROM to know where to go. On some
machines it reads a wrong one now and then, and the Amiga crashes. RetroBench32
puts it right, carries on and counts it. The scores are still good, but
something in the Amiga is not. Clean the legs of the Kickstart ROM and push it
back in firmly, then try another ROM. If that does not help: Gary (Gayle in an
A600), the processor and the board, above all after a leaking battery.

THE PARTICLE DEMO
Effect             all, one after the other, or one to begin with
Change             every 5, 10, 20, 30 or 60 seconds, or only on a click
Music              on, off: a slow chillhop beat, 75 to the minute. A 68040, 68060 or
                   fast 68030 mixes it in stereo, the sound chip plays it on others
Pictures           as suits the machine, 50 a second, or 17 with more particles
Show info          off, FPS, or name, number of particles and FPS
Mouse, joystick or cursor keys choose. The particles disk begins by itself after
8 seconds. During the show:
  click, fire, SPACE                    next effect
  F                                     show info
  right button, ESC, fire held for 1 s  back
A fast AGA Amiga with fast RAM gets glowing light in 256 shades and 31
effects, all others dots and 28 effects. The number of particles goes up until
the machine is full.
DANCE TO THE BEAT and MIC'S PARTICLE EFFECTS follow the music note by note: the
bass drum, the snare, the hi-hat, the bass, the chords and the tune each move
something else. They do so with the music off, too.

THE SERIAL PORT
9600 baud, 8N1; one line each, so that a script can read it:
#M machine    #S a test begins    #R name: value unit    #E it ends
#W hardware    #Q the text of the QR code    #O speed set
#B card maker/product size    #H drive
#MENU it waits for a choice    #DONE    #CRASH at address

FOR EMULATORS
The Amiga's own figures say whether the timing is right; they do not say how
fast the emulator is. host.mjs does: it prints how long the host needed for a
picture in every test. For example:
  node host.mjs pkg A1200 kick31.rom RetroBench32-1.23.adf
FLOPPY=800 in the environment loads faster (the Floppy figure is then not a
real one). You need your own Kickstart; none is included.

BUILDING
  cd source && python3 build.py
needs gcc-m68k-linux-gnu, gcc, python3 with numpy and Pillow, and ffmpeg.

THANKS
to TerribleFire (S. J. Leary) for letting us use the TF tools. How the clock
of the cards is set follows cpuspeed in github.com/terriblefire/tftools (GPL-2.0).
to Origin-m68k for finding that hard drives were measured too slowly on ECS
machines with an accelerator, and for the ideas to count AGA-Storm as an
emulator, to test with 4 MB, to show the Dhrystones of xSysInfo as well and to
give fast to chip more weight. Also for finding that the 4 MB test of 1.21 wrote
past the end of its memory, and for the fix that is in 1.22. 1.23 has more
of his: the finer 3D score, the cards, memory and drives in the saved file, and
the finding that looking at the clock too often made a PiStorm seem slower, room
for a clock beyond 4295 MHz, and the right Agnus for an A600 with 1 MB.
to Dave, Retro32's local AI model (Qwen 35b), who read the source and found that
very fast drives could overrun a text buffer in the QR code.

LICENCES The benchmark is GPL-3.0-or-later (LICENSE.txt). source/ext/libmad is
Underbit's MPEG audio decoder, GPL-2.0-or-later. font8x8_basic.h is in the
public domain. The names of the cards are from identify.library by Richard
Koerber, LGPL-3.0 (source/ext/ID_Database.s, its licence beside it). Dhrystone
2.1 (source/dhry21.c) is by Reinhold P. Weicker, in the form it has in
xSysInfo. How the chips are told apart follows xSysInfo by Stefan Reinauer
(BSD-2-Clause, notice at the end). The film was made by source/assets.py, the
demo's music by source/lofi.py and lofi.c; use the film, the music and its
sounds as you like. Not under the GPL: 30 seconds of the song "Only Amiga Makes
It Possible" on RetroBench32-1.23.adf (only the MP3 test plays it), and the names
and logos of Retro32, SPAG (Stamford Peterborough Amiga Group,
spagamiga.co.uk), Nivrig Games, TerribleFire, Amiga Addict, NetSupport, 247
Connect, JMC and Claude (Anthropic). They belong to their owners. The name and
logo of OutRun belong to Sega; the road and the car are drawn anew. The song is
not in source/: put any MP3 (44.1 kHz stereo, 128 kbit/s, over 60 seconds)
there as song.mp3, or the disk is built with its own tune.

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
