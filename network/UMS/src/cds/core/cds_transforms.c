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
 * File :        cds_transforms.c
 * Description : This file has the implementation of all the CDS transform actions
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ums_diag.h"

#include "systemutil_xml.h"
#include "system_common.h"
#include "systemalarm.h"

#include "ssm_upnp.h"

#include "ums_ixml.h"
#include "ustring.h"
#include "ums_mem.h"
#include "ums_av.h"
#include "ums_cfg.h"
#include "ums_cds_callbacks.h"
#include "ums_upnp_err.h"
#include "ums_tfm.h"
#include "ums_dxml_help.h"
#include "ums_conv.h"
#include "ums_fmt.h"
#include "ums_format.h"
#include "cds_dispatcher_int.h"
#include "cds_dispatcher.h"
#include "cds.h"
#include "cds_version.h"
#include "cds_int_types.h"
#include "cds_transforms.h"
#include "cds_transforms_int.h"
#include "cds_upnp_err.h"
#include "cds_thread.h"
#include "cds_ssm.h"
#include "cds_dxml.h"

#define NS_AV_STRR_SCHEMA_LOC U("urn:schemas-upnp-org:av:strr http://www.upnp.org/schemas/av/strr.xsd")
#define NS_AV_SAT_SCHEMA_LOC  U("urn:schemas-upnp-org:av:sat http://www.upnp.org/schemas/av/sat.xsd")

#define UMS_TFM_TRANSFORM_STATUS_UPDATE_MAX_SIZE    (2048u)

typedef void (*cds_transform_action_handler)(SYSTEMUTIL_XML_Node_t action_request,
                                             SYSTEMUTIL_XML_Node_t action_response,
                                             void *cookie);

struct cds_transform_action_info
{
    const char *action_name;
    cds_transform_action_handler handler;
};

static void HandleStartTransformTask(SYSTEMUTIL_XML_Node_t action_request,
                                     SYSTEMUTIL_XML_Node_t action_response,
                                     void *cookie);
static void HandleGetCurTransformStatusList(SYSTEMUTIL_XML_Node_t action_request,
                                            SYSTEMUTIL_XML_Node_t action_response,
                                            void *cookie);
static void HandleGetAllAvailableTransforms(SYSTEMUTIL_XML_Node_t action_request,
                                            SYSTEMUTIL_XML_Node_t action_response,
                                            void *cookie);
static void HandleGetAllowedTransforms(SYSTEMUTIL_XML_Node_t action_request,
                                       SYSTEMUTIL_XML_Node_t action_response,
                                       void *cookie);
static void HandleCancelTransformTask(SYSTEMUTIL_XML_Node_t action_request,
                                      SYSTEMUTIL_XML_Node_t action_response,
                                      void *cookie);
static void HandleGetTransformTaskResult(SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_response,
                                         void *cookie);

static void HandleGetTransformTaskPosition(SYSTEMUTIL_XML_Node_t action_request,
                                           SYSTEMUTIL_XML_Node_t action_response,
                                           void *cookie);

static void HandleSetTransformTaskPosition(SYSTEMUTIL_XML_Node_t action_request,
                                           SYSTEMUTIL_XML_Node_t action_response,
                                           void *cookie);

static struct cds_transform_action_info f_transform_action_list[] =
{
    {"GetAllAvailableTransforms" ,          HandleGetAllAvailableTransforms},
    {"GetAllowedTransforms" ,               HandleGetAllowedTransforms},
    {"StartTransformTask" ,                 HandleStartTransformTask},
    {"GetTransformTaskResult" ,             HandleGetTransformTaskResult},
    {"CancelTransformTask" ,                HandleCancelTransformTask},
    {"PauseTransformTask" ,                 NULL},
    {"ResumeTransformTask" ,                NULL},
    {"RollbackTransformTask" ,              NULL},
    {"GetTransforms",                       NULL},
    {"GetCurrentTransformStatusList",       HandleGetCurTransformStatusList},
    {"EvaluateTransforms",                  NULL},
    {"X_NDS_GetTransformTaskQueuePosition", HandleGetTransformTaskPosition},
    {"X_NDS_SetTransformTaskQueuePosition", HandleSetTransformTaskPosition},

    /* List Termination */
    {NULL, NULL}
};

/* Table mapping the transform state string indexed by the enum UMS_TFM_TransformTaskState  */
static const UMS_String f_transform_state_map[] =
{
    NULL,
    U("NOT_STARTED"),
    U("IN_PROGRESS"),
    U("STOPPED"),
    U("PAUSED"),
    U("ERROR"),
    U("COMPLETED"),
    NULL
};

/* Table mapping the transform object state string indexed by the enum UMS_TFM_TransformTaskState  */
static const UMS_String f_transform_obj_state_map[] =
{
    NULL,
    U("Pending"),
    U("Active"),
    NULL,
    U("Active"),
    U("Error"),
    U("Completed"),
    NULL
};

/* Table mapping the transform object error reason string indexed by the enum UMS_TFM_ErrorReason  */
static const UMS_String f_transform_error_reason_map[] =
{
    NULL,
    U("NOT_FOUND"),
    U("NOT_SUPPORTED"),
    U("MODIFIED"),
    U("ROLLBACK_NOT_POSSIBLE"),
    U("UNKNOWN"),
    NULL
};

/* Structure to hold the registered client transform callbacks  */
static struct UMS_TFM_Callbacks f_transform_cbs;

/* Structure to hold the CDS internal callbacks registered with Transforms module */
static struct cds_tfm_int_cbs f_transform_int_cbs;

/* Alarm handle used for TransformStatus State variable update notification */
static SYSTEMALARM_ALARM_HANDLE f_tfmupdateAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;

/* Variable to hold the TransformStatus update statevariable doc to be notified  */
static struct dxml_doc f_transform_status_doc;

/* Variable to hold the init status of TransformStatus update statevariable doc */
static bool f_tfm_status_doc_initialised = false;

/**
 * Returns a pointer to the transforms callbacks registered by the client
 *
 *
 * @return struct UMS_TFM_Callbacks * - Pointer to the transforms callbacks
 */
static struct UMS_TFM_Callbacks *GetTransformCbs(void)
{
    return &f_transform_cbs;
}

/**
 * Returns a pointer to the internal transforms callbacks registered
 *
 *
 * @return struct cds_tfm_int_cbs * - Pointer to the internal transforms callbacks
 */
static struct cds_tfm_int_cbs *GetTransformInternalCbs(void)
{
    return &f_transform_int_cbs;
}

/**
 * Parses a Boolean
 *
 * @param[in] in_str - ASCII value
 * @param[out] val - bool value
 *
 * @return upnp error code
 */
static int32_t ParseBoolean(const UMS_String in_str, bool *val)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    uint32_t value = 0u;
    UMS_String endptr;

    UMS_DECLARE_FN();

    value = ustrtoul(in_str, &endptr, 10);
    if ((*in_str != 0u) && (*endptr == 0u))
    {
        if (value == 1u)
        {
            *val = true;
        }
        else if (value == 0u)
        {
            *val = false;
        }
        else

        {
            UMS_LOG_WARN(("Invalid arg passed %s",in_str));
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
        }
    }
    else
    {
        UMS_LOG_WARN(("failed to parse input string %s",in_str));
        upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    }

    return upnp_err;
}

/**
 * Parse a uint.
 *
 * @param[in] str - ASCII uint
 * @param[out] val - 32 bit unsigned value
 *
 * @return upnp error code
 */
static int32_t parseUint(const UMS_String str, uint32_t *val)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;

    if (*str != (uint8_t)'-')
    {
        if (sscanf((const char *)str, "%u", val) == 1)
        {
            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
    }

    return upnp_err;
}


/**
 * creates a duplicate of the input string
 * The string returned has to be freed using UMS_SV_free()
 *
 * @param[in] in_str - Input string to be duplicted
 *
 * @return UMS_String - duplicate string
 */
static UMS_String TfmStrdup(const UMS_String in_str)
{
    UMS_String pStringNew = NULL;
    size_t str_length;

    UMS_DECLARE_FN();
    if (NULL != in_str)
    {
        str_length = strlen((char *)in_str);
        pStringNew = UMS_SV_alloc(str_length + 1U);
        if (NULL != pStringNew)
        {
            strncpy((char *)pStringNew, (const char *)in_str,
                    str_length + 1U);
        }
        else
        {
            UMS_LOG_ERROR(("Memory allocation failed !!!"));
        }
    }
    else
    {
        UMS_LOG_ERROR(("NULL Input passed !!"));
    }

    return pStringNew;
}

/**
 * Frees a CDS object handle if allocated before
 *
 * @param[in] res_desc - transform resource desc structure having the object handle
 *                       to be freed along with the corresponding cont_priv and cont_cbs
 * @return None
 */
static void FreeCDSObjectHandle(struct cds_transform_res_desc *res_desc)
{
    struct cds_tfm_int_cbs *cbs;

    UMS_DECLARE_FN();
    cbs = GetTransformInternalCbs();

    if ((NULL != cbs) && (NULL != cbs->free_obj_info))
    {
        if (cbs->free_obj_info(res_desc->object, res_desc->cont_cbs,
                              res_desc->cont_priv) != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_ERROR(("Failed to free the object info "));
        }
        res_desc->object = UMS_CDS_NULL_OBJECT_HANDLE;
        res_desc->cont_cbs = NULL;
        res_desc->cont_priv = NULL;
    }
    else
    {
        UMS_LOG_ERROR(("Required callback not registered "));
    }
    return;
}

/**
 * Frees the memory allocated for a resource description structure
 *
 * @param[in] res_desc - transform resource desc structure to be freed
 * @return None
 */
static void FreeTransformResDesc(struct cds_transform_res_desc *res_desc)
{
    FreeCDSObjectHandle(res_desc);

    if(NULL != res_desc->obj_id)
    {
        (void)UMS_SV_free(res_desc->obj_id);
    }

    if(NULL != res_desc->res_id)
    {
        (void)UMS_SV_free(res_desc->res_id);
    }
    return;
}

/**
 * Frees the memory allocated for transform res desc
 *
 * @param[in] res_desc_list - list of transform res desc parameters
 * @param[in] list_size - size of res_desc_list
 *
 * @return None
 */
static void FreeTransformDescListMem(struct cds_transform_res_desc *res_desc_list,
                                     uint32_t list_size)
{
    uint32_t indx = 0u;

    for(indx = 0u; indx <list_size; indx++)
    {
        FreeTransformResDesc(&res_desc_list[indx]);
    }

    (void)UMS_SV_free(res_desc_list);
}

/**
 * Frees the memory allocated for transform settings info
 *
 * @param[in] settings - transform settings to be freed
 *
 * @return None
 */

static void FreeTransformSettingsMem(struct UMS_TFM_Setting *settings)
{
    uint32_t indx = 0u;

    if(settings->transform_name != NULL)
    {
        (void)UMS_SV_free((void *)settings->transform_name);
        settings->transform_name = NULL;
    }

    if(settings->param_array != NULL)
    {
        for(; indx<settings->num_params; indx++)
        {
            if(settings->param_array[indx].name != NULL)
            {
                (void)UMS_SV_free((void *)settings->param_array[indx].name);
            }

            if(settings->param_array[indx].value != NULL)
            {
                (void)UMS_SV_free((void *)settings->param_array[indx].value);
            }
        }
        settings->num_params = 0u;
        (void)UMS_SV_free((void *)settings->param_array);
        settings->param_array = NULL;
    }
}

/**
 * Retrieves the parameters of ObjectId element and its attributes
 *
 * @param[in] obj_id_ele - ObjectId element node
 * @param[in,out] res_desc - transform resource desc where the parameters shall be copied to
 * @return upnp_error
 */

static int32_t RetrieveObjectIdParams(SYSTEMUTIL_XML_Element_t obj_id_ele,
                                      struct cds_transform_res_desc *res_desc)
{
    const UMS_String temp_str = NULL;
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;

    UMS_DECLARE_FN();

