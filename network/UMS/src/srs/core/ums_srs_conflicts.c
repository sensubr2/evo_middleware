/*
 * Copyright (c) NDS Limited 2013
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#include <stdint.h>
#include <string.h>

#include "ums_diag.h"
#include "ums_ixml.h"
#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_mem.h"
#include "ums_conv.h"
#include "ums_srs_thread.h"
#include "ustring.h"
#include "ums_av.h"
#include "ums_srs_upnp_err.h"
#include "ums_srs_priv.h"
#include "ums_srs_ssm.h"
#include "ums_bm.h"
#include "ums_srs_state.h"
#include "ums_srs_lcc.h"
#include "ums_srs_conflicts.h"



/*****************
 * Local defines *
 *****************/

/** Maximum length of RT id element in [X_NDS_]GetRecordTaskConflicts response
 *  -> 3 byte text prefix "RT:" + hexadecimal RT id + 1 space for comma + 1 space
 *  for the NULL terminator */
#define GET_RT_CNF_MAX_RT_ID_LEN (3u + (uint32_t)(STR_FORMATTED_HEXUINT_STORAGE) + 2u)

/** Defines conflict actions */
enum ums_cnf_action
{
    UMS_CNF_ACTION_UNDEF,
    UMS_CNF_ACTION_GET_RT_CONFLICTS,
    UMS_CNF_ACTION_XNDS_GET_RT_CONFLICTS,
    UMS_CNF_ACTION_XNDS_GET_SESSION_HDL,
    UMS_CNF_ACTION_XNDS_TEST_RESOLUTION,
    UMS_CNF_ACTION_XNDS_COMMIT_RESOLUTION,
    UMS_CNF_ACTION_XNDS_IGNORE_CONFLICT,
    UMS_CNF_ACTION_LASTVALUE
};

/** Structure containing result of [X_NDS_]GetRecordTaskConflicts action */
struct ums_get_rt_cnf_result
{
    int32_t upnp_error_code;
    uint32_t num_bookings;
    uint32_t *bookings_list;
    const void *ums_priv;
};

/* Structure containing result of X_NDS_GetBookingConflictSessionHandle */
struct ums_get_session_hdl
{
    int32_t upnp_error_code;
    uint32_t session_hdl;
    const void *ums_priv;
};

/* Structure containing result of X_NDS_TestConflictResolution or
 * X_NDS_CommitConflictResolution */
struct ums_cnf_resolution
{
    SYSTEM_STATUS op_status;
    int32_t upnp_error_code;
    const void *ums_priv;
};

/* Structure containing result of X_NDS_IgnoreConflict */
struct ums_ignore_cnf
{
    int32_t upnp_error_code;
    const void *ums_priv;
};

/** Private data (ums_priv) sent in callback to client and provided by client when calling
 *  back into UMS. Stores the context of the original request.
 */
struct ums_cnf_priv
{
    /* common between all actions */
    enum ums_cnf_action cnf_action;
    struct ums_srsssm_action *handle;
    SYSTEMUTIL_XML_Node_t response;
    const UMS_String ns;

    /* only used for get rt conflicts */
    uint32_t update_id;

    /* only used for test & commit resolution */
    uint32_t *rec_tasks_arr;
    SYSTEMUTIL_XML_Node_t response_node;
    uint32_t cnf_session_hdl;
};

/** Structure mapping query type to query name. */
struct ums_cnf_query_type_name
{
    enum UMS_BM_CNF_QUERY_TYPE query_type;
    const UMS_String           query_name;
};


/*******************/
/* Local functions */
/*******************/


/** Parses a RecordTask object ID to produce a booking ID.
 *
 * @param[in] object_id - RecordTask object ID.
 *
 * @param[out] id - equivalent booking id.
 *
 * @return UPnP error code.
 */
static int32_t extract_id_from_rt_obj_id(const UMS_String object_id,
                                         uint32_t *id)
{
    int32_t upnp_err_code = SRS_E_ARG_VALUE_INVALID;
    int num_read = 0;
    char trailing_char;

    UMS_DECLARE_FN();

    num_read = sscanf((const char *)object_id, "RT:%08x%c", id, &trailing_char);

    if (num_read == 1)
    {
        upnp_err_code =  SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    }
    else
    {
        UMS_LOG_WARN(("Failed to parse RecordTask ID %s", object_id));
    }

    return upnp_err_code;
}

/** Parses a RecordSchedule object ID to produce a signup/booking ID.
 *
 * @param[in] object_id - RecordSchedule object ID.
 *
 * @param[out] id - equivalent signup/booking id.
 *
 * @param[out] is_signup - true if signup, false if booking.
 *
 * @return UPnP error code.
 */
