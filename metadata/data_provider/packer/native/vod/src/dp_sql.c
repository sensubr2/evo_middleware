/*******************************************************************************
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
 *  Project Name         : Global Search
 *  Task/Module Name     : Global Search
 *  File Name            : dp_sql.c
 *  Author               : Sunil Kumar R
 *  Originated           : 23-06-2014
 *
 *  Description          : Data provider header file for global search module.
 *
 *******************************************************************************/
/* Std includes */
#include "type.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "ucos.h"
#include "apitype.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "gsa_types.h"
#include "gsa_api.h"
#include "service_common.h"
#include "gsa.h"

/* Nvram*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "appevent.h"
#include "xtvsim.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "globalsearch.h"
#include "gssearch.h"
#include "gsautocomplete.h"
#include "gshistory.h"
#include "gsinternal.h"
#include "applog.h"
#include "apirtc.h"
#include "storage.h"
#include "content_util.h"
#include "gs_common.h"
#include "cmc_util.h"
//SQLITE
#include "sqlite3.h"

//INTERNAL
#include "dpglobalsearch.h"
#include "dp_vod_db.h"
#include "dp_sql.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_GLOBALSEARCH_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/********** External global Variable Declarations *************/
extern SYSTEMUTIL_CTX_Context   g_dp_sysutil_context;

/********** STATIC Function Declarations *************/
static STATUS CopyOnDemandSearchResultItem(_in_ sqlite3_stmt *pStmt,
                                           _out_ SEARCH_RESULT_ELEM *result_array,
                                           _in_ ISO639 iso_lang);

static STATUS CopyGroupContentSearchResultItem(_in_ sqlite3_stmt *pStmt,
                                               _out_ SEARCH_RESULT_ELEM *result_array,
                                               _in_ ISO639 iso_lang);

static GS_STATUS UpdateResultElement(sqlite3_stmt *pStmt,
                                           SEARCH_RESULT_ELEM *result_item,
                                           ISO639 iso_lang);

static int32_t BindContentInstanceIDToStatement(_in_ sqlite3_stmt *stmt,
                                                        _in_out_ USHORT *column_index ,
                                                        _in_ GLOBAL_SEARCH_FILTER *gs_filter);

/********************** EXTERNAL FUNCTIONS Definition *******************/

