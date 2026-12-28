| SPDX-License-Identifier: GPL-3.0-or-later
| The second part of the loader, with load.c: from the system to the program. Runs wherever the boot block has put it.
	.macro	step n text
	pea	\text(%pc)
	move.l	#\n,-(%sp)
	bsr	stage
	addq.l	#8,%sp
	.endm
	.text
	.globl	_start,unpack_,frame_
	.ifdef	HOSTED
	.globl	lib,swallow,overlay
	bra.w	5f
overlay: .long	0xabcd,0,0,0,0			| LoadSeg leaves the open file in the second one, as for a program with overlays; UnLoadSeg closes it
5:	movem.l	%d2-%d7/%a2-%a6,-(%sp)		| a program: d0, a0 are what was typed behind its name
	move.l	4.w,%a6
	move.l	%d0,-(%sp)
	move.l	%a0,-(%sp)
	move.l	%a6,-(%sp)
	bsr	host
	lea	12(%sp),%sp
	tst.l	%d0
	bne.s	1f
	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	moveq	#0,%d0
	rts
1:	move.l	%d0,%a0
	move.l	(%a0)+,%a5
	move.l	(%a0)+,%a4
	move.l	(%a0)+,%d6
	move.l	(%a0)+,%d7
	move.l	4.w,%a6
	bra.s	_start
lib:	movem.l	%d2-%d3/%a2-%a3/%a6,-(%sp)
	move.l	24(%sp),%a6
	move.l	28(%sp),%d0
	lea	(%a6,%d0.l),%a0
	move.l	32(%sp),%a1
	pea	9f(%pc)
	move.l	%a0,-(%sp)			| rts goes there
	movem.l	(%a1),%d0-%d3/%a0-%a3
	rts
9:	movem.l	(%sp)+,%d2-%d3/%a2-%a3/%a6
	rts
swallow: moveq	#0,%d0				| no input event gets past this
	rts
	.endif
_start:	lea	-72(%sp),%sp
	move.l	%sp,%a0
	moveq	#17,%d0
1:	clr.l	(%a0)+
	dbra	%d0,1b
	move.l	%a5,(%sp)			| struct boot: chip assets fast fastsize attn lines bytes main song size, free chip, free fast ...
	move.l	%sp,%a5
	moveq	#0,%d0
	move.w	296(%a6),%d0
	move.l	%d0,16(%a5)
	move.l	%d6,36(%a5)
	move.l	%d7,40(%a5)
	pea	(%a4)
	pea	(%a6)
	pea	(%a5)
	bsr	load
	lea	12(%sp),%sp
	jsr	-150(%a6)			| SuperState: this stack stays
	move	#0x2700,%sr
	move.l	28(%a5),%a1
	jsr	10(%a1)				| the program notes what the system had (glue.s, capture)
	move.w	#0x7fff,0xdff09a
	move.w	#0x007f,0xdff096		| (all but the picture)
	move.w	#0,0xdff1fc			| later chips: as on the first Amigas
	move.w	#0x0c00,0xdff106
	move.w	#0x0011,0xdff10c
	step	95,t95
	lea	faults(%pc),%a0			| from here on a fault is shown by us
	lea	8.w,%a1
	moveq	#9,%d0
7:	move.l	%a0,(%a1)+
	addq.l	#4,%a0
	dbra	%d0,7b
	btst	#0,17+2(%a5)
	beq.s	2f
	moveq	#0,%d0
	.word	0x4e7b,0x0801			| vectors at 0
2:	btst	#1,17+2(%a5)
	beq	0f
	step	96,t96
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
0:	lea	faults+8(%pc),%a0
	move.l	%a0,0x10
	step	97,t97
	move.l	28(%a5),%a1
	move.l	%a5,%a0
	jmp	(%a1)
faults:	.rept	10
	bsr.w	9f
	.endr
9:	move.l	(%sp)+,%d0			| which of them
	lea	faults+4(%pc),%a0
	sub.l	%a0,%d0
	lsr.l	#2,%d0
	addq.l	#2,%d0
	move.l	%d0,-(%sp)
	bsr	fault
t95:	.asciz	"SETTING UP THE MACHINE"
t96:	.asciz	"SETTING UP THE PROCESSOR"
t97:	.asciz	"STARTING THE PROGRAM"
	.balign	4
frame_:	movem.l	%d2-%d7/%a2-%a6,-(%sp)
	bsr	frame
	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	moveq	#0,%d0				| the others want to know of the picture, too
	rts
unpack_: move.l	4(%sp),%a0
	move.l	8(%sp),%a1
	movem.l	%d2/%a2,-(%sp)
	bsr.s	unpack
	movem.l	(%sp)+,%d2/%a2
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
