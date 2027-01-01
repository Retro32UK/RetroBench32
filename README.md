# RetroBench32

> **This branch is a test build, 1.24.001.** It is here to try out what goes into 1.24. Its results are not for the world ranking, so it shows no code to scan. For the proper release go to the [main branch](https://github.com/Retro32UK/RetroBench32/tree/main).

Another Amiga benchmark app, but with added particle effects and a demo mode. Enjoy.

![Loading bar, ray tracing, path tracing and RetroBench3D](pictures/preview.png)

![TerribleFire's logo, spinning and on fire](pictures/terriblefire.png)

A bootable disk for every PAL Amiga with 1 MB and Kickstart 1.3 or newer, from the A500 to accelerated AGA machines. Works on real machines and in emulators.

## Download

| File | What it is |
|---|---|
| [RetroBench32-1.24.001-debug.adf](RetroBench32-1.24.001-debug.adf) | the test build as a bootable disk, with DEBUG: QUESTION THIS AMIGA in the place of the particle demo |
| [RetroBench32-1.24.001-debug.lha](RetroBench32-1.24.001-debug.lha) | the same as a program for your hard drive, with an icon |

## What it does

- **Processor and memory**: clock, Dhrystones and MIPS that can be compared with SysInfo 4.4, FPU, chip, fast and Kickstart memory
- **RetroBench3D**: a flight round a textured 3D logo, a steam train and a sinking liner, shaded and environment mapped rings, a voxel landscape, and a score (a stock A1200 is 100)
- **TerribleFire, burning**: the TerribleFire logo as a solid, spinning in a real-time fire that feeds on it
- **Ray tracing and path tracing**: mirrored balls round a boing ball, and a room lit by the light its walls throw back, on every Amiga from the 68000 up
- **Demo effects**: tunnel, fire, texture mapping, copper plasma, blitter lines, bobs, filled vectors, 3D particles
- **Sound and film**: 16 voice mixing, MP3 in stereo and in mono at 11 kHz, CDXL in 32 colours, HAM6 and HAM8
- **Drives**: floppy and every hard drive partition. Reading only, unless you ask for the write test
- **What is inside**: Kickstart, chips, Zorro cards, memory and drives, in the words of WhichAmiga
- **Photo page**: one QR code with every result. Scan it and join the world ranking at bench32.retro32.com
- **Overclocking**: sets the clock of TF360, TF1260 and TF4060 cards, with a warning and a stability test before the speed is yours
- **Save the results** as a text file on a disk of your own, or on the hard drive
- **Emulators, PiStorm and BigMig** are recognised, as far as they give themselves away
- **A particle demo** with its own music and up to 31 effects

![The particle effects](pictures/particle-effects.png)

![The photo page](pictures/photo-page.png)

## Starting the disk from DF1

A disk in DF1: comes after the hard drive, so the Amiga starts from the hard drive instead. With Kickstart 2.0 or newer, hold both mouse buttons while switching on, then choose **Boot Options**, **DF1**, **Use**, **Boot**. This has to be done each time, and changes nothing on the hard drive.

## From a hard drive

Unpack [RetroBench32-1.24.001-debug.lha](RetroBench32-1.24.001-debug.lha) on the Amiga and start RetroBench32 with its icon, or in the Shell. It needs about 900 KB of free memory, 256 KB of it chip memory in one piece.

- It takes over the whole Amiga: save your work first. A restart (CTRL and both Amiga keys) is the way back
- Before that, every file system is asked to write what it still has and then to stop, so that nothing is left half written
- The tests only read drives there, never write to them, because they are in use. The one thing it can write is the text file of SAVE RESULTS TO DISK, and AmigaDOS makes that. To measure writing, start from the disk

## The photo page and the ranking

![The photo page](pictures/photo-page.png)

The photo page comes up after RUN ALL TESTS, and first under RESULTS. The square is a QR code with every result, the processor, Kickstart, chips, memory, cards and drives. One photo of it is all that is needed:

- scan it with your phone: it opens https://bench32.retro32.com, the world ranking, where you type a name and send it. The results are in the link itself; they are listed only once you have sent them
- or send the photo to Karl. source/decode.py turns photos into a table

SCORE beside it is the overall score: 40 % 3D, 30 % Dhrystones, 10 % reading memory, 20 % the FPU. A processor without an FPU gets nothing for that part. Memory gives 1000 points at most. About 1000 for a 68060 with FPU at 100 MHz. It needs the results of RUN ALL TESTS. The names of your drives' partitions (up to 6 letters) and the kind of cards are in it, but nothing about you.

## Saving the results

SAVE RESULTS TO DISK writes everything that was measured to a text file:

- From the floppy: put in a formatted 880 KB AmigaDOS disk of your own (OFS or FFS). A new file is added in free blocks only, and read back. Nothing is written to a disk that is full, write protected, not validated or odd in any way, nor to the RetroBench32 disk
- From a hard drive: AmigaDOS makes the file, in the drawer RetroBench32 was started from, if there is enough space
- No file is ever replaced: they are called RetroBench32-1.txt, -2 and so on

## Overclocking a TerribleFire card

![Warning, stability test and the flame in the menu](pictures/overclock.png)

**Processor speed (overclock)** is in the menu if a TerribleFire card whose clock can be set is there: TF360 and TF1260 (products 130 and 131), 50 to 100 MHz in 11 steps (50, 58.3, 60, 62.5, 66.7, 75, 78.1, 80, 83.3, 93.8 and 100), and TF4060 (product 148), 50 to 100 MHz in 13 steps. The TerribleFire flame beside "THIS AMIGA" appears for every TerribleFire card that announces itself. Product 130 is a card with the firmware of 2021. Newer versions of cpuspeed only ask for an upgrade there; this disk sets its clock as the cpuspeed of December 2021 does, which was made for it. Cards older than that (129) are left alone.

- **We are not responsible for a "Terrible Fire" on your TerribleFire card.** Make sure that you have enough cooling and that you know what you are doing. The disk asks you to confirm this before it sets anything above 50 MHz
- The speed you choose is set at once, without steps in between, and then tested there for 20 seconds: unpacking, multiplying, dividing, the FPU if there is one, fast and chip memory, all with known results. One wrong bit, or ESC, takes it back to 50 MHz
- 20 seconds are a start, not a proof. RUN ALL TESTS afterwards is a longer one
- If it freezes, that speed is too fast: switch off and on. A reset also brings back 50 MHz
- Your drives are safe from it: once the menu is there, nothing is written to a hard drive any more. SAVE RESULTS TO DISK goes back to 50 MHz for as long as it writes to your floppy; started from a hard drive, it does not save at all after overclocking, until the next restart

What was measured before is forgotten, so that results of two speeds are never mixed, and the ranking shows such results as overclocked. The setting is gone after a reset: for your Workbench use cpuspeed from TerribleFire's own tools, https://github.com/terriblefire/tftools, which this follows. Real TF1260 cards of both kinds (products 130 and 131) are in the ranking at 100.9 MHz. The TF4060 has only been tested with an imitation of the card.

You can save after any test. Besides the results the file has the hardware, cards, memory, drives and partitions, and comparisons with other Amigas.

## If it says "INTERRUPTS THAT WENT ASTRAY"

50 or 60 times a second the picture interrupts the processor. A plain 68000 then reads a number from the end of the Kickstart ROM to know where to go. On some machines it reads a wrong one now and then, and the Amiga crashes. RetroBench32 puts it right, carries on and counts it.

The scores are still good, but something in the Amiga is not. Clean the legs of the Kickstart ROM and push it back in firmly, then try another ROM. If that does not help: Gary (Gayle in an A600), the processor and the board, above all after a leaking battery.

## Can I trust the numbers?

Check us. SysInfo and xSysInfo give different Dhrystones for the same Amiga, because each has its own test. RetroBench32 **measures both** and shows both, so you can hold it against whichever you already use. Our score and the ranking go by the SysInfo kind, as they always have; the xSysInfo kind is there only to compare.

In the same emulated Amigas, our xSysInfo figure came within about 5 % of the real xSysInfo 0.12.0. The figures, and what Dhrystones and MIPS are in the first place, are in [the n00b's guide to Amiga performance](GUIDE.md).

## Every test: what it does, why, and what it shows

Times are seconds on the screen, without preparing. More is better in every test but "Fast memory, random" and "MP3 busy".

### Processor and memory

The base for everything else. No system is running, interrupts are nearly all off, and times come from the Amiga's own timer chip.

#### Clock (MHz) (1/4 s)
- **What it does:** Counts how many plain additions the processor gets through.
- **Why:** Boards are sold by their clock, and it is the first thing that is wrong if a jumper or a crystal is.
- **What it shows:** The clock the processor really runs at. It is worked out again every time the disk starts, and after changing the speed of a TerribleFire card.

#### Dhrystones and MIPS (5 s)
- **What it does:** The mix of instructions that SysInfo 4.4 uses: copying, comparing, calling, dividing whole numbers.
- **Why:** Every Amiga owner knows these two figures, and this makes them comparable with 30 years of SysInfo screenshots.
- **What it shows:** General processor speed. It mostly fits into the cache of a 68040 or 68060, so it flatters a fast processor with slow memory: look at the memory figures as well. MIPS is the same measurement divided by 958.

#### Dhrystones 2.1 (3 s)
- **What it does:** The original Dhrystone 2.1 of 1988, doing the same work as in xSysInfo 0.12.0.
- **Why:** xSysInfo and SysInfo have different Dhrystone tests. Both are right, they use different scales. With both on the screen you can check RetroBench32 against either of them.
- **What it shows:** What xSysInfo should say about this Amiga, give or take some per cent. It is really measured, not worked out from the other figure, and it is in no score and no ranking.

#### MFLOPS (5 s)
- **What it does:** Additions and multiplications in the FPU.
- **Why:** Ray tracers and maths programs lived on the FPU.
- **What it shows:** Millions of FPU operations a second. The photo page says FAILED without an FPU, as on a 68LC040, 68LC060 or a stock A1200.

#### Chip read (3 s)
- **What it does:** The processor reads a long piece of chip memory.
- **Why:** Pictures and sound have to be in chip memory, and the processor shares it with the custom chips.
- **What it shows:** The width of the door between processor and chipset. A stock AGA machine is far ahead of an A500 here, and an accelerator cannot make it much wider.

#### Copy chip-chip, fast-chip, fast-fast (3 s each)
- **What it does:** Copies blocks from one kind of memory to the other.
- **Why:** Fast to chip is what every game and demo does that draws in fast memory and then shows the result.
- **What it shows:** If fast to chip is low, 3D on that machine is held back by this and not by its processor. With trapdoor memory (A500) the names say slow instead of fast.

#### Fast read, Fast write (3 s each)
- **What it does:** Reads and writes long pieces of fast memory, longer than any cache.
- **Why:** This is the memory your accelerator brought, and boards with the same processor differ a lot.
- **What it shows:** How well the board is made. Writing and reading can be very different.

#### Fast memory, random (2 s)
- **What it does:** Follows a chain of pointers through 64 KB in an order that no cache or burst can guess.
- **Why:** Real programs jump about in memory; long reads hide that.
- **What it shows:** The wait for one single value in nanoseconds. Less is better: the only figure in this group where that is so.

#### Fast 4 MB: read, write, random (2, 2 and 1 s)
- **What it does:** The same three with a piece of 4 MB instead of 64 KB. Only with a piece of 12 MB of fast memory free.
- **Why:** 64 KB fit into the second cache of a PiStorm's processor. 4 MB do not.
- **What it shows:** What the memory itself does when the cache cannot help. It is on the page of cards and memory.

#### Memory score
- **What it does:** Fast read, write, copy and random, and fast to chip, which counts twice, as a harmonic mean. 100 is a real 68030 at 50 MHz.
- **Why:** Memory decides a lot in games and demos, fast to chip most of all.
- **What it shows:** It is not in the overall score, so that the scores of 1.18 to 1.23 can still be compared.

#### Data cache read (2 s)
- **What it does:** Reads the same few bytes again and again (68020 or better).
- **Why:** Shows whether the cache is switched on and working.
- **What it shows:** On a 68030 or better it should be well above Fast read. If it is the same, the cache does not work on that memory. A 68020 has no data cache.

#### Kickstart ROM read (2 s)
- **What it does:** Reads the Kickstart.
- **Why:** The system spends much of its time in there.
- **What it shows:** If it is as slow as chip memory, Kickstart runs from the ROM chips. If it is as fast as fast memory, the board has copied it there.

#### Unpack (5 s)
- **What it does:** Unpacks LZ data into memory.
- **Why:** Nearly every game and demo is crunched, so this is a part of every loading time.
- **What it shows:** KB a second coming out. A good all-round figure: small steps, many decisions, much memory.

### Drives

Drives are only read, unless you ask for the write test. See Hard drives below.

#### Floppy, sequential (while loading)
- **What it does:** Times the tracks of this disk as they are loaded.
- **Why:** A tired drive or a Gotek shows here first.
- **What it shows:** A real drive that is well gives about the same figure on every Amiga. A Gotek or an emulator can differ.

#### Hard disk read (1 s a partition)
- **What it does:** Reads every partition 64 KB at a time.
- **Why:** Loading times, and whether a CompactFlash or SCSI card gives what it promises.
- **What it shows:** The fastest partition goes into the results, all of them are on the drives page. INTO on that page says which memory it was read into: chip memory holds a fast drive back. Fast memory is used if the partition's Mask allows it and the controller proves that it reaches it. Before 1.21, Amigas without AGA with only 32 bit fast memory were always read into chip memory.

### Doom and demo pictures

The processor works out a 320 x 200 picture of bytes and then turns it into the Amiga's bitplanes. AGA machines get 256 colours, OCS and ECS machines 32, so compare like with like.

#### C2P 320x200 (6 s)
- **What it does:** Only the turning into bitplanes (chunky to planar).
- **Why:** This is the extra work that a PC never had, and why Doom on an Amiga needs so much more.
- **What it shows:** The highest frame rate that any chunky game can reach on this Amiga, before it has drawn anything.

#### Texture mapping (6 s)
- **What it does:** A turning and zooming texture, then chunky to planar.
- **Why:** The inner loop of every textured game: read a point, step on, write a point.
- **What it shows:** Compare it with C2P: if the two are close, chip memory is the brake; if this is much lower, it is the processor.

#### Tunnel (5 s)
- **What it does:** Two values looked up in a big table for every point, then chunky to planar.
- **Why:** The demo classic. The table is 128 KB, so it needs memory more than calculating.
- **What it shows:** How a machine does with large tables. Boards with good random reads shine.

#### Fire (5 s)
- **What it does:** Every point becomes the average of its neighbours, over and over.
- **Why:** Blurs, glows and feedback in demos all work like this.
- **What it shows:** Reading and writing memory close together, with a little arithmetic.

#### FPU Mandelbrot (6 s)
- **What it does:** A zoom into the Mandelbrot set, calculated by the FPU.
- **Why:** MFLOPS on its own is dry; this is the same FPU doing something to look at.
- **What it shows:** How much of the FPU's speed arrives in a real loop. Without an FPU the processor works out every number itself, and it shows: many times slower.

### Custom chips

What the Blitter, Copper and sprites do. An accelerator helps little here: Amigas with the same chipset are close to each other.

#### Blitter copy (5 s)
- **What it does:** The Blitter copies picture data in chip memory.
- **Why:** Scrolling and moving large pieces on every classic game.
- **What it shows:** The Blitter's own speed. It is the same on a stock A500 and an A1200, because the Blitter never got faster.

#### Bobs a second (6 s)
- **What it does:** Shaded balls of 32 x 32 in 16 colours, with masks, as many as fit into one picture.
- **Why:** This is how Amiga games put things on the screen.
- **What it shows:** Divide it by 50 to get the number of large bobs that a game can move at full speed.

#### Filled vectors (6 s)
- **What it does:** A turning cube, its lines and filling done by the Blitter.
- **Why:** The 3D of the late eighties.
- **What it shows:** Pictures a second, never more than the screen shows.

#### Blitter lines (5 s)
- **What it does:** 128 lines a picture.
- **Why:** Wire frames and vector balls.
- **What it shows:** Lines a second. The processor prepares every line, so a faster one helps a little.

#### Copper plasma (5 s)
- **What it does:** The processor rewrites the colours of 40 x 49 blocks, which the Copper shows.
- **Why:** "Copper chunky": colour effects without any bitplanes, used in many demos.
- **What it shows:** How fast the processor can write to chip memory while the Copper is busy there.

#### Bus left: no load, Copper, planes, sprites (1 to 5 s each)
- **What it does:** The processor reads chip memory while nothing, the Copper, a full 640 x 200 screen (8 planes on AGA, 4 on others) or 88 sprites are busy.
- **Why:** On an Amiga the chips and the processor take turns at the same memory.
- **What it shows:** Compare each with "no load". What is missing is what that effect costs the processor. "Nothing at all" also sleeps for 3 seconds: that is only there to see how emulators idle.

### Sound and film

#### Mixing 16 voices (3 s)
- **What it does:** Mixes 16 instruments to 22 kHz in the processor.
- **Why:** Trackers with more than 4 channels do this all the time.
- **What it shows:** 2 x live means that it takes half of the processor while music plays; under 1 it cannot be done live.

#### MP3 decoding, MP3 busy (up to 45 s)
- **What it does:** Decodes a 128 kbit/s stereo MP3 (44.1 kHz file, played at half that rate). A machine that is fast enough plays 30 seconds of it.
- **Why:** "Can my Amiga play MP3s?" is one of the first questions about an accelerator.
- **What it shows:** Above 1 x live it can. "Busy" says how much of the processor that takes: at 47 % the other half is free for other things.

#### Mono MP3 11 kHz, Mono MP3 busy (up to 15 s)
- **What it does:** Decodes the same MP3 to one channel at 11025 Hz. A machine that is fast enough plays 10 seconds of it.
- **Why:** It is the least there is to an MP3: only the lowest quarter of the sound is worked out.
- **What it shows:** Above 1 x live the machine can play an MP3 at all, if not a good one.

#### CDXL films (2 to 7 s each)
- **What it does:** A film with sound in up to twelve sizes: 32 colours on all, HAM6 on all, HAM8 on AGA. First as fast as it goes, then at a steady 25 or 12.5 pictures a second.
- **Why:** The film format of the CDTV and CD32. It shows the largest size that is worth converting your films to.
- **What it shows:** Above 25 fps the size plays smoothly. It plays from memory, so it shows the Amiga and not the CD or hard drive; the KB/s below the picture is what your drive would have to deliver.

### Particles

#### Particles a second, at 50 fps (about 3 s a step)
- **What it does:** A turning 3D cloud that gets bigger each step, from 50 points up to 43,000 if there is memory, until it drops below 15 pictures a second.
- **Why:** Turning points in 3D and setting single dots: multiplying, table reads and chip memory all at once.
- **What it shows:** "At 50 fps" is how many particles a demo could use at full speed (60 fps on NTSC). The frame rate of the last step stays on the screen.

### RetroBench3D

Everything is drawn by the processor, 320 x 200, on every Amiga from the 68000 up. The scene, the three rings and the landscape make the score.

#### The scene (28 s)
- **What it does:** A camera flight round a 3D Retro32 logo, a steam train and a liner sinking beside the ship it hit: about 600 faces with textures and clipping.
- **Why:** The closest to a real 3D game: many small and large faces, sorting, texturing.
- **What it shows:** Average pictures a second. Every Amiga sees the same film, a slow one with fewer pictures.

#### Flat shaded ring (5 s)
- **What it does:** 400 triangles, each in one colour.
- **Why:** The cheapest way to draw 3D, as in early polygon games.
- **What it shows:** Mostly the corners: turning, sorting and setting up triangles.

#### Gouraud shaded ring (5 s)
- **What it does:** The same ring with light flowing over every triangle.
- **Why:** The look of the first 3D consoles.
- **What it shows:** Next to the flat ring: the price of working out a value for each point.

#### Environment mapped ring (5 s)
- **What it does:** The same ring, shiny, with a picture mirrored in it.
- **Why:** The "chrome" of nineties demos.
- **What it shows:** Next to Gouraud: the price of reading a texture for each point.

#### Landscape (5 s)
- **What it does:** A flight over hills made of columns (voxel space, as in Comanche).
- **Why:** A different kind of 3D, without a single triangle.
- **What it shows:** Table reads and drawing from top to bottom, which is hard on memory.

#### TerribleFire, burning (10 s)
- **What it does:** TerribleFire's logo, solid and spinning, thrown into a real-time fire: whatever is drawn burns in the next picture, and so do 72 sparks and the ground.
- **Why:** It is epic. And it puts polygons, reading and writing all over memory, and chunky to planar into one picture, as demos do.
- **What it shows:** Pictures a second for a whole effect rather than for one part of it. Not in the score, so that scores of all versions can be compared.

#### RetroBench3D score
- **What it does:** The five results against those of a stock A1200, as a harmonic mean.
- **Why:** One figure to compare Amigas with.
- **What it shows:** A stock A1200 has 100, twice as fast is 200. The harmonic mean means that one very good test cannot hide a weak one. The A1200 it is compared with was measured in an emulator (Copperline), not on a real machine.

#### Ray tracing (10 s)
- **What it does:** A boing ball and three mirrored balls over polished tiles, with shadows and up to three reflections. Coarse at first, then finer.
- **Why:** The picture that made the Amiga famous in 1986, and it took an hour then.
- **What it shows:** Rays a second. Pure calculating with whole numbers, no FPU. The way to the screen is not counted, and it is not part of the score.

#### Path tracing (10 s)
- **What it does:** A room lit by its lamp and by the light its walls throw back, one random path after the other. Noise that slowly clears.
- **Why:** How films are made today, on a computer from 1987.
- **What it shows:** Paths a second. Also whole numbers only and outside the score.

## More

Everything else, with what the percentages of the loading bar mean, the write test and how to build it, is in [README.txt](README.txt).

## Thanks

To [TerribleFire](https://github.com/terriblefire) for letting us use the TF tools: the clock of the cards is set as [tftools](https://github.com/terriblefire/tftools) does it.

To the SPAG A team: Mic, James and Jon.

To [Origin-m68k](https://github.com/Origin-m68k), for finding that hard drives were measured too slowly on ECS machines with an accelerator, and for the ideas to count AGA-Storm as an emulator, to test with 4 MB, to show the Dhrystones of xSysInfo as well and to give fast to chip more weight. Also for finding that the 4 MB test of 1.21 wrote past the end of its memory, and for the fix that is in 1.22 ([#2](https://github.com/Retro32UK/RetroBench32/pull/2)). 1.23 has more: the finer 3D score ([#3](https://github.com/Retro32UK/RetroBench32/pull/3)), the cards, memory and drives in the saved file ([#4](https://github.com/Retro32UK/RetroBench32/pull/4)), the right Agnus for an A600 with 1 MB ([#5](https://github.com/Retro32UK/RetroBench32/pull/5)), room for a clock and MFLOPS beyond 4295 ([#6](https://github.com/Retro32UK/RetroBench32/pull/6)) and 60 fps for NTSC in decode.py ([#7](https://github.com/Retro32UK/RetroBench32/pull/7)).

To Dave, Retro32's local AI model (Qwen 35b), who read the source and found that very fast drives could overrun a text buffer in the QR code.

To Andrew Hutchings for [Copperline](https://github.com/CopperlineHQ/copperline), the emulator much of the testing is done in.

## Licence

GPL-3.0-or-later. The song in the MP3 test and the logos belong to their owners; they and the licences of the parts used are listed in [README.txt](README.txt).

Karl @ Retro32, [retro32.com](https://retro32.com), BBS: bbs.retro32.com port 1337. Made with Claude Code.
