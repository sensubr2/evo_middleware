/******************************************************************************
*           Copyright (c) 2006       : CISCO
*
*            P R O P R I E T A R Y       C O N F I D E N T I A L
******************************************************************************
* The copyright of this document is vested in CISCO
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  PVR XTV Interface
*  Task/Module Name    :  Utility Module for X37 catalog update
*  File Name           :  pvr_xtvutil.c
*  Author              :
*  Originated          :
*
*  Description         :  Interfaces for Property and Program updates between XTV/Recorder
                          and PVR DB

 - Create the session( 1 session shall have N programs, 1 programs shall have N properties)
 - Update Session will allocate memory for PVR_MAX_XTV_PROG_ID programs and PVR_MAX_XTV_PROPERTY
   properties for each program in ReAllocateContentElement().
   i.e.,(PVR_MAX_XTV_PROG_ID * PVR_MAX_XTV_PROPERTY)
 - DeAllocateContentElement() will free the allocated memory

*******************************************************************************/

/* Std includes */
#include "type.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "xsignup.h"

/* API includes */
#include "apitype.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "sqlite3.h"
#include "locator.h"
#include "memcfg.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"

#include "dp_api.h"
/* Service includes */
#include "dp_internal.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"

/* Internal Includes */
#include "pvr_log.h"
#include "pvr_access.h"
#include "pvrqueryutil.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "signup_db.h"
#include "pvrquery.h"
#include "pvrxctlg.h"
#include "signup_util.h"
#include "pvr_prepared_query.h"
#include "pvrxsignup.h"


#ifdef PPVR_SERIES_SUPPORTED

static XULONG f_last_signup_id = DBP_PROG_ID_PLANNER_OFFSET;
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
static XULONG f_last_trans_signup_id = DBP_TRANS_ID_TRANSCODE_OFFSET;

static SYSTEM_STATUS PostOpForSeriesTranscodeInsert(_in_ ULONG *src_signup_id,
                        _in_ ULONG *trans_signup_id,
                        _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                        _in_ E_XSIGNUP_ADD_ACTION action);

#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

void SIGNUPUTIL_SetLastSignupId(_in_ XULONG signup_id)
{
    PVR_DECLARE_FUNCTION("SIGNUPUTIL_SetLastSignupId");
    f_last_signup_id = signup_id;

    PVR_LOG_INFO1(("SIGNUPUTIL_SetLastSignupId: f_last_signup_id[%lu]", f_last_signup_id));
}

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
void SIGNUPUTIL_SetLastTransSignupId(_in_ XULONG trans_signup_id)
{
    PVR_DECLARE_FUNCTION("SIGNUPUTIL_SetLastTransSignupId");
    f_last_trans_signup_id = trans_signup_id;

    PVR_LOG_INFO1(("SIGNUPUTIL_SetLastTransSignupId: f_last_trans_signup_id[%lu]", f_last_trans_signup_id));
}

ULONG TransSignupGetID(void)
{
    ++f_last_trans_signup_id;
    return f_last_trans_signup_id;
}
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

ULONG SignupGetID(void)
{
    ++f_last_signup_id;
    return f_last_signup_id;
}

void SignupInit(void)
{
    PVR_DECLARE_FUNCTION("SignupInit");

    PVR_LOG_INFO1(("SignupInit: Init"));
}

