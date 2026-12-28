| SPDX-License-Identifier: GPL-3.0-or-later
| Boot block: loads the program and its data to any memory, relocates it and starts it without the system.
| Two colours, the upper and the lower half of the screen, say how far it is (see the README):
|   what is loaded / from black to white    blue: the program   green: the data   violet: the song or tune
|   cyan / blue: unpacking   / green: looking at cards and drives   / violet: the system is gone   / white: the program starts
|   red / no memory for it   (all red: no chip memory)              yellow / cannot be read from the disk
	.macro	two top bottom
	move.l	#\top*65536+\bottom,%d0
	bsr	colours
	.endm
	.text
	.ascii	"DOS\0"
	.long	0
	.long	880
start:	move.l	%a1,%a4				| the disk's IO request
	moveq	#0,%d6				| the lower half gets brighter with every piece that is loaded
	sub.l	%a3,%a3				| the colour of what is worked on
	lea	-72(%sp),%sp
	move.l	%sp,%a5				| struct boot: chip assets fast fastsize attn lines bytes main
	moveq	#0,%d0
	move.w	296(%a6),%d0
	move.l	%d0,16(%a5)
	clr.l	44(%a5)				| song, its size, free chip, free fast, whether chip memory can be set to be written faster
	moveq	#2,%d1
	jsr	-216(%a6)			| AvailMem
	move.l	%d0,36(%a5)
	moveq	#4,%d1
	jsr	-216(%a6)
	move.l	%d0,40(%a5)
	clr.l	32(%a5)
	move.l	#CHIPSIZE+16,%d0
	move.l	#0x10002,%d1
	bsr	alloc
	move.l	%d0,(%a5)
	move.w	#0x00f,%a3
	move.l	#MAINSIZE+16,%d0
	move.l	#0x10000,%d1
	bsr	alloc
	move.l	%d0,28(%a5)
	move.w	#0x0c0,%a3
	move.l	#ASSETSIZE+16,%d0
	move.l	#0x10000,%d1
	bsr	alloc
	move.l	%d0,4(%a5)
	move.l	#SONGSIZE,%d5			| 30 seconds of music, or fewer, or none
6:	move.l	%d5,%d0
	addq.l	#8,%d0
	move.l	#0x10000,%d1
	jsr	-198(%a6)
	addq.l	#7,%d0
	and.w	#0xfff8,%d0
	move.l	%d0,48(%a5)
	bne.s	7f
	cmp.l	#SONGLESS,%d5			| (or only the tune and the beginning of the song)
	beq.s	5f
	move.l	#SONGLESS,%d5
	bra.s	6b
5:	moveq	#0,%d5
7:	move.l	%d5,32(%a5)
	clr.l	8(%a5)				| a piece of memory that is not chip memory, if there is any
	clr.l	12(%a5)
	move.l	#2097152,%d5			| 2 MB, or less
3:	move.l	%d5,%d0
	moveq	#4,%d1
	jsr	-198(%a6)
	tst.l	%d0
	beq.s	4f
	move.l	%d0,8(%a5)
	move.l	%d5,12(%a5)
	bra.s	1f
4:	lsr.l	#1,%d5
	cmp.l	#65536,%d5
	bcc.s	3b
1:	move.w	#0x0c00,0xdff106
	move.w	#0x00f,%a3
	move.l	(%a5),%a2			| the program is packed: by way of the upper part of the chip memory
	add.l	#65536,%a2
	move.l	#1024,%d2
	move.l	#MAINLOAD,%d3
	bsr	load
	two	0x0cc,0x00f
	move.l	(%a5),%a0
	add.l	#65536,%a0
	move.l	28(%a5),%a1
	bsr	unpack
	move.w	#0x0c0,%a3
	bsr	lines				| the data is long enough to time the drive
	move.l	%d0,%d7
	move.l	4(%a5),%a2
	move.l	#1024+MAINLOAD,%d2
	move.l	#ASSETSIZE,%d3
	bsr	load
	bsr	lines
	sub.l	%d7,%d0
	and.l	#0xffffff,%d0
	move.l	%d0,20(%a5)
	move.l	#ASSETSIZE,24(%a5)
	move.l	#1024+MAINLOAD+ASSETSIZE,%d2
	move.l	48(%a5),%a2
	move.l	32(%a5),%d3
	beq.s	1f
	move.w	#0xc0c,%a3
	bsr	load
