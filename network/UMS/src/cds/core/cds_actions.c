/*
 * Copyright (c) NDS Limited 2012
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

#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "system_common.h"

#include "systemutil_xml.h"

#include "ssm_upnp.h" /* for upnp error values */

#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_cfg.h"
#include "ums_cfg_mem.h"
#include "ums_mem.h"
#include "ums_dxml.h"
#include "ums_dxml_help.h"
#include "ums_ixml.h"
#include "ums_conv.h"
#include "ums_build_cfg.h"
#include "ums_av.h"
#include "ums_cds.h"
#include "ums_prop_conv.h"
#include "ums_upnp_err.h"
#include "ums_bit_array.h"
#include "ustring.h"
#include "ums_cds_srs.h"

#include "cds_upnp_err.h"
#include "cds_dxml.h"
#include "cds_ssm.h"
#include "cds_int_types.h"
#include "cds_version.h"
#include "cds.h"
#include "cds_items.h"
#include "cds_dispatcher_int.h"
#include "cds_dispatcher.h"
#include "cds_actions.h"


/*****************/
/* Local Defines */
/*****************/

#define DIDL_LITE_NS_PREFIX "didl-lite:"
#define DIDL_LITE_NS_PREFIX_LEN  (sizeof(DIDL_LITE_NS_PREFIX) - 1u)


/*******************/
/* Local Functions */
/*******************/

/**
 * Enumerates a Browse flag.
 *
 * @param[in] str - \<Browseflag\>
 * @param[out] type - enumerated Browse type
 *
 * @return upnp error code
 */
static int32_t parseBrowseFlag(const UMS_String str,
                               enum browse_type *type)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

    if (ucstrcmp("BrowseDirectChildren", str) == 0)
    {
        *type = BROWSE_DC;
    }
    else if (ucstrcmp("BrowseMetadata", str) == 0)
    {
        *type = BROWSE_METADATA;
    }
    else
    {
        upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    }

    return upnp_err;
}

/**
 * Sets filter bit in array based on incoming field string.
 *
 * @param[in] field - UPNP filter, e.g. "dc:title"
 * @param[out] filter_bits - bit array
 *
 * @return none.
 */
static void setFilterBit(const UMS_String field,
                         struct bit_array *filter_bits)
{
    SYSTEM_STATUS st;
    uint32_t prop_id;

    /* CDSv3 says that the didl-lite namespace should be omitted for didl-lite
     * properties in the Filter. However, CDSv2 does not state this and shows an
     * example of a Filter with didl-lite:res@size. Therefore check for the
     * didl-lite namespace and remove it before performing the property
     * conversion.*/
    if (ustrncmp(field, DIDL_LITE_NS_PREFIX, DIDL_LITE_NS_PREFIX_LEN) == 0)
    {
        field += DIDL_LITE_NS_PREFIX_LEN;
    }

    st = UMS_PROP_UpnpToUmsProp(field, &prop_id);

    if (st == UMS_STATUS_OK)
    {
        UMS_BITARRAY_SetBit(filter_bits, prop_id);
    }
}

/**
 * Determines property length at string start, delimited by commas
 * and/or whitespace.
 *
 * @param[in] string - String to search
 * @param[in] string_len - String length
 * @param[out] prop_len - property length
 * @param[out] next - pointer to location to resume search
 *
 * @return Pointer to property string start
 */
static const UMS_String findProperty(const UMS_String string,
                                     uint32_t string_len,
                                     uint32_t *prop_len,
                                     const UMS_String *next)
{
    const UMS_String prop_start = string;
    const UMS_String prop_end = NULL;

    ALLOW_POINTER_ARITHMETIC();

    while (isspace((int)(*prop_start)))
    {
        prop_start++;
    }

    if (*prop_start != 0u)
    {
        const UMS_String comma_pos = NULL;
        int str_diff;
        int end_char;

        comma_pos = ustrchr(prop_start, (int)',');

        if (comma_pos == NULL)
        {
            /* no trailing comma, so set comma position to string end. */
            comma_pos = string + string_len;
        }

        prop_end = comma_pos;

        end_char = (int)*(prop_end - 1);

        while (isspace(end_char))
        {
            prop_end--;
            end_char = (int)*(prop_end - 1);
        }

        str_diff = prop_end - prop_start;
        *prop_len = (uint32_t)(str_diff);

        *next = comma_pos + 1;
    }
    else
    {
        *next = prop_start;
        prop_start = NULL;
    }

    return prop_start;
}

/**
 * Parses a CSV property list into a bit array.
 *
 * @param[in] str - property list string (NULL terminated).
 * @param[out] filter_bits - bit array of filters.
 * @return upnp error code
 *
 */
static int32_t parsePropListCSV(const UMS_String str,
                                struct bit_array *filter_bits)
{
    size_t str_len;
    const UMS_String str_pos = str;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    UMS_DECLARE_FN();
    ALLOW_POINTER_ARITHMETIC();

    str_len = ustrlen(str);

    if (ucstrcmp("*", str) == 0)
    {
        /* Set all bits for all properties */
        UMS_BITARRAY_SetAllBits(filter_bits);
    }
    else
    {
        const UMS_String str_end = str + str_len;

        while (str_pos < str_end)
        {
            uint32_t prop_len;
            int str_diff = str_end - str_pos;

            const UMS_String prop_start = findProperty(str_pos,
                                                  (uint32_t)(str_diff),
                                                  &prop_len,
                                                  &str_pos);

            if (prop_start != NULL)
            {
                setFilterBit(prop_start, filter_bits);
            }
        }
    }

    return upnp_err;
}

/**
 * Enumerates sort criterion.
 *
 * @param[in] field - Sort criterion to parse
 * @param[out] sc - Enumerated sort criterion
 *
 * @retval UMS_STATUS_OK - Match found.
 * @retval UMS_STATUS_FAILED - Match not found.
 */
static SYSTEM_STATUS setSortCriterion(const UMS_String field,
                                      struct cdss_sort_criterion *sc)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    bool ascending = false;

    if ((char)field[0] == '+')
    {
        ascending = true;
    }
    else if ((char)field[0] == '-')
    {
        ascending = false;
    }
    else
    {
        status = UMS_STATUS_FAILED;
    }

    field++;

    if (status == UMS_STATUS_OK)
    {
        uint32_t prop_id;

        status = UMS_PROP_UpnpToUmsProp(field, &prop_id);

        if (status != UMS_STATUS_FAILED)
        {
            sc->ascending = ascending;
            sc->ums_prop_id = prop_id;
        }
    }

    return status;
}

/**
 * Enumerates sort criteria.
 *
 * @param[in] str - Sort criteria csv to parse
 * @param[out] sc_arr - Enumerated sort criteria list
 * @param[in] sc_arr_len - Sort criteria storage length
 * @param[out] num_sc - Enumerated sort criteria list length (<= sc_arr_len)
 *
 * @return upnp error code
 */
