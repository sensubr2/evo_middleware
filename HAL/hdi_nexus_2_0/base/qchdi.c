/****************************************************************************
 *     Copyright (c) 1998-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: qchdi.c $
 * $brcm_Revision: NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/2 $
 * $brcm_Date: 9/8/11 11:19p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/base/qchdi.c $
 *
 * NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/2   9/8/11 11:19p ksk
 * CSP454145: Back to previous version.
 *
 * NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/1   9/8/11 3:45p ksk
 * CSP454145: Moving to issue21
 *
 * cnovak_NDS_HDI4_M3/3   7/7/09 1:53p cnovak
 * CSP236456: Remove stub for OSQGetQueueEntryCount() -- it's handled by
 * MW now.
 *
 * cnovak_NDS_HDI4_M3/2   6/19/09 10:57a cnovak
 * CSP236456: Add OSQGetQueueEntryCount stub to satisfy MW.
 *
 * cnovak_NDS_HDI4_M3/1   4/28/09 5:29p cnovak
 * CSP226608:
 *
 * cnovak_97454_NDS_HDI4/3   9/28/07 2:40p cnovak
 * CSP115844: Playing with QCT support functions.
 *
 * cnovak_97454_NDS_HDI4/2   9/27/07 5:59p cnovak
 * CSP115844: Comment out some debug output.
 *
 * cnovak_97454_NDS_HDI4/1   9/27/07 2:35p cnovak
 * CSP115844: Initial check-in.
 *
 ***************************************************************************/

#include "ucos.h"
#include "type.h"
#include "hditype.h"

#include "bstd.h"
#include "bdbg.h"
#include "bkni.h"

BDBG_MODULE(qchdi);

/****************************************************************************
    Global Variables
****************************************************************************/
OS_EVENT * STT_EV_QUEUE = NULL;

/****************************************************************************
    Defines and Constants
****************************************************************************/
/* From qctool/include/stb/qc_drive.h
   We don't build against the QCTool header files so replicate these values
*/
#define CTRL_TRACE_ON                   0x00000000
#define CTRL_TRACE_OFF                  0x00000001
#define CTRL_TRACE_FUNCTION_CALLS       0x00000002


/****************************************************************************
    Trace output - example implementation
****************************************************************************/
ULONG
QCHDIGetTimestamp(void)
{
    /* Guessing at this one... */
    ////BDBG_ERR(("QCHDIGetTimestamp"));
    return OSTimeGet();
}

void
QCHDITraceOutput(const char *text)
{
    /* Simplest possible implementation - send it over CFE */
    //BDBG_ERR(("QCHDITraceOutput"));
    //BKNI_Printf("%s", text);
}

ULONG
QCHDIGetTraceCtrlFlags(void)
{
    ULONG uFlags = 0;

    uFlags = CTRL_TRACE_ON;
    //uFlags |= CTRL_TRACE_FUNCTION_CALLS;

    return uFlags;
}

