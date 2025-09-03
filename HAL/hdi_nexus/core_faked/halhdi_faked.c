/***************************************************************************
 *     Copyright (c) 2003-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: halhdi_faked.c $
 * $brcm_Revision: M3_NDS_HDI4/1 $
 * $brcm_Date: 7/16/09 2:38p $
 *
 * Module Description: This file contains the faked HALHDI calls.
 *                    			                    
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/core_faked/halhdi_faked.c $
 * 
 * M3_NDS_HDI4/1   7/16/09 2:38p agadre
 * CSP243683: Add faked HALHDI_* functions when we are compiling the
 * driver without the test application.
 * 
 *
 ***************************************************************************/
/* NDS includes */
#include "type.h"
#include "hditype.h"
#include "xtvtypes.h"
#include "nskldi.h"

/* BRCM includes */
#include "bstd.h"
void HALHDI_InitSVP_HW ( unsigned long instance )
{

}

unsigned short HALHDI_InterruptServiceRoutine (unsigned long instance, unsigned long interrupt_source)
{
	return(NSK_STATUS_OK);
}