1:	two	0x0cc,0x0c0
	move.l	%a4,%a1
	move.w	#9,28(%a1)
	clr.l	36(%a1)
	jsr	-456(%a6)
	.ifdef	HD
2:	move.l	28(%a5),%a1			| relocate
	move.l	%a1,%d1
	move.l	%a1,%a0
	add.l	#IMAGESIZE,%a0
3:	moveq	#0,%d0
	move.w	(%a0)+,%d0
	beq.s	4f
	add.l	%d0,%a1
	cmp.w	#0xfffe,%d0
	beq.s	3b
	add.l	%d1,(%a1)
	bra.s	3b
4:	move.l	28(%a5),%a1			| what the program expects to be zero
	add.l	#IMAGESIZE,%a1
	move.l	#(MAINSIZE-IMAGESIZE)/4,%d0
5:	clr.l	(%a1)+
	subq.l	#1,%d0
	bne.s	5b
	cmp.w	#37,20(%a6)
	bcs.s	6f
	jsr	-636(%a6)			| CacheClearU
6:	move.l	28(%a5),%a0
	pea	(%a4)
	pea	(%a6)
	pea	(%a5)
	jsr	4(%a0)				| the hard disk, while there is a system
	lea	12(%sp),%sp
	.else
2:	move.l	28(%a5),%a1			| relocate
	move.l	%a1,%d1
	move.l	%a1,%a0
	add.l	#IMAGESIZE,%a0
3:	moveq	#0,%d0
	move.w	(%a0)+,%d0
	beq.s	4f
	add.l	%d0,%a1
	cmp.w	#0xfffe,%d0
	beq.s	3b
	add.l	%d1,(%a1)
	bra.s	3b
4:	move.l	28(%a5),%a1			| what the program expects to be zero
	add.l	#IMAGESIZE,%a1
	move.l	#(MAINSIZE-IMAGESIZE)/4,%d0
5:	clr.l	(%a1)+
	subq.l	#1,%d0
	bne.s	5b
	.endif
	jsr	-150(%a6)			| SuperState: this stack stays
	move	#0x2700,%sr
	move.w	#0x7fff,0xdff09a
	move.w	#0x017f,0xdff096		| (all but the Copper)
	move.w	#0,0xdff1fc			| later chips: as on the first Amigas
	move.w	#0x0c00,0xdff106
	move.w	#0x0011,0xdff10c
	two	0x0cc,0xc0c
	btst	#0,17+2(%a5)
	beq.s	2f
	moveq	#0,%d0
	.word	0x4e7b,0x0801			| vectors at 0
2:	btst	#1,17+2(%a5)
	beq	0f
	move.l	%sp,%a2
	lea	30f(%pc),%a0			| what a processor does not know is an illegal instruction
	move.l	%a0,0x10
	.word	0x4e7a,0x0003			| movec tc,d0: 68040 and 68060
	.word	0xf4f8				| cpusha bc
	tst.w	%d0
	bmi.s	1f
	move.l	#0x0000c040,%d0			| the lowest 16 MB: never cached
	.word	0x4e7b,0x0006
	move.l	#0x00ffc020,%d0			| the rest: copyback
	.word	0x4e7b,0x0007
	.word	0x4e7b,0x0004
	addq.b	#1,47(%a5)
	nop
1:	lea	40f(%pc),%a0
	move.l	%a0,0x10
	.word	0x4e7a,0x1808			| movec pcr,d1: 68060
	moveq	#1,%d0
	move.w	%d1,%d2
	lsr.w	#8,%d2
	cmp.w	#5,%d2
	bhi.s	3f
	moveq	#0x21,%d0			| the first ones have a fault (I14)
3:	or.l	%d0,%d1
	bclr	#1,%d1				| the FPU on
	.word	0x4e7b,0x1808
	or.b	#0x80,16+3(%a5)			| Kickstart calls it a 68040
	swap	%d1
	cmp.w	#0x0430,%d1			| 0x0431: without an FPU
	bne.s	6f
	or.b	#0x40,16+3(%a5)
