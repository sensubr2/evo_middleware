/*
 * Copyright (c) Cisco Limited 2013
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
 *
 *  ums_transforms_mock.c : This file contains the UMS transforms client mock code
 *
 *
 */

#include <stdlib.h>
#include <semaphore.h>

#include "CUnit.h"

#include "systemutil_thread.h"

#include "ums_tfm.h"

#include "ixml.h"
#include "compare_utils.h"
#include "convert_utils.h"
#include "th_thread.h"
#include "xml_utils.h"
#include "list.h"
#include "xml_parse_utils.h"

#include "ums_transforms_mock.h"
#include "ums_test.h"

#define NULL_VALIDATION(value, retval) \
    do { \
        if(value == NULL)                                                       \
        { \
            DBG(("%s is NULL in file %s line %u\n", #value, __FILE__, __LINE__ )); \
            retval = false; \
        } \
    } while(0)

/* Type of transform request */
enum transform_request_type
{
    GET_ALL_AVAIL_TRANSFORMS,
    GET_ALLOWED_TRANSFORMS,
    START_TRANSFORM_TASK,
    CANCEL_TRANSFORM_TASK,
    GET_TRANSFORM_TASK_RESULT,
    GET_TRANSFORMS,
    GET_CUR_TRANSFORM_STATUS_LIST,
    GET_TRANSFORM_STATUS,
    FREE_TRANSFORM_STATUS,
    GET_TRANSFORM_TASK_POSITION,
    SET_TRANSFORM_TASK_POSITION
};

/* After receiving transform request, callback into UMS is done in separate thread.
 * This contains the data posted to that thread. */
struct tfm_callback_data
{
    enum transform_request_type req_type;
    IXML_Document *tfm_req;
    void *request_handle;
};

/* Contains values that we expect to get in TFM request */
struct exp_tfm_req
{
    const char *test_suite;
    char test_name[50];
    IXML_Document *args;  /* TFM call args to be compared with expected result. */
};

/* Contains details of the response to be sent as a part of TFM request */
struct exp_tfm_response
{
    uint32_t upnp_error_code; /* Result of the TFM action */
    union tfm_response resp;
};

/* Structure to store the Test Database information */
struct Test_Db_Info
{
    IXML_Document *database_doc;
};

/* Callback return statuses. Can be set by tests to simulate failures etc. */
static struct tfm_cbs_ret_status f_cbs_ret_status;

/* List of callbacks to be invoked by Transform test thread */
static struct list_head f_tfm_cb_list;

/* Mutex used to protect callback list */
static SYSTEMUTIL_THR_Mutex_t f_tfm_cb_list_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/* Semaphore used to wake thread */
static sem_t f_tfm_cb_sem;

/* Transform callback thread handle */
static int f_tfm_cb_thread = -1;

/* Expected Transform request arguments from UMS */
static struct exp_tfm_req f_exp_tfm_req;

/* Expected Transform response info */
static struct exp_tfm_response f_exp_tfm_resp;

/* Expected error code to be returned */
static int32_t f_exp_tfm_cb_err_code = 0;

/* Global structure to store all the test database related info */
static struct Test_Db_Info f_test_db_info;

/* Structure that maps the transform task state enum to its string value */
struct transform_task_state_map
{
    enum UMS_TFM_TransformTaskState state;
    const char *state_str;
};

/* Structure that maps the error reason enum to its string value */
struct transform_error_reason_map
{
    enum UMS_TFM_ErrorReason err_reason;
    const char *error_str;
};

/* Creates a duplicate of the input string which has to be freed by calling free() function */
UMS_String mock_tfm_Strdup(const UMS_String in_str)
{
    UMS_String pStringNew = NULL;
    size_t str_length;

    if (in_str)
    {
        str_length = strlen((char *)in_str);
        pStringNew = malloc(str_length + 1U);
        if (pStringNew)
        {
            strncpy((char *)pStringNew, (const char *)in_str,
                    str_length + 1U);
        }
    }
    return pStringNew;
}

static bool AppendResList(const struct UMS_TFM_ResourceDesc *resource_array,
                          uint32_t num_resources,
                          IXML_Element *start_tfm_args_ele)
{
    IXML_Element *res_list_ele;
    uint32_t indx = 0;
    bool ret = true;

    res_list_ele = TH_XML_AppendNewChildElement((IXML_Node *)start_tfm_args_ele, "res_list");
    if(NULL != res_list_ele)
    {
        for(indx = 0; ((indx <num_resources) && (ret == true)); indx++)
        {
            ret = TH_XML_AppendChildElementAndTextNode((IXML_Node *)res_list_ele,
                                                 "res_id",
                                                (const char *)resource_array[indx].res_id);
        }
    }
    else
    {
        ret = false;
    }

    return ret;
}

static bool AppendParamList(const struct UMS_TFM_Parameter *param_array,
                            uint32_t num_params,
                            IXML_Element *parent_ele)
{
    IXML_Element *param_list;
    IXML_Element *param;
    uint32_t indx = 0;
    bool ret = true;

    if(num_params > 0)
    {
        param_list = TH_XML_AppendNewChildElement((IXML_Node *)parent_ele, "param_list");
        if(NULL != param_list)
        {
            for(indx = 0; ((indx <num_params) && (ret == true)); indx++)
            {
                param = TH_XML_AppendNewChildElement((IXML_Node *)param_list, "param");

                if(param != NULL)
                {
                    ret = TH_XML_AppendChildElementAndTextNode((IXML_Node *)param,
                                                         "name",
                                                         (const char *)param_array[indx].name);
                    if(ret == true)
                    {
                        ret = TH_XML_AppendChildElementAndTextNode((IXML_Node *)param,
                                                         "value",
                                                         (const char *)param_array[indx].value);
                    }
                }
            }
        }
        else
        {
            ret = false;
        }
    }

    return ret;

}

static enum UMS_TFM_TransformTaskState MapTransformStateStringToVal(const char *str)
{
    enum UMS_TFM_TransformTaskState state = UMS_TFM_ST_UNDEF;
    size_t indx = 0u;
    const struct transform_task_state_map state_map[] =
    {
        {UMS_TFM_ST_UNDEF,        NULL},
        {UMS_TFM_ST_NOT_STARTED , "NOT_STARTED"},
        {UMS_TFM_ST_IN_PROGRESS,  "IN_PROGRESS"},
        {UMS_TFM_ST_STOPPED,      "STOPPED"},
        {UMS_TFM_ST_PAUSED,       "PAUSED"},
        {UMS_TFM_ST_ERROR,        "ERROR"},
        {UMS_TFM_ST_COMPLETED,    "COMPLETED"},
        {UMS_TFM_ST_LASTVALUE,    NULL}
    };

    if (NULL != str)
    {
        for (indx = 0u; indx < ARRAY_SIZE(state_map); indx++)
        {
            if (NULL != state_map[indx].state_str)
            {
                if (strcmp(str, state_map[indx].state_str) == 0)
                {
                    state = state_map[indx].state;
                    break;
                }
            }
        }
    }

    return state;
}

static enum UMS_TFM_TransformTaskState MapTfmObjectState(const char *str)
{
    enum UMS_TFM_TransformTaskState state = UMS_TFM_ST_UNDEF;
    size_t indx = 0u;
    const struct transform_task_state_map state_map[] =
    {
        {UMS_TFM_ST_UNDEF,        NULL},
        {UMS_TFM_ST_NOT_STARTED , "Pending"},
        {UMS_TFM_ST_IN_PROGRESS,  "Active"},
        {UMS_TFM_ST_STOPPED,      NULL},
        {UMS_TFM_ST_PAUSED,       NULL},
        {UMS_TFM_ST_ERROR,        "Error"},
        {UMS_TFM_ST_COMPLETED,    "Completed"},
        {UMS_TFM_ST_LASTVALUE,    NULL}
    };

    if (NULL != str)
    {
        for (indx = 0u; indx < ARRAY_SIZE(state_map); indx++)
        {
            if (NULL != state_map[indx].state_str)
            {
                if (strcmp(str, state_map[indx].state_str) == 0)
                {
                    state = state_map[indx].state;
                    break;
                }
            }
        }
    }

    return state;
}

static enum UMS_TFM_ErrorReason MapTfmErrReason(const char *str)
{
    enum UMS_TFM_ErrorReason err_reason = UMS_TFM_ERR_UNDEF;
    size_t indx = 0u;
    const struct transform_error_reason_map error_map[] =
    {
        {UMS_TFM_ERR_UNDEF,                  NULL},
        {UMS_TFM_ERR_NOT_FOUND ,             "NOT_FOUND"},
        {UMS_TFM_ERR_NOT_SUPPORTED,          "NOT_SUPPORTED"},
        {UMS_TFM_ERR_MODIFIED,               "MODIFIED"},
        {UMS_TFM_ERR_ROLLBACK_NOT_POSSIBLE,  "ROLLBACK_NOT_POSSIBLE"},
        {UMS_TFM_ERR_UNKNOWN,                "UNKNOWN"},
        {UMS_TFM_ERR_LASTVALUE,              NULL}
    };

    if (NULL != str)
    {
        for (indx = 0u; indx < ARRAY_SIZE(error_map); indx++)
        {
            if (NULL != error_map[indx].error_str)
            {
                if (strcmp(str, error_map[indx].error_str) == 0)
                {
                    err_reason = error_map[indx].err_reason;
                    break;
                }
            }
        }
    }

    return err_reason;
}

static bool GetTransformStatusParams(IXML_Node *transform_node,
                                     struct UMS_TFM_TransformStatus *status)
{
    bool retval = true;
    IXML_NodeList *obj_id_list = NULL;
    IXML_Node *obj_id = NULL;
    uint32_t len = 0u;
    uint32_t indx = 0u;

    status->transform_task_id = mock_tfm_Strdup((UMS_String)TH_XML_NodeGetChildElementValue(transform_node,
                                           (const char*)"id"));

    NULL_VALIDATION(status->transform_task_id, retval);
    if(retval == true)
    {
        status->state = MapTransformStateStringToVal((const char *)TH_XML_NodeGetChildElementValue(transform_node,
                                                     (const char*)"state"));

        status->transform_task_progress_message = mock_tfm_Strdup((UMS_String)TH_XML_NodeGetChildElementValue(transform_node,
                                                                  (const char*)"progressMessage"));

        obj_id_list = ixmlElement_getElementsByTagName((IXML_Element *)transform_node,
                                                        U("obj_id"));

        if (NULL != obj_id_list)
        {
            len = ixmlNodeList_length(obj_id_list);
            status->result_object_ids = calloc(len, sizeof(*status->result_object_ids));

            NULL_VALIDATION(status->result_object_ids, retval);

            if (retval == true)
            {
                for (indx = 0u; ((indx < len) && (retval == true)); indx++)
                {
                    obj_id = ixmlNodeList_item(obj_id_list, indx);

                    status->result_object_ids[indx] = mock_tfm_Strdup((UMS_String)
                                                        TH_XML_GetChildTextNodeValue((IXML_Element *)
                                                        obj_id));

                    NULL_VALIDATION(status->result_object_ids[indx], retval);
                }

                if (retval == true)
                {
                    status->num_result_obj_ids = len;
                }
                else
                {
                    for (indx = 0u; indx < len; indx++)
                    {
                        if (status->result_object_ids[indx]!= NULL)
                        {
                            free(status->result_object_ids[indx]);
                            status->result_object_ids[indx] = NULL;
                        }
                    }
                    free(status->result_object_ids);
                    status->result_object_ids = NULL;
                    status->num_result_obj_ids = 0u;
                }
            }
        }
    }

    return retval;
}

static bool RetrieveAllowedValueListParam(IXML_Node *param_node,
                                          struct UMS_TFM_ValueListParam *param_value)
{
    bool retval = true;
    IXML_NodeList *allowed_value_list = NULL;
    IXML_Node *allowed_value_node = NULL;
    IXML_Node *allowed_value_list_node = NULL;

    param_value->param_name = mock_tfm_Strdup(ixmlElement_getAttribute(
                                              (IXML_Element *)param_node,
                                               U("name")));

    NULL_VALIDATION(param_value->param_name, retval);
    if (retval == true)
    {
        param_value->required = XML_parseBool(ixmlElement_getAttribute((IXML_Element *)param_node,
                                              U("required")));
    }

    if (retval == true)
    {
        param_value->default_value = mock_tfm_Strdup((UMS_String)TH_XML_NodeGetChildElementValue(
                                            param_node, (const char*)"default_value"));
    }

    allowed_value_list_node = ixmlNode_getFirstChild(param_node);
    if (NULL != allowed_value_list_node)
    {
        param_value->unit = mock_tfm_Strdup(ixmlElement_getAttribute(
                                              (IXML_Element *)allowed_value_list_node,
                                               U("unit")));
        param_value->scale = mock_tfm_Strdup(ixmlElement_getAttribute(
                                              (IXML_Element *)allowed_value_list_node,
                                               U("scale")));
    }

    allowed_value_list = ixmlElement_getElementsByTagName((IXML_Element *)allowed_value_list_node,
                                                          U("allowedValue"));
    NULL_VALIDATION(allowed_value_list, retval);
    if (retval == true)
    {
        unsigned long len = 0u;
        unsigned long indx = 0u;

        len = ixmlNodeList_length(allowed_value_list);
        param_value->allowed_value_array = calloc(len,
                                                  sizeof(*param_value->allowed_value_array));

        NULL_VALIDATION(param_value->allowed_value_array, retval);
        if (retval == true)
        {
            for (indx = 0u; ((indx < len) && (retval == true)); indx++)
            {
                allowed_value_node = ixmlNodeList_item(allowed_value_list,
                                                       indx);
                param_value->allowed_value_array[indx] = mock_tfm_Strdup((UMS_String)
                                                            TH_XML_GetChildTextNodeValue(
                                                            (IXML_Element *)allowed_value_node));
                NULL_VALIDATION(param_value->allowed_value_array[indx], retval);
            }

            if (retval == true)
            {
                param_value->num_allowed_values = len;
            }
            else
            {
                for (indx = 0u; ((indx < len) && (retval == true)); indx++)
                {
                    if (NULL != param_value->allowed_value_array[indx])
                    {
                        free(param_value->allowed_value_array[indx]);
                        param_value->allowed_value_array[indx] = NULL;
                    }
                }
                free(param_value->allowed_value_array);
                param_value->allowed_value_array = NULL;
            }
        }
    }

    return retval;
}

static bool RetrieveAllowedValueRangeParam(IXML_Node *param_node,
                                           struct UMS_TFM_ValueRangeParam *param_value)
{
    bool retval = true;
    IXML_Node *allowed_value_range_node = NULL;

    param_value->param_name = mock_tfm_Strdup(ixmlElement_getAttribute(
                                              (IXML_Element *)param_node,
                                               U("name")));

    NULL_VALIDATION(param_value->param_name, retval);
    if (retval == true)
    {
        param_value->required = XML_parseBool(ixmlElement_getAttribute((IXML_Element *)param_node,
                                              U("required")));
    }

    if (retval == true)
    {
        param_value->default_value = mock_tfm_Strdup((UMS_String)TH_XML_NodeGetChildElementValue(
                                            param_node, (const char*)"default_value"));
    }

    allowed_value_range_node = ixmlNode_getFirstChild(param_node);
    if (NULL != allowed_value_range_node)
    {
        param_value->unit = mock_tfm_Strdup(ixmlElement_getAttribute(
                                              (IXML_Element *)allowed_value_range_node,
                                               U("unit")));
        param_value->scale = mock_tfm_Strdup(ixmlElement_getAttribute(
                                              (IXML_Element *)allowed_value_range_node,
                                               U("scale")));
    }

    if (retval == true)
    {
        param_value->minimum = mock_tfm_Strdup((UMS_String)TH_XML_NodeGetChildElementValue(
                                                allowed_value_range_node,
                                                (const char*)"minimum"));
        NULL_VALIDATION(param_value->minimum, retval);
    }

    if (retval == true)
    {
        param_value->maximum = mock_tfm_Strdup((UMS_String)TH_XML_NodeGetChildElementValue(
                                                allowed_value_range_node,
                                                (const char*)"maximum"));
        NULL_VALIDATION(param_value->maximum, retval);
    }

    if (retval == true)
    {
        param_value->step = mock_tfm_Strdup((UMS_String)TH_XML_NodeGetChildElementValue(
                                                allowed_value_range_node,
                                                (const char*)"step"));
    }
    return retval;
}


static bool RetrieveTransformInfo(IXML_Node *transform_node,
                                  struct UMS_TFM_Transfm *tfm_info)
{
    bool retval = true;
    IXML_NodeList *param_list_ele = NULL;
    IXML_Node *paramListNode = NULL;
    IXML_NodeList *param_list = NULL;
    IXML_Node *param_node;
    unsigned long indx = 0u;
    unsigned long len = 0u;

    tfm_info->name = mock_tfm_Strdup(ixmlElement_getAttribute((IXML_Element *)transform_node,
                                     U("name")));

    NULL_VALIDATION(tfm_info->name, retval);

    if (retval == true)
    {
        tfm_info->friendly_name = mock_tfm_Strdup((UMS_String)TH_XML_NodeGetChildElementValue(transform_node,
                                                  (const char*)"friendlyName"));
    }

    param_list_ele = ixmlElement_getElementsByTagName((IXML_Element *)transform_node,
                                                     U("allowed_value_parameterList"));
    if (NULL != param_list_ele)
    {
        paramListNode = ixmlNodeList_item(param_list_ele, 0u);
        param_list = ixmlElement_getElementsByTagName((IXML_Element *)paramListNode,
                                                      U("parameter"));
        NULL_VALIDATION(param_list_ele, retval);
        if (retval == true)
        {
            len = ixmlNodeList_length(param_list);
            tfm_info->list_param_array = calloc(len, sizeof(*tfm_info->list_param_array));
            NULL_VALIDATION(tfm_info->list_param_array, retval);
        }

        if(retval == true)
        {
            for (indx = 0u; ((indx < len) && (retval == true)); indx++)
            {
                param_node = ixmlNodeList_item(param_list, indx);
                retval = RetrieveAllowedValueListParam(param_node,
                                                       &(tfm_info->list_param_array[indx]));
            }
            if (retval == true)
            {
                tfm_info->num_list_params = len;
            }
        }
    }

    param_list_ele = ixmlElement_getElementsByTagName((IXML_Element *)transform_node,
                                                     U("allowed_range_parameterList"));
    if (NULL != param_list_ele)
    {
        paramListNode = ixmlNodeList_item(param_list_ele, 0u);
        param_list = ixmlElement_getElementsByTagName((IXML_Element *)paramListNode,
                                                      U("parameter"));
        NULL_VALIDATION(param_list_ele, retval);
        if (retval == true)
        {
            len = ixmlNodeList_length(param_list);
            tfm_info->range_param_array = calloc(len, sizeof(*tfm_info->range_param_array));
            NULL_VALIDATION(tfm_info->range_param_array, retval);
        }

        if(retval == true)
        {
            for (indx = 0u; ((indx < len) && (retval == true)); indx++)
            {
                param_node = ixmlNodeList_item(param_list, indx);
                retval = RetrieveAllowedValueRangeParam(param_node,
                                                       &(tfm_info->range_param_array[indx]));
            }
            if (retval == true)
            {
                tfm_info->num_range_params = len;
            }

        }
    }
    return retval;
}

/* Posts a message to the callback thread which then calls into UMS to provide
 * the booking action result.
 *
 * req_type specifies the type of booking being made.
 * bm_req contains all the booking arguments passed by UMS so that they can be
 * compared with expected values.
 * priv is the private data passed in the booking request and that must be
 * passed back to UMS in the booking response call.
 */
static SYSTEM_STATUS post_tfm_callback(enum transform_request_type req_type,
                                      IXML_Document *tfm_req,
                                      void *request_handle)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_FAILED;

    struct tfm_callback_data *cb_data;

    cb_data = malloc(sizeof(*cb_data));

    if (cb_data != NULL)
    {
        cb_data->req_type = req_type;
        cb_data->tfm_req = tfm_req;
        cb_data->request_handle = request_handle;

        (void) SYSTEMUTIL_THR_MutexLock(&f_tfm_cb_list_mutex);
        list_add_tail(&f_tfm_cb_list, cb_data);
        (void) SYSTEMUTIL_THR_MutexUnlock(&f_tfm_cb_list_mutex);
        (void)sem_post(&f_tfm_cb_sem);

        ret_status = UMS_TFM_STATUS_OK;
    }
    else
    {
        DBG(("Failed to allocate memory for callback data\n"));
    }

    return ret_status;
}

static void FreeTransformStatusArrayCB(void *response_data_array,
                                       uint32_t num_elements)
{
    uint32_t indx = 0u;
    uint32_t obj_id_indx = 0u;
    struct UMS_TFM_TransformStatus *tfm_status_array =
            (struct UMS_TFM_TransformStatus *)response_data_array;

    if (NULL != tfm_status_array)
    {
        for (indx = 0u; indx < num_elements; indx++)
        {
            if (NULL != tfm_status_array[indx].transform_task_id)
            {
                free(tfm_status_array[indx].transform_task_id);
                tfm_status_array[indx].transform_task_id = NULL;
            }

            if (NULL != tfm_status_array[indx].transform_task_progress_message)
            {
                free(tfm_status_array[indx].transform_task_progress_message);
                tfm_status_array[indx].transform_task_progress_message = NULL;
            }

            if (NULL != tfm_status_array[indx].result_object_ids)
            {
                for (obj_id_indx = 0u; obj_id_indx < tfm_status_array[indx].num_result_obj_ids; obj_id_indx++)
                {
                    if (tfm_status_array[indx].result_object_ids[obj_id_indx] != NULL)
                    {
                        free(tfm_status_array[indx].result_object_ids[obj_id_indx]);
                    }
                }
                free(tfm_status_array[indx].result_object_ids);
                tfm_status_array[indx].result_object_ids = NULL;
            }
        }
        free(tfm_status_array);
    }
    return;
}

static void FreeTransformListCB(void *response_data)
{
    uint32_t indx = 0u;
    uint32_t allowed_value_indx = 0u;
    uint32_t allowed_range_indx = 0u;
    uint32_t num_allowed_values = 0u;
    struct UMS_TFM_ValueListParam *allowed_value_param = NULL;
    struct UMS_TFM_ValueRangeParam *allowed_range_param = NULL;
    struct UMS_TFM_Transfm *transform = NULL;

    struct UMS_TFM_TransformList *transform_list =
                    (struct UMS_TFM_TransformList *)response_data;

    if (NULL != transform_list)
    {
        for (indx = 0u; indx < transform_list->num_transform_list_entries; indx++)
        {
            transform = &(transform_list->transform_list[indx]);
            if (NULL != transform->name)
            {
                free(transform->name);
                transform->name = NULL;
            }

            if (NULL != transform->friendly_name)
            {
                free(transform->friendly_name);
                transform->friendly_name = NULL;
            }

            for (allowed_value_indx = 0u; allowed_value_indx < transform->num_list_params;
                 allowed_value_indx++)
            {
                allowed_value_param = &(transform->list_param_array[allowed_value_indx]);
                if (allowed_value_param->param_name != NULL)
                {
                    free(allowed_value_param->param_name);
                    allowed_value_param->param_name = NULL;
                }
                if (allowed_value_param->unit != NULL)
                {
                    free(allowed_value_param->unit);
                    allowed_value_param->unit = NULL;
                }
                if (allowed_value_param->default_value != NULL)
                {
                    free(allowed_value_param->default_value);
                    allowed_value_param->default_value = NULL;
                }
                if (allowed_value_param->scale != NULL)
                {
                    free(allowed_value_param->scale);
                    allowed_value_param->scale = NULL;
                }


                for (num_allowed_values = 0u; num_allowed_values < allowed_value_param->num_allowed_values;
                     num_allowed_values++)
                {
                    if (NULL != allowed_value_param->allowed_value_array[num_allowed_values])
                    {
                        free(allowed_value_param->allowed_value_array[num_allowed_values]);
                        allowed_value_param->allowed_value_array[num_allowed_values] = NULL;
                    }
                }

                if (NULL != allowed_value_param->allowed_value_array)
                {
                    free(allowed_value_param->allowed_value_array);
                    allowed_value_param->allowed_value_array = NULL;
                }
            }

            for (allowed_range_indx = 0u; allowed_range_indx < transform->num_range_params;
                 allowed_range_indx++)
            {
                allowed_range_param = &(transform->range_param_array[allowed_range_indx]);
                if (NULL != allowed_range_param->param_name)
                {
                    free(allowed_range_param->param_name);
                    allowed_range_param->param_name = NULL;
                }
                if (NULL != allowed_range_param->unit)
                {
                    free(allowed_range_param->unit);
                    allowed_range_param->unit = NULL;
                }
                if (NULL != allowed_range_param->scale)
                {
                    free(allowed_range_param->scale);
                    allowed_range_param->scale = NULL;
                }
                if (NULL != allowed_range_param->minimum)
                {
                    free(allowed_range_param->minimum);
                    allowed_range_param->minimum = NULL;
                }
                if (NULL != allowed_range_param->maximum)
                {
                    free(allowed_range_param->maximum);
                    allowed_range_param->maximum = NULL;
                }
                if (NULL != allowed_range_param->step)
                {
                    free(allowed_range_param->step);
                    allowed_range_param->step = NULL;
                }
                if (NULL != allowed_range_param->default_value)
                {
                    free(allowed_range_param->default_value);
                    allowed_range_param->default_value = NULL;
                }

            }
        }
        free(transform_list->transform_list);
        free(transform_list);
    }
    return;
}

static void FreeTfmResultObjectList(struct UMS_TFM_TransfmObject *object_array,
                                    uint32_t num_objects)
{
    unsigned long indx = 0u;
    struct UMS_TFM_TransfmObject *object = NULL;

    if (NULL != object_array)
    {
        for(indx = 0u; indx < num_objects; indx++)
        {
            object = &object_array[indx];
            if (object->object_id != NULL)
            {
                free(object->object_id);
                object->object_id = NULL;
            }
            if (object->res_id != NULL)
            {
                free(object->res_id);
                object->res_id = NULL;
            }
            if (object->result_object_id != NULL)
            {
                free(object->result_object_id);
                object->result_object_id = NULL;
            }
            if (object->result_res_id != NULL)
            {
                free(object->result_res_id);
                object->result_res_id = NULL;
            }
        }
    }
    return;
}

static void FreeTransformTaskResultResp(void *response_data)
{
    struct UMS_TFM_TransformTaskResult *transform_result =
                    (struct UMS_TFM_TransformTaskResult *)response_data;

    if (NULL != transform_result->transform_task_id)
    {
        free(transform_result->transform_task_id);
        transform_result->transform_task_id = NULL;
    }

    if (NULL != transform_result->transform_task_progress_message)
    {
        free(transform_result->transform_task_progress_message);
        transform_result->transform_task_progress_message = NULL;
    }

    if (NULL != transform_result->object_array)
    {
        FreeTfmResultObjectList(transform_result->object_array,
                                transform_result->num_objects);
        free(transform_result->object_array);
        transform_result->object_array = NULL;
    }
    return;
}

static bool RetrieveTransformList(struct UMS_TFM_Transfm **tfms_list,
                                  uint32_t *list_len)
{
    bool retval = true;
    struct UMS_TFM_Transfm *transform_list = NULL;
    IXML_Element *transform_list_ele = NULL;
    IXML_NodeList *list = NULL;
    unsigned long len = 0;

    *tfms_list = NULL;
    *list_len = 0u;

    transform_list_ele = ixmlDocument_getElementById(f_test_db_info.database_doc,
                                                     U("transforms_list"));

    NULL_VALIDATION(transform_list_ele, retval);

    if (retval == true)
    {
        list = ixmlElement_getElementsByTagName(transform_list_ele,
                                                    U("transform"));
        if (NULL != list)
        {
            len = ixmlNodeList_length(list);
            transform_list = calloc(len, sizeof(*transform_list));
            if (NULL == transform_list)
            {
                DBG(("Memory allocation failed !!"));
            }
            else
            {
                unsigned long indx = 0u;
                IXML_Node *node = NULL;
                for (indx = 0u; ((indx < len) && (retval == true)); indx++)
                {
                    node = ixmlNodeList_item(list, indx);
                    retval = RetrieveTransformInfo(node,
                                                   &transform_list[indx]);
                }

                if (retval == true)
                {
                    *tfms_list = transform_list;
                    *list_len = len;
                }
                else
                {
                    struct UMS_TFM_TransformList temp_resp;
                    temp_resp.num_transform_list_entries = len;
                    temp_resp.transform_list = transform_list;

                    FreeTransformListCB(&temp_resp);
                    free(transform_list);
                }
            }
        }
    }

    return retval;
}

static bool RetrieveTfmObjects(IXML_Node *tfm_object_list_node,
                               struct UMS_TFM_TransformTaskResult *tfm_result)
{
    IXML_NodeList *tfm_obj_list = NULL;
    IXML_Node *tfm_object = NULL;
    unsigned long len = 0u;
    unsigned long indx = 0u;
    bool retval = true;
    const DOMString temp_str = NULL;
    struct UMS_TFM_TransfmObject *tfm_result_obj = NULL;

    tfm_obj_list = ixmlElement_getElementsByTagName((IXML_Element *)tfm_object_list_node,
                                                    U("transformObject"));
    NULL_VALIDATION(tfm_obj_list, retval);

    if (retval == true)
    {
        len = ixmlNodeList_length(tfm_obj_list);
        tfm_result->object_array = calloc(len, sizeof(*tfm_result->object_array));
        NULL_VALIDATION(tfm_result->object_array, retval);

        if (retval == true)
        {
            for (indx = 0u; ((indx < len) && (retval == true)); indx++)
            {
                tfm_result_obj = &(tfm_result->object_array[indx]);
                tfm_object = ixmlNodeList_item(tfm_obj_list, indx);
                temp_str = ixmlElement_getAttribute((IXML_Element *)tfm_object, U("objectID"));
                if (NULL != temp_str)
                {
                    tfm_result_obj->object_id = mock_tfm_Strdup(temp_str);
                    NULL_VALIDATION(tfm_result_obj->object_id, retval);
                }

                if (retval == true)
                {
                    temp_str = ixmlElement_getAttribute((IXML_Element *)tfm_object,
                                                        U("resID"));
                    if (NULL != temp_str)
                    {
                        tfm_result_obj->res_id = mock_tfm_Strdup(temp_str);
                        NULL_VALIDATION(tfm_result_obj->res_id, retval);
                    }
                }

                if (retval == true)
                {
                    temp_str = ixmlElement_getAttribute((IXML_Element *)tfm_object,
                                                        U("status"));
                    if (NULL != temp_str)
                    {
                        tfm_result_obj->state = MapTfmObjectState((const char *)temp_str);
                    }
                }

                if (retval == true)
                {
                    temp_str = ixmlElement_getAttribute((IXML_Element *)tfm_object,
                                                        U("errorReason"));
                    if (NULL != temp_str)
                    {
                        tfm_result_obj->error_reason = MapTfmErrReason((const char *)temp_str);
                    }
                }

                if (retval == true)
                {
                    temp_str = ixmlElement_getAttribute((IXML_Element *)tfm_object,
                                                        U("resultObjectID"));
                    if (NULL != temp_str)
                    {
                        tfm_result_obj->result_object_id = mock_tfm_Strdup(temp_str);
                        NULL_VALIDATION(tfm_result_obj->result_object_id, retval);
                    }
                }

                if (retval == true)
                {
                    temp_str = ixmlElement_getAttribute((IXML_Element *)tfm_object,
                                                        U("resultResID"));
                    if (NULL != temp_str)
                    {
                        tfm_result_obj->result_res_id = mock_tfm_Strdup(temp_str);
                        NULL_VALIDATION(tfm_result_obj->result_res_id, retval);
                    }
                }

                if (retval == true)
                {
                    temp_str = ixmlElement_getAttribute((IXML_Element *)tfm_object,
                                                        U("resultLength"));
                    if (NULL != temp_str)
                    {
                        XML_parseXuint64(temp_str, &tfm_result_obj->result_length);
                    }
                }

                if (retval == true)
                {
                    temp_str = ixmlElement_getAttribute((IXML_Element *)tfm_object,
                                                        U("resultPercentage"));
                    if (NULL != temp_str)
                    {
                        tfm_result_obj->result_percentage = strtoul((const char *)temp_str,
                                                                    NULL, 10);
                    }
                }
            }

            if (retval != true)
            {
                FreeTfmResultObjectList(tfm_result->object_array, len);
                free(tfm_result->object_array);
                tfm_result->object_array = NULL;
            }
            else
            {
                tfm_result->num_objects = len;
            }
        }
        ixmlNodeList_free(tfm_obj_list);
    }

    return retval;
}

static bool RetrieveTfmTaskResult(struct UMS_TFM_TransformTaskResult **result)
{
    bool retval = true;
    struct UMS_TFM_TransformTaskResult *tfm_result = NULL;
    IXML_Element *transform_res_ele = NULL;
    IXML_NodeList *list = NULL;
    IXML_Node *node = NULL;
    const char *temp_str = NULL;

    *result = NULL;

    transform_res_ele = ixmlDocument_getElementById(f_test_db_info.database_doc,
                                                     U("transform_task_result"));

    NULL_VALIDATION(transform_res_ele, retval);

    if (retval == true)
    {
        tfm_result = calloc(1, sizeof(*tfm_result));
        NULL_VALIDATION(tfm_result, retval);

        if (retval == true)
        {
            tfm_result->transform_task_id = mock_tfm_Strdup(
                                               (UMS_String)TH_XML_NodeGetChildElementValue(
                                               (IXML_Node *) transform_res_ele,
                                               (const char *)"transformTaskID"));

            NULL_VALIDATION(tfm_result->transform_task_id, retval);
        }

        if (retval == true)
        {
            tfm_result->transform_task_state = MapTransformStateStringToVal(
                                                TH_XML_NodeGetChildElementValue(
                                               (IXML_Node *) transform_res_ele,
                                               (const char *)"transformTaskState"));

            tfm_result->transform_task_progress_message = mock_tfm_Strdup(
                                                (UMS_String)TH_XML_NodeGetChildElementValue(
                                               (IXML_Node *) transform_res_ele,
                                               (const char *)"transformTaskProgressMessage"));

            temp_str = TH_XML_NodeGetChildElementValue(
                                               (IXML_Node *) transform_res_ele,
                                               (const char *)"transformTaskPercentage");

            if (NULL != temp_str)
            {
                tfm_result->transform_task_percentage = strtoul(temp_str, NULL, 10);
            }
        }

        if (retval == true)
        {
            list = ixmlElement_getElementsByTagName(transform_res_ele,
                                                    U("transformObjectList"));
            if (NULL != list)
            {
                node = ixmlNodeList_item(list, 0u);
                retval = RetrieveTfmObjects(node, tfm_result);

                if (retval == true)
                {
                    *result = tfm_result;
                }
                ixmlNodeList_free(list);
            }
        }
    }

    if (retval != true)
    {
        if (NULL != tfm_result)
        {
            free(tfm_result);
        }
    }

    return retval;
}

static bool RetrieveTransformStatusList(struct tfm_status_list_resp *tfm_status_list)
{
    IXML_NodeList *transform_node_list = NULL;
    IXML_Element *transform_list_ele = NULL;
    IXML_Node *transform_node = NULL;
    uint32_t len = 0u;
    uint32_t indx = 0u;
    bool retval = true;

    transform_list_ele = ixmlDocument_getElementById(f_test_db_info.database_doc,
                                                     U("transform_status_list"));

    NULL_VALIDATION(transform_list_ele, retval);

    if (retval == true)
    {
        transform_node_list = ixmlElement_getElementsByTagName(transform_list_ele,
                                                               U("transform"));
        if (NULL != transform_node_list)
        {
            len = ixmlNodeList_length(transform_node_list);
            tfm_status_list->status_array = (struct UMS_TFM_TransformStatus*)calloc((size_t)len,
                                                       sizeof(struct UMS_TFM_TransformStatus));

            NULL_VALIDATION(tfm_status_list->status_array, retval);
            if (retval == true)
            {
                for (indx = 0u; ((indx < len) && (retval == true)) ; indx++)
                {
                    transform_node = ixmlNodeList_item(transform_node_list,
                                                       indx);

                    retval = GetTransformStatusParams(transform_node,
                                                      &tfm_status_list->status_array[indx]);
                }
            }
        }

        if (retval == true)
        {
            tfm_status_list->num_statuses = len;
            tfm_status_list->free_cb = FreeTransformStatusArrayCB;
        }
        else
        {
            FreeTransformStatusArrayCB(tfm_status_list->status_array,
                                       tfm_status_list->num_statuses);
        }
    }

    return retval;
}

static SYSTEM_STATUS TFM_GetAllowedTransfms(const struct UMS_TFM_ResourceDesc *resource,
                                            void *request_handle)
{
    SYSTEM_STATUS status = f_cbs_ret_status.get_allowed_transforms_status;
    IXML_Element *tfm_args_ele;
    IXML_Document *doc;
    bool retval = false;
    struct UMS_TFM_TransformList *action_resp = NULL;
    union tfm_response resp;
    struct transform_list_resp tfm_list_resp;
    uint32_t len = 0u;
    struct UMS_TFM_Transfm *transform_list = NULL;

    if (status == UMS_TFM_STATUS_OK)
    {
        status = UMS_TFM_STATUS_FAILED;
        doc = ixmlDocument_createDocument();
        if (doc != NULL)
        {
            tfm_args_ele = TH_XML_AppendNewChildElement((IXML_Node *)doc,
                                                         "GetAllowedTransformsArgs");

            if (tfm_args_ele != NULL)
            {
                retval = TH_XML_AppendChildElementAndTextNode((IXML_Node *)tfm_args_ele,
                                    "res_id",
                                    (const char *)resource->res_id);
            }

            if (retval == true)
            {
                retval = RetrieveTransformList(&transform_list, &len);
                if (retval == true)
                {
                    action_resp = calloc(1, sizeof(*action_resp));
                    if (NULL != action_resp)
                    {
                        action_resp->num_transform_list_entries = len;
                        action_resp->transform_list = transform_list;

                        tfm_list_resp.transform_list = action_resp;
                        tfm_list_resp.free_cb = FreeTransformListCB;
                    }
                    else
                    {
                        DBG(("Memory allocation failed !!!"));
                        retval = false;
                    }
                }
            }

            if (retval == true)
            {
                memcpy(&resp, &tfm_list_resp, sizeof(tfm_list_resp));

                mock_tfm_set_exp_resp(&resp, 0);

                status = post_tfm_callback(GET_ALLOWED_TRANSFORMS, doc,
                                           request_handle);

                if(status != UMS_TFM_STATUS_OK)
                {
                    DBG(("get_allowed_transforms callback failed\n"));
                    ixmlDocument_free(doc);
                    FreeTransformListCB(tfm_list_resp.transform_list);
                }
            }
        }
    }
    else if (f_exp_tfm_cb_err_code != 0)
    {
        mock_tfm_set_exp_resp(NULL, f_exp_tfm_cb_err_code);

        status = post_tfm_callback(GET_ALLOWED_TRANSFORMS, NULL,
                                   request_handle);
    }
    else
    {

    }

    return status;
}

static SYSTEM_STATUS TFM_GetAllAvailTransfms(void *request_handle)
{
    SYSTEM_STATUS status = f_cbs_ret_status.get_all_available_status;
    bool retval = true;
    struct UMS_TFM_TransformList *action_resp = NULL;
    struct UMS_TFM_Transfm *transform_list = NULL;
    union tfm_response resp;
    struct transform_list_resp tfm_list_resp;
    uint32_t len = 0u;

    memset(&resp, 0, sizeof(resp));
    memset(&tfm_list_resp, 0, sizeof(tfm_list_resp));

    if (status == UMS_TFM_STATUS_OK)
    {
        retval = RetrieveTransformList(&transform_list, &len);
        if (retval == true)
        {
            action_resp = calloc(1, sizeof(*action_resp));
            if (NULL != action_resp)
            {
                action_resp->num_transform_list_entries = len;
                action_resp->transform_list = transform_list;

                tfm_list_resp.transform_list = action_resp;
                tfm_list_resp.free_cb = FreeTransformListCB;
            }
            else
            {
                DBG(("Memory allocation failed !!!"));
                retval = false;
            }
        }

        if (retval == true)
        {
            memcpy(&resp, &tfm_list_resp, sizeof(tfm_list_resp));

            mock_tfm_set_exp_resp(&resp, 0);

            status = post_tfm_callback(GET_ALL_AVAIL_TRANSFORMS, NULL,
                                       request_handle);
        }
    }
    else if (f_exp_tfm_cb_err_code != 0)
    {
        mock_tfm_set_exp_resp(NULL, f_exp_tfm_cb_err_code);

        status = post_tfm_callback(GET_ALL_AVAIL_TRANSFORMS, NULL,
                                   request_handle);
    }
    else
    {

    }

    return status;
}

static SYSTEM_STATUS TFM_StartTransfmTask(const struct UMS_TFM_ResourceDesc *resource_array,
                                          uint32_t num_resources,
                                          const struct UMS_TFM_Setting *settings,
                                          bool overwrite,
                                          bool rollback,
                                          void *request_handle)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.start_transform_task_status;
    IXML_Element *start_tfm_args_ele;
    IXML_Document *doc;
    bool ret = false;

    if(ret_status == UMS_TFM_STATUS_OK)
    {
        ret_status = UMS_TFM_STATUS_FAILED;
        doc = ixmlDocument_createDocument();

        if (doc != NULL)
        {
            start_tfm_args_ele = TH_XML_AppendNewChildElement((IXML_Node *)doc,
                                                              "StartTransformTaskArgs");

            if (start_tfm_args_ele != NULL)
            {
                ret = AppendResList(resource_array,
                                 num_resources,
                                 start_tfm_args_ele);
            }

            if(ret == true)
            {
                ret = TH_XML_AppendChildElementAndTextNode((IXML_Node *)start_tfm_args_ele,
                                    "transform_name",
                                    (const char *)settings->transform_name);
            }

            if(ret == true)
            {
                ret = AppendParamList(settings->param_array,
                                      settings->num_params,
                                      start_tfm_args_ele);
            }

            if(ret == true)
            {
                const char *flag;
                flag = (overwrite == true) ? "1" : "0";

                ret = TH_XML_AppendChildElementAndTextNode((IXML_Node *)start_tfm_args_ele,
                                    "overwrite",
                                    flag);

                if(ret == true)
                {
                    flag = (rollback == true) ? "1" : "0";

                    ret = TH_XML_AppendChildElementAndTextNode((IXML_Node *)start_tfm_args_ele,
                                        "rollback",
                                        flag);
                }
            }

            if(ret == true)
            {
                ret_status = post_tfm_callback(START_TRANSFORM_TASK, doc,
                                               request_handle);

            }

            if(ret_status != UMS_TFM_STATUS_OK)
            {
                DBG(("start_transform_task failed\n"));
                ixmlDocument_free(doc);
            }
        }
    }

    return ret_status;
}

