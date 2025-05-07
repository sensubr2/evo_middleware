/*****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************/
/******************************************************************************
*
*  Project Name        :  core
*  Task/Module Name    :  swupgrade
*  File Name           :  swupgrade.c
*  Author              :  Vasundhara Kamat
*
*  Description         :  Core interface to handle device SW upgrade
*                      :
*
******************************************************************************/
/******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.74  $$Author:   vasundhara kamat  $$Date:  apr 23 2018 15:16:56  $
*
******************************************************************************/
/* ANSI includes */

/* Gerneral includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* CiscoSafeC includes */
#include <safe_lib.h>


/* API includes */
#include "apitype.h"
#include "api_voice_recog.h"
#include "api_dev_swupgrade.h"
#include "apixdbg.h"


/* Intermodule includes */
#include "SWupgrade_common.h"

/* Intramodule includes */
#include "coretask.h"
#include "apievent.h"
#include "coredbg.h"
#include "voicerecogtask.h"
#include "swupgradeevent.h"
#include "swupgrade.h"
#include "swupgrade_session.h"
#include "SWUpgradeService.hpp"
#include "swupgrade_rfremote.h"

static void GetUniqueSessionId(ULONG * session_id);
static SW_UPGRADE_API_STATUS ActionSwupgradeCreateSession(void *payload);
static SW_UPGRADE_API_STATUS ActionSwupgradeDestroySession(void *payload);
static SW_UPGRADE_API_STATUS ActionSwupgradeSetParams(void *payload);
static SW_UPGRADE_API_STATUS ActionSwupgradeTrigger(void *payload);
static SW_UPGRADE_API_STATUS ActionSwupgradeGetDevSwVersion(void *payload);
static SW_UPGRADE_API_STATUS ActionCheckSwupgrade(void *payload);
static SW_UPGRADE_API_STATUS ActionGetSwupgradeStatus(void *payload);
static SW_UPGRADE_API_STATUS ActionSwupgradeCancel(void *payload);

/*******************************************************************************
 *  Function Name : GetSessionId
 *  Description   : This API is to create and  unique session id
 *  Parameters    : None
 *
 *  Returns       :  ULONG * session_id
 ******************************************************************************/
static ULONG GetSessionId()
{
    static ULONG unique_id = SW_UPGRADE_INVALID_SESSION_ID;

    unique_id++;
    /*Checking for the max reached*/
    if(SW_UPGRADE_INVALID_SESSION_ID == unique_id)
    {
        unique_id++;
    }

    return unique_id;
}