static int32_t extract_id_from_rs_obj_id(const UMS_String object_id,
                                         uint32_t *id,
                                         bool *is_signup)
{
    int32_t upnp_err_code = SRS_E_ARG_VALUE_INVALID;
    int num_read = 0;
    char trailing_char;

    UMS_DECLARE_FN();

    num_read = sscanf((const char *)object_id, "RSS:%08x%c", id, &trailing_char);

    if (num_read == 1)
    {
        *is_signup = true;
        upnp_err_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    }
    else
    {
        num_read = sscanf((const char *)object_id, "RSE:%08x%c", id, &trailing_char);

        if (num_read == 1)
        {
            *is_signup = false;
            upnp_err_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
    }

    if (upnp_err_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        UMS_LOG_WARN(("Failed to parse RecordSchedule ID %s", object_id));
    }

    return upnp_err_code;
}

/** Returns conflict query type for given \p qry_name.
 *
 * @param[in] qry_name - query name string.
 *
 * @param[out] qry_type - conflict query type for \p qry_name.
 *
 * @retval #UMS_STATUS_OK - Found query type.
 * @retval #UMS_STATUS_FAILED - Failed to find query type.
 */
static SYSTEM_STATUS getQueryType(const DOMString qry_name,
                                  enum UMS_BM_CNF_QUERY_TYPE *qry_type)
{
    /* Table containing mappings for conflict query type and query name. */
    static const struct ums_cnf_query_type_name qry_type_table[] =
    {
        {
            UMS_BM_CNF_QUERY_TUNER_BOOKING_CONFLICTING,
            U("TUNER_BOOKING_CONFLICTING")
        },
        {
            UMS_BM_CNF_QUERY_TUNER_BOOKING_RESOLUTION,
            U("TUNER_BOOKING_RESOLUTION")
        }
    };
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    uint32_t idx = 0u;

    for (idx = 0u; idx < ARRAY_SIZE(qry_type_table); idx++)
    {
        if (ustrcmp(qry_type_table[idx].query_name, qry_name) == 0)
        {
            *qry_type = qry_type_table[idx].query_type;
            status = UMS_STATUS_OK;
            break;
        }
    }

    return status;
}

/** Parses [X_NDS_]GetRecordTaskConflicts request and passes details to UMS
 *  client via UMS_BM_GetConflicts callback.
 *
 *  @param[in] handle - SRS SSM wrapper handle.
 *  @param[in] request - request XML node.
 *  @param[in] response - response XML node.
 *  @param[in] is_xnds - true if X_NDS_GetRecordTaskConflicts.
 *                       false if GetRecordTaskConflicts.
 */
static void getRTConflicts(struct ums_srsssm_action *handle,
                           SYSTEMUTIL_XML_Node_t request,
                           SYSTEMUTIL_XML_Node_t response,
                           bool is_xnds)
{
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    const char *action_name;
    enum UMS_BM_CNF_QUERY_TYPE cnf_query_type = UMS_BM_CNF_QUERY_UNDEF;
    enum ums_cnf_action cnf_action;
    const UMS_String ns;
    uint32_t version;

    UMS_DECLARE_FN();

    if (is_xnds == true)
    {
        /* X_NDS_GetRecordTaskConflicts */
        const UMS_String qry_name;

        cnf_action = UMS_CNF_ACTION_XNDS_GET_RT_CONFLICTS;
        action_name = "X_NDS_GetRecordTaskConflicts";

        qry_name = UMS_IXML_NodeGetChildElementValue(request, U("QueryType"));

        if (qry_name == NULL)
        {
            upnp_error_code = SSM_UPNP_SOAP_E_INVALID_ARGS;
            UMS_LOG_WARN(("Missing QueryType"));
        }
        else
        {
            if (getQueryType(qry_name, &cnf_query_type) != UMS_STATUS_OK)
            {
                UMS_LOG_WARN(("Unrecognised query type : %s", qry_name));
                upnp_error_code = SSM_UPNP_SOAP_E_INVALID_ARGS;
            }
        }
    }
    else
    {
        /* GetRecordTaskConflicts */
        cnf_action = UMS_CNF_ACTION_GET_RT_CONFLICTS;
        action_name = "GetRecordTaskConflicts";
        cnf_query_type = UMS_BM_CNF_QUERY_TUNER_BOOKING_CONFLICTING;
    }

    if (upnp_error_code != SSM_UPNP_SOAP_E_INVALID_ARGS)
    {
        upnp_error_code = UMS_SRSS_ValidateActionNode(request, action_name, sizeof(action_name),
                                                      &ns, &version);
        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            const UMS_String rt_id_str;

            /* check if this is a valid Record Task ID */
            rt_id_str = UMS_IXML_NodeGetChildElementValue(request, U("RecordTaskID"));

            if (rt_id_str != NULL)
            {
                uint32_t rt_id = 0u;

                /* check if this is a valid Record Task ID */
                upnp_error_code = extract_id_from_rt_obj_id(rt_id_str,
                                                            &rt_id);
                if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    struct ums_cnf_priv *ums_priv;

                    ums_priv = UMS_SV_alloc(sizeof(*ums_priv));

                    if (ums_priv == NULL)
                    {
                        UMS_LOG_ERROR(("UMS_SV_alloc failed."));
                        upnp_error_code = UPNP_SOAP_E_OUT_OF_MEMORY;
                    }
                    else
                    {
                        SYSTEM_STATUS status;
                        const struct UMS_BM_Callbacks *bm_cbs = UMS_SRSS_GetBMCallbacks();

                        ums_priv->cnf_action = cnf_action;
                        ums_priv->handle = handle;
                        ums_priv->response = response;
                        ums_priv->ns = ns;
                        /* SRS spec. saya that UpdateID sent in response must be
                         * the most recent value BEFORE we start to construct the
                         * response list. */
                        ums_priv->update_id = UMS_SRSS_ST_GetUpdateID();

                        status = bm_cbs->get_conflicts_cb(rt_id,
                                                          cnf_query_type,
                                                          ums_priv);
                        if (status != UMS_BM_STATUS_OK)
                        {
                            UMS_LOG_ERROR(("get_conflicts_cb failed for RT %x, status %x",
                                           rt_id, status));
                            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                            (void)UMS_SV_free(ums_priv);
                        }
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("Invalid RT ID %s", rt_id_str));
                }
            }
            else
            {
                UMS_LOG_ERROR(("Missing RT ID"));
                upnp_error_code = SSM_UPNP_SOAP_E_INVALID_ARGS;
            }
        }
    }

    /* If the action failed then we must still respond to SSM */
    if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (UMS_SRSS_SSM_SendResponse(handle,
                                      response,
                                      upnp_error_code) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to send SSM response"));
        }
    }
}

/** Counts number of items in the comma-separated list supplied.
 *
 *  @param[in] rt_list - String containing comma-separated values.
 *  @param[out] rt_count - Number of items in the list.
 *  @retval #UMS_STATUS_OK - successfully counted items.
 *  @retval #UMS_STATUS_FAILED - failed to count items.
 */
static SYSTEM_STATUS count_csv_items(const UMS_String rt_list, uint32_t *rt_count)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    struct ums_csv_iterator *rt_iter;

    UMS_DECLARE_FN();

    *rt_count = 0u;

    if (UMS_CSVIteratorCreate(rt_list, &rt_iter) == UMS_STATUS_OK)
    {
        UMS_String record_task;

        while (UMS_CSVIteratorNext(rt_iter, &record_task) == UMS_STATUS_OK)
        {
            (*rt_count)++;
        }

        (void) UMS_CSVIteratorDestroy(rt_iter);

        status = UMS_STATUS_OK;
    }
    else
    {
        UMS_LOG_ERROR(("UMS_CSVIteratorCreate failed"));
    }

    return status;
}

/** Extract comma-separated list of Record Task ID's (strings) to array of
 *  integers.
 *
 * @param[in] rt_list - String containing comma-separated list of RecordTaskID's.
 * @param[in] rt_count - Expected count of number of items in list and array size.
 * @param[out] rt_array - Array of record task ID's.
 * @return UPnP error code.
 */
static int32_t rt_obj_id_csv_to_int_array(const UMS_String rt_list,
                                          uint32_t rt_count,
                                          uint32_t *rt_array)
{
    int32_t upnp_err_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    struct ums_csv_iterator *rt_iter;

    UMS_DECLARE_FN();

    if (UMS_CSVIteratorCreate(rt_list, &rt_iter) == UMS_STATUS_OK)
    {
        uint32_t rt_extract_count = 0u;
        UMS_String record_task;

        while ((UMS_CSVIteratorNext(rt_iter, &record_task) == UMS_STATUS_OK) &&
               (rt_extract_count < rt_count))
        {
            uint32_t id;

            upnp_err_code = extract_id_from_rt_obj_id(record_task, &id);

            if (upnp_err_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                UMS_LOG_ERROR(("extract_id_from_rt_obj_id failed"));
                /* Will now get a count mismatch */
                break;
            }
            else
            {
                rt_array[rt_extract_count] = id;
                rt_extract_count++;
            }
        }

        (void)UMS_CSVIteratorDestroy(rt_iter);

        if (rt_extract_count != rt_count)
        {
            upnp_err_code = SRS_E_ARG_VALUE_INVALID;
            UMS_LOG_ERROR(("Number of record tasks mismatch"));
        }
    }
    else
    {
        upnp_err_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        UMS_LOG_ERROR(("UMS_CSVIteratorCreate failed"));
    }

    return upnp_err_code;
}