    /* Get the object ID */
    temp_str = UMS_IXML_GetChildTextNodeValue(obj_id_ele);
    if (NULL != temp_str)
    {
        res_desc->obj_id = TfmStrdup(temp_str);
        if (NULL == res_desc->obj_id)
        {
            UMS_LOG_ERROR(("Failed to duplicate obj id "));
            upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
        }
        else
        {
            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
    }
    else
    {
        UMS_LOG_WARN(("Failed to get the object ID element"));
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        /* Get the res property */
        temp_str = SYSTEMUTIL_XML_Element_getAttribute(obj_id_ele,
                                                       U("resID"));

        if (NULL != temp_str)
        {
            res_desc->res_id = TfmStrdup(temp_str);
            if (NULL == res_desc->res_id)
            {
                UMS_LOG_ERROR(("Failed to duplicate res_id "));
                upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
            }
        }
        else
        {
            UMS_LOG_WARN(("Failed to get the resID element"));
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
        }
    }

    return upnp_err;
}

/**
 * parses the request XML to retrieve the TransformResourceDescription parameters
 * The request shall be in the format
 *  <TransformResourcesDesc>
 *  Below XML Fragment in an escaped format
 *  <TransformResourceDescription>
 *  <objectIDList> \
 *  <objectID resID="resID of the resource to be transformed">
 *             componentIDs="CSV of componentIDs of the resources to be transformed"
 *             objectUpdateID="the upnp:objectUpdateID property value of the object to be transformed"
 *   >
 *   Object ID of the resource to be transformed
 *   </objectID>
 *   <!-- Other objects to be transformed go here -->
 *   </objectIDList>
 *   </TransformResourceDescription>
 *  </TransformResourcesDesc>
 * @param[in] action_request - Request XML
 * @param[out] cds_res_desc_list - The resource description shall be filled in this
 * @param[out] list_size - The size of the cds_res_desc_list
 * @return upnp error code
 */

static int32_t ParseTransformRescDesc(SYSTEMUTIL_XML_Node_t action_request,
                                      struct cds_transform_res_desc **cds_res_desc_list,
                                      uint32_t *list_size)
{
    SYSTEMUTIL_XML_NodeList_t node_list = NULL;
    SYSTEMUTIL_XML_Element_t ele = NULL;
    SYSTEMUTIL_XML_Element_t obj_id_list_ele = NULL;
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    struct cds_transform_res_desc *res_desc_list = NULL;
    uint32_t size = 0u;
    uint32_t indx = 0u;
    SYSTEMUTIL_XML_Node_t node = NULL;
    const UMS_String tfm_res_desc = NULL;
    SYSTEMUTIL_XML_Document_t tfm_res_desc_doc = NULL;
    SYSTEMUTIL_XML_Document_t doc = SYSTEMUTIL_XML_Node_getOwnerDocument(action_request);

    UMS_DECLARE_FN();

    *cds_res_desc_list = NULL;
    *list_size = 0u;

    /* Get the TransformResourceDesc argument element */
    ele = SYSTEMUTIL_XML_Document_getElementById(doc, U("TransformResourceDesc"));

    if (NULL == ele)
    {
        UMS_LOG_ERROR(("Failed to fetch TransformResourceDesc argument "));
    }
    else
    {
        /* Get the TransformResourcesDesc argument value which is an escaped XML fragment */
        tfm_res_desc = UMS_IXML_GetChildTextNodeValue(ele);
        if (tfm_res_desc != NULL)
        {
            if (SYSTEM_STATUS_IS_OK(UMS_IXML_ParseBuffer(tfm_res_desc,
                                                         &tfm_res_desc_doc)))
            {
                obj_id_list_ele = SYSTEMUTIL_XML_Document_getElementById(tfm_res_desc_doc,
                                                             U("objectIDList"));
                if (NULL != obj_id_list_ele)
                {
                    node_list = SYSTEMUTIL_XML_Element_getElementsByTagName(
                                                 obj_id_list_ele,
                                                 U("objectID"));
                    if (NULL == node_list)
                    {
                        UMS_LOG_ERROR(("Failed to retrieve objectID element list"));
                    }
                    else
                    {
                        size = SYSTEMUTIL_XML_NodeList_length(node_list);
                        res_desc_list = UMS_SV_calloc((size_t)size, sizeof(*res_desc_list));

                        if (res_desc_list == NULL)
                        {
                            UMS_LOG_ERROR(("Memory allocation failed !!!"));
                            upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
                        }
                        else
                        {
                            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                            for (indx = 0u ;((indx < size) &&
                                  (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)); indx++)
                            {
                                node = SYSTEMUTIL_XML_NodeList_item(node_list, indx);

                                upnp_err = RetrieveObjectIdParams((SYSTEMUTIL_XML_Element_t)node,
                                                                   &(res_desc_list[indx]));
                            }

                            if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                            {
                                FreeTransformDescListMem(res_desc_list, size);
                            }
                            else
                            {
                                *cds_res_desc_list = res_desc_list;
                                *list_size = size;
                            }
                        }
                        SYSTEMUTIL_XML_NodeList_free(node_list);
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("Failed to retrieve objectIDList element "));
                }
                SYSTEMUTIL_XML_Document_free(tfm_res_desc_doc);
            }
            else
            {
                UMS_LOG_ERROR(("UMS_IXML_ParseBuffer failed for string %s", tfm_res_desc));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
        }
        else
        {
            UMS_LOG_ERROR(("Failed to retrieve TransformResourcesDescription value "));
        }
    }

    return upnp_err;
}

/**
 * parses the request XML to retrieve the TransformResourceObjectDesc parameters
 * The request shall be in the format
 *  <TransformResourceObjectDesc>
 *  Below XML Fragment in an escaped format
 *  <TransformResourceDescription>
 *  <objectID resID="resID of the resource to be transformed">
 *   Object ID of the resource to be transformed
 *   </objectID>
 *  </TransformResourceObjectDesc>
 * @param[in] action_request - Request XML
 * @param[out] cds_res_desc - The resource description shall be filled in this
 * @return upnp error code
 */

static int32_t ParseTransformResObject(SYSTEMUTIL_XML_Node_t action_request,
                                       struct cds_transform_res_desc *cds_res_desc)
{
    SYSTEMUTIL_XML_Element_t ele = NULL;
    SYSTEMUTIL_XML_Element_t obj_id_ele = NULL;
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    UMS_String tfm_res_obj_desc = NULL;
    SYSTEMUTIL_XML_Document_t tfm_res_obj_desc_doc = NULL;
    SYSTEMUTIL_XML_Document_t doc = SYSTEMUTIL_XML_Node_getOwnerDocument(action_request);

    UMS_DECLARE_FN();

    /* Initialise the output params to NULL */
    cds_res_desc->obj_id = NULL;
    cds_res_desc->res_id = NULL;

    /* Get the TransformResourceObjectDesc argument element */
    ele = SYSTEMUTIL_XML_Document_getElementById(doc, U("TransformResourceObjectDesc"));

    if (NULL == ele)
    {
        UMS_LOG_ERROR(("Failed to fetch TransformResourceObjectDesc argument "));
    }
    else
    {
        /* Get the TransformResourceObjectDesc argument value which is an escaped XML fragment */
        tfm_res_obj_desc = (UMS_String)UMS_IXML_GetChildTextNodeValue(ele);
        if (tfm_res_obj_desc == NULL)
        {
            UMS_LOG_ERROR(("Failed to get the TransformResourceObjectDesc value "));
        }
        else
        {
            if (SYSTEM_STATUS_IS_OK(UMS_IXML_ParseBuffer(tfm_res_obj_desc,
                                                         &tfm_res_obj_desc_doc)))
            {
                obj_id_ele = SYSTEMUTIL_XML_Document_getElementById(tfm_res_obj_desc_doc,
                                                                    U("objectID"));

                if (NULL == obj_id_ele)
                {
                    UMS_LOG_ERROR(("Failed to get objectID element "));
                }
                else
                {
                    upnp_err = RetrieveObjectIdParams(obj_id_ele, cds_res_desc);
                }
                SYSTEMUTIL_XML_Document_free(tfm_res_obj_desc_doc);
            }
            else
            {
                UMS_LOG_ERROR(("UMS_IXML_ParseBuffer failed for string %s ",
                               tfm_res_obj_desc));
            }
        }
    }
    return upnp_err;
}

/**
 * Retrieves the parameters of parameter element and its attributes which would be as shown below
 *
 *     <parameter name="Name of parameter">
 *      <value>Value of parameter</value>
 *     </parameter>
 *
 * @param[in] param_ele - Parameter element node
 * @param[out] param_name - parameter name shall be copied here
 * @param[out] param_value - parameter value shall be copied here
 * @return upnp_error
 */
static int32_t GetParamNameAndValue(SYSTEMUTIL_XML_Element_t param_ele,
                                    UMS_String *param_name,
                                    UMS_String *param_value)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    const UMS_String temp_str = NULL;

    UMS_DECLARE_FN();

    temp_str = SYSTEMUTIL_XML_Element_getAttribute(param_ele,
                                                   U("name"));
    if (NULL == temp_str)
    {
        UMS_LOG_ERROR(("Failed to get the element name "));
    }
    else
    {
        *param_name = TfmStrdup(temp_str);
        if (*param_name == NULL)
        {
            UMS_LOG_ERROR(("Failed to duplicate name %s", temp_str));
            upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
        }
        else
        {
            temp_str= UMS_IXML_NodeGetChildElementValue((SYSTEMUTIL_XML_Node_t)param_ele,
                                                        U("value"));
            if (NULL == temp_str)
            {
                UMS_LOG_ERROR(("Failed to get the element value "));
                upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
            }
            else
            {
                *param_value = TfmStrdup(temp_str);
                if (*param_value == NULL)
                {
                    UMS_LOG_ERROR(("Failed to duplicate value %s", temp_str));
                    upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
                }
                else
                {
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                }
            }
        }
    }

    return upnp_err;
}

/**
 * parses the request XML to retrieve the TransformSettings parameters
 * The request shall be in the format
 * <TransformSettings>
 * Below XML fragment in an escaped format
 * <TransformSettings>
 *   <transformName>Name of Transform</transformName>
 *    <parameterValueList>
 *     <parameter name="Name of parameter">
 *      <value>Value of parameter</value>
 *     </parameter>
 *     <!-- Other parameters go here -->
 *    </parameterValueList>
 * </TransformSettings>
 * </TransformSettings>
 * @param[in] action_request - Request XML
 * @param[out] settings - The transform settings shall be filled in this.
 * @return upnp error code
 */

static int32_t ParseTransformSettings(SYSTEMUTIL_XML_Node_t action_request,
                                      struct UMS_TFM_Setting *settings)
{
    SYSTEMUTIL_XML_Element_t transform_settings_arg = NULL;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    const UMS_String tfm_settings = NULL;
    SYSTEMUTIL_XML_Document_t tfm_settings_doc = NULL;
    SYSTEMUTIL_XML_Document_t doc = SYSTEMUTIL_XML_Node_getOwnerDocument(action_request);

    settings->param_array = NULL;
    settings->num_params = 0u;

    UMS_DECLARE_FN();

    /* Get the TransformSettings argument element */
    transform_settings_arg = SYSTEMUTIL_XML_Document_getElementById(doc,
                                                U("TransformSettings"));

    if (NULL == transform_settings_arg)
    {
        UMS_LOG_ERROR(("Failed to fetch TransformSettings argument "));
        upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    }
    else
    {
        SYSTEMUTIL_XML_Element_t transform_name_ele = NULL;

        /* Get the TransformSettings argument value which is an escaped XML fragment */
        tfm_settings = UMS_IXML_GetChildTextNodeValue(transform_settings_arg);

        if (tfm_settings != NULL)
        {
            if (SYSTEM_STATUS_IS_OK(UMS_IXML_ParseBuffer(tfm_settings,
                                                         &tfm_settings_doc)))
            {
                transform_name_ele  = SYSTEMUTIL_XML_Document_getElementById(tfm_settings_doc,
                                                       U("transformName"));

                if (NULL != transform_name_ele)
                {
                    const UMS_String temp_str = NULL;
                    temp_str = UMS_IXML_GetChildTextNodeValue(transform_name_ele);

                    if (NULL == temp_str)
                    {
                        UMS_LOG_ERROR(("Failed to get the transform name"));
                        upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
                    }
                    else
                    {
                        settings->transform_name = TfmStrdup(temp_str);
                        if (settings->transform_name == NULL)
                        {
                            UMS_LOG_ERROR(("Failed to duplicate transform name "));
                            upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
                        }
                        else
                        {
                            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                        }
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("Failed to get the transform element "));
                    upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
                }
            }
            else
            {
                UMS_LOG_ERROR(("UMS_IXML_ParseBuffer failed for string %s", tfm_settings));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
        }
        else
        {
            UMS_LOG_ERROR(("Failed to get the TransformSettings element "));
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        SYSTEMUTIL_XML_NodeList_t param_value_list = NULL;
        SYSTEMUTIL_XML_Node_t param_value_node = NULL;
        SYSTEMUTIL_XML_NodeList_t param_list = NULL;
        SYSTEMUTIL_XML_Node_t param_node = NULL;
        uint32_t size = 0u;
        uint32_t indx = 0u;

        param_value_list  = SYSTEMUTIL_XML_Document_getElementsByTagName(
                                                    tfm_settings_doc,
                                                    U("parameterValueList"));

        if (NULL != param_value_list)
        {
            /* We can have only one parameterValueList node */
            param_value_node = SYSTEMUTIL_XML_NodeList_item(param_value_list, 0u);
            param_list = SYSTEMUTIL_XML_Element_getElementsByTagName((SYSTEMUTIL_XML_Element_t)param_value_node,
                                                                      U("parameter"));
            if (NULL != param_list)
            {
                size = SYSTEMUTIL_XML_NodeList_length(param_list);
                settings->param_array = UMS_SV_calloc((size_t)size, sizeof(*settings->param_array));

                if (NULL != settings->param_array)
                {
                    for (indx = 0u; ((indx <size) && (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS));
                                   indx++)
                    {
                        param_node = SYSTEMUTIL_XML_NodeList_item(param_list,indx);

                        upnp_err = GetParamNameAndValue((SYSTEMUTIL_XML_Element_t)param_node,
                                                        (UMS_String *)&(settings->param_array[indx].name),
                                                        (UMS_String *)&(settings->param_array[indx].value));
                    }
                    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                    {
                        settings->num_params = size;
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("Memory Allocation failed !!"));
                    upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
                }
                SYSTEMUTIL_XML_NodeList_free(param_list);
            }
            else
            {
                UMS_LOG_INFO(("No parameters supplied so default params shall be applied"));
            }
            SYSTEMUTIL_XML_NodeList_free(param_value_list);
        }
        else
        {
            UMS_LOG_ERROR(("Failed to retrieve parameterValueList"));
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
        }
    }

    if (NULL != tfm_settings_doc)
    {
        SYSTEMUTIL_XML_Document_free(tfm_settings_doc);
    }

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        FreeTransformSettingsMem(settings);
    }

    return upnp_err;
}

/**
 * parses the request XML to retrieve the TransformOverwrite and TransformRollback flags
 *
 *
 * @param[in] action_request - Request XML
 * @param[out] overwrite - The overwrite flag in the request
 * @param[out] rollback - The rollback flag in the request
 * @return upnp error code
 */

static int32_t ParseTransformFlags(SYSTEMUTIL_XML_Node_t action_request,
                                   bool *overwrite,
                                   bool *rollback)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    const UMS_String str = UMS_IXML_NodeGetChildElementValue(action_request,
                                                             U("TransformOverwrite"));
    UMS_DECLARE_FN();

    if (str != NULL)
    {
        upnp_err = ParseBoolean(str, overwrite);
    }
    else
    {
        UMS_LOG_ERROR(("Failed to retrieve value for TransformOverwrite"));
    }

    if(upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        str = UMS_IXML_NodeGetChildElementValue(action_request,
                                                U("TransformRollback"));
        if (str != NULL)
        {
            upnp_err = ParseBoolean(str, rollback);
        }
        else
        {
            UMS_LOG_ERROR(("Failed to retrieve value for TransformRollback"));
        }
    }

    return upnp_err;
}

/**
 * parses the request XML to retrieve the TransformTaskResultFilter argument
 *
 *
 * @param[in] action_request - Request XML
 * @param[out] result_filter - The transform task result filter
 * @return upnp error code
 */
static int32_t RetrieveTransformResultFilter(SYSTEMUTIL_XML_Node_t action_request,
                                             struct UMS_TFM_TransfmTaskResultFilter *result_filter)
{
    const UMS_String tfm_task_result_filter = NULL;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    struct ums_csv_iterator *iter = NULL;

    UMS_DECLARE_FN();

    tfm_task_result_filter = UMS_IXML_NodeGetChildElementValue(action_request,
                                                               U("TransformTaskResultFilter"));

    if (NULL == tfm_task_result_filter)
    {
        UMS_LOG_WARN(("Failed to retrieve result filter "));
        upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    }
    else
    {
        if (ustrcmp(tfm_task_result_filter, "*") == 0)
        {
            result_filter->active = true;
            result_filter->completed = true;
            result_filter->pending = true;
            result_filter->error = true;
        }
        else
        {
            if (UMS_CSVIteratorCreate(tfm_task_result_filter, &iter) == UMS_STATUS_OK)
            {
                UMS_String filter_str;

                status = UMS_CSVIteratorNext(iter, &filter_str);

                while (status == UMS_STATUS_OK)
                {
                    if (ustrcmp(filter_str, "Active") == 0)
                    {
                        result_filter->active = true;
                    }
                    else if (ustrcmp(filter_str, "Pending") == 0)
                    {
                        result_filter->pending = true;
                    }
                    else if (ustrcmp(filter_str, "Completed") == 0)
                    {
                        result_filter->completed = true;
                    }
                    else if(ustrcmp(filter_str, "Error") == 0)
                    {
                        result_filter->error = true;
                    }
                    else
                    {
                        status = UMS_STATUS_INVALID_PARAMETER;
                        upnp_err = UPNP_SOAP_E_ARG_VALUE_INVALID;
                    }

                    if (status == UMS_STATUS_OK)
                    {
                        status = UMS_CSVIteratorNext(iter, &filter_str);
                    }
                }
                (void)UMS_CSVIteratorDestroy(iter);
            }
        }
    }

