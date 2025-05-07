/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CORE
*  Task/Module Name    :    SWUPGRADE
*  File Name           :    swupgrade_session.c
*  Author              :    Vasundhara Kamat
*  Originated          :    24/04/2018 13:35:55
*
*  Description         :    Implements the session related functionality for SW upgrade
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vasundharak  $$Date:   apr 24 2018 15:39:58  $
*
******************************************************************************/

/* General includes */
#include <string.h>
#include "type.h"

/* Intermodule includes */
#include "coredbg.h"

/* CiscoSafeC includes */
#include <safe_lib.h>

/*API Include*/
#include "apitype.h"
#include "apixdbg.h"
#include "api_dev_swupgrade.h"

/* Intramodule includes */
#include "swupgrade_session.h"

/* Session object pool */
static SWUPGRADE_SESSION f_swupgrade_session_list[SWUPGRADE_MAX_NUM_SESSIONS];

/******************************************************************************
 *
 *  Function Name : SwupgradeSessionInit
 *  Description   : Initialise swupgrade session object
 *  Params        : None
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void SwupgradeSessionInit(void)
{
    USHORT obj_list_indx = 0;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SwupgradeSessionInit","ENTRY!!!"));

    for (obj_list_indx = 0; obj_list_indx < SWUPGRADE_MAX_NUM_SESSIONS; obj_list_indx++)
    {
        f_swupgrade_session_list[obj_list_indx].in_use = FALSE;
        f_swupgrade_session_list[obj_list_indx].session_id = SW_UPGRADE_INVALID_SESSION_ID;
        f_swupgrade_session_list[obj_list_indx].device_type = SW_UPGRADE_DEVICE_TYPE_INVALID;
        memset_s(&f_swupgrade_session_list[obj_list_indx].device_id, SW_UPGRADE_DEV_ID_LEN_MAX, 0, SW_UPGRADE_DEV_ID_LEN_MAX);
    }

    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SwupgradeSessionInit","EXIT!!!"));
}



/******************************************************************************
 *
 *  Function Name : SwUpgradeSessionCheckIfAlreadyExist
 *  Description   : Check if there is already a session for this device
 *  Params        : [IN] device  - Device Info
 *
 *  Returns       : TRUE if the input device is found
 *                  FALSE otherwise
 ******************************************************************************/
BOOLEAN SwUpgradeSessionCheckIfAlreadyExist(SW_UPGRADE_DEVICE device)
{
    USHORT indx = 0;
    BOOLEAN is_dev_exist = FALSE;
    USHORT res_cmp = 0;
    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SwUpgradeSessionCheckIfAlreadyExist","ENTRY!!!"));

    for (indx = 0; indx < SWUPGRADE_MAX_NUM_SESSIONS; indx++)
    {
        if (device.device == f_swupgrade_session_list[indx].device_type)
        {
            if (EOK == memcmp_s(device.device_id, SW_UPGRADE_DEV_ID_LEN_MAX, f_swupgrade_session_list[indx].device_id, device.device_id_len, &res_cmp))
            {
                if (res_cmp == 0)
                {
                    is_dev_exist = TRUE;
                    break;
                }
            }
        }
    }

    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SwUpgradeSessionCheckIfAlreadyExist","EXIT!!!"));
    return is_dev_exist;
}

/******************************************************************************
 *
 *  Function Name : SwupgradeSessionRequestObj
 *  Description   : Gets the session object
 *  Params        : [IN] session_obj- session object handle
 *  Returns       : returns status  - STATUS
 ******************************************************************************/
STATUS SwupgradeSessionRequestObj(SWUPGRADE_SESSION **session_obj)
{
    USHORT obj_list_indx = 0;
    STATUS ret_status = ILLEGAL_PARAMETER;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SwupgradeSessionRequestObj","ENTRY!!!"));

    if ( NULL != session_obj )
    {
        for (obj_list_indx = 0; obj_list_indx < SWUPGRADE_MAX_NUM_SESSIONS; obj_list_indx++)
        {
            if (FALSE == f_swupgrade_session_list[obj_list_indx].in_use)
            {
                f_swupgrade_session_list[obj_list_indx].in_use = TRUE;
                *session_obj = &f_swupgrade_session_list[obj_list_indx];

                SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SwupgradeSessionRequestObj","create Session Obj"));
                ret_status = OK;
                break;
            }
        }
        if (obj_list_indx == SWUPGRADE_MAX_NUM_SESSIONS)
        {
               ret_status = NOT_OK;
        }
    }

    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SwupgradeSessionRequestObj","EXIT!!!"));
    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : SwupgradeSessionGetObjBySessionId
 *  Description   : Gets session object by session id
 *  Params        : [IN] session_id- session id
 *                  [OUT] session_obj- session object
 *  Returns       : returns status  - STATUS
 *
 ******************************************************************************/
STATUS SwupgradeSessionGetObjBySessionId(ULONG session_id, SWUPGRADE_SESSION **session_obj)
{
    USHORT obj_list_indx = 0;
    STATUS ret_status = ILLEGAL_PARAMETER;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SwupgradeSessionGetObjBySessionId","ENTRY!!!"));

    if( NULL != session_obj )
    {
        for (obj_list_indx = 0; obj_list_indx < SWUPGRADE_MAX_NUM_SESSIONS; obj_list_indx++)
        {
            if ((TRUE == f_swupgrade_session_list[obj_list_indx].in_use) && (f_swupgrade_session_list[obj_list_indx].session_id == session_id))
            {
                *session_obj = &f_swupgrade_session_list[obj_list_indx];
                SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SwupgradeSessionGetObjBySessionId","Got Session Obj session_id[%d]",session_id));
                ret_status  = OK;
                break;
            }
        }
        if (obj_list_indx == SWUPGRADE_MAX_NUM_SESSIONS)
        {
            ret_status = NOT_OK;
        }

    }

    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SwupgradeSessionGetObjBySessionId","EXIT!!!"));
    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : SwupgradeSessionReleaseObj
 *  Description   : Releases session object
 *
 *  Params        : [IN] session_obj- session handle
 *  Returns       : None
 *
 ******************************************************************************/
void SwupgradeSessionReleaseObj(SWUPGRADE_SESSION *session_obj)
{
    USHORT obj_list_indx = 0;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SwupgradeSessionReleaseObj","ENTRY!!!"));

    for (obj_list_indx = 0; obj_list_indx < SWUPGRADE_MAX_NUM_SESSIONS; obj_list_indx++)
    {
        if (session_obj == &f_swupgrade_session_list[obj_list_indx])
        {
            SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SwupgradeSessionReleaseObj",
                            "swupgrade session Released session id [%d]",session_obj->session_id));
            session_obj->in_use = FALSE;
            session_obj->session_id = SW_UPGRADE_INVALID_SESSION_ID;
            session_obj->device_type = SW_UPGRADE_DEVICE_TYPE_INVALID;
            session_obj->device_id_length = 0;
            memset_s(&session_obj->device_id, SW_UPGRADE_DEV_ID_LEN_MAX, 0, SW_UPGRADE_DEV_ID_LEN_MAX);
            break;
        }
    }

    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SwupgradeSessionReleaseObj","EXIT!!!"));
}


