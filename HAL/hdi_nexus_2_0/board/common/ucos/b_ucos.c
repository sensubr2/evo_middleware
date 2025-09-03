/***************************************************************************
 *     Copyright (c) 2008, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: b_ucos.c $
 * $brcm_Revision: cnovak_NDS_HDI4_M3/3 $
 * $brcm_Date: 7/29/08 9:59a $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/board/common/ucos/b_ucos.c $
 * 
 * cnovak_NDS_HDI4_M3/3   7/29/08 9:59a cnovak
 * CSP174702: Use CPU clock define in bspcfg.h so there's only one define.
 * 
 * cnovak_NDS_HDI4_M3/2   7/23/08 1:27p cnovak
 * CSP174702: Fix compile warning.
 * 
 * cnovak_NDS_HDI4_M3/1   7/14/08 3:14p cnovak
 * CSP174702: Porting to 7325.
 * 
 ***************************************************************************/

#include "type.h"
#include "ucos.h"

#include "bstd.h"
#include "bkni.h"
#include "berr.h"

#include "cpuctrl.h"
#include "b_ucos.h"
#include "bspcfg.h"

BDBG_MODULE(b_ucos);

/****************************************************************************
    Defines
****************************************************************************/

/****************************************************************************
****************************************************************************/
int
b_ucos_main(int argc, char ** argv)
{
    return 0;
}

/****************************************************************************
****************************************************************************/
void
b_ucos_delay(unsigned int microsec)
{
    uint32_t delay, now, start;
    const uint32_t MaxCount = 0xffffffffUL; 

    /* BSPCFG_CPU_CLOCK is in units of Hz.  
       1 microsecond = BSPCFG_CPU_CLOCK/1000000 
    */
    delay = (BSPCFG_CPU_CLOCK/2000000) * microsec;

    if (microsec > 10000) {
        BDBG_ERR(("BKNI_Delay() was called w/ delay value of  %ld usec", microsec));
    }

    start = now = CpuCountGet();
    /* if the counter has this many ticks left before wrapping around, 
       then wait for count
    */
    if ((MaxCount - start) >= delay) {
        while ((now >= start) && ((now - start) < delay))
            now = CpuCountGet();
    }
    /* 
     * else it'll wrap around so compute tick after wrap
     * wait for the wrap then wait for the rest
     */
    else {
        /*
         *  Wait for wrap around to happen
         */
        while (now >= start) {
            now = CpuCountGet();
        }
        /*
         *  Let's wait the rest of the delay
         */
        delay = delay - (MaxCount - start);
        while (now  < delay) {
            now = CpuCountGet();
        }
    }
}

