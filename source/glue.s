| SPDX-License-Identifier: GPL-3.0-or-later
	.text
	.globl	_start,idle,chipread,bcopy32
_start:	bra.w	3f
	jmp	hd
3:	lea	stack_end,%sp			| a0: struct boot
	move.l	%a0,%a5
	move.l	#irq3,0x6c.w
	lea	0x64.w,%a1
	move.l	#none,(%a1)
	move.l	#none,4(%a1)
	move.l	#none,0x70.w
	move.l	#none,0x74.w
	move.l	#none,0x78.w
	move.l	#none,0x7c.w
	lea	0x8.w,%a1			| a fault: say where, and stop
	moveq	#9,%d0
2:	move.l	#fault,(%a1)+
	dbra	%d0,2b
	move.l	#none,0x60.w			| (an interrupt that has gone again)
	lea	0x80.w,%a1			| the rest of them, with those of the FPU in the 68040 and 68060
	moveq	#31,%d0
5:	move.l	#fault,(%a1)+
	dbra	%d0,5b
	btst	#1,19(%a5)			| the 68000 puts more on the stack for the first two
	bne.s	4f
	move.l	#fault68k,0x8.w
	move.l	#fault68k,0xc.w
4:	move.l	%a5,-(%sp)
	jsr	main
1:	bra.s	1b
irq3:	movem.l	%d0-%d1/%a0-%a1,-(%sp)
	move.w	#0x70,0xdff09c
	move.w	#0x70,0xdff09c
	nop					| (68040 and 68060: only when that has arrived)
	jsr	vblank
	movem.l	(%sp)+,%d0-%d1/%a0-%a1
none:	rte
	.globl	pcr
pcr:	.word	0x4e7a,0x0808			| 68060: which one it is
	rts
fault68k: addq.l	#8,%sp
fault:	move.w	#0x7fff,0xdff09a
	move.l	2(%sp),%d0
	sub.l	#_start,%d0
	move.l	%d0,-(%sp)
	jsr	crash
idle:	stop	#0x2000
	rts
chipread:	move.l	4(%sp),%a0			| how fast can the processor read? 32 bits at a time
	move.l	8(%sp),%d1
	lsr.l	#4,%d1
	movem.l	%d2-%d7/%a2,-(%sp)
1:	movem.l	(%a0)+,%d0/%d2-%d7/%a2
	movem.l	(%a0)+,%d0/%d2-%d7/%a2
	subq.l	#1,%d1
	bne.s	1b
	movem.l	(%sp)+,%d2-%d7/%a2
	rts
bcopy32: move.l	4(%sp),%a0
	move.l	8(%sp),%a1
	move.l	12(%sp),%d1
	movem.l	%d2-%d7/%a2,-(%sp)
1:	movem.l	(%a0)+,%d0/%d2-%d7/%a2
	movem.l	%d0/%d2-%d7/%a2,(%a1)
	lea	32(%a1),%a1
	subq.l	#1,%d1
	bne.s	1b
	movem.l	(%sp)+,%d2-%d7/%a2
	rts
	.bss
	.balign	4
	.space	12288
stack_end:

| chase(long *p, long n): 16 n reads, each from where the last one said
	.text
	.globl	chase
chase:	move.l	4(%sp),%a0
	move.l	8(%sp),%d0
1:	.rept	16
	move.l	(%a0),%a0
	.endr
	subq.l	#1,%d0
	bne.s	1b
	rts
	.globl	fill,hotread
hotread: move.l	4(%sp),%a0			| hotread(p, n): the same 64 bytes, 8 n times
	move.l	8(%sp),%d1
	movem.l	%d2-%d7/%a2,-(%sp)
1:	.rept	8
	movem.l	(%a0),%d0/%d2-%d7/%a2
	movem.l	32(%a0),%d0/%d2-%d7/%a2
	.endr
	subq.l	#1,%d1
	bne.s	1b
	movem.l	(%sp)+,%d2-%d7/%a2
	rts
	.globl	fill
fill:	move.l	4(%sp),%a0			| fill(void *to, long bytes): 32 at a time, downwards
	move.l	8(%sp),%d1
	add.l	%d1,%a0
	lsr.l	#5,%d1
	movem.l	%d2-%d7/%a2,-(%sp)
1:	movem.l	%d0/%d2-%d7/%a2,-(%a0)
	subq.l	#1,%d1
	bne.s	1b
	movem.l	(%sp)+,%d2-%d7/%a2
	rts