static SYSTEM_STATUS TFM_CancelTransfmTask(const UMS_String transform_task_id,
                                           void *request_handle)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.cancel_transform_task_status;
    IXML_Element *cancel_tfm_args_ele;
    IXML_Document *doc;
    bool ret = true;

    if (ret_status == UMS_TFM_STATUS_OK)
    {
        ret_status = UMS_TFM_STATUS_FAILED;
        doc = ixmlDocument_createDocument();

        if (doc != NULL)
        {
            cancel_tfm_args_ele = TH_XML_AppendNewChildElement((IXML_Node *)doc,
                                                              "CancelTransformTaskArgs");
            if (NULL != cancel_tfm_args_ele)
            {
                ret = TH_XML_AppendChildElementAndTextNode((IXML_Node *)cancel_tfm_args_ele,
                                                           "transform_task_id",
                                                           (const char *)transform_task_id);
            }

            if(ret == true)
            {
                ret_status = post_tfm_callback(CANCEL_TRANSFORM_TASK, doc,
                                               request_handle);

            }

            if(ret_status != UMS_TFM_STATUS_OK)
            {
                DBG(("TFM_CancelTransfmTask failed\n"));
                ixmlDocument_free(doc);
            }
        }
    }


    return ret_status;
}

static SYSTEM_STATUS TFM_GetTransfmTaskResult(const UMS_String transform_task_id,
                                              const struct UMS_TFM_TransfmTaskResultFilter *result_filter,
                                              void *request_handle)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.get_transform_task_result_status;
    bool retval = true;
    struct UMS_TFM_TransformTaskResult *transform_task_result;
    IXML_Document *doc;
    IXML_Element *tfm_args_ele;
    union tfm_response resp;
    struct get_transform_task_result_resp tfm_task_res_resp;

    if (ret_status == UMS_TFM_STATUS_OK)
    {
        ret_status = UMS_TFM_STATUS_FAILED;
        doc = ixmlDocument_createDocument();
        if (doc != NULL)
        {
            tfm_args_ele = TH_XML_AppendNewChildElement((IXML_Node *)doc,
                                                         "GetTransformTaskResultArgs");

            if (tfm_args_ele != NULL)
            {
                retval = TH_XML_AppendChildElementAndTextNode((IXML_Node *)tfm_args_ele,
                                    "transform_task_id",
                                    (const char *)transform_task_id);

                if (retval == true)
                {
                    const char *flag;
                    flag = (result_filter->active == true) ? "1" : "0";

                    retval = TH_XML_AppendChildElementAndTextNode((IXML_Node *)tfm_args_ele,
                                        "active",
                                        flag);

                    if(retval == true)
                    {
                        flag = (result_filter->completed == true) ? "1" : "0";

                        retval = TH_XML_AppendChildElementAndTextNode((IXML_Node *)tfm_args_ele,
                                            "completed",
                                            flag);
                    }

                    if(retval == true)
                    {
                        flag = (result_filter->pending == true) ? "1" : "0";

                        retval = TH_XML_AppendChildElementAndTextNode((IXML_Node *)tfm_args_ele,
                                            "pending",
                                            flag);
                    }

                    if(retval == true)
                    {
                        flag = (result_filter->error == true) ? "1" : "0";

                        retval = TH_XML_AppendChildElementAndTextNode((IXML_Node *)tfm_args_ele,
                                            "error",
                                            flag);
                    }
                }

                if (retval == true)
                {
                    retval = RetrieveTfmTaskResult(&transform_task_result);
                    if (retval == true)
                    {
                        tfm_task_res_resp.transform_task_result = transform_task_result;
                        tfm_task_res_resp.free_cb = FreeTransformTaskResultResp;

                        memcpy(&resp, &tfm_task_res_resp, sizeof(tfm_task_res_resp));

                        mock_tfm_set_exp_resp(&resp, 0);

                        ret_status = post_tfm_callback(GET_TRANSFORM_TASK_RESULT, doc,
                                                       request_handle);

                        if(ret_status != UMS_TFM_STATUS_OK)
                        {
                            DBG(("post_tfm_callback failed\n"));
                            ixmlDocument_free(doc);
                            FreeTransformTaskResultResp(tfm_task_res_resp.transform_task_result);
                        }
                    }
                }
                else
                {
                    ixmlDocument_free(doc);
                }
            }
        }

    }
    else if (f_exp_tfm_cb_err_code != 0)
    {
        mock_tfm_set_exp_resp(NULL, f_exp_tfm_cb_err_code);

        ret_status = post_tfm_callback(GET_TRANSFORM_TASK_RESULT, NULL,
                                       request_handle);
    }
    else
    {

    }

    return ret_status;
}