/** Extract the conflict session handle from the request XML.
 *
 *  @param[in] request - The request XML to extract the handle from.
 *  @param[out] conflict_hdl - The session handle.
 *  @return UPnP error code.
 */
static int32_t get_session_handle(SYSTEMUTIL_XML_Node_t request,
                                  uint32_t *conflict_hdl)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;

    const DOMString hdl_str = UMS_IXML_NodeGetChildElementValue(request,
                                                                U("SessionHandle"));

    if (hdl_str != NULL)
    {
        *conflict_hdl = UMS_parseUint32(hdl_str);
        upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    }

    return upnp_err;
}

/** Extract the list of RecordTask candidates for deletion from the request XML
 *  into an array.
 *
 * @param[in]  request - The request XML to extract the RecordTasks from.
 * @param[out] rec_tasks_arr - The array of RecordTasks. When finished with, this needs
 *             to be freed by calling UMS_SV_free()
 * @param[out] num_rec_tasks - The number of RecordTasks.
 * @return UPnP error code.
 */
static int32_t get_rt_action_list(SYSTEMUTIL_XML_Node_t request,
                                  uint32_t **rec_tasks_arr,
                                  uint32_t *num_rec_tasks)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    SYSTEMUTIL_XML_Node_t node;
    const UMS_String rt_list;

    UMS_DECLARE_FN();

    *rec_tasks_arr = NULL;
    *num_rec_tasks = 0u;

    node = UMS_IXML_NodeGetChildNode(request, U("RTActionList"));

    if (node == NULL)
    {
        UMS_LOG_ERROR(("Missing RTActionList"));
        upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    }
    else
    {
        rt_list = UMS_IXML_GetChildTextNodeValue((SYSTEMUTIL_XML_Element_t)node);

        if (rt_list == NULL)
        {
            UMS_LOG_ERROR(("Empty RTActionList"));
            upnp_err = SRS_E_ARG_VALUE_INVALID;
        }
        else
        {
            /* Split the extracted string into an array of RT IDs */
            uint32_t rt_count = 0u;

            if (count_csv_items(rt_list, &rt_count) == UMS_STATUS_OK)
            {
                if (rt_count > 0u)
                {
                    uint32_t *rt_array;

                    rt_array = UMS_SV_calloc((size_t)rt_count,
                                             sizeof(*rt_array));

                    if (rt_array == NULL)
                    {
                        UMS_LOG_ERROR(("UMS_SV_calloc failed"));
                        upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
                    }
                    else
                    {
                        upnp_err = rt_obj_id_csv_to_int_array(rt_list,
                                                              rt_count,
                                                              rt_array);

                        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                        {
                            *num_rec_tasks = rt_count;
                            *rec_tasks_arr = rt_array;
                        }
                        else
                        {
                            (void)UMS_SV_free(rt_array);
                        }
                    }
                }
                else /* rt_count == 0 */
                {
                    UMS_LOG_ERROR(("Empty RTActionList"));
                    upnp_err = SRS_E_ARG_VALUE_INVALID;
                }
            }
        }
    }

    return upnp_err;
}

/** Extract the requested boolean parameter from the request XML.
 *
 * @param[in] request - The request XML.
 * @param[in] param - Parameter whose value is to be extracted.
 * @param[out] value - Value of parameter.
 *
 * @return UPnP error code.
 */
static int32_t get_boolean_param(SYSTEMUTIL_XML_Node_t request,
                                 const UMS_String param,
                                 bool *value)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    const UMS_String param_str;
    UMS_DECLARE_FN();

    param_str = UMS_IXML_NodeGetChildElementValue(request, param);

    if (param_str != NULL)
    {
        if (ustrcmp(param_str, "0") == 0)
        {
            *value = false;
            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
        else if (ustrcmp(param_str, "1") == 0)
        {
            *value = true;
            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
        else
        {
            UMS_LOG_ERROR(("Invalid bool value : %s", param_str));
            upnp_err = SRS_E_ARG_VALUE_INVALID;
        }
    }

    return upnp_err;
}

/** Retrieve arguments of test or commit resolution requests from the XML request.
 *
 * @param[in] request - Action request XML
 * @param[in] is_commit - False for 'Test and true for 'Commit Resolution'
 * @param[out] ns - Namespace
 * @param[out] conflict_hdl - Handle of conflict resolution session
 * @param[out] rec_tasks - Array of Record Tasks (candidates for deletion)
 * @param[out] num_rec_tasks - Number of Record Tasks
 * @return UPnP error code.
 */
static int32_t parseActionArgs(SYSTEMUTIL_XML_Node_t request,
                               bool is_commit,
                               const UMS_String *ns,
                               uint32_t *conflict_hdl,
                               uint32_t **rec_tasks,
                               uint32_t *num_rec_tasks)
{
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    const char *action;
    uint32_t version;

    UMS_DECLARE_FN();

    if (is_commit)
    {
        action = "X_NDS_CommitConflictResolution";
    }
    else
    {
        action = "X_NDS_TestConflictResolution";
    }

    upnp_error_code = UMS_SRSS_ValidateActionNode(request, action,
                                                  (strlen(action) + 1u),
                                                  ns, &version);

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code = get_session_handle(request, conflict_hdl);
    }

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code = get_rt_action_list(request, rec_tasks, num_rec_tasks);
    }

    return upnp_error_code;
}

/** Process commit or test conflict resolution response from UMS client.
 *
 * @param[in] cnf_action - conflict action.
 * @param[in] op_status - result of action.
 * @param[in] upnp_error_code - UPnP error code if action failed.
 * @param[in] ums_priv - UMS private data.
 */
static void CommitOrTestConflictResResponse(enum ums_cnf_action cnf_action,
                                            SYSTEM_STATUS op_status,
                                            uint32_t upnp_error_code,
                                            const void *ums_priv)
{
    struct ums_cnf_resolution cnf_resolution_result;
    UMS_DECLARE_FN();

    if (ums_priv == NULL)
    {
        UMS_LOG_ERROR(("ums_priv is NULL"));
    }
    else
    {
        struct ums_cnf_priv *cnf_priv = (struct ums_cnf_priv *)ums_priv;

        /* can free list of bookings now as no longer needed */
        (void)UMS_SV_free(cnf_priv->rec_tasks_arr);

        cnf_resolution_result.ums_priv = ums_priv;

        if (cnf_priv->cnf_action == cnf_action)
        {
            cnf_resolution_result.op_status = op_status;
            cnf_resolution_result.upnp_error_code = (int32_t)upnp_error_code;

            if (op_status == UMS_BM_STATUS_FAILED)
            {
                UMS_LOG_WARN(("%d action failed with UPnP error %u",
                              cnf_action, upnp_error_code));
            }
        }
        else
        {
            UMS_LOG_ERROR(("Wrong action response : %d", cnf_priv->cnf_action));
            cnf_resolution_result.op_status = UMS_BM_STATUS_FAILED;
            cnf_resolution_result.upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }

        /* Send event so that this is handled in the context of the SRS thread */
        if (UMS_SRSS_THR_Post(UMS_SRS_S_ITC_EV_HANDLE_CNF_RES_RESP,
                              &cnf_resolution_result,
                              sizeof(cnf_resolution_result)) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to post UMS_SRS_S_ITC_EV_HANDLE_CNF_RES_RESP event"));

            if (UMS_SRSS_SSM_SendResponse(cnf_priv->handle,
                                          cnf_priv->response,
                                          SSM_UPNP_SOAP_E_ACTION_FAILED) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("Failed to send SSM response"));
            }
            (void)UMS_SV_free(cnf_priv);
        }
    }
}

