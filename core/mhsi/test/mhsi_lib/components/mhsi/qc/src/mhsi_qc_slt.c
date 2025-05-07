/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name                : MHSI
*  Task/Module Name            : Service Lookup Table / Query Controller
*  File Name                   : mhsi_qc_slt.c
*  Author                      : Srinivasa Gopala.P.K.
*  Originated                  : 27/04/2010
*
*  Description                 : This source file contains the implemention
*                                w.r.t service database information extraction.
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"
#include "systemstring.h"

/* API Includes  */
#include "apimhsi.h"
#include "binxml_api.h"
#include "dbengine_api.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_log.h"
#include "mhsi_cfg.h"
#include "mhsi_qc_binxml_hlpr.h"
#include "mhsi_memman.h"

/*! @brief  value to check db open or not */
#define MHSI_QC_SLT_DB_OPEN (0x00000001U)

/*! @brief  values to check whether statement prepared or not */
#define MHSI_QC_SLT_DB_PER_SERV_REF (0x00000002U)
#define MHSI_QC_SLT_DB_PER_SERV_KEY (0x00000004U)
#define MHSI_QC_SLT_DB_ALL_SERV_KEYS (0x00000008U)

/** Enumeration of the various types of queries possible on the SLT */
typedef enum
{
    MHSI_QC_SLT_QUERY_TYPE_PER_SERV_REF        = 0,
    MHSI_QC_SLT_QUERY_TYPE_PER_SERV_KEY        = 1,
    MHSI_QC_SLT_QUERY_TYPE_ALL_SERV_KEYS       = 2
}MHSI_QC_SLT_QUERY_TYPES;


/*! @brief  structure to maintain service db information */
typedef struct MHSI_QC_SLT_DB_MGMT_TAG
{
    char file_name[MHSI_MAX_FILE_NAME_LENGTH];
    DBENGINE_API_DbContext *dbHandle;
    MHSI_QC_SEGMENT_STATE segment_state;
    uint32_t db_state;
    /* Prepared Statements */
    DBENGINE_API_Stmt *stmt_per_serv_ref;
    DBENGINE_API_Stmt *stmt_per_serv_hdl;
    DBENGINE_API_Stmt *stmt_all_serv_hdls;
    uint8_t user_count;
    bool awaiting_release;
}MHSI_QC_SLT_DB_MGMT;

extern MHSI_QC_SVC_FILTER_LIST_PROP g_mhsi_svcfilter_prop;


MHSI_QC_SERVICE_CACHE_ELEM* g_mhsi_qc_slt_cache;
static MHSI_QC_SLT_DB_MGMT f_mhsi_qc_slt_db;
bool g_mhsi_qc_service_cache_populated = (bool)false;

MHSI_INT_STATUS MHSI_QC_GetAllServHdlsCallback(
                                        void* pArg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result);

MHSI_INT_STATUS MHSI_QC_GetServHdlCallback(
                                        void* pArg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result);

MHSI_INT_STATUS MHSI_QC_GetServRefCallback(
                                        void* pArg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result);


