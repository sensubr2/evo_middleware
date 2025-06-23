/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_xclient.c
 *  \brief LPS XCLIENT SERVICES.
 *
 *  This module is responsible for providing the services of XCLIENT modules
 *
  *  \see lps_xclient.c
 *
 *  $$Author: $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "coredbg.h"
#include "apixdbg.h"

/* LPS includes */
#include "xwrap_client.h"
#include "lpsapi_xclient.h"
#include "lps_xclient.h"
#include "lps_debug.h"

#include "dvr_client.h"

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
/****************Functions Internal To LPS ******************************/

XSTATUS LPS_API_RegisterWithXCLIENT(_in_ LPS_XCLIENT_PARAMS *register_params,
    _out_ XCLIENT_ID *xtv_client_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if ((NULL == register_params) || (NULL == xtv_client_id))
    {
        return xstatus;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_RegisterWithXCLIENT:",
        "client name = %s ", register_params->client_name));

    /*Adding client with XTV/ PSCLite*/
    xstatus = XWRAP_CLIENT_Add(register_params->client_name, xtv_client_id);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_RegisterWithXCLIENT:",
        "*xtv_client_id name = %ld ", *xtv_client_id));

    if((xstatus == XSTATUS_OK) && (*xtv_client_id != XCLIENT_ILLEGAL_ID))
    {
        xstatus = XWRAP_CLIENT_Open(*xtv_client_id, E_XCLIENT_NOTIFY_TYPE_FUNCTION,
                   register_params->func);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_RegisterWithXCLIENT:",
            "XWRAP_CLIENT_Open : xstatus = %ld ", xstatus));

        xstatus |= XWRAP_CLIENT_SetPropNumber(*xtv_client_id,
                    E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, register_params->notify_group_mask);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_RegisterWithXCLIENT:",
            "XWRAP_CLIENT_SetPropNumber : xstatus = %ld ", xstatus));
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, "LPS_API_RegisterWithXCLIENT:",
           "Failed to add as a XTV client for [%s]", register_params->client_name));
    }

    return xstatus;
}

XSTATUS LPS_API_UnregisterWithXCLIENT(_in_ XCLIENT_ID xtv_client_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = XWRAP_CLIENT_Close(xtv_client_id);
    xstatus |= XWRAP_CLIENT_Delete(xtv_client_id);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_UnregisterWithXCLIENT:",
        "xstatus = %ld ", xstatus));

    return xstatus;
}

/* Adds the lps client to PSC Server */
XSTATUS LPSXCLIENT_Add(_in_ XUCHAR * xtv_client_name,
    _out_ XCLIENT_ID *lps_xtv_client_id)
{
    XCLIENT_ID lps_xclientid = XCLIENT_ILLEGAL_ID;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_Add:",
        "Xclient name = %s ",xtv_client_name));

    xstatus = XWRAP_CLIENT_Add(xtv_client_name, &lps_xclientid);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_Add:",
        "Xclient add xstatus = %d & lps client id = %ld", xstatus,lps_xclientid));

    if (xstatus == XSTATUS_OK)
    {
        *lps_xtv_client_id = lps_xclientid;
    }

    return xstatus;
}

/* Deletes the lps client from PSC Server */
XSTATUS LPSXCLIENT_Delete(_in_ XCLIENT_ID lps_xtv_client_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPSXCLIENT_Close(lps_xtv_client_id);

    if(xstatus == XSTATUS_OK)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_Delete:",
            " for client Id = %u ",lps_xtv_client_id));

        xstatus = XWRAP_CLIENT_Delete(lps_xtv_client_id);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_Delete: ",
            "Xclient delete return xstatus = %d",xstatus));
    }

    return xstatus;
}