GS_STATUS DPSQL_ExecuteStatement(_in_ GLOBAL_SEARCH_FILTER *gs_filter,
                                 _in_ DP_STMT_TYPE stmt_type,
                                 _in_ sqlite3_stmt *dbe_count_stmt,
                                 _out_ USHORT *result_count)
{
    int32_t sqlite_status =  SQLITE_ERROR;
    USHORT column_index = 0,entitle_index =0 ,is_entitle_enable =0;
    GS_STATUS status = GS_STATUS_NOT_OK;
    UBYTE content_group_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    sqlite3 *dbe_db_handle = NULL;

    if ((gs_filter == NULL) || (dbe_count_stmt == NULL) || (result_count == NULL))
    {
        EPGE_ERROR_DBG(("DPSQL_ExecuteStatement: GS_STATUS_INVALID_PARAM"));
        return GS_STATUS_INVALID_PARAM;
    }

    status = DPVODDB_GetDBHandle(&dbe_db_handle);

    if (OK == status)
    {
        if (stmt_type == DP_STMT_TYPE_COUNT_PER_GROUP)
        {
            APPBASE_GetContentIDFromCU(gs_filter->content_group_id, content_group_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(dbe_count_stmt, ++column_index, (char *)content_group_id, -1, SQLITE_TRANSIENT)))
            {
                 EPGE_ERROR_DBG(("DPSQL_ExecuteStatement: sqlite3_bind_int( classif_id: %d) failed with 0x%08X [%s]",
                     gs_filter->content_group_id, sqlite_status,
                     sqlite3_errmsg(dbe_db_handle)));
            }
        }
        else if (stmt_type == DP_STMT_TYPE_COUNT_PER_CLASSIF_NODE)
        {
            if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(dbe_count_stmt, ++column_index, gs_filter->classif_id)))
            {
                 EPGE_ERROR_DBG(("DPSQL_ExecuteStatement: sqlite3_bind_int( classif_id: %d) failed with 0x%08X [%s]",
                     gs_filter->classif_id, sqlite_status,
                     sqlite3_errmsg(dbe_db_handle)));
            }
        }
        else if(stmt_type == DP_STMT_TYPE_COUNT_CONTENT_PER_CONTENT_INST_ID)
        {
            /* Column index will be updated in the static function while binding the cintent instance id */
            sqlite_status = BindContentInstanceIDToStatement(dbe_count_stmt, &column_index, gs_filter);
        }

       /* retrieving the index of isEntitle in the prepared statement */
        entitle_index = sqlite3_bind_parameter_index(dbe_count_stmt, ":isReqd");
        if(0 != entitle_index)
        {
            /* is_entitled is  present  check for Entitle Mask*/
            if ((FILTER_MASK(gs_filter->filter_mask_hi, gs_filter->filter_mask_lo) & FILTER_MASK_ENTITLEMENT) ==
                FILTER_MASK_ENTITLEMENT)
            {
                is_entitle_enable = 1;
            }
            if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(dbe_count_stmt,++column_index, is_entitle_enable)))
            {
                EPGE_ERROR_DBG(("DPSQL_BindResultGSFilterData: sqlite3_bind_int( isReqd: %d) failed with 0x%08X [%s]",
                is_entitle_enable, sqlite_status,
                sqlite3_errmsg(dbe_db_handle)));
            }
        }

        if (SQLITE_OK == sqlite_status)
        {
            status = GS_STATUS_OK;
            EPGE_DBG(("DPSQL_ExecuteStatement: Binding data success !!!"));
            if(SQLITE_ROW == (sqlite_status = sqlite3_step(dbe_count_stmt)))
            {
                *result_count = sqlite3_column_int(dbe_count_stmt, 0);
            }
            if (SQLITE_OK != (sqlite_status = sqlite3_reset(dbe_count_stmt)))
            {
                status = GS_STATUS_NOT_OK;
                EPGE_DBG(("DPSQL_ExecuteStatement: sqlite3_reset Failed for stmt_handle: 0x%08X for", dbe_count_stmt));
            }
            if (SQLITE_OK != (sqlite_status = sqlite3_clear_bindings(dbe_count_stmt)))
            {
                status = GS_STATUS_NOT_OK;
                EPGE_DBG(("DPSQL_ExecuteStatement: sqlite3_clear_bindings Failed for stmt_handle: 0x%08X for", dbe_count_stmt));
            }
        }
        else
        {
            status = GS_STATUS_NOT_OK;
        }
    }

    EPGE_DBG(("DPSQL_ExecuteStatement:status[%d]", status));
    return status;
}