/*******************************************************************************
 *  Function Name : MHSI_QC_GetAllServHdlsCallback
 ******************************************************************************/
 /*!
 *  @brief          Callback function to store all service triplets into global
 *                  service cache.
 *
 *
 *  @param[in]      pArg - parameter passed to the callback at the onset of
 *                         execution of the SQL statement.
 *  @param[in]      argc - is the number of columns retrieved per record.
 *  @param[in]      str_val - an array of character pointers to string values
 *                            retrieved from the record.
 *  @param[in]      str_len - an array of integer pointers to lengths of the
 *                            string values in str_val.
 *  @param[in]      int_val - an array of integer pointers to integral values
 *                            retrieved from the record.
 *  @param[out]     results - a count of the number of records retrieved.
 *
 *
 *  @return             Returns status '0' as sought by SQLite.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetAllServHdlsCallback(
                                            void* pArg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* result)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint32_t slt_index = 0U;
    char *fragment = NULL;
    MHSI_QC_BINXML_PARAM binxml_param;
    MHSI_QC_SERVICE_SCHEMA_FIELDS service_schema_fields;
    MHSI_API_SERVICE_FLAGS binxml_service_flags;
    MHSI_API_SERVICE_FLAGS service_flags;
    uint32_t service_flags_mask = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetAllServHdlsCallback");
    MHSI_QC_LOG_PARAMS(("Entry."));

    str_val = str_val;
    str_len = str_len;
    argc    = argc;
    pArg = pArg;
    result = result;


    for(slt_index = 0U; slt_index <= g_mhsi_svcfilter_prop.svcfilter_last_valid_index;
                                                                 slt_index++)
    {
        if( (MHSI_QC_SVC_SLOT_IN_USE == g_mhsi_qc_slt_cache[slt_index].slot) &&
            (g_mhsi_qc_slt_cache[slt_index].service_prop.service_reference.service_id ==
            ((uint16_t)int_val[MHSI_QC_RESULT_ELEMENT_1])) &&
            (g_mhsi_qc_slt_cache[slt_index].service_prop.service_reference.network_id ==
            ((uint16_t)int_val[MHSI_QC_RESULT_ELEMENT_2])) &&
            (g_mhsi_qc_slt_cache[slt_index].service_prop.service_reference.ts_id ==
            ((uint16_t)int_val[MHSI_QC_RESULT_ELEMENT_3] )))
        {

            MHSI_QC_LOG_INFO3(("serv_hdl: %u",
                                    int_val[MHSI_QC_RESULT_ELEMENT_0]));

            g_mhsi_qc_slt_cache[slt_index].s_handle =
                                        (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_0];
            /*
                       * service found in directory.db. so, this is a valid service
                     */
            g_mhsi_qc_slt_cache[slt_index].is_valid = true;

            if(((MHSI_QC_RESULT_ELEMENT_VALUES)argc == MHSI_QC_RESULT_ELEMENT_5) &&
                (NULL != str_val[MHSI_QC_RESULT_ELEMENT_4]))
            {
                fragment = (char*)MHSI_QC_MALLOC((uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_4] + 1U);

                if(NULL != fragment)
                {
                    memcpy(fragment,
                           str_val[MHSI_QC_RESULT_ELEMENT_4],
                           (size_t)str_len[MHSI_QC_RESULT_ELEMENT_4]);

                    (fragment)[str_len[MHSI_QC_RESULT_ELEMENT_4]] = NULL_TERMINATOR;
                }
            }

            if(NULL != fragment)            {

                memset(&(service_schema_fields),0xFF, sizeof(MHSI_QC_SERVICE_SCHEMA_FIELDS));

                service_schema_fields.media_list = NULL;
                service_schema_fields.required_fields = MHSI_QC_SVC_SCHEMA_FIELD_SERVICE_FLAGS;

                status = MHSI_QC_BinXMLDecodeResourceManagement(MHSI_QC_XML_SCHEMA_TYPE_SERVICE,
                                                               (void *)&service_schema_fields,
                                                               true);
                if (MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("Resource allocation failed for BinXML decoding."));
                    break;
                }

                binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_SERVICE;
                binxml_param.tag = NULL;
                binxml_param.binxml_output.svc_schema_output = &service_schema_fields;


                MHSI_QC_LOG_INFO1(("Decoding BinXML"));
                status = MHSI_QC_DecodeBinXML(
                                            (char*)fragment,
                                            &binxml_param);

                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("Decoding of Service BinXML failed for s_handle %u.",
                                       g_mhsi_qc_slt_cache[slt_index].s_handle));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                /* Merge flags in cache and binXML */
                if(service_schema_fields.service_flags != MHSI_INT_INVALID_NUMBER)
                {
                    binxml_service_flags = (MHSI_API_SERVICE_FLAGS)service_schema_fields.service_flags;
                    service_flags = g_mhsi_qc_slt_cache[slt_index].service_prop.service_flag;

                    MHSI_QC_LOG_INFO1(("Service flags: 0x%X", service_flags));

                    service_flags_mask = g_mhsi_qc_slt_cache[slt_index].service_prop.mask;

                    /* Map binXML and cache flags using mask provided */
                    service_flags = MHSI_QC_MapSvcFlagsSchemaToAPI(binxml_service_flags,
                                                                   service_flags,
                                                                   0U,
                                                                   service_flags_mask);

                    g_mhsi_qc_slt_cache[slt_index].service_prop.service_flag = service_flags;

                    MHSI_QC_LOG_INFO1(("Service flags after mapping: 0x%X", service_flags));
                }

                /* Free the resources allocated for BinXML decode */
                (void)MHSI_QC_BinXMLDecodeResourceManagement(MHSI_QC_XML_SCHEMA_TYPE_SERVICE,
                                                            (void *)&service_schema_fields,
                                                             false);

                MHSI_QC_FREE(fragment);
            }
            else
            {
                MHSI_QC_LOG_INFO1(("BinXML fragment is not found for  s_handle %u.",
                                       g_mhsi_qc_slt_cache[slt_index].s_handle));
            }

            /*
             * Intermediate service database is required only if Relative Search is
             * enabled. Please refer config file to configure appropriately.
             */
            if (true == MHSI_CFG_RetrieveIntermediateServDBInfo())
            {
                status = MHSI_QC_SVCFLTR_ServiceDBInsert(
                                    g_mhsi_qc_slt_cache[slt_index].s_handle,
                                    &(g_mhsi_qc_slt_cache[slt_index].service_prop));

                if (status != MHSI_INT_STATUS_OK)
                {
                    MHSI_QC_LOG_ERROR(("Intermediate Database service insertion failed"));
                }
            }
            break;
        }
    }


    MHSI_QC_LOG_RETURN(("Exit"));
    return status;

}

