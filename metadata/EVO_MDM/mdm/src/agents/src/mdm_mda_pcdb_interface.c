/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     : MDM interface with PCDB
*  File Name            : mdm_mda_pcdb_interface.c
*  Author               : Mahind PG
*  Originated           : 21/11/12
*
*  Description          : This file will have all the interface MDM implementation
*                         for PCDB.
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e607*/

/* ANSI Includes */
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* CMCF Inc */
#include "diag_log.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "dbengine_api.h"

/* MDM API Includes  */
#include "apiofs.h"
#include "apimdm.h"

/* MDM External Includes */
#include "content_util.h"
#include "xtvtypes.h"
/*lint -save -e773 -e602 -e726 */
#include "pcdbif.h"
#include "pcdbif_ext.h"
#include "pcdbif_rmd.h"
/*lint -restore */

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_log.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_utils.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_rmd_client.h"
#include "mdm_mda_pcdb.h"


/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e607*/


/*=======================================================================*/
/*===============Static Global Defines & Structures =====================*/
/*=======================================================================*/

/* PCDB Client Handle */
static XULONG  g_mdm_pcdb_client_handle            = PCDB_INVALID_CLIENT_HANDLE;

/* PCDB Session Handle */
static XULONG  g_mdm_pcdb_session_handle           = PCDB_INVALID_SESSION_HANDLE;

/* Maximum PCDB Base Metadata Property Count */
#define MDM_PCDB_MAX_BASE_METADATA_PROPERTIES       (16U)

/* Maximum PCDB Credit List Property Count */
#define MDM_PCDB_MAX_CREDIT_LIST_PROPERTIES         (5U)

/* Maximum Disk Quota Name */
#define MDM_PCDB_MAX_DISK_QUOTA_NAME                (10U)

/* 1KB Value in Byes */
#define MDM_PCDB_KB_IN_BYTES                        (1024U)

/* ObjectID String. Format: "XPRG:ProgramID" */
#define MDM_PCDB_MAX_OBJECT_ID_SIZE                 (17U)

/* Max Integer value String Length */
#define MDM_PCDB_MAX_INT_STR_LEN                    (11U)

/* ObjectID Header */
#define MDM_PCDB_OBJECT_ID_HEADER                   "XPRG:"


/*=======================================================================*/
/*===================Static Function Prototypes =========================*/
/*=======================================================================*/


static MDM_INT_STATUS MDM_MDA_PCDB_GetPcdbPropertyMaxLength(
                              uint32_t           pcdb_prop_type,
                              uint32_t *         max_string_len);

static MDM_INT_STATUS MDM_MDA_PCDB_GetChannelIdentifierAndEventId(
                              uint32_t                      program_id,
                              uint32_t                      start_index,
                              uint32_t                      pcdb_prop_type,
                              API_MDM_BASE_CONTENT_DATA *   base_content_data);

static MDM_INT_STATUS MDM_MDA_PCDB_GetOtherBaseContentData(
                              API_MDM_Object_Handle   p_object_handle,
                              PCDB_REQUEST_INFO *     pcdb_req_info,
                              API_MDM_DATA *          p_data);

static void MDM_MDA_PCDB_ConvertBytesToHexString(
                              uint8_t *       str_bytes,
                              uint32_t        str_bytes_len,
                              uint8_t *       hex_bytes,
                              uint32_t        hex_bytes_len);

static MDM_INT_STATUS MDM_MDA_PCDB_CreateProgramSysLocator(
                              uint16_t                ori_net_id,
                              uint16_t                ts_id,
                              uint16_t                service_id,
                              uint16_t                event_id,
                              SYSTEMLOCATOR_Handle *  sys_locator_handle);

static MDM_INT_STATUS MDM_MDA_PCDB_CreateURLSystemLocator(
                              uint8_t *               string,
                              SYSTEMLOCATOR_Handle *  sys_locator_handle);

/*
 * Function callback need to register with PCDB to get a
 * callback to Create a Session
 */
XSTATUS MDMX_PCDB_DB_CallbackFun(PCDB_DB_STATUS db_status);