GS_STATUS DPSQL_BindResultGSFilterData(_in_ GLOBAL_SEARCH_FILTER *gs_filter,
                                       _in_ DP_STMT_TYPE stmt_type,
                                       _in_ sqlite3_stmt *dbe_result_stmt,
                                       _in_ DP_RETRIEVAL_BIND_INFO *bind_info)
{
    int32_t sqlite_status = SQLITE_ERROR;
    GS_STATUS status = GS_STATUS_OK;
    /*Table filed starts with value 1 */
    USHORT column_index = 0, entitle_index =0 ,is_entitle_enable =0;
    UBYTE content_group_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    sqlite3 *dbe_db_handle = NULL;

    status = DPVODDB_GetDBHandle(&dbe_db_handle);

    if (SQLITE_OK != (sqlite_status = sqlite3_reset(dbe_result_stmt)))
    {
        EPGE_DBG(("DPSQL_BindResultGSFilterData: sqlite3_reset Failed for stmt_handle: 0x%08X for", dbe_result_stmt));
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_clear_bindings(dbe_result_stmt)))
    {
        EPGE_DBG(("DPSQL_BindResultGSFilterData: sqlite3_clear_bindings Failed for stmt_handle: 0x%08X for", dbe_result_stmt));
    }

    if (GS_STATUS_OK == status)
    {
        if (stmt_type == DP_STMT_TYPE_GROUP_CONTENT_LIST_RETRIEVE)
        {
            APPBASE_GetContentIDFromCU(gs_filter->content_group_id, content_group_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(dbe_result_stmt, ++column_index, (char *)content_group_id, -1, SQLITE_TRANSIENT)))
            {
                 EPGE_ERROR_DBG(("DPSQL_BindResultGSFilterData: sqlite3_bind_int( classif_id: %d) failed with 0x%08X [%s]",
                     gs_filter->classif_id, sqlite_status,
                     sqlite3_errmsg(dbe_db_handle)));
            }
        }
        else if (stmt_type == DP_STMT_TYPE_CONTENT_LIST_RETRIEVE)
        {
            if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(dbe_result_stmt, ++column_index, gs_filter->classif_id)))
            {
                 EPGE_ERROR_DBG(("DPSQL_BindResultGSFilterData: sqlite3_bind_int( classif_id: %d) failed with 0x%08X [%s]",
                     gs_filter->classif_id, sqlite_status,
                     sqlite3_errmsg(dbe_db_handle)));
            }
        }
        else if(stmt_type == DP_STMT_TYPE_CONTENT_PER_CONTENT_INST_ID_RETRIEVE)
        {
            /* Column index will be updated in the static function while binding the cintent instance id */
            sqlite_status = BindContentInstanceIDToStatement(dbe_result_stmt, &column_index, gs_filter);
        }

        if (SQLITE_OK == sqlite_status)
        {
           /* retrieving the index of isEntitle in the prepared statement */
            entitle_index = sqlite3_bind_parameter_index(dbe_result_stmt, ":isReqd");
            if(entitle_index != 0)
            {
               /* is_entitled is  present  check for Entitle Mask*/
                if ((FILTER_MASK(gs_filter->filter_mask_hi, gs_filter->filter_mask_lo) & FILTER_MASK_ENTITLEMENT) ==
                     FILTER_MASK_ENTITLEMENT)
               {
                   is_entitle_enable = 1;
               }
            }
            if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(dbe_result_stmt, ++column_index, bind_info->row_id)))
            {
                EPGE_ERROR_DBG(("DPSQL_BindResultGSFilterData: sqlite3_bind_int( Row Id: %d) failed with 0x%08X [%s]",
                    bind_info->row_id, sqlite_status,
                        sqlite3_errmsg(dbe_db_handle)));

                status = GS_STATUS_NOT_OK;
            }
            else if((0 != entitle_index) &&
                    (SQLITE_OK != (sqlite_status = sqlite3_bind_int(dbe_result_stmt,++column_index, is_entitle_enable))))
            {
                 EPGE_ERROR_DBG(("DPSQL_BindResultGSFilterData: sqlite3_bind_int( isReqd: %d) failed with 0x%08X [%s]",
                     is_entitle_enable, sqlite_status,
                         sqlite3_errmsg(dbe_db_handle)));
                 status = GS_STATUS_NOT_OK;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(dbe_result_stmt, ++column_index, bind_info->limit)))
            {
                EPGE_ERROR_DBG(("DPSQL_BindResultGSFilterData: sqlite3_bind_int( Limit: %d) failed with 0x%08X [%s]",
                    bind_info->offset, sqlite_status,
                        sqlite3_errmsg(dbe_db_handle)));

                status = GS_STATUS_NOT_OK;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(dbe_result_stmt, ++column_index, bind_info->offset)))
            {
                EPGE_ERROR_DBG(("DPSQL_BindResultGSFilterData: sqlite3_bind_int( Offset: %d) failed with 0x%08X [%s]",
                    bind_info->limit, sqlite_status,
                        sqlite3_errmsg(dbe_db_handle)));

                status = GS_STATUS_NOT_OK;
            }
        }
        else
        {
            status = GS_STATUS_NOT_OK;
        }
    }

    EPGE_DBG(("DPSQL_BindResultGSFilterData: EXIT status[%d]",status));
    return status;
}

