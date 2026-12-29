| SPDX-License-Identifier: GPL-3.0-or-later
| particles(struct part *p, long n, u8 *plane, const s16 *rec, long sines[2] as words sa ca sb cb, long morph)
| Turns every particle about two axes, projects it and sets its dot; the ones near the eye are 2 x 2. For any 680x0.
	.text
	.globl	particles,particles256,dhry,adds,chipmode
	.macro	PART glide cy high fat=1
	move.w	(%a0)+,%d0			| x
	move.w	(%a0)+,%d1			| y
	move.w	(%a0)+,%d2			| z
	.if	\glide				| a sixteenth of the way to where it should be
	move.w	(%a0)+,%d3
	sub.w	%d0,%d3
	asr.w	#4,%d3
	add.w	%d3,%d0
	move.w	(%a0)+,%d3
	sub.w	%d1,%d3
	asr.w	#4,%d3
	add.w	%d3,%d1
	move.w	(%a0)+,%d3
	sub.w	%d2,%d3
	asr.w	#4,%d3
	add.w	%d3,%d2
	movem.w	%d0-%d2,-12(%a0)
	.else
	addq.l	#6,%a0
	.endif
	move.w	%d0,%d3
	muls.w	2(%a6),%d3
	move.w	%d2,%d4
	muls.w	(%a6),%d4
	sub.l	%d4,%d3
	add.l	%d3,%d3
	swap	%d3				| X
	muls.w	(%a6),%d0
	muls.w	2(%a6),%d2
	add.l	%d2,%d0
	add.l	%d0,%d0
	swap	%d0				| depth, after the first turn
	move.w	%d1,%d4
	muls.w	6(%a6),%d4
	move.w	%d0,%d5
	muls.w	4(%a6),%d5
	sub.l	%d5,%d4
	add.l	%d4,%d4
	swap	%d4				| Y
	muls.w	4(%a6),%d1
	muls.w	6(%a6),%d0
	add.l	%d1,%d0
	add.l	%d0,%d0
	swap	%d0				| depth
	move.w	%d0,%d5
	asr.w	#5,%d5
	add.w	#512,%d5
	and.w	%d6,%d5
	move.w	(%a2,%d5.w),%d5			| 1 / distance
	muls.w	%d5,%d3
	swap	%d3
	add.w	#160,%d3
	cmp.w	#318,%d3
	bcc.s	8f
	muls.w	%d5,%d4
	swap	%d4
	add.w	#\cy,%d4
	cmp.w	#\high,%d4
	bcc.s	8f
	add.w	%d4,%d4
	move.w	(%a3,%d4.w),%d4
	move.w	%d3,%d5
	lsr.w	#3,%d5
	add.w	%d5,%d4
	lea	(%a1,%d4.w),%a4
	not.w	%d3
	bset	%d3,(%a4)
	.if	\fat
	tst.w	%d0
	bpl.s	8f
	bset	%d3,40(%a4)			| near: four dots
	subq.w	#1,%d3
	moveq	#7,%d5
	and.w	%d3,%d5
	subq.w	#7,%d5
	bne.s	7f
	addq.l	#1,%a4
7:	bset	%d3,(%a4)
	bset	%d3,40(%a4)
	.endif
8:	subq.l	#1,%d7
	.endm
particles:
	movem.l	%d2-%d7/%a2-%a6,-(%sp)
	movem.l	48(%sp),%a0-%a2			| p, n, plane
	move.l	%a1,%d7
	move.l	%a2,%a1
	movem.l	60(%sp),%a2/%a6			| rec, sines
	lea	rows,%a3
	move.w	#0x3fe,%d6
	tst.w	(%a3,%d6.w)			| (the table is filled at the first call)
	bne.s	2f
	move.l	%a3,%a4
	moveq	#0,%d0
1:	move.w	%d0,(%a4)+
	add.w	#40,%d0
	cmp.w	#512*40,%d0
	bne.s	1b
2:	tst.l	68(%sp)
	beq	5f
3:	PART	1 100 198
	bne	3b
	bra	9f
5:	PART	0 100 198
	bne	5b
9:	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	rts
particles256:
	movem.l	%d2-%d7/%a2-%a6,-(%sp)
	movem.l	48(%sp),%a0-%a2			| p, n, plane
	move.l	%a1,%d7
	move.l	%a2,%a1
	movem.l	60(%sp),%a2/%a6			| rec, sines
	lea	rows,%a3
	move.w	#0x3fe,%d6
	tst.w	(%a3,%d6.w)			| (the table is filled at the first call)
	bne.s	2f
	move.l	%a3,%a4
	moveq	#0,%d0
