/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_init.c
 *  \brief LPS initializaion.
 *
 *  This module is responsible for initialising LPS internal modules
 *
 *  \see lps_init.h
 *
 *  $$Author: Chinnusamy R $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/

#include <string.h>

#include "type.h"
#include "device.h"

#include "xtv1_037.h"
#include "xsignup.h"

#include "apitype.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_PPVR_SUPPORT
#include "system_common.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#endif /* FEATURE_PPVR_SUPPORT */

/* internal module headers */
#include "dvrwrapper.h"
#include "xwrap_rcm.h"
#include "lpsapi_common.h"
#include "lpsapi_event.h"
#include "lpsapi_xsetup.h"
#include "lpsapi_init.h"
#include "lpsapi_book.h"
#include "lpsapi_signup.h"
#include "lpsapi_list.h"

#include "lps_util.h"
#include "lps_xclient.h"
#include "lps_event.h"
#include "lps_xctlgser.h"
#include "lps_init.h"
#include "lps_debug.h"
#include "lps_rcm.h"
#include "lps_signup.h"
#ifndef ENABLE_EMD_SUPPORT
#include "sdbm.h"
#include "sdbm_common.h"
#include "lps_sdbm_pgin.h"
#endif

#if ((defined FEATURE_REMOTE_BOOKING) && (defined FEATURE_UNIFIED_PLANNER_SUPPORT))
#include "lps_remotebook.h"
#endif

#ifdef FEATURE_FOLDER_SUPPORT
#include "lps_tag.h"
#endif

#include "dvr_rcm.h"

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/
#define LPS_COMP_NAME "LPS"

/*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/
static XCLIENT_ID f_xtv_client_id = XCLIENT_ILLEGAL_ID;

#ifdef FEATURE_XTV_TWO_STEP_INIT
static LPS_SYSTEM_MODE f_system_mode = LPS_SYSTEM_MODE_NONE;
#endif /* FEATURE_XTV_TWO_STEP_INIT */

#ifdef ENABLE_EMD_SUPPORT
static DBC_CLIENT_HANDLE f_lps_pvr_db_client_handle;
#endif /* ENABLE_EMD_SUPPORT */

/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/
static XSTATUS InitializeBooking(LPS_SYSTEM_MODE mode_to_init);

#ifdef FEATURE_XTV_TWO_STEP_INIT
static XSTATUS UnInitializeBooking(LPS_SYSTEM_MODE mode_to_uninit);
static void SetSystemMode(LPS_SYSTEM_MODE system_mode);
#endif /* FEATURE_XTV_TWO_STEP_INIT */

#ifdef ENABLE_EMD_SUPPORT
extern SYSTEM_STATUS DBP_RegisterClientHandle(DBC_CLIENT_HANDLE client_handle);
#endif /* ENABLE_EMD_SUPPORT */


/*******************************************************************************
 *                        Public Function Definition                           *
 ******************************************************************************/
STATUS LPS_API_Init(void)
{
    /* Initialise the xtv event private data item order with respect to client specific */
    LPSXCTLGSER_InitializeXTVEventPrivateDataItemOrder();
    LPSXCTLGSER_InitGlobals();
    LPSRCM_InitGlobals();
    LPSSIGNUP_InitGlobals();
#ifdef FEATURE_REMOTE_BOOKING
    LPS_REMOTEBOOK_InitGlobals();
#endif

#ifdef FEATURE_XPUSH
    LPSXPUSH_InitGlobals();
#endif

    return OK;
}

/* As appengine is the controller of booking initializaion, this function will be
 * called during bootup/System state changes(PVR/LIVE) in AppEngine
 */
XSTATUS LPS_API_InitializeBooking(LPS_SYSTEM_MODE sysmode_to_init)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"LPS_API_InitializeBooking", "Entry"));
    LPS_MUTEX_LOCK;

    xstatus = InitializeBooking(sysmode_to_init);
#ifdef FEATURE_XTV_TWO_STEP_INIT
    SetSystemMode(sysmode_to_init);
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_InitializeBooking", "Exit"));

    return xstatus;
}

#ifdef FEATURE_XTV_TWO_STEP_INIT
XSTATUS LPS_API_UninitializeBooking(LPS_SYSTEM_MODE sysmode_to_uninit)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"LPS_API_UninitializeBooking", "Entry"));
    LPS_MUTEX_LOCK;

    xstatus = UnInitializeBooking(sysmode_to_uninit);

#ifdef FEATURE_PPVR_SUPPORT
#ifdef FEATURE_XTV_TWO_STEP_INIT
    SetSystemMode(LPS_SYSTEM_MODE_NONE);
#endif /* FEATURE_XTV_TWO_STEP_INIT */
#else
#ifdef FEATURE_USB_XTVLITE
    /* ULive02067676 - On each system mode transition update the engine state change to TRUE */
    LPSXCTLGSER_SetEngineStateChange(TRUE);