/**********************/
/* Exported functions */
/**********************/


void UMS_SRSS_GetRTConflicts(struct ums_srsssm_action *handle,
                             SYSTEMUTIL_XML_Node_t request,
                             SYSTEMUTIL_XML_Node_t response)
{
    getRTConflicts(handle, request, response, false);
}

void UMS_SRSS_XNDSGetRTConflicts(struct ums_srsssm_action *handle,
                                 SYSTEMUTIL_XML_Node_t request,
                                 SYSTEMUTIL_XML_Node_t response)
{
    getRTConflicts(handle, request, response, true);
}

void UMS_SRSS_XNDSGetConflictSessHdl(struct ums_srsssm_action *handle,
                                     SYSTEMUTIL_XML_Node_t request,
                                     SYSTEMUTIL_XML_Node_t response)
{
    int32_t upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    const char action[] = "X_NDS_GetBookingConflictSessionHandle";
    const DOMString ns;
    uint32_t version;
    uint32_t signup_id = 0u;
    uint32_t booking_id = 0u;

    UMS_DECLARE_FN();

    upnp_error_code = UMS_SRSS_ValidateActionNode(request, action,
                                                  sizeof(action),
                                                  &ns, &version);
    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        const UMS_String rt_id_str;

        rt_id_str = UMS_IXML_NodeGetChildElementValue(request, U("RecordTaskID"));

        if (rt_id_str != NULL)
        {
            uint32_t rt_id = 0u;

            /* check if this is a valid Record Task ID */
            upnp_error_code = extract_id_from_rt_obj_id(rt_id_str,
                                                        &rt_id);

            if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                const UMS_String rs_id_str;

                rs_id_str = UMS_IXML_NodeGetChildElementValue(request, U("RecordScheduleID"));

                if (rs_id_str != NULL)
                {
                    bool is_signup = false;
                    uint32_t rs_id = 0u;

                    /* check if this is a valid Record Schedule ID */
                    upnp_error_code = extract_id_from_rs_obj_id(rs_id_str,
                                                                &rs_id,
                                                                &is_signup);

                    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                    {
                        if (is_signup == false)
                        {
                            /* If this isn't a signup then RSE & RT ids should be
                             * equal i.e. they refer to the same booking. */
                            if (rt_id != rs_id)
                            {
                                UMS_LOG_ERROR(("Mismatched ids : RT %u, RS %u", rt_id, rs_id));
                                upnp_error_code = SRS_E_ARG_VALUE_INVALID;
                            }
                            else
                            {
                                signup_id = UMS_CAT_UNDEFINED_SIGNUP_ID;
                                booking_id = rt_id;
                            }
                        }
                        else
                        {
                            signup_id = rs_id;
                            booking_id = rt_id;
                        }
                    }
                }
                else
                {
                    upnp_error_code = SSM_UPNP_SOAP_E_INVALID_ARGS;
                    UMS_LOG_WARN(("Missing RecordScheduleID"));
                }
            }
        }
        else
        {
            upnp_error_code = SSM_UPNP_SOAP_E_INVALID_ARGS;
            UMS_LOG_WARN(("Missing RecordTaskID"));
        }
    }

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        SYSTEM_STATUS status;
        struct ums_cnf_priv *ums_priv;

        ums_priv = UMS_SV_alloc(sizeof(*ums_priv));

        if (ums_priv == NULL)
        {
            UMS_LOG_ERROR(("UMS_SV_alloc failed."));
            upnp_error_code = UPNP_SOAP_E_OUT_OF_MEMORY;
        }
        else
        {
            const struct UMS_BM_Callbacks *bm_cbs = UMS_SRSS_GetBMCallbacks();

            ums_priv->cnf_action = UMS_CNF_ACTION_XNDS_GET_SESSION_HDL;
            ums_priv->handle = handle;
            ums_priv->response = response;
            ums_priv->ns = ns;

            status = bm_cbs->get_conflict_session_hdl_cb(signup_id,
                                                         booking_id,
                                                         ums_priv);
            if (status != UMS_BM_STATUS_OK)
            {
                UMS_LOG_ERROR(("get_conflict_session_hdl_cb failed (0x%08x)",status));
                upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                (void)UMS_SV_free(ums_priv);
            }
        }
    }

    /* If the action failed then we must still respond to SSM */
    if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (UMS_SRSS_SSM_SendResponse(handle,
                                      response,
                                      upnp_error_code) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to send SSM response"));
        }
    }
}


void UMS_SRSS_XNDSTestConflictRes(struct ums_srsssm_action *handle,
                                  SYSTEMUTIL_XML_Node_t request,
                                  SYSTEMUTIL_XML_Node_t response)
{
    int32_t upnp_error_code;
    uint32_t cnf_session_hdl;
    const UMS_String ns;
    uint32_t num_rec_tasks;
    uint32_t *rec_tasks_arr = NULL;
    SYSTEMUTIL_XML_Element_t resp_ele;
    SYSTEM_STATUS status;
    UMS_DECLARE_FN();

    upnp_error_code = parseActionArgs(request, false, &ns,
                                      &cnf_session_hdl, &rec_tasks_arr, &num_rec_tasks);

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        status = UMS_IXML_AppendNewChildElementNS(response,
                                                  U("u:X_NDS_TestConflictResolutionResponse"),
                                                  U("xmlns:u"),
                                                  ns,
                                                  &resp_ele);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add response node", status));
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else
        {
            struct ums_cnf_priv *ums_priv;

            ums_priv = UMS_SV_alloc(sizeof(*ums_priv));

            if (ums_priv == NULL)
            {
                UMS_LOG_ERROR(("UMS_SV_alloc failed."));
                upnp_error_code = UPNP_SOAP_E_OUT_OF_MEMORY;
            }
            else
            {
                const struct UMS_BM_Callbacks *bm_cbs = UMS_SRSS_GetBMCallbacks();

                ums_priv->cnf_action = UMS_CNF_ACTION_XNDS_TEST_RESOLUTION;
                ums_priv->handle = handle;
                ums_priv->response = response;
                ums_priv->response_node = (SYSTEMUTIL_XML_Node_t)resp_ele;
                ums_priv->ns = NULL;
                ums_priv->rec_tasks_arr = rec_tasks_arr;
                ums_priv->cnf_session_hdl = cnf_session_hdl;

                status = bm_cbs->test_conflict_res_cb(cnf_session_hdl,
                                                      rec_tasks_arr,
                                                      num_rec_tasks,
                                                      ums_priv);

                if (status != UMS_BM_STATUS_OK)
                {
                    UMS_LOG_ERROR(("test_conflict_res_cb failed (0x%08x)",status));
                    upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    (void)UMS_SV_free(ums_priv);
                }
            }
        }
    }

    /* If the action failed then we must still respond to SSM */
    if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (UMS_SRSS_SSM_SendResponse(handle,
                                      response,
                                      upnp_error_code) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to send SSM response"));
        }

        if (rec_tasks_arr != NULL)
        {
            (void)UMS_SV_free(rec_tasks_arr);
        }
    }
}