    return upnp_err;
}

/**
 * Retrieves the CDS object handle for the object id in the request
 *
 *
 * @param[in,out] res_desc - Resource desc having the object id and res id of the object
 *                           The CDS object handle, cont_priv and cont_cbs shall be updated
 *                           in this
 * @return upnp error code
 */

static int32_t GetCDSObjectHandle(struct cds_transform_res_desc *res_desc)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    struct cds_object cds_obj;

    UMS_DECLARE_FN();

    memset(&cds_obj, 0 ,sizeof(cds_obj));

    /* Initialise output params */
    res_desc->cont_priv = NULL;
    res_desc->object = UMS_CDS_NULL_OBJECT_HANDLE;
    res_desc->cont_cbs = NULL;

    if((upnp_err = UMS_CDSS_DISP_findRegisteredObject(res_desc->obj_id,
                        &cds_obj)) != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        UMS_LOG_ERROR(("Failed to find the registered object for obj id %s",res_desc->obj_id));
    }
    else
    {
        if(cds_obj.type != CDS_ITEM)
        {
            UMS_LOG_ERROR(("Unexpected Object type received"));
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
        }
        else
        {
            struct cds_tfm_int_cbs *cbs;
            cbs = GetTransformInternalCbs();

            if((NULL != cbs) && (NULL != cbs->get_obj_info))
            {
                upnp_err = cbs->get_obj_info(cds_obj.obj.item.container_id,
                                             cds_obj.obj.item.container_id_str,
                                             cds_obj.obj.item.type_handle,
                                             cds_obj.obj.item.id,
                                             &res_desc->cont_priv,
                                             &res_desc->cont_cbs,
                                             &res_desc->object);
            }
            else
            {
                UMS_LOG_ERROR(("Required callback not registered "));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
        }
        UMS_CDSS_DISP_freeRegisteredObject(&cds_obj);
    }

    return upnp_err;
}

/**
 * Formats the response XML for Start Transform Task Action
 *
 *
 * @param[in] action_response - Response XML
 * @param[in] transform_task_id - Transform Task Id to be added in the response
 */
static int32_t FormatStartTransformResp(SYSTEMUTIL_XML_Node_t action_response,
                                        const UMS_String transform_task_id)
{
    SYSTEMUTIL_XML_Element_t new_element;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

    UMS_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendNewChildElementNS(action_response,
                                U("u:StartTransformTaskResponse"),
                                U("xmlns:u"),
                                UMS_CDSS_GetCDSNSURI(UMS_CDSS_GetCDSVersion()),
                                &new_element)))
    {
        UMS_LOG_ERROR(("Failed to create <StartTransformTaskResponse> element."));
    }
    else
    {
        if(!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t) new_element,
                                U("TransformTaskID"),
                                transform_task_id,
                                NULL)))
        {
            UMS_LOG_ERROR(("Failed to create <TransformTaskID> element."));
        }
        else
        {
            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
    }

    return upnp_err;
}

/**
 * Adds the transform status list to the GetCurrentTransformStatusList response
 *
 *
 * @param[in] xdoc - dxml doc which would be updated
 * @param[in] status_array - the transform status list
 * @param[in] num_statuses - size of the status_array
 * @retval upnp_error
 */
static int32_t AddTfmStatusList(struct dxml_doc *xdoc,
                                struct UMS_TFM_TransformStatus *status_array,
                                uint32_t num_statuses)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_OK;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    struct UMS_TFM_TransformStatus *curr_val = NULL;
    uint32_t indx = 0u;

    UMS_DECLARE_FN();

    for (indx = 0u; ((indx < num_statuses) &&
         (status == UMS_STATUS_DXML_OK)); indx++)
    {
        curr_val = &status_array[indx];
        status = UMS_DXML_open_element(xdoc, U("transformTaskID"));
        if (SYSTEM_STATUS_IS_OK(status))
        {
            if ((curr_val->state > UMS_TFM_ST_UNDEF) &&
                (curr_val->state < UMS_TFM_ST_LASTVALUE))
            {
                UMS_LOG_DBG(("Adding state = %s ", f_transform_state_map[curr_val->state]));

                status = UMS_DXML_add_attribute(xdoc,
                                                U("state"),
                                                f_transform_state_map[curr_val->state]);
            }
            else
            {
                UMS_LOG_ERROR(("Invalid transform state passed curr_val->state = %u",curr_val->state));
                status = UMS_STATUS_DXML_INTERNAL_ERROR;
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            /* Result objectIDs may not always be available depending on the
               implementation and the state where the Transform is in. */
            if (curr_val->num_result_obj_ids > 0u)
            {
                uint32_t size = 0u;
                uint32_t obj_id_indx = 0u;
                UMS_String objectIDs = NULL;
                for (obj_id_indx = 0u; obj_id_indx < curr_val->num_result_obj_ids;
                     obj_id_indx++)
                {
                    size+= ustrlen(curr_val->result_object_ids[obj_id_indx]);
                }

                /* Accomodate a "," as a seperator and NULL terminator */
                size+=(curr_val->num_result_obj_ids + 1u);

                objectIDs = UMS_SV_calloc((size_t)1u, (size_t)size);
                if (NULL != objectIDs)
                {
                    for (obj_id_indx = 0u; obj_id_indx < curr_val->num_result_obj_ids;
                         obj_id_indx++)
                    {
                        (void)ustrcat(objectIDs,
                                      curr_val->result_object_ids[obj_id_indx]);

                        (void)ustrcat(objectIDs, ",");
                    }
                    /* Replace the last ',' with NULL terminator */
                    objectIDs[size-2u] = (uint8_t)'\0';

                    UMS_LOG_DBG(("Adding objectIDs = %s ", objectIDs));

                    status = UMS_DXML_add_attribute(xdoc,
                                                    U("objectIDs"),
                                                    objectIDs);
                    (void)UMS_SV_free(objectIDs);
                }
                else
                {
                    UMS_LOG_ERROR(("Memory allocation failed "));
                    status = UMS_STATUS_DXML_BUFFER_FULL;
                    upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
                }
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if (NULL != curr_val->transform_task_progress_message)
            {
                UMS_LOG_DBG(("Adding progress message = %s ",
                         curr_val->transform_task_progress_message));

                status = UMS_DXML_add_attribute(xdoc,
                                U("progressMessage"),
                                curr_val->transform_task_progress_message);
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_DBG(("Adding transform_task_id = %s ", curr_val->transform_task_id));

            status = UMS_DXML_add_text_node(xdoc,
                                            curr_val->transform_task_id);

            /* Close transformTaskID element */
            if (SYSTEM_STATUS_IS_OK(status))
            {
                status = UMS_DXML_close_element(xdoc);
            }
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    }

    return upnp_err;
}

/**
 * Formats the response doc to be added in GetCurrentTransformStatusList response
 *
 *
 * @param[in] xdoc - dxml doc which would be updated
 * @param[in] status_array - the transform status list
 * @param[in] num_statuses - size of the status_array
 * @retval upnp_err
 */
static int32_t FormatTransformStatusDoc(struct dxml_doc *xdoc,
                                        struct UMS_TFM_TransformStatus *status_array,
                                        uint32_t num_statuses)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_OK;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

    UMS_DECLARE_FN();

    status = UMS_CDSS_DXML_AddTransformNSElement(xdoc,
                                                 U("TransformStatus"),
                                                 U(NSURI_AV_CDS_AV_STRR),
                                                 NS_AV_STRR_SCHEMA_LOC);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = UMS_DXML_open_element(xdoc, U("transformTaskIDList"));
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        if (num_statuses > 0u)
        {
            upnp_err = AddTfmStatusList(xdoc,
                                        status_array,
                                        num_statuses);
        }

        /* Close Transform Status NS Element */
        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            if (!SYSTEM_STATUS_IS_OK(
                    UMS_DXML_close_element(xdoc)))
            {
                UMS_LOG_ERROR(("Failed to close Transform Status NS Element"));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
        }

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            /* Close transformTaskIDList element */
            status = UMS_DXML_close_element(xdoc);
        }
    }
    return upnp_err;
}

/**
 * Formats the response XML for GetCurrentTransformStatusList action
 *
 *
 * @param[in] action_response - response XML which would be updated
 * @param[in] status_array - the transform status list
 * @param[in] num_statuses - size of the status_array
 * @return upnp error code
 */
static int32_t FormatCurrentTfmStatusListResp(SYSTEMUTIL_XML_Node_t action_response,
                                              struct UMS_TFM_TransformStatus *status_array,
                                              uint32_t num_statuses)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    SYSTEMUTIL_XML_Element_t resp_element;
    struct dxml_doc res;
    uint8_t *tfm_status_list = NULL;

    UMS_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendNewChildElementNS(action_response,
                                U("u:GetCurrentTransformStatusListResponse"),
                                U("xmlns:u"),
                                UMS_CDSS_GetCDSNSURI(UMS_CDSS_GetCDSVersion()),
                                &resp_element)))
    {
        UMS_LOG_ERROR(("Failed to create <GetCurrentTransformStatusListResponse> element."));
    }
    else
    {
        /* Allocate TransformStatus document - this will be rendered to text and appended
         * as a child element
         */
        if (!SYSTEM_STATUS_IS_OK(UMS_DXMLH_getUpnpRespDoc(&res)))
        {
            UMS_LOG_ERROR(("Failed to init result document."));
        }
        else
        {
            upnp_err = FormatTransformStatusDoc(&res, status_array, num_statuses);

            if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                size_t len;
                if (SYSTEM_STATUS_IS_OK(UMS_DXMLH_finaliseUpnpRespDoc(&res,
                                                                      &tfm_status_list,
                                                                      &len)))
                {
                    if (SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode(
                                                      (SYSTEMUTIL_XML_Node_t)resp_element,
                                                      U("TransformStatus"),
                                                      tfm_status_list,
                                                      NULL)))
                    {
                        upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                    }
                    else
                    {
                        UMS_LOG_ERROR(("Failed to append TransformStatus node "));
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("Failed to finalise UpnpResponsedoc "));
                }
            }
            UMS_DXMLH_releaseUpnpRespDoc(&res);
        }
    }

    return upnp_err;
}

/**
 * Adds the following XML fragment to the response document
 * <allowedValueList unit = "Unit" scale="Scale">
 * <allowedValue>"Value"</allowedValue>
 * <allowedValue>"Value"<allowedValue>
 * --Other allowed values go here --
 * <allowedValueList>
 *
 * @param[in,out] xdoc - document which shall be updated
 * @param[in] param - allowed value parameter list
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
static SYSTEM_STATUS AddAllowedValueListToResp(struct dxml_doc *xdoc,
                                               const struct UMS_TFM_ValueListParam *param)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_OK;

    UMS_DECLARE_FN();
    status = UMS_DXML_open_element(xdoc, U("allowedValueList"));

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        UMS_LOG_ERROR(("Failed to add allowedValueList element (0x%08x)", status));
    }
    else
    {
        if (NULL != param->unit)
        {
            UMS_LOG_DBG(("Adding Unit = %s ", param->unit));

            status = UMS_DXML_add_attribute(xdoc,
                                            U("unit"),
                                            param->unit);

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("Failed to add unit (0x%08x).", status));
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if (NULL != param->scale)
            {
                UMS_LOG_DBG(("Adding scale = %s ", param->scale));

                status = UMS_DXML_add_attribute(xdoc,
                                                U("scale"),
                                                param->scale);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    UMS_LOG_ERROR(("Failed to add scale (0x%08x).", status));
                }
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            uint32_t indx = 0u;
            for (indx = 0u; ((indx < param->num_allowed_values) &&
                               (status == UMS_STATUS_DXML_OK)); indx++)
            {
                UMS_LOG_DBG(("Adding allowedValue = %s at indx = %u",
                             param->allowed_value_array[indx], indx));

                status = UMS_DXMLH_appendElementTextNode(xdoc,
                                                         U("allowedValue"),
                                                         param->allowed_value_array[indx]);

                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    UMS_LOG_ERROR(("Failed to add allowedValue (0x%08x). indx = %u ", status, indx));
                }
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = UMS_DXML_close_element(xdoc);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("Failed to close allowedValueList element"));
            }
        }
    }
    return status;
}

/**
 * Adds the following XML fragment to the response document
 *  <allowedValueRange unit="Unit" scale=Scale>
 *  <minimum>"value"</minimum>
 *  <maximum>"value"</maximum>
 *  <step>"value"</step>
 *  </allowedValueRange>
 *
 * @param[in,out] xdoc - document which shall be updated
 * @param[in] param - allowed value range list
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
static SYSTEM_STATUS AddAllowedValueRangeToResp(struct dxml_doc *xdoc,
                                                const struct UMS_TFM_ValueRangeParam *param)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_OK;

    UMS_DECLARE_FN();
    status = UMS_DXML_open_element(xdoc, U("allowedValueRange"));

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        UMS_LOG_ERROR(("Failed to add allowedValueList element (0x%08x)", status));
    }
    else
    {
        if (NULL != param->unit)
        {
            UMS_LOG_DBG(("Adding Unit = %s ", param->unit));

            status = UMS_DXML_add_attribute(xdoc,
                                            U("unit"),
                                            param->unit);

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("Failed to add unit (0x%08x).", status));
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if (NULL != param->scale)
            {
                UMS_LOG_DBG(("Adding scale = %s ", param->scale));

                status = UMS_DXML_add_attribute(xdoc,
                                                U("scale"),
                                                param->scale);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    UMS_LOG_ERROR(("Failed to add scale (0x%08x).", status));
                }
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_DBG(("Adding minimum = %s ", param->minimum));

            status = UMS_DXMLH_appendElementTextNode(xdoc,
                                                     U("minimum"),
                                                     param->minimum);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("Failed to add minimum element (0x%08x).", status));
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_DBG(("Adding maximum = %s ", param->maximum));

            status = UMS_DXMLH_appendElementTextNode(xdoc,
                                                     U("maximum"),
                                                     param->maximum);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("Failed to add maximum element (0x%08x).", status));
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if (NULL != param->step)
            {
                UMS_LOG_DBG(("Adding step = %s ", param->step));

                status = UMS_DXMLH_appendElementTextNode(xdoc,
                                                         U("step"),
                                                         param->step);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    UMS_LOG_ERROR(("Failed to add step element (0x%08x).", status));
                }
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = UMS_DXML_close_element(xdoc);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("Failed to close allowedValueRange element"));
            }
        }
    }
    return status;
}

/**
 * Adds a <parameter> element to the response document of the below format
 *
 * <parameter name="Name" required="1">
 *
 * @param[in,out] xdoc - document which shall be updated
 * @param[in] param_name - name of the parameter
 * @param[in] required - value of required attribute
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */

static SYSTEM_STATUS AddParameterElement(struct dxml_doc *xdoc,
                                         const UMS_String param_name,
                                         bool required)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_OK;
    UMS_DECLARE_FN();

    status = UMS_DXML_open_element(xdoc, U("parameter"));
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        UMS_LOG_ERROR(("Failed to add parameter (0x%08x).", status));
    }
    else
    {
        status = UMS_DXML_add_attribute(xdoc, U("name"),
                                        param_name);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add name (0x%08x).", status));
        }
        else
        {
            const char *flag;
            flag = (required == true) ? "1" : "0";

            status = UMS_DXML_add_attribute(xdoc,
                                            U("required"),
                                            (const uint8_t *)flag);

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("Failed to add required (0x%08x).", status));
            }
        }
    }
    return status;
}


