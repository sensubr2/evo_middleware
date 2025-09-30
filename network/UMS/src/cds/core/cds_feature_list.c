/*
 * Copyright (c) NDS Limited 2011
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
 * File :        cds_feature_list.c
 */

#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stddef.h>

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "system_common.h"
#include "systemutil_xml.h"

#include "ssm_upnp.h"

#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_av.h"
#include "ums_mem.h"

#include "ums_ixml.h"
#include "ustring.h"

#include "cds.h"
#include "cds_feature_list.h"

#define FEATURE_NAME_STR "<Feature name=\""

struct feature_list
{
    SYSTEMUTIL_XML_Document_t doc;
    SYSTEMUTIL_XML_Element_t node;
    UMS_String list;
};

static struct feature_list f_features = {NULL, NULL, NULL};

SYSTEM_STATUS UMS_CDSS_FL_Init(void)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    SYSTEM_STATUS ixml_err;

    UMS_DECLARE_FN();

    ixml_err = UMS_IXML_CreateDocument(&f_features.doc);

    if (!SYSTEM_STATUS_IS_OK(ixml_err))
    {
        UMS_LOG_ERROR(("UMS_IXML_CreateDocument failed (0x%08x)", ixml_err));
    }
    else
    {
        ixml_err = UMS_IXML_AppendNewChildElement((SYSTEMUTIL_XML_Node_t)f_features.doc,
                                                  U("Features"),
                                                  &f_features.node);

        if (!SYSTEM_STATUS_IS_OK(ixml_err))
        {
            UMS_LOG_ERROR(("Failed to add Features node (0x%08x)", ixml_err));
        }
    }

    if (SYSTEM_STATUS_IS_OK(ixml_err))
    {
        /* add xmlns attribute */
        ixml_err = SYSTEMUTIL_XML_Element_setAttribute(f_features.node,
                                                       U("xmlns"),
                                                       U(NSURI_AV_AVS));

        if (!SYSTEM_STATUS_IS_OK(ixml_err))
        {
            UMS_LOG_ERROR(("Failed to add xmlns (0x%08x)", ixml_err));
        }
    }

    if (SYSTEM_STATUS_IS_OK(ixml_err))
    {
        /* add xmlns:xsi attribute */
        ixml_err = SYSTEMUTIL_XML_Element_setAttribute(f_features.node,
                       U("xmlns:xsi"),
                       U(NSURI_XSI_SCHEMA));

        if (!SYSTEM_STATUS_IS_OK(ixml_err))
        {
            UMS_LOG_ERROR(("Failed to add xmlns:xsi (0x%08x)", ixml_err));
        }
    }

    if (SYSTEM_STATUS_IS_OK(ixml_err))
    {
        /* add xsi:schemaLocation attribute */
        ixml_err = SYSTEMUTIL_XML_Element_setAttribute(f_features.node,
                       U("xsi:schemaLocation"),
                       U("urn:schemas-upnp-org:av:avs "
                       "http://www.upnp.org/schemas/av/avs-v1-20060531.xsd"));

        if (!SYSTEM_STATUS_IS_OK(ixml_err))
        {
            UMS_LOG_ERROR(("Failed to add xsi:schemaLocation (0x%08x)",
                           ixml_err));
        }
    }

    if (SYSTEM_STATUS_IS_OK(ixml_err))
    {
        /* generate list */
        f_features.list = UMS_IXML_NodeToString(
                                         (SYSTEMUTIL_XML_Node_t)f_features.doc);

        if (f_features.list != NULL)
        {
            status = UMS_STATUS_OK;
        }
        else
        {
            UMS_LOG_ERROR(("UMS_IXML_NodeToString failed"));
        }
    }

    if (status != UMS_STATUS_OK)
    {
        UMS_CDSS_FL_Term();
    }

    return status;
}

void UMS_CDSS_FL_Term(void)
{
    if (f_features.doc != NULL)
    {
        SYSTEMUTIL_XML_Document_free(f_features.doc);
        f_features.doc = NULL;
        f_features.node = NULL;
    }

    if (f_features.list != NULL)
    {
        UMS_IXML_FreeUMS_String(f_features.list);
        f_features.list = NULL;
    }
}