/*=======================================================================*/
/*============================= Function Definitions ====================*/
/*=======================================================================*/

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_CreateClient
 *****************************************************************************/
 /*!
 *  \brief            Creates the PCDB Client
 *
 *  \param            None
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_CreateClient(void)
{
    MDM_INT_STATUS          mdm_status      = MDM_INT_STATUS_OK;
    XSTATUS                 pcdb_status     = XSTATUS_ERROR;
    PCDB_CLIENT             pcdb_client_stuct;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_CreateClient");
    MDM_LOG_FN_ENTRY();

    memset(&pcdb_client_stuct, 0, sizeof(PCDB_CLIENT));

    memcpy(pcdb_client_stuct.client_name,MDM_CLIENT_NAME,sizeof(MDM_CLIENT_NAME));
    pcdb_client_stuct.max_retrieve_sessions     = 1U;
    pcdb_client_stuct.pCb_notify_update         = NULL;
    pcdb_client_stuct.pCb_notify_search_stat    = NULL;
    pcdb_client_stuct.pCb_notify_search_stop    = NULL;
    pcdb_client_stuct.pCb_notify_db_status      = MDMX_PCDB_DB_CallbackFun;

    /* Register a Client with PCDB */
    pcdb_status = PCDB_RegisterClient(
                            &pcdb_client_stuct,
                            &g_mdm_pcdb_client_handle);
    if(XSTATUS_OK != pcdb_status)
    {
        MDM_LOG_FATAL(("Failed to Register Client with PCDB. Status: 0x%X",
                        pcdb_status));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }
    else
    {
        MDM_LOG_INFO1(("PCDB Client Handle : 0x%X",g_mdm_pcdb_client_handle));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_CreateSession
 *****************************************************************************/
 /*!
 *  \brief            Creates the PCDB Session for Retrieving Metadata.
 *
 *  \param            None
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_CreateSession(void)
{
    MDM_INT_STATUS          mdm_status      = MDM_INT_STATUS_OK;
    XSTATUS                 pcdb_status     = XSTATUS_ERROR;
    PCDB_SESSION_DATA       session_data = {0};

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_CreateSession");
    MDM_LOG_FN_ENTRY();

    /* Set Session type as RETRIEVE to retrieve the Metadata from PCDB */
    session_data.session_type = PCDB_SESSION_TYPE_RETRIEVE;

    /* Creates Session with PCDB */
    pcdb_status = PCDB_CreateSessionEx(
                                g_mdm_pcdb_client_handle,
                                session_data,
                                &g_mdm_pcdb_session_handle);
    if(XSTATUS_OK != pcdb_status)
    {
        MDM_LOG_FATAL(("Failed to Create Session with PCDB. Status: 0x%X", pcdb_status));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }
    else
    {
        MDM_LOG_INFO1(("PCDB Session Handle : 0x%X",g_mdm_pcdb_session_handle));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDMX_PCDB_DB_CallbackFun
 *****************************************************************************/
 /*!
 *  \brief            This function will create a Session.
 *
 *                    MDM will create a session when PCDB gives callback with
 *                    status PCDB_DB_STATUS_POPULATED_PVR_DB else
 *                    need to reset the PCDB_SESSION_HANDLE.
 *
 *  \param            db_status - db_status
 *
 *  \return           None.
 *
 *****************************************************************************/
XSTATUS MDMX_PCDB_DB_CallbackFun(PCDB_DB_STATUS db_status)
{
    MDM_INT_STATUS      mdm_status      = MDM_INT_STATUS_OK;
    XSTATUS             pcdb_status     = XSTATUS_OK;

    MDM_DECLARE_FUNCTION("MDMX_PCDB_DB_CallbackFun");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("db_status is 0x%X", db_status));

    switch(db_status)
    {
        /* Create a Session with PCDB gives status as POPULATED_PVR_DB */
        case PCDB_DB_STATUS_POPULATED_PVR_DB:
        {
            mdm_status = MDM_MDA_PCDB_CreateSession();
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to Create Session with PCDB."));
                pcdb_status = XSTATUS_ERROR;
            }
        }
        break;

        /* Reset the PCDB Session handle to INVALID_HANDLE */
        default:
        {
            g_mdm_pcdb_session_handle  = PCDB_INVALID_SESSION_HANDLE;
        }
        break;
     }

    MDM_LOG_FN_EXIT(mdm_status);
    return (pcdb_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_RetrieveResultForProgID
 *****************************************************************************/
 /*!
 *  \brief            This function START & STOP retriving the result from PCDB.
 *
 *  \param[in]       program_id         - program_id
 *  \param[in]       pcdb_ret_type      -  MDM_PCDB_RETRIEVE_TYPE
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_RetrieveResultForProgID(
                         uint32_t               program_id,
                         MDM_PCDB_RETRIEVE_TYPE pcdb_ret_type)
{
    MDM_INT_STATUS          mdm_status      = MDM_INT_STATUS_OK;
    XSTATUS                 pcdb_status     = XSTATUS_ERROR;
    PCDB_QUERY_DATA         pcdb_query_data;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_RetrieveResultForProgID");
    MDM_LOG_FN_ENTRY();

    /* Create PCDB Query */
    pcdb_query_data.content_ref_type    = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
    pcdb_query_data.ref_type.program_id = program_id;

    /* Request PCDB to start Retrieve Result for given Program ID */
    if(MDM_PCDB_START_RETRIEVE_TYPE == pcdb_ret_type)
    {
        pcdb_status = PCDB_StartRetrieveResultForContentId(
                                        g_mdm_pcdb_session_handle,
                                        (PCDB_QUERY_DATA *)&pcdb_query_data);
        if(XSTATUS_OK != pcdb_status)
        {
            MDM_LOG_ERROR(("Failed to Start Retrieve Result with PCDB"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }
    /* Request PCDB to Stop Retrieve Result for given Program ID */
    else if(MDM_PCDB_STOP_RETRIEVE_TYPE == pcdb_ret_type)
    {
        pcdb_status = PCDB_StopRetrieveResultForContentId(
                                        g_mdm_pcdb_session_handle,
                                        (PCDB_QUERY_DATA *)&pcdb_query_data);
        if(XSTATUS_OK != pcdb_status)
        {
            MDM_LOG_ERROR(("Failed to Stop Retrieve Result with PCDB"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }
    else
    {
        MDM_LOG_ERROR(("Invalid MDM_PCDB_RETRIEVE_TYPE : 0x%X", pcdb_ret_type));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetUlongValue
 *****************************************************************************/
 /*!
 *  \brief          This function Retrieves ULONG Values for Certain Propeties.
 *
 *  \param[in]       program_id         - program_id
 *  \param[in]       start_index        - program_id
 *  \param[in]       pcdb_prop_type     -  PCDB_PROP
 *  \param[out]      value              -  Pointer to the variable
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_GetUlongValue(
                              uint32_t              program_id,
                              uint32_t              start_index,
                              uint32_t              pcdb_prop_type,
                              uint32_t *            value)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    XSTATUS                     pcdb_status     = XSTATUS_ERROR;
    PCDB_QUERY_DATA             pcdb_query_data;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetUlongValue");
    MDM_LOG_FN_ENTRY();

    /* Create PCDB Query */
    pcdb_query_data.content_ref_type    = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
    pcdb_query_data.ref_type.program_id = program_id;
    pcdb_query_data.prop_num            = pcdb_prop_type;
    pcdb_query_data.pcdb_query_type     = E_PCDB_QUERY_DATA_TYPE_INDEX;
    pcdb_query_data.data.index          = start_index;

    /* Request PCDB for ULONG Value */
    pcdb_status = PCDB_GetPropLongEx(
                        g_mdm_pcdb_session_handle,
                        (PCDB_QUERY_DATA*)&pcdb_query_data,
                        (XULONG *)value);
    if(XSTATUS_OK != pcdb_status)
    {
        MDM_LOG_ERROR(("Failed to Get PCDB Long Property: 0x%X "
                        "pcdb_status: 0x%X", pcdb_prop_type, pcdb_status));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetUshortValue
 *****************************************************************************/
 /*!
 *  \brief          This function Retrieves USHORT Values for Certain Propeties.
 *
 *                  This function is useful to retrive the property value along
 *                  with the property count. If count_flag flag set then this
 *                  function is useful to get the count value for pcdb_prop_type.
 *
 *  \param[in]       program_id        - program_id
 *  \param[in]       start_index       -  start index
 *  \param[in]       pcdb_prop_type    -  PCDB_PROP
 *  \param[out]      value             -  Pointer to the variable
 *  \param[in]       count_flag        -  If flag set then for requested
 *                                        pcdb_prop_type count need to request.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_GetUshortValue(
                              uint32_t              program_id,
                              uint32_t              start_index,
                              uint32_t              pcdb_prop_type,
                              uint16_t *            value,
                              bool                  count_flag)
{
    MDM_INT_STATUS              mdm_status  = MDM_INT_STATUS_OK;
    XSTATUS                     pcdb_status = XSTATUS_ERROR;
    PCDB_QUERY_DATA             pcdb_query_data;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetUshortValue");
    MDM_LOG_FN_ENTRY();

    /* Create PCDB Query */
    pcdb_query_data.content_ref_type    = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
    pcdb_query_data.ref_type.program_id = program_id;
    pcdb_query_data.prop_num            = pcdb_prop_type;

    /*
     * If count_flag set, then its request for getting the count value for
     * given PCDB property pcdb_prop_type
     */
    if(count_flag)
    {
        pcdb_query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
    }
    /* Request PCDB data for given start_index */
    else
    {
        pcdb_query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
        pcdb_query_data.data.index      = start_index;
    }

    /* Request PCDB for USHORT Value */
    pcdb_status = PCDB_GetPropShortEx(
                        g_mdm_pcdb_session_handle,
                        (PCDB_QUERY_DATA *)&pcdb_query_data,
                        (XUSHORT *)value);
    if(XSTATUS_OK != pcdb_status)
    {
        MDM_LOG_ERROR(("Failed to Get PCDB Ushort Property: 0x%X "
                        "pcdb_status: 0x%X", pcdb_prop_type, pcdb_status));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetBoolValue
 *****************************************************************************/
 /*!
 *  \brief          This function Retrieves BOOL Values for Certain Propeties.
 *
 *  \param[in]       program_id        - program_id
 *  \param[in]       start_index       -  start index
 *  \param[in]       pcdb_prop_type    -  PCDB_PROP
 *  \param[out]      value             -  Pointer to the variable
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_GetBoolValue(
                            uint32_t              program_id,
                            uint32_t              start_index,
                            uint32_t              pcdb_prop_type,
                            bool *                value)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    XSTATUS             pcdb_status = XSTATUS_ERROR;
    XBOOL               b_pcdb_value = XFALSE;
    PCDB_QUERY_DATA     pcdb_query_data;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetBoolValue");
    MDM_LOG_FN_ENTRY();

    /* Create PCDB Query */
    pcdb_query_data.content_ref_type    = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
    pcdb_query_data.ref_type.program_id = program_id;
    pcdb_query_data.prop_num            = pcdb_prop_type;
    pcdb_query_data.pcdb_query_type     = E_PCDB_QUERY_DATA_TYPE_INDEX;
    pcdb_query_data.data.index          = start_index;

    /* Request PCDB for ULONG Value */
    pcdb_status = PCDB_GetPropBoolEx(
                        g_mdm_pcdb_session_handle,
                        (PCDB_QUERY_DATA *)&pcdb_query_data,
                        (XBOOL *)&b_pcdb_value);
    if(XSTATUS_OK != pcdb_status)
    {
        MDM_LOG_ERROR(("Failed to Get PCDB Bool Property: 0x%X "
                        "pcdb_status: 0x%X", pcdb_prop_type, pcdb_status));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }
    else
    {
        *value = (bool)b_pcdb_value;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetUCharValue
 *****************************************************************************/
 /*!
 *  \brief          This function Retrieves UCHAR Values for Certain Propeties.
 *
 *  \param[in]       program_id        - program_id
 *  \param[in]       start_index       -  start index
 *  \param[in]       pcdb_prop_type    -  PCDB_PROP
 *  \param[out]      value             -  Pointer to the variable
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_GetUCharValue(
                            uint32_t              program_id,
                            uint32_t              start_index,
                            uint32_t              pcdb_prop_type,
                            uint8_t *             value)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    XSTATUS                     pcdb_status     = XSTATUS_ERROR;
    PCDB_QUERY_DATA             pcdb_query_data;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetUCharValue");
    MDM_LOG_FN_ENTRY();

    /* Create PCDB Query */
    pcdb_query_data.content_ref_type    = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
    pcdb_query_data.ref_type.program_id = program_id;
    pcdb_query_data.prop_num            = pcdb_prop_type;
    pcdb_query_data.pcdb_query_type     = E_PCDB_QUERY_DATA_TYPE_INDEX;
    pcdb_query_data.data.index          = start_index;

    /* Request PCDB for UCHAR Value */
    pcdb_status = PCDB_GetPropCharEx(
                        g_mdm_pcdb_session_handle,
                        (PCDB_QUERY_DATA *)&pcdb_query_data,
                        (XUCHAR *)value);
    if(XSTATUS_OK != pcdb_status)
    {
        MDM_LOG_ERROR(("Failed to Get PCDB UChar Property: 0x%X "
                        "pcdb_status: 0x%X", pcdb_prop_type, pcdb_status));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetSysStringValue
 *****************************************************************************/
 /*!
 *  \brief          This function Retrieves String Values for Certain Propeties
 *                  from PCDB & Create the System String for it & returns the
 *                  same to the Applications.
 *
 *  \param[in]       program_id         - program_id
 *  \param[in]       start_index        -  start index
 *  \param[in]       pcdb_prop_type     -  PCDB_PROP
 *  \param[out]      value              -  Pointer to the variable
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_GetSysStringValue(
                              uint32_t              program_id,
                              uint32_t              start_index,
                              uint32_t              pcdb_prop_type,
                              SYSTEMSTRING_Handle * value)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    XSTATUS                     pcdb_status     = XSTATUS_ERROR;
    PCDB_STRING_DATA            pcdb_string_ptr;
    PCDB_QUERY_DATA             pcdb_query_data;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetSysStringValue");
    MDM_LOG_FN_ENTRY();

    /* ULive01731849 - initialise all variable as zero by default */
    memset(&pcdb_string_ptr, 0x00, sizeof(PCDB_STRING_DATA));

    /* Request PCDB for Sytem String String */
    pcdb_string_ptr.string_type     = PCDB_STRING_TYPE_SYSTEM_STRING;

    /* Create PCDB Query */
    pcdb_query_data.content_ref_type    = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
    pcdb_query_data.ref_type.program_id = program_id;
    pcdb_query_data.prop_num            = pcdb_prop_type;
    pcdb_query_data.pcdb_query_type     = E_PCDB_QUERY_DATA_TYPE_INDEX;
    pcdb_query_data.data.index          = start_index;

    /* Request PCDB for System String Value */
    pcdb_status = PCDB_GetPropStringEx(
                        g_mdm_pcdb_session_handle,
                        (PCDB_QUERY_DATA *)&pcdb_query_data,
                        (PCDB_STRING_DATA *)&pcdb_string_ptr);
    if(XSTATUS_OK == pcdb_status)
    {
        /* Copy the System String Handle in p_data pointer */
        *value = pcdb_string_ptr.string.system_string;

        MDM_LOG_INFO1(("System String Value: 0x%X for PCDB Property: 0x%X",
            *value, pcdb_prop_type));
    }
    else
    {
        MDM_LOG_ERROR(("Failed to Get PCDB String Property: 0x%X "
                        "pcdb_status: 0x%X", pcdb_prop_type, pcdb_status));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetStringValue
 *****************************************************************************/
 /*!
 *  \brief          This function Retrieves String Values for Certain Propeties
 *                  from PCDB & returns the same to the Applications.
 *
 *  \param[in]       program_id         - program_id
 *  \param[in]       start_index        -  start index
 *  \param[in]       pcdb_prop_type     -  PCDB_PROP
 *  \param[out]      value              -  Pointer to the variable
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_GetStringValue(
                              uint32_t              program_id,
                              uint32_t              start_index,
                              uint32_t              pcdb_prop_type,
                              uint8_t **            value)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    XSTATUS                     pcdb_status     = XSTATUS_ERROR;
    PCDB_STRING_DATA            pcdb_string_ptr;
    PCDB_QUERY_DATA             pcdb_query_data;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetStringValue");
    MDM_LOG_FN_ENTRY();

    /* Request PCDB for Sytem String String */
    pcdb_string_ptr.string_type     = PCDB_STRING_TYPE_PLAIN_STRING;

    /* Get Maximum Length for given PCDB Property */
    mdm_status = MDM_MDA_PCDB_GetPcdbPropertyMaxLength(
                            (uint32_t)pcdb_prop_type,
                            (uint32_t *)&(pcdb_string_ptr.string.plain_string.string_len));
    if(MDM_INT_STATUS_OK == mdm_status)
    {
        /* Allocate a memory for Storing the String into pString */
        mdm_status = MDM_CTRL_AllocateMemory(
                            pcdb_string_ptr.string.plain_string.string_len,
                            (void **)&pcdb_string_ptr.string.plain_string.pString);
        if(MDM_INT_STATUS_OK == mdm_status)
        {

            memset(pcdb_string_ptr.string.plain_string.pString,
                   0,
                   pcdb_string_ptr.string.plain_string.string_len);

            /* Create PCDB Query */
            pcdb_query_data.content_ref_type    = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
            pcdb_query_data.ref_type.program_id = program_id;
            pcdb_query_data.prop_num            = pcdb_prop_type;
            pcdb_query_data.pcdb_query_type     = E_PCDB_QUERY_DATA_TYPE_INDEX;
            pcdb_query_data.data.index          = start_index;

            /* Request PCDB for System String Value */
            pcdb_status = PCDB_GetPropStringEx(
                                g_mdm_pcdb_session_handle,
                                (PCDB_QUERY_DATA *)&pcdb_query_data,
                                (PCDB_STRING_DATA *)&pcdb_string_ptr);
            if(XSTATUS_OK == pcdb_status)
            {
                *value = pcdb_string_ptr.string.plain_string.pString;

                MDM_LOG_INFO1((" String Value: '%s' for PCDB Property: 0x%X",
                    *value, pcdb_prop_type));
            }
            else
            {
                MDM_LOG_ERROR(("Failed to Get PCDB String Property: 0x%X "
                                "pcdb_status: 0x%X", pcdb_prop_type, pcdb_status));
                mdm_status = MDM_INT_STATUS_NOT_OK;

                /* Free the Memory for Failure Reason */
                MDM_CTRL_FreeMemory(pcdb_string_ptr.string.plain_string.pString);
                pcdb_string_ptr.string.plain_string.pString = NULL;
            }
        }
        else
        {
            MDM_LOG_ERROR(("Failed to Allocate a Memory"));
        }
    }
    else
    {
        MDM_LOG_ERROR(("Failed to GetPcdb Property Max Length"));
    }
    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetDataSysStringValue
 *****************************************************************************/
 /*!
 *  \brief          This function Retrieves Raw Bytes Value for Certain Propeties
 *                  from PCDB & returns the same to the Applications.
 *
 *  \param[in]       program_id         - program_id
 *  \param[in]       start_index        -  start index
 *  \param[in]       pcdb_prop_type     -  PCDB_PROP
 *  \param[out]      value              -  Pointer to the variable
 *  \param[in]       b_hex_conversion   -  if flag set, raw bytes converted into
 *                                         Hex Conversion Data.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_GetDataSysStringValue(
                            uint32_t              program_id,
                            uint32_t              start_index,
                            uint32_t              pcdb_prop_type,
                            SYSTEMSTRING_Handle * value,
                            bool                  b_hex_conversion)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    XSTATUS                     pcdb_status     = XSTATUS_ERROR;
    XDATA                       pData = {NULL, 0};
    PCDB_QUERY_DATA             pcdb_query_data;
    uint8_t *                   hex_string = NULL;
    uint8_t *                   sys_string = NULL;
    uint32_t                    hex_str_len;
    uint32_t                    pcdb_prop_length = 0;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetDataValue");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Get Maximum Length for given PCDB Property */
        mdm_status = MDM_MDA_PCDB_GetPcdbPropertyMaxLength(
                                (uint32_t)pcdb_prop_type,
                                &pcdb_prop_length);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to GetPcdb Property Max Length"));
            break;
        }

        pData.length = (uint16_t)pcdb_prop_length;

        /* Allocate a memory for Storing the Data into pData */
        mdm_status = MDM_CTRL_AllocateMemory(
                            pData.length,
                            (void **)&pData.data);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Allocate a Memory"));
            break;
        }

        memset(pData.data, 0, pData.length);

        /* Create PCDB Query */
        pcdb_query_data.content_ref_type    = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
        pcdb_query_data.ref_type.program_id = program_id;
        pcdb_query_data.prop_num            = pcdb_prop_type;
        pcdb_query_data.pcdb_query_type     = E_PCDB_QUERY_DATA_TYPE_INDEX;
        pcdb_query_data.data.index          = start_index;

        /* Request PCDB for System String Value */
        pcdb_status = PCDB_GetPropDataEx(
                            g_mdm_pcdb_session_handle,
                            (PCDB_QUERY_DATA *)&pcdb_query_data,
                            &pData);
        if(XSTATUS_OK != pcdb_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB DATA Property: 0x%X "
                            "pcdb_status: 0x%X", pcdb_prop_type, pcdb_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        sys_string = pData.data;

        /* Check that Hex Conversion Required on Data */
        if(b_hex_conversion)
        {
            /*
             * Hex encoding needs 2 Bytes for each
             * Byte of data + 1 for NULL terminator
             */
            hex_str_len = (pData.length * 2U) + 1U;

            /* Allocate a memory for Storing the Hex Data Value */
            mdm_status = MDM_CTRL_AllocateMemory(
                                hex_str_len,
                                (void **)&hex_string);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Failed to Allocate a Memory"));
                break;
            }

            memset(hex_string, 0, hex_str_len);

            /* Convert Bytes to Hex String */
            MDM_MDA_PCDB_ConvertBytesToHexString(
                                        pData.data,
                                        pData.length,
                                        hex_string,
                                        hex_str_len);

            sys_string = hex_string;
        }

        /* Create System String */
        mdm_status = MDM_Utils_CreateString(
                                (uint8_t *)"eng",
                                sys_string,
                                (SYSTEMSTRING_Handle*)value);
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to create PCDB system string"));
            break;
        }
    } while(false);

    /* Free the Memory for Storing the Data into pData */
    if(NULL != pData.data)
    {
        MDM_CTRL_FreeMemory(pData.data);
        pData.data = NULL;
    }

    /* Free the Memory for Storing the Hex String */
    if(NULL != hex_string)
    {
        MDM_CTRL_FreeMemory(hex_string);
        hex_string = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetPcdbPropertyMaxLength
 *****************************************************************************/
 /*!
 *  \brief          This function get Maximum Length for PCDB Property.
 *
 *  \param[in]       pcdb_prop_type       -  PCDB_PROP
 *  \param[out]      max_string_len       -  output max_string_len
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_PCDB_GetPcdbPropertyMaxLength(
                            uint32_t            pcdb_prop_type,
                            uint32_t *          max_string_len)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetPcdbPropertyMaxLength");
    MDM_LOG_FN_ENTRY();

    switch(pcdb_prop_type)
    {
        case E_PCDB_PROP_EPG_PRIVATE_DATA:
            *max_string_len = PCDB_EPG_PRIVATE_DATA_MAX_SIZE;
            break;

        case E_PCDB_PROP_LOCATOR_EVENT:
            *max_string_len = PCDB_MAX_LOC_EVENT_LENGTH;
        break;

        case E_PCDB_PROP_PURCHASE_PACKET:
            *max_string_len = PCDB_PURCHASE_PACKETS_DATA_MAX_SIZE;
        break;

        case E_PCDB_PROP_OPPV_CODE:
            *max_string_len = PCDB_OPPV_CODE_DATA_MAX_SIZE;
        break;

        case E_PCDB_PROP_ASSET_ID:
            *max_string_len = PCDB_MAX_ASSET_ID_LENGTH;
        break;

        default:
            MDM_LOG_ERROR(("Failed to Get PcdbPropertyMaxLength for Property: 0x%X",
                            pcdb_prop_type));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        break;
    }

    MDM_LOG_INFO1(("PcdbPropertyMaxLength: 0x%X", *max_string_len));

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetBaseContentData
 *****************************************************************************/
 /*!
 *  \brief          This functions retrieve Base content properties from the
 *                  PCDB..
 *                  If at least one Property acquired, returns status as
 *                  a MDM_INT_STATUS_OK also, given object handle to Client
 *                  else give API_MDM_INVALID_HANDLE.
 *
 *  \param[in]       p_object_handle   -  object handle/Response Handle
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_GetBaseContentData(
                              API_MDM_Object_Handle   p_object_handle,
                              PCDB_REQUEST_INFO *     pcdb_req_info,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS              temp_mdm_status = MDM_INT_STATUS_NOT_OK;
    uint32_t                    pcdb_prop_type[MDM_PCDB_MAX_BASE_METADATA_PROPERTIES];
    uint32_t                    program_id;
    uint16_t                    base_content_count = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetBaseContentData");
    MDM_LOG_FN_ENTRY();

    /* For Better Code Optimization & Readability */
    program_id = pcdb_req_info->program_id;

    MDM_MDA_PCDB_AggregateBaseContentProp(pcdb_prop_type);

    MDM_LOG_PARAMS(("Object Handle 0x%X", p_object_handle));

    for(base_content_count = 0;
        base_content_count < MDM_PCDB_MAX_BASE_METADATA_PROPERTIES;
        base_content_count++)
    {
        MDM_LOG_INFO1(("base_content_count %u", base_content_count));

        switch(pcdb_prop_type[base_content_count])
        {
            /* Retrieve Channel Indentifier & Event ID from PCDB */
            case E_PCDB_PROP_LOCATOR_EVENT:
            {
                mdm_status = MDM_MDA_PCDB_GetChannelIdentifierAndEventId(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type[base_content_count],
                                        p_data->request_data_ptr.p_base_content_data);
            }
            break;

            /* Retrieve Series ID from PCDB */
            case E_PCDB_PROP_SERIES_ID:
            {
                mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type[base_content_count],
                                        &(p_data->request_data_ptr.p_base_content_data->series_id));
            }
            break;

            /* Retrieve EVENT NAME from PCDB */
            case E_PCDB_PROP_EVENT_NAME:
            {
                mdm_status = MDM_MDA_PCDB_GetSysStringValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type[base_content_count],
                                        &(p_data->request_data_ptr.p_base_content_data->title));
            }
            break;

            /*Retrieve nibble values from PCDB*/
            case E_PCDB_PROP_PROP_FLAGS:
            {
                mdm_status =  MDM_MDA_PCDB_GetUCharSysStringValue(
                                                            program_id,
                                                            start_index,
                                                            pcdb_prop_type[base_content_count],
                                                            &(p_data->request_data_ptr.p_base_content_data->user_nibbles),
                                                            (bool)true);
            }
            break;

            /* Retrieve PARENTAL RATING from PCDB */
            case E_PCDB_PROP_RATING:
            {
                /*lint -save -e740 */
                mdm_status = MDM_MDA_PCDB_GetUshortValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type[base_content_count],
                                        (uint16_t *)&(p_data->request_data_ptr.p_base_content_data->parental_rating_info.parental_rating),
                                        (bool)false);
                /*lint -restore */
            }
            break;

            /*
             * Retrieve STREAM TYPE from PCDB
             * MDM STREAM TYPE Mapped with XSTREAM_DEFINITION_TYPE
            */
            case E_PCDB_PROP_STREAM_DEFINITION_TYPE:
            {
                /*TBD: Need to check how UPNP Convert Stream Type to Ulong Value */
                mdm_status = MDM_MDA_PCDB_GetUCharValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type[base_content_count],
                                        (uint8_t *)&(p_data->request_data_ptr.p_base_content_data->video_format));
            }
            break;

            /*
             * Retrieve BROADCAST_DATE_TIME from PCDB
             * scheduled start time of program (seconds in UTC)
            */
            case E_PCDB_PROP_START_TIME:
            {
                mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type[base_content_count],
                                        &(p_data->request_data_ptr.p_base_content_data->broadcast_date_time));
            }
            break;

            /* Retrieve END_AVAILABILITY from PCDB */
            case E_PCDB_PROP_EXPIRATION_TIME:
            {
                mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type[base_content_count],
                                        &(p_data->request_data_ptr.p_base_content_data->end_availability));
            }
            break;

            /* Retrieve DURATION from PCDB */
            case E_PCDB_PROP_DURATION:
            {
                mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type[base_content_count],
                                        &(p_data->request_data_ptr.p_base_content_data->duration));
            }
            break;

            /* Retrieve COUNTRY_OF_RELEASE from PCDB */
            case E_PCDB_PROP_RMD_COUNTRY_OF_RELEASE:
            {
                mdm_status = MDM_MDA_PCDB_GetSysStringValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type[base_content_count],
                                        &(p_data->request_data_ptr.p_base_content_data->production_location));
            }
            break;

            /* Retrieve AUDIO_FORMAT from PCDB */
            case E_PCDB_PROP_RMD_AUDIO_FORMAT:
            {
                mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type[base_content_count],
                                        (uint32_t *)&(p_data->request_data_ptr.p_base_content_data->audio_type));
            }
            break;

            /* Retrieve ASPECT_RATIO from PCDB */
            case E_PCDB_PROP_RMD_ASPECT_RATIO:
            {
                mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type[base_content_count],
                                        (uint32_t *)&(p_data->request_data_ptr.p_base_content_data->aspect_ratio));
            }
            break;

            /* Retrieve SEASON_NUMBER from PCDB */
            case E_PCDB_PROP_RMD_SEASON_NUMBER:
            {
                mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type[base_content_count],
                                        &(p_data->request_data_ptr.p_base_content_data->season_number));
            }
            break;

            /* Retrieve EPISODE_NUMBER from PCDB */
            case E_PCDB_PROP_RMD_EPISODE_NUMBER:
            {
                mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type[base_content_count],
                                        &(p_data->request_data_ptr.p_base_content_data->episode_number));
            }
            break;

            /* Retrieve YEAR_OF_RELEASE from PCDB */
            case E_PCDB_PROP_RMD_YEAR_OF_RELEASE:
            {
                mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type[base_content_count],
                                        &(p_data->request_data_ptr.p_base_content_data->production_year));
            }
            break;

            /* Retrieve STAR_RATING from PCDB */
            case E_PCDB_PROP_RMD_STAR_RATING:
            {
                mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type[base_content_count],
                                        &(p_data->request_data_ptr.p_base_content_data->star_rating));
            }
            break;

            default:
            {
                MDM_LOG_ERROR(("Invalid Base Content Data 0x%X",
                            pcdb_prop_type[base_content_count]));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
            break;
        }

        /* If at least one Property acquired, returns status as a OK */
        if(MDM_INT_STATUS_OK == mdm_status)
            temp_mdm_status = MDM_INT_STATUS_OK;
    }

    /*
     * Get other Base Content Data:
     *(1). ContentIdentifier, (2). group_type.(3). Stubs
     */
    if(MDM_INT_STATUS_OK !=  MDM_MDA_PCDB_GetOtherBaseContentData(
                                                    p_object_handle,
                                                    pcdb_req_info,
                                                    p_data))
    {
        MDM_LOG_WARN(("Failed to Get PCDB Other Base Content"));
    }

    MDM_LOG_FN_EXIT(temp_mdm_status);
    return (temp_mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetChannelIdentifierAndEventId
 *****************************************************************************/
 /*!
 *  \brief          This functions request locator Event String
 *                  which is of Format: "net_id,ts_id,ser_id,event_id".
 *
 *  \param[in]       program_id          -  program_id
 *  \param[in]       start_index         -  start index
 *  \param[in]       pcdb_prop_type      -  pcdb_prop_type
 *  \param[out]      base_content_data   -  API_MDM_BASE_CONTENT_DATA
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_PCDB_GetChannelIdentifierAndEventId(
                              uint32_t                      program_id,
                              uint32_t                      start_index,
                              uint32_t                      pcdb_prop_type,
                              API_MDM_BASE_CONTENT_DATA *   base_content_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    STATUS                      status = ERROR;
    CU_SERVICE_REF              serv_ref = {0};
    uint8_t *                   locator_string = NULL;
    uint16_t                    event_id;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetChannelIdentifierAndEventId");
    MDM_LOG_FN_ENTRY();

    do
    {
        /*
         * Get Locator Event String which is of
         * Format: "network_id,transport_id,service_id,event_id"
         */
        mdm_status = MDM_MDA_PCDB_GetStringValue(
                                    program_id,
                                    start_index,
                                    pcdb_prop_type,
                                    &locator_string);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get String value for PCDB Property: 0x%X",
                            pcdb_prop_type));
            break;
        }

        sscanf((const char *)locator_string, "%hu,%hu,%hu,%hu",
                                &serv_ref.original_network_id,
                                &serv_ref.transport_stream_id,
                                &serv_ref.service_id,
                                &event_id);

        MDM_LOG_INFO1(("%hu,%hu,%hu,%hu",
                        serv_ref.original_network_id,
                        serv_ref.transport_stream_id,
                        serv_ref.service_id,
                        event_id));

        /********************************************************/
        /* Create the CHANNEL IDENTFIER for given Source & Data */
        /********************************************************/
        status = CU_CreateContentIdentifier(
                                    CU_CONTENT_SOURCE_LOCAL,
                                    CU_CONTENT_TYPE_SERVICE,
                                    (void *)&serv_ref,
                                    base_content_data->channel_identifier,
                                    MDM_MAX_IDENTIFIER_LENGTH);
        if(OK != status)
        {
            /* No need to set NOT_OK Status */
            MDM_LOG_ERROR(("Creating Content Identifier failed"));
        }

        /****************************************************/
        /* Copy the Event ID into the Base Content Property */
        /****************************************************/
        base_content_data->event_id = event_id;

    } while(false);

    /* Free the locator_string Memory */
    if(NULL != locator_string)
    {
        MDM_CTRL_FreeMemory(locator_string);
        locator_string = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetOtherBaseContentData
 *****************************************************************************/
 /*!
 *  \brief          This functions retrieve Other Base content properties from the
 *                  PCBD.
 *                  If at least one Property acquired, returns status as
 *                  a MDM_INT_STATUS_OK also, given object handle to Client
 *                  else give API_MDM_INVALID_HANDLE.
 *
 *  \param[in]       p_object_handle   -  object handle/Response Handle
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_PCDB_GetOtherBaseContentData(
                                    API_MDM_Object_Handle   p_object_handle,
                                    PCDB_REQUEST_INFO *     pcdb_req_info,
                                    API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetOtherBaseContentData");
    MDM_LOG_FN_ENTRY();

    /* (1) Get Content Identifier */
    strncpy(
            (char *)p_data->request_data_ptr.p_base_content_data->content_identifier,
            (const char*)pcdb_req_info->content_identifier,
            MDM_MAX_IDENTIFIER_LENGTH);

    /* (2). Check for GROUP_TYPE */
    /* If series_id is not_zero, set group_type asAPI_MDM_CONTENT_GROUP_SERIES */
    if(p_data->request_data_ptr.p_base_content_data->series_id)
    {
        p_data->request_data_ptr.p_base_content_data->group_type =
                                        API_MDM_CONTENT_GROUP_SERIES;
    }

    /* Stub the remaining Base Content Data */
    /* TBD: Content Type only applicable for Downloaded Contents??? */
    p_data->request_data_ptr.p_base_content_data->content_type   = API_MDM_CONTENT_TYPE_INSTANCE;
    p_data->request_data_ptr.p_base_content_data->content_source = API_MDM_CONTENT_SOURCE_TYPE_PVR;

    /* Update Object Handle */
    p_data->request_data_ptr.p_base_content_data->self_handle    = p_object_handle;


    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}



