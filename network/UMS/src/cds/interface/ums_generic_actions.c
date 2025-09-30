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
 */

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "system_common.h"
#include "systemutil_xml_private.h"
#include "systemlocator.h"

#ifdef UMS_EXTRA_DEBUG
#include <string.h>
#endif

#include "ssm_upnp.h"

#include "ums_build_cfg.h"
#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_mem.h"
#include "ums_cds.h"
#include "ums_cds_callbacks.h"
#include "cds_dispatcher.h"
#include "ums_prop_conv.h"
#include "ums_cfg.h"
#include "ums_scp.h"
#include "ums_bit_array.h"
#include "ums_dxml.h"
#include "ustring.h"
#include "ums_av.h"
#include "cds_upnp_err.h"
#include "cds_dxml.h"
#include "ums_generic_actions.h"
#include "ums_cds_srs.h"

/***************/
/* Local Types */
/***************/

/* structure holding details about a registered or external container */
struct container_cfg
{
    const UMS_String cont_id_str;
    const struct UMS_CDS_ContainerCbs *cont_cbs;
    void *client_cont_priv;
    uint32_t bound_item_type;
};

/* Used to cache details of a particular object type i.e. either an item or
 * container type.
 *
 * item_prefix and item_pg_id are only relevant for item types.
 */
struct obj_type_details
{
     const DOMString item_prefix;
     uint32_t item_pg_id;
     struct bit_array *filter;
};

/* Cache holding details of object types.
 * When we process a browse/search request we have to take the supplied
 * filter and update it with the required properties and project specific properties
 * for each object type (container or item) etc. For example, since a container
 * can hold multiple types of object we therefore have to have multiple versions
 * of the filter, one for each object type. Therefore if we cache each version
 * of the filter against the object type, we don't have to generate the filter
 * each time we add an item to the response.
 *
 * type_details - indexed by object type.
 * num_types - number of elements in type_details.
 * req_filter - original filter for request.
 */
struct obj_type_cache
{
    struct obj_type_details *type_details;
    size_t num_types;
    const struct bit_array *req_filter;
};

/*******************/
/* Local Variables */
/*******************/

/* Cache holding details of object types including the filter to use. The
 * cache is cleared after completing each request.*/
static struct obj_type_cache f_obj_type_cache = {NULL, 0u, NULL};

/*******************/
/* Local Functions */
/*******************/

/************************/
/* DEBUG ONLY FUNCTIONS */
/************************/

#ifdef UMS_EXTRA_DEBUG

char *UMS_PROP_DbgGetPropStr(uint32_t ums_prop_id);

/** Converts filter bit array to corresponding list of properties.
 *
 *  @param[in] filter - filter bit array.
 *  @return list of corresponding properties or empty string on failure.
 */
static char *OutputFilterProps(const struct bit_array *filter)
{
    static char buffer[UMS_PRJ_MAX_NUM_CDS_PROPS * UMS_PRJ_MAX_CDS_PROP_NAME_LEN];

    uint32_t ums_prop_id;
    uint32_t largest_prop;

    buffer[0] = 0;
    largest_prop = UMS_BCFG_MaxNumCDSProps() - 1u;

    for (ums_prop_id = 0u; ums_prop_id <= largest_prop; ums_prop_id++)
    {
        if (UMS_BITARRAY_CheckBit(filter, ums_prop_id) == true)
        {
            if (UMS_PROP_IsValidUmsPropId(ums_prop_id) == true)
            {
                char *prop_str = UMS_PROP_DbgGetPropStr(ums_prop_id);

                if (prop_str != NULL)
                {
                    strcat(buffer, prop_str);
                }
                else
                {
                    buffer[0]=0;
                    break;
                }
            }
        }
    }

    return buffer;
}

#endif /* UMS_EXTRA_DEBUG */

/** Converts sort criteria to sort order object.
 *
 *  This function takes the sort order criteria, converts the properties
 *  to the equivalent UMS client property ids then invokes a callback to
 *  get the equivalent UMS client sort order object.
 *
 *  @param[in] cont_cbs - container callbacks
 *  @param[in] req - common cds request parameters.
 *  @param[in] client_cont_priv - UMS client's container private data.
 *  @param[in] object_filter - UMS client's object filter based on search criteria.
 *  @param[out] sort_order - UMS client's sort order object.
 *  @return UPnP error code
 */
static int32_t GetSortOrder(const struct UMS_CDS_ContainerCbs *cont_cbs,
                            const struct cdss_req *req,
                            void *client_cont_priv,
                            UMS_CDS_FILTER_HANDLE object_filter,
                            UMS_CDS_SORT_ORDER *sort_order)
{
    SYSTEM_STATUS status;
    struct UMS_CDS_SortCriteria ums_sort_crit;
    uint32_t i;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    UMS_DECLARE_FN();

    ums_sort_crit.num_criterion = req->num_sort_criteria;

    for (i = 0u; i < req->num_sort_criteria; i++)
    {
        ums_sort_crit.criterion[i].ascending = req->sort_criteria[i].ascending;
        ums_sort_crit.criterion[i].ums_prop_id = req->sort_criteria[i].ums_prop_id;
    }

    /* now get client sort order handle */
    if (ums_sort_crit.num_criterion == 0u)
    {
        *sort_order = UMS_CDS_NULL_SORT_ORDER;
        status = UMS_CDS_CB_STATUS_OK;
    }
    else
    {
        status = cont_cbs->sort_criteria_to_sort_order_cb(&ums_sort_crit,
                                                          client_cont_priv,
                                                          object_filter,
                                                          sort_order);
    }

    if (status == UMS_CDS_CB_STATUS_INVALID_SORT)
    {
        UMS_LOG_ERROR(("Invalid sort criteria"));
        upnp_err = UPNP_SOAP_E_CDS_SORT_CRIT_INVALID;
    }
    else if (status == UMS_CDS_CB_STATUS_INVALID_SEARCH)
    {
        UMS_LOG_ERROR(("Invalid search criteria"));
        upnp_err = UPNP_SOAP_E_CDS_SEARCH_CRIT_INVALID;
    }
    else
    {
        if (status != UMS_CDS_CB_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to get sort order handle (0x%08x)", status));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
    }

    return upnp_err;
}


/** Gets object filter based on search criteria.
 *
 *  This function takes the search criteria and converts it to an equivalent
 *  UMS client object filter.
 *
 *  @param[in] cont_cbs - container callbacks.
 *  @param[in] search_criteria - search criteria, will be NULL for a Browse action.
 *  @param[in] client_cont_priv - UMS client's container private data.
 *  @param[out] object_filter - UMS client's object filter.
 *  @return UPnP error code
 */
static int32_t GetObjectFilter(const struct UMS_CDS_ContainerCbs *cont_cbs,
                               const UMS_String search_criteria,
                               void *client_cont_priv,
                               UMS_CDS_FILTER_HANDLE *object_filter)
{
    SYSTEM_STATUS status;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    bool return_all = false;
    UMS_DECLARE_FN();

    if (search_criteria != NULL)
    {
        return_all = (ucstrcmp("*", search_criteria) == 0) ? true : false;
    }

    /* for a browse, search_criteria will be NULL */
    if ((search_criteria == NULL) || (return_all == true))
    {
        status = cont_cbs->get_default_obj_filter_cb(client_cont_priv,
                                                     object_filter);

        if (status != UMS_CDS_CB_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to get default object filter (0x%08x)", status));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
    }
    else
    {
        status = cont_cbs->get_obj_filter_cb(search_criteria,
                                             client_cont_priv,
                                             object_filter);

        if (status == UMS_CDS_CB_STATUS_INVALID_SEARCH)
        {
            UMS_LOG_ERROR(("Invalid search criteria"));
            upnp_err = UPNP_SOAP_E_CDS_SEARCH_CRIT_INVALID;
        }
        else
        {
            if (status != UMS_CDS_CB_STATUS_OK)
            {
                UMS_LOG_ERROR(("Failed to get object filter (0x%08x)", status));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
        }
    }

    return upnp_err;
}

/** Checks if a property is a REQUIRED property or not.
 *
 *  @param[in] pg_id - property group id for container.
 *  @param[in] ums_prop_id - UMS property id.
 *  @param[in] parent - Whether the property is a parent or a child property
 *
 *  @return true - If the property is REQUIRED.
 *  @return false - If the property is not REQUIRED.
 */
static bool IsRequiredProperty(uint32_t pg_id, uint32_t ums_prop_id, bool parent)
{
    const struct bit_array *required_props = NULL;
    bool retval = false;
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    uint32_t parent_ums_prop_id;

    if (parent == true)
    {
        status = UMS_PROP_PgGetReqProps(pg_id, &required_props);
    }
    else
    {
        if (UMS_PROP_PgGetParentProp(pg_id, ums_prop_id, &parent_ums_prop_id)
                                            == UMS_STATUS_OK)
        {
            status = UMS_PROP_PgGetChildReqProps(pg_id, parent_ums_prop_id,
                                                 &required_props);
        }
    }

    if (status == UMS_STATUS_OK)
    {
        if (required_props != NULL)
        {
            retval = UMS_BITARRAY_CheckBit(required_props, ums_prop_id);
        }
    }

    return retval;
}

/** Adds any required child properties for the specified property to the filter.
 *
 *  @param[in] pg_id - property group id for container.
 *  @param[in] ums_prop_id - UMS property id.
 *  @param[out] filter - property filter to update.
 *  @retval UPnP error code
 */
static int32_t AddRequiredChildProps(uint32_t pg_id,
                                     uint32_t ums_prop_id,
                                     struct bit_array *filter)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    const struct bit_array *required_props;
    UMS_DECLARE_FN();

    if (UMS_PROP_PgGetChildReqProps(pg_id, ums_prop_id,
                                    &required_props) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to get child required properties for (%u,%u)",
                        pg_id, ums_prop_id));
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else
    {
        /* There may not be any required children so check for NULL */
        if (required_props != NULL)
        {
            UMS_BITARRAY_BitwiseOREquals(filter, required_props, filter);
        }
    }

    return upnp_err;
}

/** Adds missing parent and required properties to the property filter.
 *
 *  /p filter is a bit array of the properties that were defined by the action's
 *  filter. However, the filter may include a dependent property and not its
 *  parent (independent property) e.g. res@size, therefore we need to add the
 *  parent to our filter.
 *
 *  There may also be required independent properties e.g. dc:title that were
 *  not part of the filter so we need to add those in.
 *
 *  Also for a particular independent property, a required dependent property may
 *  not have been specified in the filter. e.g. the filter may have just specified
 *  res and not added the required res@protocolInfo property.
 *
 *  Therefore we need to further process our property filter with respect to
 *  the previous rules before we start adding properties to our response.
 *
 *  @param[in] pg_id - parent group id.
 *  @param[in,out] filter - property filter bit array to update.
 *  @return UPnP error code
 */
static int32_t UpdateFilterWithMissingProps(uint32_t pg_id,
                                            struct bit_array *filter)
{
    SYSTEM_STATUS status;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    uint32_t ums_prop_id;
    const struct bit_array *required_props;
    UMS_DECLARE_FN();

    UMS_LOG_DBG(("Original filter before adding missing/required props = %s",
                  OutputFilterProps(filter)));

    /* If the filter is empty then this means that the Filter must be "" so we
     * only add the properties required by the CDS spec. */
    if (UMS_BITARRAY_CountBits(filter) == 0u)
    {
        UMS_BITARRAY_SetBit(filter, UMS_PROP_DC_TITLE_PROP_ID);
        UMS_BITARRAY_SetBit(filter, UMS_PROP_UPNP_CLASS_PROP_ID);
    }
    else
    {
        /* first add any required independent properties */
        status = UMS_PROP_PgGetReqProps(pg_id, &required_props);

        if (status != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to get required properties"));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

        }
        else
        {
            /* add them to our filter */
            UMS_BITARRAY_BitwiseOREquals(filter, required_props, filter);
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        bool is_parent;
        bool is_pg_prop;
        uint32_t largest_prop_id = UMS_BITARRAY_GetLargestValue(filter);

        /* now iterate through the properties adding any missing parent properties
         * and adding any required child properties.
         */
        for (ums_prop_id = 0u;
             (ums_prop_id <= largest_prop_id) && (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS);
             ums_prop_id++)
        {
            /* check if the current property has been set in the filter */
            if (UMS_BITARRAY_CheckBit(filter, ums_prop_id) == false)
            {
                /* no so we can ignore it */
            }
            else if (UMS_PROP_PgIsPgProp(pg_id, ums_prop_id, &is_pg_prop)
                        != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("UMS_PROP_PgIsPgProp failed for pg %u prop %u",
                                pg_id, ums_prop_id));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
            else if (is_pg_prop == false)
            {
                /* This property is not part of the PG so skip it */
            }
            else
            {
                /* Is it a parent (independent) property? */
                status = UMS_PROP_PgIsParentProp(pg_id, ums_prop_id, &is_parent);

                if (status != UMS_STATUS_OK)
                {
                    UMS_LOG_ERROR(("UMS_PROP_PgIsParentProp failed for (%u,%u)",
                                    pg_id, ums_prop_id));
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                }
                else
                {
                    if (is_parent == true)
                    {
                        uint32_t first_child_prop;
                        uint32_t last_child_prop;

                        /* This is an independent property but does it have
                         * any children ?
                         */
                        status = UMS_PROP_PgGetChildProps(pg_id,
                                                          ums_prop_id,
                                                          &first_child_prop,
                                                          &last_child_prop);
                        if (status != UMS_STATUS_OK)
                        {
                            UMS_LOG_ERROR(("Failed to get child properties for (%u,%u)",
                                            pg_id, ums_prop_id));
                            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

                        }
                        else
                        {
                            if (last_child_prop != UMS_PROP_UNDEFINED_ID)
                            {
                                /* it has children so add in any required
                                 * child properties.
                                 */
                                upnp_err = AddRequiredChildProps(pg_id,
                                                                 ums_prop_id,
                                                                 filter);

                                /* we can now skip any subsequent children in
                                 * the filter.
                                 */
                                ums_prop_id = last_child_prop;
                            }
                        }
                    }
                    else
                    {
                        uint32_t parent_prop_id;

                        /* This is a dependent property. So we need to add its
                         * parent and then add any child required properties.
                         * e.g. filter is res@size, so we add in res and then
                         * have to add the required res@protocolInfo.
                         */
                        status = UMS_PROP_PgGetParentProp(pg_id,
                                                          ums_prop_id,
                                                          &parent_prop_id);

                        if (status != UMS_STATUS_OK)
                        {
                            UMS_LOG_ERROR(("Failed to get parent property for (%u,%u)",
                                            pg_id, parent_prop_id));
                            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                        }
                        else
                        {
                            /* add parent to the filter */
                            UMS_BITARRAY_SetBit(filter, parent_prop_id);

                            /* now add any required child properties */
                            upnp_err = AddRequiredChildProps(pg_id,
                                                             parent_prop_id,
                                                             filter);
                        }
                    }
                }
            }
        }
        UMS_LOG_DBG(("Filter after adding missing/required props = %s",
                      OutputFilterProps(filter)));
    }

    return upnp_err;
}

/** Invokes callback to perform project specific update of CDS browse/search filter.
 *
 * @param[in] is_item_type - true if \p object_type refers to an item type.
 *                         - false if \p object_type refers to a container type.
 * @param[in] object_type - item or container type id.
 * @param[in,out] filter - property filter.
 * @parm[in] update_cds_filter_cb - filter update callback.
 * @return UPnP error code.
 */
static int32_t ProjectSpecificFilterUpdate(bool is_item_type,
                                           uint32_t object_type,
                                           struct bit_array *filter,
                                           UMS_CDS_UpdateCDSFilter update_cds_filter_cb)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    UMS_DECLARE_FN();

    if (update_cds_filter_cb != NULL)
    {
        uint32_t max_ums_prop_id = UMS_PROP_GetMaxUmsPropId();

        if (max_ums_prop_id == UMS_PROP_UNDEFINED_ID)
        {
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            UMS_LOG_ERROR(("UMS_PROP_GetMaxUmsPropId failed"));
        }
        else
        {
            bool *filter_ums_id_props;

            /* UMS property ids start at 0 hence the + 1u */
            uint32_t num_props = max_ums_prop_id + 1u;

            filter_ums_id_props = UMS_SV_calloc((size_t)num_props,
                                                sizeof(*filter_ums_id_props));

            if (filter_ums_id_props == NULL)
            {
                upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
                UMS_LOG_ERROR(("UMS_SV_calloc failed"));
            }
            else
            {
                uint32_t max_filter_prop_id = UMS_BITARRAY_GetLargestValue(filter);
                uint32_t ums_prop_id;

                /* we need to convert the property filter into an equivalent array
                 * of properties to pass to the client. */
                for (ums_prop_id = 0u; ums_prop_id <= max_filter_prop_id; ums_prop_id++)
                {
                    /* check if the current property has been set in the filter */
                    if (UMS_BITARRAY_CheckBit(filter, ums_prop_id) == true)
                    {
                        filter_ums_id_props[ums_prop_id] = true;
                    }
                    else
                    {
                        filter_ums_id_props[ums_prop_id] = false;
                    }
                }

                if (update_cds_filter_cb(is_item_type, object_type,
                                         filter_ums_id_props, num_props)
                        != UMS_CDS_CB_STATUS_OK)
                {
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    UMS_LOG_ERROR(("update_cds_filter_cb failed"));
                }
                else
                {
                    /* for any properties that the client has set, we need to
                     * set the correponding bit in the filter. */
                    for (ums_prop_id = 0u; ums_prop_id <= max_ums_prop_id; ums_prop_id++)
                    {
                        /* Check that the UMS client has not cleared any bits
                         * originally set by UMS, it should have only set bits. */
                        if (UMS_BITARRAY_CheckBit(filter, ums_prop_id)== true)
                        {
                            if (filter_ums_id_props[ums_prop_id] == false)
                            {
                                UMS_LOG_WARN(("UMS client has cleared property %u",
                                               ums_prop_id));
                            }
                        }
                        else
                        {
                            /* has the client set this bit? */
                            if (filter_ums_id_props[ums_prop_id] == true)
                            {
                                UMS_BITARRAY_SetBit(filter, ums_prop_id);
                            }
                        }
                    }
                }

                (void)UMS_SV_free(filter_ums_id_props);
            }
        }
    }

    return upnp_err;
}

/** Adds any child properties in the filter as attributes.
 *
 *  @param[in] xdoc - response XML document.
 *  @param[in] object - object to query for attributes.
 *  @param[in] prop_inst - parent (independent) property instance.
 *  @param[in] filter - PG properties to add specified by action's filter.
 *  @param[in] client_cont_priv - UMS client's container private data.
 *  @param[in] pg_id - property group id for container.
 *  @param[in] first_child_pg_prop - first child property (attribute).
 *  @param[in] last_child_pg_prop - last child property (attribute).
 *  @return UPnP error code
 */
static int32_t AddChildPropsAsAttributes(struct dxml_doc *xdoc,
                                         UMS_CDS_OBJECT_HANDLE object,
                                         uint32_t prop_inst,
                                         const struct bit_array *filter,
                                         void *client_cont_priv,
                                         uint32_t pg_id,
                                         uint32_t first_child_pg_prop,
                                         uint32_t last_child_pg_prop)
{
    bool is_pg_prop;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    uint32_t current_attr_prop;
    SYSTEM_STATUS status;
    const UMS_String prop_qname;
    const UMS_String prop_qattr;
    UMS_DECLARE_FN();

    /* add each child property as an attribute */
    for (current_attr_prop = first_child_pg_prop;
         (current_attr_prop <= last_child_pg_prop) &&
         (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS);
         current_attr_prop++)
    {
        /* check if the current property has been set in the filter */
        if (UMS_BITARRAY_CheckBit(filter, current_attr_prop) == false)
        {
            /* no so ignore */
        }
        /* check that the property is relevant for this object i.e. PG */
        else if (UMS_PROP_PgIsPgProp(pg_id, current_attr_prop, &is_pg_prop)
                    != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_PROP_PgIsPgProp failed for pg %u prop id %u",
                            pg_id, current_attr_prop));
        }
        else if (is_pg_prop == true)
        {
            struct ums_property *prop_priv;

            /* get the name of this property (attribute) */
            if (UMS_PROP_UmsPropToUpnp(current_attr_prop,
                                      &prop_qname,
                                      &prop_qattr) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("UMS_PROP_UmsPropToUpnp failed for (%u,%u)",
                                pg_id, current_attr_prop));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }

            if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                if (UMS_PROP_PgGetPropPriv(pg_id,
                                           current_attr_prop,
                                           (void **)&prop_priv) != UMS_STATUS_OK)
                {
                    UMS_LOG_ERROR(("UMS_PROP_PgGetPropPriv failed for (%u,%s@%s)",
                                    pg_id, prop_qname, prop_qattr));
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                }
                else
                {
                    struct UMS_CDS_PropertyCbs *prop_cbs = &prop_priv->property_cbs;

                    /* UMS_PRJ_MAX_PROP_VAL_BUFSIZE is set on a per project basis, so
                     * make this static so that this is not declared on the stack in
                     * case UMS_PRJ_MAX_PROP_VAL_BUFSIZE is a large value. Only a single
                     * thread accesses it so this is ok. */
                    static uint8_t prop_val_buff[UMS_PRJ_MAX_PROP_VAL_BUFSIZE];

                    prop_val_buff[0] = 0u;
                    status = prop_cbs->read_prop_cb(prop_priv->client_prop_id,
                                                    prop_inst,
                                                    object,
                                                    client_cont_priv,
                                                    prop_val_buff,
                                                    sizeof(prop_val_buff));

                    if (status == UMS_CDS_CB_STATUS_OK)
                    {
                        UMS_LOG_DBG(("        Property %s has value %s",
                                      UMS_PROP_DbgGetPropStr(current_attr_prop),
                                      prop_val_buff));

                        if (!SYSTEM_STATUS_IS_OK(UMS_DXML_add_attribute(xdoc,
                                                                        prop_qattr,
                                                                        prop_val_buff)))
                        {
                            UMS_LOG_ERROR(("Failed to add attribute %s@%s",
                                            prop_qname, prop_qattr));
                            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                        }
                    }
                    else if (status == UMS_CDS_CB_STATUS_SKIP)
                    {
                        /* This attribute is being skipped */
                    }
                    else
                    {
                        /* throw an error only if the read callback failed for
                           a REQUIRED property else ignore it and continue */

                        if (IsRequiredProperty(pg_id, current_attr_prop, false))
                        {
                            UMS_LOG_ERROR(("Failed to read value for %s@%s",
                                            prop_qname, prop_qattr));
                            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                        }
                    }
                }
            }
        }
        else
        {
            /* Property not relevant for this object */
        }
    }

    return upnp_err;
}