/* Opens the lps client from PSC Server */
XSTATUS LPSXCLIENT_Open(_in_ XCLIENT_ID lps_xtv_clientid,
        _in_ XCLIENT_NOTIFY_TYPE lps_xtv_client_notification_type,
        _in_ XCLIENT_notifyFUNC lps_xtv_client_notification_function)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_Open: ",
        "for client Id = %u, Notify Type = %u notify func = %u", lps_xtv_clientid,
        lps_xtv_client_notification_type,lps_xtv_client_notification_function));

    xstatus = XWRAP_CLIENT_Open (lps_xtv_clientid, lps_xtv_client_notification_type,
                    lps_xtv_client_notification_function);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_Open: ",
        "XCLIENT_Open xstatus = %d",xstatus));

    return xstatus;
}

/* Close the lps client in PSC Server */
XSTATUS LPSXCLIENT_Close(_in_ XCLIENT_ID lps_xtv_client_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPSXCLIENT_Close: ",
        "for client Id = %u ",lps_xtv_client_id));

    xstatus = XWRAP_CLIENT_Close (lps_xtv_client_id);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_Close: ",
        "XCLIENT_Close xstatus = %d",xstatus));

    return xstatus;
}

/* Checks whether lps client is open in PSC Server */
XSTATUS LPSXCLIENT_IsOpen(_in_ XCLIENT_ID lps_xtv_client_id,
        _out_ XBOOL *lps_xtv_client_is_open)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_IsOpen: ",
        "for client Id = %u ", lps_xtv_client_id));

    xstatus = XWRAP_CLIENT_IsOpen (lps_xtv_client_id, lps_xtv_client_is_open);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_IsOpen: ",
        "XCLIENT_IsOpen xstatus = %d & is open = %ld", xstatus,
        *lps_xtv_client_is_open));

    return xstatus;
}

/* Get the lps client name from PSC Server */
XSTATUS LPSXCLIENT_GetName(_in_ XCLIENT_ID lps_xtv_client_id,
        _out_ XUCHAR *lps_xtv_client_name)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = XWRAP_CLIENT_GetPropString (lps_xtv_client_id,
                    E_XCLIENT_PROP_NAME, lps_xtv_client_name);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_GetName: ",
        "XCLIENT_GetPropString xstatus = %d & client name = %s", xstatus,
        lps_xtv_client_name));

    return xstatus;
}

/* Get the lps client id from PSC Server */
XSTATUS LPSXCLIENT_GetIdFromName(_in_ XUCHAR *lps_xtv_client_name,
        _out_ XCLIENT_ID *lps_xtv_client_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = XWRAP_CLIENT_FindByName(lps_xtv_client_name, lps_xtv_client_id);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_GetIdFromName: ",
        "XCLIENT_FindByName xstatus = %d & client id =%ld", xstatus,*lps_xtv_client_id));

    return xstatus;
}

/* Get the lps client version from PSC Server */
XSTATUS LPSXCLIENT_GetVersion(_in_ XCLIENT_ID lps_xtv_client_id,
        _out_ XULONG *lps_xtv_client_version)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = XWRAP_CLIENT_GetPropNumber (lps_xtv_client_id,
                    E_XCLIENT_PROP_VERSION, lps_xtv_client_version);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_GetVersion: ",
        "lps_xtv_client_version = %u,xstatus = %d", *lps_xtv_client_version,xstatus));

    return xstatus;
}

/* Set the lps client default booking priority in PSC Server */
XSTATUS LPSXCLIENT_SetDefaultBookingPriority(_in_ XCLIENT_ID lps_xtv_client_id,
        _in_ XULONG default_event_booking_priority)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCLIENT_SetDefaultBookingPriority: ", "Setting default booking priority = %u",
        default_event_booking_priority));

    xstatus = XWRAP_CLIENT_SetPropNumber (lps_xtv_client_id,
                E_XCLIENT_PROP_BOOKING_PRIORITY, default_event_booking_priority);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCLIENT_SetDefaultBookingPriority: ",
        "XCLIENT_SetPropNumber xstatus = %d",xstatus));

    return xstatus;
}