/**
 * Adds a parameter value list XML fragment to the response doc of the below format
 *
 *   <parameter name="Algorithm" required="1">
 *   <allowedValueList>
 *   <allowedValue>On</allowedValue>
 *   <allowedValue>Off<allowedValue>
 *   <allowedValueList>
 *   <defaultValue>On</defaultValue>
 *   </parameter>
 *   </parameterList>
 *
 * @param[in,out] xdoc - document which shall be updated
 * @param[in] list_param_array - list of parameters and its values
 * @param[in] num_list_params - number of parameters in list_param_array
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */

static SYSTEM_STATUS AddParamValueListToResp(struct dxml_doc *xdoc,
                                             struct UMS_TFM_ValueListParam *list_param_array,
                                             uint32_t num_list_params)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_OK;
    uint32_t list_indx = 0u;
    struct UMS_TFM_ValueListParam *param = NULL;
    UMS_DECLARE_FN();

    for (list_indx = 0u; ((list_indx < num_list_params) &&
                           (status == UMS_STATUS_DXML_OK)); list_indx++)
    {
        param = &list_param_array[list_indx];

        UMS_LOG_DBG(("Adding Parameter_name = %s required = %d",
                     param->param_name, param->required));

        status = AddParameterElement(xdoc, param->param_name, param->required);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = AddAllowedValueListToResp(xdoc, param);

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("AddAllowedValueListToResp failed (0x%08x). list_indx = %u ",
                              status, list_indx));
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if (NULL != param->default_value)
            {
                UMS_LOG_DBG(("Adding defaultValue = %s ", param->defaultValue));

                status = UMS_DXMLH_appendElementTextNode(xdoc,
                                                         U("defaultValue"),
                                                         param->default_value);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    UMS_LOG_ERROR(("Failed to add defaultValue (0x%08x). list_indx = %u ",
                                  status, list_indx));
                }
            }

            if (SYSTEM_STATUS_IS_OK(status))
            {
                /* Close the parameter element */
                status = UMS_DXML_close_element(xdoc);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    UMS_LOG_ERROR(("Failed to close parameter element (0x%08x).", status));
                }
            }
        }
    }
    return status;
}

/**
 * Adds a parameter value list XML fragment to the response doc of the below format
 *
 *   <parameter name="Angle" required="1">
 *   <allowedValueRange unit="deg" scale="LINEAR">
 *   <minimum>0</minimum>
 *   <maximum>270</maximum>
 *   <step>90</step>
 *   </allowedValueRange>
 *   <defaultValue>90</defaultValue>
 *   </parameter>
 *
 * @param[in,out] xdoc - document which shall be updated
 * @param[in] range_param_array - list of parameters and its values
 * @param[in] num_range_params - number of parameters in range_param_array
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */

static SYSTEM_STATUS AddParamValueRangeToResp(struct dxml_doc *xdoc,
                                              struct UMS_TFM_ValueRangeParam *range_param_array,
                                              uint32_t num_range_params)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_OK;
    uint32_t list_indx = 0u;
    struct UMS_TFM_ValueRangeParam *param = NULL;
    UMS_DECLARE_FN();

    for (list_indx = 0u; ((list_indx < num_range_params) &&
                           (status == UMS_STATUS_DXML_OK)); list_indx++)
    {
        param = &range_param_array[list_indx];

        UMS_LOG_DBG(("Adding Parameter_name = %s required = %d",
                     param->param_name, param->required));

        status = AddParameterElement(xdoc, param->param_name, param->required);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = AddAllowedValueRangeToResp(xdoc, param);
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if (NULL != param->default_value)
            {
                UMS_LOG_DBG(("Adding defaultValue = %s ", param->defaultValue));

                status = UMS_DXMLH_appendElementTextNode(xdoc,
                                                         U("defaultValue"),
                                                         param->default_value);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    UMS_LOG_ERROR(("Failed to add defaultValue (0x%08x). list_indx = %u ",
                                  status, list_indx));
                }
            }

            if (SYSTEM_STATUS_IS_OK(status))
            {
                /* Close the parameter element */
                status = UMS_DXML_close_element(xdoc);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    UMS_LOG_ERROR(("Failed to close parameter element (0x%08x).", status));
                }
            }
        }
    }

    return status;
}

/**
 * Adds a TransformObject to the response in the below format
 *
 * <transformObject ObjectID="Object ID" resID="res@id property" status="Active | Completed | Pending | Error"
 *   errorReason="Error reason" resultObjectID="Resultant Object ID" resultResID="Result res@id"
 *   resultLength="Number of bytes produced by the Transform"
 *   resultPercentage="Result percentage">
 * </transformObject>
 *
 * @param[in,out] xdoc - document which shall be updated
 * @param[in] object - Transform Object to be added
 * @retval upnp_error
 */

static int32_t AddTransformObject(struct dxml_doc *xdoc,
                                  const struct UMS_TFM_TransfmObject *object)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_PARAM_ERROR;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

    UMS_DECLARE_FN();

    status = UMS_DXML_open_element(xdoc, U("transformObject"));
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        UMS_LOG_ERROR(("Failed to add transformObject (0x%08x)",
                       status));
    }
    else
    {
        UMS_LOG_DBG(("Adding ObjectID %s to response ", object->object_id));
        status = UMS_DXML_add_attribute(xdoc,
                        U("objectID"),
                        object->object_id);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add objectID (0x%08x)",
                           status));
        }
        else
        {
            status = UMS_DXML_add_attribute(xdoc,
                                     U("resID"), object->res_id);

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("Failed to add resID (0x%08x)",
                               status));
            }
        }

        if (SYSTEM_STATUS_IS_OK (status))
        {
            if ((object->state > UMS_TFM_ST_UNDEF) &&
                (object->state < UMS_TFM_ST_LASTVALUE))
            {
                const UMS_String status_str = f_transform_obj_state_map[object->state];
                if (NULL != status_str)
                {
                    UMS_LOG_DBG(("Adding transform object status %s",status_str));
                    status = UMS_DXML_add_attribute(xdoc,
                                            U("status"),
                                            status_str);

                    if (!SYSTEM_STATUS_IS_OK(status))
                    {
                        UMS_LOG_ERROR(("Failed to add status (0x%08x)",
                                       status));
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("Invalid state passed %u", object->state));
                    status = UMS_STATUS_DXML_INTERNAL_ERROR;
                }
            }
            else
            {
                UMS_LOG_ERROR(("Invalid object state passed %u",object->state));
                status = UMS_STATUS_DXML_INTERNAL_ERROR;
            }
        }

        if (SYSTEM_STATUS_IS_OK (status))
        {
            if ((object->error_reason > UMS_TFM_ERR_UNDEF) &&
                (object->error_reason < UMS_TFM_ERR_LASTVALUE))
            {
                if (object->state == UMS_TFM_ST_ERROR)
                {
                    const UMS_String error_str = f_transform_error_reason_map[object->error_reason];
                    UMS_LOG_DBG(("Adding transform errorReason %s",error_str));
                    status = UMS_DXML_add_attribute(xdoc,
                                            U("errorReason"),
                                            error_str);

                    if (!SYSTEM_STATUS_IS_OK(status))
                    {
                        UMS_LOG_ERROR(("Failed to add errorReason (0x%08x)",
                                       status));
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("Error reason not expeced in state %u",object->state));
                    status = UMS_STATUS_DXML_INTERNAL_ERROR;
                }
            }
            else if (object->error_reason == UMS_TFM_ERR_UNDEF)
            {
                /* No error reason to be added */
            }
            else
            {
                UMS_LOG_ERROR(("Invalid error_reason passed %u",object->error_reason));
                status = UMS_STATUS_DXML_INTERNAL_ERROR;
            }
        }


        if (SYSTEM_STATUS_IS_OK (status))
        {
            if (NULL != object->result_object_id)
            {
                UMS_LOG_DBG(("Adding resultObjectID %s to response ", object->result_object_id));
                status = UMS_DXML_add_attribute(xdoc,
                                                U("resultObjectID"),
                                                object->result_object_id);

                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    UMS_LOG_ERROR(("Failed to add resultObjectID (0x%08x)",
                                   status));
                }
            }
        }

        if (SYSTEM_STATUS_IS_OK (status))
        {
            if (NULL != object->result_res_id)
            {
                UMS_LOG_DBG(("Adding result_res_id %s to response ", object->result_res_id));
                status = UMS_DXML_add_attribute(xdoc,
                                                U("resultResID"),
                                                object->result_res_id);

                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    UMS_LOG_ERROR(("Failed to add resultResID (0x%08x)",
                                   status));
                }
            }
        }

        if (SYSTEM_STATUS_IS_OK (status))
        {
            uint8_t result_len_str[STR_FORMATTED_UINT64_STORAGE];

            UMS_FormatXuint64(object->result_length, result_len_str);

            UMS_LOG_DBG(("Adding result_length %s to response ", result_len_str));
            status = UMS_DXML_add_attribute(xdoc,
                                            U("resultLength"),
                                            result_len_str);

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("Failed to add result_len_str (0x%08x)",
                               status));
            }
        }


        if (SYSTEM_STATUS_IS_OK (status))
        {
            UMS_LOG_DBG(("Adding resultPercentage %u to response ", object->result_percentage));

            status = UMS_DXMLH_addAttributeUint(xdoc,
                                                U("resultPercentage"),
                                                object->result_percentage);

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("Failed to add resultPercentage (0x%08x)",
                               status));
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = UMS_DXML_close_element(xdoc);

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("Failed to close transformObject (0x%08x)",
                               status));
            }
            else
            {
                upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
            }
        }
    }

    return upnp_err;
}

/**
 * Formats the TransformList XML fragment which is used in response to the
 * GetAllAvailableTransforms and GetAllowedTransforms Actions
 *
 * @param[in,out] xdoc - response document which would be updated
 * @param[in] transform_list - the transform list
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */

static SYSTEM_STATUS FormatTransformList(struct dxml_doc *xdoc,
                                         const struct UMS_TFM_TransformList *transform_list)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_PARAM_ERROR;
    uint32_t indx = 0u;

    UMS_DECLARE_FN();
    status = UMS_CDSS_DXML_AddTransformNSElement(xdoc,
                                                 U("TransformList"),
                                                 U(NSURI_AV_CDS_AV_SAT),
                                                 NS_AV_SAT_SCHEMA_LOC);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        UMS_LOG_ERROR(("Failed to add TransformList (0x%08x).", status));
    }
    else if (NULL != transform_list)
    {
        struct UMS_TFM_Transfm *curr_tfm = NULL;
        for (indx = 0u; ((indx < transform_list->num_transform_list_entries) &&
                        (status == UMS_STATUS_DXML_OK)); indx++)
        {
            curr_tfm = &(transform_list->transform_list[indx]);
            status = UMS_DXML_open_element(xdoc, U("transform"));

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("Failed to add transform element (0x%08x). indx = %u ",
                               status, indx));
            }
            else
            {
                UMS_LOG_DBG(("Adding transform name = %s", curr_tfm->name));
                status = UMS_DXML_add_attribute(xdoc, U("name"),
                                                curr_tfm->name);
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    UMS_LOG_ERROR(("Failed to add name attribute (0x%08x). indx = %u ",
                                   status, indx));
                }
                else
                {
                    if (curr_tfm->friendly_name != NULL)
                    {
                        UMS_LOG_DBG(("Adding friendly_name = %s", curr_tfm->friendly_name));
                        status = UMS_DXMLH_appendElementTextNode(xdoc, U("friendlyName"),
                                                                 curr_tfm->friendly_name);
                        if (!SYSTEM_STATUS_IS_OK(status))
                        {
                            UMS_LOG_ERROR(("Failed to add friendlyName (0x%08x). indx = %u ",
                                           status, indx));
                        }
                    }
                }

                if (SYSTEM_STATUS_IS_OK(status))
                {
                    status = UMS_DXML_open_element(xdoc, U("parameterList"));
                    if (!SYSTEM_STATUS_IS_OK(status))
                    {
                        UMS_LOG_ERROR(("Failed to open parameterList(0x%08x). indx = %u ",
                                      status, indx));
                    }
                    else
                    {
                        status = AddParamValueListToResp(xdoc,
                                                         curr_tfm->list_param_array,
                                                         curr_tfm->num_list_params);

                        if (!SYSTEM_STATUS_IS_OK(status))
                        {
                            UMS_LOG_ERROR(("AddParamValueListToResp failed (0x%08x). indx = %u ",
                                           status, indx));
                        }
                        else
                        {
                            status = AddParamValueRangeToResp(xdoc,
                                                              curr_tfm->range_param_array,
                                                              curr_tfm->num_range_params);
                            if (!SYSTEM_STATUS_IS_OK(status))
                            {
                                UMS_LOG_ERROR(("AddParamValueRangeToResp failed (0x%08x). indx = %u ",
                                              status, indx));
                            }
                            else
                            {
                                status = UMS_DXML_close_element(xdoc);
                                if (!SYSTEM_STATUS_IS_OK(status))
                                {
                                    UMS_LOG_ERROR(("failed to close parameterList element (0x%08x). indx = %u ",
                                                   status, indx));
                                }
                            }
                        }
                    }
                }

                if (SYSTEM_STATUS_IS_OK(status))
                {
                    /* Close the transform element */
                    status = UMS_DXML_close_element(xdoc);
                    if (!SYSTEM_STATUS_IS_OK(status))
                    {
                        UMS_LOG_ERROR(("failed to close transform element (0x%08x). indx = %u ",
                                       status, indx));
                    }
                }
            }
        }
    }
    else
    {
        /* Nothing to be done here */
    }

    /* Close the transformList element */
    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Close the transform element */
        status = UMS_DXML_close_element(xdoc);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("failed to close transformlist element (0x%08x).", status));
        }
    }

    return status;
}

/**
 * Formats the Transform Task result response in the below format
 *
 * <TransformTaskResult xmlns="urn:schemas-upnp-org:av:strr"
 * xmlns:xsd="http://www.w3.org/2001/XMLSchema" xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance"
 * xsi:schemaLocation="urn:schemas-upnp-org:av:strr http://www.upnp.org/schemas/av/strr.xsd">
 *    <transformTaskID>Identifier of the Transform task</transformTaskID>
 *    <transformTaskState>State of the Transform task</transformTaskState>
 *    <transformTaskPercentage>Progress of the Transform task as percentage value</transformTaskPercentage>
 *    <transformTaskProgressMessage>Message about progress of Transform task</transformTaskProgressMessage>
 *    <transformObjectList>
 *        <transformObject ObjectID="Object ID" resID="res@id property" status="Active | Completed | Pending | Error"
 *            errorReason="Error reason" resultObjectID="Resultant Object ID" resultResID="Result res@id"
 *            resultLength="Number of bytes produced by the Transform"
 *            resultPercentage="Result percentage">
 *        </transformObject>
 *        <!-- Other Transform objects go here -->
 *    </transformObjectList>
 * </TransformTaskResult>
 *
 * @param[in,out] xdoc - document which shall be updated
 * @param[in] transform_task_result - Transform task result
 * @retval upnp_error
 */