static int32_t parseSortCriteria(const UMS_String str,
                                 struct cdss_sort_criterion *sc_arr,
                                 uint32_t sc_arr_len,
                                 uint32_t *num_sc)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

    size_t str_len;
    const UMS_String str_pos = str;
    uint32_t str_len_rem;

    UMS_DECLARE_FN();
    ALLOW_POINTER_ARITHMETIC();

    str_len = ustrlen(str);
    str_len_rem = str_len;

    *num_sc = 0u;

    while ((*num_sc <= sc_arr_len) &&
           (str_pos <= (str + str_len)))
    {
        uint32_t prop_len;
        const UMS_String prop_start = findProperty(str_pos,
                                              str_len_rem,
                                              &prop_len,
                                              &str_pos);

        if (prop_start != NULL)
        {
            if (setSortCriterion(prop_start, sc_arr)
                            != UMS_STATUS_OK)
            {
                UMS_LOG_WARN(("Sort Criteria \"%.*s\" not recognised",
                        prop_len, prop_start));
                upnp_err = UPNP_SOAP_E_CDS_SORT_CRIT_INVALID;
                break;
            }
            else
            {
                (*num_sc)++;
                sc_arr++;
            }
        }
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
 * Parse browse specific parameters.
 *
 * @param[in] action_request - Browse request xml
 * @param[out] br_type - Enumerated browse type.
 *
 * @return upnp error code
 */
static int32_t parseBrowseParams(SYSTEMUTIL_XML_Node_t action_request,
                                 enum browse_type *br_type)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    const UMS_String str = UMS_IXML_NodeGetChildElementValue(action_request,
                                                             U("BrowseFlag"));
    UMS_DECLARE_FN();

    if (str != NULL)
    {
        UMS_LOG_DBG(("Browse type : %s", str));
        upnp_err = parseBrowseFlag(str, br_type);
    }

    return upnp_err;
}

/**
 * Parse common Browse / Search parameters.
 *
 * @param[in] action_request - Browse request xml
 * @param[in] pg_id - property group id associated with container
 * @param[out] req - parsed parameters.
 *
 * @return upnp error code
 */
static int32_t parseCDSSReqParams(SYSTEMUTIL_XML_Node_t action_request,
                                  struct cdss_req *req)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    const UMS_String str = NULL;
    SYSTEMUTIL_XML_Node_t node;

    UMS_DECLARE_FN();

    node = UMS_IXML_NodeGetChildNode(action_request, U("Filter"));

    /* <Filter> node must exist */
    if (node != NULL)
    {
        str = UMS_IXML_GetChildTextNodeValue((SYSTEMUTIL_XML_Element_t)node);

        /* text node may be NULL, this is not an error. */
        if (str != NULL)
        {
            upnp_err = parsePropListCSV(str, req->filter);
            UMS_LOG_DBG(("Filter is %s", str));
        }
    }
    else
    {
        UMS_LOG_WARN(("<Filter> param not found"));
        upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        node = UMS_IXML_NodeGetChildNode(action_request, U("SortCriteria"));

        /* <SortCriteria> node must exist */
        if (node != NULL)
        {
            str = UMS_IXML_GetChildTextNodeValue((SYSTEMUTIL_XML_Element_t)node);

            /* text node may be NULL, this is not an error. */
            if ((str != NULL) && (str[0] != 0u))
            {
                upnp_err = parseSortCriteria(str, req->sort_criteria,
                                             ARRAY_SIZE(req->sort_criteria),
                                             &(req->num_sort_criteria));
                UMS_LOG_DBG(("Sort criteria are %s", str));
            }
        }
        else
        {
            UMS_LOG_WARN(("<SortCriteria> param not found"));
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        node = UMS_IXML_NodeGetChildNode(action_request, U("StartingIndex"));

        /* <StartingIndex> node must exist */
        if (node != NULL)
        {
            str = UMS_IXML_GetChildTextNodeValue((SYSTEMUTIL_XML_Element_t)node);

            /* text node may not be NULL. */
            if (str != NULL)
            {
                upnp_err = parseUint(str, &req->offset);
                UMS_LOG_DBG(("StartingIndex is %s", str));
            }
            else
            {
                upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
            }
        }
        else
        {
            UMS_LOG_WARN(("<StartingIndex> param not found"));
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        node = UMS_IXML_NodeGetChildNode(action_request, U("RequestedCount"));

        /* <RequestedCount> node must exist */
        if (node != NULL)
        {
            str = UMS_IXML_GetChildTextNodeValue((SYSTEMUTIL_XML_Element_t)node);

            /* text node may not be NULL. */
            if (str != NULL)
            {
                upnp_err = parseUint(str, &req->count);
                UMS_LOG_DBG(("RequestedCount is %s", str));
            }
            else
            {
                upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
            }
        }
        else
        {
            UMS_LOG_WARN(("<RequestedCount> param not found"));
            upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
        }
    }

    return upnp_err;
}

/**
 * Gets object container id, prefix and identifier.
 *
 * @param[in] action_request - Incoming action request XML.
 * @param[out] cds_obj - Parsed CDS object.
 *
 * @return upnp error code
 */
static int32_t getObjectInfo(SYSTEMUTIL_XML_Node_t action_request,
                             struct cds_object *cds_obj)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    const UMS_String str;

    str = UMS_IXML_NodeGetChildElementValue(action_request, U("ObjectID"));

    if (str != NULL)
    {
        upnp_err = UMS_CDSS_DISP_findRegisteredObject(str, cds_obj);
    }

    return upnp_err;
}

/**
 * Parses container id and maps to known registered container.
 * Called for Search only.
 *
 * @param[in] action_request - Incoming action request XML.
 * @param[out] cds_obj - Parsed CDS container.
 *
 * @return upnp error code
 */
static int32_t getContainerInfo(SYSTEMUTIL_XML_Node_t action_request,
                                struct cds_object *cds_obj)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    const UMS_String str;

    str = UMS_IXML_NodeGetChildElementValue(action_request, U("ContainerID"));

    if (str != NULL)
    {
        upnp_err = UMS_CDSS_DISP_findRegisteredObject(str, cds_obj);

        /* for Search we return invalid container (no such object is for Browse) */
        if (upnp_err == UPNP_SOAP_E_CDS_NO_SUCH_OBJECT)
        {
            upnp_err = UPNP_SOAP_E_CDS_INVALID_CONTAINER;
        }
        else
        {
            /* are we trying to perform a Search on an item? */
            if ((upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS) &&
                (cds_obj->type == CDS_ITEM))
            {
                upnp_err = UPNP_SOAP_E_CDS_INVALID_CONTAINER;
                UMS_CDSS_DISP_freeRegisteredObject(cds_obj);
            }
        }
    }

    return upnp_err;
}

/**
 * Parse all Browse request parameters.
 *
 * @param[in] action_request - Browse request xml
 * @param[out] cds_obj - object info.
 * @param[out] type - enumerated browse type.
 * @param[out] req - parsed parameters.
 *
 * @return upnp error code
 */
static int32_t parseBrowseReq(SYSTEMUTIL_XML_Node_t action_request,
                              struct cds_object *cds_obj,
                              enum browse_type *type,
                              struct cdss_req *req)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
    const UMS_String action_name;

    if (UMS_CDSS_ValidCDSVersion(action_request, &req->cds_version))
    {
        action_name = SYSTEMUTIL_XML_Node_getLocalName(action_request);
        if (ucstrcmp("Browse", action_name) == 0)
        {
            upnp_err = parseBrowseParams(action_request, type);
        }

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            upnp_err = getObjectInfo(action_request, cds_obj);
        }

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            upnp_err = parseCDSSReqParams(action_request, req);
        }
    }

    return upnp_err;
}

/**
 * Parse all Search request parameters.
 *
 * @param[in] action_request - Browse request xml
 * @param[out] cds_obj - object info.
 * @param[out] search_criteria - pointer to search criteria string.
 * @param[out] req - parsed parameters.
 *
 * @return upnp error code
 */
