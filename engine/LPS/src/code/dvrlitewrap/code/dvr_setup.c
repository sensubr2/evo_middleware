/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file dvr_setup.c
 *  \brief Setup module wrapper for DVR Lite Box
 *
 *  This Module defines the DVRLite wrapper Setup interface exposed to appengine
 *
 *  \see dvr_setup.h
 *
 *  $$Author: pranayJ $
*  $Revision:   1.30.1.15  $$Author:   pranayJ  $$Date:   Aug 14 2009 14:26:02  $ *
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include <string.h>
#include <time.h>

#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apinvram.h"
#include "apimodem.h"
#include "apievent.h"
#include "apirtc.h"
#include "apidld.h"
#include "apicaprv.h"
#include "coredbg.h"
#include "apixdbg.h"

/*PSCLite Specific Headers*/
#include "p37_client.h"
#include "p37_setup.h"

/*AppEngine Specific Headers */
#include "memcfg.h"
#include "dvrwrapper.h"
#include "dvr_setup.h"

#include "lps_debug.h"

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/*******************************************************************************
*                            Strutures Definiions                              *
********************************************************************************/

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/


/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/


/*******************************************************************************
 *                        Public Function Definition                           *
 ******************************************************************************/
PUBFUNC XSTATUS DVR_SETUP_SetTimeBeforeReminder(_in_ XDURATION duration)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_SETUP_SetTimeBeforeReminder : ",
        "duration = %l", duration));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PSETUP_SetTimeBeforeReminder(duration);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XSETUP_SetTimeBeforeReminder(duration);
        if(xstatus == OK)
        {
            PSETUP_SetTimeBeforeReminder(duration);
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_SETUP_SetTimeBeforeReminder : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

PUBFUNC XSTATUS DVR_SETUP_GetTimeBeforeReminder(_out_ XDURATION *pDuration)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_SETUP_GetTimeBeforeReminder ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PSETUP_GetTimeBeforeReminder(pDuration);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XSETUP_GetTimeBeforeReminder(pDuration);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_SETUP_GetTimeBeforeReminder : ",
        "pDuration = %l : Return Status = %u ",pDuration,xstatus));

    return xstatus;
}

PUBFUNC XSTATUS
    DVR_UTIL_GetFatalErrorStatus(_in_out_ XDATA* pFatal_error_status)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_UTIL_GetFatalErrorStatus ", "Entry"));

    if(pFatal_error_status != NULL)
    {
        if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
        {
            xstatus = PUTIL_GetFatalErrorStatus(pFatal_error_status);
        }
        else
        if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
        {
            xstatus = XUTIL_GetFatalErrorStatus(pFatal_error_status);
        }
#ifdef FEATURE_DAI_ZAPPER
        else
        {
            xstatus = XSTATUS_OK;
        }
#endif
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_UTIL_GetFatalErrorStatus : ",
        "Return Status = %u ", xstatus));

    return xstatus;
}

PUBFUNC XSTATUS DVR_INIT_XTV_Shutdown(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_INIT_XTV_Shutdown ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PINIT_XTVShutdown();
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XINIT_XTV_Shutdown();
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_INIT_XTV_Shutdown : ",
        "Return Status = %u ", xstatus));

    return xstatus;
}

