/****************************************************************************
 *     Copyright (c) 2008-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: sbrk.c $
 * $brcm_Revision: NDS_HDI4_M3_Int/sureshkn_97358_NDS_HDI4_M3.1/1 $
 * $brcm_Date: 8/18/11 6:44p $
 *
 * Module Description:
 *   
 * Revision History:
 * $brcm_Log: /HDI/Hdi_4/board/common/bsp/sbrk.c $
 * 
 * NDS_HDI4_M3_Int/sureshkn_97358_NDS_HDI4_M3.1/1   8/18/11 6:44p sureshkn
 * CSP447275: Port Nexus based HDI4 for 7358
 * 
 * NDS_HDI4_M3_Int/M3_NDS_HDI4/1   4/16/09 2:04p agadre
 * CSP224502: Match changes in bspcfg.c
 * 
 * cnovak_NDS_HDI4_M3/2   3/2/09 5:33p cnovak
 * CSP212958: Update use of BSPCFG_GetMemoryConfig. Fix issue with
 * maxAddress.
 * 
 * cnovak_NDS_HDI4_M3/1   7/23/08 2:51p cnovak
 * CSP174702: Initial Revision
 *
 ***************************************************************************/

#include <unistd.h>

#include "bstd.h"
#include "bdbg.h" 
#include "bkni.h"
#include "bspcfg.h"

/****************************************************************************
    Global References
****************************************************************************/
extern unsigned allocp1;

/****************************************************************************
    Defines
****************************************************************************/
#define SBRK_GLOBAL_HEAP    0x2000

/****************************************************************************
    Module Static Variables
****************************************************************************/
static bool bInitialized = false;
static unsigned maxAddress; 

/****************************************************************************
****************************************************************************/
void *
sbrk(int increment)
{
    register unsigned old;
    register unsigned new;

    if (bInitialized == false) {
        unsigned driverMemory;
        unsigned totalMemory;
        unsigned driverStartAddress;

        BSPCFG_GetMemoryConfig(&driverMemory, &totalMemory, &driverStartAddress);
        /* Map memory into MIPS virtual address space */
        driverMemory |= 0x80000000;
        /* This only works because we assume the PI memory is at the top */
        maxAddress = driverMemory - SBRK_GLOBAL_HEAP;
        bInitialized = true;
    }

    old = allocp1;
    new = (allocp1 + increment);
    
    if (new >= maxAddress) {
        return NULL;
    }
    allocp1 = new;
    
    return (void *)old;
}