/* Adds an element and any attributes for a particular property instance.
 *
 *  @param[in] xdoc - response XML document.
 *  @param[in] pg_id - property group id for property to add.
 *  @param[in] ums_prop_id - UMS property id for property to add.
 *  @param[in] prop_inst - instance of (multi-valued) property to add.
 *  @param[in] object - object to query for property values.
 *  @param[in] client_cont_priv - UMS client's container private data.
 *  @param[in] filter - PG properties to add specified by action's filter.
 *  @param[in] prop_priv - property private data.
 *  @param[out] first_child_pg_prop - first child property (attribute).
 *  @param[out] last_child_pg_prop - last child property (attribute).
 *  @return UPnP error code
 */
static int32_t AddPropertyElement(struct dxml_doc *xdoc,
                                  uint32_t pg_id,
                                  uint32_t ums_prop_id,
                                  uint32_t prop_inst,
                                  UMS_CDS_OBJECT_HANDLE object,
                                  void *client_cont_priv,
                                  const struct bit_array *filter,
                                  struct ums_property *prop_priv,
                                  uint32_t first_child_pg_prop,
                                  uint32_t last_child_pg_prop)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_FAILED;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    const UMS_String prop_qname;
    const UMS_String prop_qattr;

    /* UMS_PRJ_MAX_PROP_VAL_BUFSIZE is set on a per project basis, so
     * make this static so that this is not declared on the stack in
     * case UMS_PRJ_MAX_PROP_VAL_BUFSIZE is a large value. Only a single
     * thread accesses it so this is ok. */
    static uint8_t prop_val_buff[UMS_PRJ_MAX_PROP_VAL_BUFSIZE] = "";
    UMS_DECLARE_FN();

    if (UMS_PROP_UmsPropToUpnp(ums_prop_id,
                               &prop_qname,
                               &prop_qattr) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_PROP_UmsPropToUpnp failed for (%u,%u)",
                        pg_id, ums_prop_id));
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else if (prop_qname == NULL)
    {
        UMS_LOG_ERROR(("Unexpected null property for (%u,%u)",
                        pg_id, ums_prop_id));
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else
    {
        /* we should be adding a property element so prop_qattr should
         * be null. */
        if (prop_qattr != NULL)
        {
            UMS_LOG_ERROR(("Unexpected attribute property %s@%s",
                            prop_qname, prop_qattr));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
    }

    /* read property value */
    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        struct UMS_CDS_PropertyCbs *prop_cbs = &prop_priv->property_cbs;

        prop_val_buff[0] = 0u;
        status = prop_cbs->read_prop_cb(prop_priv->client_prop_id,
                                        prop_inst,
                                        object,
                                        client_cont_priv,
                                        prop_val_buff,
                                        sizeof(prop_val_buff));

        /* Client can return a failure code or can deliberately not want to add
         * the property by returning UMS_CDS_CB_STATUS_SKIP. In both cases we
         * skip adding the property unless it is a required property in which
         * case the action will fail. */
        if (status != UMS_CDS_CB_STATUS_OK)
        {
            /* Throw an error only if the read property failed or was skipped for
               a REQUIRED property. */
            if (IsRequiredProperty(pg_id, ums_prop_id, true) == true)
            {
                UMS_LOG_ERROR(("Read prop value failed for prop %s attr = %s st=0x%08x",
                                prop_qname, prop_qattr, status));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
            else
            {
                /* Not a required property so we'll just skip adding this property */
                status = UMS_CDS_CB_STATUS_SKIP;
            }
        }
    }

    if ((upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS) &&
        (status != UMS_CDS_CB_STATUS_SKIP))
    {
        /* add element node for property */
        if (!SYSTEM_STATUS_IS_OK(
                UMS_DXML_open_element(xdoc, prop_qname)))
        {
            UMS_LOG_ERROR(("Failed to add element %s", prop_qname));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else
        {
            /* has this property got any children (attributes)? */
            if (last_child_pg_prop != UMS_PROP_UNDEFINED_ID)
            {
                upnp_err = AddChildPropsAsAttributes(xdoc,
                                                     object,
                                                     prop_inst,
                                                     filter,
                                                     client_cont_priv,
                                                     pg_id,
                                                     first_child_pg_prop,
                                                     last_child_pg_prop);
            }

            /* add property value to response */
            if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                UMS_LOG_DBG(("      Property %s has value %s",
                             UMS_PROP_DbgGetPropStr(ums_prop_id), prop_val_buff));

                if (!SYSTEM_STATUS_IS_OK(
                        UMS_DXML_add_text_node(xdoc, prop_val_buff)))
                {
                    UMS_LOG_ERROR(("Failed to add %s prop value", prop_qname));
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                }
            }

            /* now close element */
            if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                if (!SYSTEM_STATUS_IS_OK(UMS_DXML_close_element(xdoc)))
                {
                    UMS_LOG_ERROR(("Failed to add %s prop value", prop_qname));
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                }
            }
        }
    }
    return upnp_err;
}

/** Adds an <item> element and attributes for the object to the response document.
 *  The format of the CDS ID is dependent on \p bound_prefix. If it is true
 *  then the format is
 *      prefix : locator id
 *  else
 *      parent container id @ prefix : locator id
 *
 *  @param[in] xdoc - response XML document.
 *  @param[in] object - object to add item for.
 *  @param[in] cont_cbs - container callbacks.
 *  @param[in] client_cont_priv - client's container private data.
 *  @param[in] bound_prefix - true if \p cds_id_prefix is bound to \p parent_id.
 *  @param[in] parent_id - parent container id.
 *  @param[in] cds_id_item_prefix - item's CDS id prefix.
 *  @return UPnP error code
 */