static int32_t FormatTransformTaskResult(struct dxml_doc *xdoc,
                                         const struct UMS_TFM_TransformTaskResult *transform_task_result)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_PARAM_ERROR;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

    UMS_DECLARE_FN();
    status = UMS_CDSS_DXML_AddTransformNSElement(xdoc,
                                                 U("TransformTaskResult"),
                                                 U(NSURI_AV_CDS_AV_STRR),
                                                 NS_AV_STRR_SCHEMA_LOC);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        UMS_LOG_ERROR(("Failed to add TransformTaskResult (0x%08x).", status));
    }
    else
    {
        status = UMS_DXMLH_appendElementTextNode(xdoc, U("transformTaskID"),
                                                 transform_task_result->transform_task_id);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add transformTaskID (0x%08x)", status));
        }
        else
        {
            if ((transform_task_result->transform_task_state > UMS_TFM_ST_UNDEF) &&
                (transform_task_result->transform_task_state < UMS_TFM_ST_LASTVALUE))
            {
                UMS_LOG_DBG(("Adding state = %s ",
                            f_transform_state_map[transform_task_result->transform_task_state]));

                status = UMS_DXMLH_appendElementTextNode(xdoc,
                                                         U("transformTaskState"),
                                                         f_transform_state_map[transform_task_result->transform_task_state]);


                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    UMS_LOG_ERROR(("Failed to add transformTaskState (0x%08x)", status));
                }
            }
            else
            {
                UMS_LOG_ERROR(("Invalid transform state passed %u",
                               transform_task_result->transform_task_state));
                status = UMS_STATUS_DXML_INTERNAL_ERROR;
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_DBG(("Adding transformTaskPercentage = %u ",
                         transform_task_result->transform_task_percentage));

            status = UMS_DXMLH_appendElementAndTextNodeUInt(xdoc,
                                    U("transformTaskPercentage"),
                                    transform_task_result->transform_task_percentage);

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("Failed to add transformTaskPercentage (0x%08x)",
                               status));
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if (NULL != transform_task_result->transform_task_progress_message)
            {
                status = UMS_DXMLH_appendElementTextNode(xdoc,
                             U("transformTaskProgressMessage"),
                             transform_task_result->transform_task_progress_message);


                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    UMS_LOG_ERROR(("Failed to add transformTaskProgressMessage (0x%08x)", status));
                }
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = UMS_DXML_open_element(xdoc, U("transformObjectList"));

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_ERROR(("Failed to add transformObjectList (0x%08x)",
                               status));
            }
            else
            {
                uint32_t indx = 0u;
                upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

                for (indx = 0u; ((indx < transform_task_result->num_objects) &&
                        (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)); indx++)
                {
                    upnp_err = AddTransformObject(xdoc,
                                                  &(transform_task_result->object_array[indx]));
                }

                if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    status = UMS_DXML_close_element(xdoc);

                    if (!SYSTEM_STATUS_IS_OK(status))
                    {
                        UMS_LOG_ERROR(("Failed to close transformObjectList (0x%08x)",
                                       status));
                        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    }
                }

                /* Close the TransformTaskResult element */
                if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    /* Close the transform element */
                    status = UMS_DXML_close_element(xdoc);
                    if (!SYSTEM_STATUS_IS_OK(status))
                    {
                        UMS_LOG_ERROR(("failed to close TransformTaskResult element (0x%08x).", status));
                    }
                }
            }
        }
    }
    return upnp_err;
}

/**
 * Formats the Transform List XML document which is used in
 * GetAllAvailableTransforms and GetAllowedTransforms Actions
 *
 *
 * @param[in] resp_element - XML element where the response would be appended
 * @param[in] transform_list - the transform list
 * @param[in] ele_name - Name of the response elemnt
 * @retval upnp_error
 */

static int32_t FormatTransformListDoc(SYSTEMUTIL_XML_Element_t resp_element,
                                      const struct UMS_TFM_TransformList *transform_list,
                                      const UMS_String ele_name)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    struct dxml_doc res;
    SYSTEM_STATUS status;
    uint8_t *tfm_list = NULL;

    UMS_DECLARE_FN();
    /* Allocate TransformsList document - this will be rendered to text and appended
     * as a child element
     */
    if (!SYSTEM_STATUS_IS_OK(UMS_DXMLH_getUpnpRespDoc(&res)))
    {
        UMS_LOG_ERROR(("Failed to init result document."));
    }
    else
    {
        status = FormatTransformList(&res, transform_list);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            size_t len = 0u;
            if (SYSTEM_STATUS_IS_OK(UMS_DXMLH_finaliseUpnpRespDoc(&res,
                                                                  &tfm_list,
                                                                  &len)))
            {
                if (SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode(
                                                  (SYSTEMUTIL_XML_Node_t)resp_element,
                                                  ele_name,
                                                  tfm_list,
                                                  NULL)))
                {
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                }
                else
                {
                    UMS_LOG_ERROR(("Failed to append TransformList node "));
                }
            }
            else
            {
                UMS_LOG_ERROR(("Failed to finalise UpnpResponsedoc "));
            }
        }
        UMS_DXMLH_releaseUpnpRespDoc(&res);
    }

    return upnp_err;
}

/**
 * Formats the TransformTaskResult XML document
 *
 *
 * @param[in] resp_element - XML element where the response would be appended
 * @param[in] transform_task_result - the transform task result
 * @retval upnp_error
 */
static int32_t FormatTransformTaskResultDoc(SYSTEMUTIL_XML_Element_t resp_element,
                                            const struct UMS_TFM_TransformTaskResult *transform_task_result)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    struct dxml_doc res;
    uint8_t *tfm_task_res = NULL;

    UMS_DECLARE_FN();

    /* Allocate TransformTaskResult document - this will be rendered to text and appended
     * as a child element
     */
    if (!SYSTEM_STATUS_IS_OK(UMS_DXMLH_getUpnpRespDoc(&res)))
    {
        UMS_LOG_ERROR(("Failed to init result document."));
    }
    else
    {
        upnp_err = FormatTransformTaskResult(&res, transform_task_result);

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            size_t len = 0u;
            if (SYSTEM_STATUS_IS_OK(UMS_DXMLH_finaliseUpnpRespDoc(&res,
                                                                  &tfm_task_res,
                                                                  &len)))
            {
                if (SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode(
                                                  (SYSTEMUTIL_XML_Node_t)resp_element,
                                                  U("TransformTaskResult"),
                                                  tfm_task_res,
                                                  NULL)))
                {
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                }
                else
                {
                    UMS_LOG_ERROR(("Failed to append TransformTaskResult node "));
                }
            }
            else
            {
                UMS_LOG_ERROR(("Failed to finalise UpnpResponsedoc "));
            }
        }
        UMS_DXMLH_releaseUpnpRespDoc(&res);
    }

    return upnp_err;
}


/**
 * Formats the response XML for GetAllAvailableTransforms action
 *
 * @param[in] action_response - response XML
 * @param[in] transform_list - the transform list
 * @retval upnp_error
 */

static int32_t FormatGetAllAvailTfmsResp(SYSTEMUTIL_XML_Node_t action_response,
                                         struct UMS_TFM_TransformList *transform_list)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    SYSTEMUTIL_XML_Element_t resp_element;

    UMS_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendNewChildElementNS(action_response,
                                U("u:GetAllAvailableTransformsResponse"),
                                U("xmlns:u"),
                                UMS_CDSS_GetCDSNSURI(UMS_CDSS_GetCDSVersion()),
                                &resp_element)))
    {
        UMS_LOG_ERROR(("Failed to create <GetAllAvailableTransformsResponse> element."));
    }
    else
    {
        upnp_err = FormatTransformListDoc(resp_element,
                                          transform_list,
                                          U("AllAvailableTransforms"));
    }

    return upnp_err;
}

/**
 * Formats the response XML for GetAllowedTransforms action
 *
 * @param[in] action_response - response XML
 * @param[in] transform_list - the transform list
 * @retval upnp_error
 */

static int32_t FormatGetAllowedTfmsResp(SYSTEMUTIL_XML_Node_t action_response,
                                        struct UMS_TFM_TransformList *transform_list)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    SYSTEMUTIL_XML_Element_t resp_element;

    UMS_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendNewChildElementNS(action_response,
                                U("u:GetAllowedTransformsResponse"),
                                U("xmlns:u"),
                                UMS_CDSS_GetCDSNSURI(UMS_CDSS_GetCDSVersion()),
                                &resp_element)))
    {
        UMS_LOG_ERROR(("Failed to create <GetAllowedTransformsResponse> element."));
    }
    else
    {
        upnp_err = FormatTransformListDoc(resp_element,
                                          transform_list,
                                          U("AllowedTransforms"));
    }

    return upnp_err;
}

/**
 * Formats the response XML for GetTransformTaskResult action
 *
 * @param[in] action_response - response XML
 * @param[in] transform_task_result - the transform task result
 * @retval upnp_error
 */
static int32_t FormatGetTfmTaskResultResp(SYSTEMUTIL_XML_Node_t action_response,
                                          struct UMS_TFM_TransformTaskResult *transform_task_result)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    SYSTEMUTIL_XML_Element_t resp_element;

    UMS_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendNewChildElementNS(action_response,
                                U("u:GetTransformTaskResultResponse"),
                                U("xmlns:u"),
                                UMS_CDSS_GetCDSNSURI(UMS_CDSS_GetCDSVersion()),
                                &resp_element)))
    {
        UMS_LOG_ERROR(("Failed to create <GetTransformTaskResultResponse> element."));
    }
    else
    {
        upnp_err = FormatTransformTaskResultDoc(resp_element,
                                                transform_task_result);

    }

    return upnp_err;
}

/**
 * Formats the response XML for X_NDS_GetTransformTaskQueuePositionResponse action
 *
 * @param[in] action_response - response XML
 * @param[in] queue_position - the transform task queue position
 * @param[in] queue_size - the queue size
 * @retval upnp_error
 */

static int32_t FormatGetTfmPositionResp(SYSTEMUTIL_XML_Node_t action_response,
                                        uint32_t queue_position,
                                        uint32_t queue_size)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    SYSTEMUTIL_XML_Element_t resp_element;
    uint8_t str_buffer[UMS_FMT_STR_FORMATTED_UINT_STORAGE];

    UMS_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendNewChildElementNS(action_response,
                                U("u:X_NDS_GetTransformTaskQueuePositionResponse"),
                                U("xmlns:u"),
                                UMS_CDSS_GetCDSNSURI(UMS_CDSS_GetCDSVersion()),
                                &resp_element)))
    {
        UMS_LOG_ERROR(("Failed to create <X_NDS_GetTransformTaskQueuePosition> element."));
    }
    else
    {
        UMS_FormatUint32(queue_position, str_buffer);
        if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                 U("QueuePosition"),
                                 str_buffer,
                                 NULL)))
        {
            UMS_LOG_ERROR(("Failed to append QueuePosition node "));
        }
        else
        {
            str_buffer[0] = (uint8_t)'\0';

            UMS_FormatUint32(queue_size, str_buffer);

            if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                     U("QueueSize"),
                                     str_buffer,
                                     NULL)))
            {
                UMS_LOG_ERROR(("Failed to append QueueSize node "));
            }
            else
            {
                upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
            }
        }
    }

    return upnp_err;
}

/**
 * Handles the Start Transform request.
 * Parses the input XML and calls the registered client callback to handle the same
 *
 *
 * @param[in] action_request - Request XML
 * @param[in] action_response - Response XML
 * @param[in] cookie - cookie received from SSM
 */
static void HandleStartTransformTask(SYSTEMUTIL_XML_Node_t action_request,
                                     SYSTEMUTIL_XML_Node_t action_response,
                                     void *cookie)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    uint32_t list_size = 0u;
    uint32_t indx = 0u;
    struct cds_transform_res_desc *res_desc_list = NULL;
    struct UMS_TFM_ResourceDesc *resource_array = NULL;
    struct UMS_TFM_Setting settings;
    bool overwrite = false;
    bool rollback = false;
    struct UMS_TFM_Callbacks *cbs = NULL;
    SYSTEM_STATUS status = UMS_TFM_STATUS_FAILED;

    UMS_DECLARE_FN();

    memset(&settings, 0 ,sizeof(settings));

    upnp_err = ParseTransformRescDesc(action_request, &res_desc_list,
                                      &list_size);

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        for(indx = 0u; ((indx <list_size) &&
            (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)); indx++)
        {
            upnp_err = GetCDSObjectHandle(&(res_desc_list[indx]));

            if (upnp_err == UPNP_SOAP_E_CDS_NO_SUCH_OBJECT)
            {
                upnp_err = UPNP_SOAP_E_CDS_NO_SUCH_RESOURCE;
            }
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err = ParseTransformSettings(action_request, &settings);
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err = ParseTransformFlags(action_request, &overwrite, &rollback);
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        resource_array = UMS_SV_calloc((size_t)list_size, sizeof(*resource_array));
        if (NULL != resource_array)
        {
            for (indx=0u; indx < list_size; indx++)
            {
                resource_array[indx].object = res_desc_list[indx].object;
                resource_array[indx].cont_priv = res_desc_list[indx].cont_priv;
                resource_array[indx].res_id = res_desc_list[indx].res_id;
            }
        }
        else
        {
            UMS_LOG_ERROR(("Memory Allocation failed !!"));
            upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        cbs = GetTransformCbs();
        if ((NULL != cbs) && (NULL != cbs->start_transfm_task))
        {
            /* alloc a structure to remember the SSM request details. */
            struct ssm_req_info *req = UMS_SV_alloc(sizeof(*req));

            if (req != NULL)
            {
                strcpy(req->action_name, "StartTransformTask");
                req->action_request = action_request;
                req->action_response = action_response;
                req->cookie = cookie;

                status = cbs->start_transfm_task(resource_array, list_size , &settings,
                                                 overwrite, rollback, (void *)req);

                if (UMS_TFM_STATUS_OK != status)
                {
                    UMS_LOG_ERROR(("start_transfm_task callback failed !! status %x",status));
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    (void)UMS_SV_free(req);
                }
            }
            else
            {
                UMS_LOG_ERROR(("Memory allocation failed !!"));
                upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
            }
        }
        else
        {
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
        }
    }

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        const char *upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        (void)UMS_CDSS_SSM_SendResponse("StartTransformTask",
                                        action_request,
                                        action_response,
                                        upnp_err,
                                        upnp_err_txt,
                                        cookie);
    }

    FreeTransformSettingsMem(&settings);

    if (NULL != res_desc_list)
    {
        FreeTransformDescListMem(res_desc_list, list_size);
    }

    if (NULL != resource_array)
    {
        (void)UMS_SV_free(resource_array);
    }

    return;
}


/**
 * Handles the GetCurrentTransformStatusList request
 * Parses the input XML and calls the registered client callback to handle the same
 *
 *
 * @param[in] action_request - Request XML
 * @param[in] action_response - Response XML
 * @param[in] cookie - cookie received from SSM
 */