GS_STATUS DPSQL_StepResultGSFilterData(_in_out_ GLOBAL_SEARCH_SESSION_INFO *search_session_info,
                                       _in_ sqlite3_stmt *dbe_result_stmt,
                                       _in_out_ ULONG *limit,
                                       _in_ BOOLEAN is_multi_req)
{
    int32_t sqlite_status = SQLITE_ERROR;
    SEARCH_RESULT_ELEM *result_elem = NULL ;
    SYSTEMUTIL_DLIST_ListNode_t new_node = NULL;
    GS_STATUS status = GS_STATUS_NOT_OK;
    SYSTEM_STATUS system_status = SYSTEM_STATUS_NOT_OK;
    ULONG ret_count = 0;
    SYSTEMUTIL_DLIST_List_t dlist = search_session_info->retrieval_info.result_list;
    ULONG last_retrieved_rowid = 0;

    EPGE_DBG(("DPSQL_StepResultGSFilterData: page_size[%d]",search_session_info->retrieval_info.size));

    while(SQLITE_ROW == (sqlite_status = sqlite3_step(dbe_result_stmt)))
    {
        /*CHECK DEALLOCATION OF THIS MEMORY */
        result_elem = (SEARCH_RESULT_ELEM *)g_dp_sysutil_context->allocFn(sizeof(SEARCH_RESULT_ELEM));

        if (result_elem != NULL)
        {
            (*limit)--;
            last_retrieved_rowid = sqlite3_column_int(dbe_result_stmt, CONTENT_COLUMN_INDEX_ROW_ID);
            EPGE_DBG(("DPSQL_StepResultGSFilterData: Index[%d] last_end_index_rowid[%d]",
                ret_count, last_retrieved_rowid));

            status = UpdateResultElement(dbe_result_stmt, result_elem, search_session_info->filter.search_language);

            system_status = SYSTEMUTIL_DLIST_NodeCreate(&new_node, g_dp_sysutil_context, (void *) result_elem);
            if (SYSTEMUTIL_STATUS_OK == system_status)
            {
                EPGE_DBG(("DPSQL_StepResultGSFilterData: Node creation Success...."));
                system_status = SYSTEMUTIL_DLIST_Append(dlist, new_node);
                EPGE_DBG(("DPSQL_StepResultGSFilterData: Append node system_status[%x]",system_status));
                ret_count++;
            }
            else
            {
                status = GS_STATUS_NOT_OK;
                EPGE_DBG(("DPSQL_StepResultGSFilterData: Node creation failed...."));
            }
        }

        /*Resetting the value to NULL */
        result_elem = NULL;
        new_node = NULL;
    }

    EPGE_DBG(("DPSQL_StepResultGSFilterData: sqlite_status[%d]",sqlite_status));

    if (sqlite_status == SQLITE_DONE)
    {
        EPGE_DBG(("DPSQL_StepResultGSFilterData: status[SQLITE_DONE]"));
        if (is_multi_req)
        {
            search_session_info->retrieval_info.retrieved_count += ret_count;
        }
        else
        {
            search_session_info->retrieval_info.retrieved_count = ret_count;
        }

        /* While retrieving the page, if the results are not found then no need to update the last end index,
            otherwise last end index will be resetted to zero */
        if (ret_count > 0)
        {
            search_session_info->retrieval_info.last_retrieved_end_index_rowid = last_retrieved_rowid;
            EPGE_DBG(("DPSQL_StepResultGSFilterData: last_end_index_rowid[%d]",
                search_session_info->retrieval_info.last_retrieved_end_index_rowid));
        }

        if (SQLITE_OK != (sqlite_status = sqlite3_reset(dbe_result_stmt)))
        {
            status = GS_STATUS_NOT_OK;
            EPGE_DBG(("DPSQL_StepResultGSFilterData: sqlite3_reset Failed for stmt_handle: 0x%08X for", dbe_result_stmt));
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_clear_bindings(dbe_result_stmt)))
        {
            status = GS_STATUS_NOT_OK;
            EPGE_DBG(("DPSQL_StepResultGSFilterData: sqlite3_clear_bindings Failed for stmt_handle: 0x%08X for", dbe_result_stmt));
        }

    }
    EPGE_DBG(("DPSQL_StepResultGSFilterData: EXIT status[%d]",status));

    return status;
}