static int32_t parseSearchReq(SYSTEMUTIL_XML_Node_t action_request,
                              struct cds_object *cds_obj,
                              const UMS_String *search_criteria,
                              struct cdss_req *req)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
    const UMS_String action_name;

    UMS_DECLARE_FN();

    if (UMS_CDSS_ValidCDSVersion(action_request, &req->cds_version))
    {
        action_name = SYSTEMUTIL_XML_Node_getLocalName(action_request);
        if (ucstrcmp("Search", action_name) == 0)
        {
            upnp_err = getContainerInfo(action_request, cds_obj);
        }

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            upnp_err = parseCDSSReqParams(action_request, req);

            if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                *search_criteria = UMS_IXML_NodeGetChildElementValue(action_request,
                                                             U("SearchCriteria"));

                if (*search_criteria == NULL)
                {
                    UMS_LOG_INFO(("SearchCriteria not found."));
                    upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
                }
            }

            if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                UMS_CDSS_DISP_freeRegisteredObject(cds_obj);
            }
        }
    }

    return upnp_err;
}

/**
 * Validates consistency of Browse request parameters.
 *
 * @param[in] type - browse type enum
 * @param[in] req - parsed Browse parameters.
 * @param[in] cds_obj - object info.
 *
 * @return upnp error code
 */
static int32_t validateBrowseReq(enum browse_type type,
                                 struct cdss_req *req,
                                 const struct cds_object *cds_obj)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;

    UMS_DECLARE_FN();

    if (type == BROWSE_METADATA)
    {
        if (req->offset != 0u)
        {
            UMS_LOG_WARN(("Invalid offset (%u) for BrowseMetadata.",
                    req->offset));
            upnp_err = UPNP_SOAP_E_ARG_VALUE_OOR;
        }
        else if (req->num_sort_criteria > 0u)
        {
            UMS_LOG_WARN(("Invalid Sort Criteria for BrowseMetadata."));
            upnp_err = UPNP_SOAP_E_CDS_SORT_CRIT_INVALID;
        }
        else
        {
            if (req->count > 1u)
            {
                UMS_LOG_WARN(("Count (%u) > 1 for BrowseMetadata", req->count));
                req->count = 1u;
            }
            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
    }
    else /* must be BROWSE_DC */
    {
        if (cds_obj->type != CDS_CONTAINER)
        {
            UMS_LOG_WARN(("BrowseDirectChildren on item."));
        }
        else
        {
            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err = UMS_CDSS_DISP_validateSortCriteria(req->sort_criteria,
                                                      req->num_sort_criteria);
    }

    return upnp_err;
}

/**
 * Gets container update ID by number for registered containers and by
 * container id string for external containers.
 *
 * @param[in] cds_obj - CDS object info.
 * @param[out] update_id - container update id.
 *
 * @return upnp error code
 */
static int32_t getContainerUpdateID(const struct cds_object *cds_obj,
                                    uint32_t *update_id)
{
    uint32_t cont_id;
    const UMS_String cont_id_str = NULL;

    if (cds_obj->type == CDS_CONTAINER)
    {
        cont_id = cds_obj->obj.cont.container_id;

        /* is this an external container ? */
        if (cont_id == UMS_CDS_INVALID_CONTAINER_ID)
        {
            cont_id_str = cds_obj->obj.cont.container_id_str;
        }
    }
    else /* cds_obj->type == CDS_ITEM */
    {
        cont_id = cds_obj->obj.item.container_id;

        /* is this an external container ? */
        if (cont_id == UMS_CDS_INVALID_CONTAINER_ID)
        {
            cont_id_str = cds_obj->obj.item.container_id_str;
        }
    }

    return UMS_CDSS_DISP_GetContUID(cont_id, cont_id_str, update_id);
}

/**
 * Gets object prefix and identifier.
 *
 * @param[in] br_type - Browse type.
 * @param[in] cds_obj - CDS object info.
 * @param[in] req - CDS action request params.
 * @param[out] xdoc - XML response document.
 * @param[out] updateID - address to store update id.
 * @param[out] number_returned - Number of items returned.
 * @param[out] total_matches - Total number of items available.
 *
 * @return upnp error code
 */
static int32_t formatBrowseResultDoc(enum browse_type br_type,
                                     const struct cds_object *cds_obj,
                                     const struct cdss_req *req,
                                     struct dxml_doc *xdoc,
                                     uint32_t *updateID,
                                     uint32_t *number_returned,
                                     uint32_t *total_matches)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    uint32_t containerUpdateID = 0u;
    uint32_t initial_update_ID = 0u;
    uint32_t action_attempts_left;

    const UMS_String nds_namespace = NULL;
    const struct UMS_Configuration *cfg = UMS_GetConfiguration();

    UMS_DECLARE_FN();

    nds_namespace = cfg->common_options.proprietary_ns;
    action_attempts_left = cfg->cds_options.max_action_attempts;

    do
    {
        if (!SYSTEM_STATUS_IS_OK(
                UMS_CDSS_DXML_AddDIDLLiteNSElement(xdoc,
                                                   nds_namespace)))
        {
            UMS_LOG_ERROR(("UMS_CDS_DXML_AddDIDLLiteNSElement failed."));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else
        {
            upnp_err = getContainerUpdateID(cds_obj, &initial_update_ID);

            if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                upnp_err = UMS_CDSS_DISP_DispatchBrowseReq(br_type,
                                                           cds_obj,
                                                           req,
                                                           xdoc,
                                                           number_returned,
                                                           total_matches);

                if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    upnp_err = getContainerUpdateID(cds_obj, &containerUpdateID);

                    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                    {
                        action_attempts_left--;

                        if (initial_update_ID != containerUpdateID)
                        {
                            /* Try again so need to re-initialize the XML document structure */
                            (void)UMS_DXML_create_doc(xdoc, xdoc->buff.p, xdoc->buff.size);

                            UMS_LOG_WARN(("Contents changed while forming Browse response, "
                                          "action attempts left = %u", action_attempts_left));
                        }
                    }
                }
            }
        }
    } while ((containerUpdateID != initial_update_ID)
             && (action_attempts_left > 0u)
             && (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS));

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        /* close DIDL node */
        if (!SYSTEM_STATUS_IS_OK(
                UMS_DXML_close_element(xdoc)))
        {
            UMS_LOG_ERROR(("Failed to close DIDL node."));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else if (initial_update_ID != containerUpdateID)
        {
            /* Corresponding update ID has kept changing during the
             * processing of this Browse query. We cannot guarantee that these
             * results pertain to any revision of the update ID, and so we must
             * discard the results.
             *
             * Send "CANNOT_PROCESS" (720) error to indicate that the CDS server
             * is too busy and that this is a temporary problem.
             */
            UMS_LOG_ERROR(("Contents changed while forming browse response."));
            upnp_err = UPNP_SOAP_E_CDS_CANNOT_PROCESS;
        }
        else
        {
            /* Browse results OK */
        }
    }

    /* This is a CDSv2 implementation which requires the UpdateID to be the
     * ContainerUpdateID for containers, SystemUpdateID for items. This differs
     * from CDSv3 which uses SystemUpdateID always.
     */
    if (cds_obj->type == CDS_CONTAINER)
    {
        *updateID = initial_update_ID;
    }
    else /* cds_obj->type == CDS_ITEM */
    {
        *updateID = UMS_CDSS_DISP_GetSystemUpdateID();
    }

    return upnp_err;
}

/**
 * Formats Search \<Result\> document.
 *
 * @param[in] search_criteria - search criteria string.
 * @param[in] cds_obj - CDS object info.
 * @param[in] req - CDS action request params.
 * @param[in] xdoc - XML response document.
 * @param[in] updateID - update ID.
 * @param[in] number_returned - Number of items returned.
 * @param[in] total_matches - Total number of items available.
 *
 * @return upnp error code
 */