static int32_t AddItemNode(struct dxml_doc *xdoc,
                           UMS_CDS_OBJECT_HANDLE object,
                           const struct UMS_CDS_ContainerCbs *cont_cbs,
                           void *client_cont_priv,
                           bool bound_prefix,
                           const UMS_String parent_id,
                           const UMS_String cds_id_item_prefix)
{
    SYSTEM_STATUS status;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    bool restricted = false;
    UMS_String cds_id = NULL;
    uint8_t ref_cds_id[UMS_BOUND_CDS_OBJ_ID_MAX_BUFSIZE] = "";

    UMS_DECLARE_FN();

    upnp_err = UMS_GenericCreateCDSObjId(object,
                                         bound_prefix,
                                         parent_id,
                                         cds_id_item_prefix,
                                         cont_cbs->get_item_locator_cb,
                                         client_cont_priv,
                                         &cds_id);

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        status = cont_cbs->get_item_restricted_cb(object,
                                                  client_cont_priv,
                                                  &restricted);

        if (status != UMS_CDS_CB_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to get restricted for object %x", object));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
    }

    /* ref id is optional so check for NULL */
    if ((upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS) &&
        (cont_cbs->get_item_ref_id != NULL))
    {
        status = cont_cbs->get_item_ref_id(object,
                                           client_cont_priv,
                                           sizeof(ref_cds_id),
                                           ref_cds_id);
        if (status != UMS_CDS_CB_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to get ref id for object %x", object));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        UMS_LOG_DBG(("Adding item id=%s refID=%s restricted=%d parentID=%u",
                      cds_id, ref_cds_id, restricted, parent_id));
        if (!SYSTEM_STATUS_IS_OK(UMS_CDSS_DXML_AddItemNode(xdoc,
                                                           parent_id,
                                                           cds_id,
                                                           ref_cds_id,
                                                           restricted)))
        {
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
    }

    if (cds_id != NULL)
    {
        (void)UMS_SV_free(cds_id);
    }

    return upnp_err;
}

/** Browse an external container's metadata.
 *
 *  @param[in] cont_obj - external container object.
 *  @param[in] container_type - type of external container.
 *  @param[in] cont_priv - parent container's private data.
 *  @param[in] filter - property filter.
 *  @param[out] xdoc - response XML document.
 *  @return UPnP error code
 */
static int32_t BrowseExtContMD(UMS_CDS_OBJECT_HANDLE cont_obj,
                               uint32_t container_type,
                               void *cont_priv,
                               const struct bit_array *filter,
                               struct dxml_doc *xdoc)
{
    SYSTEM_STATUS status;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    const struct UMS_CDS_ContainerCbs *cont_cbs;
    const struct ums_type_cbs *priv_cbs;
    struct UMS_CDS_ExtContainerInfo ext_cont_info;
    UMS_DECLARE_FN();

    /* Get the callbacks for this container type */
    status = UMS_PROP_PgGetPriv(container_type,
                                (void **)&priv_cbs);

    if (status != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_PROP_PgGetPriv failed"));
    }
    else if (priv_cbs->is_item_cb == true)
    {
        UMS_LOG_ERROR(("%u is not a container PG", container_type));
    }
    else
    {
        cont_cbs = &priv_cbs->u.cont_cbs;

        if (cont_cbs->get_ext_container_info == NULL)
        {
            UMS_LOG_WARN(("get_ext_container_info is NULL"));
        }
        else if (cont_cbs->get_ext_container_info(cont_obj,
                                                  &ext_cont_info) != UMS_CDS_CB_STATUS_OK)
        {
            UMS_LOG_ERROR(("get_ext_container_info failed"));
        }
        else
        {
            if ((ext_cont_info.container_id_str != NULL) &&
                (ext_cont_info.parent_container_id_str != NULL))
            {
                if (UMS_CDSS_DXML_AddContainerNode(xdoc,
                                                   ext_cont_info.parent_container_id_str,
                                                   ext_cont_info.container_id_str,
                                                   ext_cont_info.child_count,
                                                   ext_cont_info.restricted,
                                                   ext_cont_info.searchable)
                                                   == UMS_STATUS_DXML_OK)
                {
                    upnp_err = UMS_GenericAddObjProps(xdoc,
                                                      cont_obj,
                                                      container_type,
                                                      cont_priv,
                                                      filter);

                    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                    {
                        if (UMS_DXML_close_element(xdoc) == UMS_STATUS_DXML_OK)
                        {
                            UMS_LOG_DBG(("Adding container id=%s parentID=%s"
                                          " child count=%u restricted=%u searchable=%u",
                                          ext_cont_info.container_id_str,
                                          ext_cont_info.parent_container_id_str,
                                          ext_cont_info.child_count,
                                          ext_cont_info.restricted,
                                          ext_cont_info.searchable));
                        }
                        else
                        {
                            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                            UMS_LOG_ERROR(("UMS_DXML_close_element failed"));
                        }
                    }
                    else
                    {
                        UMS_LOG_ERROR(("UMS_GenericAddObjProps failed"));
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("UMS_CDSS_DXML_AddContainerNode failed for %s",
                                   ext_cont_info.container_id_str));
                }
            }

            if (cont_cbs->free_ext_container_info != NULL)
            {
                if (cont_cbs->free_ext_container_info(&ext_cont_info)
                    != UMS_CDS_CB_STATUS_OK)
                {
                    UMS_LOG_ERROR(("free_ext_container_info failed"));
                }
            }
        }
    }

    return upnp_err;
}

/** Browse a container's metadata.
 *
 *  @param[in] container_id - id of container being browsed.
 *  @param[in] filter - property filter.
 *  @param[out] xdoc - response XML document.
 *  @return UPnP error code
 */
static int32_t BrowseRegContMD(uint32_t container_id,
                            const struct bit_array *filter,
                            struct dxml_doc *xdoc)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    uint32_t child_count;
    const struct cdss_container *cont_details;
    const struct cdss_container *parent_cont_details;
    UMS_DECLARE_FN();

    if (UMS_CDSS_DISP_GetContDetails(container_id,
                                     &cont_details) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_CDSS_DISP_GetContDetails failed for container %u",
                       container_id));
    }
    else if (UMS_CDSS_DISP_FindContChildren(container_id,
                                            NULL,
                                            &child_count) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_CDSS_DISP_findContChildren failed for cont %u",
                        container_id));
    }
    else
    {
        UMS_String parent_cont_id_str = NULL;
        struct ums_container *cont_priv = cont_details->priv;

        /* Is this the root container? */
        if (cont_details->parent_id == UMS_CDS_INVALID_CONTAINER_ID)
        {
            parent_cont_id_str = (UMS_String)"-1";
        }
        else if (UMS_CDSS_DISP_GetContDetails(cont_details->parent_id,
                                              &parent_cont_details) == UMS_STATUS_OK)
        {
            parent_cont_id_str = parent_cont_details->cont_id_str;
        }
        else
        {
            UMS_LOG_ERROR(("UMS_CDSS_DISP_GetContDetails failed for container %u",
                           cont_details->parent_id));
        }

        if (parent_cont_id_str != NULL)
        {
            if (UMS_CDSS_DXML_AddContainerNode(xdoc,
                                               parent_cont_id_str,
                                               cont_details->cont_id_str,
                                               child_count,
                                               cont_details->restricted,
                                               cont_details->searchable)
                                               == UMS_STATUS_DXML_OK)
            {
                /* UMS_CDS_NULL_OBJECT_HANDLE signals to the UMS client we are
                 * requesting the properties for a container and not an object
                 * within a container.*/
                upnp_err = UMS_GenericAddObjProps(xdoc,
                                                  UMS_CDS_NULL_OBJECT_HANDLE,
                                                  cont_priv->container_type,
                                                  cont_priv->client_priv,
                                                  filter);

                if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    if (UMS_DXML_close_element(xdoc) == UMS_STATUS_DXML_OK)
                    {
                        UMS_LOG_DBG(("Adding container id=%u parentID=%u"
                                      " child count=%u restricted=%u searchable=%u",
                                      container_id,
                                      cont_details->parent_id,
                                      child_count,
                                      cont_details->restricted,
                                      cont_details->searchable));
                        upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                    }
                    else
                    {
                        UMS_LOG_ERROR(("UMS_DXML_close_element failed"));
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("UMS_GenericAddObjProps failed"));
                }
            }
            else
            {
                UMS_LOG_ERROR(("UMS_CDSS_DXML_AddContainerNode failed for %u",
                               container_id));
            }
        }
    }

    return upnp_err;
}

/** Initialises the object type details cache for the processing of a browse/
 *  search request.
 *
 *  @param[in] is_item_type - true if the cache is going to refer to item types.
 *                            false if it is going to refer to container types (PG ids).
 *  @param[in] req_filter - original browse/search filter.
 *  @return UPnP error
 */
static int32_t InitObjTypeDetailsCache(bool is_item_type,
                                       const struct bit_array *req_filter)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    UMS_DECLARE_FN();

    if (is_item_type == true)
    {
        f_obj_type_cache.num_types = (size_t)UMS_CDSS_DISP_GetNumItemTypes();
    }
    else
    {
        f_obj_type_cache.num_types = (size_t)UMS_PROP_GetNumPgIds();
    }

    f_obj_type_cache.type_details = UMS_SV_calloc(f_obj_type_cache.num_types,
                                        sizeof(*f_obj_type_cache.type_details));

    if (f_obj_type_cache.type_details == NULL)
    {
        UMS_LOG_ERROR(("UMS_SV_calloc failed"));
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else
    {
        f_obj_type_cache.req_filter = req_filter;
    }

    return upnp_err;
}

/** Clears the object type details cache */
static void ClearObjTypeDetailsCache(void)
{
    size_t idx;

    if (f_obj_type_cache.type_details != NULL)
    {
        for (idx = 0u; idx < f_obj_type_cache.num_types; idx++)
        {
            if (f_obj_type_cache.type_details[idx].filter != NULL)
            {
                UMS_BITARRAY_Free(f_obj_type_cache.type_details[idx].filter);
            }
        }

        (void)UMS_SV_free(f_obj_type_cache.type_details);
        f_obj_type_cache.type_details = NULL;
    }

    /* This is the original filter which is freed separately so we can just set
     * to NULL */
    f_obj_type_cache.req_filter = NULL;
}

/** Gets the details for the specified object type from the cache.
 *  \p object_type refers to either an item type or a container type (PG id).
 *  If the object type is not in the cache then it initialises its entry
 *  and creates the appropriate filter.
 *
 *  @param[in] object_type - object type to look up.
 *  @param[in] is_item_type - true if object_type refers to an item type.
 *                            false if it refers to a container type (PG id).
 *  @param[in] update_cds_filter_cb - callback for UMS client to update filter.
 *  @param[out] obj_details - corresponding object type details.
 *  @return UPnP error.
 */
static int32_t GetCachedObjTypeDetails(uint32_t object_type,
                                       bool is_item_type,
                                       UMS_CDS_UpdateCDSFilter update_cds_filter_cb,
                                       struct obj_type_details *obj_details)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    UMS_DECLARE_FN();

    /* do we have an initialised cache entry for this object type? */
    if (f_obj_type_cache.type_details[object_type].filter == NULL)
    {
        uint32_t obj_pg_id = UMS_PROP_INVALID_PG_ID;

        if (is_item_type == true)
        {
            const struct cdss_item *item;

            if (UMS_CDSS_DISP_GetItemTypeDetails(object_type,
                                                 &item) == UMS_STATUS_OK)
            {
                f_obj_type_cache.type_details[object_type].item_prefix = item->prefix;
                f_obj_type_cache.type_details[object_type].item_pg_id = item->pg_id;
                obj_pg_id = item->pg_id;
            }
            else
            {
                UMS_LOG_ERROR(("UMS_CDSS_DISP_GetItemTypeDetails failed for type %u",
                                object_type));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
        }
        else
        {
            /* container type */
            f_obj_type_cache.type_details[object_type].item_prefix = NULL;
            f_obj_type_cache.type_details[object_type].item_pg_id = UMS_PROP_INVALID_PG_ID;
            obj_pg_id = object_type;
        }

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            uint32_t obj_filter_size;
            struct bit_array *obj_filter;

            /* The required properties that we add to the filter are dependent on the type
             * of the object we're adding to the response. So we'll create another filter
             * that we can copy the default filter into and then update with the object
             * specific required properties.
             */
            obj_filter_size = UMS_BITARRAY_GetLargestValue(f_obj_type_cache.req_filter);
            obj_filter = UMS_BITARRAY_Alloc(obj_filter_size);

            if (obj_filter == NULL)
            {
                UMS_LOG_ERROR(("UMS_BITARRAY_Alloc failed"));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
            else
            {
                /* Add any missing parent properties and any required properies
                 * that are specific to this object */
                UMS_BITARRAY_BitwiseOREquals(obj_filter,
                                             f_obj_type_cache.req_filter,
                                             obj_filter);
                upnp_err = UpdateFilterWithMissingProps(obj_pg_id,
                                                        obj_filter);

                /* Perform any project specific filter processing specified by
                 * the UMS client. */
                if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    upnp_err = ProjectSpecificFilterUpdate(
                                    true,
                                    object_type,
                                    obj_filter,
                                    update_cds_filter_cb);

                    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                    {
                        f_obj_type_cache.type_details[object_type].filter = obj_filter;
                    }
                    else
                    {
                        UMS_LOG_ERROR(("ProjectSpecificFilterUpdate failed"));
                        UMS_BITARRAY_Free(obj_filter);
                        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("UpdateFilterWithMissingProps failed"));
                    UMS_BITARRAY_Free(obj_filter);
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                }
            }
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        *obj_details = f_obj_type_cache.type_details[object_type];
    }

    return upnp_err;
}

/** Adds <container> elements for a set of child containers taking into account
 *  the start index and number of requested items. start_index must be
 *  less than cont_child_list_len i.e. we have containers to add.
 *
 *  @param[in] filter - property filter.
 *  @param[in] cont_child_list - list of child containers.
 *  @param[in] cont_child_list_len - number of child containers.
 *  @param[in] start_index - start index into results list.
 *  @param[in] req_num_items - number of requested items.
 *  @param[out] xdoc - response XML document.
 *  @return UPnP error code
 */
static int32_t AddChildContainerNodes(const struct bit_array *filter,
                                      const uint32_t *cont_child_list,
                                      uint32_t cont_child_list_len,
                                      uint32_t start_index,
                                      uint32_t req_num_items,
                                      struct dxml_doc *xdoc)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    uint32_t idx;
    uint32_t end_index;
    UMS_DECLARE_FN();

    UMS_LOG_DBG(("Adding container nodes"));

    /* are we starting beyond the end of the list of containers? */
    if (start_index >= cont_child_list_len)
    {
        upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    }
    else
    {
        /* Depending on the number of items requested we'll either add all or a
         * subset of the containers */
        if ((start_index + req_num_items) > cont_child_list_len)
        {
            /* we'll add containers and items to the response so the end index is
             * the end of the container list i.e. we'll add all containers. */
            end_index = cont_child_list_len - 1u;
        }
        else
        {
            /* we'll add only a subset of the containers */
            end_index = (start_index + req_num_items) - 1u;
        }

        upnp_err = InitObjTypeDetailsCache(false, filter);

        for (idx = start_index;
             (idx <= end_index) && (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS);
             idx++)
        {
            const struct cdss_container *cont_details;
            const struct UMS_CDS_ContainerCbs *cont_cbs;
            void *client_cont_priv;

            if (UMS_GenericGetRegContInfo(cont_child_list[idx],
                                          &cont_details,
                                          &cont_cbs,
                                          &client_cont_priv) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("UMS_GenericGetRegContInfo failed for container %u",
                               cont_child_list[idx]));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
            else
            {
                struct obj_type_details obj_details;
                struct ums_container *cont_priv = cont_details->priv;

                upnp_err = GetCachedObjTypeDetails(cont_priv->container_type,
                                                   false,
                                                   cont_cbs->update_cds_filter_cb,
                                                   &obj_details);

                if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    upnp_err = BrowseRegContMD(cont_child_list[idx],
                                               obj_details.filter,
                                               xdoc);
                }
            }
        }

        ClearObjTypeDetailsCache();
    }

    return upnp_err;
}

