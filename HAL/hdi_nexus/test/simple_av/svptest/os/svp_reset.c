/***************************************************************************
 *     Copyright (c) 2005-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: svp_reset.c $
 * $brcm_Revision: M3_NDS_HDI4/1 $
 * $brcm_Date: 4/29/09 7:29a $
 *
 * Testing  code for the Host Secure Module porting interface. 
 *
 * Revision History:
 *
 * $brcm_Log: 
 ***************************************************************************/
#include "bstd.h"
#include "bchp_sun_top_ctrl.h"

#if BCHP_CHIP==7038
#define b_XXXX b7038
#elif BCHP_CHIP==3560
#define b_XXXX b3560
#elif BCHP_CHIP==7401
#define b_XXXX b7401
#elif BCHP_CHIP==7400
#define b_XXXX b7400
#elif BCHP_CHIP==7118
#define b_XXXX b7118
#elif BCHP_CHIP==7403
#define b_XXXX b7403
#elif BCHP_CHIP==7325
#define b_XXXX b7325
#elif BCHP_CHIP==7405
#define b_XXXX b7405
#else
#error "Not supported"
#endif

void ChipReset(void)
{
	SvpTestPorting_ChipReset();
}

void NSKReset(void)
{

    return;
}