static SYSTEM_STATUS TFM_GetTransfms(const UMS_String transform_task_id,
                                     void *request_handle)
{
    return UMS_TFM_STATUS_FAILED;
}

static SYSTEM_STATUS TFM_GetCurTransfmStList(void *request_handle)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.get_curr_transformstatus_list_status;
    union tfm_response resp;
    struct tfm_status_list_resp curr_tfm_status_list;
    bool retval = true;

    memset(&resp, 0, sizeof(resp));
    memset(&curr_tfm_status_list, 0, sizeof(curr_tfm_status_list));

    if(ret_status == UMS_TFM_STATUS_OK)
    {
        retval = RetrieveTransformStatusList(&curr_tfm_status_list);

        if (retval == true)
        {
            memcpy(&resp, &curr_tfm_status_list, sizeof(curr_tfm_status_list));

            mock_tfm_set_exp_resp(&resp, 0);

            ret_status = post_tfm_callback(GET_CUR_TRANSFORM_STATUS_LIST, NULL,
                                           request_handle);
        }
    }
    else if (f_exp_tfm_cb_err_code != 0)
    {
        mock_tfm_set_exp_resp(NULL, f_exp_tfm_cb_err_code);

        ret_status = post_tfm_callback(GET_CUR_TRANSFORM_STATUS_LIST, NULL,
                                       request_handle);
    }
    else
    {

    }

    return ret_status;
}