static int32_t formatSearchResultDoc(const UMS_String search_criteria,
                                     const struct cds_object *cds_obj,
                                     const struct cdss_req *req,
                                     struct dxml_doc *xdoc,
                                     uint32_t *updateID,
                                     uint32_t *number_returned,
                                     uint32_t *total_matches)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    uint32_t containerUpdateID = 0u;
    uint32_t initial_update_ID = 0u;
    uint32_t action_attempts_left;

    const UMS_String nds_namespace = NULL;
    const struct UMS_Configuration *cfg = UMS_GetConfiguration();

    UMS_DECLARE_FN();

    nds_namespace = cfg->common_options.proprietary_ns;
    action_attempts_left = cfg->cds_options.max_action_attempts;

    do
    {
        if (!SYSTEM_STATUS_IS_OK(
                UMS_CDSS_DXML_AddDIDLLiteNSElement(xdoc,
                                                   nds_namespace)))
        {
            UMS_LOG_ERROR(("UMS_CDS_DXML_AddDIDLLiteNSElement failed."));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else
        {
            upnp_err = getContainerUpdateID(cds_obj, &initial_update_ID);

            /* For Search we return 'no such container' and not 'no such object'
             * which is returned by browse */
            if (upnp_err == UPNP_SOAP_E_CDS_NO_SUCH_OBJECT)
            {
                upnp_err = UPNP_SOAP_E_CDS_INVALID_CONTAINER;
            }

            if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                upnp_err = UMS_CDSS_DISP_DispatchSearchReq(search_criteria,
                                                           cds_obj,
                                                           req,
                                                           xdoc,
                                                           number_returned,
                                                           total_matches);

                if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    upnp_err = getContainerUpdateID(cds_obj, &containerUpdateID);

                    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                    {
                        action_attempts_left--;

                        if (initial_update_ID != containerUpdateID)
                        {
                            /* Try again so need to re-initialize the XML document structure */
                            (void)UMS_DXML_create_doc(xdoc, xdoc->buff.p, xdoc->buff.size);

                            UMS_LOG_WARN(("Contents changed while forming Search response, "
                                          "action attempts left = %u", action_attempts_left));
                        }
                    }
                }
            }
        }
    } while ((containerUpdateID != initial_update_ID)
              && (action_attempts_left > 0u)
              && (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS));

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        /* close DIDL node */
        if (!SYSTEM_STATUS_IS_OK(
                UMS_DXML_close_element(xdoc)))
        {
            UMS_LOG_ERROR(("Failed to close DIDL node."));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else if (initial_update_ID != containerUpdateID)
        {
            /* Corresponding update ID has kept changing during the
             * processing of this Search query. We cannot guarantee that these
             * results pertain to any revision of the update ID, and so we must
             * discard the results.
             *
             * Send "CANNOT_PROCESS" (720) error to indicate that the CDS server
             * is too busy and that this is a temporary problem.
             */
            UMS_LOG_ERROR(("Contents changed while forming Search response."));
            upnp_err = UPNP_SOAP_E_CDS_CANNOT_PROCESS;
        }
        else
        {
            /* Search results OK. */
        }
    }

    *updateID = initial_update_ID;

    return upnp_err;
}

/**
 * Adds extra nodes to Search / Browse response.
 *
 * @param[in] parent_element - Private data.
 * @param[in] number_returned - Number of items returned.
 * @param[in] total_matches - Total number of items available.
 * @param[in] updateID - update ID.
 *
 * @return Status code returned by appendChildElementAndTextNodeUInt().
 */
static SYSTEM_STATUS addCommonResultXML(SYSTEMUTIL_XML_Element_t parent_element,
                                        uint32_t number_returned,
                                        uint32_t total_matches,
                                        uint32_t updateID)
{
    SYSTEM_STATUS retval;

    UMS_DECLARE_FN();


    retval = UMS_IXML_AppendChildElementAndTextNodeUInt(
                                          (SYSTEMUTIL_XML_Node_t)parent_element,
                                          U("NumberReturned"),
                                          number_returned,
                                          NULL);
    if (!SYSTEM_STATUS_IS_OK(retval))
    {
        UMS_LOG_ERROR(("Failed to create <NumberReturned> element."));
    }
    else
    {
        retval = UMS_IXML_AppendChildElementAndTextNodeUInt(
                                          (SYSTEMUTIL_XML_Node_t)parent_element,
                                          U("TotalMatches"),
                                          total_matches,
                                          NULL);
        if (!SYSTEM_STATUS_IS_OK(retval))
        {
            UMS_LOG_ERROR(("Failed to create <TotalMatches> element."));
        }
    }

    if (SYSTEM_STATUS_IS_OK(retval))
    {
        retval = UMS_IXML_AppendChildElementAndTextNodeUInt(
                                          (SYSTEMUTIL_XML_Node_t)parent_element,
                                          U("UpdateID"),
                                          updateID,
                                          NULL);
        if (!SYSTEM_STATUS_IS_OK(retval))
        {
            UMS_LOG_ERROR(("Failed to create <UpdateID> element."));
        }
    }

    return retval;
}

/**
 * Formats BrowseResponse.
 *
 * @param[in] type - Enumerated BrowseFlag.
 * @param[in] cds_obj - CDS object info.
 * @param[in] req - CDS action request params.
 * @param[out] action_result - IXML response.
 *
 * @return upnp error code
 */
static int32_t formatBrowseResp(enum browse_type type,
                                const struct cds_object *cds_obj,
                                const struct cdss_req *req,
                                SYSTEMUTIL_XML_Node_t action_result)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    SYSTEMUTIL_XML_Element_t browse_element;
    struct dxml_doc res;
    uint8_t *result = NULL;

    uint32_t updateID = 0u;
    uint32_t number_returned = 0u;
    uint32_t total_matches = 0u;
    bool free_result_doc = false;

    UMS_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendNewChildElementNS(action_result,
                                U("u:BrowseResponse"),
                                U("xmlns:u"),
                                UMS_CDSS_GetCDSNSURI(req->cds_version),
                                &browse_element)))
    {
        UMS_LOG_ERROR(("Failed to create <Browse> element."));
    }
    else
    {
        /* Allocate result document - this will be rendered to text and appended
         * as a text node, under a <Result> field.
         */
        if (!SYSTEM_STATUS_IS_OK(UMS_DXMLH_getUpnpRespDoc(&res)))
        {
            UMS_LOG_ERROR(("Failed to init result document."));
        }
        else
        {
            free_result_doc = true;

            upnp_err = formatBrowseResultDoc(type,
                                             cds_obj,
                                             req,
                                             &res,
                                             &updateID,
                                             &number_returned,
                                             &total_matches);
        }

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            size_t len;

            UMS_LOG_DBG(("NumberReturned = %u, TotalMatches = %u, UpdateID = %u",
                         number_returned, total_matches, updateID));

            if (!SYSTEM_STATUS_IS_OK(UMS_DXMLH_finaliseUpnpRespDoc(&res,
                                                                   &result,
                                                                   &len)))
            {
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

        if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode(
                                          (SYSTEMUTIL_XML_Node_t)browse_element,
                                          U("Result"),
                                          result,
                                          NULL)))
        {
            UMS_LOG_ERROR(("Failed to create <Result> element."));
        }
        else if (!SYSTEM_STATUS_IS_OK(addCommonResultXML(browse_element,
                                                         number_returned,
                                                         total_matches,
                                                         updateID)))
        {
            UMS_LOG_ERROR(("Failed to add common result XML."));
        }
        else
        {
            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
    }

    if (free_result_doc)
    {
        UMS_DXMLH_releaseUpnpRespDoc(&res);
    }

    return upnp_err;
}