/*******************************************************************************
 *  Function Name     : ActionSwupgradeCreateSession
 *  Description       : Handler for creating SWUpgrade session
 *  Parameters        : [IN]void *payload
 *
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
static SW_UPGRADE_API_STATUS ActionSwupgradeCreateSession(void *payload)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    SW_UPGRADE_PL_CREATE_SESSION *session_payload = (SW_UPGRADE_PL_CREATE_SESSION*)payload;
    SWUPGRADE_SESSION *new_session = NULL;
    STATUS stat = NOT_OK;
    USHORT len = 0;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionSwupgradeCreateSession","ENTRY!!!"));

    if ((session_payload != NULL) && (session_payload->device_info != NULL))
    {
        if (session_payload->device_info->device_id_len <= SW_UPGRADE_DEV_ID_LEN_MAX)
        {
            if (SwUpgradeSessionCheckIfAlreadyExist(*(session_payload->device_info)) == FALSE)
            {
                if ((stat = SwupgradeSessionRequestObj(&new_session)) == OK)
                {
                    new_session->device_type = session_payload->device_info->device;
                    new_session->device_id_length = session_payload->device_info->device_id_len;
                    len = session_payload->device_info->device_id_len;
                    if (EOK != memcpy_s(new_session->device_id, SW_UPGRADE_DEV_ID_LEN_MAX, session_payload->device_info->device_id, len))
                    {
                        SWUPGRADE_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ActionSwupgradeCreateSession","memcpy_s failed "));
                        return SW_UPGRADE_STATUS_NOT_OK;
                    }
                    new_session->session_id = GetSessionId();
                    *(session_payload->session_id) = new_session->session_id;
                    status = SW_UPGRADE_STATUS_OK;
                }
                else if (stat == NOT_OK)
                {
                    status = SW_UPGRADE_STATUS_MAX_SESSION_EXCEEDED ;
                }
            }
            else
            {
                status = SW_UPGRADE_STATUS_NOT_OK ;/* Multiple sessions not allowed */
            }
        }
    }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionSwupgradeCreateSession","Status %x",status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionSwupgradeCreateSession","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name     : ActionSwupgradeDestroySession
 *  Description       : Handler for destroying SWUpgrade session
 *  Parameters        : [IN]void *payload
 *
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
static SW_UPGRADE_API_STATUS ActionSwupgradeDestroySession(void *payload)
{
    ULONG session_id = SW_UPGRADE_INVALID_SESSION_ID;
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    SWUPGRADE_SESSION *session = NULL;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionSwupgradeDestroySession","ENTRY!!!"));

    if (payload != NULL)
    {
        session_id = *((ULONG*)(payload));
        if (SwupgradeSessionGetObjBySessionId(session_id, &session) == OK)
        {
            SwupgradeSessionReleaseObj(session);
            status = SW_UPGRADE_STATUS_OK;
        }
        else
        {
            status = SW_UPGRADE_STATUS_NOT_OK;/* No session found for the given session id */
        }
    }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionSwupgradeDestroySession","Status %x",status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionSwupgradeDestroySession","EXIT!!!"));
    return status;
}
/*******************************************************************************
 *  Function Name     : ActionSwupgradeSetParams
 *  Description       : Handler for setting the SWUpgrade params
 *  Parameters        : [IN]void *payload
 *
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
static SW_UPGRADE_API_STATUS ActionSwupgradeSetParams(void *payload)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    SW_UPGRADE_PL_SET_PARAMS set_param_payload = {0};
    SWUPGRADE_SESSION *session = NULL;
    SW_UPGRADE_MODE upgrade_mode = SW_UPGRADE_MODE_INVALID;
    SW_UPGRADE_SRC_INFO source_info = {0};
    SW_UPGRADE_PARAMS *upgrade_params = NULL;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionSwupgradeSetParams","ENTRY!!!"));

    if (payload != NULL)
    {
        set_param_payload = *((SW_UPGRADE_PL_SET_PARAMS*)(payload));
        if (SwupgradeSessionGetObjBySessionId(set_param_payload.session_id, &session) == OK)
        {
            switch (session->device_type)
            {
                case SW_UPGRADE_DEVICE_TYPE_RF4CE:
                {
                    upgrade_params = set_param_payload.upgrade_params;
                    status = SwupgradeRFRemoteSetParams((UBYTE*)(session->device_id), (session->device_id_length), set_param_payload.upgrade_params);
                }
                break;

                default:
                break;
            }
        }
        else
        {
            status = SW_UPGRADE_STATUS_NOT_OK; /* No session found for the given session id */
        }
    }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionSwupgradeSetParams","Status %x",status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionSwupgradeSetParams","EXIT!!!"));
    return status;
}


