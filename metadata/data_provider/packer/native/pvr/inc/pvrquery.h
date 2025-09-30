/*****************************************************************************
*  Copyright (c) 2010  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed  or issued to any third party.
******************************************************************************
*
*  Project Name         :
*  Task/Module Name     :
*  File Name            : pvrquery.h
*  Author               :
*  Originated           :
*
*  Description          :
*
******************************************************************************/
#ifndef __INC_PVRQUERY_H__
#define __INC_PVRQUERY_H__

#ifndef CORE_MAX_NUM_RF_FE
#define CORE_MAX_NUM_RF_FE                      (24)
#endif

#define PVR_MAX_SESSIONS                        (CORE_MAX_NUM_RF_FE) /*!< @brief Maximum
                                                                           Sessions supported. */
#define PVR_MAX_XTV_PROPERTY                    (50)
#define PVR_MAX_XTV_PROG_ID                     (5)

/*!
 *   Formate content type
 */
typedef enum _format_content_type_
{
    FORMAT_CONTENT_TYPE_UPDATE,
    FORMAT_CONTENT_TYPE_WHERE
} FORMAT_CONTENT_TYPE;


/*!
 *   Update type by xtv/app
 */
typedef enum _pvr_update_type_
{
    UPDATE_NONE         = 0,
    UPDATE_FROM_XTV     = 1,
    UPDATE_FROM_APP     = 2,
    UPDATE_FROM_NVRAM   = 3
} PVR_UPDATE_TYPE;

/* Dynamic properties should added in same order as in below enum */
typedef enum _dbp_dynamic_property_source_type_
{
    DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_NONE = 0,
    DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_XCATALOG,
    DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_MSP,
    DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_SI,
    DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_PVR_LOW_LEVEL,
    DBP_DYNAMIC_PROPERTY_SOURCE_TYPE_MAX
} DBP_DYNAMIC_PROPERTY_SOURCE_TYPE;

typedef enum _dbp_check_request_type_
{
    DBP_CHECK_REQUEST_TYPE_NONE = 0,
    DBP_CHECK_REQUEST_TYPE_CONTENT_REQUEST,
    DBP_CHECK_REQUEST_TYPE_CONTENT_ELEMENT,
    DBP_CHECK_REQUEST_TYPE_PROG_ID
} DBP_CHECK_REQUEST_TYPE;

typedef struct _prog_content_element_
{
    XULONG prog_id;
    DBP_CONTENT_ELEMENT content_element;
} PROG_CONTENT_ELEMENT;

typedef struct _pvr_session_info_
{
    ULONG session_handle;
    ULONG no_of_ids;
    ULONG db_type;
    PROG_CONTENT_ELEMENT *prg_content_element;
} PVR_SESSION_INFO;

typedef struct _dbp_check_request_
{
    DBP_CHECK_REQUEST_TYPE  type;

    union
    {
        DBP_CONTENT_REQUEST *content_request;
        DBP_CONTENT_ELEMENT *content_element;
        ULONG               prog_id;
    } data;
} DBP_CHECK_REQUEST;

typedef struct _dbp_check_request_result_
{
    ULONG   prog_id;
    ULONG   nvram_slot;
    BOOLEAN is_reminder;
    BOOLEAN is_reminder_in_ram;
} DBP_CHECK_REQUEST_RESULT;

/*****************************************************************************
*
* Function Name :   PVRQUERY_GetContentPropValue
* Description   :   Get Content Property info for the requested EMD_PLANNER_PROP
*                   from content filter
*
* Parameters    :   _in_ *update_content_element filter information
*                   _in_ property_id required
*                   _in_out_ void **data - returns address of the prop
*
* Returns       :   SYSTEM_STATUS
*
*****************************************************************************/

SYSTEM_STATUS PVRQUERY_GetContentPropValue(DBP_DB_TYPE db_type,
                                           DBP_CONTENT_ELEMENT *update_content_element,
                                           ULONG property_id,
                                           void **data);

/*****************************************************************************
*
* Function Name :   PVRQUERY_IsUpdateRequested
* Description   :   Is Update Requested for the requested EMD_PLANNER_PROP
*                   from content filter
*
* Parameters    :   _in_ *update_content_element filter information
*                   _in_ property_id required
*
* Returns       :   BOOLEAN - TRUE/FALSE
*
*****************************************************************************/

BOOLEAN PVRQUERY_IsUpdateRequested(DBP_CONTENT_ELEMENT *update_content_element,
                                   EMD_PLANNER_PROP property_id);

/*****************************************************************************
*
* Function Name :   PVRQUERY_AddContent
* Description   :   Refer:DBP_InsertDVRContent
*
* Parameters    :
*
* Returns       :
*
*****************************************************************************/