static SYSTEM_STATUS TFM_GetTransfmStatus(void *request_handle,
                                          struct UMS_TFM_TransformStatus **transfm_status_array,
                                          uint32_t *num_status_entries)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.get_transform_status_status;
    union tfm_response resp;
    struct tfm_status_list_resp tfm_status_list;
    bool retval = true;

    memset(&resp, 0, sizeof(resp));
    memset(&tfm_status_list, 0, sizeof(tfm_status_list));

    if(ret_status == UMS_TFM_STATUS_OK)
    {
        retval = RetrieveTransformStatusList(&tfm_status_list);

        if (retval == true)
        {
            *transfm_status_array = tfm_status_list.status_array;
            *num_status_entries = tfm_status_list.num_statuses;
        }
    }

    return ret_status;
}

static SYSTEM_STATUS TFM_FreeTransfmStatus(void *request_handle,
                                           struct UMS_TFM_TransformStatus *transfm_status_array,
                                           uint32_t num_status_entries)
{
    FreeTransformStatusArrayCB(transfm_status_array, num_status_entries);
    return UMS_TFM_STATUS_OK;
}

static SYSTEM_STATUS TFM_GetTransformTaskPos(const UMS_String transform_task_id,
                                             void *request_handle)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.get_transform_task_pos_status;
    IXML_Element *get_tfm_pos_args_ele;
    IXML_Document *doc;
    bool ret = true;

    if (ret_status == UMS_TFM_STATUS_OK)
    {
        ret_status = UMS_TFM_STATUS_FAILED;
        doc = ixmlDocument_createDocument();

        if (doc != NULL)
        {
            get_tfm_pos_args_ele = TH_XML_AppendNewChildElement((IXML_Node *)doc,
                                                                "X_NDS_GetTransformTaskPosArgs");
            if (NULL != get_tfm_pos_args_ele)
            {
                ret = TH_XML_AppendChildElementAndTextNode((IXML_Node *)get_tfm_pos_args_ele,
                                                           "transform_task_id",
                                                           (const char *)transform_task_id);
            }

            if(ret == true)
            {
                ret_status = post_tfm_callback(GET_TRANSFORM_TASK_POSITION, doc,
                                           request_handle);

            }

            if(ret_status != UMS_TFM_STATUS_OK)
            {
                    DBG(("TFM_GetTransformTaskPos failed\n"));
                    ixmlDocument_free(doc);
            }
        }
    }
    else if (f_exp_tfm_cb_err_code != 0)
    {
        mock_tfm_set_exp_resp(NULL, f_exp_tfm_cb_err_code);

        ret_status = post_tfm_callback(GET_TRANSFORM_TASK_POSITION, NULL,
                                       request_handle);
    }
    else
    {

    }

    return ret_status;
}