#endif/* FEATURE_USB_XTVLITE */
    SetSystemMode(LPS_SYSTEM_MODE_NONE);
#endif /* FEATURE_PPVR_SUPPORT */

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_UninitializeBooking", "Exit"));
    return xstatus;
}
#endif /* FEATURE_XTV_TWO_STEP_INIT */

XSTATUS LPS_API_GetXTVClientID(_out_ XCLIENT_ID *lps_xtv_client_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_MUTEX_LOCK;
    if((NULL != lps_xtv_client_id) && (f_xtv_client_id != XCLIENT_ILLEGAL_ID))
    {
        *lps_xtv_client_id = f_xtv_client_id;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_GetXTVClientID:", "f_xtv_client_id[%d]", f_xtv_client_id));
        xstatus = XSTATUS_OK;
    }

    LPS_MUTEX_UNLOCK;
    return xstatus;
}

#ifdef FEATURE_XTV_TWO_STEP_INIT
LPS_SYSTEM_MODE LPSINIT_GetSystemMode(void)
{
    return f_system_mode;
}
#endif /* FEATURE_XTV_TWO_STEP_INIT */

/*******************************************************************************
 *                  Local Function Definitions                                 *
 ******************************************************************************/

/* This funcion adds
 * > LPS a a client with XTV
 * > Registers callback to get the XCATALOG/XRCM notifications
 * > Opens all types of Xcatalogs
 * > Reads the properties which related to booking from Client module and sets
 *   with XTV
 */
static XSTATUS InitializeBooking(LPS_SYSTEM_MODE mode_to_init)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG priority = 0;
    NVRAM_GENERAL_SETTINGS general_settings = {0};
#ifdef ENABLE_EMD_SUPPORT
    DBC_CLIENT_INFO client_info = {{0}};
#endif /* ENABLE_EMD_SUPPORT */

#ifndef ENABLE_EMD_SUPPORT
    LPSSDBMPLUGIN_RegisterClient();
#endif

#if (defined FEATURE_USB_XTVLITE) || defined (FEATURE_DAI_ZAPPER)
    /*Setting the wrapper state according to Engine sate to decide wheter function
     *call should go to XTV or PSCLite*/
    DVRWRAP_SetCurrentMode((DVRWRAP_MODE)mode_to_init);
#endif
    /*Adding Engine as client with XTV/ PSCLite*/
    xstatus = LPSXCLIENT_Add((XUCHAR *) LPS_COMP_NAME, &f_xtv_client_id);

    if (xstatus == XSTATUS_OK)
    {
        if (f_xtv_client_id != XCLIENT_ILLEGAL_ID)
        {
            xstatus = LPSXCLIENT_Open(f_xtv_client_id, E_XCLIENT_NOTIFY_TYPE_FUNCTION,
                       (XCLIENT_notifyFUNC) LPSEVENT_PSCServerNotificationClBk);

#ifdef ENABLE_EMD_SUPPORT
            client_info.callback = (DBC_CallbackFunction)PVRDBPNotificationClBk;
            client_info.db_mask = DBC_DB_PLANNER_MASK ;
            APIStrCpy(client_info.name, (const UBYTE*) LPS_COMP_NAME);
            if (DP_API_STATUS_OK == DBC_RegisterClient(&client_info, &f_lps_pvr_db_client_handle))
            {
                DBP_RegisterClientHandle(f_lps_pvr_db_client_handle);
            }
#endif /* ENABLE_EMD_SUPPORT */

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "InitializeBooking:",
                "LPSXCLIENT_Open : xstatus[%d]", xstatus));

            /*Setting the all priorities with XTV/ PSCLite*/
            xstatus |= LPSXCLIENT_SetGroupNotificationMask(f_xtv_client_id,
                        LPS_XCLIENT_MSG_GROUP);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "InitializeBooking: ",
                "LPSXCLIENT_SetGroupNotificationMask : xstatus[%d]", xstatus));

            priority = CLIENT_GetSoftwareDownloadBookingPriority();
            xstatus |= LPSXCLIENT_SetMaxBookingPriority(f_xtv_client_id, priority);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "InitializeBooking: ",
                "LPSXCLIENT_SetMaxBookingPriority : xstatus[%d]", xstatus));

            priority = CLIENT_GetReviewBufferPriority();
            xstatus |= LPSXCLIENT_SetMinBookingPriority(f_xtv_client_id, priority);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "InitializeBooking: ",
                "LPSXCLIENT_SetMinBookingPriority : xstatus[%d]", xstatus));

            priority = CLIENT_GetUserExplicitEventBookingPriority();
            xstatus |= LPSXCLIENT_SetDefaultBookingPriority(f_xtv_client_id, priority);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "InitializeBooking: ",
                "LPSXCLIENT_SetDefaultBookingPriority : xstatus[%d]", xstatus));
        }
        else
        {
            xstatus = XSTATUS_ERROR;
        }
    }

    if (xstatus == XSTATUS_OK)
    {
        xstatus = LPSXCTLGSER_OpenGeneralCatalogs();
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "InitializeBooking: ",
            "LPSXCTLGSER_OpenGeneralCatalogs : xstatus[%d]", xstatus));

        if (mode_to_init == LPS_SYSTEM_MODE_PVR)
        {
            xstatus |= LPSXCTLGSER_OpenPVRCatalogs();
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "InitializeBooking: ",
                "LPSXCTLGSER_OpenPVRCatalogs : xstatus[%d]", xstatus));

            xstatus |= LPSSIGNUP_Init();
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "InitializeBooking: ",
                "LPSSIGNUP_Init : xstatus[%d]", xstatus));