void UMS_SRSS_XNDSCommitConflictRes(struct ums_srsssm_action *handle,
                                    SYSTEMUTIL_XML_Node_t request,
                                    SYSTEMUTIL_XML_Node_t response)
{
    int32_t upnp_error_code;
    uint32_t cnf_session_hdl;
    const UMS_String ns;
    uint32_t num_rec_tasks;
    uint32_t *rec_tasks_arr = NULL;
    SYSTEMUTIL_XML_Element_t resp_ele;
    SYSTEM_STATUS status;
    bool auto_resolve = false;
    bool must_resolve = false;
    UMS_DECLARE_FN();

    upnp_error_code = parseActionArgs(request, true, &ns,
                                      &cnf_session_hdl, &rec_tasks_arr, &num_rec_tasks);

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code = get_boolean_param(request, U("AutoResolve"),
                                            &auto_resolve);

        if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            upnp_error_code = get_boolean_param(request, U("MustResolve"),
                                                &must_resolve);

            if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                UMS_LOG_ERROR(("Failed to retrieve 'MustResolve' parameter"));
            }
        }
        else
        {
            UMS_LOG_ERROR(("Failed to retrieve 'AutoResolve' parameter"));
        }
    }

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        status = UMS_IXML_AppendNewChildElementNS(response,
                                                  U("u:X_NDS_CommitConflictResolutionResponse"),
                                                  U("xmlns:u"),
                                                  ns,
                                                  &resp_ele);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add response node", status));
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else
        {
            struct ums_cnf_priv *ums_priv;

            ums_priv = UMS_SV_alloc(sizeof(*ums_priv));

            if (ums_priv == NULL)
            {
                UMS_LOG_ERROR(("UMS_SV_alloc failed."));
                upnp_error_code = UPNP_SOAP_E_OUT_OF_MEMORY;
            }
            else
            {
                const struct UMS_BM_Callbacks *bm_cbs = UMS_SRSS_GetBMCallbacks();

                ums_priv->cnf_action = UMS_CNF_ACTION_XNDS_COMMIT_RESOLUTION;
                ums_priv->handle = handle;
                ums_priv->response = response;
                ums_priv->response_node = (SYSTEMUTIL_XML_Node_t)resp_ele;
                ums_priv->ns = NULL;
                ums_priv->rec_tasks_arr = rec_tasks_arr;
                ums_priv->cnf_session_hdl = cnf_session_hdl;

                status = bm_cbs->commit_conflict_res_cb(cnf_session_hdl,
                                                        rec_tasks_arr,
                                                        num_rec_tasks,
                                                        auto_resolve,
                                                        must_resolve,
                                                        ums_priv);

                if (status != UMS_BM_STATUS_OK)
                {
                    UMS_LOG_ERROR(("commit_conflict_res_cb failed (0x%08x)",status));
                    upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    (void)UMS_SV_free(ums_priv);
                }
            }
        }
    }

    /* If the action failed then we must still respond to SSM */
    if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (UMS_SRSS_SSM_SendResponse(handle,
                                      response,
                                      upnp_error_code) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to send SSM response"));
        }

        if (rec_tasks_arr != NULL)
        {
            (void)UMS_SV_free(rec_tasks_arr);
        }
    }
}

void UMS_SRSS_XNDSIgnoreConflictRes(struct ums_srsssm_action *handle,
                                    SYSTEMUTIL_XML_Node_t request,
                                    SYSTEMUTIL_XML_Node_t response)
{
    int32_t upnp_error_code;
    const char action[] = "X_NDS_IgnoreConflict";
    uint32_t cnf_session_hdl;
    const UMS_String ns;
    uint32_t version;
    SYSTEM_STATUS status;
    UMS_DECLARE_FN();

    upnp_error_code = UMS_SRSS_ValidateActionNode(request, action,
                                                  sizeof(action),
                                                  &ns, &version);

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_error_code = get_session_handle(request, &cnf_session_hdl);

        if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_WARN(("Invalid session handle"));
        }
        else
        {
            struct ums_cnf_priv *ums_priv;

            ums_priv = UMS_SV_alloc(sizeof(*ums_priv));

            if (ums_priv == NULL)
            {
                UMS_LOG_ERROR(("UMS_SV_alloc failed."));
                upnp_error_code = UPNP_SOAP_E_OUT_OF_MEMORY;
            }
            else
            {
                const struct UMS_BM_Callbacks *bm_cbs = UMS_SRSS_GetBMCallbacks();

                ums_priv->cnf_action = UMS_CNF_ACTION_XNDS_IGNORE_CONFLICT;
                ums_priv->handle = handle;
                ums_priv->response = response;
                ums_priv->ns = ns;

                status = bm_cbs->ignore_conflicts_cb(cnf_session_hdl, ums_priv);

                if (status != UMS_BM_STATUS_OK)
                {
                    UMS_LOG_ERROR(("commit_conflict_res_cb failed (0x%08x)",status));
                    upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    (void)UMS_SV_free(ums_priv);
                }
            }
        }
    }

    /* If the action failed then we must still respond to SSM */
    if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (UMS_SRSS_SSM_SendResponse(handle,
                                      response,
                                      upnp_error_code) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to send SSM response"));
        }
    }
}

