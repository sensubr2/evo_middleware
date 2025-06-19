/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_xsetup.c
 *  \brief LPS CATALOG Setup
 *
 *  This module is responsible for providing the setup of xcatalog to clients
 *
 *  \see lpsapi_xsetup.h
 *  \see lps_xsetup.h
 *
 *  $$Author: $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include "type.h"
#include "device.h"

#include "xtv1_037.h"
#include "xsignup.h"

#include "apitype.h"
#include "apisvm.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apigui.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiofs.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "api_ffs.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* internal module headers */
#include "xwrap_setup.h"
#include "lpsapi_xsetup.h"
#include "lpsapi_init.h"
#include "lpsapi_common.h"
#include "lpsapi_book.h"

#include "lps_init.h"
#include "lps_xsetup.h"
#include "lps_debug.h"

#include "dvr_setup.h"

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/*******************************************************************************
*                            Strutures Definiions                              *
********************************************************************************/

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/
/* To maintain info about the maximum allowed number of explicit bookings allowed */
static USHORT f_num_allowed_bookings = 0;


/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/


/*******************************************************************************
 *                  External API Definitions                                   *
 *******************************************************************************/

/* Sets the time before the event start that the PSC must
   post reminder to the application */
XSTATUS LPS_API_XSETUPSetReminderNotificationTime(_in_ XUSHORT duration)
{
    XSTATUS status = XSTATUS_OK;

    LPS_MUTEX_LOCK;

    status = XWRAP_SETUP_SetTimeBeforeReminder((XDURATION)duration *1000);
    LPS_API_XCtlgCreateReminderListToNotify();

    LPS_MUTEX_UNLOCK;

    return status;
}

/* Sets the number of Explicit bookings allowed */
XSTATUS LPS_API_SetNumberOfAllowedBookings(_in_ USHORT num_of_bookings)
{

    LPS_MUTEX_LOCK;

    f_num_allowed_bookings = num_of_bookings;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPS_API_XTVCONTROLSetNumberOfAllowedBookings: ",
        "maximum allowed number of explicit booking =%d ",f_num_allowed_bookings));

    LPS_MUTEX_UNLOCK;

    return XSTATUS_OK;
}

XSTATUS LPS_API_GetFatalErrorStatus(_in_out_ XDATA* pFatal_error_status)
{
    return XWRAP_UTIL_GetFatalErrorStatus(pFatal_error_status);
}

XSTATUS LPS_API_XTVShutDown(void)
{
    return XWRAP_INIT_XTV_Shutdown();
}

/*******************************************************************************
 *                  Public Function Definitions                                *
 *******************************************************************************/

XSTATUS LPSXSETUP_GetNumberOfAllowedBookings(_out_ USHORT *num_of_bookings)
{
    XSTATUS status = XSTATUS_PARAM_ERROR;

    if(num_of_bookings != NULL)
    {
        *num_of_bookings = f_num_allowed_bookings ;
        status = XSTATUS_OK;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XTVCONTROLGetNumberOfAllowedBookings ",
            " status=%d,num_of_bookings=%u",status,*num_of_bookings));
    }

    return status;
}