/* Get the lps client default booking priority from PSC Server */
XSTATUS LPSXCLIENT_GetDefaultBookingPriority(_in_ XCLIENT_ID lps_xtv_client_id,
    _out_ XULONG *default_event_booking_priority)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = XWRAP_CLIENT_GetPropNumber (lps_xtv_client_id,
                    E_XCLIENT_PROP_BOOKING_PRIORITY, default_event_booking_priority);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCLIENT_GetDefaultBookingPriority: ",
        "get default_event_booking_priority = %u & xstatus = %d",
        *default_event_booking_priority,xstatus));

    return xstatus;
}

/* Set the lps client min booking priority in PSC Server */
XSTATUS LPSXCLIENT_SetMinBookingPriority(_in_ XCLIENT_ID lps_xtv_client_id,
    _in_ XULONG min_event_booking_priority)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCLIENT_SetMinBookingPriority: ",  "Setting min booking priority = %u",
        min_event_booking_priority));

    xstatus = XWRAP_CLIENT_SetPropNumber (lps_xtv_client_id,
                    E_XCLIENT_PROP_MIN_PRIORITY, min_event_booking_priority);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCLIENT_SetMinBookingPriority: ", "XCLIENT_SetPropNumber xstatus = %d",
        xstatus));

    return xstatus;
}

/* Get the lps client min booking priority from PSC Server */
XSTATUS LPSXCLIENT_GetMinBookingPriority(_in_ XCLIENT_ID lps_xtv_client_id,
    _out_ XULONG *min_event_booking_priority)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = XWRAP_CLIENT_GetPropNumber (lps_xtv_client_id,
                E_XCLIENT_PROP_MIN_PRIORITY, min_event_booking_priority);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCLIENT_GetMinBookingPriority: ",
        "XCLIENT_GetPropNumber min_event_booking_priority = %u & xstatus = %d",
        *min_event_booking_priority,xstatus));

    return xstatus;
}


/* Set the lps client max booking priority in PSC Server */
XSTATUS LPSXCLIENT_SetMaxBookingPriority(_in_ XCLIENT_ID lps_xtv_client_id,
        _in_ XULONG max_event_booking_priority)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCLIENT_SetMaxBookingPriority: ", "Setting max booking priority = %u",
        max_event_booking_priority));

    xstatus = XWRAP_CLIENT_SetPropNumber (lps_xtv_client_id,
                E_XCLIENT_PROP_MAX_PRIORITY, max_event_booking_priority);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCLIENT_SetMaxBookingPriority: ", "XCLIENT_SetPropNumber xstatus = %d",
        xstatus));

    return xstatus;
}

/* Get the lps client max booking priority from PSC Server */
XSTATUS LPSXCLIENT_GetMaxBookingPriority(_in_ XCLIENT_ID lps_xtv_client_id,
    _out_ XULONG *max_event_booking_priority)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = XWRAP_CLIENT_GetPropNumber (lps_xtv_client_id,
                E_XCLIENT_PROP_MAX_PRIORITY, max_event_booking_priority);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCLIENT_GetMaxBookingPriority: ",
        "XCLIENT_GetPropNumber max_event_booking_priority = %u & xstatus = %d",
        *max_event_booking_priority, xstatus));

    return xstatus;
}

/* Set the lps client catalog notification mask of event notifaication
 * from PSC Server to LPS
 */
XSTATUS LPSXCLIENT_SetGroupNotificationMask(_in_ XCLIENT_ID lps_xtv_client_id,
    _in_ XULONG xtv_notification_mask)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPSXCLIENT_SetDefaultBookingPriority: ",
        "Setting group notfication mask = %u", xtv_notification_mask));

    xstatus = XWRAP_CLIENT_SetPropNumber (lps_xtv_client_id,
                E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, xtv_notification_mask);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_SetGroupNotificationMask: ",
        "XCLIENT_SetPropNumber xstatus = %d",xstatus));

    return xstatus;
}

/* Get the lps client catalog notification mask of event notifaication
 * from PSC Server to LPS
 */