void UMS_SRSS_GetRtConfRespHandler(const void *payload)
{
    int32_t upnp_error_code;
    struct ums_get_rt_cnf_result *get_rt_cnf_result =
        (struct ums_get_rt_cnf_result *)payload;
    struct ums_cnf_priv *cnf_priv = (struct ums_cnf_priv *)get_rt_cnf_result->ums_priv;
    SYSTEM_STATUS status;
    UMS_String booking_id_list_str = NULL;
    size_t buffer_len;
    UMS_DECLARE_FN();

    upnp_error_code = get_rt_cnf_result->upnp_error_code;

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        uint32_t current_update_id = UMS_SRSS_ST_GetUpdateID();

        /* Has there been a change since the original request? */
        if (current_update_id != cnf_priv->update_id)
        {
            upnp_error_code = SRS_E_CANNOT_PROCESS;
            UMS_LOG_ERROR(("Update id has changed"));
        }
        else
        {
            if (get_rt_cnf_result->num_bookings > 0u)
            {
                buffer_len = (size_t)(get_rt_cnf_result->num_bookings *
                                      GET_RT_CNF_MAX_RT_ID_LEN);
            }
            else
            {
                /* empty list - 1 byte for NULL terminator */
                buffer_len = 1u;
            }

            booking_id_list_str = UMS_SV_alloc(buffer_len);

            if (booking_id_list_str == NULL)
            {
                UMS_LOG_ERROR(("UMS_SV_alloc failed"));
                upnp_error_code = UPNP_SOAP_E_OUT_OF_MEMORY;
            }
            else
            {
                SYSTEMUTIL_XML_Element_t resp_ele;
                const UMS_String rsp_name;

                if (cnf_priv->cnf_action == UMS_CNF_ACTION_GET_RT_CONFLICTS)
                {
                    rsp_name = U("u:GetRecordTaskConflictsResponse");
                }
                else
                {
                    rsp_name = U("u:X_NDS_GetRecordTaskConflictsResponse");
                }

                status = UMS_IXML_AppendNewChildElementNS(cnf_priv->response,
                                                          rsp_name,
                                                          U("xmlns:u"),
                                                          cnf_priv->ns,
                                                          &resp_ele);

                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    UMS_LOG_ERROR(("Failed to create <%s> element (0x%08x)", rsp_name, status));
                }
                else
                {
                    int n;
                    uint32_t offset = 0u;
                    uint32_t idx;
                    bool failed = false;

                    for (idx = 0u; idx < get_rt_cnf_result->num_bookings; idx++)
                    {
                        n = snprintf((char *)&booking_id_list_str[offset],
                                     (size_t)(buffer_len - offset),
                                     "RT:%08x,",
                                     get_rt_cnf_result->bookings_list[idx]);

                        if (n < 0)
                        {
                            UMS_LOG_ERROR(("Unexpected snprintf error (idx = %u), (n = %d)",
                                           idx, n));
                            failed = true;
                            break;
                        }
                        else
                        {
                            offset += (uint32_t)n;
                        }
                    }

                    if (failed == false)
                    {
                        /* remove trailing comma */
                        if (offset > 0u)
                        {
                            offset--;
                        }

                        /* If offset is zero, we get a null string else
                         * replace trailing comma with null terminator */
                        booking_id_list_str[offset] = 0u;

                        status =  UMS_IXML_AppendChildElementAndTextNode(
                                                (SYSTEMUTIL_XML_Node_t)resp_ele,
                                                U("RecordTaskConflictIDList"),
                                                booking_id_list_str,
                                                NULL);

                        if (!SYSTEM_STATUS_IS_OK(status))
                        {
                            UMS_LOG_ERROR(("Failed to create <RecordTaskConflictIDList> element "
                                           "(0x%08x)", status));
                            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                        }
                        else
                        {
                            status =  UMS_IXML_AppendChildElementAndTextNodeUInt(
                                                (SYSTEMUTIL_XML_Node_t)resp_ele,
                                                U("UpdateID"),
                                                cnf_priv->update_id,
                                                NULL);

                            if (SYSTEM_STATUS_IS_OK(status))
                            {
                                upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                            }
                            else
                            {
                                UMS_LOG_ERROR(("Failed to create <UpdateID> "
                                               "element (0x%08x)", status));
                                upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
                            }
                        }
                    }
                }

                (void)UMS_SV_free(booking_id_list_str);
            }
        }
    }
    else
    {
        UMS_LOG_WARN(("UMS_BM_GetConflictsResponse called with upnp error %u", upnp_error_code));
    }

    if (UMS_SRSS_SSM_SendResponse(cnf_priv->handle,
                                  cnf_priv->response,
                                  upnp_error_code) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_SRSS_SSM_SendResponse failed"));
    }

    if (get_rt_cnf_result->bookings_list != NULL)
    {
        (void)UMS_SV_free(get_rt_cnf_result->bookings_list);
    }

    (void)UMS_SV_free(cnf_priv);
}

void UMS_SRSS_GetSessHdlRespHandler(const void *payload)
{
    int32_t upnp_error_code;
    struct ums_get_session_hdl *get_session_hdl_result =
        (struct ums_get_session_hdl *)payload;
    struct ums_cnf_priv *cnf_priv = (struct ums_cnf_priv *)get_session_hdl_result->ums_priv;

    UMS_DECLARE_FN();

    upnp_error_code = get_session_hdl_result->upnp_error_code;

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        SYSTEM_STATUS status;
        SYSTEMUTIL_XML_Element_t resp_ele;

        status = UMS_IXML_AppendNewChildElementNS(cnf_priv->response,
                                                  U("u:X_NDS_GetBookingConflictSessionHandleResponse"),
                                                  U("xmlns:u"),
                                                  cnf_priv->ns,
                                                  &resp_ele);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to create X_NDS_GetBookingConflictSessionHandleResponse"
                           "element (0x%08x)", status));
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else
        {
            status =  UMS_IXML_AppendChildElementAndTextNodeUInt(
                                (SYSTEMUTIL_XML_Node_t)resp_ele,
                                U("SessionHandle"),
                                get_session_hdl_result->session_hdl,
                                NULL);

            if (SYSTEM_STATUS_IS_OK(status))
            {
                upnp_error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
            }
            else
            {
                UMS_LOG_ERROR(("Failed to create <SessionHandle> "
                               "element (0x%08x)", status));
                upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
        }
    }
    else
    {
        UMS_LOG_WARN(("UMS_BM_GetSessionHdlResponse called with upnp error %u", upnp_error_code));
    }

    if (UMS_SRSS_SSM_SendResponse(cnf_priv->handle,
                                  cnf_priv->response,
                                  upnp_error_code) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to send SSM response"));
    }

    (void)UMS_SV_free(cnf_priv);
}

void UMS_SRSS_CnfResRespHandler(const void *payload)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    struct ums_cnf_resolution *cnf_res_result =
        (struct ums_cnf_resolution *)payload;
    struct ums_cnf_priv *cnf_priv = (struct ums_cnf_priv *)cnf_res_result->ums_priv;
    SYSTEM_STATUS status;

    UMS_DECLARE_FN();

    if (cnf_res_result->op_status == UMS_BM_STATUS_FAILED)
    {
        upnp_err = cnf_res_result->upnp_error_code;
    }
    else
    {
        const UMS_String cnfl_status = NULL;

        switch (cnf_res_result->op_status)
        {
            case UMS_BM_STATUS_OK:
                cnfl_status = U("RESOLVED");
                break;

            case UMS_BM_STATUS_CONFLICT_DNE:
                cnfl_status = U("DOES_NOT_EXIST");
                break;

            case UMS_BM_STATUS_CONFLICT_UNRES:
                cnfl_status = U("UNRESOLVED");
                break;

            case UMS_BM_STATUS_NO_SUCH_SESSION:
                UMS_LOG_WARN(("No such conflict session : %u", cnf_priv->cnf_session_hdl));
                cnfl_status = U("DOES_NOT_EXIST");
                break;

            default:
                UMS_LOG_ERROR(("Invalid op_status [0x%08x]",
                               cnf_res_result->op_status));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                break;
        }

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            status = UMS_IXML_AppendChildElementAndTextNode(
                                            cnf_priv->response_node,
                                            U("ConflictStatus"),
                                            cnfl_status,
                                            NULL);

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("Failed to add <ConflictStatus> node to "
                               "response, status [0x%08x]", status));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
        }
    }

    if (UMS_SRSS_SSM_SendResponse(cnf_priv->handle,
                                  cnf_priv->response,
                                  upnp_err) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to send SSM response"));
    }

    (void)UMS_SV_free(cnf_priv);
}