/******************************STATIC FUNCTION IMPLEMENTATIONS********************************/
static GS_STATUS UpdateResultElement(sqlite3_stmt *pStmt,
                                           SEARCH_RESULT_ELEM *result_item,
                                           ISO639 iso_lang)
{
    STATUS status = NOT_OK;
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    char * source_type = NULL;

    /************CHECK THE COL NUM OF THE RESULT TABLE***************/
    source_type = (char *)sqlite3_column_text(pStmt, CONTENT_COLUMN_INDEX_RESULT_SRC_TYPE);

    EPGE_DBG(("UpdateResultElement: source_type[%s]",source_type));

    if (source_type != NULL)
    {
        if (!strncmp(GROUP_ASSET, source_type, strlen(GROUP_ASSET)))
        {
            result_item->result_source_type = CONTENT_SOURCE_TYPE_GROUP_ASSET;
            result_item->is_collapsed = FALSE;
            status = CopyGroupContentSearchResultItem(pStmt, result_item, iso_lang);
        }
        else if (!strncmp(INDIVIDUAL_ASSET,source_type, strlen(INDIVIDUAL_ASSET)))
        {
            result_item->result_source_type = CONTENT_SOURCE_TYPE_VOD_ASSET;
            result_item->is_collapsed = FALSE;
            status = CopyOnDemandSearchResultItem(pStmt, result_item, iso_lang);
        }

        if (OK == status)
        {
            gs_status = GS_STATUS_OK;
        }
    }
    EPGE_DBG(("UpdateResultElement: gs_status[%d]",gs_status));
    return gs_status;
}