XSTATUS SignupAddProgram(_in_ XULONG id)
{
    DBP_SIGNUP_CONTENT_PROPERTY update_prop = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_SIGNUP_CONTENT_ELEMENT  update_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;

    do
    {
        /* Link the properties */
        update_element.content_property = &update_prop;
        DBP_UPDATE_INT_CONTENT_PROP(update_element.content_property,
                                    EMD_SIGNUP_PROP_AUTO_ID,
                                    id, update_element.num_of_properties);
        sstatus = PVRQUERY_SignupAddContent(PVRDB_DB_TYPE_SIGNUP, &update_element);

    } while (FALSE);

    return SYSTEM_STATUS_TO_XSTATUS(sstatus);
}

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
SYSTEM_STATUS DBP_AddSeriesTranscodeProgram(
                                _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ E_XSIGNUP_ADD_ACTION action,
                                _in_out_ ULONG *trans_prog_id)
{
    SYSTEM_STATUS    sstatus         = DP_API_STATUS_NOT_OK;
    int              sql_step_status = SQLITE_OK;
    BOOLEAN          db_access       = FALSE;
    ULONG           *src_auto_id = NULL;

    PVR_DECLARE_FUNCTION("DBP_AddSeriesTranscodeProgram");

    do
    {
        if ((NULL == filter_content_element) || (NULL == trans_prog_id))
        {
            PVR_LOG_FATAL(("DBP_AddSeriesTranscodeProgram: Invalid params"));
            sstatus = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if(DP_API_STATUS_OK != (sstatus = PVRQUERY_GetContentPropValue(PVRDB_DB_TYPE_TRANS_SIGNUP,
                                filter_content_element,
                                EMD_TRANS_SIGNUP_PROP_SRC_ID,
                                (void **)&src_auto_id)))
        {
            PVR_LOG_FATAL(("PVRQUERY_GetContentPropValue: Invalid params"));
            sstatus = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if (*trans_prog_id != DBP_INVALID_PROGRAM_ID)
        {
            /* Transcode signup already exists. Mark for deletion flags will be reset in PostOpForSeriesTranscodeInsert()*/
            sstatus = DP_API_STATUS_OK;
            break;
        }
        else
        {
            /* As Transcode Series Id is not available, we are generating it */
            if (XSTATUS_OK != DBP_GetTransSignupProgramID((XULONG *)trans_prog_id))
            {
                sstatus = DP_API_STATUS_NOT_OK;
                PVR_LOG_FATAL(("DBP_GetTransSignupProgramID: Trans Signup Id generate failed  "));
                break;
            }
        }

        if (DP_API_STATUS_OK != (sstatus = DP_DB_AcquireDBAccess(PVRDB_DB_TYPE_TRANS_SIGNUP,
                                    DBC_DB_ACCESS_TYPE_WRITE)))
        {
            PVR_LOG_FATAL(("sem access failed"));
            break;
        }
        db_access = TRUE;

        if (sstatus == DP_API_STATUS_OK
            && DBP_INVALID_PROGRAM_ID != *trans_prog_id)
        {
            if(DP_API_STATUS_OK != (sstatus = PVRPREPAREDQUERY_InsertProps(PVRDB_DB_TYPE_TRANS_SIGNUP,
                *trans_prog_id, filter_content_element, &sql_step_status)))
            {
                PVR_LOG_FATAL(("DBP_AddSeriesTranscodeProgram PVRPREPAREDQUERY_InsertProps failed"));
                break;
            }
        }

    } while (FALSE);

    if (TRUE == db_access)
    {
        DP_DB_ReleaseDBAccess(PVRDB_DB_TYPE_TRANS_SIGNUP,
                                DBC_DB_ACCESS_TYPE_WRITE);
    }

    if(sstatus == DP_API_STATUS_OK)
    {
        PVR_LOG(("DBP_AddSeriesTranscodeProgram Handle Post Operations "));
        sstatus = PostOpForSeriesTranscodeInsert(src_auto_id,
            trans_prog_id, filter_content_element, action);
    }

    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}

static SYSTEM_STATUS PostOpForSeriesTranscodeInsert(_in_ ULONG *src_signup_id,
                        _in_ ULONG *trans_signup_id,
                        _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                        _in_ E_XSIGNUP_ADD_ACTION action)
{
    SYSTEM_STATUS           sstatus         = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     temp_filter_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_ELEMENT     temp_update_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY    filter_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_PROPERTY    update_prop[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    XSTATUS xstatus = 0;

    PVR_DECLARE_FUNCTION("PostOpForSeriesTranscodeInsert");

    do
    {
        temp_filter_element.content_property = &filter_prop[0];
        DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_SIGNUP_PROP_AUTO_ID,
            *src_signup_id, temp_filter_element.num_of_properties);

        temp_update_element.content_property = &update_prop[0];
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_SIGNUP_PROP_IS_TRANSCODE,
            TRUE, temp_update_element.num_of_properties);

        /* 1. set is_transcode in evo-signup db */
        if(DP_API_STATUS_OK != (sstatus = PVRQUERY_SignupUpdateContent(PVRDB_DB_TYPE_SIGNUP,
                                 &temp_filter_element,
                                 &temp_update_element)))
        {
            PVR_LOG_FATAL(("PVRQUERY_SignupUpdateContent is_transcode setting failed, sstatus [%d]",sstatus));
            break;
        }

        /* 2. set is_transcode in x-signup db */
        if(DP_API_STATUS_OK != (sstatus = PVRXSIGNUP_SyncSignupPropsWithXSignupProps(*src_signup_id,
                                 &temp_update_element)))
        {
            PVR_LOG_FATAL(("PVRXSIGNUP_SyncSignupPropsWithXSignupProps is_transcode setting failed, sstatus [%d]",sstatus));
            break;
        }

        temp_filter_element.num_of_properties = 0;
        temp_update_element.num_of_properties = 0;

        temp_filter_element.content_property = &filter_prop[0];
        DBP_UPDATE_INT_CONTENT_PROP(filter_prop, EMD_TRANS_SIGNUP_PROP_TRANS_ID,
            *trans_signup_id, temp_filter_element.num_of_properties);

        temp_update_element.content_property = &update_prop[0];
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_TRANS_SIGNUP_PROP_FLAGS,
            DBP_SERIES_TRANSCODE_FLAGS_TEMP_ADD, temp_update_element.num_of_properties);

        /* 3. set temp_add_transcode in trans signup db */
        if(DP_API_STATUS_OK != (sstatus = PVRQUERY_SignupUpdateContent(PVRDB_DB_TYPE_TRANS_SIGNUP,
                                 &temp_filter_element,
                                 &temp_update_element)))
        {
            PVR_LOG_FATAL(("PVRQUERY_SignupUpdateContent failed, sstatus [%d]",sstatus));
            break;
        }

        /* 4. Call xcatalog temp add transcode */
        if(action == E_XSIGNUP_ADD_ACTION_TO_BE_REC_N_EXT_SERIES_REC)
        {
            xstatus = XSIGNUP_PostMsgForTranscodeSignup(src_signup_id,
                trans_signup_id, E_XSIGNUP_MSG_TYPE_ADD_TRANSCODE);
            sstatus = XSTATUS_TO_SYSTEM_STATUS(xstatus);
        }
    } while (FALSE);

    PVR_LOG_FN_EXIT(sstatus);
    return sstatus;
}
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

#else /* Write stubs for signup related calls made by generic files */
XSTATUS SignupAddProgram(_in_ XULONG id)
{
    return XSTATUS_ERROR;
}
ULONG SignupGetID(void)
{
    return 0;
}
void SignupInit(void)
{
}

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
SYSTEM_STATUS DBP_AddSeriesTranscodeProgram(
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ E_XSIGNUP_ADD_ACTION action,
                                _in_out_ ULONG *trans_prog_id)
{
    return XSTATUS_ERROR;
}
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

#endif /* PPVR_SERIES_SUPPORTED */