/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetContentDelieveryProperty
 *****************************************************************************/
 /*!
 *  \brief          This function get the Content Delievery Properties.
 *
 *                  EPG dont have intelligency. Engine extra all info from the
 *                  Locator/Content Identifier given by the GSA. For Remote
 *                  case, they cames to MDM & ask for URL. For Local case
 *                  from ProgID only they will directly request to XTV.
 *                  Temparory need to pass only the Folder name to the Engine.
 *
 *  \param[in]       p_object_handle   -  object handle/ Response Handle
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_GetContentDelieveryProperty(
                              API_MDM_Object_Handle   p_object_handle,
                              uint32_t                program_id,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    SYSTEMSTRING_Handle         playback_sys_handle = SYSTEMSTRING_NULL_HANDLE;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetContentDelieveryProperty");
    MDM_LOG_FN_ENTRY();

    /*
     * Get System String for FOLDER_NAME
     */
    mdm_status = MDM_MDA_PCDB_GetSysStringValue(
                                program_id,
                                start_index,
                                (uint32_t)E_PCDB_PROP_FOLDER_NAME,
                                &playback_sys_handle);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_ERROR(("Failed to Get System String value for"
                        "PCDB Property: E_PCDB_PROP_FOLDER_NAME"));
    }
    else
    {
        /* Copy the Playback Systemm String to p_content_instance */
        p_data->request_data_ptr.p_content_instance->uri          = playback_sys_handle;

        /* Copy the Playback Systemm String to p_content_instance */
        p_data->request_data_ptr.p_content_instance->deliverytype = API_MDM_CONTENT_DELIVERY_TYPE_DVB;

        /* Retrun back the p_object_handle back to the Application as self_handle */
        p_data->request_data_ptr.p_content_instance->self_handle  = p_object_handle ;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}



