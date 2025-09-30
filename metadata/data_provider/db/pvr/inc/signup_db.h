/*****************************************************************************
*  Copyright (c) 2010  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :
*  Task/Module Name     :
*  File Name            : signup_db.h
*  Author               :
*  Originated           :
*
*  Description          :
*
******************************************************************************/
#ifndef _SIGNUP_DB_H_
#define _SIGNUP_DB_H_

#ifdef PPVR_SERIES_SUPPORTED
#include "pvr_cfg.h"
#include "sqlite3.h"
#include "dp_db_planner.h"

#define SIGNUP_DB_SCHEMA_USER_VERSION       (0x00000009) /* Don't decrement */

#define VFX_ID_LEN                          (10)
#define DP_SIGNUP_DB_NAME                   "signup"
#define DP_BKP_SIGNUP_DB_NAME               "signup2"

#define TABLE_SIGNUP                        "SIGNUP"
#define TABLE_TRANS_SIGNUP                  "TRANS_SIGNUP"

#define DEFAULT_SIGNUP_DB_HANDLE_POOL_SIZE  (4)

typedef enum _singupdb_sql_prepare_stmt_idx_
{
    SIGNUPDB_SQL_PREPARE_STMT_GET_ALL_SIGNUP_CONTENT        = 0,    /* Get AUTO_ID(series id) of all signup content
                                                                        (select * from signup)*/
    SIGNUPDB_SQL_PREPARE_STMT_GET_SIGNUP_CONTENT_TO_SYNC    = 1,    /* Get all valid signup content to synchronize
                                                                        (select * from signup where (SgnSyn==FALSE))*/
    SIGNUPDB_SQL_PREPARE_STMT_GET_SIGNUP_CONTENT_BY_AUTO_ID = 2,    /* Get all valid signup content where auto ID matches */
    SIGNUPDB_SQL_PREPARE_STMT_SIZE
} SINGUPDB_SQL_PREPARE_STMT_IDX;

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
typedef enum _trans_singupdb_sql_prepare_stmt_idx_
{
    TRANS_SIGNUPDB_SQL_PREPARE_STMT_GET_CONTENT_BY_VALID_PROG_ID = 0,    /* */

    TRANS_SIGNUPDB_SQL_PREPARE_STMT_SIZE
} TRANS_SINGUPDB_SQL_PREPARE_STMT_IDX;
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

#define PVRDB_SIGNUP_HNDL               (g_signup_db_info.db_handle[PVRDB_INDEX_PRIMARY]) /*Get pvr signup db handle*/
#define PVRDB_SIGNUP_PROPERTY_NAME(ID)  ((UBYTE *)g_signup_db_schema_prop[ID].column_name)           /*Get schema name*/
#define PVRDB_SIGNUP_SQL_PROP_TYPE(ID)  ((PVRDB_SQL_DATATYPE)g_signup_db_schema_prop[ID].sql_datatype) /*Get sql datatype*/
#define PVRDB_SIGNUP_XTV_PROP_TYPE(ID)  ((PVRDB_XTV_DATATYPE)g_signup_db_schema_prop[ID].xtv_datatype) /*Get xtv datatype*/
#define PVRDB_SIGNUP_XTV_PROP_ID(ID)    (g_signup_db_schema_prop[ID].xtv_property_index)          /*Get schema name*/

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
#define PVRDB_TRANS_SIGNUP_PROPERTY_NAME(ID)  ((UBYTE *)g_trans_signup_table_schema_prop[ID].column_name)           /*Get schema name*/
#define PVRDB_TRANS_SIGNUP_SQL_PROP_TYPE(ID)  ((PVRDB_SQL_DATATYPE)g_trans_signup_table_schema_prop[ID].sql_datatype) /*Get sql datatype*/
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

SYSTEM_STATUS SIGNUPDB_Init(DVR_SYSTEM_MODE mode);
sqlite3* SIGNUPDB_GetBackupDBHandle(void);
sqlite3* SIGNUPDB_GetDBHandle(void);
SYSTEM_STATUS SIGNUPDB_AddInt(UBYTE *sql_stmt,
                        EMD_SIGNUP_PROP filter_type,
                        LONG filter_value,
                        char *append);
SYSTEM_STATUS SIGNUPDB_AddStr(UBYTE *sql_stmt,
                        EMD_SIGNUP_PROP filter_type,
                        char *filter_value,
                        char *append);

SYSTEM_STATUS SIGNUPDB_AddIntWithOperand(UBYTE *sql_stmt, EMD_SIGNUP_PROP filter_type,
    LONG filter_value, char *operand, char *append);

/*****************************************************************************
 *  Function Name : SIGNUPDB_GetSignupPvrPropertyID
 *****************************************************************************/
 /*!
 *  \brief          Interface to convert and return pvr property type for
                    the given xtv property id.
 *  \parameters     property_id        - property id
 *  \return         Returns EMD_SIGNUP_PROP for all valid xtv property indexes,
 *                  EMD_SIGNUP_PROP_MAX otherwise.
 *
 *****************************************************************************/

EMD_SIGNUP_PROP SIGNUPDB_GetSignupPvrPropertyID(ULONG property_id);

ULONG SIGNUPDB_GetCommonSignupProperties(EMD_SIGNUP_PROP **prop_list);

ULONG SIGNUPDB_GetSignupDBPropCount(void);

SYSTEM_STATUS SIGNUPDB_CreateDatabase(DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index);

SYSTEM_STATUS SIGNUPDB_CreateTable(DBP_DB_TYPE table_type, DVR_SYSTEM_MODE mode, PVRDB_INDEX db_index);

SYSTEM_STATUS SIGNUPDB_SynchronizeSignupWithXSignup(void);

SYSTEM_STATUS SIGNUPDB_Shutdown(DVR_SYSTEM_MODE mode);

SYSTEM_STATUS SIGNUPQUERY_GetContent(_in_ DBP_SIGNUP_CONTENT_REQUEST *content_request,
                             _out_ DBP_CONTENT_RESULT *content_result);

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
ULONG SIGNUPDB_GetCommonTransSignupProperties(EMD_TRANS_SIGNUP_PROP **prop_list);
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
ULONG SIGNUPDB_GetTransSignupDBPropCount(void);

#endif /* PPVR_SERIES_SUPPORTED */

#endif /* _SIGNUP_DB_H_ */