/** Adds <container> elements for a set of child external containers taking into
 *  account the start index and number of requested items. start_index must be
 *  less than cont_child_list_len i.e. we have containers to add.
 *
 *  @param[in] filter - property filter.
 *  @param[in] list_params - list request parameters.
 *  @param[in] xdoc - response XML document.
 *  @param[in] cont_cbs - container callbacks.
 *  @param[out] cont_child_list_len - number of child containers.
 *  @return UPnP error code
 */
static int32_t AddChildExtContainerNodes(const struct bit_array *filter,
                                         const struct UMS_CDS_GetListParams *list_params,
                                         struct dxml_doc *xdoc,
                                         const struct UMS_CDS_ContainerCbs *cont_cbs,
                                         uint32_t *cont_child_list_len)
{
    SYSTEM_STATUS status;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    uint32_t idx;
    uint32_t actual_num_conts = 0u;
    UMS_CDS_LIST_HANDLE list = UMS_CDS_NULL_LIST_HANDLE;
    UMS_DECLARE_FN();

    UMS_LOG_DBG(("Adding external container nodes"));

    status = cont_cbs->get_list_cb(list_params,
                                   cont_child_list_len,
                                   &actual_num_conts,
                                   &list);

    if (status == UMS_CDS_CB_STATUS_NO_OBJECTS)
    {
        UMS_LOG_ERROR(("Failed to get object list UMS_CDS_CB_STATUS_NO_OBJECTS"));
        upnp_err = UPNP_SOAP_E_CDS_CANNOT_PROCESS;
    }
    else if (status != UMS_CDS_CB_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to get object list (0x%08x)", status));
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else if ((list != UMS_CDS_NULL_LIST_HANDLE) && (*cont_child_list_len != 0u))
    {
        upnp_err = InitObjTypeDetailsCache(false, filter);

        for (idx = 0u;
             (idx < actual_num_conts) && (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS);
             idx++)
        {
            UMS_CDS_OBJECT_HANDLE cont_obj = UMS_CDS_NULL_OBJECT_HANDLE;
            uint32_t cont_type;

            status = cont_cbs->get_list_object_cb(list,
                                                  idx,
                                                  list_params->cont_priv,
                                                  &cont_obj,
                                                  &cont_type);

            if (status != UMS_CDS_CB_STATUS_OK)
            {
                UMS_LOG_ERROR(("Failed to get object num %d (0x%08x)", idx, status));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
            else if (cont_type == UMS_CDS_INVALID_CONT_TYPE)
            {
                UMS_LOG_ERROR(("Invalid object type"));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
            else
            {
                struct obj_type_details obj_details;

                upnp_err = GetCachedObjTypeDetails(cont_type,
                                                   false,
                                                   cont_cbs->update_cds_filter_cb,
                                                   &obj_details);

                if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    upnp_err = BrowseExtContMD(cont_obj,
                                               cont_type,
                                               list_params->cont_priv,
                                               obj_details.filter,
                                               xdoc);
                }

                if (cont_cbs->free_object_cb != NULL)
                {
                    status = cont_cbs->free_object_cb(cont_obj, list_params->cont_priv);

                    if (status != UMS_CDS_CB_STATUS_OK)
                    {
                        UMS_LOG_ERROR(("free_object_cb failed (0x%08x)", status));
                    }
                }
            }
        }

        ClearObjTypeDetailsCache();

        if (cont_cbs->free_list_cb != NULL)
        {
            if (cont_cbs->free_list_cb(list, list_params->cont_priv)
                    != UMS_CDS_CB_STATUS_OK)
            {
                UMS_LOG_ERROR(("free_list_cb failed"));
            }
        }
    }
    else
    {
        UMS_LOG_INFO(("No external containers to add"));
    }

    return upnp_err;
}

/** Adds <item> elements to the XML response.
 *
 *  @param[in] list - list of items (objects) to add.
 *  @param[in] num_items - number of items in the list.
 *  @param[in] container_id - id of container holding items.
 *  @param[in] client_cont_priv - client's private data for the container.
 *  @param[in] cont_cbs - container callbacks.
 *  @param[in] req - common cds request parameters.
 *  @param[in] bound_item_type - container's bound item type.
 *  @param[out] xdoc - response document.
 *  @return UPnP error code
 */
static int32_t AddItems(UMS_CDS_LIST_HANDLE list,
                        uint32_t num_items,
                        const UMS_String container_id,
                        void *client_cont_priv,
                        const struct UMS_CDS_ContainerCbs *cont_cbs,
                        const struct cdss_req *req,
                        uint32_t bound_item_type,
                        struct dxml_doc *xdoc)
{
    SYSTEM_STATUS status;
    bool bound_prefix;
    int32_t upnp_err;
    uint32_t idx;
    uint32_t object_type;
    struct obj_type_details obj_details = {NULL, 0u, NULL};
    UMS_CDS_OBJECT_HANDLE object;
    UMS_DECLARE_FN();

    /* Is the prefix bound to a single container instance? */
    bound_prefix = (bound_item_type != UMS_CDS_INVALID_ITEM_TYPE);

    upnp_err = InitObjTypeDetailsCache(true, req->filter);

    /* iterate through objects in list, querying their properties */
    for (idx = 0u;
         (idx < num_items) && (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS);
         idx++)
    {
        object = UMS_CDS_NULL_OBJECT_HANDLE;

        status = cont_cbs->get_list_object_cb(list,
                                              idx,
                                              client_cont_priv,
                                              &object,
                                              &object_type);

        if (status != UMS_CDS_CB_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to get object num %d (0x%08x)", idx, status));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else if (object_type == UMS_CDS_INVALID_ITEM_TYPE)
        {
            UMS_LOG_ERROR(("Invalid object type"));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        /* Is the container only supposed to contain one type of object? */
        else if ((bound_prefix == true) &&
                 (object_type != bound_item_type))
        {
            UMS_LOG_WARN(("Container %s is bound to item type %u but item"
                          "type %u was returned", container_id,
                          bound_item_type, object_type));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else
        {
            upnp_err = GetCachedObjTypeDetails(object_type,
                                               true,
                                               cont_cbs->update_cds_filter_cb,
                                               &obj_details);
        }

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            /* add <item> element and its attributes to the response doc */
            upnp_err = AddItemNode(xdoc,
                                   object,
                                   cont_cbs,
                                   client_cont_priv,
                                   bound_prefix,
                                   container_id,
                                   obj_details.item_prefix);
        }

        /* now add item's properties */
        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            upnp_err = UMS_GenericAddObjProps(xdoc,
                                              object,
                                              obj_details.item_pg_id,
                                              client_cont_priv,
                                              obj_details.filter);
        }

        /* close <item> node */
        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            if (!SYSTEM_STATUS_IS_OK(UMS_DXML_close_element(xdoc)))
            {
                UMS_LOG_ERROR(("Failed to close item node"));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
        }
        else
        {
            UMS_LOG_ERROR(("UMS_GenericAddObjProps failed"));
        }

        if ((object != UMS_CDS_NULL_OBJECT_HANDLE) &&
            (cont_cbs->free_object_cb != NULL))
        {
            status = cont_cbs->free_object_cb(object, client_cont_priv);

            if (status != UMS_CDS_CB_STATUS_OK)
            {
                UMS_LOG_ERROR(("free_object_cb failed (0x%08x)", status));
            }
        }
    }

    ClearObjTypeDetailsCache();

    return upnp_err;
}

/** Generic handling of browse and search requests.
 *
 * Browse and search requests are handled in the same way except for the filter.
 * For browses the default filter is used and for searches the filter is based
 * on the search criteria.
 *
 * @param[in] container_id - identifies container.
 * @param[in] cont_details - container details.
 * @param[in] cont_cbs - container callbacks.
 * @param[in] req - common cds request parameters.
 * @param[in] search_criteria - search criteria, NULL for a browse.
 * @param[out] xdoc - response document.
 * @param[out] actual_count - the number of returned results.
 * @param[out] total_matches - the total number of available results (0 if
 *              unknown).
 * @return UPnP error code
 */
static int32_t GenericBrowseSearch(uint32_t container_id,
                                   const struct ums_container_cfg *cont_details,
                                   const struct cdss_req *req,
                                   const UMS_String search_criteria,
                                   struct dxml_doc *xdoc,
                                   uint32_t *actual_count,
                                   uint32_t *total_matches)
{
    SYSTEM_STATUS status;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    uint32_t req_num_items = req->count;
    uint32_t max_returnable_items;
    uint32_t start_index = 0u;
    uint32_t total_num_items = 0u;
    uint32_t total_num_conts = 0u;
    uint32_t actual_num_items = 0u;
    uint32_t actual_num_conts = 0u;
    uint32_t *cont_child_list = NULL;
    uint32_t cont_child_list_len = 0u;
    UMS_CDS_SORT_ORDER sort_order = UMS_CDS_NULL_SORT_ORDER;
    UMS_CDS_FILTER_HANDLE object_filter = UMS_CDS_NULL_FILTER_HANDLE;
    UMS_CDS_LIST_HANDLE list = UMS_CDS_NULL_LIST_HANDLE;
    const struct UMS_CDS_ContainerCbs *cont_cbs = cont_details->cont_cbs;
    bool db_available;
    UMS_DECLARE_FN();

    /* check that the database associated with container is available for us to query */
    status = cont_cbs->is_db_avail_cb(cont_details->client_cont_priv, &db_available);

    if ((status != UMS_CDS_CB_STATUS_OK) || (db_available == false))
    {
        UMS_LOG_WARN(("Db for container %u not available : st 0x%08x avail %d",
                       container_id, status, db_available));
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else
    {
        /* restrict the number of results returned */
        max_returnable_items = UMS_GetConfiguration()->cds_options.max_returned_items;

        if ((req_num_items == 0u) || (req_num_items > max_returnable_items))
        {
            req_num_items = max_returnable_items;
        }

        UMS_LOG_DBG(("Requesting list of %u items", req_num_items));

        start_index = req->offset;

        /* If this is a registered container we need to see if there are any
         * child containers */
        if (container_id != UMS_CDS_INVALID_CONTAINER_ID)
        {
            if (UMS_CDSS_DISP_FindContChildren(container_id,
                                               &cont_child_list,
                                               &cont_child_list_len) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("UMS_CDSS_CONT_findChildren failed for container %u",
                               container_id));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
            else
            {
                /* if this is a search then we currently only allow searches to be
                 * performed on leaf containers. */
                if (search_criteria != NULL)
                {
                    if (cont_child_list_len != 0u)
                    {
                        UMS_LOG_WARN(("Search attempted on non-leaf container %u",
                                      container_id));
                        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    }
                }
                else
                {
                    /* For Browse we need to include number of containers in TotalMatches */
                    total_num_conts = cont_child_list_len;
                }
            }
        }
    }

    /* convert search criteria to object filter */
    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err = GetObjectFilter(cont_cbs,
                                   search_criteria,
                                   cont_details->client_cont_priv,
                                   &object_filter);
    }

    /* process sort criteria */
    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        upnp_err = GetSortOrder(cont_cbs,
                                req,
                                cont_details->client_cont_priv,
                                object_filter,
                                &sort_order);
    }

    /* If we are browsing or searching an external container we need to add
     * any child containers.
     * If we are browsing a registered container that does not have any
     * registered child containers then we need to add any external containers.
     * Note: search is only supported on leaf registered containers so we will
     * never add containers for this case.
     */
    if ((upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS) &&
        ((container_id == UMS_CDS_INVALID_CONTAINER_ID) || /* External container */
         (search_criteria == NULL))) /* Browse on registered container */
    {
        /* For external container case, cont_child_list_len will be 0 */
        if (cont_child_list_len == 0u)
        {
            struct UMS_CDS_GetListParams list_params;

            list_params.list_object_type = UMS_CDS_OT_CONTAINER;
            list_params.filter = object_filter;
            list_params.sort_order = sort_order;
            list_params.start_index = start_index;
            list_params.req_num_objs = req_num_items;
            list_params.cont_priv = cont_details->client_cont_priv;

            upnp_err = AddChildExtContainerNodes(req->filter,
                                                 &list_params,
                                                 xdoc,
                                                 cont_cbs,
                                                 &cont_child_list_len);

            total_num_conts = cont_child_list_len;
        }
        else
        {
            /* Add any registered containers */
            upnp_err = AddChildContainerNodes(req->filter,
                                              cont_child_list,
                                              cont_child_list_len,
                                              start_index,
                                              req_num_items,
                                              xdoc);
        }
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        /* The start index and requested num items passed in are relative to our
         * combined list of containers and items. Once we've added the containers
         * we need to adjust the start index and requested number of items so
         * that they are correct relative to the list of items we're about to add. */
        if (start_index < cont_child_list_len)
        {
            uint32_t num_conts_from_start_index = cont_child_list_len - start_index;

            /* Is the number of requested items greater than the number of
             * containers taking the start index into account? */
            if (req_num_items > num_conts_from_start_index)
            {
                req_num_items -= num_conts_from_start_index;
                actual_num_conts = num_conts_from_start_index;
                start_index = 0u;
            }
            else
            {
                /* we just added containers, no object items to add so we
                 * can set req_num_items to 0 */
                actual_num_conts = req_num_items;
                req_num_items = 0u;
            }
        }
        else
        {
            /* we're starting passed the list of containers */
            start_index -= cont_child_list_len;
        }
    }

    /* get a list of sorted, filtered objects to export */
    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        struct UMS_CDS_GetListParams params;

        params.list_object_type = UMS_CDS_OT_ITEM;
        params.filter = object_filter;
        params.sort_order = sort_order;
        params.start_index = start_index;
        params.req_num_objs = req_num_items;
        params.cont_priv = cont_details->client_cont_priv;

        status = cont_cbs->get_list_cb(&params,
                                       &total_num_items,
                                       &actual_num_items,
                                       &list);

        if (status == UMS_CDS_CB_STATUS_NO_OBJECTS)
        {
            UMS_LOG_ERROR(("Failed to get object list UMS_CDS_CB_STATUS_NO_OBJECTS"));
            upnp_err = UPNP_SOAP_E_CDS_CANNOT_PROCESS;
        }
        else
        {
            if (status != UMS_CDS_CB_STATUS_OK)
            {
                UMS_LOG_ERROR(("Failed to get object list (0x%08x)", status));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
            else
            {
                UMS_LOG_DBG(("About to add items : actual %u total %u",
                             total_num_items, actual_num_items));
            }
        }
    }

    /* get_list_object_cb can be NULL if a container only has child containers */
    if ((upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS) &&
        (cont_cbs->get_list_object_cb != NULL) &&
        (list != UMS_CDS_NULL_LIST_HANDLE))
    {
        upnp_err = AddItems(list,
                            actual_num_items,
                            cont_details->cont_id_str,
                            cont_details->client_cont_priv,
                            cont_cbs,
                            req,
                            cont_details->bound_item_type,
                            xdoc);
    }

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        *actual_count = actual_num_items + actual_num_conts;
        *total_matches = total_num_items + total_num_conts;
    }

    if (cont_child_list != NULL)
    {
        (void)UMS_SV_free(cont_child_list);
    }

    if ((sort_order != UMS_CDS_NULL_SORT_ORDER) &&
        (cont_cbs->free_sort_order_cb != NULL))
    {
        status = cont_cbs->free_sort_order_cb(sort_order, cont_details->client_cont_priv);

        if (status != UMS_CDS_CB_STATUS_OK)
        {
            UMS_LOG_ERROR(("free_sort_order_cb failed (0x%08x)", status));
        }
    }

    if (object_filter != UMS_CDS_NULL_FILTER_HANDLE)
    {
        status = cont_cbs->free_obj_filter_cb(object_filter, cont_details->client_cont_priv);

        if (status != UMS_CDS_CB_STATUS_OK)
        {
            UMS_LOG_ERROR(("free_obj_filter_cb failed (0x%08x)", status));
        }
    }

    if ((list != UMS_CDS_NULL_LIST_HANDLE) &&
        (cont_cbs->free_list_cb != NULL))
    {
        status = cont_cbs->free_list_cb(list, cont_details->client_cont_priv);

        if (status != UMS_CDS_CB_STATUS_OK)
        {
            UMS_LOG_ERROR(("free_list_cb failed (0x%08x)", status));
        }
    }

    return upnp_err;
}

/** Verifies that the supplied tag value is the same as the current value of
 *  the property.
 *
 *  @param[in] client_obj - object being updated.
 *  @param[in] pg_id - property group id.
 *  @param[in] cont_priv - private data associated with container.
 *  @param[in] prop_priv - private data associated with property.
 *  @param[in] tv - tag value for property being updated.
 *  @return UMS_STATUS_OK if tag value verified ok else UMS_STATUS_FAILED.
 */
static SYSTEM_STATUS VerifyTagValue(UMS_CDS_OBJECT_HANDLE client_obj,
                                    uint32_t pg_id,
                                    void *cont_priv,
                                    struct ums_property *prop_priv,
                                    const struct cds_obj_tag_value *tv)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    uint32_t num_prop_inst;
    struct UMS_CDS_PropertyCbs *prop_cbs = &prop_priv->property_cbs;
    UMS_DECLARE_FN();

    if (prop_cbs->num_prop_inst_cb(prop_priv->client_prop_id,
                                   client_obj,
                                   cont_priv,
                                   &num_prop_inst) == UMS_CDS_CB_STATUS_OK)
    {
        if (num_prop_inst == 0u)
        {
            /* property does not exist */
            UMS_LOG_WARN(("Zero prop inst for %u, %u", pg_id, tv->ums_prop_id));
        }
        else if (num_prop_inst != 1u)
        {
            /* we don't support updating multivalued properties where there
             * is more than one instance. */
            UMS_LOG_WARN(("Updating multivalued prop %u, %u",
                          pg_id, tv->ums_prop_id));
        }
        else
        {
            /* UMS_PRJ_MAX_PROP_VAL_BUFSIZE is set on a per project basis, so
             * make this static so that this is not declared on the stack in
             * case UMS_PRJ_MAX_PROP_VAL_BUFSIZE is a large value. Only a single
             * thread accesses it so this is ok. */
            static uint8_t prop_value_buffer[UMS_PRJ_MAX_PROP_VAL_BUFSIZE];

            prop_value_buffer[0] = 0u;
            if (prop_cbs->read_prop_cb(prop_priv->client_prop_id,
                                       0u,
                                       client_obj,
                                       cont_priv,
                                       prop_value_buffer,
                                       (uint32_t)UMS_PRJ_MAX_PROP_VAL_BUFSIZE)
                                       == UMS_CDS_CB_STATUS_OK)
            {
                if (strncmp((char *)tv->val, (char *)prop_value_buffer,
                             (size_t)UMS_PRJ_MAX_PROP_VAL_BUFSIZE) == 0)
                {
                    ret_status = UMS_STATUS_OK;
                }
                else
                {
                    UMS_LOG_WARN(("Values for prop %u, %u not the same, "
                                  "cur %s new %s", pg_id, tv->ums_prop_id,
                                  prop_value_buffer, tv->val));
                }
            }
            else
            {
                UMS_LOG_ERROR(("Failed to read property %u, %u",
                                pg_id, tv->ums_prop_id));
            }
        }
    }
    else
    {
        UMS_LOG_ERROR(("Failed to get num prop inst for %u, %u",
                        pg_id, tv->ums_prop_id));
    }

    return ret_status;
}