static STATUS CopyOnDemandSearchResultItem(_in_ sqlite3_stmt *pStmt,
                                           _out_ SEARCH_RESULT_ELEM *result_array,
                                           _in_ ISO639 iso_lang)
{
    STATUS status = OK;
    CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_VOD;
    CU_CONTENT_SOURCE content_source = CU_CONTENT_SOURCE_CMDC;
    CU_CONTENT_REFERENCE content_ref = {0};
    UBYTE parent_identifier[EPGE_MAX_LOCATOR_URI_LENGTH] = {0};

    content_ref.content_id = (unsigned char *)sqlite3_column_text(pStmt, CONTENT_COLUMN_INDEX_CONTENT_ID);
    content_ref.content_instance_id = (unsigned char *)sqlite3_column_text(pStmt, CONTENT_COLUMN_INDEX_CONTENT_INSTANCE_ID);

    status = CU_CreateContentIdentifier(content_source,
                    content_type, &content_ref, result_array->locator.content_identifier,
                    EPGE_MAX_LOCATOR_URI_LENGTH);
    EPGE_DBG(("CopyOnDemandSearchResultItem: CU_CreateContentIdentifier: Content_id[%s] "\
        "Instance_id[%s] status[%d]",content_ref.content_id, content_ref.content_instance_id, status));

    /* get locator using content_identifier */
    status = APPBASE_GetLocatorFromCU((UBYTE*)result_array->locator.content_identifier,&(result_array->locator));
    EPGE_DBG(("CopyOnDemandSearchResultItem: APPBASE_GetLocatorFromCU result->locator.content_identifier: [%s] programme_id[%d]",
        result_array->locator.content_identifier, result_array->locator.loc.ip_evt_loc.programme_id));

    content_ref.content_id = (unsigned char *)sqlite3_column_text(pStmt, CONTENT_COLUMN_INDEX_PARENT_ID);
    content_ref.content_instance_id = content_ref.content_id;

    if (content_ref.content_id != NULL)
    {
        if (OK == CU_CreateContentIdentifier(content_source,
                        CU_CONTENT_TYPE_GROUP, &content_ref, parent_identifier,
                        EPGE_MAX_LOCATOR_URI_LENGTH))
        {
            EPGE_DBG(("CopyOnDemandSearchResultItem: CU_CreateContentIdentifier: parent Content_id[%s] "\
                "parent Instance_id[%s] parent_identifier: [%s] status[%d]",
                content_ref.content_id, content_ref.content_instance_id, parent_identifier, status));

            /* get locator using content_identifier */
            APPBASE_GetLocatorFromCU((UBYTE*)parent_identifier, &(result_array->result_elem.on_demand_result_info.parent_locator));
        }
    }

    status |= ENGAPICmcUtilCreateSystemString(
                    (UBYTE *)sqlite3_column_text(pStmt, CONTENT_COLUMN_INDEX_TITLE), iso_lang.lang,
                    sqlite3_column_bytes(pStmt, CONTENT_COLUMN_INDEX_TITLE),
                    &(result_array->result_elem.on_demand_result_info.title));
    EPGE_DBG(("CopyOnDemandSearchResultItem: [TITLE] ENGAPICmcUtilCreateSystemString: status[%d]",status));

    ENGAPICmcUtilCreateSystemString(
                    (UBYTE *)sqlite3_column_text(pStmt, CONTENT_COLUMN_INDEX_IMAGE_URL), iso_lang.lang,
                    sqlite3_column_bytes(pStmt, CONTENT_COLUMN_INDEX_IMAGE_URL),
                    &(result_array->result_elem.on_demand_result_info.thumbnail_url));
    EPGE_DBG(("CopyOnDemandSearchResultItem: [URL] ENGAPICmcUtilCreateSystemString: status[%d]",status));

    ENGAPICmcUtilCreateSystemString(
                    (UBYTE *)sqlite3_column_text(pStmt, CONTENT_COLUMN_INDEX_CURRENCY), iso_lang.lang,
                    sqlite3_column_bytes(pStmt, CONTENT_COLUMN_INDEX_CURRENCY),
                    &(result_array->result_elem.on_demand_result_info.currency_symbol));
    EPGE_DBG(("CopyOnDemandSearchResultItem: [CUR_SYM] ENGAPICmcUtilCreateSystemString: status[%d]",status));

    result_array->result_elem.on_demand_result_info.duration = (ULONG)
                    sqlite3_column_int(pStmt, CONTENT_COLUMN_INDEX_DURATION);

    result_array->result_elem.on_demand_result_info.price =
                sqlite3_column_int(pStmt, CONTENT_COLUMN_INDEX_PRICE);

   result_array->result_elem.on_demand_result_info.parental_rating = (UBYTE)
                sqlite3_column_int(pStmt, CONTENT_COLUMN_INDEX_PARENTAL_RATING);

    EPGE_DBG(("On Demand Result-------->"));

    EPGE_DBG(("Title: [%x]", result_array->result_elem.on_demand_result_info.title));
    EPGE_DBG(("Parental Rating: [%u]", result_array->result_elem.on_demand_result_info.parental_rating));
    EPGE_DBG(("Thumbnail URL: [%x]", result_array->result_elem.on_demand_result_info.thumbnail_url));
    EPGE_DBG(("duration: [%d]", result_array->result_elem.on_demand_result_info.duration));
    EPGE_DBG(("price: [%ld]", result_array->result_elem.on_demand_result_info.price));
    EPGE_DBG(("parental_rating: [%d]", result_array->result_elem.on_demand_result_info.parental_rating));

    EPGE_DBG(("CopyOnDemandSearchResultItem: status[%d]",status));

    return status;
}