static SYSTEM_STATUS TFM_SetTransformTaskPos(const UMS_String transform_task_id,
                                             uint32_t queue_position,
                                             void *request_handle)
{
    SYSTEM_STATUS ret_status = f_cbs_ret_status.set_transform_task_pos_status;
    IXML_Element *set_tfm_pos_args_ele;
    IXML_Document *doc;
    bool ret = true;
    char position[STR_FORMATTED_UINT_STORAGE] = { "-1" };

    (void) snprintf((char *)position, sizeof(position), "%u", queue_position);

    if (ret_status == UMS_TFM_STATUS_OK)
    {
        ret_status = UMS_TFM_STATUS_FAILED;
        doc = ixmlDocument_createDocument();

        if (doc != NULL)
        {
            set_tfm_pos_args_ele = TH_XML_AppendNewChildElement((IXML_Node *)doc,
                                                                "X_NDS_SetTransformTaskPosArgs");
            if (NULL != set_tfm_pos_args_ele)
            {
                ret = TH_XML_AppendChildElementAndTextNode((IXML_Node *)set_tfm_pos_args_ele,
                                                           "transform_task_id",
                                                           (const char *)transform_task_id);

                if (ret == true)
                {
                    ret = TH_XML_AppendChildElementAndTextNode((IXML_Node *)set_tfm_pos_args_ele,
                                                                "queue_position",
                                                                position);
                }
            }

            if(ret == true)
            {
                mock_tfm_set_exp_resp(NULL, 0);

                ret_status = post_tfm_callback(SET_TRANSFORM_TASK_POSITION, doc,
                                               request_handle);

            }

            if(ret_status != UMS_TFM_STATUS_OK)
            {
                DBG(("TFM_SetTransformTaskPos failed\n"));
                ixmlDocument_free(doc);
            }
        }
    }
    else if (f_exp_tfm_cb_err_code != 0)
    {
        mock_tfm_set_exp_resp(NULL, f_exp_tfm_cb_err_code);

        ret_status = post_tfm_callback(SET_TRANSFORM_TASK_POSITION, NULL,
                                       request_handle);
    }
    else
    {

    }

    return ret_status;
}