static void HandleGetCurTransformStatusList(SYSTEMUTIL_XML_Node_t action_request,
                                            SYSTEMUTIL_XML_Node_t action_response,
                                            void *cookie)
{
    struct UMS_TFM_Callbacks *cbs = NULL;
    SYSTEM_STATUS status = UMS_TFM_STATUS_FAILED;
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;

    UMS_DECLARE_FN();
    UMS_LOG_INFO(("GetCurrentTransformStatusList request received"));

    cbs = GetTransformCbs();
    if ((NULL != cbs) && (NULL != cbs->get_cur_transfm_st_list))
    {
        /* alloc a structure to remember the SSM request details. */
        struct ssm_req_info *req = UMS_SV_alloc(sizeof(*req));

        upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

        if (req != NULL)
        {
            strcpy(req->action_name, "GetCurrentTransformStatusList");
            req->action_request = action_request;
            req->action_response = action_response;
            req->cookie = cookie;

            status = cbs->get_cur_transfm_st_list((void *)req);

            if (UMS_TFM_STATUS_OK != status)
            {
                UMS_LOG_ERROR(("get_cur_transfm_st_list callback failed !! status %x",status));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                (void)UMS_SV_free(req);
            }
        }
        else
        {
            UMS_LOG_ERROR(("Memory allocation failed !!"));
            upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
        }
    }
    else
    {
        UMS_LOG_ERROR(("Required callback not registered !!"));
    }

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        const char *upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        UMS_LOG_WARN(("Sending error response for GetCurrentTransformStatusList upnp_err = %d upnp_err_txt = %s",
                      upnp_err, upnp_err_txt));

        (void)UMS_CDSS_SSM_SendResponse("GetCurrentTransformStatusList",
                                        action_request,
                                        action_response,
                                        upnp_err,
                                        upnp_err_txt,
                                        cookie);
    }

    return;
}

/**
 * Handles the GetAllAvailableTransforms request
 * Parses the input XML and calls the registered client callback to handle the same
 *
 *
 * @param[in] action_request - Request XML
 * @param[in] action_response - Response XML
 * @param[in] cookie - cookie received from SSM
 */

static void HandleGetAllAvailableTransforms(SYSTEMUTIL_XML_Node_t action_request,
                                            SYSTEMUTIL_XML_Node_t action_response,
                                            void *cookie)
{
    struct UMS_TFM_Callbacks *cbs = NULL;
    SYSTEM_STATUS status = UMS_TFM_STATUS_FAILED;
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;

    UMS_DECLARE_FN();
    UMS_LOG_INFO(("GetAllAvailableTransforms request received"));

    cbs = GetTransformCbs();
    if ((NULL != cbs) && (NULL != cbs->get_all_avail_transfm))
    {
        /* alloc a structure to remember the SSM request details. */
        struct ssm_req_info *req = UMS_SV_alloc(sizeof(*req));

        upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

        if (req != NULL)
        {
            strcpy(req->action_name, "GetAllAvailableTransforms");
            req->action_request = action_request;
            req->action_response = action_response;
            req->cookie = cookie;

            status = cbs->get_all_avail_transfm((void *)req);

            if (UMS_TFM_STATUS_OK != status)
            {
                UMS_LOG_ERROR(("get_all_avail_transfm callback failed !! status %x",status));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                (void)UMS_SV_free(req);
            }
        }
        else
        {
            UMS_LOG_ERROR(("Memory allocation failed !!"));
            upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
        }
    }
    else
    {
        UMS_LOG_ERROR(("Required callback not registered !!"));
    }

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        const char *upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        UMS_LOG_WARN(("Sending error response for GetAllAvailableTransforms upnp_err = %d upnp_err_txt = %s",
                      upnp_err, upnp_err_txt));

        (void)UMS_CDSS_SSM_SendResponse("GetAllAvailableTransforms",
                                        action_request,
                                        action_response,
                                        upnp_err,
                                        upnp_err_txt,
                                        cookie);
    }

    return;
}

/**
 * Handles the GetAllowedTransforms request
 * Parses the input XML and calls the registered client callback to handle the same
 *
 *
 * @param[in] action_request - Request XML
 * @param[in] action_response - Response XML
 * @param[in] cookie - cookie received from SSM
 */

static void HandleGetAllowedTransforms(SYSTEMUTIL_XML_Node_t action_request,
                                       SYSTEMUTIL_XML_Node_t action_response,
                                       void *cookie)
{
    struct UMS_TFM_Callbacks *cbs = NULL;
    SYSTEM_STATUS status = UMS_TFM_STATUS_FAILED;
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
    struct cds_transform_res_desc cds_res_desc;
    struct UMS_TFM_ResourceDesc tfm_res_desc;

    UMS_DECLARE_FN();
    UMS_LOG_INFO(("GetAllowedTransforms request received"));

    memset(&cds_res_desc, 0 , sizeof(cds_res_desc));
    memset(&tfm_res_desc, 0 , sizeof(tfm_res_desc));

    upnp_err = ParseTransformResObject(action_request, &cds_res_desc);

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err = GetCDSObjectHandle(&cds_res_desc);

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            tfm_res_desc.res_id = cds_res_desc.res_id;
            tfm_res_desc.cont_priv = cds_res_desc.cont_priv;
            tfm_res_desc.object = cds_res_desc.object;
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        cbs = GetTransformCbs();
        if ((NULL != cbs) && (NULL != cbs->get_allowed_transfms))
        {
            /* alloc a structure to remember the SSM request details. */
            struct ssm_req_info *req = UMS_SV_alloc(sizeof(*req));

            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

            if (req != NULL)
            {
                strcpy(req->action_name, "GetAllowedTransforms");
                req->action_request = action_request;
                req->action_response = action_response;
                req->cookie = cookie;

                status = cbs->get_allowed_transfms(&tfm_res_desc, (void *)req);

                if (UMS_TFM_STATUS_OK != status)
                {
                    UMS_LOG_ERROR(("get_allowed_transfms callback failed !! status %x",status));
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    (void)UMS_SV_free(req);
                }
            }
            else
            {
                UMS_LOG_ERROR(("Memory allocation failed !!"));
                upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
            }
        }
        else
        {
            UMS_LOG_ERROR(("Required callback not registered !!"));
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
        }
    }

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        const char *upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        UMS_LOG_WARN(("Sending error response for GetAllowedTransforms upnp_err = %d upnp_err_txt = %s",
                      upnp_err, upnp_err_txt));

        (void)UMS_CDSS_SSM_SendResponse("GetAllowedTransforms",
                                        action_request,
                                        action_response,
                                        upnp_err,
                                        upnp_err_txt,
                                        cookie);
    }

    FreeTransformResDesc(&cds_res_desc);

    return;
}


/**
 * Handles the CancelTransformTask request
 * Parses the input XML and calls the registered client callback to handle the same
 *
 *
 * @param[in] action_request - Request XML
 * @param[in] action_response - Response XML
 * @param[in] cookie - cookie received from SSM
 */

static void HandleCancelTransformTask(SYSTEMUTIL_XML_Node_t action_request,
                                      SYSTEMUTIL_XML_Node_t action_response,
                                      void *cookie)
{
    struct UMS_TFM_Callbacks *cbs = NULL;
    SYSTEM_STATUS status = UMS_TFM_STATUS_FAILED;
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
    const UMS_String transform_task_id = NULL;

    UMS_DECLARE_FN();
    UMS_LOG_INFO(("CancelTransformTask request received "));

    transform_task_id = UMS_IXML_NodeGetChildElementValue(action_request,
                                                          U("TransformTaskID"));

    if (NULL == transform_task_id)
    {
        UMS_LOG_ERROR(("Failed to retrieve transform Task ID "));
        upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    }
    else
    {
        UMS_LOG_DBG(("Cancel Transform for transform task id = %s",transform_task_id));
        upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

        if (!SYSTEM_STATUS_IS_OK(
                UMS_IXML_AppendNewChildElementNS(
                        action_response,
                        U("u:CancelTransformTaskResponse"),
                        U("xmlns:u"),
                        UMS_CDSS_GetCDSNSURI(UMS_CDSS_GetCDSVersion()),
                        NULL)))
        {
            UMS_LOG_ERROR(("Failed to add response node."));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            cbs = GetTransformCbs();
            if ((NULL != cbs) && (NULL != cbs->cancel_transfm_task))
            {
               /* alloc a structure to remember the SSM request details. */
               struct ssm_req_info *req = UMS_SV_alloc(sizeof(*req));

               if (req != NULL)
               {
                   strcpy(req->action_name, "CancelTransformTask");
                   req->action_request = action_request;
                   req->action_response = action_response;
                   req->cookie = cookie;

                   status = cbs->cancel_transfm_task(transform_task_id, (void *)req);

                   if (UMS_TFM_STATUS_OK != status)
                   {
                       UMS_LOG_ERROR(("cancel_transfm_task callback failed !! status 0x%x",status));
                       upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                       (void)UMS_SV_free(req);
                   }
               }
               else
               {
                   UMS_LOG_ERROR(("Memory allocation failed !!"));
                   upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
               }
            }
            else
            {
                UMS_LOG_ERROR(("Required callback not registered !!"));
                upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
            }
        }
    }

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        const char *upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        UMS_LOG_WARN(("Sending error response for CancelTransformTask upnp_err = %d upnp_err_txt = %s",
                      upnp_err, upnp_err_txt));

        (void)UMS_CDSS_SSM_SendResponse("CancelTransformTask",
                                        action_request,
                                        action_response,
                                        upnp_err,
                                        upnp_err_txt,
                                        cookie);
    }

    return;
}

/**
 * Handles the GetTransformTaskResult request
 * Parses the input XML and calls the registered client callback to handle the same
 *
 *
 * @param[in] action_request - Request XML
 * @param[in] action_response - Response XML
 * @param[in] cookie - cookie received from SSM
 */
static void HandleGetTransformTaskResult(SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_response,
                                         void *cookie)
{
    struct UMS_TFM_Callbacks *cbs = NULL;
    SYSTEM_STATUS status = UMS_TFM_STATUS_FAILED;
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
    const UMS_String transform_task_id = NULL;
    struct UMS_TFM_TransfmTaskResultFilter result_filter;

    UMS_DECLARE_FN();
    UMS_LOG_INFO(("GetTransformResult request received "));

    memset(&result_filter, 0 , sizeof(result_filter));

    transform_task_id = UMS_IXML_NodeGetChildElementValue(action_request,
                                                          U("TransformTaskID"));

    if (NULL == transform_task_id)
    {
        UMS_LOG_ERROR(("Failed to retrieve transform ID "));
        upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    }
    else
    {
        upnp_err = RetrieveTransformResultFilter(action_request, &result_filter);
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        cbs = GetTransformCbs();
        if ((NULL != cbs) && (NULL != cbs->get_transfm_task_result))
        {
           /* alloc a structure to remember the SSM request details. */
           struct ssm_req_info *req = UMS_SV_alloc(sizeof(*req));

           if (req != NULL)
           {
               strcpy(req->action_name, "GetTransformTaskResult");
               req->action_request = action_request;
               req->action_response = action_response;
               req->cookie = cookie;

               status = cbs->get_transfm_task_result(transform_task_id,
                                                     &result_filter,
                                                     (void *)req);

               if (UMS_TFM_STATUS_OK != status)
               {
                   UMS_LOG_ERROR(("get_transfm_task_result callback failed !! status 0x%x",status));
                   upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                   (void)UMS_SV_free(req);
               }
           }
           else
           {
               UMS_LOG_ERROR(("Memory allocation failed !!"));
               upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
           }
        }
        else
        {
            UMS_LOG_ERROR(("Required callback not registered !!"));
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
        }
    }

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        const char *upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        UMS_LOG_WARN(("Sending error response for GetTransformTaskResult upnp_err = %d upnp_err_txt = %s",
                      upnp_err, upnp_err_txt));

        (void)UMS_CDSS_SSM_SendResponse("GetTransformTaskResult",
                                        action_request,
                                        action_response,
                                        upnp_err,
                                        upnp_err_txt,
                                        cookie);
    }

    return;
}

static void HandleGetTransformTaskPosition(SYSTEMUTIL_XML_Node_t action_request,
                                           SYSTEMUTIL_XML_Node_t action_response,
                                           void *cookie)
{
    struct UMS_TFM_Callbacks *cbs = NULL;
    SYSTEM_STATUS status = UMS_TFM_STATUS_FAILED;
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
    const UMS_String transform_task_id = NULL;

    UMS_DECLARE_FN();
    UMS_LOG_INFO(("GetTransformTaskPosition request received "));

    transform_task_id = UMS_IXML_NodeGetChildElementValue(action_request,
                                                          U("TransformTaskID"));

    if (NULL == transform_task_id)
    {
        UMS_LOG_ERROR(("Failed to retrieve transform ID "));
        upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    }
    else
    {
        UMS_LOG_INFO(("Transform Task id = %s", transform_task_id));

        cbs = GetTransformCbs();
        if ((NULL != cbs) && (NULL != cbs->get_transfm_task_position))
        {
           upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

           /* alloc a structure to remember the SSM request details. */
           struct ssm_req_info *req = UMS_SV_alloc(sizeof(*req));

           if (req != NULL)
           {
               strcpy(req->action_name, "X_NDS_GetTransformTaskQueuePosition");
               req->action_request = action_request;
               req->action_response = action_response;
               req->cookie = cookie;

               status = cbs->get_transfm_task_position(transform_task_id,
                                                       (void *)req);

               if (UMS_TFM_STATUS_OK != status)
               {
                   UMS_LOG_ERROR(("get_transfm_task_position callback failed !! status 0x%x",status));
                   upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                   (void)UMS_SV_free(req);
               }
           }
           else
           {
               UMS_LOG_ERROR(("Memory allocation failed !!"));
               upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
           }
        }
        else
        {
            UMS_LOG_ERROR(("Required callback not registered !!"));
        }
    }

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        const char *upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        UMS_LOG_WARN(("Sending error response for X_NDS_GetTransformTaskQueuePosition upnp_err = %d upnp_err_txt = %s",
                      upnp_err, upnp_err_txt));

        (void)UMS_CDSS_SSM_SendResponse("X_NDS_GetTransformTaskQueuePosition",
                                        action_request,
                                        action_response,
                                        upnp_err,
                                        upnp_err_txt,
                                        cookie);
    }

    return;
}