static STATUS CopyGroupContentSearchResultItem(_in_ sqlite3_stmt *pStmt,
                                               _out_ SEARCH_RESULT_ELEM *result_array,
                                               _in_ ISO639 iso_lang)
{
    STATUS status = OK;
    CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_GROUP;
    CU_CONTENT_SOURCE content_source = CU_CONTENT_SOURCE_CMDC;
    CU_CONTENT_REFERENCE content_ref = {0};
    char *group_type = NULL;

    content_ref.content_id = (unsigned char *)sqlite3_column_text(pStmt, CONTENT_COLUMN_INDEX_CONTENT_ID);
    content_ref.content_instance_id = (unsigned char *)sqlite3_column_text(pStmt, CONTENT_COLUMN_INDEX_CONTENT_INSTANCE_ID);

    status = CU_CreateContentIdentifier(content_source,
                    content_type, &content_ref, result_array->locator.content_identifier,
                    EPGE_MAX_LOCATOR_URI_LENGTH);
    EPGE_DBG(("CopyGroupContentSearchResultItem: CU_CreateContentIdentifier:"\
                "Content_id[%s] Instance_id[%s] status[%d]",
                content_ref.content_id, content_ref.content_instance_id, status));

    /* get locator using content_identifier */
    status = APPBASE_GetLocatorFromCU((UBYTE*)result_array->locator.content_identifier,&(result_array->locator));
    EPGE_DBG(("CopySearchResultElement: result->locator.content_identifier: [%s] programme_id[%d]",
        result_array->locator.content_identifier, result_array->locator.loc.ip_evt_loc.programme_id));

    status |= ENGAPICmcUtilCreateSystemString(
                    (UBYTE *)sqlite3_column_text(pStmt, CONTENT_COLUMN_INDEX_TITLE), iso_lang.lang,
                    sqlite3_column_bytes(pStmt, CONTENT_COLUMN_INDEX_TITLE),
                    &(result_array->result_elem.group_content_result_info.title));
    EPGE_DBG(("CopyGroupContentSearchResultItem: [TITLE] ENGAPICmcUtilCreateSystemString: status[%d]",status));

    ENGAPICmcUtilCreateSystemString(
                    (UBYTE *)sqlite3_column_text(pStmt, CONTENT_COLUMN_INDEX_IMAGE_URL), iso_lang.lang,
                    sqlite3_column_bytes(pStmt, CONTENT_COLUMN_INDEX_IMAGE_URL),
                    &(result_array->result_elem.group_content_result_info.thumbnail_url));
    EPGE_DBG(("CopyGroupContentSearchResultItem: [URL] ENGAPICmcUtilCreateSystemString: status[%d]",status));

    ENGAPICmcUtilCreateSystemString(
                    (UBYTE *)sqlite3_column_text(pStmt, CONTENT_COLUMN_INDEX_CURRENCY), iso_lang.lang,
                    sqlite3_column_bytes(pStmt, CONTENT_COLUMN_INDEX_CURRENCY),
                    &(result_array->result_elem.group_content_result_info.currency_symbol));
    EPGE_DBG(("CopyGroupContentSearchResultItem: [CUR_SYM] ENGAPICmcUtilCreateSystemString: status[%d]",status));

    group_type = (char *)sqlite3_column_text(pStmt, CONTENT_COLUMN_INDEX_GROUP_TYPE);
    EPGE_DBG(("CopyGroupContentSearchResultItem: group_type[%s]",group_type));

    result_array->result_elem.group_content_result_info.price =
                (ULONG) sqlite3_column_int(pStmt, CONTENT_COLUMN_INDEX_PRICE);

    result_array->result_elem.group_content_result_info.parental_rating = (UBYTE)
                 sqlite3_column_int(pStmt, CONTENT_COLUMN_INDEX_PARENTAL_RATING);

    if (group_type != NULL)
    {
        if (DPUtil_IsSameStringIgnoringCase(GROUP_TYPE_SHOW, group_type))
        {
            result_array->result_elem.group_content_result_info.group_type = GSA_GROUP_TYPE_SHOW;
        }
        else if (DPUtil_IsSameStringIgnoringCase(GROUP_TYPE_SERIES, group_type))
        {
            result_array->result_elem.group_content_result_info.group_type = GSA_GROUP_TYPE_SERIES;
        }
        else if (DPUtil_IsSameStringIgnoringCase(GROUP_TYPE_PRESENTATION, group_type))
        {
            result_array->result_elem.group_content_result_info.group_type = GSA_GROUP_TYPE_PRESENTATION;
        }
    }

    EPGE_DBG(("GROUP CONTENT RESULTS-------->"));
    EPGE_DBG(("Title: [%x]", result_array->result_elem.group_content_result_info.title));
    EPGE_DBG(("Parental Rating: [%u]", result_array->result_elem.group_content_result_info.parental_rating));
    EPGE_DBG(("Group Type: [%d]", result_array->result_elem.group_content_result_info.group_type));
    EPGE_DBG(("Thumbnail URL: [%x]", result_array->result_elem.group_content_result_info.thumbnail_url));
    EPGE_DBG(("price: [%ld]", result_array->result_elem.group_content_result_info.price));
    EPGE_DBG(("parental_rating: [%d]", result_array->result_elem.group_content_result_info.parental_rating));

    EPGE_DBG(("CopyGroupContentSearchResultItem: status[%d]",status));
    return status;
}