/** Deletes the specified property.
 *
 *  @param[in] client_obj - object being updated.
 *  @param[in] pg_id - property group id.
 *  @param[in] cont_priv - private data associated with container.
 *  @param[in] tv - tag value for property being deleted.
 *  @param[in] item_id - locator part of CDS id.
 *  @return upnp error
 */
static int32_t DeleteProperty(UMS_CDS_OBJECT_HANDLE client_obj,
                              uint32_t pg_id,
                              void *cont_priv,
                              const struct cds_obj_tag_value *tv,
                              const UMS_String item_id)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    struct ums_property *prop_priv;
    const struct bit_array *required_props;
    UMS_DECLARE_FN();

    if (UMS_PROP_PgGetPropPriv(pg_id,
                               tv->ums_prop_id,
                               (void **)&prop_priv)
                               != UMS_STATUS_OK)
    {
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        UMS_LOG_ERROR(("UMS_PROP_PgGetPropPriv failed for %u,%u",
                       pg_id, tv->ums_prop_id));
    }
    else
    {
        struct UMS_CDS_PropertyCbs *prop_cbs = &prop_priv->property_cbs;

        if (prop_cbs->delete_prop_val == NULL)
        {
            upnp_err = UPNP_SOAP_E_CDS_READ_ONLY_TAG;
            UMS_LOG_WARN(("Deleting prop %u not permitted. NULL delete callback",
                           prop_priv->client_prop_id));
        }
        else if (UMS_PROP_PgGetReqProps(pg_id, &required_props) != UMS_STATUS_OK)
        {
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            UMS_LOG_ERROR(("UMS_PROP_PGGetReqProps failed for PG %u", pg_id));
        }
        else if (UMS_BITARRAY_CheckBit(required_props, tv->ums_prop_id) == true)
        {
            upnp_err = UPNP_SOAP_E_CDS_REQUIRED_TAG;
            UMS_LOG_WARN(("Trying to delete required property %u,%u",
                           pg_id, tv->ums_prop_id));
        }
        else if (VerifyTagValue(client_obj,
                                pg_id,
                                cont_priv,
                                prop_priv,
                                tv)
                                != UMS_STATUS_OK)
        {
            upnp_err = UPNP_SOAP_E_CDS_INVALID_CURR_TAG;
        }
        else
        {
            SYSTEM_STATUS status;

            status = prop_cbs->delete_prop_val(prop_priv->client_prop_id,
                                               0u,
                                               client_obj,
                                               cont_priv);

            if (status == UMS_CDS_CB_STATUS_READ_ONLY)
            {
                upnp_err = UPNP_SOAP_E_CDS_READ_ONLY_TAG;
                UMS_LOG_WARN(("Trying to delete prop %u, %u which is read only",
                               pg_id, tv->ums_prop_id));
            }
            else
            {
                if (status != UMS_CDS_CB_STATUS_OK)
                {
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    UMS_LOG_ERROR(("Failed to delete prop %u, %u",  pg_id, tv->ums_prop_id));
                }
            }
        }
    }

    return upnp_err;
}

/** Adds the specified property.
 *
 *  @param[in] client_obj - object being updated.
 *  @param[in] pg_id - property group id.
 *  @param[in] cont_priv - private data associated with container.
 *  @param[in] tv - tag value for property being added.
 *  @param[in] item_id - locator part of CDS id.
 *  @return upnp error
 */
static int32_t AddProperty(UMS_CDS_OBJECT_HANDLE client_obj,
                           uint32_t pg_id,
                           void *cont_priv,
                           const struct cds_obj_tag_value *tv,
                           const UMS_String item_id)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    struct ums_property *prop_priv;
    UMS_DECLARE_FN();

    if (UMS_PROP_PgGetPropPriv(pg_id,
                               tv->ums_prop_id,
                               (void **)&prop_priv)
                               != UMS_STATUS_OK)
    {
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        UMS_LOG_ERROR(("UMS_PROP_PgGetPropPriv failed for %u,%u",
                       pg_id, tv->ums_prop_id ));
    }
    else
    {
        SYSTEM_STATUS status;
        struct UMS_CDS_PropertyCbs *prop_cbs = &prop_priv->property_cbs;

        if (prop_cbs->write_prop_cb == NULL)
        {
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            UMS_LOG_WARN(("Adding prop %u not permitted. NULL write callback",
                           prop_priv->client_prop_id));
        }
        else
        {
            status = prop_cbs->write_prop_cb(prop_priv->client_prop_id,
                                             0u,
                                             client_obj,
                                             cont_priv,
                                             tv->val);

            if (status == UMS_CDS_CB_STATUS_INVALID_VALUE)
            {
                upnp_err = UPNP_SOAP_E_CDS_INVALID_NEW_TAG;
                UMS_LOG_WARN(("value %s is invalid for prop %u, %u",
                               tv->val, pg_id, tv->ums_prop_id));
            }
            else
            {
                if (status != UMS_CDS_CB_STATUS_OK)
                {
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    UMS_LOG_ERROR(("Failed to add prop %u, %u with value %s",
                                   pg_id, tv->ums_prop_id, tv->val));
                }
            }
        }
    }

    return upnp_err;
}

/** Updates the specified property.
 *
 *  @param[in] client_obj - object being updated.
 *  @param[in] pg_id - property group id.
 *  @param[in] cont_priv - private data associated with container.
 *  @param[in] curr_tv - current tag value for property being updated.
 *  @param[in] new_tv - new tag value for property being updated.
 *  @param[in] item_id - locator part of CDS id.
 *  @return upnp error
 */
static int32_t UpdateProperty(UMS_CDS_OBJECT_HANDLE client_obj,
                              uint32_t pg_id,
                              void *cont_priv,
                              const struct cds_obj_tag_value *curr_tv,
                              const struct cds_obj_tag_value *new_tv,
                              const UMS_String item_id)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    struct ums_property *prop_priv;
    UMS_DECLARE_FN();

    if (UMS_PROP_PgGetPropPriv(pg_id,
                               curr_tv->ums_prop_id,
                               (void **)&prop_priv)
                               != UMS_STATUS_OK)
    {
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        UMS_LOG_ERROR(("UMS_PROP_PgGetPropPriv failed for %u,%u",
                       pg_id, curr_tv->ums_prop_id ));
    }
    else
    {
        struct UMS_CDS_PropertyCbs *prop_cbs = &prop_priv->property_cbs;

        if (prop_cbs->write_prop_cb == NULL)
        {
            upnp_err = UPNP_SOAP_E_CDS_READ_ONLY_TAG;
            UMS_LOG_WARN(("Updating prop %u not permitted. NULL write callback",
                           prop_priv->client_prop_id));
        }
        else if (VerifyTagValue(client_obj,
                                pg_id,
                                cont_priv,
                                prop_priv,
                                curr_tv)
                                != UMS_STATUS_OK)
        {
            upnp_err = UPNP_SOAP_E_CDS_INVALID_CURR_TAG;
        }
        else
        {
            SYSTEM_STATUS status;

            status = prop_cbs->write_prop_cb(prop_priv->client_prop_id,
                                             0u,
                                             client_obj,
                                             cont_priv,
                                             new_tv->val);

            if (status == UMS_CDS_CB_STATUS_INVALID_VALUE)
            {
                upnp_err = UPNP_SOAP_E_CDS_INVALID_NEW_TAG;
                UMS_LOG_WARN(("value %s is invalid for prop %u, %u",
                               new_tv->val, pg_id, new_tv->ums_prop_id));
            }
            else if (status == UMS_CDS_CB_STATUS_READ_ONLY)
            {
                upnp_err = UPNP_SOAP_E_CDS_READ_ONLY_TAG;
                UMS_LOG_WARN(("Trying to update prop %u, %u which is read only",
                               pg_id, new_tv->ums_prop_id));
            }
            else
            {
                if (status != UMS_CDS_CB_STATUS_OK)
                {
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    UMS_LOG_ERROR(("Failed to update prop %u, %u with value %s",
                                   pg_id, new_tv->ums_prop_id, new_tv->val));
                }
            }
        }
    }

    return upnp_err;
}

/** Gets the corresponding UMS client object for the specified CDS locator and
 *  checks that the object is unrestricted.
 *
 *  @param[in] item_type - item type handle.
 *  @param[in] item_id - locator part of CDS id.
 *  @param[in] cont_cbs - container callbacks.
 *  @param[in] cont_client_priv - client's private data for container.
 *  @param[out] client_obj - corresponding UMS client object.
 */