/* This function is run in a separate thread and handles the Transform callbacks to UMS. */
static void *tfm_cb_thread(void *arg)
{
    bool running = true;
    SYSTEM_STATUS status;

    NON_CONST(arg);

    DBG(("TFM mock callback thread starting\n"));

    while (running)
    {
        struct tfm_callback_data *cb_data;

        /* Wait for a callback request */
        (void)sem_wait(&f_tfm_cb_sem);

        (void) SYSTEMUTIL_THR_MutexLock(&f_tfm_cb_list_mutex);
        cb_data = list_pop_head(&f_tfm_cb_list);
        (void) SYSTEMUTIL_THR_MutexUnlock(&f_tfm_cb_list_mutex);

        if (cb_data == NULL) /* called from trem_tfm_mock */
        {
            running = false; /* exit running loop and end the thread */
        }
        else
        {
            if((f_exp_tfm_req.args != NULL) && (cb_data->tfm_req != NULL))
            {
                /* check we've got the expected transform request arguments from UMS */
                if (compareNodes_debug(f_exp_tfm_req.test_suite,
                                       f_exp_tfm_req.test_name,
                                       (IXML_Node *)cb_data->tfm_req,
                                       (IXML_Node *)f_exp_tfm_req.args) != 0)
                {
                    CU_FAIL("compareNodes(result_node, expected) != 0");
                    DBG(("compareNodes(result_node, expected) != 0"
                         "for TFM request in test %s\\%s\n",
                         f_exp_tfm_req.test_suite, f_exp_tfm_req.test_name));
                }

                ixmlDocument_free(cb_data->tfm_req);
                ixmlDocument_free(f_exp_tfm_req.args);
                f_exp_tfm_req.args = NULL;
            }

            switch(cb_data->req_type)
            {
                case START_TRANSFORM_TASK:
                {
                    status = UMS_TFM_StartTransfmTaskResp(cb_data->request_handle,
                                                          f_exp_tfm_resp.resp.start_transform_task.transform_task_id,
                                                          f_exp_tfm_resp.upnp_error_code);

                    CU_ASSERT_EQUAL(status, UMS_TFM_STATUS_OK);

                    if(NULL != f_exp_tfm_resp.resp.start_transform_task.transform_task_id)
                    {
                        free(f_exp_tfm_resp.resp.start_transform_task.transform_task_id);
                        f_exp_tfm_resp.resp.start_transform_task.transform_task_id = NULL;
                    }
                }
                break;

                case GET_CUR_TRANSFORM_STATUS_LIST:
                {
                    status = UMS_TFM_GetCurTransfmStListResp(cb_data->request_handle,
                                                             f_exp_tfm_resp.resp.curr_tfm_status_list.status_array,
                                                             f_exp_tfm_resp.resp.curr_tfm_status_list.num_statuses,
                                                             f_exp_tfm_resp.resp.curr_tfm_status_list.free_cb,
                                                             f_exp_tfm_resp.upnp_error_code);

                    CU_ASSERT_EQUAL(status, UMS_TFM_STATUS_OK);
                }
                break;

                case GET_ALL_AVAIL_TRANSFORMS:
                {
                    status = UMS_TFM_GetAllAvailTransfmsResp(cb_data->request_handle,
                                                             f_exp_tfm_resp.resp.transform_list.transform_list,
                                                             f_exp_tfm_resp.resp.transform_list.free_cb,
                                                             f_exp_tfm_resp.upnp_error_code);

                    CU_ASSERT_EQUAL(status, UMS_TFM_STATUS_OK);
                }
                break;

                case GET_ALLOWED_TRANSFORMS:
                {
                    status = UMS_TFM_GetAllowedTransfmsResp(cb_data->request_handle,
                                                            f_exp_tfm_resp.resp.transform_list.transform_list,
                                                            f_exp_tfm_resp.resp.transform_list.free_cb,
                                                            f_exp_tfm_resp.upnp_error_code);

                    CU_ASSERT_EQUAL(status, UMS_TFM_STATUS_OK);
                }
                break;

                case CANCEL_TRANSFORM_TASK:
                {
                    status = UMS_TFM_CancelTransfmTaskResp(cb_data->request_handle,
                                                           f_exp_tfm_resp.upnp_error_code);
                    CU_ASSERT_EQUAL(status, UMS_TFM_STATUS_OK);
                }
                break;

                case GET_TRANSFORM_TASK_RESULT:
                {
                    status = UMS_TFM_GetTransfmTaskResultResp(cb_data->request_handle,
                                                              f_exp_tfm_resp.resp.get_tfm_task_result.transform_task_result,
                                                              f_exp_tfm_resp.resp.get_tfm_task_result.free_cb,
                                                              f_exp_tfm_resp.upnp_error_code);

                    CU_ASSERT_EQUAL(status, UMS_TFM_STATUS_OK);
                }
                break;

                case GET_TRANSFORM_TASK_POSITION:
                {
                    status = UMS_TFM_GetTransfmTaskQueuePositionResp(cb_data->request_handle,
                                                                     f_exp_tfm_resp.resp.get_tfm_task_pos.queue_position,
                                                                     f_exp_tfm_resp.resp.get_tfm_task_pos.queue_size,
                                                                     f_exp_tfm_resp.upnp_error_code);

                    CU_ASSERT_EQUAL(status, UMS_TFM_STATUS_OK);
                }
                break;

                case SET_TRANSFORM_TASK_POSITION:
                {
                    status = UMS_TFM_SetTransfmTaskQueuePositionResp(cb_data->request_handle,
                                                                     f_exp_tfm_resp.upnp_error_code);

                    CU_ASSERT_EQUAL(status, UMS_TFM_STATUS_OK);
                }
                break;

                default:
                    DBG(("Unrecognised Request type %d\n", cb_data->req_type));
                    break;
            }

            free(cb_data);
        }
    }

    DBG(("TFM mock callback thread stopping\n"));

    return NULL;
}