/*******************************************************************************
 *  Function Name     : ActionSwupgradeTrigger
 *  Description       : Triggers the SW Upgrade
 *  Parameters        : [IN]void *payload
 *
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
static SW_UPGRADE_API_STATUS ActionSwupgradeTrigger(void *payload)
{
    ULONG session_id = SW_UPGRADE_INVALID_SESSION_ID;
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    SWUPGRADE_SESSION *session = NULL;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionSwupgradeTrigger","ENTRY!!!"));

    if (payload != NULL)
    {
        session_id = *((ULONG*)(payload));
        if (SwupgradeSessionGetObjBySessionId(session_id, &session) == OK)
        {
            switch (session->device_type)
            {
                case SW_UPGRADE_DEVICE_TYPE_RF4CE:
                {
                    status = SwupgradeRFRemoteUpgrade(session->device_id, session->device_id_length);
                }
                    break;
                default:
                    break;

            }
        }
        else
        {
            status = SW_UPGRADE_STATUS_NOT_OK; /* No session found for the given session id */
        }
    }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionSwupgradeTrigger","Status %x",status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionSwupgradeTrigger","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name     : ActionSwupgradeGetDevSwVersion
 *  Description       : Triggers the SW Upgrade
 *  Parameters        : [IN]void *payload
 *
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
static SW_UPGRADE_API_STATUS ActionSwupgradeGetDevSwVersion(void *payload)
{
    SW_UPGRADE_PL_DEV_SW_VERSION version_payload;
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    SW_UPGRADE_DEVICE *device_info_p = NULL;
    UBYTE *device_id = NULL;
    USHORT dev_id_length = 0;
    UBYTE *sw_version = NULL;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionSwupgradeGetDevSwVersion","ENTRY!!!"));

    if (payload != NULL)
    {
        version_payload = *((SW_UPGRADE_PL_DEV_SW_VERSION*)(payload));
        device_info_p = version_payload.device_info;
        if (device_info_p != NULL)
        {
            switch (device_info_p->device)
            {
                case SW_UPGRADE_DEVICE_TYPE_RF4CE:
                {
                    device_id  = device_info_p->device_id;
                    sw_version = version_payload.sw_version;
                    dev_id_length = device_info_p->device_id_len;
                    status = SwupgradeRFRemoteGetDevSWVersion(device_id, dev_id_length, sw_version);
                }
                    break;
                default:
                    break;
            }
        }
    }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionSwupgradeGetDevSwVersion","Status %x", status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionSwupgradeGetDevSwVersion","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name     : ActionCheckSwupgrade
 *  Description       : Checks if SW Upgrade is required or not
 *  Parameters        : [IN]void *payload
 *
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
static SW_UPGRADE_API_STATUS ActionCheckSwupgrade(void *payload)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    SW_UPGRADE_PL_CHECK_UPGRADE *upgrade_chk_pld = NULL;
    SWUPGRADE_SESSION *session = NULL;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionCheckSwupgrade","ENTRY!!!"));

    if (payload != NULL)
    {
        upgrade_chk_pld = ((SW_UPGRADE_PL_CHECK_UPGRADE*)(payload));
        if (SwupgradeSessionGetObjBySessionId(upgrade_chk_pld->session_id, &session) == OK)
        {
            switch (session->device_type)
            {
                case SW_UPGRADE_DEVICE_TYPE_RF4CE:
                {
                    status = SwupgradeRFRemoteCheckUpgrade(session->device_id,
                                                       session->device_id_length,
                                                       upgrade_chk_pld->sw_upgrade_params,
                                                       upgrade_chk_pld->upradability_info);
                }
                    break;
                default:
                    break;
            }
        }
        else
        {
            status = SW_UPGRADE_STATUS_NOT_OK; /* No session found for the given session id */
        }
    }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionCheckSwupgrade","Status %x",status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionCheckSwupgrade","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name     : ActionGetSwupgradeStatus
 *  Description       : Gets the sw upgrade status
 *  Parameters        : [IN]void *payload
 *
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
static SW_UPGRADE_API_STATUS ActionGetSwupgradeStatus(void *payload)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    SW_UPGRADE_PL_GET_STATUS *get_status_pld = NULL;
    SWUPGRADE_SESSION *session = NULL;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionGetSwupgradeStatus","ENTRY!!!"));

    if (payload != NULL)
    {
        get_status_pld = ((SW_UPGRADE_PL_GET_STATUS*)(payload));
        if (SwupgradeSessionGetObjBySessionId(get_status_pld->session_id, &session) == OK)
        {
            switch (session->device_type)
            {
                case SW_UPGRADE_DEVICE_TYPE_RF4CE:
                {
                    status = SwupgradeRFRemoteGetStatus(session->device_id,
                                                        session->device_id_length,
                                                        get_status_pld->status_info);
                }
                    break;
                default:
                    break;
            }
        }
        else
        {
            status = SW_UPGRADE_STATUS_NOT_OK; /* No session found for the given session id */
        }
    }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionGetSwupgradeStatus","Status %x",status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionGetSwupgradeStatus","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name     : ActionSwupgradeCancel
 *  Description       : Cancel the SW Upgrade
 *  Parameters        : [IN]void *payload
 *
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
static SW_UPGRADE_API_STATUS ActionSwupgradeCancel(void *payload)
{
    ULONG session_id = SW_UPGRADE_INVALID_SESSION_ID;
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    SWUPGRADE_SESSION *session = NULL;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ActionSwupgradeCancel","ENTRY!!!"));

    if (payload != NULL)
    {
        session_id = *((ULONG*)(payload));
        if (SwupgradeSessionGetObjBySessionId(session_id, &session) == OK)
        {
            switch (session->device_type)
            {
                case SW_UPGRADE_DEVICE_TYPE_RF4CE:
                {
                    status = SwupgradeRFRemoteUpgradeCancel(session->device_id, session->device_id_length);
                }
                    break;
                default:
                    break;

            }
        }
        else
        {
            status = SW_UPGRADE_STATUS_NOT_OK; /* No session found for the given session id */
        }
    }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ActionSwupgradeCancel","Status %x",status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ActionSwupgradeCancel","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name : HandleSwupgradeEvents
 *  Description   : Handler for processing swupgrade related events
 *  Parameters    : [IN] event    : event
 *                  [IN] *payload : pointer to payload
 *
 *  Returns       : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
SW_UPGRADE_API_STATUS HandleSwupgradeEvents(ULONG event, void *payload)
{
    SW_UPGRADE_API_STATUS ret_status = SW_UPGRADE_STATUS_NOT_OK;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HandleSwupgradeEvents","ENTRY!!!"));
    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleSwupgradeEvents","event %x",event));

    switch (event)
    {
        case SW_UPGRADE_EV_GET_DEV_SW_VERSION:
        {
            ret_status = ActionSwupgradeGetDevSwVersion(payload);
        }
            break;
        case SW_UPGRADE_EV_CREATE_SESSION:
        {
            ret_status = ActionSwupgradeCreateSession(payload);
        }
            break;
        case SW_UPGRADE_EV_DESTROY_SESSION:
        {
            ret_status = ActionSwupgradeDestroySession(payload);
        }
            break;
        case SW_UPGRADE_EV_SET_UPGRADE_PARAMS:
        {
            ret_status = ActionSwupgradeSetParams(payload);
        }
            break;

        case SW_UPGRADE_EV_UPGRADE_DEV_SW:
        {
            ret_status = ActionSwupgradeTrigger(payload);
        }
            break;

        case SW_UPGRADE_EV_CHECK_SW_UPGRADE:
        {
            ret_status = ActionCheckSwupgrade(payload);
        }
            break;

        case SW_UPGRADE_EV_GET_SW_UPGRADE_STATUS:
        {
            ret_status = ActionGetSwupgradeStatus(payload);
        }
            break;

        case SW_UPGRADE_EV_SW_UPGRADE_CANCEL:
        {
            ret_status = ActionSwupgradeCancel(payload);
        }
            break;

        default:
        {
            SWUPGRADE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SWUPGRADE_DBG","event[%X] not handled", event));
            break;
        }
    }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "HandleSwupgradeEvents","Status %x",ret_status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HandleSwupgradeEvents","ENTRY!!!"));
    return ret_status;
}