static int32_t GetLocatedObject(uint32_t item_type,
                                const UMS_String item_id,
                                const struct UMS_CDS_ContainerCbs *cont_cbs,
                                void *cont_client_priv,
                                UMS_CDS_OBJECT_HANDLE *client_obj)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    SYSTEM_STATUS status;
    UMS_DECLARE_FN();

    status = cont_cbs->get_located_object_cb(item_type,
                                             item_id,
                                             cont_client_priv,
                                             client_obj);

    if (status == UMS_CDS_CB_NO_SUCH_OBJECT)
    {
        UMS_LOG_ERROR(("Item %s does not exist", item_id));
        upnp_err = UPNP_SOAP_E_CDS_NO_SUCH_OBJECT;
    }
    else if (status != UMS_CDS_CB_STATUS_OK)
    {
        UMS_LOG_ERROR(("Get located obj for item %s failed", item_id));
    }
    else
    {
        bool restricted;

        if (cont_cbs->get_item_restricted_cb(*client_obj,
                                             cont_client_priv,
                                             &restricted)
                                             == UMS_CDS_CB_STATUS_OK)
        {
            if (restricted == true)
            {
                UMS_LOG_ERROR(("Trying to update restricted obj %s", item_id));
                upnp_err = UPNP_SOAP_E_CDS_OBJECT_RESTRICTED;
            }
            else
            {
                upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
            }
        }

        if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            if (cont_cbs->free_object_cb != NULL)
            {
                if (cont_cbs->free_object_cb(*client_obj, cont_client_priv)
                        != UMS_CDS_CB_STATUS_OK)
                {
                    UMS_LOG_ERROR(("Freeing of object failed"));
                }
            }
        }
    }

    return upnp_err;
}

/** Gets details about an external container.
 *
 *  @param[in] container_id_str - external container id string.
 *  @param[out] container_object - corresponding container object.
 *  @param[out] container_type - corresponding container type.
 *  @param[out] cont_cbs - container callbacks.
 *  @return UPnP error code
 */
static int32_t GetExtContDetails(const UMS_String container_id_str,
                                 UMS_CDS_OBJECT_HANDLE *container_object,
                                 uint32_t *container_type,
                                 const struct UMS_CDS_ContainerCbs **cont_cbs)
{
    int32_t upnp_err = UPNP_SOAP_E_CDS_NO_SUCH_OBJECT;
    uint32_t pg_id;
    const struct ums_type_cbs *priv_cbs;
    UMS_CDS_OBJECT_HANDLE object;
    UMS_DECLARE_FN();

    /* we don't know the type (and hence property group id) for the external
     * container so therefore we must iterate through all of the container
     * property groups, invoking the get_ext_container_obj callback (if it is
     * defined) until we get success. We'll then know the corresponding type and
     * also have the corresponding object. */
    for (pg_id = 0u;
         (pg_id < UMS_PROP_GetNumPgIds()) && (upnp_err == UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);
         pg_id++)
    {
        if (UMS_PROP_PgGetPriv(pg_id, (void **)&priv_cbs) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_PROP_PgGetPriv failed for pg_id %u", pg_id));
        }
        else if (priv_cbs == NULL)
        {
            /* SRS creates a single PG with no private data so ignore */
        }
        else if (priv_cbs->is_item_cb == true)
        {
            /* not a container type so ignore */
        }
        else
        {
            const struct UMS_CDS_ContainerCbs *cbs = &priv_cbs->u.cont_cbs;

            if (cbs->get_ext_container_obj == NULL)
            {
                /* external containers not supported for this container type
                 * so ignore */
            }
            else if (cbs->get_ext_container_obj(container_id_str,
                                                &object)
                                                != UMS_CDS_CB_STATUS_OK)
            {
                UMS_LOG_ERROR(("UMS_CDS_GetExtContainerObj failed for %s",
                               container_id_str));
            }
            else if (object == UMS_CDS_NULL_OBJECT_HANDLE)
            {
                /* This is not the container type so ignore */
            }
            else
            {
                *container_object = object;
                *container_type = pg_id;
                *cont_cbs = cbs;
                upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
            }
        }
    }

    return upnp_err;
}

int32_t UMS_GenericGetContainerDetails(uint32_t container_id,
                            const UMS_String ext_container_id_str,
                            struct ums_container_cfg *cont_details,
                            struct UMS_CDS_ExtContainerInfo *ext_cont_info)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    const struct UMS_CDS_ContainerCbs *cont_cbs;
    UMS_DECLARE_FN();

    /* is this an external container? */
    if (container_id == UMS_CDS_INVALID_CONTAINER_ID)
    {
        UMS_CDS_OBJECT_HANDLE container_object;
        uint32_t container_type;

        upnp_err = GetExtContDetails(ext_container_id_str,
                                     &container_object,
                                     &container_type,
                                     &cont_cbs);

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            if (cont_cbs->get_ext_container_info(container_object,
                                                 ext_cont_info)
                                                 != UMS_CDS_CB_STATUS_OK)
            {
                UMS_LOG_ERROR(("get_ext_container_info failed for %s",
                                ext_container_id_str));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
            else
            {
                cont_details->cont_id_str = ext_container_id_str;
                cont_details->cont_cbs = cont_cbs;
                cont_details->bound_item_type = UMS_CDS_INVALID_ITEM_TYPE;
                cont_details->client_cont_priv = ext_cont_info->priv;
            }

            if ((container_object != UMS_CDS_NULL_OBJECT_HANDLE) &&
                (cont_cbs->free_object_cb != NULL))
            {
                ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
                if (cont_cbs->free_object_cb(container_object,
                                             (void *)UMS_CDS_EXT_CONTAINER_PRIV)
                        != UMS_CDS_CB_STATUS_OK)
                {
                    UMS_LOG_ERROR(("free_object_cb failed"));
                }
            }
        }
    }
    else
    {
        const struct cdss_container *reg_cont_info;

        /* registered container */
        if (UMS_GenericGetRegContInfo(container_id,
                                      &reg_cont_info,
                                      &cont_details->cont_cbs,
                                      &cont_details->client_cont_priv) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_GenericGetRegContInfo failed for container %u",
                           container_id));
        }
        else
        {
            cont_details->cont_id_str = reg_cont_info->cont_id_str;
            cont_details->bound_item_type = reg_cont_info->bound_item_type;
            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
    }

    return upnp_err;
}

/**********************/
/* Exported Functions */
/**********************/

int32_t UMS_GenericAddObjProps(struct dxml_doc *xdoc,
                               UMS_CDS_OBJECT_HANDLE object,
                               uint32_t pg_id,
                               void *client_cont_priv,
                               const struct bit_array *filter)
{
    SYSTEM_STATUS status;
    bool is_pg_prop;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    uint32_t ums_prop_id;
    uint32_t num_prop_inst = 0u;
    uint32_t prop_inst;
    uint32_t largest_prop_id;
    struct ums_property *prop_priv = NULL;
    UMS_DECLARE_FN();

    largest_prop_id = UMS_BITARRAY_GetLargestValue(filter);

    /* iterate through all possible properties */
    for (ums_prop_id = 0u;
         (ums_prop_id <= largest_prop_id) && (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS);
         ums_prop_id++)
     {
        /* check if the current property has been set in the filter */
        if (UMS_BITARRAY_CheckBit(filter, ums_prop_id) == false)
        {
            /* no, so ignore */
        }
        /* check that the property is relevant for this object i.e. PG */
        else if (UMS_PROP_PgIsPgProp(pg_id, ums_prop_id, &is_pg_prop)
                    != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_PROP_PgIsPgProp failed for pg %u prop id %u",
                            pg_id, ums_prop_id));
        }
        else if (is_pg_prop == true)
        {
            bool is_parent;
            uint32_t first_child_pg_prop = UMS_PROP_UNDEFINED_ID;
            uint32_t last_child_pg_prop = UMS_PROP_UNDEFINED_ID;
            struct UMS_CDS_PropertyCbs *prop_cbs;


            if (UMS_PROP_PgIsParentProp(pg_id, ums_prop_id, &is_parent) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("UMS_PROP_PgIsParentProp failed for (%u,%u)",
                                pg_id, ums_prop_id));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
            else
            {
                /* We process a parent property and its children together so
                 * at the beginning of the loop we should always be dealing with
                 * an independent property so is_parent should always be true.
                 */
                if (is_parent == false)
                {
                    UMS_LOG_ERROR(("Expected parent property but got (%u,%u)",
                                    pg_id, ums_prop_id));

                    upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                }
            }

            if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                status = UMS_PROP_PgGetPropPriv(pg_id, ums_prop_id, (void **)&prop_priv);

                if (status != UMS_STATUS_OK)
                {
                    UMS_LOG_ERROR(("UMS_PROP_PgGetPropPriv failed for (%u,%u)",
                                    pg_id, ums_prop_id));
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                }
                else
                {
                    prop_cbs = &prop_priv->property_cbs;

                    /* Get the number of instances of this property as it may be
                     * multi-valued. */
                    status = prop_cbs->num_prop_inst_cb(prop_priv->client_prop_id,
                                                        object,
                                                        client_cont_priv,
                                                        &num_prop_inst);

                    if (status != UMS_CDS_CB_STATUS_OK)
                    {
                        UMS_LOG_ERROR(("Failed to get num prop inst for (%u,%u)",
                                       pg_id, ums_prop_id));
                        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    }
                }
            }

            if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                UMS_LOG_DBG(("    Number of instances of %s = %u",
                              UMS_PROP_DbgGetPropStr(ums_prop_id), num_prop_inst));

                /* get details of any children (attributes) */
                if (UMS_PROP_PgGetChildProps(pg_id,
                                             ums_prop_id,
                                             &first_child_pg_prop,
                                             &last_child_pg_prop) != UMS_STATUS_OK)
                {
                    UMS_LOG_ERROR(("UMS_PROP_PgGetChildProps failed for (%u,%u)",
                                    pg_id, ums_prop_id));
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                }
            }

            if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                /* if the UMS client does not want to add a property for a particular
                 * instance of an item it can return 0, so check for this. */
                if (num_prop_inst != 0u)
                {
                    for (prop_inst = 0u;
                         (prop_inst < num_prop_inst) &&
                         (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS);
                         prop_inst++)
                    {
                        upnp_err = AddPropertyElement(xdoc,
                                                      pg_id,
                                                      ums_prop_id,
                                                      prop_inst,
                                                      object,
                                                      client_cont_priv,
                                                      filter,
                                                      prop_priv,
                                                      first_child_pg_prop,
                                                      last_child_pg_prop);
                    }

                }
                else
                {
                    /* we need to check that the UMS client is not trying to
                     * skip adding a required property. */
                    if (IsRequiredProperty(pg_id, ums_prop_id, true) == true)
                    {
                        UMS_LOG_ERROR(("Trying to skip adding a required property"));
                        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    }

                    UMS_LOG_DBG(("Skipping %s, num prop inst = 0",
                                  UMS_PROP_DbgGetPropStr(ums_prop_id)));
                }

                /* we will have already handled any child attributes in
                 * AddPropertyElement() so skip them.  If num_prop_inst was 0
                 * then we also want to skip any subsequent child properties. */
                if (last_child_pg_prop != UMS_PROP_UNDEFINED_ID)
                {
                    ums_prop_id = last_child_pg_prop;
                }
            }
        }
        else
        {
            /* Property not relevant for this object so skip */
        }
     }

    return upnp_err;
}

int32_t UMS_GenericBrowseDC(uint32_t container_id,
                            const UMS_String container_id_string,
                            const struct cdss_req *req,
                            struct dxml_doc *xdoc,
                            uint32_t *actual_count,
                            uint32_t *total_matches)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    struct ums_container_cfg cont_details;
    struct UMS_CDS_ExtContainerInfo ext_cont_info;
    UMS_DECLARE_FN();

   UMS_LOG_DBG(("Browse DC for container %u", container_id));

    upnp_err = UMS_GenericGetContainerDetails(container_id,
                                              container_id_string,
                                              &cont_details,
                                              &ext_cont_info);

    if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        /* inform client we are about to start browse */
        if (cont_details.cont_cbs->browse_start_cb != NULL)
        {
            cont_details.cont_cbs->browse_start_cb(cont_details.client_cont_priv);
        }

        upnp_err = GenericBrowseSearch(container_id,
                                       &cont_details,
                                       req,
                                       NULL,
                                       xdoc,
                                       actual_count,
                                       total_matches);

        /* If this is an external container then we need to free the information
         * we got about it from the client */
        if ((container_id == UMS_CDS_INVALID_CONTAINER_ID) &&
            (cont_details.cont_cbs->free_ext_container_info != NULL))
        {
            if (cont_details.cont_cbs->free_ext_container_info(&ext_cont_info)
                                                  != UMS_CDS_CB_STATUS_OK)
            {
                UMS_LOG_ERROR(("free_ext_container_info failed"));
            }
        }

        /* inform client that browse has completed */
        if (cont_details.cont_cbs->browse_end_cb != NULL)
        {
            cont_details.cont_cbs->browse_end_cb(cont_details.client_cont_priv);
        }
    }
    else
    {
        UMS_LOG_ERROR(("UMS_GenericGetContainerDetails failed"));
    }

    return upnp_err;
}

int32_t UMS_GenericBrowseMD(uint32_t container_id,
                            const UMS_String container_id_string,
                            uint32_t item_type,
                            const UMS_String item_id,
                            struct bit_array *filter,
                            struct dxml_doc *xdoc)
{
    struct ums_container_cfg cont_details;
    struct UMS_CDS_ExtContainerInfo ext_cont_info;
    const struct cdss_item *item;
    SYSTEM_STATUS status;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    UMS_CDS_OBJECT_HANDLE obj_handle = UMS_CDS_NULL_OBJECT_HANDLE;
    bool db_available;

    UMS_DECLARE_FN();

    UMS_LOG_DBG(("New Browse MD request for item %s", item_id));