SYSTEM_STATUS PVRQUERY_AddContent(_in_ DBP_CONTENT_ELEMENT *content_element,
                                  _in_ ULONG num_of_programs);

/*****************************************************************************
*
* Function Name :   PVRQUERY_UpdateContent
* Description   :   Refer:DBP_UpdateContent,
*
* Parameters    :
*
* Returns       :
*
*****************************************************************************/


SYSTEM_STATUS PVRQUERY_UpdateContent(
                                     _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                     _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                     _in_ ULONG num_of_programs);


/*****************************************************************************
*
* Function Name :   PVRQUERY_DeleteProgIds
* Description   :   Deletes group of programs
*                   update_type - determins to update into xtv
*
* Parameters    :
*
* Returns       :
*
*****************************************************************************/

SYSTEM_STATUS PVRQUERY_DeleteProgIds(_in_ ULONG num_of_programs,
                                     _in_ ULONG *program_id,
                                     _in_ PVR_UPDATE_TYPE update_type);


/*****************************************************************************
*
* Function Name :   PVRQUERY_GetContent
* Description   :   refer : DBP_GetContent
*
* Parameters    :
*
* Returns       :
*
*****************************************************************************/
SYSTEM_STATUS PVRQUERY_GetContentBySqlQuery(_in_ DBP_CONTENT_REQUEST *content_request,
                                  _out_ DBP_CONTENT_RESULT *content_result);

SYSTEM_STATUS PVRQUERY_GetContent(_in_ DBP_CONTENT_REQUEST *content_request,
                                  _out_ DBP_CONTENT_RESULT *content_result);

SYSTEM_STATUS PVRQUERY_RestoreLastSignupIdFromDB(DBP_DB_TYPE db_type);
SYSTEM_STATUS PVRQUERY_UpdateDVRContentExec(
                                _in_ DBP_CONTENT_ELEMENT *filter_content_element,
                                _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                _in_ DBP_DB_TYPE db_type);

SYSTEM_STATUS PVRQUERY_SignupAddContent(_in_ DBP_DB_TYPE db_type,_in_ DBP_SIGNUP_CONTENT_ELEMENT *content_element);
SYSTEM_STATUS PVRQUERY_DeleteSignup(_in_ ULONG signup_id);
SYSTEM_STATUS PVRQUERY_SignupUpdateContent(_in_ DBP_DB_TYPE db_type,
                         _in_ DBP_SIGNUP_CONTENT_ELEMENT *filter_content_element,
                                     _in_ DBP_SIGNUP_CONTENT_ELEMENT *update_content_element);
void SIGNUPUTIL_SetLastSignupId(_in_ XULONG signup_id);
void ConvertDataToDecString(UBYTE *src, ULONG length, char *dest);
void ConvertDecStringToData(char *src, ULONG length, UBYTE *dest);
int GetTableCount(ULONG *num_of_elements,
                         int argc,
                         char** argv,
                         char** azColName);
BOOLEAN HandleCommonSqlData(EMD_PLANNER_PROP prop, PVRDB_SQL_DATATYPE type,
                                DBP_CONTENT_RES_PROP_VALUE *content_res_props, char *arg);
SYSTEM_STATUS PVRQUERY_CheckRequestEventType(_in_ DBP_CHECK_REQUEST *dbp_check_request,
                                _in_out_ DBP_CHECK_REQUEST_RESULT *dbp_check_request_result,
                                _in_out_ ULONG *num_items);

SYSTEM_STATUS PVRDB_RemoveTempRecords(void);

void PVRQUERY_VacuumIfRequired(int sql_step_status);

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
void SIGNUPUTIL_SetLastTransSignupId(_in_ XULONG trans_signup_id);
ULONG TransSignupGetID(void);
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

USHORT PVRQUERY_FormatContentQuery(_in_ ULONG db_type,
                                 _in_ DBP_CONTENT_ELEMENT *update_content_element,
                                 _in_ UBYTE *sql_query,
                                 _in_ UBYTE *m_operator,
                                 _in_ UBYTE *conjunction,
                                 _in_ FORMAT_CONTENT_TYPE type);

/*****************************************************************************
*
* Function Name :   PVRQUERY_BindValue
* Description   :   Bind the value to the sql stmt with appropriate format
*
* Parameters    :
*
* Returns       :
*
*****************************************************************************/
SYSTEM_STATUS PVRQUERY_BindValue(DBP_DB_TYPE db_type,
                                sqlite3_stmt *sql_stmt,
                                ULONG col_index,
                                DBP_CONTENT_PROPERTY *content_property);

#endif /* __INC_PVRQUERY_H__ */