SYSTEM_STATUS UMS_CDSS_FL_RegisterFeature(const UMS_String name,
                                          const UMS_String object_ids,
                                          uint32_t version)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    SYSTEM_STATUS ixml_err;
    SYSTEMUTIL_XML_Element_t node = NULL;

    UMS_DECLARE_FN();

    if ((f_features.doc != NULL) &&
        (f_features.node != NULL) &&
        (f_features.list != NULL))
    {
        UMS_String feature_str;
        size_t buff_size;

        /* check this feature has not already been registered */

        /*  + 1 for closing '"', sizeof(FEATURE_NAME_STR) includes NULL terminator */
        buff_size = sizeof(FEATURE_NAME_STR) + ustrlen(name) + 1u;

        feature_str = UMS_SV_alloc(buff_size);

        if (feature_str == NULL)
        {
            UMS_LOG_ERROR(("UMS_SV_alloc failed"));
        }
        else
        {
            (void)snprintf((char *)feature_str, buff_size,
                           "%s%s\"", FEATURE_NAME_STR, name);

            if (ustrstr(f_features.list, feature_str) != NULL)
            {
                UMS_LOG_ERROR(("Feature %s already registered", name));
            }
            else
            {

                ixml_err = UMS_IXML_AppendNewChildElement((SYSTEMUTIL_XML_Node_t)f_features.node,
                                                          U("Feature"),
                                                          &node);

                if (!SYSTEM_STATUS_IS_OK(ixml_err))
                {
                    UMS_LOG_ERROR(("Failed to add Feature node (0x%08x)", ixml_err));
                }
                else
                {
                    /* add name attribute */
                    ixml_err = SYSTEMUTIL_XML_Element_setAttribute(node,
                                                                   U("name"),
                                                                   name);

                    if (!SYSTEM_STATUS_IS_OK(ixml_err))
                    {
                        UMS_LOG_ERROR(("Failed to add name (0x%08x)", ixml_err));
                    }
                }

                if (SYSTEM_STATUS_IS_OK(ixml_err))
                {
                    /* add version attribute */
                    ixml_err = UMS_IXML_ElementSetAttributeUInt(node, U("version"), version);

                    if (!SYSTEM_STATUS_IS_OK(ixml_err))
                    {
                        UMS_LOG_ERROR(("Failed to add version (0x%08x)", ixml_err));
                    }
                }

                if (SYSTEM_STATUS_IS_OK(ixml_err))
                {
                    /* add objectIDs element */
                    ixml_err = UMS_IXML_AppendChildElementAndTextNode(
                                                            (SYSTEMUTIL_XML_Node_t)node,
                                                            U("objectIDs"),
                                                            object_ids,
                                                            NULL);
                    if (!SYSTEM_STATUS_IS_OK(ixml_err))
                    {
                        UMS_LOG_ERROR(("Failed to add object_ids (0x%08x)", ixml_err));
                    }
                }

                if (SYSTEM_STATUS_IS_OK(ixml_err))
                {
                    /* free previous list and regenerate */
                    UMS_IXML_FreeUMS_String(f_features.list);

                    f_features.list = UMS_IXML_NodeToString(
                                                 (SYSTEMUTIL_XML_Node_t)f_features.doc);

                    if (f_features.list != NULL)
                    {
                        status = UMS_STATUS_OK;
                    }
                    else
                    {
                        UMS_LOG_ERROR(("UMS_IXML_NodeToString failed"));
                    }
                }

                if (status != UMS_STATUS_OK)
                {
                    UMS_CDSS_FL_Term();
                }
            }

            (void)UMS_SV_free(feature_str);
        }
    }

    return status;
}

void UMS_CDSS_FL_GetFeatureList(SYSTEMUTIL_XML_Node_t action_request,
                                SYSTEMUTIL_XML_Node_t action_result,
                                int32_t *p_error_code,
                                char **p_error_text)
{
    SYSTEMUTIL_XML_Element_t response_node;
    uint8_t cds_version;
    int32_t error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;

    UMS_DECLARE_FN();

    NOT_MODIFIED(p_error_text);

    if ((action_result == NULL) || (f_features.list == NULL))
    {
        UMS_LOG_WARN(("NULL pointer ar 0x%X, fl 0x%X",
                      action_result, f_features.list));
    }
    else if (!UMS_CDSS_ValidCDSVersion(action_request, &cds_version))
    {
        error_code = SSM_UPNP_SOAP_E_INVALID_ACTION;
    }
    else if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendNewChildElementNS(action_result,
                                              U("u:GetFeatureListResponse"),
                                              U("xmlns:u"),
                                              UMS_CDSS_GetCDSNSURI(cds_version),
                                              &response_node)))
    {
        UMS_LOG_ERROR(("appendNewChildElementNS failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode(
                                          (SYSTEMUTIL_XML_Node_t)response_node,
                                          U("FeatureList"),
                                          f_features.list,
                                          NULL)))
    {
        UMS_LOG_ERROR(("Failed to create FeatureList element"));
        (void)SYSTEMUTIL_XML_Node_removeChild(action_result,
                                  (SYSTEMUTIL_XML_Node_t)response_node,
                                  (SYSTEMUTIL_XML_Node_t *)&response_node);
        SYSTEMUTIL_XML_Node_free((SYSTEMUTIL_XML_Node_t)response_node);
    }
    else
    {
        error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    }

    if (p_error_code != NULL)
    {
        *p_error_code = error_code;
    }
    else
    {
        UMS_LOG_WARN(("p_error_code is NULL!"));
    }
}