    upnp_err = UMS_GenericGetContainerDetails(container_id,
                                              container_id_string,
                                              &cont_details,
                                              &ext_cont_info);

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        UMS_LOG_ERROR(("UMS_GenericGetContainerDetails failed"));
    }
    else if (UMS_CDSS_DISP_GetItemTypeDetails(item_type, &item) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_CDSS_DISP_GetItemTypeDetails failed for item type %u",
                       item_type));
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;

        /* If this is an external container then we need to free the information
         * we got about it from the client */
        if (container_id == UMS_CDS_INVALID_CONTAINER_ID)
        {
            if (cont_details.cont_cbs->free_ext_container_info(&ext_cont_info)
                                                  != UMS_CDS_CB_STATUS_OK)
            {
                UMS_LOG_ERROR(("free_ext_container_info failed"));
            }
        }
    }
    else
    {
        const struct UMS_CDS_ContainerCbs *cont_cbs = cont_details.cont_cbs;

        /* inform client we are about to start browse */
        if (cont_cbs->browse_start_cb != NULL)
        {
            cont_cbs->browse_start_cb(cont_details.client_cont_priv);
        }

        /* check that the database associated with container is available for us
         * to query */
        status = cont_cbs->is_db_avail_cb(cont_details.client_cont_priv, &db_available);

        if ((status != UMS_CDS_CB_STATUS_OK) || (db_available == false))
        {
            UMS_LOG_WARN(("Db for container %u not available : st 0x%08x avail %d",
                           container_id, status, db_available));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            status = cont_cbs->get_located_object_cb(item_type,
                                                     item_id,
                                                     cont_details.client_cont_priv,
                                                     &obj_handle);
            if (status == UMS_CDS_CB_NO_SUCH_OBJECT)
            {
                UMS_LOG_ERROR(("Failed to get located object"));
                upnp_err = UPNP_SOAP_E_CDS_NO_SUCH_OBJECT;
            }
            else
            {
                if (status != UMS_CDS_CB_STATUS_OK)
                {
                    UMS_LOG_ERROR(("Failed to get located object for item id %s"
                                   "st (0x%08x)", item_id, status));
                    upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                }
            }
        }

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            /* Add any missing parent properties and any required properties */
            upnp_err = UpdateFilterWithMissingProps(item->pg_id, filter);

            if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                /* Perform any project specific filter processing */
                upnp_err = ProjectSpecificFilterUpdate(true,
                                                       item_type,
                                                       filter,
                                                       cont_cbs->update_cds_filter_cb);
            }

            if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                bool bound_prefix = false;

                /* Is the prefix bound to a single container instance? */
                if (cont_details.bound_item_type != UMS_CDS_INVALID_ITEM_TYPE)
                {
                    bound_prefix = true;
                }

                /* add <item> element and its attributes to the response doc */
                upnp_err = AddItemNode(xdoc,
                                       obj_handle,
                                       cont_cbs,
                                       cont_details.client_cont_priv,
                                       bound_prefix,
                                       cont_details.cont_id_str,
                                       item->prefix);

                /* now add item's properties */
                if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    upnp_err = UMS_GenericAddObjProps(xdoc,
                                                      obj_handle,
                                                      item->pg_id,
                                                      cont_details.client_cont_priv,
                                                      filter);
                }

                /* close <item> node */
                if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    if (!SYSTEM_STATUS_IS_OK(UMS_DXML_close_element(xdoc)))
                    {
                        UMS_LOG_ERROR(("Failed to close item node"));
                        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("UMS_GenericAddObjProps failed"));
                }
            }
        }

        if ((obj_handle != UMS_CDS_NULL_OBJECT_HANDLE) &&
            (cont_cbs->free_object_cb != NULL))
        {
            status = cont_cbs->free_object_cb(obj_handle, cont_details.client_cont_priv);

            if (status != UMS_CDS_CB_STATUS_OK)
            {
                UMS_LOG_ERROR(("free_object_cb failed (0x%08x)", status));
            }
        }

        /* If this is an external container then we need to free the information
         * we got about it from the client */
        if ((container_id == UMS_CDS_INVALID_CONTAINER_ID) &&
            (cont_details.cont_cbs->free_ext_container_info != NULL))
        {
            if (cont_details.cont_cbs->free_ext_container_info(&ext_cont_info)
                                                  != UMS_CDS_CB_STATUS_OK)
            {
                UMS_LOG_ERROR(("free_ext_container_info failed"));
            }
        }

        /* inform client that browse has completed */
        if (cont_cbs->browse_end_cb != NULL)
        {
            cont_cbs->browse_end_cb(cont_details.client_cont_priv);
        }
    }

    return upnp_err;
}

int32_t UMS_GenericSearch(uint32_t container_id,
                          const UMS_String container_id_string,
                          const struct cdss_req *req,
                          const UMS_String search_criteria,
                          struct dxml_doc *xdoc,
                          uint32_t *actual_count,
                          uint32_t *total_matches)
{
    int32_t upnp_err;
    struct ums_container_cfg cont_details;
    struct UMS_CDS_ExtContainerInfo ext_cont_info;
    UMS_DECLARE_FN();

    UMS_LOG_DBG(("Search container %u", container_id));

    upnp_err = UMS_GenericGetContainerDetails(container_id,
                                              container_id_string,
                                              &cont_details,
                                              &ext_cont_info);

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        UMS_LOG_ERROR(("UMS_GenericGetContainerDetails failed for container %u",
                       container_id));
    }
    else
    {
        /* inform client we are about to start search */
        if (cont_details.cont_cbs->search_start_cb != NULL)
        {
            cont_details.cont_cbs->search_start_cb(cont_details.client_cont_priv);
        }

        upnp_err = GenericBrowseSearch(container_id,
                                       &cont_details,
                                       req,
                                       search_criteria,
                                       xdoc,
                                       actual_count,
                                       total_matches);

        /* If this is an external container then we need to free the information
         * we got about it from the client */
        if ((container_id == UMS_CDS_INVALID_CONTAINER_ID) &&
            (cont_details.cont_cbs->free_ext_container_info != NULL))
        {
            if (cont_details.cont_cbs->free_ext_container_info(&ext_cont_info)
                                                  != UMS_CDS_CB_STATUS_OK)
            {
                UMS_LOG_ERROR(("free_ext_container_info failed"));
            }
        }

        /* inform client that search has completed */
        if (cont_details.cont_cbs->search_end_cb != NULL)
        {
            cont_details.cont_cbs->search_end_cb(cont_details.client_cont_priv);
        }
    }

    return upnp_err;
}

int32_t UMS_GenericBrowseContMD(uint32_t container_id,
                                const UMS_String container_id_string,
                                struct bit_array *filter,
                                struct dxml_doc *xdoc)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    const struct cdss_container *cont_details;
    const struct UMS_CDS_ContainerCbs *cont_cbs;
    void *client_cont_priv;
    UMS_DECLARE_FN();

    UMS_LOG_DBG(("Browse container MD for %u", container_id));

    /* is this an external container? */
    if (container_id == UMS_CDS_INVALID_CONTAINER_ID)
    {
        UMS_CDS_OBJECT_HANDLE container_object;
        uint32_t container_type;

        upnp_err = GetExtContDetails(container_id_string,
                                     &container_object,
                                     &container_type,
                                     &cont_cbs);

        if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            upnp_err = UpdateFilterWithMissingProps(container_type,
                                                    filter);

            /* Perform any project specific filter processing */
            if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                upnp_err = ProjectSpecificFilterUpdate(
                                false,
                                container_type,
                                filter,
                                cont_cbs->update_cds_filter_cb);

                if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
                    upnp_err = BrowseExtContMD(container_object,
                                               container_type,
                                               (void *)UMS_CDS_EXT_CONTAINER_PRIV,
                                               filter,
                                               xdoc);
                }
            }

            if ((container_object != UMS_CDS_NULL_OBJECT_HANDLE) &&
                (cont_cbs->free_object_cb != NULL))
            {
                ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
                if (cont_cbs->free_object_cb(container_object,
                                             (void *)UMS_CDS_EXT_CONTAINER_PRIV)
                        != UMS_CDS_CB_STATUS_OK)
                {
                    UMS_LOG_ERROR(("free_object_cb failed"));
                }
            }
        }
    }
    else
    {
        if (UMS_GenericGetRegContInfo(container_id,
                                      &cont_details,
                                      &cont_cbs,
                                      &client_cont_priv) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_GenericGetRegContInfo failed for container %u",
                           container_id));
        }
        else
        {
            struct ums_container *cont_priv = cont_details->priv;

            upnp_err = UpdateFilterWithMissingProps(cont_priv->container_type,
                                                    filter);

            /* Perform any project specific filter processing */
            if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                upnp_err = ProjectSpecificFilterUpdate(
                                false,
                                cont_priv->container_type,
                                filter,
                                cont_cbs->update_cds_filter_cb);

                if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    upnp_err = BrowseRegContMD(container_id, filter, xdoc);
                }
            }
        }
    }

    return upnp_err;
}

int32_t UMS_GenericUpdateObj(uint32_t container_id,
                             const UMS_String container_id_str,
                             uint32_t item_type,
                             const UMS_String item_id,
                             uint32_t upd_list_len,
                             const struct cdss_obj_update upd_list[],
                             const uint8_t *secure_key_buffer,
                             uint32_t secure_key_buffer_len)
{
    bool free_ext_info = true;
    int32_t upnp_err;
    UMS_CDS_OBJECT_HANDLE client_obj;
    struct ums_container_cfg cont_details;
    struct UMS_CDS_ExtContainerInfo ext_cont_info;
    const struct cdss_item *item_details;
    UMS_DECLARE_FN();

    UMS_LOG_DBG(("Update Obj for item_type %u id %s", item_type, item_id));

    upnp_err = UMS_GenericGetContainerDetails(container_id,
                                              container_id_str,
                                              &cont_details,
                                              &ext_cont_info);

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        UMS_LOG_ERROR(("UMS_GenericGetContainerDetails failed"));
        free_ext_info = false;
    }
    else if (UMS_CDSS_DISP_GetItemTypeDetails(item_type, &item_details) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_CDSS_DISP_GetItemTypeDetails failed for item type %u",
                        item_type));
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else if (cont_details.cont_cbs->get_list_cb == NULL)
    {
        UMS_LOG_WARN(("Container %u / %s  holds no items", container_id, container_id_str));
        upnp_err = UPNP_SOAP_E_CDS_NO_SUCH_OBJECT;
    }
    else
    {
        const struct UMS_CDS_ContainerCbs *cont_cbs = cont_details.cont_cbs;
        void *client_cont_priv = cont_details.client_cont_priv;

        upnp_err = GetLocatedObject(item_type,
                                    item_id,
                                    cont_cbs,
                                    client_cont_priv,
                                    &client_obj);

        if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_ERROR(("GetLocatedObject failed for item_type %u id %s",
                           item_type, item_id));
        }
        else
        {
            uint32_t i;

            if (cont_cbs->update_obj_start_cb == NULL)
            {
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                UMS_LOG_ERROR(("update_obj_start_cb is NULL"));
            }
            else if (cont_cbs->update_obj_commit_cb == NULL)
            {
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
                UMS_LOG_ERROR(("update_obj_commit_cb is NULL"));
            }
            else
            {
                upnp_err = (int32_t)cont_cbs->update_obj_start_cb(
                                                         client_obj,
                                                         client_cont_priv,
                                                         secure_key_buffer,
                                                         secure_key_buffer_len);

                if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    UMS_LOG_ERROR(("update_obj_start_cb failed for %s with error %d",
                                   item_id, upnp_err));
                }
            }

            if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                bool commit = true;
                int32_t commit_upnp_err;

                for (i = 0u;
                     (i < upd_list_len) && (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS);
                     i++)
                {
                    if (upd_list[i].new_tv.ums_prop_id == UMS_PROP_UNDEFINED_ID)
                    {
                        UMS_LOG_DBG(("Deleting %s for item_type %u id %s",
                                     UMS_PROP_DbgGetPropStr(upd_list[i].curr_tv.ums_prop_id),
                                     item_type, item_id));

                        upnp_err = DeleteProperty(client_obj,
                                                  item_details->pg_id,
                                                  client_cont_priv,
                                                  &upd_list[i].curr_tv,
                                                  item_id);
                    }
                    else if (upd_list[i].curr_tv.ums_prop_id == UMS_PROP_UNDEFINED_ID)
                    {
                        UMS_LOG_DBG(("Adding %s with value %s for item_type %u id %s",
                                     UMS_PROP_DbgGetPropStr(upd_list[i].new_tv.ums_prop_id),
                                     upd_list[i].new_tv.val,
                                     item_type, item_id));

                        upnp_err = AddProperty(client_obj,
                                               item_details->pg_id,
                                               client_cont_priv,
                                               &upd_list[i].new_tv,
                                               item_id);
                    }
                    else
                    {
                        UMS_LOG_DBG(("Updating %s with value %s for item_type %u id %s",
                                     UMS_PROP_DbgGetPropStr(upd_list[i].new_tv.ums_prop_id),
                                     upd_list[i].new_tv.val,
                                     item_type, item_id));

                        upnp_err = UpdateProperty(client_obj,
                                                  item_details->pg_id,
                                                  client_cont_priv,
                                                  &upd_list[i].curr_tv,
                                                  &upd_list[i].new_tv,
                                                  item_id);
                    }
                }

                /* If the update failed then get the client to rollback */
                if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    commit = false;
                }

                commit_upnp_err = (int32_t)cont_cbs->update_obj_commit_cb(client_obj,
                                                                          client_cont_priv,
                                                                          commit);

                if (commit_upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    UMS_LOG_ERROR(("update_obj_commit_cb failed for %s with error %d",
                                   item_id, upnp_err));
                }

                /* If the actual update failed then we want to return that error
                 * code rather than the error for if the rollback failed. */
                if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    upnp_err = commit_upnp_err;
                }
            }

            if (cont_cbs->free_object_cb != NULL)
            {
                if (cont_cbs->free_object_cb(client_obj, client_cont_priv)
                        != UMS_CDS_CB_STATUS_OK)
                {
                    UMS_LOG_ERROR(("Freeing of object failed"));
                }
            }
        }
    }

    /* If this is an external container then we need to free the information
     * we got about it from the client */
    if ((free_ext_info == true) &&
        (container_id == UMS_CDS_INVALID_CONTAINER_ID) &&
        (cont_details.cont_cbs->free_ext_container_info != NULL))
    {
        if (cont_details.cont_cbs->free_ext_container_info(&ext_cont_info)
                                              != UMS_CDS_CB_STATUS_OK)
        {
            UMS_LOG_ERROR(("free_ext_container_info failed"));
        }
    }

    return upnp_err;
}