XSTATUS LPSXCLIENT_GetGroupNotificationMask(_in_ XCLIENT_ID lps_xtv_client_id,
    _out_ XULONG *xtv_notification_mask)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = XWRAP_CLIENT_GetPropNumber (lps_xtv_client_id,
               E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, xtv_notification_mask);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_GetGroupNotificationMask: ",
        "Get xtv_notification_mask = %u & xstatus = %d", *xtv_notification_mask, xstatus));

    return xstatus;
}

/* Set the lps client catalog notification for private item mask of event notifaication
 * from PSC Server to LPS
 */
XSTATUS LPSXCLIENT_SetPrivateGroupNotificationMask(_in_ XCLIENT_ID lps_xtv_client_id,
    _in_ XULONG xtv_notification_mask)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCLIENT_SetDefaultBookingPriority: ",
        "Setting private group notfication mask = %u", xtv_notification_mask));

    xstatus = XWRAP_CLIENT_SetPropNumber (lps_xtv_client_id,
               E_XCLIENT_PROP_EVENT_MASK_PRIVATE_ITEMS, xtv_notification_mask);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCLIENT_SetPrivateGroupNotificationMask: ",
        "XCLIENT_SetPropNumber xstatus = %d",xstatus));

    return xstatus;
}

/* Get the lps client catalog notification for private item mask of event notification
 * from PSC Server to LPS
 */
XSTATUS LPSXCLIENT_GetPrivateGroupNotificationMask(_in_ XCLIENT_ID lps_xtv_client_id,
    _out_ XULONG *xtv_notification_mask)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = XWRAP_CLIENT_GetPropNumber (lps_xtv_client_id,
                    E_XCLIENT_PROP_EVENT_MASK_PRIVATE_ITEMS, xtv_notification_mask);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSXCLIENT_GetPrivateGroupNotificationMask: ",
        "Get xtv_notification_mask = %u & xstatus = %d",*xtv_notification_mask,xstatus));

    return xstatus;
}

/* Set Private Cache of lps client in PSC Server */
XSTATUS LPSXCLIENT_SetDataCache(_in_ XCLIENT_ID lps_xtv_client_id,
        _in_ XCDATA *xtv_app_data_cache)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = XWRAP_CLIENT_SetPropData(lps_xtv_client_id,
               E_XCLIENT_PROP_APP_DATA_CACHED, xtv_app_data_cache);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_SetDataCache: ",
        "XCLIENT_SetPropData xstatus = %d",xstatus));

    return xstatus;
}

/* Get Private Cache of lps client From PSC Server */
XSTATUS LPSXCLIENT_GetDataCache(_in_ XCLIENT_ID lps_xtv_client_id,
        _out_ XCDATA *xtv_app_data_cache)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = XWRAP_CLIENT_SetPropData(lps_xtv_client_id,
                E_XCLIENT_PROP_APP_DATA_CACHED, xtv_app_data_cache);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_GetDataCache: ",
        "XCLIENT_SetPropData xstatus = %d",xstatus));

    return xstatus;
}

/* Set Private Cache of lps client in PSC Server */
XSTATUS LPSXCLIENT_SetExtendedDataCache(_in_ XCLIENT_ID lps_xtv_client_id,
        _in_ XCDATA *xtv_app_data_cache)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = XWRAP_CLIENT_SetPropData(lps_xtv_client_id,
                E_XCLIENT_PROP_APP_DATA_EXTENDED, xtv_app_data_cache);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_SetExtendedDataCache: ",
        "XCLIENT_SetPropData xstatus = %d",xstatus));

    return xstatus;
}

/* Get Private Cache of lps client from PSC Server */
XSTATUS LPSXCLIENT_GetExtendedDataCache(_in_ XCLIENT_ID lps_xtv_client_id,
    _out_ XCDATA *xtv_app_data_cache)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = XWRAP_CLIENT_SetPropData(lps_xtv_client_id,
                E_XCLIENT_PROP_APP_DATA_EXTENDED, xtv_app_data_cache);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSXCLIENT_GetExtendedDataCache: ",
        "XCLIENT_SetPropData xstatus = %d",xstatus));

    return xstatus;
}