void mock_tfm_gettransform_callbacks(struct UMS_TFM_Callbacks *cbs)
{
    if(NULL != cbs)
    {
        cbs->get_allowed_transfms = TFM_GetAllowedTransfms;
        cbs->get_all_avail_transfm = TFM_GetAllAvailTransfms;
        cbs->start_transfm_task = TFM_StartTransfmTask;
        cbs->cancel_transfm_task = TFM_CancelTransfmTask;
        cbs->get_transfm_task_result = TFM_GetTransfmTaskResult;
        cbs->get_transfms = TFM_GetTransfms;
        cbs->get_cur_transfm_st_list = TFM_GetCurTransfmStList;
        cbs->get_transfm_status = TFM_GetTransfmStatus;
        cbs->free_transfm_status = TFM_FreeTransfmStatus;
        cbs->get_transfm_task_position = TFM_GetTransformTaskPos;
        cbs->set_transfm_task_position = TFM_SetTransformTaskPos;
    }
    else
    {
        DBG(("\n mock_tfm_gettransformcallbacks NULL Input !!\n"));
    }
    return;
}

void mock_tfm_get_cbs_ret_status_ok(struct tfm_cbs_ret_status *cb_status)
{
    cb_status->get_allowed_transforms_status = UMS_TFM_STATUS_OK;
    cb_status->get_all_available_status = UMS_TFM_STATUS_OK;
    cb_status->start_transform_task_status = UMS_TFM_STATUS_OK;
    cb_status->cancel_transform_task_status = UMS_TFM_STATUS_OK;
    cb_status->get_transform_task_result_status = UMS_TFM_STATUS_OK;
    cb_status->get_transforms_status = UMS_TFM_STATUS_OK;
    cb_status->get_curr_transformstatus_list_status = UMS_TFM_STATUS_OK;
    cb_status->get_transform_status_status = UMS_TFM_STATUS_OK;
    cb_status->free_transform_status = UMS_TFM_STATUS_OK;
    cb_status->get_transform_task_pos_status = UMS_TFM_STATUS_OK;
    cb_status->set_transform_task_pos_status = UMS_TFM_STATUS_OK;
}