static void HandleSetTransformTaskPosition(SYSTEMUTIL_XML_Node_t action_request,
                                           SYSTEMUTIL_XML_Node_t action_response,
                                           void *cookie)
{
    struct UMS_TFM_Callbacks *cbs = NULL;
    SYSTEM_STATUS status = UMS_TFM_STATUS_FAILED;
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
    const UMS_String transform_task_id = NULL;
    const UMS_String position_str = NULL;
    uint32_t queue_position = 0u;

    UMS_DECLARE_FN();
    UMS_LOG_INFO(("SetTransformTaskPosition request received "));

    transform_task_id = UMS_IXML_NodeGetChildElementValue(action_request,
                                                          U("TransformTaskID"));

    if (NULL == transform_task_id)
    {
        UMS_LOG_ERROR(("Failed to retrieve transform ID "));
        upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    }
    else
    {
        UMS_LOG_INFO(("Transform Task id = %s", transform_task_id));

        position_str = UMS_IXML_NodeGetChildElementValue(action_request,
                                                         U("QueuePosition"));

        if (NULL != position_str)
        {
            upnp_err = parseUint(position_str, &queue_position);
            if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                UMS_LOG_INFO(("Queue position requested = %u", queue_position));
                if (queue_position == 0u)
                {
                    UMS_LOG_ERROR(("Zero is a Invalid queue position"));
                    upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
                }
                else
                {
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                }
            }
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        cbs = GetTransformCbs();
        if ((NULL != cbs) && (NULL != cbs->set_transfm_task_position))
        {
           /* alloc a structure to remember the SSM request details. */
           struct ssm_req_info *req = UMS_SV_alloc(sizeof(*req));

           if (req != NULL)
           {
               strcpy(req->action_name, "X_NDS_SetTransformTaskQueuePosition");
               req->action_request = action_request;
               req->action_response = action_response;
               req->cookie = cookie;

               status = cbs->set_transfm_task_position(transform_task_id,
                                                       queue_position,
                                                       (void *)req);

               if (UMS_TFM_STATUS_OK != status)
               {
                   UMS_LOG_ERROR(("set_transfm_task_position callback failed !! status 0x%x",status));
                   upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                   (void)UMS_SV_free(req);
               }
           }
           else
           {
               UMS_LOG_ERROR(("Memory allocation failed !!"));
               upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
           }
        }
        else
        {
            UMS_LOG_ERROR(("Required callback not registered !!"));
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
        }
    }

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        const char *upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        UMS_LOG_WARN(("Sending error response for X_NDS_SetTransformTaskQueuePosition upnp_err = %d upnp_err_txt = %s",
                      upnp_err, upnp_err_txt));

        (void)UMS_CDSS_SSM_SendResponse("X_NDS_SetTransformTaskQueuePosition",
                                        action_request,
                                        action_response,
                                        upnp_err,
                                        upnp_err_txt,
                                        cookie);
    }

    return;
}


/**
 * Callback function to post timer fired event.
 *
 * @param[in] handle - timer handle
 * @param[in] user_data_handle - handle for user data (not used)
 */
static void timerCallback(SYSTEMALARM_ALARM_HANDLE handle,
                          uint32_t user_data_handle)
{
    UMS_DECLARE_FN();

    if (handle == f_tfmupdateAlarmHdl)
    {
        (void)UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_TFM_STATUS_UPDATE_ALARM, NULL, 0u);
    }
    else
    {
        UMS_LOG_ERROR(("Timer handle not recognised (exp 0x%08x, actual 0x%08x)",
                       f_tfmupdateAlarmHdl, handle));
    }
}

/**
 * Starts the update timer.
 */
static void startUpdateTimer(void)
{
    SYSTEMALARM_ALARM_INFO alarm_info;

    UMS_DECLARE_FN();

    if (f_tfmupdateAlarmHdl != SYSTEMALARM_HANDLE_ILLEGAL)
    {
        UMS_LOG_INFO(("State variable timer in progress, nothing to do."));
    }
    else
    {
        alarm_info.is_absolute = false;
        alarm_info.alarm_data.rel_info.timeout =
                UMS_GetConfiguration()->cds_options.st_var_period_ms;
        alarm_info.alarm_data.rel_info.is_repeating = false;
        alarm_info.alarm_data.rel_info.user_data = (uint32_t)NULL;
        alarm_info.alarm_data.rel_info.callback = timerCallback;

        if (!SYSTEM_STATUS_IS_OK(SYSTEMALARM_Set(&alarm_info,
                                                 &f_tfmupdateAlarmHdl)))
        {
            UMS_LOG_ERROR(("Failed to set update alarm."));
            f_tfmupdateAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;
        }
    }
}

/**
 * Intialises the TransformStatus state variable document by allocating buffer and
 * adding the necessary XML elements
 * @param[in,out] res - DXML doc to be initialised
 */
static SYSTEM_STATUS InitialiseTfmStatusDoc(struct dxml_doc *xdoc)
{
    SYSTEM_STATUS status = UMS_TFM_STATUS_OK;
    uint32_t size = UMS_TFM_TRANSFORM_STATUS_UPDATE_MAX_SIZE;
    uint8_t *buff;

    UMS_DECLARE_FN();

    if (f_tfm_status_doc_initialised == false)
    {
        buff = UMS_SV_calloc(1u, size);

        if (buff != NULL)
        {
            if (!SYSTEM_STATUS_IS_OK(UMS_DXML_create_doc(xdoc, buff,
                                                         (size_t)size)))
            {
                UMS_LOG_ERROR(("Failed to create Transform Status document "));

                status = UMS_TFM_STATUS_FAILED;
            }
            else
            {
                if (!SYSTEM_STATUS_IS_OK(UMS_CDSS_DXML_AddTransformNSElement(xdoc,
                                                             U("TransformStatus"),
                                                             U(NSURI_AV_CDS_AV_STRR),
                                                             NS_AV_STRR_SCHEMA_LOC)))
                {
                    UMS_LOG_ERROR(("Failed to add TransformStatus element "));
                    status = UMS_TFM_STATUS_FAILED;
                }
                else
                {
                    if (!SYSTEM_STATUS_IS_OK(UMS_DXML_open_element(xdoc,
                                                  U("transformTaskIDList"))))
                    {
                        UMS_LOG_ERROR(("Failed to add transformTaskIDList element "));
                        status = UMS_TFM_STATUS_FAILED;
                    }
                    else
                    {
                        f_tfm_status_doc_initialised = true;
                    }
                }
            }

            if (status != UMS_TFM_STATUS_OK)
            {
                (void)UMS_SV_free((void *)buff);
            }
        }
        else
        {
            UMS_LOG_ERROR(("Memory allocation failed for %u bytes ",size));
            status = UMS_TFM_STATUS_FAILED;
        }
    }

    return status;
}

/**
 * Frees the TransformStatus state variable document by freeing the allocated buffer
 *
 */
static void FreeTfmStatusDoc(void)
{
    void *buff = NULL;

    if (f_tfm_status_doc_initialised == true)
    {
        buff = UMS_DXML_get_buffer(&f_transform_status_doc);
        if (NULL != buff)
        {
            (void)UMS_SV_free(buff);
            memset(&f_transform_status_doc, 0 , sizeof(f_transform_status_doc));
            f_tfm_status_doc_initialised = false;
        }
    }
}

/**
 * Notifies the TransformStatus state variable updated to SSM
 *
 */
static void NotifyTransformStatusUpdate(void)
{
    struct dxml_doc *res = &f_transform_status_doc;
    uint8_t *tfm_status_list = NULL;
    const char *st_var_name = "TransformStatus";
    size_t len;

    UMS_DECLARE_FN();

    if (f_tfm_status_doc_initialised == true)
    {
        /* Close transformTaskIDList element which was opened in InitialiseTfmStatusDoc */
        if (!SYSTEM_STATUS_IS_OK(UMS_DXML_close_element(res)))
        {
            UMS_LOG_ERROR(("Failed to close transformTaskIDList Element"));
        }
        else
        {
            /* Close the TransformStatus elemet which was opened in InitialiseTfmStatusDoc */
            if (!SYSTEM_STATUS_IS_OK(UMS_DXML_close_element(res)))
            {
                UMS_LOG_ERROR(("Failed to close Transform Status NS Element"));
            }
            else
            {
                if (SYSTEM_STATUS_IS_OK(UMS_DXMLH_finaliseUpnpRespDoc(res,
                                                                      &tfm_status_list,
                                                                      &len)))
                {
                    if (UMS_CDSS_SSM_SetStateVars((size_t)1u,
                                                  &st_var_name,
                                                  (const char **)&tfm_status_list)
                                                  != UMS_STATUS_OK)
                    {
                        UMS_LOG_ERROR(("Failed to set the TransformStatus state var with SSM"));
                    }
                }
            }
        }
    }
    FreeTfmStatusDoc();
}

/**
 * Queries the Updated TransformsStatus from the client caches it in to be notified
 * once the timer expires
 */
static int32_t UpdateTransformStatus(void *request_handle)
{
    SYSTEM_STATUS status = UMS_TFM_STATUS_OK;
    struct dxml_doc *res = NULL;
    struct UMS_TFM_TransformStatus *transfm_status_array = NULL;
    uint32_t num_status_entries = 0u;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    struct UMS_TFM_Callbacks *cbs = GetTransformCbs();

    UMS_DECLARE_FN();

    if ((NULL != cbs) && (NULL != cbs->get_transfm_status))
    {
        status = cbs->get_transfm_status(request_handle, &transfm_status_array,
                                         &num_status_entries);
        if (UMS_TFM_STATUS_OK != status)
        {
            UMS_LOG_ERROR(("get_transfm_status callback failed !! status = 0x%x", status));
        }
        else
        {
            UMS_LOG_INFO(("transfm_status_array = %p, num_status_entries = %u",
                           transfm_status_array, num_status_entries));

            res = &f_transform_status_doc;

            if (!SYSTEM_STATUS_IS_OK(InitialiseTfmStatusDoc(res)))
            {
                UMS_LOG_ERROR(("Failed to init result document."));
            }
            else
            {
                if (num_status_entries > 0u)
                {
                    upnp_err = AddTfmStatusList(res,
                                                transfm_status_array,
                                                num_status_entries);

                    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                    {
                        UMS_LOG_ERROR(("AddTfmStatusList failed !!"));
                    }
                }
            }
        }

        if (NULL != cbs->free_transfm_status)
        {
            cbs->free_transfm_status(request_handle,
                                     transfm_status_array,
                                     num_status_entries);
        }
    }
    else
    {
        UMS_LOG_WARN(("Required callbacks not registered !!"));
    }

    return upnp_err;
}

void UMS_CDSS_TFM_RegisterCallbacks(const struct UMS_TFM_Callbacks *cbs,
                                    const struct cds_tfm_int_cbs *int_cbs)
{
    f_transform_cbs = *cbs;
    f_transform_int_cbs = *int_cbs;
}

void UMS_CDSS_TFM_HandleTransformRequest(const char *action_name,
                            SYSTEMUTIL_XML_Node_t action_request,
                            SYSTEMUTIL_XML_Node_t action_response,
                            void *cookie)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
    struct cds_transform_action_info *handler_list = f_transform_action_list;
    bool valid_action = false;

    UMS_DECLARE_FN();

    while (NULL != handler_list->action_name)
    {
        if (strcmp(action_name, handler_list->action_name) == 0)
        {
            if (NULL != handler_list->handler)
            {
                handler_list->handler(action_request, action_response, cookie);
                valid_action = true;
                break;
            }
            else
            {
                UMS_LOG_WARN(("No handler registered for the action %s", action_name));
                break;
            }
        }
        handler_list++;
    }

    if (valid_action == false)
    {
        const char *upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        UMS_LOG_WARN(("Invalid Action received %s",action_name));

        (void)UMS_CDSS_SSM_SendResponse(action_name,
                                        action_request,
                                        action_response,
                                        upnp_err,
                                        upnp_err_txt,
                                        cookie);

    }
    return;
}

void UMS_CDSS_TFM_HandleStartTfmTaskResp(void *request_handle,
                                         const UMS_String transform_task_id,
                                         int32_t upnp_error_code)
{
    struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
    const char *upnp_err_txt = NULL;
    int32_t err_code = upnp_error_code;

    UMS_DECLARE_FN();
    if (err_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        err_code = FormatStartTransformResp(req->action_response,
                                            transform_task_id);

        (void)UMS_SV_free((void *)transform_task_id);
    }

    if (err_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&err_code);

        UMS_LOG_WARN(("Failed to format start transform task response err_code = %d upnp_err_txt = %s",
                      err_code, upnp_err_txt));
    }

    (void)UMS_CDSS_SSM_SendResponse(req->action_name,
                                    req->action_request,
                                    req->action_response,
                                    err_code,
                                    upnp_err_txt,
                                    req->cookie);

    (void)UMS_SV_free(request_handle);
}

void UMS_CDSS_TFM_HandleCurTfmStatusListResp(void *request_handle,
                                             struct UMS_TFM_TransformStatus *status_array,
                                             uint32_t num_statuses,
                                             UMS_TFM_FreeRespArray free_cb,
                                             int32_t upnp_error_code)
{
    struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
    const char *upnp_err_txt = NULL;
    int32_t err_code = upnp_error_code;

    UMS_DECLARE_FN();

    if (err_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        err_code = FormatCurrentTfmStatusListResp(req->action_response,
                                                  status_array,
                                                  num_statuses);
    }

    if (err_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&err_code);
        UMS_LOG_WARN(("Sending error response for GetCurrentTransformStatusList err_code = %d, err_txt = %s",
                      err_code, upnp_err_txt));
    }

    (void)UMS_CDSS_SSM_SendResponse(req->action_name,
                                    req->action_request,
                                    req->action_response,
                                    err_code,
                                    upnp_err_txt,
                                    req->cookie);


    /* Call the client free callback to free any dynamic buffer allocated */
    if (NULL != free_cb)
    {
        free_cb((void *)status_array ,num_statuses);
    }

    (void)UMS_SV_free(request_handle);

    return;
}

void UMS_CDSS_TFM_HandleGetAllAvailTfmsResp(void *request_handle,
                                            struct UMS_TFM_TransformList *transform_list,
                                            UMS_TFM_FreeResp free_cb,
                                            int32_t upnp_error_code)
{
    struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
    const char *upnp_err_txt = NULL;
    int32_t err_code = upnp_error_code;

    UMS_DECLARE_FN();

    if (err_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        err_code = FormatGetAllAvailTfmsResp(req->action_response,
                                             transform_list);
    }

    if (err_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&err_code);
        UMS_LOG_WARN(("Sending error response for GetAllAvailableTransforms err_code = %d, err_txt = %s",
                      err_code, upnp_err_txt));
    }

    (void)UMS_CDSS_SSM_SendResponse(req->action_name,
                                    req->action_request,
                                    req->action_response,
                                    err_code,
                                    upnp_err_txt,
                                    req->cookie);


    /* Call the client free callback to free any dynamic buffer allocated */
    if (NULL != free_cb)
    {
        free_cb((void *)transform_list);
    }

    (void)UMS_SV_free(request_handle);

    return;

}

void UMS_CDSS_TFM_HandleGetAllowedTfmsResp(void *request_handle,
                                           struct UMS_TFM_TransformList *transform_list,
                                           UMS_TFM_FreeResp free_cb,
                                           int32_t upnp_error_code)
{
    struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
    const char *upnp_err_txt = NULL;
    int32_t err_code = upnp_error_code;

    UMS_DECLARE_FN();

    if (err_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        err_code = FormatGetAllowedTfmsResp(req->action_response,
                                            transform_list);
    }

    if (err_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&err_code);
        UMS_LOG_WARN(("Sending error response for GetAllowedTransforms err_code = %d, err_txt = %s",
                      err_code, upnp_err_txt));
    }

    (void)UMS_CDSS_SSM_SendResponse(req->action_name,
                                    req->action_request,
                                    req->action_response,
                                    err_code,
                                    upnp_err_txt,
                                    req->cookie);


    /* Call the client free callback to free any dynamic buffer allocated */
    if (NULL != free_cb)
    {
        free_cb((void *)transform_list);
    }

    (void)UMS_SV_free(request_handle);

    return;
}

