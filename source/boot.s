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
fail:	lea	iname(%pc),%a1			| not enough chip memory in one piece: say so, with figures
	moveq	#0,%d0
	jsr	-552(%a6)
	move.l	%d0,%d3
	beq.s	5f
	move.l	#0x20002,%d1			| the largest piece
	jsr	-216(%a6)
	moveq	#10,%d1
	lsr.l	%d1,%d0
	lea	largest+4(%pc),%a0
	moveq	#3,%d4
6:	divu	#10,%d0
	move.l	%d0,%d1
	swap	%d1
	add.b	#'0',%d1
	move.b	%d1,-(%a0)
	and.l	#0xffff,%d0
	dbra	%d4,6b
	move.l	%d3,%a6
	lea	alert(%pc),%a0
	moveq	#60,%d1
	moveq	#0,%d0
	jsr	-90(%a6)			| DisplayAlert
5:	move.w	#0xf00,%d2
3:	move.w	#0x0180,0xdff096
	move.w	%d2,0xdff180
	bra.s	3b
2:	cmp.w	#37,20(%a6)
	bcs.s	4f
	jsr	-636(%a6)			| CacheClearU
4:	jmp	0x3000(%a5)			| a4: IO request, a5: chip memory, d6, d7: free memory
iname:	.asciz	"intuition.library"
alert:	.byte	0,40,18
	.asciz	"RetroBench32: NOT ENOUGH CHIP MEMORY"
	.byte	1,0,40,32
	.ascii	"256 KB in one piece are needed, the largest is "
largest: .ascii	"0000"
	.asciz	" KB"
	.byte	1,0,40,46
	.asciz	"Switch off drives that are not needed, then click"
	.byte	0
	.balign	4