/**
 * Formats SearchResponse.
 *
 * @param[in] cds_obj - CDS object info.
 * @param[in] search_criteria - search criteria string.
 * @param[in] req - CDS action request params.
 * @param[out] action_result - IXML response.
 *
 * @return upnp error code
 */
static int32_t formatSearchResp(const struct cds_object *cds_obj,
                                const UMS_String search_criteria,
                                const struct cdss_req *req,
                                SYSTEMUTIL_XML_Node_t action_result)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    SYSTEMUTIL_XML_Element_t search_element;
    struct dxml_doc res;
    uint8_t *result = NULL;
    bool free_result_doc = false;

    uint32_t updateID = 0u;
    uint32_t number_returned = 0u;
    uint32_t total_matches = 0u;

    UMS_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendNewChildElementNS(action_result,
                                U("u:SearchResponse"),
                                U("xmlns:u"),
                                UMS_CDSS_GetCDSNSURI(req->cds_version),
                                &search_element)))
    {
        UMS_LOG_ERROR(("Failed to create <SearchResponse> element."));
    }
    else
    {
        /* Allocate result document - this will be rendered to text and appended
         * as a text node, under a <Result> field.
         */
        if (!SYSTEM_STATUS_IS_OK(UMS_DXMLH_getUpnpRespDoc(&res)))
        {
            UMS_LOG_ERROR(("Failed to init result document."));
        }
        else
        {
            free_result_doc = true;

            upnp_err = formatSearchResultDoc(search_criteria,
                                             cds_obj,
                                             req,
                                             &res,
                                             &updateID,
                                             &number_returned,
                                             &total_matches);
        }

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            size_t len;

            if (!SYSTEM_STATUS_IS_OK(UMS_DXMLH_finaliseUpnpRespDoc(&res,
                                                                   &result,
                                                                   &len)))
            {
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

        if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendChildElementAndTextNode(
                                          (SYSTEMUTIL_XML_Node_t)search_element,
                                          U("Result"),
                                          result,
                                          NULL)))
        {
            UMS_LOG_ERROR(("Failed to create <Result> element."));
        }
        else if (!SYSTEM_STATUS_IS_OK(addCommonResultXML(search_element,
                                                         number_returned,
                                                         total_matches,
                                                         updateID)))
        {
            UMS_LOG_ERROR(("Failed to add common result XML."));
        }
        else
        {
            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
    }

    if (free_result_doc)
    {
        UMS_DXMLH_releaseUpnpRespDoc(&res);
    }

    return upnp_err;
}

/**
 * Initialise CDSS request structure.
 *
 * @param[in] req - pointer to structure to initialise.
 */
static void initialiseCDSSReq(struct cdss_req *req)
{
    req->count = 0u;
    req->filter = NULL;
    req->num_sort_criteria = 0u;
    req->offset = 0u;
    req->cds_version = 0u;
    memset(req->sort_criteria, 0, sizeof(req->sort_criteria));
}

/**
 * Parses SecureKey argument of X_NDS_DestroyObject or X_NDS_UpdateObject request
 * to produce binary buffer.
 *
 * @param[in] action_request - X_NDS_DestroyObject request xml.
 * @param[out] secure_key_buffer - buffer containing binary secure key. Must be
 *             freed with UMS_SV_free() after use.
 * @param[out] secure_key_buffer_len - size of buffer containing binary secure key.
 * @return true if "SecureKey" argument was present else false.
 */
static bool getSecureKeyBuffer(SYSTEMUTIL_XML_Node_t action_request,
                               uint8_t **secure_key_buffer,
                               uint32_t *secure_key_buffer_len)
{
    bool retval = true;
    const UMS_String secure_key_str;
    SYSTEM_STATUS status = UMS_STATUS_FAILED;

    secure_key_str = UMS_IXML_NodeGetChildElementValue(action_request, U("SecureKey"));

    if (secure_key_str != NULL)
    {
        status = UMS_parseHexString(secure_key_str,
                                    secure_key_buffer,
                                    secure_key_buffer_len);

        if (status == UMS_STATUS_FAILED)
        {
            *secure_key_buffer = NULL;
            *secure_key_buffer_len = 0u;
            retval = false;
        }
    }
    else
    {
        retval = false;
    }

    return retval;
}

/**
 * Parse all (X_NDS_]DestroyObject request parameters.
 *
 * @param[in] action_name - X_NDS_DestroyObject or DestroyObject
 * @param[in] action_request - [X_NDS_]DestroyObject request xml
 * @param[out] cds_obj - CDS object info
 * @param[out] version - CDS version
 * @param[out] secure_key_buffer - buffer containing binary secure key. Must be
 *             freed with UMS_SV_free() after use.
 * @param[out] secure_key_buffer_len - size of buffer containing binary secure key.
 *
 * @return upnp error code
 */
static int32_t parseDestroyObjectReq(const char *action_name,
                                     SYSTEMUTIL_XML_Node_t action_request,
                                     struct cds_object *cds_obj,
                                     uint8_t *version,
                                     uint8_t **secure_key_buffer,
                                     uint32_t *secure_key_buffer_len)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;

    UMS_DECLARE_FN();

    if (UMS_CDSS_ValidCDSVersion(action_request, version))
    {
        upnp_err = getObjectInfo(action_request, cds_obj);

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            if (ucstrcmp("X_NDS_DestroyObject", action_name) == 0)
            {
                if (getSecureKeyBuffer(action_request,
                                       secure_key_buffer,
                                       secure_key_buffer_len) == false)
                {
                    /* SecureKey argument was missing */
                    upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
                }
            }
            else
            {
                /* DestroyObject action so no SecureKey */
                *secure_key_buffer = NULL;
                *secure_key_buffer_len = 0u;
            }
        }
    }

    return upnp_err;
}

/** Frees property strings allocated on parsing UpdateObject request.
 *
 * @param[in] upd_list_size - size of the input array
 * @param[in] update - the array of updates
 *
 * @return upnp error code
 */
static void freeUpdateListStrings(uint32_t upd_list_size,
                                  struct cdss_obj_update update[])
{
    uint32_t i;

    for (i = 0u; i < upd_list_size; i++)
    {
        if (update[i].curr_tv.val != NULL)
        {
            (void)UMS_SV_free(update[i].curr_tv.val);
            update[i].curr_tv.val = NULL;
        }

        if (update[i].new_tv.val != NULL)
        {
            (void)UMS_SV_free(update[i].new_tv.val);
            update[i].new_tv.val = NULL;
        }
    }
}

/** Parses input XML to a property group property id and value string.
 *
 * NOTE : This function does not currently work with attributes.
 *
 * @param[in] xml - Property XML, e.g. <elem>Value</elem>
 * @param[out] tv - contains property id and value
 * @return upnp error code
 */
static int32_t parseProperty(const UMS_String xml,
                             struct cds_obj_tag_value *tv)
{
    int32_t upnp_err = UPNP_SOAP_E_CDS_BAD_METADATA;
    SYSTEMUTIL_XML_Document_t prop_doc = NULL;

    UMS_DECLARE_FN();