void UMS_SRSS_IgnoreCnfRespHandler(const void *payload)
{
    int32_t upnp_error_code;
    struct ums_ignore_cnf *ignore_cnf_result =
        (struct ums_ignore_cnf *)payload;
    struct ums_cnf_priv *cnf_priv = (struct ums_cnf_priv *)ignore_cnf_result->ums_priv;

    UMS_DECLARE_FN();

    upnp_error_code = ignore_cnf_result->upnp_error_code;

    if (upnp_error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        SYSTEM_STATUS status;
        SYSTEMUTIL_XML_Element_t resp_ele;

        status = UMS_IXML_AppendNewChildElementNS(cnf_priv->response,
                                                  U("u:X_NDS_IgnoreConflictResponse"),
                                                  U("xmlns:u"),
                                                  cnf_priv->ns,
                                                  &resp_ele);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to create X_NDS_IgnoreConflictResponse"
                           "element (0x%08x)", status));
            upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
    }
    else
    {
        UMS_LOG_WARN(("UMS_BM_IgnoreConflictResponse called with upnp error %u",
                      upnp_error_code));
    }

    if (UMS_SRSS_SSM_SendResponse(cnf_priv->handle,
                                  cnf_priv->response,
                                  upnp_error_code) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to send SSM response"));
    }

    (void)UMS_SV_free(cnf_priv);
}

void UMS_BM_GetConflictsResponse(uint32_t upnp_error_code,
                                 uint32_t num_bookings,
                                 const uint32_t *bookings_list,
                                 const void *ums_priv)
{
    struct ums_get_rt_cnf_result get_rt_cnf_result;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("upnp_error_code=%u num_bookings=%u bookings_list=%p ums_priv=%p",
                     upnp_error_code, num_bookings, bookings_list, ums_priv));

    if (ums_priv == NULL)
    {
        UMS_LOG_ERROR(("ums_priv is NULL"));
    }
    else
    {
        struct ums_cnf_priv *cnf_priv = (struct ums_cnf_priv *)ums_priv;

        get_rt_cnf_result.upnp_error_code = (int32_t)upnp_error_code;
        get_rt_cnf_result.num_bookings = num_bookings;
        get_rt_cnf_result.ums_priv = ums_priv;

        if (upnp_error_code != (uint32_t)SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_INFO(("%d action failed with status %u",
                          cnf_priv->cnf_action, upnp_error_code));
            get_rt_cnf_result.num_bookings = 0u;
            get_rt_cnf_result.bookings_list = NULL;
        }
        else if ((num_bookings != 0u) && (bookings_list == NULL))
        {
            UMS_LOG_ERROR(("bookings_list is NULL"));
            get_rt_cnf_result.upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
            get_rt_cnf_result.bookings_list = NULL;
        }
        else if ((cnf_priv->cnf_action != UMS_CNF_ACTION_GET_RT_CONFLICTS) &&
                 (cnf_priv->cnf_action != UMS_CNF_ACTION_XNDS_GET_RT_CONFLICTS))
        {
            UMS_LOG_ERROR(("Wrong action response : %d", cnf_priv->cnf_action));
            get_rt_cnf_result.upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
            get_rt_cnf_result.bookings_list = NULL;
        }
        else
        {
            if (num_bookings != 0u)
            {
                size_t list_size = (size_t)num_bookings * sizeof(*bookings_list);

                get_rt_cnf_result.bookings_list = UMS_SV_alloc(list_size);

                if (get_rt_cnf_result.bookings_list != NULL)
                {
                    (void)memcpy(get_rt_cnf_result.bookings_list, bookings_list, list_size);
                }
                else
                {
                    UMS_LOG_ERROR(("UMS_SV_alloc failed"));
                    get_rt_cnf_result.upnp_error_code = UPNP_SOAP_E_OUT_OF_MEMORY;
                }
            }
            else
            {
                get_rt_cnf_result.bookings_list = NULL;
            }
        }

        /* Send event so that this is handled in the context of the SRS thread */
        if (UMS_SRSS_THR_Post(UMS_SRS_S_ITC_EV_GET_RT_CNF_RESP,
                              &get_rt_cnf_result,
                              sizeof(get_rt_cnf_result)) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to post UMS_SRS_S_ITC_EV_GET_RT_CNF_RESP event"));

            if (UMS_SRSS_SSM_SendResponse(cnf_priv->handle,
                                          cnf_priv->response,
                                          SSM_UPNP_SOAP_E_ACTION_FAILED) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("Failed to send SSM response"));
            }
            if (get_rt_cnf_result.bookings_list != NULL)
            {
                (void)UMS_SV_free(get_rt_cnf_result.bookings_list);
            }
            (void)UMS_SV_free(cnf_priv);
        }
    }

    UMS_LOG_FN_EXIT(UMS_BM_STATUS_OK);
}


void UMS_BM_GetSessionHdlResponse(uint32_t upnp_error_code,
                                  uint32_t session_hdl,
                                  const void *ums_priv)
{
    struct ums_get_session_hdl get_session_hdl_result;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("upnp_error_code=%u sess_hdl=%u ums_priv=%p",
                     upnp_error_code, session_hdl, ums_priv));

    if (ums_priv == NULL)
    {
        UMS_LOG_ERROR(("ums_priv is NULL"));
    }
    else
    {
        struct ums_cnf_priv *cnf_priv = (struct ums_cnf_priv *)ums_priv;

        get_session_hdl_result.upnp_error_code = (int32_t)upnp_error_code;
        get_session_hdl_result.session_hdl = session_hdl;
        get_session_hdl_result.ums_priv = ums_priv;

        if (cnf_priv->cnf_action != UMS_CNF_ACTION_XNDS_GET_SESSION_HDL)
        {
            UMS_LOG_ERROR(("Wrong action response : %d", cnf_priv->cnf_action));
            get_session_hdl_result.upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }

        /* Send event so that this is handled in the context of the SRS thread */
        if (UMS_SRSS_THR_Post(UMS_SRS_S_ITC_EV_GET_SESSION_HDL_RESP,
                              &get_session_hdl_result,
                              sizeof(get_session_hdl_result)) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to post UMS_SRS_S_ITC_EV_GET_SESSION_HDL_RESP event"));

            if (UMS_SRSS_SSM_SendResponse(cnf_priv->handle,
                                          cnf_priv->response,
                                          SSM_UPNP_SOAP_E_ACTION_FAILED) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("Failed to send SSM response"));
            }
            (void)UMS_SV_free(cnf_priv);
        }
    }

    UMS_LOG_FN_EXIT(UMS_BM_STATUS_OK);
}