static int32_t BindContentInstanceIDToStatement(_in_ sqlite3_stmt *stmt, _in_out_ USHORT *column_index ,
                                                                        _in_ GLOBAL_SEARCH_FILTER *gs_filter)
{
    int32_t sqlite_status = SQLITE_ERROR;
    STATUS status = OK;
    USHORT count = 0;
    UBYTE content_inst_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    sqlite3 *dbe_db_handle = NULL;

    EPGE_DBG(("BindContentInstanceIDToStatement: no_of_loc: %d ", gs_filter->no_of_loc));

    /* NOTE :: Not having any condition check for no of locator because this is done at entry level in data provider */

    /* Bind all valid locators to the statement */
    for(count = 0; count < gs_filter->no_of_loc; count++)
    {
        memset(content_inst_id, 0x00, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        status = APPBASE_GetContentInstanceIDFromCU(gs_filter->locator[count].content_identifier, content_inst_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        EPGE_DBG(("BindContentInstanceIDToStatement: content instance id: %s status: %d ", content_inst_id, status));

        if ((OK != status) ||
            (SQLITE_OK != (sqlite_status = sqlite3_bind_text(stmt, ++(*column_index), (char *)content_inst_id, -1, SQLITE_TRANSIENT))))
        {
             EPGE_ERROR_DBG(("BindContentInstanceIDToStatement: cont_inst_id status: %d and sqlite3_bind_text( content_inst_id: %s) status is 0x%08X [%s] ",
                 status, content_inst_id, sqlite_status,
                 sqlite3_errmsg(dbe_db_handle)));
            break;
        }

    }

    /* Binding rest of the content instance id with null value as Application didnt set the filter.
    So knowingly we are not resetting the classiftype_idx to 0*/
    for(count;count < MAX_CONTENT_INST_ID_SUPPORTED; count++)
    {
        if (SQLITE_OK != (sqlite_status = sqlite3_bind_null(stmt, ++(*column_index))))
        {
             EPGE_ERROR_DBG(("BindContentInstanceIDToStatement: sqlite3_bind_null failed with 0x%08X [%s]",
                     sqlite_status, sqlite3_errmsg(dbe_db_handle)));

            break;
        }
    }

    EPGE_DBG(("BindContentInstanceIDToStatement: sqlite_status [0x%x]",sqlite_status));

    return sqlite_status;
}