void UMS_CDSS_TFM_HandleCancelTransformTaskResp(void *request_handle,
                                                int32_t upnp_error_code)
{
    struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
    const char *upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_error_code);
    UMS_DECLARE_FN();

    UMS_LOG_INFO(("Sending response for CancelTransformTask action upnp_error_code = %d upnp_err_txt = %s",
                  upnp_error_code, upnp_err_txt));

    (void)UMS_CDSS_SSM_SendResponse(req->action_name,
                                    req->action_request,
                                    req->action_response,
                                    upnp_error_code,
                                    upnp_err_txt,
                                    req->cookie);

    (void)UMS_SV_free(request_handle);
}

void UMS_CDSS_TFM_HandleGetTransformTaskResultResp(void *request_handle,
                                                   struct UMS_TFM_TransformTaskResult *transform_task_result,
                                                   UMS_TFM_FreeResp free_cb,
                                                   int32_t upnp_error_code)
{
    struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
    const char *upnp_err_txt = NULL;
    int32_t err_code = upnp_error_code;

    UMS_DECLARE_FN();

    if (err_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        err_code = FormatGetTfmTaskResultResp(req->action_response,
                                              transform_task_result);
    }

    if (err_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&err_code);
        UMS_LOG_WARN(("Sending error response for GetTransformTaskResult err_code = %d, err_txt = %s",
                      err_code, upnp_err_txt));
    }

    (void)UMS_CDSS_SSM_SendResponse(req->action_name,
                                    req->action_request,
                                    req->action_response,
                                    err_code,
                                    upnp_err_txt,
                                    req->cookie);


    /* Call the client free callback to free any dynamic buffer allocated */
    if (NULL != free_cb)
    {
        free_cb((void *)transform_task_result);
    }

    (void)UMS_SV_free(request_handle);
}

void UMS_CDSS_TFM_handleTfmStatusUpdateEvent(const void *payload)
{
    struct cds_transform_status_update *msg =
                    (struct cds_transform_status_update*)payload;

    UpdateTransformStatus(msg->request_handle);

    startUpdateTimer();
}

void UMS_CDSS_TFM_handleTfmStatusUpdateAlarm(const void *payload)
{
    UMS_DECLARE_FN();

    UMS_LOG_INFO(("Update alarm fired, passing state variables to SSM."));

    f_tfmupdateAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;

    NotifyTransformStatusUpdate();
}

void UMS_CDSS_TFM_HandleGetTfmPositionResp(void *request_handle,
                                           uint32_t queue_position,
                                           uint32_t queue_size,
                                           int32_t upnp_error_code)
{
    struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
    const char *upnp_err_txt = NULL;
    int32_t err_code = upnp_error_code;

    UMS_DECLARE_FN();

    if (err_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        err_code = FormatGetTfmPositionResp(req->action_response,
                                            queue_position,
                                            queue_size);
    }

    if (err_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&err_code);
        UMS_LOG_WARN(("Sending error response for GetTransformTaskResult err_code = %d, err_txt = %s",
                      err_code, upnp_err_txt));
    }

    (void)UMS_CDSS_SSM_SendResponse(req->action_name,
                                    req->action_request,
                                    req->action_response,
                                    err_code,
                                    upnp_err_txt,
                                    req->cookie);

    (void)UMS_SV_free(request_handle);
}

void UMS_CDSS_TFM_HandleSetTfmPositionResp(void *request_handle,
                                           int32_t upnp_error_code)
{
    struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
    const char *upnp_err_txt = NULL;

    UMS_DECLARE_FN();

    if (upnp_error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_error_code);
        UMS_LOG_WARN(("Sending error response for GetTransformTaskResult err_code = %d, err_txt = %s",
                      upnp_error_code, upnp_err_txt));
    }

    (void)UMS_CDSS_SSM_SendResponse(req->action_name,
                                    req->action_request,
                                    req->action_response,
                                    upnp_error_code,
                                    upnp_err_txt,
                                    req->cookie);

    (void)UMS_SV_free(request_handle);
}

SYSTEM_STATUS UMS_CDSS_TFM_StartTransfmTaskResp(void * request_handle,
                                                const UMS_String transform_task_id,
                                                int32_t upnp_error_code)
{
    SYSTEM_STATUS status;
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_OK;
    struct cds_start_transfm_task_resp_msg msg;
    struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
    UMS_DECLARE_FN();

    msg.request_handle = request_handle;
    msg.upnp_error_code = upnp_error_code;
    if (NULL != transform_task_id)
    {
        msg.transform_task_id = TfmStrdup(transform_task_id);
        if (NULL == msg.transform_task_id)
        {
            UMS_LOG_ERROR(("Failed to duplicate transform task id"));
            msg.upnp_error_code = UPNP_SOAP_E_OUT_OF_MEMORY;
        }
    }
    else
    {
        msg.transform_task_id = NULL;
    }

    status = UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_START_TFM_TASK_RESP,
                               &msg, sizeof(msg));

    if (status != UMS_STATUS_OK)
    {
        const char *upnp_err_txt = NULL;
        int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

        UMS_LOG_ERROR(("Failed to post event UMS_CDS_ITC_EV_START_TFM_TASK_RESP"));

        if(NULL != msg.transform_task_id)
        {
            (void)UMS_SV_free((void *)msg.transform_task_id);
        }

        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        (void)UMS_CDSS_SSM_SendResponse(req->action_name, req->action_request,
                                        req->action_response, upnp_err, upnp_err_txt,
                                        req->cookie);

        (void)UMS_SV_free((void *)request_handle);
        ret_status = UMS_TFM_STATUS_FAILED;
    }

    return ret_status;
}

SYSTEM_STATUS UMS_CDSS_TFM_GetCurTransfmStListResp(void *request_handle,
                                                   struct UMS_TFM_TransformStatus *status_array,
                                                   uint32_t num_statuses,
                                                   UMS_TFM_FreeRespArray free_cb,
                                                   uint32_t upnp_error_code)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_OK;
    struct cds_cur_transfm_status_list_resp_msg msg;
    struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
    UMS_DECLARE_FN();

    msg.request_handle = request_handle;
    msg.status_array = status_array;
    msg.num_statuses = num_statuses;
    msg.free_cb = free_cb;
    msg.upnp_error_code = (int32_t)upnp_error_code;

    status = UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_CUR_TFM_STATUS_LIST_RESP,
                               &msg, sizeof(msg));

    if (status != UMS_STATUS_OK)
    {
        const char *upnp_err_txt = NULL;
        int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

        UMS_LOG_ERROR(("Failed to post event UMS_CDS_ITC_EV_CUR_TFM_STATUS_LIST_RESP"));

        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        (void)UMS_CDSS_SSM_SendResponse(req->action_name, req->action_request,
                                        req->action_response, upnp_err, upnp_err_txt,
                                        req->cookie);

        (void)UMS_SV_free((void *)request_handle);

        if (NULL != free_cb)
        {
            free_cb((void *)status_array, num_statuses);
        }

        ret_status = UMS_TFM_STATUS_FAILED;
    }

    return ret_status;

}

SYSTEM_STATUS UMS_CDSS_TFM_GetAllAvailTransfmsResp(void *request_handle,
                                                   struct UMS_TFM_TransformList *transform_list,
                                                   UMS_TFM_FreeResp free_cb,
                                                   uint32_t upnp_error_code)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_OK;
    struct cds_transform_list_resp_msg msg;
    struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
    UMS_DECLARE_FN();

    msg.request_handle = request_handle;
    msg.transform_list = transform_list;
    msg.free_cb = free_cb;
    msg.upnp_error_code = (int32_t)upnp_error_code;

    status = UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_GET_ALL_AVAIL_TFMS_RESP,
                               &msg, sizeof(msg));

    if (status != UMS_STATUS_OK)
    {
        const char *upnp_err_txt = NULL;
        int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

        UMS_LOG_ERROR(("Failed to post event UMS_CDS_ITC_EV_GET_ALL_AVAIL_TFMS_RESP"));

        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        (void)UMS_CDSS_SSM_SendResponse(req->action_name, req->action_request,
                                        req->action_response, upnp_err, upnp_err_txt,
                                        req->cookie);

        (void)UMS_SV_free((void *)request_handle);

        if (NULL != free_cb)
        {
            free_cb((void *)transform_list);
        }
        ret_status = UMS_TFM_STATUS_FAILED;
    }

    return ret_status;
}

SYSTEM_STATUS UMS_CDSS_TFM_GetAllowedTransfmsResp(void *request_handle,
                                                  struct UMS_TFM_TransformList *transform_list,
                                                  UMS_TFM_FreeResp free_cb,
                                                  uint32_t upnp_error_code)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_OK;
    struct cds_transform_list_resp_msg msg;
    struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
    UMS_DECLARE_FN();

    msg.request_handle = request_handle;
    msg.transform_list = transform_list;
    msg.free_cb = free_cb;
    msg.upnp_error_code = (int32_t)upnp_error_code;

    status = UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_GET_ALLOWED_TFMS_RESP,
                               &msg, sizeof(msg));

    if (status != UMS_STATUS_OK)
    {
        const char *upnp_err_txt = NULL;
        int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

        UMS_LOG_ERROR(("Failed to post event UMS_CDS_ITC_EV_GET_ALLOWED_TFMS_RESP"));

        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        (void)UMS_CDSS_SSM_SendResponse(req->action_name, req->action_request,
                                        req->action_response, upnp_err, upnp_err_txt,
                                        req->cookie);

        (void)UMS_SV_free((void *)request_handle);

        if (NULL != free_cb)
        {
            free_cb((void *)transform_list);
        }

        ret_status = UMS_TFM_STATUS_FAILED;
    }

    return ret_status;

}

SYSTEM_STATUS UMS_CDSS_TFM_CancelTransformTaskResp(void *request_handle,
                                                   uint32_t upnp_error_code)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_OK;
    struct cds_cancel_transform_task_resp msg;
    struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
    UMS_DECLARE_FN();

    msg.request_handle = request_handle;
    msg.upnp_error_code = (int32_t)upnp_error_code;

    status = UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_CANCEL_TFM_TASK_RESP,
                               &msg, sizeof(msg));

    if (status != UMS_STATUS_OK)
    {
        const char *upnp_err_txt = NULL;
        int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

        UMS_LOG_ERROR(("Failed to post event UMS_CDS_ITC_EV_CANCEL_TFM_TASK_RESP"));

        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        (void)UMS_CDSS_SSM_SendResponse(req->action_name, req->action_request,
                                        req->action_response, upnp_err, upnp_err_txt,
                                        req->cookie);

        (void)UMS_SV_free((void *)request_handle);
        ret_status = UMS_TFM_STATUS_FAILED;
    }

    return ret_status;
}

SYSTEM_STATUS UMS_CDSS_TFM_GetTransformTaskResultResp(void *request_handle,
                                                      struct UMS_TFM_TransformTaskResult *transform_task_result,
                                                      UMS_TFM_FreeResp free_cb,
                                                      uint32_t upnp_error_code)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_OK;
    struct cds_transform_task_result_resp msg;
    struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
    UMS_DECLARE_FN();

    msg.request_handle = request_handle;
    msg.transform_task_result = transform_task_result;
    msg.free_cb = free_cb;
    msg.upnp_error_code = (int32_t)upnp_error_code;

    status = UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_GET_TFM_TASK_RESULT_RESP,
                               &msg, sizeof(msg));

    if (status != UMS_STATUS_OK)
    {
        const char *upnp_err_txt = NULL;
        int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

        UMS_LOG_ERROR(("Failed to post event UMS_CDS_ITC_EV_GET_TFM_TASK_RESULT_RESP"));

        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        (void)UMS_CDSS_SSM_SendResponse(req->action_name, req->action_request,
                                        req->action_response, upnp_err, upnp_err_txt,
                                        req->cookie);

        (void)UMS_SV_free((void *)request_handle);

        if (NULL != free_cb)
        {
            free_cb((void *)transform_task_result);
        }

        ret_status = UMS_TFM_STATUS_FAILED;
    }

    return ret_status;
}

SYSTEM_STATUS UMS_CDSS_TFM_TransfmStatusUpdate(void *request_handle)
{
    SYSTEM_STATUS status = UMS_TFM_STATUS_OK;
    struct cds_transform_status_update msg;

    UMS_DECLARE_FN();

    msg.request_handle = request_handle;

    if (UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_TFM_STATUS_UPDATE_EVENT,
                          &msg, sizeof(msg)) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to post event UMS_CDS_ITC_EV_TFM_STATUS_UPDATE_EVENT"));
        status = UMS_TFM_STATUS_FAILED;
    }
    return status;
}

SYSTEM_STATUS UMS_CDSS_TFM_GetTransfmQueuePositionResp(void *request_handle,
                                                       uint32_t queue_position,
                                                       uint32_t queue_size,
                                                       uint32_t upnp_error_code)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_OK;
    struct cds_get_tfm_queue_pos_resp msg;
    struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
    UMS_DECLARE_FN();

    msg.request_handle = request_handle;
    msg.queue_position = queue_position;
    msg.queue_size = queue_size;
    msg.upnp_error_code = (int32_t)upnp_error_code;

    status = UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_GET_TFM_TASK_POS_RESP,
                               &msg, sizeof(msg));

    if (status != UMS_STATUS_OK)
    {
        const char *upnp_err_txt = NULL;
        int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

        UMS_LOG_ERROR(("Failed to post event UMS_CDS_ITC_EV_GET_TFM_TASK_POS_RESP"));

        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        (void)UMS_CDSS_SSM_SendResponse(req->action_name, req->action_request,
                                        req->action_response, upnp_err, upnp_err_txt,
                                        req->cookie);

        (void)UMS_SV_free((void *)request_handle);

        ret_status = UMS_TFM_STATUS_FAILED;
    }

    return ret_status;
}


SYSTEM_STATUS UMS_CDSS_TFM_SetTransfmQueuePositionResp(void *request_handle,
                                                       uint32_t upnp_error_code)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_OK;
    struct cds_set_tfm_queue_pos_resp msg;
    struct ssm_req_info *req = (struct ssm_req_info *)request_handle;
    UMS_DECLARE_FN();

    msg.request_handle = request_handle;
    msg.upnp_error_code = (int32_t)upnp_error_code;

    status = UMS_CDSS_THR_Post(UMS_CDS_ITC_EV_SET_TFM_TASK_POS_RESP,
                               &msg, sizeof(msg));

    if (status != UMS_STATUS_OK)
    {
        const char *upnp_err_txt = NULL;
        int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

        UMS_LOG_ERROR(("Failed to post event UMS_CDS_ITC_EV_SET_TFM_TASK_POS_RESP"));

        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        (void)UMS_CDSS_SSM_SendResponse(req->action_name, req->action_request,
                                        req->action_response, upnp_err, upnp_err_txt,
                                        req->cookie);

        (void)UMS_SV_free((void *)request_handle);

        ret_status = UMS_TFM_STATUS_FAILED;
    }

    return ret_status;
}



