/*
 * arch/mips/brcmstb/brcm97400a0/racinit.S
 *
 * Copyright (C) 2004-2005 Broadcom Corporation
 *
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 *
 *
 * Board Specific routines for Broadcom eval boards
 *
 * when       who    what
 * ----       ---    ----
 * 10-21-2005   THT  Created
 */

#ifdef LANGUAGE_C
#undef LANGUAGE_C
#endif

#include "archMips.h"
#include "mips.h"

/****************************************************************************
****************************************************************************/
	.globl  rac_init
	.ent    rac_init
rac_init:

	/* Enable 7401 MIPS BIU syncronous mode */
	mfc0    t0, $22, 4
	nop
	/* Set CP022 Select 4 [22] to 0 */
	li      t1, ~0x00400000
	and     t0, t0, t1
	mtc0    t0, $22, 4
	nop

	/* Enable the Branch History Table (BHT) [16] */
	mfc0    t0, $22, 5
	nop
	li      t1, ~0x00010000
	and     t0, t0, t1
	mtc0    t0, $22, 5
	nop

	j       ra
	nop

	.end    rac_init


/****************************************************************************
****************************************************************************/
	.globl  rac_enable
	.ent    rac_enable
rac_enable:

	li		t0, 0xff400000		/* Set the address range */
	li		t1, 0x0fff0000		/* 256M region from 0 - 256M */
	sw		t1, 0x4(t0)

	lw		t1, 0x0(t0)
	li		t2, 0x10f			/* Enable I and D RAC & flush */
	or		t1, t1, t2
	li		t2, ~0x00000020		/* Make sure NCH (bit 5) is 0 */
	and		t1, t1, t2
	sw		t1, 0x0(t0)

	j		ra
	nop

	.end    rac_enable


 