6:
	move.l	#0xa0c08000,%d0
	bra.s	2f
40:	move.l	%a2,%sp
	move.l	#0x80008000,%d0
	bra.s	2f
30:	move.l	%a2,%sp
	.word	0x4e7a,0x0002			| 68020, 68030: movec cacr,d0
	or.w	#0x0809,%d0			| emptied, and the one for instructions on; the one for data as Kickstart left it
2:	.word	0x4e7b,0x0002
0:	two	0x0cc,0xfff
	move.l	28(%a5),%a1
	move.l	%a5,%a0
	jmp	(%a1)
alloc:	jsr	-198(%a6)
	tst.l	%d0
	beq.s	fail
	addq.l	#7,%d0
	and.w	#0xfff8,%d0
	rts
fail:	move.w	#0x0080,0xdff096		| not enough memory
	move.w	#0xf00,0xdff180
	move.l	%a3,%d0
	beq.s	fail
	move.l	#0xf000000,%d0
	bra.s	1f
bad:	move.l	#0xff00000,%d0			| the disk cannot be read
1:	move.w	%a3,%d0
	bsr.s	colours
2:	bra.s	2b
colours: move.l	(%a5),%a0			| upper and lower half of the screen
	add.w	#0x2c00,%a0
	move.l	%a0,0xdff080
	move.l	#0x01000200,(%a0)+
	swap	%d0
	move.w	#0x0180,(%a0)+
	move.w	%d0,(%a0)+
	move.l	#0xac01fffe,(%a0)+
	swap	%d0
	move.w	#0x0180,(%a0)+
	move.w	%d0,(%a0)+
	moveq	#-2,%d0
	move.l	%d0,(%a0)
	move.w	#0x8280,0xdff096
	rts
lines:	moveq	#0,%d0				| the picture counter of the first CIA (the system resets the other one)
	move.b	0xbfea01,%d0
	lsl.l	#8,%d0
	move.b	0xbfe901,%d0
	lsl.l	#8,%d0
	move.b	0xbfe801,%d0
	rts
load:	move.l	#CHUNK,%d4			| to a2, from d2, d3 bytes, by way of chip memory: older Kickstarts load nowhere else
	cmp.l	%d4,%d3
	bcc.s	1f
	move.l	%d3,%d4
1:	move.l	%a4,%a1
	move.w	#2,28(%a1)
	move.l	%d4,36(%a1)
	move.l	(%a5),40(%a1)
	move.l	%d2,44(%a1)
	jsr	-456(%a6)
	tst.b	%d0
	bne	bad
	addq.w	#3,%d6
	move.w	%d6,%d1
	lsr.w	#4,%d1
	mulu	#0x111,%d1
	move.w	%a3,%d0
	swap	%d0
	move.w	%d1,%d0
	bsr	colours
	move.l	(%a5),%a0
	move.l	%d4,%d0
	lsr.l	#2,%d0
2:	move.l	(%a0)+,(%a2)+
	subq.l	#1,%d0
	bne.s	2b
	add.l	%d4,%d2
	sub.l	%d4,%d3
	bne.s	load
	rts
| the format of pack.c: from a0 to a1
unpack:	moveq	#0,%d2
1:	moveq	#0,%d0
	move.b	(%a0)+,%d2
	move.w	%d2,%d0
	lsr.w	#4,%d0
	bsr.s	6f
	bra.s	3f
2:	move.b	(%a0)+,(%a1)+
3:	subq.l	#1,%d0
	bcc.s	2b
	moveq	#0,%d1
	move.b	(%a0)+,%d1
	lsl.w	#8,%d1
	move.b	(%a0)+,%d1
	tst.l	%d1
	beq.s	7f
	move.l	%a1,%a2
	sub.l	%d1,%a2
	moveq	#15,%d0
	and.w	%d2,%d0
	bsr.s	6f
	addq.l	#4,%d0
4:	move.b	(%a2)+,(%a1)+
	subq.l	#1,%d0
	bne.s	4b
	bra.s	1b
6:	cmp.w	#15,%d0
	bne.s	7f
5:	moveq	#0,%d1
	move.b	(%a0)+,%d1
	add.l	%d1,%d0
	cmp.b	#255,%d1
	beq.s	5b
7:	rts
	.balign	4