    if (xml[0] == (uint8_t)'\0')
    {
        tv->val = NULL;
        tv->ums_prop_id = UMS_PROP_UNDEFINED_ID;
    }
    else if (!SYSTEM_STATUS_IS_OK(
                    UMS_IXML_ParseBuffer(xml, &prop_doc)))
    {
        UMS_LOG_ERROR(("Failed to parse \"%s\"", xml));
    }
    else
    {
        SYSTEMUTIL_XML_NodeList_t nl;

        nl = SYSTEMUTIL_XML_Node_getChildNodes((SYSTEMUTIL_XML_Node_t)prop_doc);

        if (nl == NULL)
        {
            UMS_LOG_INFO(("No child nodes in \"%s\"", xml));
        }
        else if (SYSTEMUTIL_XML_NodeList_length(nl) != 1u)
        {
            UMS_LOG_INFO(("Too many children in \"%s\"", xml));
            SYSTEMUTIL_XML_NodeList_free(nl);
        }
        else
        {
            SYSTEMUTIL_XML_Node_t node;
            const UMS_String node_name;
            uint32_t lprop;
            const UMS_String lprop_val;

            node = SYSTEMUTIL_XML_NodeList_item(nl, 0u);
            node_name = SYSTEMUTIL_XML_Node_getNodeName(node);

            if (UMS_PROP_UpnpToUmsProp(node_name, &lprop)
                == UMS_STATUS_OK)
            {
                tv->ums_prop_id = lprop;
                upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

                lprop_val = UMS_IXML_GetChildTextNodeValue((SYSTEMUTIL_XML_Element_t)node);

                if (lprop_val != NULL)
                {
                    /* duplicate the string */
                    size_t str_size = ustrlen(lprop_val) + 1u;
                    tv->val = UMS_SV_alloc(str_size);

                    if (tv->val != NULL)
                    {
                        memcpy(tv->val, lprop_val, str_size);
                    }
                    else
                    {
                        UMS_LOG_ERROR(("Failed to alloc %u bytes.", str_size));
                        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    }
                }
                else
                {
                    tv->val = NULL;
                }
            }
            else
            {
                UMS_LOG_ERROR(("Property not recognised: \"%s\"", node_name));
            }

            SYSTEMUTIL_XML_NodeList_free(nl);
        }

        SYSTEMUTIL_XML_Document_free(prop_doc);
    }

    return upnp_err;
}

/** Parses a single Object Update from the original and new XML strings.
 *
 * @param[in] curr_xml - original value xml
 * @param[in] new_xml - new value xml
 * @param[out] update - parsed update
 * @return upnp error code
 */
static int32_t parseXMLUpdate(const UMS_String curr_xml,
                              const UMS_String new_xml,
                              struct cdss_obj_update *update)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

    struct cds_obj_tag_value *pcurr = &(update->curr_tv);
    struct cds_obj_tag_value *pnew = &(update->new_tv);

    UMS_DECLARE_FN();

    pcurr->val = NULL;
    pcurr->ums_prop_id = UMS_PROP_UNDEFINED_ID;

    pnew->val = NULL;
    pnew->ums_prop_id = UMS_PROP_UNDEFINED_ID;

    if (curr_xml != NULL)
    {
        if (ustrlen(curr_xml) != 0u)
        {
            upnp_err = parseProperty(curr_xml, pcurr);
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (new_xml != NULL)
        {
            if (ustrlen(new_xml) != 0u)
            {
                upnp_err = parseProperty(new_xml, pnew);
            }
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if ((pnew->ums_prop_id != UMS_PROP_UNDEFINED_ID) &&
            (pcurr->ums_prop_id != UMS_PROP_UNDEFINED_ID) &&
            (pnew->ums_prop_id != pcurr->ums_prop_id))
        {
            upnp_err = UPNP_SOAP_E_CDS_INVALID_NEW_TAG;
            UMS_LOG_INFO(("Properties do not match: current %u, new %u",
                    pcurr->ums_prop_id, pnew->ums_prop_id));
        }
        else if ((pnew->ums_prop_id == UMS_PROP_UNDEFINED_ID) &&
                 (pcurr->ums_prop_id == UMS_PROP_UNDEFINED_ID))
        {
            upnp_err = UPNP_SOAP_E_CDS_BAD_METADATA;
            UMS_LOG_INFO(("Null properties for current and new."));
        }
        else
        {

        }
    }

    return upnp_err;
}

/** Locates the CurrentTagValue and NewTagValue parameters and then loops
 * through the CSV lists, generating UMS properties and current / new value
 * pairings.
 *
 * @param[in] action_request - action request ixml
 * @param[in] upd_list_size - array size of upd_list
 * @param[out] upd_list_len - number of entries used in upd_list
 * @param[out] upd_list - list of updated properties
 * @return
 */
static int32_t parseCurrAndNewTags(SYSTEMUTIL_XML_Node_t action_request,
                                   uint32_t upd_list_size,
                                   uint32_t *upd_list_len,
                                   struct cdss_obj_update update[])
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    uint32_t i = 0u;

    const UMS_String curr_str;
    const UMS_String new_str;
    struct ums_csv_iterator *curr_it = NULL;
    struct ums_csv_iterator *new_it = NULL;
    const UMS_String empty_str = U("\0");

    UMS_DECLARE_FN();

    curr_str = UMS_IXML_NodeGetChildElementValue(action_request, U("CurrentTagValue"));
    new_str = UMS_IXML_NodeGetChildElementValue(action_request, U("NewTagValue"));

    UMS_LOG_DBG(("UpdateObject: CurrentTagValue = %s", curr_str));
    UMS_LOG_DBG(("UpdateObject: NewTagValue = %s", new_str));

    if (curr_str == NULL)
    {
        curr_str = empty_str;
    }

    if (new_str == NULL)
    {
        new_str = empty_str;
    }

    if (!SYSTEM_STATUS_IS_OK(UMS_CSVIteratorCreate(curr_str, &curr_it)))
    {
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        UMS_LOG_WARN(("UMS_CSVIteratorCreate failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(UMS_CSVIteratorCreate(new_str, &new_it)))
    {
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        UMS_LOG_WARN(("UMS_CSVIteratorCreate failed."));
    }
    else
    {
        UMS_String curr_el;
        UMS_String new_el;

        for (i = 0u;
             upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS;
             i++)
        {
            curr_el = NULL;
            new_el = NULL;

            (void)UMS_CSVIteratorNext(curr_it, &curr_el);
            (void)UMS_CSVIteratorNext(new_it, &new_el);

            if ((curr_el == NULL) &&
                (new_el == NULL))
            {
                /* We have reached the end of the input lists with identical
                 * numbers of parameters... break out of the loop.
                 */
                break;
            }
            else if (i == upd_list_size)
            {
                upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
                UMS_LOG_ERROR(("Tag lists too long (max %u).", upd_list_size));
            }
            else if ((curr_el == NULL) ||
                      (new_el == NULL))
            {
                /* differing numbers of parameters */
                upnp_err = UPNP_SOAP_E_CDS_PARAM_MISMATCH;
                UMS_LOG_ERROR(("Current and New tag lists of differing length."));
            }
            else
            {
                upnp_err = parseXMLUpdate(curr_el, new_el, &(update[i]));
            }
        }
    }

    /* cleanup */
    if (curr_it != NULL)
    {
        (void)UMS_CSVIteratorDestroy(curr_it);
    }

    if (new_it != NULL)
    {
        (void)UMS_CSVIteratorDestroy(new_it);
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        *upd_list_len = i;
    }
    else
    {
        freeUpdateListStrings(upd_list_size, update);
    }

    return upnp_err;
}

/**
 * Parse all UpdateObject request parameters.
 *
 * @param[in] action_name - X_NDS_UpdateObject or UpdateObject
 * @param[in] action_request - [X_NDS_]UpdateObject request xml
 * @param[out] version - CDS version of request
 * @param[out] cds_obj - object info
 * @param[in] upd_list_size - array size of upd_list
 * @param[out] upd_list_len - number of entries used in upd_list
 * @param[out] upd_list - list of updated properties
 * @param[out] secure_key_buffer - buffer containing binary secure key. Must be
 *             freed with UMS_SV_free() after use.
 * @param[out] secure_key_buffer_len - size of buffer containing binary secure key.
 *
 * @return upnp error code
 */
static int32_t parseUpdateObjectReq(const char *action_name,
                                    SYSTEMUTIL_XML_Node_t action_request,
                                    uint8_t *version,
                                    struct cds_object *cds_obj,
                                    uint32_t upd_list_size,
                                    uint32_t *upd_list_len,
                                    struct cdss_obj_update upd_list[],
                                    uint8_t **secure_key_buffer,
                                    uint32_t *secure_key_buffer_len)

{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;

    UMS_DECLARE_FN();

    if (UMS_CDSS_ValidCDSVersion(action_request, version))
    {
        upnp_err = getObjectInfo(action_request, cds_obj);
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err = parseCurrAndNewTags(action_request,
                                       upd_list_size,
                                       upd_list_len,
                                       upd_list);

        if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_CDSS_DISP_freeRegisteredObject(cds_obj);
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        if (ucstrcmp("X_NDS_UpdateObject", action_name) == 0)
        {
            if (getSecureKeyBuffer(action_request,
                                   secure_key_buffer,
                                   secure_key_buffer_len) == false)
            {
                /* SecureKey argument was missing */
                upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
            }
        }
        else
        {
            /* UpdateObject action so no SecureKey */
            *secure_key_buffer = NULL;
            *secure_key_buffer_len = 0u;
        }
    }

    return upnp_err;
}

/**********************/
/* Exported Functions */
/**********************/

void UMS_CDSS_ACTION_HandleBrowseRequest(SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_response,
                                         void *cookie)
{
    struct cdss_req req;
    enum browse_type br_type = BROWSE_UNDEF;
    struct cds_object cds_obj;

    int32_t upnp_err;
    const char *upnp_err_txt = NULL;

    UMS_DECLARE_FN();

    UMS_LOG_DBG(("Starting Browse"));

    initialiseCDSSReq(&req);

    req.filter = UMS_BITARRAY_Alloc(UMS_PROP_GetMaxUmsPropId());

    if (req.filter == NULL)
    {
        UMS_LOG_WARN(("Failed to alloc filter bit array."));
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else
    {
        upnp_err = parseBrowseReq(action_request, &cds_obj, &br_type, &req);

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_INFO(("parseBrowseReq OK"));

            upnp_err = validateBrowseReq(br_type, &req, &cds_obj);

            if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                UMS_LOG_WARN(("validateBrowseReq failed."));
            }
            else
            {
                UMS_LOG_INFO(("validateBrowseReq OK"));

                upnp_err = formatBrowseResp(br_type, &cds_obj, &req,
                                            action_response);

                if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    /* there will be an incomplete Browse response... we must
                     * free it.
                     */
                    SYSTEMUTIL_XML_Node_t sub_node =
                             SYSTEMUTIL_XML_Node_getFirstChild(action_response);

                    UMS_LOG_WARN(("formatBrowseResp failed."));

                    if (sub_node != NULL)
                    {
                        UMS_LOG_INFO(("freeing incomplete response."));
                        (void)SYSTEMUTIL_XML_Node_removeChild(action_response,
                                                              sub_node,
                                                              &sub_node);
                        SYSTEMUTIL_XML_Node_free(sub_node);
                    }
                }
                else
                {
                    UMS_LOG_INFO(("formatBrowseResp OK"));
                }
            }

            UMS_CDSS_DISP_freeRegisteredObject(&cds_obj);
        }
    }

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);
    }

    if (req.filter != NULL)
    {
        UMS_BITARRAY_Free(req.filter);
    }

    (void)UMS_CDSS_SSM_SendResponse("Browse",
                                    action_request,
                                    action_response,
                                    upnp_err,
                                    upnp_err_txt,
                                    cookie);
    return;
}

