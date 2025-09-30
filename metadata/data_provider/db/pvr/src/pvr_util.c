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
*  File Name           :  pvr_util.c
*  Author              :
*  Originated          :
*
*  Description         :  Functionalities for Property and Program updates between XTV/Recorder
                          and PVR DB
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

/* Nvram */
#include "locator.h"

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
#include "pvrquery.h"
#include "pvrxctlg.h"
#include "signup_util.h"
#include "pvr_util.h"
#include "dp_db_util.h"

static XULONG f_last_planner_prog_id  = DBP_PROG_ID_PLANNER_OFFSET;

#ifdef ENABLE_SYNC_AND_GO
static XULONG f_last_transcode_trans_id  = DBP_TRANS_ID_TRANSCODE_OFFSET;
static XULONG GetTransId(void);
#endif
static XULONG GetProgramId(void);

DBP_SQL_Property f_db_sql_prop[SQL_DATATYPE_MAX] = {
    /*prop_str   |  format_specifier*/
    {"",         ""},           /* SQL_DATATYPE_NONE */
    {"INTEGER",  "%ld"},        /* SQL_DATATYPE_INTEGER */
    {"INT",      "%ld"},        /* SQL_DATATYPE_INT */
    {"INT64",    "%lld"},       /* SQL_DATATYPE_INT64 */
    {"BIGINT",   "%lld"},       /* SQL_DATATYPE_BIGINT */
    {"CHAR",     "\"%s\""},     /* SQL_DATATYPE_CHAR */
    {"VARCHAR",  "\"%s\""},     /* SQL_DATATYPE_VARCHAR */
    {"BLOB",     ""},           /* SQL_DATATYPE_BLOB */
    {"BOOLEAN",  "%u"}          /* SQL_DATATYPE_BOOLEAN */
};

extern DP_DB_INFO g_reminderdb_info;
extern DP_DB_INFO g_plannerdb_info;

char *PVRUTIL_GetDBDatatypeStr(PVRDB_SQL_DATATYPE type)
{
    if (type < SQL_DATATYPE_MAX)
    {
        return f_db_sql_prop[type].prop_str;
    }
    else
    {
        return NULL;
    }
}

char *PVRUTIL_GetDBDatatypeFormatSpecifier(PVRDB_SQL_DATATYPE type)
{
    if (type < SQL_DATATYPE_MAX)
    {
        return f_db_sql_prop[type].format_specifier;
    }
    else
    {
        return NULL;
    }
}

void PVRUTIL_SetLastProgId(_in_ XULONG program_id)
{
    PVR_DECLARE_FUNCTION("PVRUTIL_SetLastProgId");

    f_last_planner_prog_id = program_id;
    PVR_LOG_INFO1(("PVRUTIL_SetLastProgId: program_id[%lu]", program_id));
}

XSTATUS DBP_GetPlannerProgramID(_out_ XULONG *id)
{
    XSTATUS xstatus = XSTATUS_OK;
    PVR_DECLARE_FUNCTION("DBP_GetPlannerProgramID");
    if (id)
    {
        *id = GetProgramId();
        PVR_LOG_INFO1(("DBP_GetPlannerProgramID: Program ID:[%lu]", *id));
    }

    return xstatus;
}

XSTATUS DBP_GetSignupProgramID(_out_ XULONG *id)
{
    XSTATUS xstatus = XSTATUS_OK;
    PVR_DECLARE_FUNCTION("DBP_GetSignupProgramID");

#ifdef PPVR_SERIES_SUPPORTED
    if (id)
    {
        *id = SignupGetID();
        PVR_LOG_INFO1(("DBP_GetSignupProgramID: Program ID:[%lu]", *id));
    }
#endif

    return xstatus;
}

#ifdef ENABLE_SYNC_AND_GO
void PVRUTIL_SetLastTransId(_in_ XULONG trans_id)
{
    PVR_DECLARE_FUNCTION("PVRUTIL_SetLastTransId");

    f_last_transcode_trans_id = trans_id;
    PVR_LOG_INFO1(("PVRUTIL_SetLastTransId: trans_id[%lu]", trans_id));
}

XSTATUS DBP_GetTranscodeTransID(_out_ XULONG *id)
{
    XSTATUS xstatus = XSTATUS_OK;
    PVR_DECLARE_FUNCTION("DBP_GetTranscodeTransID");

    if (id)
    {
        *id = GetTransId();
        PVR_LOG_INFO1(("DBP_GetTranscodeTransID: Transcode ID:[%lu]", *id));
    }

    PVR_LOG_FN_EXIT(xstatus);
    return xstatus;
}

static XULONG GetTransId(void)
{
    XULONG trans_id = DBP_INVALID_TRANS_ID;

    trans_id = ++f_last_transcode_trans_id;
    return trans_id;
}

XSTATUS DBP_GetTransSignupProgramID(_out_ XULONG *id)
{
    XSTATUS xstatus = XSTATUS_OK;
    PVR_DECLARE_FUNCTION("DBP_GetSignupProgramID");

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    if (id)
    {
        *id = TransSignupGetID();
        PVR_LOG_INFO1(("DBP_GetSignupProgramID: Program ID:[%lu]", *id));
    }
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

    return xstatus;
}

#endif

static XULONG GetProgramId(void)
{
    XULONG program_id = DBP_INVALID_PROGRAM_ID;

    program_id = ++f_last_planner_prog_id;
    return program_id;
}

