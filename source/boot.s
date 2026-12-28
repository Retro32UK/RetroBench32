| SPDX-License-Identifier: GPL-3.0-or-later
| Boot block: loads the second part of the loader (load.s, load.c) into chip memory and starts it. Until that shows its screen there are only
| colours: red, no chip memory; yellow, the disk cannot be read.
	.text
	.ascii	"DOS\0"
	.long	0
	.long	880
start:	move.l	%a1,%a4				| the disk's IO request
	moveq	#2,%d1
	jsr	-216(%a6)			| AvailMem: free chip memory, and the other
	move.l	%d0,%d6
	moveq	#4,%d1
	jsr	-216(%a6)
	move.l	%d0,%d7
	move.l	#CHIPSIZE+16,%d0
	move.l	#0x10002,%d1
	jsr	-198(%a6)
	tst.l	%d0
	beq.s	fail
	addq.l	#7,%d0
	and.w	#0xfff8,%d0
	move.l	%d0,%a5
	moveq	#3,%d5				| three attempts
1:	move.l	%a4,%a1
	move.w	#2,28(%a1)
	move.l	#LOADSIZE,36(%a1)
	lea	0x3000(%a5),%a0
	move.l	%a0,40(%a1)
	move.l	#1024,44(%a1)
	jsr	-456(%a6)
	tst.b	%d0
	beq.s	2f
	subq.w	#1,%d5
	bne.s	1b
bad:	move.w	#0xff0,%d2
	bra.s	3f
fail:	move.w	#0xf00,%d2
3:	move.w	#0x0180,0xdff096
	move.w	%d2,0xdff180
	bra.s	3b
2:	cmp.w	#37,20(%a6)
	bcs.s	4f
	jsr	-636(%a6)			| CacheClearU
4:	jmp	0x3000(%a5)			| a4: IO request, a5: chip memory, d6, d7: free memory
	.balign	4