int32_t UMS_GenericDestroyObj(uint32_t container_id,
                              const UMS_String container_id_string,
                              uint32_t item_type,
                              const UMS_String item_id,
                              const uint8_t *secure_key_buffer,
                              uint32_t secure_key_buffer_len,
                              void *req_hdl)
{
    bool free_ext_info = true;
    int32_t upnp_err;
    struct ums_container_cfg cont_details;
    struct UMS_CDS_ExtContainerInfo ext_cont_info;
    SYSTEM_STATUS status;
    UMS_CDS_OBJECT_HANDLE client_obj;
    UMS_DECLARE_FN();

    UMS_LOG_DBG(("Destroy Obj for item_type %u id %s", item_type, item_id));

    upnp_err = UMS_GenericGetContainerDetails(container_id,
                                              container_id_string,
                                              &cont_details,
                                              &ext_cont_info);

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        UMS_LOG_ERROR(("UMS_GenericGetContainerDetails failed"));
        free_ext_info = false;
    }
    else if (cont_details.cont_cbs->get_list_cb == NULL)
    {
        UMS_LOG_WARN(("Container %u / %s  holds no items", container_id, container_id_string));
        upnp_err = UPNP_SOAP_E_CDS_NO_SUCH_OBJECT;
    }
    else
    {
        const struct UMS_CDS_ContainerCbs *cont_cbs = cont_details.cont_cbs;
        void *client_cont_priv = cont_details.client_cont_priv;

        /* We currently don't support deletion of containers and the Dispatcher
         * will have already checked this. So create locator and then invoke
         * callback to delete object. */
        upnp_err = GetLocatedObject(item_type,
                                    item_id,
                                    cont_cbs,
                                    client_cont_priv,
                                    &client_obj);

        if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_ERROR(("GetLocatedObject failed for item_type %u id %s",
                           item_type, item_id));
        }
        else
        {
            status = cont_cbs->destroy_obj_cb(client_obj,
                                              client_cont_priv,
                                              secure_key_buffer,
                                              secure_key_buffer_len,
                                              req_hdl);

            if (status == UMS_CDS_CB_STATUS_OK)
            {
                UMS_LOG_DBG(("Destroy Obj for item_type %u id %s succeeded",
                             item_type, item_id));
            }
            else
            {
                UMS_LOG_ERROR(("Destroy obj for item_type %u id %s failed",
                               item_type, item_id));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }

            if (cont_cbs->free_object_cb != NULL)
            {
                if (cont_cbs->free_object_cb(client_obj, client_cont_priv)
                        != UMS_CDS_CB_STATUS_OK)
                {
                    UMS_LOG_ERROR(("Freeing of object failed"));
                }
            }
        }
    }

    /* If this is an external container then we need to free the information
     * we got about it from the client */
    if ((free_ext_info == true) &&
        (container_id == UMS_CDS_INVALID_CONTAINER_ID) &&
        (cont_details.cont_cbs->free_ext_container_info != NULL))
    {
        if (cont_details.cont_cbs->free_ext_container_info(&ext_cont_info)
                                              != UMS_CDS_CB_STATUS_OK)
        {
            UMS_LOG_ERROR(("free_ext_container_info failed"));
        }
    }

    return upnp_err;
}

SYSTEM_STATUS UMS_GenericGetRegContInfo(uint32_t container_id,
                                     const struct cdss_container **cont_details,
                                     const struct UMS_CDS_ContainerCbs **cont_cbs,
                                     void **client_cont_priv)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    UMS_DECLARE_FN();

    if (UMS_CDSS_DISP_GetContDetails(container_id,
                                     cont_details) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_CDSS_DISP_GetContDetails failed for container %u",
                       container_id));
    }
    else
    {
        const struct ums_type_cbs *priv_cbs;
        const struct ums_container *cont_priv = (*cont_details)->priv;

        *client_cont_priv = cont_priv->client_priv;

        ret_status = UMS_PROP_PgGetPriv(cont_priv->container_type,
                                        (void **)&priv_cbs);

        if (ret_status != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_PROP_PgGetPriv failed for container %u pg_id %u",
                           container_id, cont_priv->container_type));
        }
        else if (priv_cbs->is_item_cb == true)
        {
            UMS_LOG_ERROR(("%u is not a container PG", cont_priv->container_type));
            ret_status = UMS_STATUS_FAILED;
        }
        else
        {
            *cont_cbs = &priv_cbs->u.cont_cbs;
        }
    }

    return ret_status;
}

int32_t UMS_GenericCreateCDSObjId(UMS_CDS_OBJECT_HANDLE object,
                                  bool bound_prefix,
                                  const UMS_String parent_cont_id,
                                  const UMS_String cds_id_item_prefix,
                                  UMS_CDS_GetItemLocator get_item_locator_cb,
                                  void *client_cont_priv,
                                  UMS_String *cds_obj_id)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    int num_prefix_chars = 0;
    size_t cds_obj_id_buff_size;
    UMS_String cds_id = NULL;
    UMS_DECLARE_FN();

    if (bound_prefix == true)
    {
        cds_obj_id_buff_size = UMS_BOUND_CDS_OBJ_ID_MAX_BUFSIZE;

        cds_id = UMS_SV_alloc(cds_obj_id_buff_size);

        if (cds_id != NULL)
        {
            /* plus 1 for ':' */
            num_prefix_chars = snprintf((char *)cds_id,
                                        UMS_CDS_MAX_PREFIX_BUFSIZE + 1u,
                                        "%s:",
                                        (char *)cds_id_item_prefix);
        }
    }
    else
    {
        /* size of <container id>@<prefix>: (excluding NULL terminator */
        size_t prefix_len = ustrlen(parent_cont_id) + 1u + UMS_CDS_MAX_PREFIX_LEN + 1u;

        cds_obj_id_buff_size =  prefix_len + (size_t)UMS_PRJ_MAX_LOC_ID_LEN + 1u;

        cds_id = UMS_SV_alloc(cds_obj_id_buff_size);

        if (cds_id != NULL)
        {
            /* plus 1 for NULL terminator */
            num_prefix_chars = snprintf((char *)cds_id,
                                        prefix_len + 1u,
                                        "%s@%s:",
                                        parent_cont_id,
                                        (char *)cds_id_item_prefix);
        }
    }

    if (cds_id == NULL)
    {
        UMS_LOG_ERROR(("UMS_SV_alloc failed"));
        upnp_err = UPNP_SOAP_E_OUT_OF_MEMORY;
    }
    else if (num_prefix_chars <= 0)
    {
        UMS_LOG_ERROR(("Failed to generate CDS id"));
        upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    }
    else
    {
        uint8_t *locator_buff = cds_id + num_prefix_chars;
        uint32_t remaining_chars = cds_obj_id_buff_size - (uint32_t)num_prefix_chars;

        if (get_item_locator_cb(object,
                                client_cont_priv,
                                remaining_chars,
                                locator_buff) == UMS_CDS_CB_STATUS_OK)
        {
            *cds_obj_id = cds_id;
        }
        else
        {
            UMS_LOG_ERROR(("Failed to get locator for object %x", object));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
    }

    if ((upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS) && (cds_id != NULL))
    {
        (void)UMS_SV_free(cds_id);
    }

    return upnp_err;
}

int32_t UMS_GenericGetExtContUpdateId(const UMS_String container_id_str,
                                      uint32_t *update_id)
{
    int32_t upnp_err = UPNP_SOAP_E_CDS_NO_SUCH_OBJECT;
    uint32_t pg_id;
    const struct ums_type_cbs *priv_cbs;
    UMS_DECLARE_FN();


    /* we don't know the type (and hence property group id) for the external
     * container so therefore we must iterate through all of the container
     * property groups, invoking the get_ext_cont_update_id_cb callback (if it is
     * defined) until we get success i.e the external container is valid */
    for (pg_id = 0u;
         (pg_id < UMS_PROP_GetNumPgIds()) && (upnp_err == UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);
         pg_id++)
    {
        if (UMS_PROP_PgGetPriv(pg_id, (void **)&priv_cbs) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_PROP_PgGetPriv failed for pg_id %u", pg_id));
        }
        else if (priv_cbs == NULL)
        {
            /* SRS creates a single PG with no private data so ignore */
        }
        else if (priv_cbs->is_item_cb == true)
        {
            /* not a container type so ignore */
        }
        else
        {
            uint32_t ext_cont_update_id;
            const struct UMS_CDS_ContainerCbs *cbs = &priv_cbs->u.cont_cbs;

            if (cbs->get_ext_cont_update_id_cb == NULL)
            {
                /* external containers not supported for this container type */
            }
            else if (cbs->get_ext_cont_update_id_cb(container_id_str,
                                                    &ext_cont_update_id)
                                                    != UMS_CDS_CB_STATUS_OK)
            {
                /* this external container is not of this container type */
            }
            else
            {
                *update_id = ext_cont_update_id;
                upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
            }
        }
    }

    if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        UMS_LOG_ERROR(("Failed to get update id for %s", container_id_str));
    }

    return upnp_err;
}

void UMS_GenericGetExtContsUpdIdStr(char **update_string, size_t *str_len)
{
    uint32_t pg_id;
    const struct ums_type_cbs *priv_cbs;
    char *update_str = NULL;
    uint32_t offset = 0u;
    size_t update_str_buflen = 0u;
    UMS_DECLARE_FN();

    /* We need to iterate through all of the container types getting a list of
     * updated containers for each type. */
    for (pg_id = 0u; pg_id < UMS_PROP_GetNumPgIds(); pg_id++)
    {
        if (UMS_PROP_PgGetPriv(pg_id, (void **)&priv_cbs) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_PROP_PgGetPriv failed for pg_id %u", pg_id));
        }
        else if (priv_cbs == NULL)
        {
            /* SRS creates a single PG with no private data so ignore */
        }
        else if (priv_cbs->is_item_cb == true)
        {
            /* not a container type so ignore */
        }
        else
        {
            uint32_t number_of_updates;
            const struct UMS_CDS_ExtContainerUpdate *updates;
            const struct UMS_CDS_ContainerCbs *cbs = &priv_cbs->u.cont_cbs;

            if (cbs->get_updated_ext_conts_cb == NULL)
            {
                /* external containers not supported for this container type
                 * so ignore */
            }
            else if (cbs->get_updated_ext_conts_cb(&updates,
                                                   &number_of_updates)
                                                   != UMS_CDS_CB_STATUS_OK)
            {
                UMS_LOG_ERROR(("get_updated_ext_conts_cb failed for type %u",
                               pg_id));
            }
            else if (number_of_updates == 0u)
            {
                /* no updates for this container type */
            }
            else
            {
                bool failure = false;
                uint32_t idx;

                for (idx = 0u;
                     (idx < number_of_updates) && (failure == false);
                     idx++)
                {
                    if (updates[idx].container_id_str == NULL)
                    {
                        UMS_LOG_ERROR(("NULL container id str: type %u, idx %u",
                                       pg_id, idx));
                    }
                    else
                    {
                        char *new_update_str;

                        /* calculate buffer size needed for container id string
                           and update id plus 2 for two commas or 1 comma and
                           NULL terminator at the end of the list */
                        update_str_buflen += (ustrlen(updates[idx].container_id_str) +
                                              (size_t)STR_FORMATTED_UINT_STORAGE + 2u);

                        new_update_str = UMS_SV_realloc(update_str,
                                                        update_str_buflen);

                        if (new_update_str != NULL)
                        {
                            int n_printed;

                            update_str = new_update_str;

                            if (offset > 0u)
                            {
                                (void)STRCAT(&update_str[offset], ",");
                                offset += 1u;
                            }

                            n_printed = snprintf(&update_str[offset],
                                                 (size_t)(update_str_buflen - offset),
                                                 "%s,%u",
                                                 updates[idx].container_id_str,
                                                 updates[idx].container_update_id);
                            if (n_printed > 0)
                            {
                                offset += (uint32_t)n_printed;
                            }
                            else
                            {
                                UMS_LOG_ERROR(("unexpected error from snprintf (%d)",
                                        n_printed));
                                (void)UMS_SV_free(update_str);
                                update_str = NULL;
                                offset = 0u;
                                failure = true;
                            }
                        }
                        else
                        {
                            UMS_LOG_ERROR(("UMS_SV_realloc failed"));
                            if (update_str != NULL)
                            {
                                (void)UMS_SV_free(update_str);
                                update_str = NULL;
                            }
                            offset = 0u;
                            failure = true;
                        }
                    }
                }

                if (cbs->free_updated_ext_conts_cb != NULL)
                {
                    if (cbs->free_updated_ext_conts_cb(updates) != UMS_CDS_CB_STATUS_OK)
                    {
                        UMS_LOG_ERROR(("free_updated_ext_conts_cb failed"));
                    }
                }
            }
        }
    }

    *update_string = update_str;
    *str_len = offset;
}

#ifdef UMS_PRJ_USE_TRANSFORMS
int32_t UMSGenericTFMGetObjectInfo(uint32_t container_id,
                                   const UMS_String container_id_string,
                                   uint32_t item_type,
                                   const UMS_String item_id,
                                   void **cont_priv,
                                   struct UMS_CDS_ContainerCbs **container_cbs,
                                   UMS_CDS_OBJECT_HANDLE *object)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    struct ums_container_cfg cont_details;
    struct UMS_CDS_ExtContainerInfo ext_cont_info;
    SYSTEM_STATUS status;

    UMS_DECLARE_FN();

    if((upnp_err = UMS_GenericGetContainerDetails(container_id,
                                          container_id_string,
                                          &cont_details,
                                          &ext_cont_info))!= SSM_UPNP_SOAP_E_ACTION_SUCCESS)
    {
        UMS_LOG_ERROR(("Failed to get the container details "));
    }
    else
    {
        const struct UMS_CDS_ContainerCbs *cont_cbs = cont_details.cont_cbs;

        status = cont_cbs->get_located_object_cb(item_type,
                                                 item_id,
                                                 cont_details.client_cont_priv,
                                                 object);
        if (status == UMS_CDS_CB_NO_SUCH_OBJECT)
        {
            UMS_LOG_ERROR(("Item %s does not exist", item_id));
            upnp_err = UPNP_SOAP_E_CDS_NO_SUCH_OBJECT;
        }
        else if (status != UMS_CDS_CB_STATUS_OK)
        {
            UMS_LOG_ERROR(("Get located obj for item %s failed", item_id));
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        else
        {
            *cont_priv = cont_details.client_cont_priv;
            /* Take a copy of cont cbs which shall be used while freeing the object handle */
            *container_cbs = (struct UMS_CDS_ContainerCbs *)cont_details.cont_cbs;
        }

        /* If this is an external container then we need to free the information
         * we got about it from the client */
        if ((container_id == UMS_CDS_INVALID_CONTAINER_ID) &&
            (cont_cbs->free_ext_container_info != NULL))
        {
            if (cont_cbs->free_ext_container_info(&ext_cont_info)
                                                  != UMS_CDS_CB_STATUS_OK)
            {
                UMS_LOG_ERROR(("free_ext_container_info failed"));
            }
        }
    }

    return upnp_err;
}

int32_t UMSGenericTFMFreeObjectInfo(UMS_CDS_OBJECT_HANDLE object,
                                    const struct UMS_CDS_ContainerCbs *cont_cbs,
                                    void *cont_priv)
{
    SYSTEM_STATUS status;
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

    UMS_DECLARE_FN();

    if((object != UMS_CDS_NULL_OBJECT_HANDLE) &&
        (cont_cbs != NULL))
    {
        if(cont_cbs->free_object_cb != NULL)
        {
            status = cont_cbs->free_object_cb(object,
                                              cont_priv);
            if (status != UMS_CDS_CB_STATUS_OK)
            {
                UMS_LOG_ERROR(("free_object_cb failed (0x%08x)", status));
                upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
        }
    }
    return upnp_err;
}
#endif /* UMS_PRJ_USE_TRANSFORMS */

