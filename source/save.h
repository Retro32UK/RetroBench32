/* SPDX-License-Identifier: GPL-3.0-or-later */
enum { S_DONE, S_NODISK, S_PROTECTED, S_FORMAT, S_FULL, S_FAILED };
extern struct saving { const char *text; u32 length; u8 *buffer; char name[32]; int result; int (*all)(int, s32); } saving;
extern void borrow(void);       /* glue.s: gives the machine back to the system, calls savefile, and takes it again */