/*******************************************************************************
 *  Function Name : MHSI_QC_GetServHdlCallback
 ******************************************************************************/
 /*!
 *  @brief          Callback function to store service handle.
 *
 *
 *  @param[in]      pArg - parameter passed to the callback at the onset of
 *                         execution of the SQL statement.
 *  @param[in]      argc - is the number of columns retrieved per record.
 *  @param[in]      str_val - an array of character pointers to string values
 *                            retrieved from the record.
 *  @param[in]      str_len - an array of integer pointers to lengths of the
 *                            string values in str_val.
 *  @param[in]      int_val - an array of integer pointers to integral values
 *                            retrieved from the record.
 *  @param[out]     results - a count of the number of records retrieved.
 *
 *
 *  @return             Returns status '0' as sought by SQLite.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetServHdlCallback(
                                        void* pArg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    int32_t* serv_hdl;


    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetServHdlCallback");
    MHSI_QC_LOG_PARAMS(("Entry."));

	str_val = str_val;
	str_len = str_len;
	argc    = argc;
    result = result;

    serv_hdl = (int32_t*)pArg;

    *serv_hdl = int_val[MHSI_QC_RESULT_ELEMENT_0];

    MHSI_QC_LOG_INFO3(("serv_hdl: %u", int_val[MHSI_QC_RESULT_ELEMENT_0]));

    MHSI_QC_LOG_RETURN(("Exit"));
    return status;

}

/*******************************************************************************
 *  Function Name : MHSI_QC_GetServRefCallback
 ******************************************************************************/
 /*!
 *  @brief          Callback function to store service reference of particular
 *                  service handle.
 *
 *
 *  @param[in]      pArg - parameter passed to the callback at the onset of
 *                         execution of the SQL statement.
 *  @param[in]      argc - is the number of columns retrieved per record.
 *  @param[in]      str_val - an array of character pointers to string values
 *                            retrieved from the record.
 *  @param[in]      str_len - an array of integer pointers to lengths of the
 *                            string values in str_val.
 *  @param[in]      int_val - an array of integer pointers to integral values
 *                            retrieved from the record.
 *  @param[out]     results - a count of the number of records retrieved.
 *
 *
 *  @return             Returns status '0' as sought by SQLite.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetServRefCallback(
                                        void* pArg,
                                        int32_t argc,
                                        const char** str_val,
                                        const int32_t* str_len,
                                        const int32_t* int_val,
                                        void* result)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_API_SERVICE_REF* serv_ref;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetServRefCallback");
    MHSI_QC_LOG_PARAMS(("Entry."));

    str_val = str_val;
    str_len = str_len;
    argc    = argc;
    result = result;

    serv_ref = (MHSI_API_SERVICE_REF*)pArg;

    serv_ref->service_id = (uint16_t)int_val[MHSI_QC_RESULT_ELEMENT_0];

    serv_ref->network_id = (uint16_t)int_val[MHSI_QC_RESULT_ELEMENT_1];

    serv_ref->ts_id = (uint16_t)int_val[MHSI_QC_RESULT_ELEMENT_2];

    MHSI_QC_LOG_INFO3(("s_id: %d | n_id: %d | ts_id: %d",
                            int_val[MHSI_QC_RESULT_ELEMENT_0],
                            int_val[MHSI_QC_RESULT_ELEMENT_1],
                            int_val[MHSI_QC_RESULT_ELEMENT_2]));

    MHSI_QC_LOG_RETURN(("Exit"));
    return status;

}

/*********************************************************************************
 *  Function Name : MHSI_QC_MapSvcFlagsSchemaToAPI
 *********************************************************************************/
 /*!
 *  @brief          Function to merge binxml_flags and cache_flags using mask.
 *
 *  @param[in]      binxml_flags - flags retrieved from binXML.
 *
 *  @param[in]      new_cache_flags - flags set by client.
 *
 *  @param[in]      old_cache_flags - flags set previously.
 *
 *  @param[in]      mask - mask set by client to specify bits to be considered.
 *
 *  @return         Returns the flag after merging binXML and cache flags.
 *
 ***********************************************************************************/