1:	move.w	%d0,(%a4)+
	add.w	#40,%d0
	cmp.w	#512*40,%d0
	bne.s	1b
2:	tst.l	68(%sp)
	beq	5f
	cmp.l	#2,68(%sp)
	beq	4f
3:	PART	1 128 254
	bne	3b
	bra	9f
4:	PART	1 128 254 0			| letters: dots of one size, or a word would be fat at one end
	bne	4b
	bra	9f
5:	PART	0 128 254
	bne	5b
9:	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	rts
| dhry(long rounds): the kinds of instruction that SysInfo counts as a "Dhrystone", as many of each and laid out alike,
| so that the figure can be held against its table of real machines. Written anew.
	.macro	STEP				| 18 instructions, and a subroutine that does nothing
	add.l	#4321,%d0
	sub.l	#4321,%d1
	lea	dhrydata,%a0
	move.l	4(%a0),%d0
	ext.w	%d1
	ext.l	%d1
	move.l	8(%a0),%d0
	move.l	#4321,%d1
	move.l	12(%a0),%d0
	swap	%d1
	bsr.w	8f
	exg	%d0,%d1
	clr.l	%d1
	neg.l	%d0
	add.l	%d0,%d0
	add.l	%d1,%d1
	add.l	%d0,%d0
	add.l	%d1,%d1
	.endm
dhry:	move.l	4(%sp),%d0
	movem.l	%d2-%d3,-(%sp)
	move.l	%d0,%d3
1:	bsr.w	2f
	bsr.w	3f
	bsr.w	4f
	bsr.w	4f
	.rept	5
	bsr.w	5f
	.endr
	.rept	5
	bsr.w	6f
	.endr
	subq.l	#1,%d3
	bne	1b
	movem.l	(%sp)+,%d2-%d3
	rts
	.balign	4
2:	move.l	#32767,%d1
	move.l	#32767,%d0
	muls.w	%d1,%d0
	move.l	#32767,%d1
	moveq	#-1,%d0
	mulu.w	%d1,%d0
	rts
	.balign	4
3:	move.l	#65535,%d0
	move.l	#32767,%d1
	divs.w	%d1,%d0
	move.l	#65535,%d0
	move.l	#32767,%d1
	divu.w	%d1,%d0
	rts
	.balign	4
4:	moveq	#-128,%d1
	asr.l	#8,%d1
	rol.l	#8,%d0
	ror.l	#8,%d1
	rts
	.balign	4
6:	and.l	#65535,%d0
	or.l	#65535,%d1
	eor.l	#65535,%d0
	and.l	%d1,%d0
	not.l	%d1
	rts
	.balign	4
5:	moveq	#-128,%d0
	add.l	%d1,%d1
	add.l	%d0,%d0
	add.l	%d1,%d1
	.rept	8
	STEP
	.endr
	bra.w	7f
	nop
7:	move.w	#123,%d1
8:	rts
	.data
	.balign	4
dhrydata: .long	0,1,2,3
	.text
| adds(long n): n times 100 additions and the loop, all of it in the smallest cache: how many cycles that takes is known
	.balign	16
adds:	move.l	4(%sp),%d1
	moveq	#1,%d0
	.balign	16
1:	.rept	100
	add.l	%d0,%d0
	.endr
	subq.l	#1,%d1
	bne.w	1b
	rts
| divs_(long n): n times 50 divisions, which take longer than reading them from memory does: right even where the processor's cache does not work
	.balign	16
	.globl	divs_
divs_:	move.l	%d2,%a0
	move.l	4(%sp),%d1
	move.l	#0x12345678,%d2
	move.l	%d3,%a1
	move.w	#0x7fff,%d3
	.balign	16
1:	.rept	50
	move.l	%d2,%d0
	divu.w	%d3,%d0
	.endr
	subq.l	#1,%d1
	bne.w	1b
	move.l	%a0,%d2
	move.l	%a1,%d3
	rts
| chipmode(long mode): 68040 and 68060, how the lowest 16 MB are written to. 0xc040: one after the other, 0xc060: by way of the write buffer
chipmode: move.l	4(%sp),%d0
	nop
	.word	0x4e7b,0x0006
	nop
	rts
	.bss
	.balign	4
rows:	.space	1024