void UMS_CDSS_ACTION_HandleSearchRequest(SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_response,
                                         void *cookie)
{
    struct cdss_req req;
    struct cds_object cds_obj;

    const UMS_String search_criteria = NULL;

    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    const char *upnp_err_txt = NULL;

    UMS_DECLARE_FN();

    initialiseCDSSReq(&req);

    req.filter = UMS_BITARRAY_Alloc(UMS_PROP_GetMaxUmsPropId());

    if (req.filter == NULL)
    {
        UMS_LOG_WARN(("Failed to alloc filter bit array."));
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else
    {
        upnp_err = parseSearchReq(action_request,
                                  &cds_obj,
                                  &search_criteria,
                                  &req);

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_INFO(("parseSearchReq OK"));

            upnp_err = UMS_CDSS_DISP_validateSortCriteria(req.sort_criteria,
                                                          req.num_sort_criteria);

            if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                UMS_LOG_WARN(("validateSortCriteria failed."));
            }
            else
            {
                UMS_LOG_INFO(("validateSortCriteria OK"));

                upnp_err = formatSearchResp(&cds_obj,
                                            search_criteria,
                                            &req,
                                            action_response);

                if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    /* there will be an incomplete Search response... we must
                     * free it.
                     */
                    SYSTEMUTIL_XML_Node_t sub_node =
                             SYSTEMUTIL_XML_Node_getFirstChild(action_response);

                    UMS_LOG_WARN(("formatSearchResp failed."));

                    if (sub_node != NULL)
                    {
                        UMS_LOG_INFO(("freeing incomplete response."));
                        (void)SYSTEMUTIL_XML_Node_removeChild(action_response,
                                                              sub_node,
                                                              &sub_node);
                        SYSTEMUTIL_XML_Node_free(sub_node);
                    }
                }
                else
                {
                    UMS_LOG_INFO(("formatSearchResp OK"));
                }
            }

            UMS_CDSS_DISP_freeRegisteredObject(&cds_obj);
        }
    }

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);
    }

    if (req.filter != NULL)
    {
        UMS_BITARRAY_Free(req.filter);
    }

    (void)UMS_CDSS_SSM_SendResponse("Search",
                                    action_request,
                                    action_response,
                                    upnp_err,
                                    upnp_err_txt,
                                    cookie);
    return;
}