void UMS_BM_TestConflictResResponse(SYSTEM_STATUS op_status,
                                    uint32_t upnp_error_code,
                                    const void *ums_priv)
{
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("op_status=0x%x upnp_error_code=%u ums_priv=%p",
                     op_status, upnp_error_code, ums_priv));

    CommitOrTestConflictResResponse(UMS_CNF_ACTION_XNDS_TEST_RESOLUTION,
                                    op_status,
                                    upnp_error_code,
                                    ums_priv);

    UMS_LOG_FN_EXIT(UMS_BM_STATUS_OK);
}

void UMS_BM_CommitConflictResResponse(SYSTEM_STATUS op_status,
                                      uint32_t upnp_error_code,
                                      const void *ums_priv)
{
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("op_status=0x%x upnp_error_code=%u ums_priv=%p",
                     op_status, upnp_error_code, ums_priv));

    CommitOrTestConflictResResponse(UMS_CNF_ACTION_XNDS_COMMIT_RESOLUTION,
                                    op_status,
                                    upnp_error_code,
                                    ums_priv);

    UMS_LOG_FN_EXIT(UMS_BM_STATUS_OK);
}

void UMS_BM_IgnoreConflictResponse(uint32_t upnp_error_code,
                                   const void *ums_priv)
{
    struct ums_ignore_cnf ignore_conflict_result;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("upnp_error_code=%u ums_priv=%p", upnp_error_code, ums_priv));

    if (ums_priv == NULL)
    {
        UMS_LOG_ERROR(("ums_priv is NULL"));
    }
    else
    {
        struct ums_cnf_priv *cnf_priv = (struct ums_cnf_priv *)ums_priv;

        ignore_conflict_result.upnp_error_code = (int32_t)upnp_error_code;
        ignore_conflict_result.ums_priv = ums_priv;

        if (cnf_priv->cnf_action != UMS_CNF_ACTION_XNDS_IGNORE_CONFLICT)
        {
            UMS_LOG_ERROR(("Wrong action response : %d", cnf_priv->cnf_action));
            ignore_conflict_result.upnp_error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }

        /* Send event so that this is handled in the context of the SRS thread */
        if (UMS_SRSS_THR_Post(UMS_SRS_S_ITC_EV_IGNORE_CONFLICT_RESP,
                              &ignore_conflict_result,
                              sizeof(ignore_conflict_result)) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to post UMS_SRS_S_ITC_EV_IGNORE_CONFLICT_RESP event"));

            if (UMS_SRSS_SSM_SendResponse(cnf_priv->handle,
                                          cnf_priv->response,
                                          SSM_UPNP_SOAP_E_ACTION_FAILED) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("Failed to send SSM response"));
            }
            (void)UMS_SV_free(cnf_priv);
        }
    }

    UMS_LOG_FN_EXIT(UMS_BM_STATUS_OK);
}

SYSTEM_STATUS UMS_BM_LCC_ImmDiskCnfAdd(uint32_t sess_id,
                                       uint32_t booking_id,
                                       const uint32_t *warn_list,
                                       uint32_t num_warn,
                                       const uint32_t *sugg_list,
                                       uint32_t num_sugg)
{
    SYSTEM_STATUS ret_status = UMS_BM_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("sess_id=%u booking_id=%u warn_list=%p num_warn=%u sugg_list=%p num_sugg=%u",
                     sess_id, booking_id, warn_list, num_warn, sugg_list, num_sugg));

    if (((warn_list != NULL) && (num_warn == 0u)) ||
        ((warn_list == NULL) && (num_warn != 0u)) ||
        ((sugg_list != NULL) && (num_sugg == 0u)) ||
        ((sugg_list == NULL) && (num_sugg != 0u)) ||
        ((num_warn == 0u) && (num_sugg == 0u)))
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_BM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (UMS_SRSS_LCC_ImmDiskCnfAdd(sess_id,
                                       booking_id,
                                       warn_list,
                                       num_warn,
                                       sugg_list,
                                       num_sugg) != UMS_STATUS_OK)
        {
            ret_status = UMS_BM_STATUS_FAILED;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS UMS_BM_LCC_ImmDiskCnfRem(uint32_t sess_id,
                                       uint32_t booking_id)
{
    SYSTEM_STATUS ret_status = UMS_BM_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("sess_id=%u booking_id=%u", sess_id, booking_id));

    if (UMS_SRSS_LCC_ImmDiskCnfRem(sess_id,
                                   booking_id) != UMS_STATUS_OK)
    {
        ret_status = UMS_BM_STATUS_FAILED;
    }

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS UMS_BM_LCC_ImmDiskCnfUpd(uint32_t sess_id,
                                       uint32_t booking_id,
                                       const uint32_t *warn_list,
                                       uint32_t num_warn,
                                       const uint32_t *sugg_list,
                                       uint32_t num_sugg)
{
    SYSTEM_STATUS ret_status = UMS_BM_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("sess_id=%u booking_id=%u warn_list=%p num_warn=%u sugg_list=%p num_sugg=%u",
                     sess_id, booking_id, warn_list, num_warn, sugg_list, num_sugg));

    if (((warn_list != NULL) && (num_warn == 0u)) ||
        ((warn_list == NULL) && (num_warn != 0u)) ||
        ((sugg_list != NULL) && (num_sugg == 0u)) ||
        ((sugg_list == NULL) && (num_sugg != 0u)) ||
        ((num_warn == 0u) && (num_sugg == 0u)))
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_BM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (UMS_SRSS_LCC_ImmDiskCnfUpdate(sess_id,
                                          booking_id,
                                          warn_list,
                                          num_warn,
                                          sugg_list,
                                          num_sugg) != UMS_STATUS_OK)
        {
            ret_status = UMS_BM_STATUS_FAILED;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS UMS_BM_LCC_TunerCnfChange(enum UMS_BM_LCC_TUNER_ACTION action,
                                        uint32_t sess_id,
                                        uint32_t booking_id)
{
    SYSTEM_STATUS ret_status = UMS_BM_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("action=%d sess_id=%u booking_id=%u", action, sess_id, booking_id));

    if ((action <= UMS_BM_LCC_TUNER_UNDEF) || (action >= UMS_BM_LCC_TUNER_LASTVALUE))
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_BM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (UMS_SRSS_LCC_TunerCnfChange(action, sess_id, booking_id)
            != UMS_STATUS_OK)
        {
            ret_status = UMS_BM_STATUS_FAILED;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

