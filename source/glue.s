| SPDX-License-Identifier: GPL-3.0-or-later
	.text
	.globl	_start,idle,chipread,bcopy32
_start:	bra.w	3f
	jmp	hd
	jmp	capture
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
	move.l	#faults,%d1
2:	move.l	%d1,(%a1)+
	addq.l	#4,%d1
	dbra	%d0,2b
	move.l	#none,0x60.w			| (an interrupt that has gone again)
	lea	0x80.w,%a1			| the rest of them, with those of the FPU in the 68040 and 68060
	moveq	#31,%d0
5:	move.l	%d1,(%a1)+
	dbra	%d0,5b
	move.l	%a5,-(%sp)
	jsr	main
1:	bra.s	1b
irq3:	movem.l	%d0-%d1/%a0-%a1,-(%sp)
	move.w	#0x70,0xdff09c
	move.w	#0x70,0xdff09c
	nop					| (68040 and 68060: only when that has arrived)
	jsr	vblank
	movem.l	(%sp)+,%d0-%d1/%a0-%a1
none:	rte
| Giving the machine back for a moment. A state: 0 the system's stack, 4 exec, 8 our task's stack, 12 intena, 14 dmacon, 16 adkcon, 20 vbr, 24 cacr,
| 28 itt0, 32 dtt0, 36 dtt1, 40 the vectors at 0. The program only uses memory that it has asked the system for, so there is no more to it
capture: lea	sysstate,%a0			| d0 what SuperState returned, a6 exec; interrupts are off
	move.l	%d0,(%a0)
	move.l	%a6,4(%a0)
	move.l	%sp,8(%a0)
	bsr.s	chips
| what the processor has now, to a0
keep:	move.w	296(%a6),%d1
	sub.l	%a1,%a1
	lea	40(%a0),%a2
	moveq	#63,%d0
1:	move.l	(%a1)+,(%a2)+
	dbra	%d0,1b
	btst	#0,%d1
	beq.s	2f
	.word	0x4e7a,0x0801			| movec vbr,d0
	move.l	%d0,20(%a0)
	btst	#1,%d1
	beq.s	2f
	.word	0x4e7a,0x0002			| cacr
	move.l	%d0,24(%a0)
	btst	#3,%d1
	beq.s	2f
	.word	0x4e7a,0x0004			| itt0, dtt0, dtt1
	move.l	%d0,28(%a0)
	.word	0x4e7a,0x0006
	move.l	%d0,32(%a0)
	.word	0x4e7a,0x0007
	move.l	%d0,36(%a0)
2:	rts
chips:	move.w	0xdff01c,12(%a0)
	move.w	0xdff002,14(%a0)
	move.w	0xdff010,16(%a0)
	move.w	0xdff01e,%d1			| what the system has not answered yet
	and.w	12(%a0),%d1
	move.w	%d1,18(%a0)
	rts
| and back from a0
bring:	move.w	296(%a6),%d1
	btst	#3,%d1
	beq.s	1f
	.word	0xf4f8				| cpusha bc
	move.l	28(%a0),%d0
	.word	0x4e7b,0x0004
	move.l	32(%a0),%d0
	.word	0x4e7b,0x0006
	move.l	36(%a0),%d0
	.word	0x4e7b,0x0007
	nop
1:	lea	8.w,%a1
	lea	48(%a0),%a2
	moveq	#61,%d0
2:	move.l	(%a2)+,(%a1)+
	dbra	%d0,2b
	btst	#0,%d1
	beq.s	4f
	move.l	20(%a0),%d0
	.word	0x4e7b,0x0801
	btst	#1,%d1
	beq.s	4f
	move.l	24(%a0),%d0
	btst	#3,%d1
	beq.s	3f
	.word	0xf4f8
	bra.s	5f
3:	or.w	#0x0808,%d0			| 68020, 68030: emptied
5:	.word	0x4e7b,0x0002
	nop
4:	rts
	.globl	borrow
borrow:	movem.l	%d2-%d7/%a2-%a6,-(%sp)
	move	#0x2700,%sr
	move.w	#0x7fff,0xdff09a
	move.w	#0x7fff,0xdff09c
	move.l	%sp,ourstack
	jsr	ciaput
	lea	sysstate,%a3
	move.l	4(%a3),%a6
	lea	ourstate,%a0
	bsr	keep
	move.l	%a3,%a0
	bsr	bring
	move.w	#0x7c7f,0xdff096		| all but the picture
	move.w	14(%a3),%d0
	and.w	#0x03df,%d0
	or.w	#0x83c0,%d0
	move.w	%d0,0xdff096
	move.w	#0x7fff,0xdff09e
	move.w	16(%a3),%d0
	or.w	#0x8000,%d0
	move.w	%d0,0xdff09e
	move.l	8(%a3),%sp			| our task's own stack, below what the loader left there
	move	#0x2000,%sr
	move.l	(%a3),%d0
	jsr	-156(%a6)			| UserState
	move.w	12(%a3),%d0
	or.w	#0xc000,%d0
	move.w	18(%a3),%d1			| a software interrupt that is lost never comes again: Exec believes that it is still waiting
	and.w	#0x3fff,%d1
	or.w	#0x8004,%d1
	move.w	%d1,0xdff09c
	move.w	%d0,0xdff09a
	jsr	savefile
	lea	sysstate,%a3
	move.l	4(%a3),%a6
	jsr	-150(%a6)			| SuperState
	move	#0x2700,%sr
	move.l	%d0,(%a3)
	move.l	%a3,%a0
	bsr	chips
	move.w	#0x7fff,0xdff09a
	move.w	#0x7fff,0xdff09c
	move.w	#0x007f,0xdff096
	bsr	keep
	lea	ourstate,%a0
	bsr	bring
	move.l	ourstack,%sp
	jsr	retake
	movem.l	(%sp)+,%d2-%d7/%a2-%a6
	move	#0x2000,%sr
	rts
	.globl	emu68				| Emu68 has a counter that tells its frequency; on a Motorola processor this is an illegal instruction
emu68:	move.l	0x10.w,%a1
	move.l	%sp,%a0
	move.l	#1f,0x10.w
	nop
	.word	0x4e7a,0x00e0
	bra.s	2f
1:	move.l	%a0,%sp
	moveq	#0,%d0
2:	move.l	%a1,0x10.w
	nop
	rts
	.globl	pcr
pcr:	.word	0x4e7a,0x0808			| 68060: which one it is
	rts
faults:	.rept	11				| the kinds of fault, 2 to 11 and all others: where it comes from tells which
	bsr.w	fault
	.endr
fault:	movem.l	%d0-%d7/%a0-%a7,faultregs
	move.w	#0x7fff,0xdff09a
	move.l	(%sp)+,%d0
	sub.l	#faults-4,%d0
	lsr.l	#2,%d0				| (its number)
	move.l	%sp,-(%sp)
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
	.globl	faultregs
faultregs: .space	64
sysstate: .space	296
ourstate: .space	296
ourstack: .space	4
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