uint32_t MHSI_QC_MapSvcFlagsSchemaToAPI(uint32_t binxml_flags,
                                        uint32_t new_cache_flags,
                                        uint32_t old_cache_flags,
                                        uint32_t mask)
/***********************************************************************************/
{
    uint32_t flags = 0U;

    /* Map binXML flags present */
    if(binxml_flags & (uint32_t)MHSI_QC_SCHEMA_SERVICE_FLAGS_HAS_STORE)
    {
        flags |= MHSI_API_SERVICE_FLAGS_HAS_STORE;
    }

    if(binxml_flags & (uint32_t)MHSI_QC_SCHEMA_SERVICE_FLAGS_HAS_RELATED)
    {
        flags |= MHSI_API_SERVICE_FLAGS_HAS_RELATED;
    }

    if(binxml_flags & (uint32_t)MHSI_QC_SCHEMA_SERVICE_FLAGS_HAS_CATCHUP)
    {
        flags |= MHSI_API_SERVICE_FLAGS_HAS_CATCHUP;
    }

    /* Get valid flag bits from cache using mask */
    new_cache_flags &= mask;

    old_cache_flags &= ~(mask);
    flags &= ~(mask);

    /* Merge binXML and cache flags */
    flags |= new_cache_flags;
    flags |= old_cache_flags;

    return flags;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_PopulateServiceCache
 ******************************************************************************/
 /*!
 *  @brief          Function to populate/retreive all the service triplets into
 *                  global service cache.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_PopulateServiceCache(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    bool seg_state_set = false;
    bool flag = false;
    bool mutex_locked = false;
    MHSI_QC_DB_SLOT* db_slot = NULL;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_CFG_ALL_INFO* information;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_PopulateServiceCache");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_CFG_RetrieveAllInfo(&information);

    do
    {
        f_mhsi_qc_slt_db.segment_state = MHSI_QC_SEG_STATE_IDLE;

        status = MHSI_QC_ChangeSegState(
                                    &(f_mhsi_qc_slt_db.segment_state),
                                    MHSI_QC_SEG_STATE_EXEC,
                                    &(f_mhsi_qc_slt_db.user_count),
                                    &(f_mhsi_qc_slt_db.awaiting_release));

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ChangeSegState failed."));
            break;
        }
        seg_state_set = true;


        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                        f_mhsi_qc_slt_db.db_state,
                        MHSI_QC_SLT_DB_OPEN)) != MHSI_QC_SLT_DB_OPEN)
        {
            slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
            slot_crit.db_crit.file_index = 1U;

            if(MHSI_INT_STATUS_OK != (status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_SERVICE,
                                     &db_slot,
                                     &slot_crit,
                                     (MHSI_CC_FILE_INFO*)NULL)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."
                                   "index: %u",
                                   slot_crit.db_crit.file_index));
                status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                break;
            }
            /* Lock the database */
            if(MHSI_INT_STATUS_OK != MHSI_QC_LockDBMutex(&(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            else
            {
                mutex_locked = true;
            }

            /*
             * Intermediate service database is required only if Relative Search is
             * enabled. Please refer config file to configure appropriately.
             */
            if (true == MHSI_CFG_RetrieveIntermediateServDBInfo())
            {
                /* create the intermediate service database that will be used for
                   search based filtering & sorting, i.e., sort based on lcn,
                   exclude/include certain services like HD, HIDDEN, ADULT, etc */
                (void)MHSI_QC_SVCFLTR_ServiceDBCreate();
            }

            /* Prepare statement to Populate intermediate service cache */
            f_mhsi_qc_slt_db.dbHandle = (db_slot)->db_handle;
            f_mhsi_qc_slt_db.awaiting_release = db_slot->awaiting_release;
            f_mhsi_qc_slt_db.user_count = db_slot->user_count;
            f_mhsi_qc_slt_db.segment_state = db_slot->segment_state;
            strcpy(f_mhsi_qc_slt_db.file_name, db_slot->db_mgmt.file_name);

            MHSI_QC_SET_DB_ELEMENT_STATE(f_mhsi_qc_slt_db.db_state,
                                                   MHSI_QC_SLT_DB_OPEN);

        }
        else
        {
            MHSI_QC_LOG_INFO1(("service.db already opened. No need to open"));
        }

        MHSI_QC_BuildAndExecDynamicSvcQuery(f_mhsi_qc_slt_db.dbHandle,
                                            NULL,
                                            MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS,
                                            MHSI_QC_GetAllServHdlsCallback);

        if(MHSI_INT_STATUS_OK != MHSI_QC_LockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockChkVarMutex failed."));
            break;
        }

        g_mhsi_qc_service_cache_populated = (bool)true;
        g_mhsi_svcfilter_prop.svcfilter_trans_complete = true; /* Transaction completed */

        if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockChkVarMutex failed."));
            break;
        }
    }while(flag);

    if (seg_state_set)
    {
        status = MHSI_QC_ChangeSegState(
                                    &(f_mhsi_qc_slt_db.segment_state),
                                    MHSI_QC_SEG_STATE_IDLE,
                                    &(f_mhsi_qc_slt_db.user_count),
                                    &(f_mhsi_qc_slt_db.awaiting_release));

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ChangeSegState failed."));
        }
        else
        {
            if(MHSI_QC_SEG_STATE_RELEASE == f_mhsi_qc_slt_db.segment_state)
            {
                (void)MHSI_QC_Finalise_SLT();
            }
        }
    }

    if(mutex_locked)
    {
        if (db_slot != NULL)
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(&(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if (MHSI_INT_STATUS_OK !=
                        MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_SERVICE, db_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_GetServiceHdlIndex
 ******************************************************************************/
 /*!
 *  @brief          Function to retrieve service handle of the given service
 *                  reference.
 *
 *  @param[in]      serv_ref - the service triplet consisting of service id,
 *                             original network id and transport stream id.
 *  @param[out]     serv_hdl - the service hdl index retrieved from Service
 *                             Lookup Table or the SLT cache.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetServiceHdlIndex(
                                 const MHSI_API_SERVICE_REF* serv_ref,
                                 uint32_t* serv_hdl)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    uint32_t l_index;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetServiceHdlIndex");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {

        if(!(serv_ref) || !(serv_hdl))
        {
            MHSI_QC_LOG_ERROR(("serv_hdl and/or serv_ref are/is Null."));
            break;
        }

        if(MHSI_INT_STATUS_OK != MHSI_QC_LockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockChkVarMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        MHSI_QC_LOG_INFO2(("service_id : %u | ts_id: %u | network_id: %u",
                           serv_ref->service_id,
                           serv_ref->ts_id,
                           serv_ref->network_id));

        if(g_mhsi_qc_service_cache_populated)
        {
            for(l_index = (uint32_t)0; l_index <= g_mhsi_svcfilter_prop.svcfilter_last_valid_index; l_index++)
            {
                if((g_mhsi_qc_slt_cache[l_index].service_prop.service_reference.service_id ==
                    serv_ref->service_id) &&
                   (g_mhsi_qc_slt_cache[l_index].service_prop.service_reference.network_id ==
                   serv_ref->network_id) &&
                   (g_mhsi_qc_slt_cache[l_index].service_prop.service_reference.ts_id ==
                    serv_ref->ts_id) &&
                    (g_mhsi_qc_slt_cache[l_index].is_valid == true))
                {
                    *serv_hdl = g_mhsi_qc_slt_cache[l_index].s_handle;
                    status = MHSI_INT_STATUS_OK;
                    MHSI_QC_LOG_INFO2(("service hdl: %u", *serv_hdl));
                    break;
                }
            }
        }

        if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockChkVarMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_GetServiceReference
 ******************************************************************************/
 /*!
 *  @brief          Function to extract service reference for the given service
 *                  handle.
 *
 *  @param[in]      serv_ref - the service triplet consisting of service id,
 *                             original network id and transport stream id.
 *  @param[in]      serv_hdl - the service hdl index retrieved from Service
 *                             Lookup Table or the SLT cache.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetServiceReference(
                                 MHSI_API_SERVICE_REF* serv_ref,
                                 uint32_t serv_hdl)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    int32_t l_index = 0;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetServiceReference");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if(!(serv_ref))
        {
            MHSI_QC_LOG_ERROR(("serv_ref is Null."));
            break;
        }

        if(MHSI_INT_STATUS_OK != MHSI_QC_LockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockChkVarMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        MHSI_QC_LOG_INFO2(("service hdl: %u", serv_hdl));

        if(g_mhsi_qc_service_cache_populated)
        {
            for(l_index = 0; l_index <= (int32_t)g_mhsi_svcfilter_prop.svcfilter_last_valid_index; l_index++)
            {
                if((g_mhsi_qc_slt_cache[l_index].s_handle == serv_hdl) &&
                   (g_mhsi_qc_slt_cache[l_index].is_valid == true))
                {
                    *serv_ref = g_mhsi_qc_slt_cache[l_index].service_prop.service_reference;
                    status = MHSI_INT_STATUS_OK;
                    MHSI_QC_LOG_INFO2(("service_id : %u | ts_id: %u | network_id: %u",
                                        serv_ref->service_id,
                                        serv_ref->ts_id,
                                        serv_ref->network_id));
                    break;
                }
            }
        }

        if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockChkVarMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }


    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/*******************************************************************************
 *  Function Name : MHSI_QC_Finalise_SLT
 ******************************************************************************/
 /*!
 *  @brief          Function to do cleanup operation on Service DB.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_Finalise_SLT(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_Finalise_SLT");
    MHSI_QC_LOG_FN_ENTRY();

    if(NULL == f_mhsi_qc_slt_db.dbHandle)
    {
        status = MHSI_INT_STATUS_OK;
    }

    else
    {
        do
        {
            status = MHSI_QC_ChangeSegState(
                        &(f_mhsi_qc_slt_db.segment_state),
                        MHSI_QC_SEG_STATE_RELEASE,
                        &(f_mhsi_qc_slt_db.user_count),
                        &(f_mhsi_qc_slt_db.awaiting_release));

            if(MHSI_INT_STATUS_OK == status)
            {
                if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                f_mhsi_qc_slt_db.db_state,
                                MHSI_QC_SLT_DB_ALL_SERV_KEYS)) == MHSI_QC_SLT_DB_ALL_SERV_KEYS)
                {
                    db_status = DBENGINE_API_Finalize(
                                            f_mhsi_qc_slt_db.stmt_all_serv_hdls);

                    if (DBENGINE_API_STATUS_OK != db_status)
                    {
                        MHSI_QC_LOG_ERROR(("DBENGINE_API_Finalize:"
                                         "f_mhsi_qc_slt_db.stmt_all_serv_hdls:"
                                         "status:%d error:%s\n",status,
                                         MHSI_QC_DBErrorMsg(f_mhsi_qc_slt_db.dbHandle)));
                        status = MHSI_INT_STATUS_NOT_OK;
                        break;
                    }

                    MHSI_QC_RESET_DB_ELEMENT_STATE(f_mhsi_qc_slt_db.db_state,
                                                   MHSI_QC_SLT_DB_ALL_SERV_KEYS);
                }

                if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                f_mhsi_qc_slt_db.db_state,
                                MHSI_QC_SLT_DB_OPEN)) == MHSI_QC_SLT_DB_OPEN)
                {
                    db_status = DBENGINE_API_Close(f_mhsi_qc_slt_db.dbHandle);

                    if (DBENGINE_API_STATUS_OK != db_status)
                    {
                        MHSI_QC_LOG_ERROR(("DBENGINE_API_Close:"
                                         "f_mhsi_qc_slt_db.stmt_all_serv_hdls:"
                                         "status:%d error:%s\n",status,
                                         MHSI_QC_DBErrorMsg(f_mhsi_qc_slt_db.dbHandle)));
                        status = MHSI_INT_STATUS_NOT_OK;
                        break;
                    }

                    MHSI_QC_RESET_DB_ELEMENT_STATE(f_mhsi_qc_slt_db.db_state,
                                                   MHSI_QC_SLT_DB_OPEN);
                }
            }

            else
            if(MHSI_INT_STATUS_ASYNC == status)
            {
                MHSI_QC_LOG_WARN(("%s shall be released asynchronously.",
                                f_mhsi_qc_slt_db.file_name));
            }

            else
            {
                MHSI_QC_LOG_ERROR(("Misdemeanour"));
            }
        }while(flag);

        if(MHSI_INT_STATUS_OK == status)
        {
            /*
             * Intermediate service database is required only if Relative Search is
             * enabled. Please refer config file to configure appropriately.
             */
            if (true == MHSI_CFG_RetrieveIntermediateServDBInfo())
            {
                /* destroy the intermediate service database. */
                (void)MHSI_QC_SVCFLTR_ServiceDBDestroy();
            }

            (void)MHSI_CC_IFToQC_ReleaseFile(f_mhsi_qc_slt_db.file_name);

            MHSI_QC_LOG_INFO1(("%s released.", f_mhsi_qc_slt_db.file_name));

            memset(
                &f_mhsi_qc_slt_db,
                0,
                sizeof(f_mhsi_qc_slt_db));

            if(MHSI_INT_STATUS_OK == MHSI_QC_LockChkVarMutex())
            {
                g_mhsi_qc_service_cache_populated = false;
				g_mhsi_svcfilter_prop.svcfilter_trans_complete = false;

                if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockChkVarMutex())
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockChkVarMutex failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                }
            }

            else
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockChkVarMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_GetServiceProperties
 ******************************************************************************/
 /*!
 *  @brief          Function to extract service properties for the given service
 *                  handle.
 *
 *  @param[in]      service_prop - the service properties
 *
 *  @param[in]      serv_hdl - the service hdl index retrieved from Service
 *                             Lookup Table or the SLT cache.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Service found in the SLT .
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/

MHSI_INT_STATUS MHSI_QC_GetServiceProperties(MHSI_INT_SERVICE_PROPERTIES **service_prop,
                uint32_t serv_hdl)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    int32_t l_index = 0;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetServiceProperties");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if(!(service_prop))
        {
            MHSI_QC_LOG_ERROR(("serv_ref is Null."));
            break;
        }

        if(MHSI_INT_STATUS_OK != MHSI_QC_LockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockChkVarMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        MHSI_QC_LOG_INFO2(("service hdl: %u", serv_hdl));

        if(g_mhsi_qc_service_cache_populated)
        {
            for(l_index = 0; l_index <= (int32_t)g_mhsi_svcfilter_prop.svcfilter_last_valid_index; l_index++)
            {
                if(g_mhsi_qc_slt_cache[l_index].s_handle == serv_hdl)
                {

                    if(g_mhsi_qc_slt_cache[l_index].is_valid)
                    {
                        *service_prop = &(g_mhsi_qc_slt_cache[l_index].service_prop);
                        status = MHSI_INT_STATUS_OK;

                    }
                    else
                    {
                        MHSI_QC_LOG_ERROR(("Service not part of mw lists_han %u s %u t %u n %u",
                                            serv_hdl,
                                            g_mhsi_qc_slt_cache[l_index].service_prop.service_reference.service_id,
                                            g_mhsi_qc_slt_cache[l_index].service_prop.service_reference.ts_id,
                                            g_mhsi_qc_slt_cache[l_index].service_prop.service_reference.network_id
                                            ));
                        status = MHSI_INT_STATUS_NOT_OK;
                    }
                    break;

                }
            }
        }

        if(MHSI_INT_STATUS_OK != MHSI_QC_UnlockChkVarMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockChkVarMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }


    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/*******************************************************************************
 *  Function Name : MHSI_QC_LockServiceDB
 ******************************************************************************/
 /*!
 *  @brief          Function to lock the intermediate service database so that
 *                  updation to service database is avoided until if any query
 *                  operations are undergoing.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Service found in the SLT .
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_LockServiceDB(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_LockServiceDB");
    MHSI_QC_LOG_FN_ENTRY();

    status = MHSI_QC_ChangeSegState(
                        &(f_mhsi_qc_slt_db.segment_state),
                        MHSI_QC_SEG_STATE_EXEC,
                        &(f_mhsi_qc_slt_db.user_count),
                        &(f_mhsi_qc_slt_db.awaiting_release));
    if (MHSI_INT_STATUS_OK != status)
    {
        MHSI_QC_LOG_ERROR(("Change State Failed on ServiceDB status: %d",
                            status));
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_UnlockServiceDB
 ******************************************************************************/
 /*!
 *  @brief          Function to unlock the intermediate service database so that
 *                  pending updation to service database is allowed.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Service found in the SLT .
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_UnlockServiceDB(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UnlockServiceDB");
    MHSI_QC_LOG_FN_ENTRY();

    status = MHSI_QC_ChangeSegState(
                        &(f_mhsi_qc_slt_db.segment_state),
                        MHSI_QC_SEG_STATE_IDLE,
                        &(f_mhsi_qc_slt_db.user_count),
                        &(f_mhsi_qc_slt_db.awaiting_release));

    if (MHSI_INT_STATUS_OK == status)
    {
        if (f_mhsi_qc_slt_db.segment_state == MHSI_QC_SEG_STATE_RELEASE)
        {
            status = MHSI_QC_Finalise_SLT();
            MHSI_QC_LOG_ERROR(("Finalise Failed on ServiceDB status: %d",
                                status));
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