/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetGenreList
 *****************************************************************************/
 /*!
 *  \brief          This Function Retrieves Genre & Sub_Genre values from the
 *                  PCDB.
 *
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 MDM_INT_STATUS MDM_MDA_PCDB_GetGenreList(
                              uint32_t                program_id,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    uint8_t                 genre_value;
    uint8_t                 sub_genre_value;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetGenreList");
    MDM_LOG_FN_ENTRY();

     /* Retrieve GENRE from the PCDB */
    mdm_status = MDM_MDA_PCDB_GetUCharValue(
                                program_id,
                                start_index,
                                (uint32_t)E_PCDB_PROP_GENRE,
                                &genre_value);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_ERROR(("Failed to Get PCDB Property E_PCDB_PROP_GENRE"));
    }
    else
    {
         /* Retrieve SUB_GENRE from the PCDB */
        mdm_status = MDM_MDA_PCDB_GetUCharValue(
                                    program_id,
                                    start_index,
                                    (uint32_t)E_PCDB_PROP_SUBGENRE,
                                    &sub_genre_value);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB Property E_PCDB_PROP_SUBGENRE"));
        }
        else
        {
            /* Copy GENRE value into API_MDM_CONTENT_GENRE_DETAILS */
            p_data->request_data_ptr.p_content_genre->genre      = genre_value;

            /* Copy SUB_GENRE value into API_MDM_CONTENT_GENRE_DETAILS */
            p_data->request_data_ptr.p_content_genre->sub_genre  = sub_genre_value;

            p_data->request_data_ptr.p_content_genre->genre_name = SYSTEMSTRING_NULL_HANDLE;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetContentDRMFlags
 *****************************************************************************/
 /*!
 *  \brief          This Function Retrieves IPPV & OPPV Flag values from the
 *                  PCDB.
 *
 *  \param[in]       p_object_handle   -  object handle/ Response Handle
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 MDM_INT_STATUS MDM_MDA_PCDB_GetContentDRMFlags(
                                API_MDM_Object_Handle   p_object_handle,
                                uint32_t                program_id,
                                uint32_t                start_index,
                                API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    bool                    is_ippv;
    bool                    is_oppv;
    bool                    is_subscription;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetContentDRMFlags");
    MDM_LOG_FN_ENTRY();

     /* Retrieve IS_IPPV from the PCDB */
    mdm_status = MDM_MDA_PCDB_GetBoolValue(
                                program_id,
                                start_index,
                                (uint32_t)E_PCDB_PROP_IPPV,
                                &is_ippv);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_ERROR(("Failed to Get PCDB Property E_PCDB_PROP_IPPV"));
    }
    else
    {
        /* Retrieve IS_OPPV from the PCDB */
        mdm_status = MDM_MDA_PCDB_GetBoolValue(
                                    program_id,
                                    start_index,
                                    (uint32_t)E_PCDB_PROP_OPPV,
                                    &is_oppv);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB Property E_PCDB_PROP_OPPV"));
        }
        else
        {
            /* Copy IPPV_FLAG value into API_MDM_CONTENT_DRM_FLAGS */
            p_data->request_data_ptr.p_content_drm_flags->is_ippv = is_ippv;

            /* Copy OPPV_FLAG value into API_MDM_CONTENT_DRM_FLAGS */
            p_data->request_data_ptr.p_content_drm_flags->is_oppv = is_oppv;

            /*
             *If the ippv and oppv in ContentDrmFlags are both false
             * is_drmFree will be set to true
             */
            if(!(p_data->request_data_ptr.p_content_drm_flags->is_ippv) &&
               !(p_data->request_data_ptr.p_content_drm_flags->is_oppv))
            {
                p_data->request_data_ptr.p_content_drm_flags->is_drmFree  = true;
            }

             /* Retrieve IS_SUBCRIPTION from the PCDB */
            if(MDM_INT_STATUS_OK != MDM_MDA_PCDB_GetBoolValue(
                                            program_id,
                                            start_index,
                                            (uint32_t)E_PCDB_PROP_SUBSCRIPTION,
                                            &is_subscription))
            {
                MDM_LOG_ERROR(("Failed to Get PCDB Property E_PCDB_PROP_SUBSCRIPTION"));
            }
            else
            {
                /* Copy IS_SUBCRIPTION value into API_MDM_CONTENT_DRM_FLAGS */
                p_data->request_data_ptr.p_content_drm_flags->is_subscription =
                                                                is_subscription;
            }

            /*
             * Retrun back the p_object_handle back to the
             * Application as self_handle
             */
            p_data->request_data_ptr.p_content_drm_flags->self_handle  =
                                                        p_object_handle;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetPurchaseInfo
 *****************************************************************************/
 /*!
 *  \brief          This Function Retrieves:
 *                       1. purchase_packet             (SYSTEMSTRING_Handle)
 *                       2. is_purchase_packet_valid    (bool)
 *
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 MDM_INT_STATUS MDM_MDA_PCDB_GetPurchaseInfo(
                            uint32_t                program_id,
                            uint32_t                start_index,
                            API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    SYSTEMSTRING_Handle     packet_sys_string = SYSTEMSTRING_NULL_HANDLE;
    bool                    is_packet_valid;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetPurchaseInfo");
    MDM_LOG_FN_ENTRY();

    do
    {
         /* Retrieve PURCHASE_PACKET_VALID from the PCDB */
        mdm_status = MDM_MDA_PCDB_GetBoolValue(
                                    program_id,
                                    start_index,
                                    (uint32_t)E_PCDB_PROP_PURCHASE_PACKET_VALID,
                                    &is_packet_valid);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB Property PURCHASE_PACKET_VALID"));
            break;
        }

        /* Copy PURCHASE_PACKET_VALID */
        p_data->request_data_ptr.p_purchase_info->is_purchase_packet_valid =
                                             is_packet_valid;

        /*
         * If PURCHASE_PACKET_VALID flag is False, no need to retrieve
         * PURCHASE_PACKET value
         */
        if(!is_packet_valid)
        {
            break;
        }

        /* Retrieve PURCHASE_PACKET from the PCDB */
        mdm_status = MDM_MDA_PCDB_GetDataSysStringValue(
                                    program_id,
                                    start_index,
                                    (uint32_t)E_PCDB_PROP_PURCHASE_PACKET,
                                    &packet_sys_string,
                                    (bool)true);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB Property PURCHASE_PACKET"));
            break;
        }

        /* Copy PURCHASE_PACKET */
        p_data->request_data_ptr.p_purchase_info->purchase_packet =
                                            packet_sys_string;

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetBookingType
 *****************************************************************************/
 /*!
 *  \brief          This Function Retrieves:
 *                       1. Booking Type     (API_MDM_BOOKING_TYPE)
 *                       2. Base Type        (API_MDM_BASE_TYPE)
 *                       3. Booking Source   (API_MDM_BOOKING_SOURCE)
 *
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_GetBookingType(
                              uint32_t                program_id,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    uint32_t                booking_value;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetBookingType");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Retrieve BOOKING_TYPE from the PCDB */
        mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                    program_id,
                                    start_index,
                                    (uint32_t)E_PCDB_PROP_BOOKING_TYPE,
                                    &booking_value);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB Property BOOKING_TYPE"));
            break;
        }

        /* Copy BOOKING_TYPE value into API_MDM_BOOKING_DETAILS */
        p_data->request_data_ptr.p_booking_details->booking_type =
                                        (API_MDM_BOOKING_TYPE) booking_value;

        /* Retrieve BASE_TYPE from the PCDB */
        mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                    program_id,
                                    start_index,
                                    (uint32_t)E_PCDB_PROP_BASE_BOOKING_TYPE,
                                    &booking_value);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB Property BOOKING_TYPE"));
            break;
        }

        /* Copy BASE_TYPE value into API_MDM_BOOKING_DETAILS */
        p_data->request_data_ptr.p_booking_details->base_type =
                                        (API_MDM_BASE_TYPE) booking_value;

        /* Retrieve BOOKING_SOURCE from the PCDB */
        mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                    program_id,
                                    start_index,
                                    (uint32_t)E_PCDB_PROP_BOOKING_SOURCE,
                                    &booking_value);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB Property BOOKING_SOURCE"));
            break;
        }

        /* Copy BOOKING_SOURCE value into API_MDM_BOOKING_DETAILS */
        p_data->request_data_ptr.p_booking_details->booking_source =
                                        (API_MDM_BOOKING_SOURCE) booking_value;

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetRecordStatus
 *****************************************************************************/
 /*!
 *  \brief          This Function Retrieves:
 *                       1. record_status     (API_MDM_RECORD_STATUS)
 *                       2. content_status    (API_MDM_CONTENT_STATUS)
 *
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 MDM_INT_STATUS MDM_MDA_PCDB_GetRecordStatus(
                            uint32_t                program_id,
                            uint32_t                start_index,
                            API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    uint32_t                rec_status;
    uint32_t                content_status;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetRecordStatus");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Retrieve RECORD_STATUS from the PCDB */
        mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                    program_id,
                                    start_index,
                                    (uint32_t)E_PCDB_PROP_RECORD_STATUS,
                                    &rec_status);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB Property RECORD_STATUS"));
            break;
        }

        /* Copy RECORD_STATUS value into API_MDM_RECORD_DETAILS */
        p_data->request_data_ptr.p_record_details->record_status =
                                     (API_MDM_RECORD_STATUS) rec_status;

        /* Retrieve CONTENT_STATUS from the PCDB */
        mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                    program_id,
                                    start_index,
                                    (uint32_t)E_PCDB_PROP_CONTENT_STATUS,
                                    &content_status);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB Property CONTENT_STATUS"));
            break;
        }

        /* Copy CONTENT_STATUS value into API_MDM_RECORD_DETAILS */
        p_data->request_data_ptr.p_record_details->content_status =
                                     (API_MDM_CONTENT_STATUS) content_status;

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetRecordSize
 *****************************************************************************/
 /*!
  *  \brief          This Function Retrieves the Record size in KB from PCDB.
  *                  Size will be converted into Bytes & then it converted into
  *                 64 bit value.
 *
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 MDM_INT_STATUS MDM_MDA_PCDB_GetRecordSize(
                                uint32_t                program_id,
                                uint32_t                start_index,
                                API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    xuint64_t               pvalue64 = 0;
    xuint64_t               size64_value = 0;
    const xuint64_t         multiplier = MDM_PCDB_KB_IN_BYTES;
    uint32_t                rec_size;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetRecordSize");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Retrieve RECORD_STATUS from the PCDB */
        mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                    program_id,
                                    start_index,
                                    (uint32_t)E_PCDB_PROP_PROGRAM_SIZE_KB,
                                    &rec_size);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB Property PROGRAM_SIZE_KB"));
            break;
        }

        /* Convert the 32-bit value to a 64-bit value with higher word value as 0*/
        pvalue64 = u32_to_xuint64_t(0U , (uint32_t)rec_size);

        /* Convert Kilobytes into bytes */
        size64_value = xuint64_t_mult(&pvalue64, &multiplier);

        /* Fill the 64 bit value into API_MDM_DATA */
        memcpy(p_data->request_data_ptr.p_extended_content_data,
                &size64_value,
                sizeof(xuint64_t));

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetLastPlaybackPosition
 *****************************************************************************/
 /*!
  *  \brief          This Function Retrieves the Last Playback Position value
  *                  from PCDB & then it converted into 64 bit value.
 *
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 MDM_INT_STATUS MDM_MDA_PCDB_GetLastPlaybackPosition(
                                uint32_t                program_id,
                                uint32_t                start_index,
                                API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    xuint64_t               pvalue64 = 0;
    uint32_t                last_position;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetLastPlaybackPosition");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Retrieve RECORD_STATUS from the PCDB */
        mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                    program_id,
                                    start_index,
                                    (uint32_t)E_PCDB_PROP_LAST_POSITION,
                                    &last_position);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB Property LAST_POSITION"));
            break;
        }

        /* Convert the 32-bit value to a 64-bit value with higher word value as 0*/
        pvalue64 = u32_to_xuint64_t(0U , (uint32_t)last_position);

        /* Fill the 64 bit value into API_MDM_DATA */
        memcpy(p_data->request_data_ptr.p_extended_content_data,
                &pvalue64,
                sizeof(xuint64_t));

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetDiskQuotaName
 *****************************************************************************/
 /*!
 *  \brief          This Function Retrieves the Disk Quota Name from PCDB.
 *
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 MDM_INT_STATUS MDM_MDA_PCDB_GetDiskQuotaName(
                                uint32_t                program_id,
                                uint32_t                start_index,
                                API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    SYSTEMSTRING_Handle     sys_string = SYSTEMSTRING_NULL_HANDLE;
    uint8_t                 disk_quota_name[MDM_PCDB_MAX_DISK_QUOTA_NAME] = {0};
    uint32_t                disk_id;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetDiskQuotaName");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Retrieve RECORD_STATUS from the PCDB */
        mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                    program_id,
                                    start_index,
                                    (uint32_t)E_PCDB_PROP_DISK_QUOTA_ID,
                                    &disk_id);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB Property DISK_QUOTA_ID"));
            break;
        }

        MDM_LOG_INFO1(("DISK_QUOTA_ID: 0x%X",disk_id));

        /* Check for Disk Quota */
        if (disk_id == XQUOTA_ID_USER)
        {
            strncpy((char *)disk_quota_name, "User", MDM_PCDB_MAX_DISK_QUOTA_NAME);
        }
        else if(disk_id == XQUOTA_ID_NETWORK)
        {
            strncpy((char *)disk_quota_name, "Network", MDM_PCDB_MAX_DISK_QUOTA_NAME);
        }
        else
        {
            MDM_LOG_WARN(("Invalid DISK_QUOTA_ID: 0x%X",disk_id));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Create System String */
        mdm_status = MDM_Utils_CreateString(
                                (uint8_t *)"eng",
                                disk_quota_name,
                                (SYSTEMSTRING_Handle*)&sys_string);
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to create PCDB system string"));
            break;
        }

        /* Copy the Data into the API_MDM_DATA */
        *(SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data  =
                                                       sys_string;

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetProgramID
 *****************************************************************************/
 /*!
 *  \brief          This Function Retrieves Locator Event from PCDB &
 *                  create a System Locator for given Quarter-plet.
 *
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 MDM_INT_STATUS MDM_MDA_PCDB_GetProgramID(
                                uint32_t                program_id,
                                uint32_t                start_index,
                                API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    CU_SERVICE_REF              serv_ref = {0};
    uint8_t *                   locator_string = NULL;
    uint16_t                    event_id;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetProgramID");
    MDM_LOG_FN_ENTRY();

    do
    {
        /*
         * Get Locator Event String which is of
         * Format: "network_id,transport_id,service_id,event_id"
         */
        mdm_status = MDM_MDA_PCDB_GetStringValue(
                                    program_id,
                                    start_index,
                                    (uint32_t)E_PCDB_PROP_LOCATOR_EVENT,
                                    &locator_string);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get String for PCDB LOCATOR_EVENT"));
            break;
        }

        sscanf((const char *)locator_string, "%hu,%hu,%hu,%hu",
                            &serv_ref.original_network_id,
                            &serv_ref.transport_stream_id,
                            &serv_ref.service_id,
                            &event_id);

        MDM_LOG_INFO1(("%hu,%hu,%hu,%hu",
                        serv_ref.original_network_id,
                        serv_ref.transport_stream_id,
                        serv_ref.service_id,
                        event_id));

        /* Create the Prgram Systeam Locator for given Data */
        mdm_status = MDM_MDA_PCDB_CreateProgramSysLocator(
                        serv_ref.original_network_id,
                        serv_ref.transport_stream_id,
                        serv_ref.service_id,
                        event_id,
                        (SYSTEMLOCATOR_Handle *)p_data->request_data_ptr.p_extended_content_data);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get Prgram System Locator"));
            break;
        }

    } while(false);

    /* Free the locator_string Memory */
    if(NULL != locator_string)
    {
        MDM_CTRL_FreeMemory(locator_string);
        locator_string = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetObjectID
 *****************************************************************************/
 /*!
 *  \brief          This Function Create Object ID for given Program ID.
 *                  Engine Expect Object ID in Format: "XPRG:progamID"
 *
 *  \param[in]       program_id        -  program_id
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 MDM_INT_STATUS MDM_MDA_PCDB_GetObjectID(
                                uint32_t                program_id,
                                API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    SYSTEMSTRING_Handle         sys_string = SYSTEMSTRING_NULL_HANDLE;
    uint8_t                     objectid_str[MDM_PCDB_MAX_OBJECT_ID_SIZE] = {0};

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetObjectID");
    MDM_LOG_FN_ENTRY();

    do
    {
        /*
         * Create Object ID string with the format: "XPRG:programid"
         */
        sprintf(
            (char *)objectid_str, "%s%d",
            MDM_PCDB_OBJECT_ID_HEADER, program_id);

        MDM_LOG_INFO1(("objectid_str: %s",objectid_str));

        /* Create System String for Object ID */
        mdm_status = MDM_Utils_CreateString(
                                (uint8_t *)"eng",
                                objectid_str,
                                (SYSTEMSTRING_Handle*)&sys_string);
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to create PCDB system string for ObjectID"));
            break;
        }

        /* Copy the Data into the API_MDM_DATA */
        *(SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data  =
                                                       sys_string;

    } while(false);


    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetPDLAssetID
 *****************************************************************************/
 /*!
 *  \brief          This Function get PDL Asset ID from the PCDB & generate
 *                  system Locator for the acquired value.
 *
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 MDM_INT_STATUS MDM_MDA_PCDB_GetPDLAssetID(
                                uint32_t                program_id,
                                uint32_t                start_index,
                                API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    XSTATUS                     pcdb_status = XSTATUS_ERROR;
    SYSTEMLOCATOR_Handle        sys_locator = SYSTEMLOCATOR_NULL_HANDLE;
    XDATA                       pData = {NULL, 0};
    uint32_t                    pcdb_prop_length = 0;
    PCDB_QUERY_DATA             pcdb_query_data;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetPDLAssetID");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Get Maximum Length for given PCDB Property */
        mdm_status = MDM_MDA_PCDB_GetPcdbPropertyMaxLength(
                                (uint32_t)E_PCDB_PROP_ASSET_ID,
                                &pcdb_prop_length);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to GetPcdb Property Max Length"));
            break;
        }

        pData.length = (uint16_t)pcdb_prop_length;

        /* Allocate a memory for Storing the Data into pData */
        mdm_status = MDM_CTRL_AllocateMemory(
                            pData.length,
                            (void **)&pData.data);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Allocate a Memory"));
            break;
        }

        memset(pData.data, 0, pData.length);

        /* Create PCDB Query */
        pcdb_query_data.content_ref_type    = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
        pcdb_query_data.ref_type.program_id = program_id;
        pcdb_query_data.prop_num            = (uint32_t)E_PCDB_PROP_ASSET_ID;
        pcdb_query_data.pcdb_query_type     = E_PCDB_QUERY_DATA_TYPE_INDEX;
        pcdb_query_data.data.index      = start_index;

        /* Request PCDB for ASSET_ID Value */
        pcdb_status = PCDB_GetPropDataEx(
                            g_mdm_pcdb_session_handle,
                            (PCDB_QUERY_DATA *)&pcdb_query_data,
                            (XDATA *)&pData);
        if(XSTATUS_OK != pcdb_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB DATA Property: ASSET_ID "
                            "pcdb_status : 0x%X", pcdb_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Create System Locator */
        mdm_status = MDM_MDA_PCDB_CreateURLSystemLocator(
                                                pData.data,
                                                &sys_locator);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Create URL Sys Locator"));
            break;
        }

        /* Copy the Data into the API_MDM_DATA */
        *(SYSTEMLOCATOR_Handle*)p_data->request_data_ptr.p_extended_content_data  =
                                                       sys_locator;

    } while(false);

    /* Free the Memory for Storing the Data into pData */
    if(NULL != pData.data)
    {
        MDM_CTRL_FreeMemory(pData.data);
        pData.data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetPDLGroupID
 *****************************************************************************/
 /*!
 *  \brief          This Function get PDL Group ID from the PCDB & generate
 *                  system Locator for the acquired value.
 *
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 MDM_INT_STATUS MDM_MDA_PCDB_GetPDLGroupID(
                                uint32_t                program_id,
                                uint32_t                start_index,
                                API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    XSTATUS                     pcdb_status = XSTATUS_ERROR;
    uint8_t                     group_str[MDM_PCDB_MAX_INT_STR_LEN] = {0};
    PCDB_QUERY_DATA             pcdb_query_data;
    SYSTEMLOCATOR_Handle        sys_locator = SYSTEMLOCATOR_NULL_HANDLE;
    uint32_t                    group_id = 0;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetPDLGroupID");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Create PCDB Query */
        pcdb_query_data.content_ref_type    = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
        pcdb_query_data.ref_type.program_id = program_id;
        pcdb_query_data.prop_num            = (uint32_t)E_PCDB_PROP_GROUP_PROGRAM_ID;
        pcdb_query_data.pcdb_query_type     = E_PCDB_QUERY_DATA_TYPE_INDEX;
        pcdb_query_data.data.index      = start_index;

        /* Request PCDB for GROUP_PROGRAM_ID Value */
        pcdb_status = PCDB_GetPropLongEx(
                            g_mdm_pcdb_session_handle,
                            (PCDB_QUERY_DATA *)&pcdb_query_data,
                            (XULONG *)&group_id);
        if(XSTATUS_OK != pcdb_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB DATA Property: GROUP_ID "
                            "pcdb_status : 0x%X", pcdb_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Convert Integer value into String */
        MDM_Utils_Itoa( group_id,(char *)group_str);

        /* Create System Locator */
        mdm_status = MDM_MDA_PCDB_CreateURLSystemLocator(
                                            (uint8_t *)group_str,
                                            &sys_locator);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Allocate a Memory"));
            break;
        }

        /* Copy the Data into the API_MDM_DATA */
        *(SYSTEMLOCATOR_Handle*)p_data->request_data_ptr.p_extended_content_data  =
                                                       sys_locator;

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetCreditMetadataList
 *****************************************************************************/
 /*!
 *  \brief          This Function retrieve Mulitple Credit List information
 *                  from PCDB.
 *
 *  \param[in]       p_object_handle   -  object handle/Response Handle
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[in/out]   p_num_elements    -  num of elemebts to be retrieved
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 MDM_INT_STATUS MDM_MDA_PCDB_GetCreditMetadataList(
                                API_MDM_Object_Handle   p_object_handle,
                                uint32_t                program_id,
                                uint32_t                start_index,
                                uint32_t *              p_num_elements,
                                API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    MDM_INT_STATUS              temp_mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS              temp_mdm_status1 = MDM_INT_STATUS_NOT_OK;
    uint32_t                    pcdb_prop_type[MDM_PCDB_MAX_CREDIT_LIST_PROPERTIES];
    uint32_t                    mdm_index, data_index = 0, credit_count;
    uint32_t                    num_elements = 0;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetCreditMetadataList");
    MDM_LOG_FN_ENTRY();

    /* Copy the p_num_elements value in to local variable */
    num_elements = *p_num_elements;

    MDM_MDA_PCDB_AggregateCreditProp(pcdb_prop_type);

    /* Loop for the Num of Credit List to be retrieved from the PCDB */
    for(mdm_index = start_index, data_index = 0;
        mdm_index < num_elements;
        mdm_index++, data_index++)
    {
        /* Retrieve Credit Properties */
        for(credit_count = 0;
            credit_count < MDM_PCDB_MAX_CREDIT_LIST_PROPERTIES;
            credit_count++)
        {
            MDM_LOG_INFO1(("credit_count 0x%X mdm_index: 0x%X", credit_count, mdm_index));

            switch(pcdb_prop_type[credit_count])
            {
                /* Request PCDB for CREDIT_TYPE */
                case E_PCDB_PROP_RMD_CREDIT_TYPE:
                {
                    temp_mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                                    program_id,
                                                    mdm_index,
                                                    pcdb_prop_type[credit_count],
                                                    (uint32_t *)(&p_data[data_index].request_data_ptr.p_credit->classification));
                }
                break;

                /* Request PCDB for PERSON_TITLE */
                case E_PCDB_PROP_RMD_PERSON_TITLE:
                {
                    temp_mdm_status = MDM_MDA_PCDB_GetSysStringValue(
                                                    program_id,
                                                    mdm_index,
                                                    pcdb_prop_type[credit_count],
                                                    (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_credit->person_title));
                }
                break;

                /* Request PCDB for PERSON_GIVEN_NAME */
                case E_PCDB_PROP_RMD_PERSON_GIVEN_NAME:
                {
                    temp_mdm_status = MDM_MDA_PCDB_GetSysStringValue(
                                                    program_id,
                                                    mdm_index,
                                                    pcdb_prop_type[credit_count],
                                                    (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_credit->person_given_name));
                }
                break;

                /* Request PCDB for PERSON_FAMILY_NAME */
                case E_PCDB_PROP_RMD_PERSON_FAMILY_NAME:
                {
                    temp_mdm_status = MDM_MDA_PCDB_GetSysStringValue(
                                                    program_id,
                                                    mdm_index,
                                                    pcdb_prop_type[credit_count],
                                                    (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_credit->person_family_name));
                }
                break;

                /* Request PCDB for PERSON_ORGANIZATION */
                case E_PCDB_PROP_RMD_PERSON_ORGANIZATION:
                {
                    temp_mdm_status = MDM_MDA_PCDB_GetSysStringValue(
                                                    program_id,
                                                    mdm_index,
                                                    pcdb_prop_type[credit_count],
                                                    (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_credit->organisation));
                }
                break;

                default:
                {
                    MDM_LOG_ERROR(("Invalid Credit Property 0x%X",
                                pcdb_prop_type[credit_count]));
                    temp_mdm_status = MDM_INT_STATUS_NOT_OK;
                }
                break;
            }

            /* If at least one Property acquired, returns status as a OK */
            if(MDM_INT_STATUS_OK == temp_mdm_status)
                temp_mdm_status1 = MDM_INT_STATUS_OK;
        }

        /* Fill self handle as for every Credit List Index */
        if(MDM_INT_STATUS_OK == temp_mdm_status1)
        {
            p_data[data_index].request_data_ptr.p_credit->self_handle =
                                                            p_object_handle;
        }

        /* If at least one Property acquired, returns status as a OK */
        if(MDM_INT_STATUS_OK == temp_mdm_status1)
            mdm_status = MDM_INT_STATUS_OK;

    }


    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetMediaInfo
 *****************************************************************************/
 /*!
 *  \brief          This function retrieve Media related information from PCDB.
 *
 *  \param[in]       p_object_handle   -  object handle/Response Handle
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_GetMediaInfo(
                              API_MDM_Object_Handle   p_object_handle,
                              uint32_t                program_id,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetMediaInfo");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Retrieve MEDIA_URI from the PCDB */
        mdm_status = MDM_MDA_PCDB_GetSysStringValue(
                                    program_id,
                                    start_index,
                                    (uint32_t)E_PCDB_PROP_RMD_MEDIA_URI,
                                    (SYSTEMSTRING_Handle *)&p_data->request_data_ptr.p_media->uri);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB Property MEDIA_URI"));
            break;
        }

        /* Retrieve MEDIA_TYPE from the PCDB */
        mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                    program_id,
                                    start_index,
                                    (uint32_t)E_PCDB_PROP_RMD_MEDIA_TYPE,
                                    (uint32_t *)&p_data->request_data_ptr.p_media->media_type);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB Property BOOKING_TYPE"));
            break;
        }

        /*
         * Currently, mime_type is not required from PCDB,
         * no need to fill anything.
         */

        /*
         * Retrun back the p_object_handle back to the
         * Application as self_handle
         */
        p_data->request_data_ptr.p_media->self_handle  =
                                                p_object_handle;

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetSysStringMetadatList
 *****************************************************************************/
 /*!
 *  \brief          This function retrieve Mutliple System String for Single
 *                  MDM Property from PCDB.
 *
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[in]       pcdb_prop_type    -  PCDB_PROP
 *  \param[in/out]   p_num_elements    -  num of elemebts to be retrieved
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 MDM_INT_STATUS MDM_MDA_PCDB_GetSysStringMetadatList(
                                uint32_t                program_id,
                                uint32_t                start_index,
                                uint32_t *              p_num_elements,
                                uint32_t                pcdb_prop_type,
                                API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    MDM_INT_STATUS              temp_mdm_status = MDM_INT_STATUS_NOT_OK;
    uint32_t                    mdm_index, data_index = 0;
    uint32_t                    num_elements = 0;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetSysStringMetadatList");
    MDM_LOG_FN_ENTRY();

    /* Copy the p_num_elements value in to local variable */
    num_elements = *p_num_elements;

    /* Retrieve System String from the PCDB */
    for(mdm_index = start_index, data_index = 0;
        mdm_index < num_elements;
        mdm_index++, data_index++)
    {
        switch(pcdb_prop_type)
        {
            /* Request PCDB for AUDIO_LANGUAGE */
            case E_PCDB_PROP_RMD_AUDIO_LANGUAGE:
            {
                mdm_status = MDM_MDA_PCDB_GetSysStringValue(
                                                program_id,
                                                mdm_index,
                                                pcdb_prop_type,
                                                (SYSTEMSTRING_Handle*)&(p_data->request_data_ptr.p_audio_lang[data_index]));
            }
            break;

            /* Request PCDB for SUBTITLE_LANGUAGE */
            case E_PCDB_PROP_RMD_SUBTITLE_LANGUAGE:
            {
                mdm_status = MDM_MDA_PCDB_GetSysStringValue(
                                                program_id,
                                                mdm_index,
                                                pcdb_prop_type,
                                                (SYSTEMSTRING_Handle*)&(p_data->request_data_ptr.p_subtitle_lang[data_index]));
            }
            break;

            /* Request PCDB for CRITIC_REVIEW */
            case E_PCDB_PROP_RMD_CRITIC_REVIEW:
            {
                mdm_status = MDM_MDA_PCDB_GetSysStringValue(
                                                program_id,
                                                mdm_index,
                                                pcdb_prop_type,
                                                (SYSTEMSTRING_Handle*)&(p_data->request_data_ptr.p_critics_review[data_index]));
            }
            break;

            /* Request PCDB for AWARD_INFO */
            case E_PCDB_PROP_RMD_AWARD_INFO:
            {
                mdm_status = MDM_MDA_PCDB_GetSysStringValue(
                                                program_id,
                                                mdm_index,
                                                pcdb_prop_type,
                                                (SYSTEMSTRING_Handle*)&(p_data->request_data_ptr.p_awards_info[data_index]));
            }
            break;

            /* Request PCDB for MARKET_MESSAGE */
            case E_PCDB_PROP_RMD_MARKET_MESSAGE:
            {
                mdm_status = MDM_MDA_PCDB_GetSysStringValue(
                                                program_id,
                                                mdm_index,
                                                pcdb_prop_type,
                                                ((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data) + data_index);
            }
            break;

            /* Request PCDB for KEYWORD_TAG */
            case E_PCDB_PROP_RMD_KEYWORD_TAG:
            {
                mdm_status = MDM_MDA_PCDB_GetSysStringValue(
                                                program_id,
                                                mdm_index,
                                                pcdb_prop_type,
                                                (SYSTEMSTRING_Handle*)&(p_data->request_data_ptr.p_keywords[data_index]));
            }
            break;

            default:
            {
                MDM_LOG_ERROR(("Invalid String Property 0x%X", pcdb_prop_type));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
            break;

        }
        /* If at least one Property acquired, returns status as a OK */
        if(MDM_INT_STATUS_OK == mdm_status)
            temp_mdm_status = MDM_INT_STATUS_OK;
    }

    MDM_LOG_FN_EXIT(temp_mdm_status);
    return(temp_mdm_status);
}



/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_CreateProgramSysLocator
 *****************************************************************************/
 /*!
 *  \brief          This functions create a Program System Locator with
 *                  given Quarter-plet.
 *
 *  \param[in]       ori_net_id         -  ori_net_id
 *  \param[in]       ts_id              -  ts_id
 *  \param[in]       service_id         -  service_id
 *  \param[in]       event_id           -  event_id
 *  \param[out]      sys_locator_handle -  sys_locator_handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_PCDB_CreateProgramSysLocator(
                        uint16_t                ori_net_id,
                        uint16_t                ts_id,
                        uint16_t                service_id,
                        uint16_t                event_id,
                        SYSTEMLOCATOR_Handle *  sys_locator_handle)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    SYSTEMLOCATOR_Handle        loc_sys_loc_handle = SYSTEMLOCATOR_NULL_HANDLE;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_CreateProgramSysLocator");
    MDM_LOG_FN_ENTRY();

    if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty(
                                    SYSTEMLOCATOR_PROTOCOL_DVB,
                                    SYSTEMLOCATOR_TYPE_PROGRAMME,
                                    &loc_sys_loc_handle))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty(
                                            loc_sys_loc_handle,
                                            SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                            ori_net_id))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty(
                                            loc_sys_loc_handle,
                                            SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                            ts_id))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty(
                                            loc_sys_loc_handle,
                                            SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                            service_id))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty(
                                            loc_sys_loc_handle,
                                            SYSTEMLOCATOR_PROPID_I_EVENT_ID,
                                            event_id))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else
    {
        /* All is Well */
        mdm_status = MDM_INT_STATUS_OK;

        /* Return back the local Sys Locator Handle */
        *sys_locator_handle = loc_sys_loc_handle;
    }

    /* In failure case, need to destroy the System Locator */
    if((MDM_INT_STATUS_OK != mdm_status) &&
       (SYSTEMLOCATOR_NULL_HANDLE != loc_sys_loc_handle))
    {
        SYSTEMLOCATOR_Delete(loc_sys_loc_handle);
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_CreateURLSystemLocator
 *****************************************************************************/
 /*!
 *  \brief          This functions create System Locator for given String with;
 *                  Locator Type        SYSTEMLOCATOR_PROTOCOL_URI
 *                  Locator Protocol    SYSTEMLOCATOR_TYPE_URI_RESOURCE
 *
 *  \param[in]       string              -  string
  *  \param[out]     sys_locator_handle -  sys_locator_handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_PCDB_CreateURLSystemLocator(
                        uint8_t *               string,
                        SYSTEMLOCATOR_Handle *  sys_locator_handle)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_CreateURLSystemLocator");
    MDM_LOG_FN_ENTRY();

    if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty(
                                    SYSTEMLOCATOR_PROTOCOL_URI,
                                    SYSTEMLOCATOR_TYPE_URI_RESOURCE,
                                    sys_locator_handle))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetStringProperty(
                                            *sys_locator_handle,
                                            SYSTEMLOCATOR_PROPID_S_URI,
                                            string))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /* All is Well */
        mdm_status = MDM_INT_STATUS_OK;
    }

    /* In failure case, need to destroy the System Locator */
    if((MDM_INT_STATUS_OK != mdm_status) &&
       (SYSTEMLOCATOR_NULL_HANDLE != *sys_locator_handle))
    {
        SYSTEMLOCATOR_Delete(*sys_locator_handle);
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_ConvertBytesToHexString
 *****************************************************************************/
 /*!
 *  \brief          This function converts a stream of bytes to a HEX
 *                  string equivalent.
 *
 *  \param[in]      str_bytes      - Pointer to the stream of bytes.
 *  \param[in]      str_bytes_len  - No of bytes to be converted .
 *  \param[in/out]  hex_bytes        - Pointer to store the converted HEX string.
 *  \param[in]      hex_bytes_len    - No. of bytes pointed by hex_bytes
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static void MDM_MDA_PCDB_ConvertBytesToHexString(
                                uint8_t *       str_bytes,
                                uint32_t        str_bytes_len,
                                uint8_t *       hex_bytes,
                                uint32_t        hex_bytes_len)
{
    uint32_t        str_index, hex_index = 0U;
    uint32_t        max_write = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_ConvertBytesToHexString");
    MDM_LOG_FN_ENTRY();

    /* Additional check to ensure there is enough space for encoding
       atleast one byte else no need to do anything */
    if (str_bytes_len > 0U && (hex_bytes_len > 2U))
    {
        memset(hex_bytes, 0U, hex_bytes_len);

        max_write = hex_bytes_len - 2U;

        for(str_index = 0U;
           ((str_index < str_bytes_len) && (hex_index < max_write));
           str_index++)
        {
            sprintf(((char *)&hex_bytes[hex_index]),"%02x", str_bytes[str_index]);
            hex_index = hex_index + 2U;
        }
    }

    MDM_LOG_INFO1(("HexString: '%s'",hex_bytes));

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetUCharSysStringValue
 *****************************************************************************/
 /*!
 *  \brief          This function Retrieves UCHAR Values for Certain Propeties
 *                  in the format of systemstring
 *
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[in]       pcdb_prop_type    -  PCDB_PROP
 *  \param[out]      sys_value         -  Pointer to the variable
 *  \param[in]       b_hex_conversion  -  if flag set, raw bytes converted into
 *                                         Hex Conversion Data.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_GetUCharSysStringValue(
                            uint32_t                program_id,
                            uint32_t                start_index,
                            uint32_t                pcdb_prop_type,
                            SYSTEMSTRING_Handle *   sys_value,
                            bool                    b_hex_conversion)
{
    MDM_INT_STATUS      mdm_status  = MDM_INT_STATUS_OK;
    XSTATUS             pcdb_status = XSTATUS_ERROR;
    uint8_t *           sys_string  = NULL;
    uint32_t            hex_str_len = 3;
    uint32_t            pcdb_prop_length = 1;
    PCDB_QUERY_DATA     pcdb_query_data;
    uint8_t             hex_string[3]= {0};
    uint8_t             value = 0;
    uint8_t             data[2] = {0};

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetDataValue");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Create PCDB Query */
        pcdb_query_data.content_ref_type    = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
        pcdb_query_data.ref_type.program_id = program_id;
        pcdb_query_data.prop_num            = pcdb_prop_type;
        pcdb_query_data.pcdb_query_type     = E_PCDB_QUERY_DATA_TYPE_INDEX;
        pcdb_query_data.data.index          = start_index;

        /* Request PCDB for USHORT Value */
        pcdb_status = PCDB_GetPropCharEx(
                            g_mdm_pcdb_session_handle,
                            (PCDB_QUERY_DATA *)&pcdb_query_data,
                            (XUCHAR *)&value);
        if(XSTATUS_OK != pcdb_status)
        {
            MDM_LOG_ERROR(("Failed to Get PCDB UChar Property: 0x%X "
                            "pcdb_status: 0x%X", pcdb_prop_type, pcdb_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        sys_string  = data;

        /* copy the data into allocated memory */
        *sys_string = value;

        /* Check that Hex Conversion Required on Data */
        if(b_hex_conversion)
        {
            /* Convert Bytes to Hex String */
            MDM_MDA_PCDB_ConvertBytesToHexString(
                                        sys_string,
                                        pcdb_prop_length,
                                        hex_string,
                                        hex_str_len);

            sys_string = hex_string;
        }

        /* Create System String */
        mdm_status = MDM_Utils_CreateString(
                                (uint8_t *)"eng",
                                sys_string,
                                (SYSTEMSTRING_Handle*)sys_value);
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to create PCDB system string"));
            break;
        }
    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}