#ifdef FEATURE_FOLDER_SUPPORT
            xstatus |= LPSTAG_Initialise();
#endif
        }

        xstatus |= LPSRCM_Init();
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "InitializeBooking: ",
            "LPSRCM_Init : xstatus[%d]", xstatus));

        xstatus |= STORAGE_API_GetGeneralSettings(&general_settings);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "InitializeBooking: ",
            "STORAGE_API_GetGeneralSettings : xstatus[%d]", xstatus));

        if(xstatus == XSTATUS_OK)
        {
            xstatus = LPS_API_XSETUPSetReminderNotificationTime(
                        (XUSHORT)general_settings.booked_program_alert_time);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "InitializeBooking: ",
                "LPS_API_XSETUPSetReminderNotificationTime : xstatus[%d]", xstatus));

            xstatus |= LPS_API_SetNumberOfAllowedBookings(
                        EPGE_NV_NUM_ALLOWED_BOOKINGS);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "InitializeBooking: ",
                "LPS_API_SetNumberOfAllowedBookings : xstatus[%d]", xstatus));
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "InitializeBooking: ",
            "Failed to Initialize XTV : xstatus[%d]", xstatus));
    }

#if (defined FEATURE_USB_XTVLITE) || defined (FEATURE_DAI_ZAPPER)
    if(xstatus == XSTATUS_OK)
    {
        DVRWRAP_CommitMode(TRUE);

        /* Reminder notification will be sent on
         * ENGAPISystemRegisterApplicationActiveStatus/LPS_API_MonitorReminderNotification
         * once App active
         */
#ifndef FEATURE_OPEN_APP_SUPPORT
        LPSXCTLGSER_ResendReminderNotification();
#endif /* !FEATURE_OPEN_APP_SUPPORT */
    }
    else
    {
        DVRWRAP_CommitMode(FALSE);
    }
#endif

#if defined (FEATURE_XPUSH) || defined (DAI_BDL_DELIVERY)
    xstatus |= LPSXPUSH_Init();
#endif

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "InitializeBooking: ",
             " xstatus[%d]", xstatus));

    return xstatus;
}

#ifdef FEATURE_XTV_TWO_STEP_INIT
static XSTATUS UnInitializeBooking(LPS_SYSTEM_MODE mode_to_uninit)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    /*If system is in Live mode then closing  PSCLIte catalog and If system is
     *in PVR mode then closing  XTV catalogs*/
    LPSXCTLGSER_CloseAllCatalogs();

    xstatus = LPSRCM_DeInit();
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UnInitializeBooking: ",
        "LPSRCM_DeInit : xstatus[%d]", xstatus));	

    xstatus |= LPSXCLIENT_Close(f_xtv_client_id);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UnInitializeBooking: ",
        "LPSXCLIENT_Close : xstatus[%d]", xstatus));

    xstatus |= LPSXCLIENT_Delete(f_xtv_client_id);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UnInitializeBooking: ",
        "LPSXCLIENT_Delete : xstatus[%d]", xstatus));

    if(xstatus == XSTATUS_OK)
    {
        f_xtv_client_id = XCLIENT_ILLEGAL_ID;
    }

    if(LPS_SYSTEM_MODE_PVR == mode_to_uninit)
    {
        /*Uninitializing the SIGNUP module with XTV.SIGNUP will not send any
         *notification to Engine after uninitialization*/
        xstatus |= LPSSIGNUP_DeInit();
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UnInitializeBooking: ",
            "XTVSIGNUP_DeInit : xstatus[%d]", xstatus));

#ifdef FEATURE_FOLDER_SUPPORT
        xstatus |= LPSTAG_Terminate();
#endif

    }
    return xstatus;
}

static void SetSystemMode(LPS_SYSTEM_MODE system_mode)
{
    f_system_mode = system_mode;
}

#endif /* FEATURE_XTV_TWO_STEP_INIT */