void UMS_CDSS_ACTION_HandleDestroyObjRequest(SYSTEMUTIL_XML_Node_t action_request,
                                             SYSTEMUTIL_XML_Node_t action_response,
                                             void *cookie)
{
    struct cds_object cds_obj;
    int32_t upnp_err;
    uint8_t version;
    uint8_t *secure_key_buffer;
    uint32_t secure_key_buffer_len;
    const char *action_name;

    UMS_DECLARE_FN();

    UMS_LOG_INFO(("[X_NDS_]DestroyObject request received."));

    action_name = (const char *)SYSTEMUTIL_XML_Node_getLocalName(action_request);

    upnp_err = parseDestroyObjectReq(action_name,
                                     action_request,
                                     &cds_obj,
                                     &version,
                                     &secure_key_buffer,
                                     &secure_key_buffer_len);

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        /* size this for the largest response string */
        char action_response_name[sizeof("u:X_NDS_DestroyObjectResponse")];

        (void)snprintf(action_response_name, sizeof(action_response_name),
                       "u:%sResponse", action_name);

        if (!SYSTEM_STATUS_IS_OK(
                UMS_IXML_AppendNewChildElementNS(
                        action_response,
                        (const UMS_String)action_response_name,
                        U("xmlns:u"),
                        UMS_CDSS_GetCDSNSURI(version),
                        NULL)))
        {
            UMS_LOG_ERROR(("Failed to add response node."));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            /* alloc a structure to remember the SSM request details. */
            struct ssm_req_info *req = UMS_SV_alloc(sizeof(*req));

            if (req != NULL)
            {
                strcpy(req->action_name, action_name);
                req->action_request = action_request;
                req->action_response = action_response;
                req->cookie = cookie;

                UMS_CDSS_DISP_DispatchDesObjReq(&cds_obj,
                                                secure_key_buffer,
                                                secure_key_buffer_len,
                                                req);
            }
            else
            {
                UMS_LOG_ERROR(("Failed to alloc ssm_req_info structure."));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
        }

        UMS_CDSS_DISP_freeRegisteredObject(&cds_obj);

        if (secure_key_buffer != NULL)
        {
            (void)UMS_SV_free(secure_key_buffer);
        }
    }

    /* If we have failed to pass the request on, reply to SSM immediately with
     * the error */
    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        const char *upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        (void)UMS_CDSS_SSM_SendResponse(action_name,
                                        action_request,
                                        action_response,
                                        upnp_err,
                                        upnp_err_txt,
                                        cookie);
    }
}

void UMS_CDSS_ACTION_HandleUpdateObjRequest(SYSTEMUTIL_XML_Node_t action_request,
                                            SYSTEMUTIL_XML_Node_t action_response,
                                            void *cookie)
{
    struct cds_object cds_obj;
    int32_t upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
    const char *upnp_err_txt = NULL;
    struct cdss_obj_update *upd_list;
    uint32_t upd_list_size;
    uint32_t num_updates = 0u;
    uint8_t version;
    const char *action_name;

    UMS_DECLARE_FN();

    UMS_LOG_DBG(("[X_NDS_]UpdateObject Request"));

    action_name = (const char *)SYSTEMUTIL_XML_Node_getLocalName(action_request);

    upd_list_size = UMS_GetConfiguration()->cds_options.max_obj_updates;
    upd_list = UMS_SV_calloc((size_t)upd_list_size, sizeof(*upd_list));

    if (upd_list != NULL)
    {
        uint8_t *secure_key_buffer;
        uint32_t secure_key_buffer_len;

        upnp_err = parseUpdateObjectReq(action_name,
                                        action_request,
                                        &version,
                                        &cds_obj,
                                        upd_list_size,
                                        &num_updates,
                                        upd_list,
                                        &secure_key_buffer,
                                        &secure_key_buffer_len);

        /* set action response XML for success condition. */
        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            /* size this for the largest response string */
            char action_response_name[sizeof("u:X_NDS_UpdateObjectResponse")];

            (void)snprintf(action_response_name, sizeof(action_response_name),
                           "u:%sResponse", action_name);

            if (SYSTEM_STATUS_IS_OK(
                    UMS_IXML_AppendNewChildElementNS(
                            action_response,
                            (const UMS_String)action_response_name,
                            U("xmlns:u"),
                            UMS_CDSS_GetCDSNSURI(version),
                            NULL)))
            {
                /* Dispatch UO request. */
                upnp_err = UMS_CDSS_DISP_DispatchUpdObjReq(&cds_obj,
                                                           num_updates,
                                                           upd_list,
                                                           secure_key_buffer,
                                                           secure_key_buffer_len);
            }
            else
            {
                UMS_LOG_ERROR(("Failed to add response node."));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }

            UMS_CDSS_DISP_freeRegisteredObject(&cds_obj);

            if (secure_key_buffer != NULL)
            {
                (void)UMS_SV_free(secure_key_buffer);
            }
        }

        /* free allocated property strings */
        freeUpdateListStrings(upd_list_size, upd_list);

        (void)UMS_SV_free(upd_list);
    }

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);
    }

    (void)UMS_CDSS_SSM_SendResponse(action_name,
                                    action_request,
                                    action_response,
                                    upnp_err,
                                    upnp_err_txt,
                                    cookie);
}

void UMS_CDSS_ACTION_SendASyncResponse(void *req_hdl,
                                       int32_t upnp_err,
                                       const char *error_text)
{
    struct ssm_req_info *req = req_hdl;

    UMS_DECLARE_FN();

    if (req != NULL)
    {
        (void)UMS_CDSS_SSM_SendResponse(req->action_name,
                                        req->action_request,
                                        req->action_response,
                                        upnp_err,
                                        error_text,
                                        req->cookie);

        (void)UMS_SV_free(req_hdl);
    }
    else
    {
        UMS_LOG_ERROR(("req_hdl is NULL."));
    }
}

void UMS_CDSS_ACTION_HandleVendorActionRequest(const char *action_name,
                                               SYSTEMUTIL_XML_Node_t action_request,
                                               SYSTEMUTIL_XML_Node_t action_response,
                                               void *cookie)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    struct ssm_req_info *req;
    UMS_DECLARE_FN();

    /* alloc a structure to remember the SSM request details. */
    req = UMS_SV_alloc(sizeof(*req));

    if (req != NULL)
    {
        strncpy(req->action_name, action_name, sizeof(req->action_name) - 1u);
        req->action_request = action_request;
        req->action_response = action_response;
        req->cookie = cookie;

        upnp_err = UMS_CDSS_DISP_DispVendorActReq(action_name,
                                                  action_request,
                                                  action_response,
                                                  req);
    }
    else
    {
        upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
        UMS_LOG_ERROR(("Failed to alloc ssm_req_info structure."));
    }

    /* If we have failed to pass the request on, reply to SSM immediately with
     * the error */
    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        const char *upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        (void)UMS_CDSS_SSM_SendResponse(action_name,
                                        action_request,
                                        action_response,
                                        upnp_err,
                                        upnp_err_txt,
                                        cookie);

        if (req != NULL)
        {
            (void)UMS_SV_free(req);
        }
    }
}

void UMS_CDSS_ACTION_HandleDelResRequest(SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_response,
                                         void *cookie)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    const UMS_String res_uri = NULL;
    struct ssm_req_info *req = NULL;

    UMS_DECLARE_FN();

    res_uri = UMS_IXML_NodeGetChildElementValue(action_request,
                                                U("ResourceURI"));
    if (NULL == res_uri)
    {
        UMS_LOG_ERROR(("Failed to retrieve the ResourceURI"));
        upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    }
    else
    {
        /* alloc a structure to remember the SSM request details. */
        req = UMS_SV_alloc(sizeof(*req));

        if (req != NULL)
        {
            strncpy(req->action_name, "DeleteResource", sizeof(req->action_name) - 1u);
            req->action_request = action_request;
            req->action_response = action_response;
            req->cookie = cookie;

            upnp_err = UMS_CDSS_DISP_DispatchDelResReq(res_uri, req);
        }
        else
        {
            UMS_LOG_ERROR(("Memory allocation failed !!"));
            upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
        }
    }

    /* If we have failed to pass the request on, reply to SSM immediately with
     * the error */
    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        const char *upnp_err_txt = UMS_ERR_GetCDSErrTxt(&upnp_err);

        (void)UMS_CDSS_SSM_SendResponse("DeleteResource",
                                        action_request,
                                        action_response,
                                        upnp_err,
                                        upnp_err_txt,
                                        cookie);

        if (req != NULL)
        {
            (void)UMS_SV_free(req);
        }
    }
}