void mock_tfm_set_cbs_ret_status(struct tfm_cbs_ret_status *cbs_status)
{
    f_cbs_ret_status = *cbs_status;
}


int mock_tfm_set_exp_req(const char *test_suite,
                         const char *test_name,
                         bool set_exp_args)
{
    int err = 0;
    char tfm_req_filename[_POSIX_PATH_MAX];

    f_exp_tfm_req.test_suite = test_suite;
    snprintf(f_exp_tfm_req.test_name, sizeof(f_exp_tfm_req.test_name),
             "%s", test_name);

    if(set_exp_args == true)
    {
        (void)snprintf(tfm_req_filename, sizeof(tfm_req_filename),
                       RESOURCE_ROOT "%s/%s_exp_args.xml", test_suite, test_name);

        err = ixmlLoadDocumentEx(tfm_req_filename, &f_exp_tfm_req.args);

        if (err)
        {
            DBG(("Failed to load XML document: error = %d\n", err));
        }
    }
    return err;
}

/* Set the espected transform action response */
void mock_tfm_set_exp_resp(union tfm_response *resp, int32_t upnp_error_code)
{
    f_exp_tfm_resp.upnp_error_code = upnp_error_code;
    memset(&f_exp_tfm_resp.resp, 0 , sizeof(f_exp_tfm_resp.resp));
    if (NULL != resp)
    {
        memcpy(&f_exp_tfm_resp.resp, resp, sizeof(f_exp_tfm_resp.resp));
    }
}

/* Sets the espected upnp error code for an transform action */
void mock_tfm_set_exp_cb_err_code(int32_t err_code)
{
    f_exp_tfm_cb_err_code = err_code;
}

/* Initialise the Transform mock database */
int init_tfm_mock_db(const char *db_filename)
{
    int retval = 1;

    if (NULL != db_filename)
    {
        f_test_db_info.database_doc = ixmlLoadDocument(db_filename);
        if (f_test_db_info.database_doc == NULL)
        {
            DBG(("Failed to load the database doc\n"));
        }
        else
        {
            retval = 0;
        }
    }

    return retval;
}

/* Terminate the Transform mock database */
int term_tfm_mock_db(void)
{
    int rc = 0;

    if (f_test_db_info.database_doc != NULL)
    {
        ixmlDocument_free(f_test_db_info.database_doc);
    }

    return rc;
}

int init_tfm_mock(void)
{
    int err = 1;

    list_init(&f_tfm_cb_list);

    (void)sem_init(&f_tfm_cb_sem, 0, 0u); /* block until posted */

    f_tfm_cb_thread = thread_start(tfm_cb_thread, NULL);

    if (f_tfm_cb_thread == -1)
    {
        DBG(("Callback thread failed to initialise\n"));
        (void)sem_destroy(&f_tfm_cb_sem);
    }
    else
    {
        err = 0;
    }

    return err;
}

int term_tfm_mock(void)
{
    (void)sem_post(&f_tfm_cb_sem);
    thread_join(f_tfm_cb_thread);

    return 0;
}

