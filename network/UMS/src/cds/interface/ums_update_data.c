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
 * File :        ums_update_data.c
 */

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "system_common.h"
#include "memman_api.h"
#include "systemutil_xml.h"
#include "systemutil_dlist.h"
#include "systemutil_ctx.h"

#include "ssm_upnp.h"

#include "ums_common.h"

#include "ums_context.h"
#include "ums_ixml.h"
#include "ums_dxml.h"
#include "ums_dxml_help.h"
#include "ums_bit_array.h"
#include "ums_prop_conv.h"
#include "ums_cfg.h"
#include "ums_cfg_mem.h"
#include "ustring.h"

#include "ums_mem.h"
#ifdef UMS_MEMWATCH
#include "memwatch.h"
#include "memwatch_memman_fake.h"
#endif

#include "cds.h"
#include "cds_dispatcher.h"
#include "cds_dxml.h"
#include "ums_generic_actions.h"
#include "ums_cds_srs.h"
#include "ums_update_data.h"

/***************/
/* Local types */
/***************/

/* defines type of update */
enum obj_update_type
{
    INSERT_OBJS,
    DELETE_OBJS,
    UPDATE_OBJS
};

/* update private data */
struct obj_update
{
    enum obj_update_type type;
    UMS_CDS_LIST_HANDLE list;
    struct UMS_CDS_ExtContUpdate ext_cont_upd;
};

/* update data doc instance */
struct ud_doc_entry
{
    uint32_t num_items;
    UMS_String container_id_str;
    uint32_t cont_update_id;
    UMS_String x_nds_ud;
    uint32_t doc_size;
};

struct update_data_req
{
    const UMS_String container_id_str;
    uint32_t cont_update_id;
    uint32_t starting_index;
    uint32_t requested_count;
    uint8_t cds_version;
};

/*******************/
/* Local Constants */
/*******************/

/* state variable name to be registered with the CDSS dispatcher */
static const char *x_nds_ud_available = "X_NDS_UpdateDataAvailable";

/*******************/
/* Local Variables */
/*******************/

/** update data documents memory pool */
static MEMMAN_API_MemoryPoolHandle *f_mem_pool;

/** current total size of ud doc memory used */
static uint32_t f_total_ud_doc_size = 0u;

/** Used by DLIST to allocate/deallocate system memory for nodes etc. */
static SYSTEMUTIL_CTX_Context f_ums_ud_ctxt;

/** List of ud_doc_entries */
static SYSTEMUTIL_DLIST_List_t f_ud_doc_list;

/* X_NDS_UpdateDataAvailable initialisation flag */
static bool f_st_var_initialised = false;

/*******************/
/* Local functions */
/*******************/

/** Allocate memory for SYSTEMUTIL.
 *
 * @param[in] size - requested block size
 *
 */
static void *udCtxAlloc(uint32_t size)
{
#ifndef UMS_MEMWATCH
    return MEMMAN_API_AllocStaticP(f_mem_pool, size);
#else
    return fakeMEMMAN_API_AllocStaticP(f_mem_pool,
                                       size,
                                       __FILE__,
                                       __LINE__);
#endif
}

/** Free memory for SYSTEMUTIL.
 *
 * @param[in] ptr pointer to the block to deallocate
 *
 */
static SYSTEM_STATUS udCtxFree(void *ptr)
{
#ifndef UMS_MEMWATCH
    return MEMMAN_API_FreeStaticP(f_mem_pool, ptr);
#else
    return fakeMEMMAN_API_FreeStaticP(f_mem_pool,
                                      ptr,
                                      __FILE__,
                                      __LINE__);
#endif
}

/** Allocate memory for SYSTEMUTIL.
 *
 * @param[in] ptr - pointer to the block to reallocate
 * @param[in] size - requested block size
 *
 */
static void *udCtxRealloc(void *ptr, uint32_t size)
{
#ifndef UMS_MEMWATCH
    return MEMMAN_API_ReallocStaticP(f_mem_pool, ptr, size);
#else
    return fakeMEMMAN_API_ReallocStaticP (f_mem_pool,
                                          ptr,
                                          size,
                                          __FILE__,
                                          __LINE__);
#endif
}


/** Adds required nodes to the Update Data response.
 *
 * @param[in] update_data - Update Data node.
 * @param[in] entry - contains required node values.
 *
 * @return upnp error code
 */
static int32_t formatUpdateDataResponse(SYSTEMUTIL_XML_Node_t update_data,
                                        const struct ud_doc_entry *entry)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    SYSTEM_STATUS sys_status;

    UMS_DECLARE_FN();

    sys_status = UMS_IXML_AppendChildElementAndTextNode(update_data,
                                                        U("Result"),
                                                        entry->x_nds_ud,
                                                        NULL);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        UMS_LOG_ERROR(("Failed to create <Result> element."));
    }
    else
    {
        sys_status = UMS_IXML_AppendChildElementAndTextNodeUInt(update_data,
                                                                U("NumberReturned"),
                                                                entry->num_items,
                                                                NULL);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            UMS_LOG_ERROR(("Failed to create <NumberReturned> element."));
        }
    }

    if (SYSTEM_STATUS_IS_OK(sys_status))
    {
        sys_status = UMS_IXML_AppendChildElementAndTextNodeUInt(update_data,
                                                                U("TotalMatches"),
                                                                entry->num_items,
                                                                NULL);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            UMS_LOG_ERROR(("Failed to create <TotalMatches> element."));
        }
    }

    if (SYSTEM_STATUS_IS_OK(sys_status))
    {
        sys_status = UMS_IXML_AppendChildElementAndTextNodeUInt(update_data,
                                                                U("UpdateID"),
                                                                entry->cont_update_id,
                                                                NULL);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            UMS_LOG_ERROR(("Failed to create <UpdateID> element."));
        }
    }

    if (SYSTEM_STATUS_IS_OK(sys_status))
    {
        upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    }

    return upnp_err;
}

/** Searches the DLIST for a matching entry to populate the response for the
 *  Update Data request.
 *
 * @param[in] action_response - Update Data response xml
 * @param[out] req - parsed parameters.
 *
 * @return upnp error code
 */
static int32_t getUpdateData(SYSTEMUTIL_XML_Node_t action_response,
                             const struct update_data_req *req)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    SYSTEMUTIL_XML_Element_t update_data;
    SYSTEMUTIL_DLIST_ListNode_t list_node;
    struct ud_doc_entry *entry;

    UMS_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(UMS_IXML_AppendNewChildElementNS(action_response,
                                       U("u:X_NDS_GetUpdateDataResponse"),
                                       U("xmlns:u"),
                                       UMS_CDSS_GetCDSNSURI(req->cds_version),
                                       &update_data)))
    {
        UMS_LOG_ERROR(("Failed to create <X_NDS_GetUpdateData> element."));
    }
    else
    {
        /* search dlist for matching entry */
        list_node = SYSTEMUTIL_DLIST_First(f_ud_doc_list);
        while (list_node != NULL)
        {
            entry = SYSTEMUTIL_DLIST_NodeGet(list_node);
            if (entry != NULL)
            {
                if ((entry->x_nds_ud != NULL) &&
                    (entry->cont_update_id == req->cont_update_id))
                {
                    if (ustrcmp(entry->container_id_str, req->container_id_str) == 0)
                    {
                        upnp_err = formatUpdateDataResponse(
                                               (SYSTEMUTIL_XML_Node_t)update_data,
                                               entry);
                        break;
                    }
                }

            }

            list_node = SYSTEMUTIL_DLIST_Next(f_ud_doc_list, list_node);
        }

        if (upnp_err != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_ERROR(("freeing incomplete update data response."));

            (void)SYSTEMUTIL_XML_Node_removeChild(action_response,
                                        (SYSTEMUTIL_XML_Node_t)update_data,
                                        (SYSTEMUTIL_XML_Node_t *)&update_data);
            SYSTEMUTIL_XML_Node_free((SYSTEMUTIL_XML_Node_t)update_data);
        }
    }

    return upnp_err;
}

/**
 * Parse the Updata Data request parameters.
 *
 * @param[in] action_req - Update Data request xml
 * @param[out] req - parsed parameters.
 *
 * @return upnp error code
 */
static int32_t parseUpdateDataRequest(const SYSTEMUTIL_XML_Node_t action_req,
                                      struct update_data_req *req)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ARGS;
    const UMS_String str;

    UMS_DECLARE_FN();

    str = UMS_IXML_NodeGetChildElementValue(action_req, U("ContainerID"));
    if (str != NULL)
    {
        req->container_id_str = str;

        str = UMS_IXML_NodeGetChildElementValue(action_req, U("ReqUpdateID"));
    }

    if (str != NULL)
    {
        UMS_String end;

        req->cont_update_id = ustrtoul(str, &end, 10);
        if (*end == 0u)
        {
            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
        else
        {
            UMS_LOG_WARN(("Cannot parse ReqUpdateID %s", str));
        }
    }

    return upnp_err;
}

/** Removes the oldest entry from the list of update data documents.
 *
 * @retval #UMS_STATUS_OK
 * @retval #UMS_STATUS_FAILED
 */
static SYSTEM_STATUS removeOldestEntry(void)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    SYSTEM_STATUS sys_status;
    SYSTEMUTIL_DLIST_ListNode_t list_node;
    struct ud_doc_entry *entry;

    UMS_DECLARE_FN();

    list_node = SYSTEMUTIL_DLIST_First(f_ud_doc_list);
    if (list_node == NULL)
    {
        UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_First returned NULL list_node"));
    }
    else
    {
        entry = SYSTEMUTIL_DLIST_NodeGet(list_node);
        if (entry == NULL)
        {
            UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet returned NULL entry"));
        }
        else
        {
            if (entry->x_nds_ud == NULL)
            {
                UMS_LOG_ERROR(("Dlist Update Data doc is NULL"));
            }
            else
            {
                /* update the total ud doc size */
                if (f_total_ud_doc_size >= entry->doc_size)
                {
                    f_total_ud_doc_size -= entry->doc_size;
                }

                /* free the update data UMS_String buffer */
                (void)udCtxFree(entry->x_nds_ud);
                entry->x_nds_ud = NULL;
            }

            (void)UMS_SV_free(entry->container_id_str);
            (void)UMS_SV_free(entry);

            status = UMS_STATUS_OK;
        }

        sys_status = SYSTEMUTIL_DLIST_Remove(f_ud_doc_list, list_node);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            UMS_LOG_ERROR(("Failed to remove ud node (0x%x)", sys_status));
            status = UMS_STATUS_FAILED;
        }

        /* no need to check for successful node destruction */
        (void)SYSTEMUTIL_DLIST_NodeDestroy(list_node);
    }

    return status;
}

/** Makes an attempt to avoid out of memory errors by removing older entries
 *  from the list until we have at least MAX_UD_DOC_SIZE memory available
 *  to store the document.
 *
 */
static void checkMemoryThreshold(void)
{
    SYSTEM_STATUS status;
    SYSTEM_STATUS sys_status;
    const struct UMS_Configuration *cfg = UMS_GetConfiguration();
    uint32_t pool_mem_size;
    bool is_empty = false;
    bool finished = false;

    const uint32_t max_ixml_realloc_size =
            (2u * cfg->cds_options.max_ud_doc_update_size);

    UMS_DECLARE_FN();

    pool_mem_size = cfg->ud_mem.pool_size;
    while (finished == false)
    {
        if (pool_mem_size >= (f_total_ud_doc_size + max_ixml_realloc_size))
        {
            finished = true;
        }
        else
        {
            /* free up some memory */
            status = removeOldestEntry(); /* decrements f_total_ud_doc_size */
            if (status != UMS_STATUS_OK)
            {
                finished = true;
            }
            else
            {
                sys_status = SYSTEMUTIL_DLIST_IsEmpty(f_ud_doc_list,
                                                      &is_empty);
                if (!SYSTEM_STATUS_IS_OK(sys_status))
                {
                    UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_IsEmpty (0x%x)",
                                   sys_status));
                    finished = true;
                }
                else
                {
                    finished = is_empty;
                }
            }
        }
    }
}

/** Adds the new entry to the list of update data documents.
 *
 * @param[in] ud - formatted update data document
 * @param[in] ud_len - formatted update data document string length
 * @param[in] num_items - number of items in the document
 * @param[in] container_id - container ID
 * @param[in] cont_update_id - container Update ID
 *
 * @retval #UMS_STATUS_OK - Successfully added new entry.
 * @retval #UMS_STATUS_FAILED - Failed to add new entry.
 */
static SYSTEM_STATUS addNewEntry(uint8_t *ud,
                                 size_t ud_len,
                                 uint32_t num_items,
                                 const UMS_String container_id_str,
                                 uint32_t cont_update_id)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    SYSTEM_STATUS sys_status;
    SYSTEMUTIL_DLIST_ListNode_t list_node;
    struct ud_doc_entry *entry = NULL;
    bool is_full;
    const struct UMS_Configuration *cfg = UMS_GetConfiguration();

    UMS_DECLARE_FN();

    /* attempt to store the doc info regardless of threshold */
    entry = UMS_SV_alloc(sizeof(*entry));
    if (entry == NULL)
    {
        UMS_LOG_ERROR(("UMS_SV_alloc failed."));
    }
    else
    {
        entry->container_id_str = UMS_SV_alloc(ustrlen(container_id_str) +  1u);
        if (entry->container_id_str == NULL)
        {
            UMS_LOG_ERROR(("UMS_SV_alloc failed"));
        }
        else
        {
            /* fill in the entry details and add the entry to the list */
            (void)strcpy((char *)entry->container_id_str, (char *)container_id_str);
            entry->x_nds_ud = ud;
            entry->num_items = num_items;
            entry->cont_update_id = cont_update_id;
            entry->doc_size = ud_len;

            if (entry->doc_size > cfg->cds_options.max_ud_doc_update_size)
            {
                UMS_LOG_WARN(("ud doc size %u is too large", entry->doc_size));
            }
            else
            {
                sys_status = SYSTEMUTIL_DLIST_IsFull(f_ud_doc_list, &is_full);
                if (!SYSTEM_STATUS_IS_OK(sys_status))
                {
                    UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_IsFull (0x%x)",
                                   sys_status));
                }
                else
                {
                    if (is_full == true)
                    {
                        (void)removeOldestEntry();
                    }

                    sys_status = SYSTEMUTIL_DLIST_NodeCreate(&list_node,
                                                             f_ums_ud_ctxt,
                                                             entry);
                    if (!SYSTEM_STATUS_IS_OK(sys_status))
                    {
                        UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate (0x%x)",
                                       sys_status));
                    }
                    else
                    {
                        sys_status = SYSTEMUTIL_DLIST_Append(f_ud_doc_list,
                                                             list_node);
                        if (!SYSTEM_STATUS_IS_OK(sys_status))
                        {
                            UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_Append (0x%x)",
                                           sys_status));
                            (void)SYSTEMUTIL_DLIST_NodeDestroy(list_node);
                        }
                        else
                        {
                            /* update the total ud doc size */
                            f_total_ud_doc_size += entry->doc_size;
                            status = UMS_STATUS_OK;
                        }
                    }
                }
            }

            if (status != UMS_STATUS_OK)
            {
                (void)UMS_SV_free(entry->container_id_str);
            }
        }
    }

    if (!SYSTEM_STATUS_IS_OK(status) && (entry != NULL))
    {
        (void)UMS_SV_free(entry);
    }

    return status;
}

/**
 * Adds the object's updated properties.
 *
 * @param[in] xdoc - update document
 * @param[in] obj - object with updated properties.
 * @param[in] cont_cbs - container callbacks.
 * @param[in] client_cont_priv - client's container private data.
 * @param[in] pg_id - PG id for this container.
 *
 * @retval #UMS_STATUS_OK
 * @retval #UMS_STATUS_FAILED
 */
static SYSTEM_STATUS addUpdateProperties(struct dxml_doc *xdoc,
                                         UMS_CDS_OBJECT_HANDLE obj,
                                         const struct UMS_CDS_ContainerCbs *cont_cbs,
                                         void *client_cont_priv,
                                         uint32_t pg_id)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    uint32_t num_props;
    struct bit_array *filter;

    UMS_DECLARE_FN();

    status = cont_cbs->get_num_obj_props_cb(obj, client_cont_priv, &num_props);

    if ((status == UMS_CDS_CB_STATUS_OK) && (num_props > 0u))
    {
        UMS_LOG_DBG(("Obj update %x has %u properties", obj, num_props));

        filter = UMS_BITARRAY_Alloc(UMS_PROP_GetMaxUmsPropId());
        if (filter == NULL)
        {
            UMS_LOG_ERROR(("UMS_BITARRAY_Alloc failed"));
            status = UMS_STATUS_FAILED;
        }
        else
        {
            uint32_t prop_idx;
            uint32_t ums_prop_id;

            for (prop_idx = 0u; prop_idx < num_props; prop_idx++)
            {
                status = cont_cbs->get_obj_prop_cb(obj,
                                                   prop_idx,
                                                   client_cont_priv,
                                                   &ums_prop_id);

                if ((status == UMS_CDS_CB_STATUS_OK) && (ums_prop_id != UMS_PROP_UNDEFINED_ID))
                {
                    UMS_LOG_DBG(("Property %u has UMS prop id %u", prop_idx, ums_prop_id));

                    UMS_BITARRAY_SetBit(filter, ums_prop_id);
                }
                else
                {
                    /* ignore any problems for now */
                    UMS_LOG_WARN(("get_obj_prop_cb failed, st=0x%08x, ums_prop_id=%u",
                                   status, ums_prop_id));
                }
            }

            if (UMS_GenericAddObjProps(xdoc,
                                       obj,
                                       pg_id,
                                       client_cont_priv,
                                       filter) != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                UMS_LOG_ERROR(("UMS_GenericAddObjProps failed"));
                status = UMS_STATUS_FAILED;
            }

            UMS_BITARRAY_Free(filter);
        }
    }

    return status;
}

/** Adds the appropriate element node along with the required attributes.
 *
 * @param[in] type - object update type
 * @param[in] xdoc - response document
 * @param[in] id - CDS Object ID attribute
 * @param[in] parent_id - parent container id
 * @param[in] update_id - Update ID attribute
 *
 * @retval #UMS_STATUS_OK
 * @retval #UMS_STATUS_FAILED
 */
static SYSTEM_STATUS addObjNode(enum obj_update_type type,
                                struct dxml_doc *xdoc,
                                const UMS_String id,
                                const UMS_String parent_id,
                                uint32_t update_id)
{
    SYSTEM_STATUS status;

    UMS_DECLARE_FN();

    if (type == INSERT_OBJS)
    {
        status = UMS_DXML_open_element(xdoc, U("vx:objAdd"));
        UMS_LOG_DBG(("vx:objAdd objID=%s updateID=%u objParentID=%s",
                      id, update_id, parent_id));
    }
    else if (type == DELETE_OBJS)
    {
        status = UMS_DXML_open_element(xdoc, U("vx:objDelete"));
        UMS_LOG_DBG(("vx:objDelete objID=%s updateID=%u objParentID=%s",
                      id, update_id, parent_id));
    }
    else
    {
        status = UMS_DXML_open_element(xdoc, U("vx:objUpdate"));
        UMS_LOG_DBG(("vx:objUpdate objID=%s updateID=%u objParentID=%s",
                      id, update_id, parent_id));
    }

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        UMS_LOG_ERROR(("Failed to add vx node (0x%08x)", status));
    }
    else
    {
        /* add objID attribute */
        status = UMS_DXML_add_attribute(xdoc, U("objID"), id);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add objID (0x%08x).", status));
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* add updateID attribute */
        status = UMS_DXMLH_addAttributeUint(xdoc, U("updateID"), update_id);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add updateID (0x%08x).", status));
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* add objParentID attribute */
        status = UMS_DXML_add_attribute(xdoc, U("objParentID"), parent_id);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add objParentID (0x%08x).", status));
        }
    }

    return status;
}

/** Gets information about a registered or external container.
 *
 * @param[in] container_id - registered container id or UMS_CDS_INVALID_CONTAINER_ID
 *                           for an external container.
 * @param[in] ext_cont_upd - if container_id is UMS_CDS_INVALID_CONTAINER_ID
 *                           contains details of external container.
 * @param[out] cont_details - container details.
 *
 * @retval #UMS_STATUS_OK
 * @retval #UMS_STATUS_FAILED
 */
static SYSTEM_STATUS getContainerDetails(uint32_t container_id,
                            const struct UMS_CDS_ExtContUpdate *ext_cont_upd,
                            struct ums_container_cfg *cont_details)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    UMS_DECLARE_FN();

    /* is this an external container ? */
    if (container_id != UMS_CDS_INVALID_CONTAINER_ID)
    {
        if (UMS_GenericGetContainerDetails(container_id,
                                           NULL,
                                           cont_details,
                                           NULL) == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            ret_status = UMS_STATUS_OK;
        }
        else
        {
            UMS_LOG_ERROR(("UMS_GenericGetContainerDetails failed for cont %u",
                           container_id));
        }
    }
    else
    {
        const struct ums_type_cbs *priv_cbs;

        if (UMS_PROP_PgGetPriv(ext_cont_upd->container_type, (void **)&priv_cbs) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_PROP_PgGetPriv failed for pg_id %u", ext_cont_upd->container_type));
        }
        else if (priv_cbs == NULL)
        {
            UMS_LOG_ERROR(("priv_cbs is NULL for type %u", ext_cont_upd->container_type));
        }
        else if (priv_cbs->is_item_cb == true)
        {
            UMS_LOG_ERROR(("%u is not a container type", ext_cont_upd->container_type));
        }
        else
        {
            cont_details->cont_cbs = &priv_cbs->u.cont_cbs;
            cont_details->client_cont_priv = ext_cont_upd->priv;
            cont_details->cont_id_str = ext_cont_upd->ext_cont_id_str;
            cont_details->bound_item_type = UMS_CDS_INVALID_ITEM_TYPE;
            ret_status = UMS_STATUS_OK;
        }
    }

    return ret_status;
}

/** Creates an xml document which contains the updated object items.
 *
 * @param[in] update - list of updated objects.
 * @param[in] container_id - container ID
 * @param[in] cont_update_id - container Update ID
 *
 */
static void formatVxUpdateData(const struct obj_update *update,
                               uint32_t container_id,
                               uint32_t cont_update_id)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    uint32_t num_objs = 0u;
    struct dxml_doc xdoc;
    uint8_t *buffer;
    size_t len = 0u;
    const struct UMS_Configuration *cfg = UMS_GetConfiguration();
    struct ums_container_cfg cont_cfg = {NULL, NULL, NULL, 0u};
    uint8_t item_prefix[UMS_CDS_MAX_PREFIX_BUFSIZE];
    BOOLEAN is_cont_type = false;
    uint32_t pg_id = 0;
    UMS_DECLARE_FN();

    UMS_LOG_DBG(("Generating update data doc for update type : %u", update->type));

    checkMemoryThreshold(); /* attempt to avoid out of memory error reports */

    /* alloc max size buffer... once we know how much we've used, we can realloc
     * down to the correct size.
     */
    buffer = udCtxAlloc(cfg->cds_options.max_ud_doc_update_size);

    if (buffer == NULL)
    {
        UMS_LOG_ERROR(("Failed to allocate ud document buffer (size %u).",
                cfg->cds_options.max_ud_doc_update_size));
    }
    else if (!SYSTEM_STATUS_IS_OK(
                UMS_DXML_create_doc(
                    &xdoc,
                    buffer,
                    (size_t)cfg->cds_options.max_ud_doc_update_size)))
    {
        UMS_LOG_ERROR(("Failed to allocate ud document."));
    }
    else if (!SYSTEM_STATUS_IS_OK(
                UMS_CDSS_DXML_AddVxUpdateDataNSElement(&xdoc)))
    {
        UMS_LOG_ERROR(("UMS_CDSS_DXML_AddVxUpdateDataNSElement failed."));
    }
    else if (getContainerDetails(container_id,
                                 &update->ext_cont_upd,
                                 &cont_cfg)
                                 != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("getContainerDetails failed"));
    }
    else
    {
        const struct UMS_CDS_ContainerCbs *cont_cbs = cont_cfg.cont_cbs;

        status = cont_cbs->get_num_list_obj_cb(update->list,
                                               cont_cfg.client_cont_priv,
                                               &num_objs);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to get number of objects in list %x for container %s",
                            update->list, cont_cfg.cont_id_str));
        }
        else
        {
            bool bound_item_type = false;
            UMS_String cds_id;
            const struct cdss_item *item = NULL;
            UMS_CDS_OBJECT_HANDLE obj;
            uint32_t obj_idx;
            uint32_t object_type;
            uint32_t last_object_type = UMS_CDS_INVALID_ITEM_TYPE;

            UMS_LOG_DBG(("%u updates in list", num_objs));

            /* Is this container bound to a particular item type i.e. is the
             * prefix only used for this container? */
            if (cont_cfg.bound_item_type != UMS_CDS_INVALID_ITEM_TYPE)
            {
                bound_item_type = true;
            }

            for (obj_idx = 0u;
                 (obj_idx < num_objs) && SYSTEM_STATUS_IS_OK(status);
                 obj_idx++)
            {
                obj = UMS_CDS_NULL_OBJECT_HANDLE;

                status = cont_cbs->get_list_object_cb(update->list,
                                                      obj_idx,
                                                      cont_cfg.client_cont_priv,
                                                      &obj,
                                                      &object_type);
                if (SYSTEM_STATUS_IS_OK(status))
                {
                    /* If the container is only supposed to contain one type
                     * of object, check this */
                    if (bound_item_type == true)
                    {
                        if (cont_cfg.bound_item_type != object_type)
                        {
                            UMS_LOG_ERROR(("Bound container %s with item type %u"
                                           " but item type %u returned",
                                           cont_cfg.cont_id_str,
                                           cont_cfg.bound_item_type,
                                           object_type));
                            /*This flag has been introduced to extend the function 
                            for sending the PVR container prop update. Earlier 
                            the support was only for the Item prop.
                            Based on this flag the pg_id will be updated.*/
                            is_cont_type = true;
                        }
                    }

                    if (SYSTEM_STATUS_IS_OK(status))
                    {
                        /* we need to get the appropriate prefix. We only need
                         * to get the prefix if we are adding a new type of object.
                         */
                        if (object_type == UMS_CDS_INVALID_ITEM_TYPE)
                        {
                            UMS_LOG_ERROR(("Invalid object type"));
                            status = UMS_STATUS_FAILED;
                        }
                        else if ((object_type != last_object_type) && (is_cont_type == false))
                        {
                            if (UMS_CDSS_DISP_GetItemTypeDetails(object_type,
                                                                 &item) == UMS_STATUS_OK)
                            {
                                last_object_type = object_type;
                            }
                            else
                            {
                                UMS_LOG_ERROR(("UMS_CDSS_DISP_GetItemTypeDetails failed for"
                                               "container %s item type %u", cont_cfg.cont_id_str,
                                               object_type));
                                status = UMS_STATUS_FAILED;
                            }
                        }
                        else
                        {
                            /* object type hasn't changed */
                        }

                        if (SYSTEM_STATUS_IS_OK(status))
                        {
                            cds_id = NULL;
                            if ((item != NULL) && (is_cont_type == false))
                            {
                                memcpy(&item_prefix, item->prefix, UMS_CDS_MAX_PREFIX_BUFSIZE);
                            }
                            else
                            {
                                memset(&item_prefix, 0, UMS_CDS_MAX_PREFIX_BUFSIZE);
                                bound_item_type = false;
                            }
                            if (UMS_GenericCreateCDSObjId(
                                                  obj,
                                                  bound_item_type,
                                                  cont_cfg.cont_id_str,
                                                      item_prefix,
                                                  cont_cbs->get_item_locator_cb,
                                                  cont_cfg.client_cont_priv,
                                                  &cds_id)
                                                  != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                            {
                                UMS_LOG_ERROR(("Failed to generate CDS obj id for object %x", obj));
                                status = UMS_STATUS_FAILED;
                            }
                            else
                            {
                                status = addObjNode(update->type,
                                                    &xdoc,
                                                    cds_id,
                                                    cont_cfg.cont_id_str,
                                                    cont_update_id);

                                if (SYSTEM_STATUS_IS_OK(status) &&
                                    (update->type == UPDATE_OBJS))
                                {
                                    if (is_cont_type == false)
                                    {
                                        pg_id = item->pg_id;
                                    }
                                    else
                                    {
                                        pg_id = object_type;
                                    }
                                    status = addUpdateProperties(&xdoc,
                                                                 obj,
                                                                 cont_cbs,
                                                                 cont_cfg.client_cont_priv,
                                                                 pg_id);
                                }

                                if (SYSTEM_STATUS_IS_OK(status))
                                {
                                    /* close object node */
                                    status = UMS_DXML_close_element(&xdoc);
                                }
                            }
                            if (cds_id != NULL)
                            {
                                (void)UMS_SV_free(cds_id);
                            }
                        }
                    }
                }

                if ((obj != UMS_CDS_NULL_OBJECT_HANDLE) &&
                    (cont_cbs->free_object_cb != NULL))
                {
                    if (cont_cbs->free_object_cb(obj, cont_cfg.client_cont_priv)
                        != UMS_CDS_CB_STATUS_OK)
                    {
                        UMS_LOG_ERROR(("Failed to free object %x in list %x for container %u",
                                        obj, update->list, cont_cfg.cont_id_str));

                    }
                }
            }
        }

        if (cont_cbs->free_list_cb(update->list, cont_cfg.client_cont_priv)
            != UMS_CDS_CB_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to free list %x for container %u",
                            update->list, container_id));

        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* close vx:updateData node */
        status = UMS_DXML_close_element(&xdoc);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = UMS_DXML_close_doc(&xdoc, &len);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        buffer = udCtxRealloc(buffer, (uint32_t)(len + 1u));
    }

    if (SYSTEM_STATUS_IS_OK(status) && (buffer != NULL))
    {
        /* add the update data document info to the list */
        status = addNewEntry(buffer,
                             len,
                             num_objs,
                             cont_cfg.cont_id_str,
                             cont_update_id);
    }

    if (!SYSTEM_STATUS_IS_OK(status) && (buffer != NULL))
    {
        (void)udCtxFree(buffer);
    }

}

/** Callback function, see #cdss_GetStVar in cds_dispatcher.h */
static void cbGetStVar(void *priv, char **buffer)
{
    SYSTEMUTIL_DLIST_ListNode_t list_node;
    struct ud_doc_entry *entry;
    uint32_t mem_size;
    uint32_t offset = 0u;
    uint32_t i = 0u;
    uint32_t total_doc_size = 0u;
    int n_printed;
    char *st_var;
    const struct UMS_Configuration *cfg = UMS_GetConfiguration();

    UMS_DECLARE_FN();

    UNUSED(priv);

    UMS_LOG_DBG(("Getting X_NDS_UpdateDataAvailable"));

    *buffer = NULL; /* default to nothing to return */

    /* Use max sizes for efficiency / consistency.
     * Defines below both reserve space for a NULL terminator... this
     * has the side effect of reserving the space for commas, which is
     * needed here instead. Each iteration of the loop we reserve 2
     * extra bytes which equate to 2 commas or 1 comma and a trailing
     * NULL terminator. */
    mem_size = ((uint32_t)STR_FORMATTED_UINT_STORAGE * 2u *
                    cfg->cds_options.max_ud_doc_updates);

    /* this memory alloc is freed later by cbFreeStVar */
    st_var = UMS_SV_alloc((size_t)mem_size);
    if (st_var == NULL)
    {
        UMS_LOG_ERROR(("UMS_SV_alloc failed."));
    }
    else
    {
        if (f_st_var_initialised == false)
        {
            f_st_var_initialised = true;
            st_var[0] = '\0'; /* initial value is an empty string */
            *buffer = st_var;
        }
        else
        {
            /* traverse the list to put the most recent info first in CSV */
            list_node = SYSTEMUTIL_DLIST_Last(f_ud_doc_list);

            while ((i < cfg->cds_options.max_ud_doc_updates) &&
                   (list_node != NULL))
            {
                entry = SYSTEMUTIL_DLIST_NodeGet(list_node);
                if (entry == NULL)
                {
                    UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet NULL entry"));
                    offset = 0u;
                }
                else
                {
                    /* track total doc size */
                    total_doc_size += entry->doc_size;

                    if (offset > 0u)
                    {
                        (void)strcat(&st_var[offset], ",");
                        offset += 1u;
                    }

                    n_printed = snprintf(&st_var[offset],
                                         (size_t)(mem_size - offset),
                                         "%s,%u",
                                         entry->container_id_str,
                                         entry->cont_update_id);
                    if (n_printed < 0)
                    {
                        UMS_LOG_ERROR(("unexpected error from snprintf (%d)",
                                       n_printed));
                        offset = 0u;
                    }
                    else
                    {
                        offset += (uint32_t)n_printed;
                    }
                }

                if (offset == 0u)
                {
                    break;
                }

                list_node = SYSTEMUTIL_DLIST_Prev(f_ud_doc_list, list_node);
                i++;
            }

            if (offset == 0u)
            {
                *buffer = NULL; /* error - nothing to return */
                (void)UMS_SV_free(st_var);
            }
            else
            {
                UMS_LOG_DBG(("X_NDS_UpdateDataAvailable value is %s", st_var));

                *buffer = st_var;
                if (total_doc_size != f_total_ud_doc_size)
                {
                    UMS_LOG_WARN(("correcting total ud doc size from %u to %u",
                                  f_total_ud_doc_size,
                                  total_doc_size));

                    f_total_ud_doc_size = total_doc_size;
                }
            }
        }
    }
}

/** Callback function, see #cdss_FreeStVar in cds_s_dispatcher.h */
static void cbFreeStVar(void *priv, char *buffer)
{
    UNUSED(priv);

    if (buffer != NULL)
    {
        (void)UMS_SV_free(buffer);
    }
}

/** Callback function, see #cdss_StVarUpdate in cds_dispatcher.h */
static void cbUpdateStVar(void *priv,
                          uint32_t system_update_id,
                          uint32_t container_id,
                          uint32_t cont_update_id,
                          void *st_var_priv)
{
    struct obj_update *update = st_var_priv;

    UMS_DECLARE_FN();

    UNUSED(priv);
    UNUSED(system_update_id);

    UMS_LOG_DBG(("Updating X_NDS_UpdateDataAvailable"));

    if (update != NULL)
    {
        switch (update->type)
        {
            case INSERT_OBJS:
            case DELETE_OBJS:
            case UPDATE_OBJS:
                formatVxUpdateData(update, container_id, cont_update_id);
                break;

            default: /* should not happen */
                UMS_LOG_ERROR(("invalid update type %u", update->type));
                break;
        }

        if (update->ext_cont_upd.ext_cont_id_str != NULL)
        {
            if (!SYSTEM_STATUS_IS_OK(
                UMS_SV_free((void *)update->ext_cont_upd.ext_cont_id_str)))
            {
                UMS_LOG_ERROR(("UMS_SV_free failed"));
            }
        }

        if (!SYSTEM_STATUS_IS_OK(UMS_SV_free(update)))
        {
            UMS_LOG_ERROR(("UMS_SV_free failed"));
        }
    }
}

/**
 * Notifies the CDS dispatcher of a system update due to a change in a container.
 * @note This function is called in the UMS client's context.
 *
 * @param[in] type - update type
 * @param[in] list - handle to a results list
 * @retval #UMS_STATUS_OK - successfully notified dispatcher.
 * @retval #UMS_STATUS_INVALID_PARAMETER - not a valid container.
 */
static SYSTEM_STATUS notifySystemUpdate(enum obj_update_type type,
                                        const struct UMS_CDS_Update *cont_upd,
                                        UMS_CDS_LIST_HANDLE list)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;
    uint32_t container_id = 0u;
    uint32_t ext_container_update_id = 0u;
    struct obj_update *update;

    UMS_DECLARE_FN();

    if (cont_upd->is_reg_container == true)
    {
        const struct cdss_container *details;

        if (UMS_CDSS_DISP_GetContDetails(cont_upd->u.reg_container_id, &details)
                != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("Invalid container id %u for update %d",
                           cont_upd->u.reg_container_id, type));
            ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
        }
        else
        {
            container_id = cont_upd->u.reg_container_id;
            ext_container_update_id = 0u;
        }
    }
    else
    {
        /* This should be an external container update */
        if (cont_upd->u.ext_cont_details.ext_cont_id_str == NULL)
        {
            UMS_LOG_ERROR(("External container id is NULL for update %d", type));
            ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
        }
        else
        {
            container_id = UMS_CDS_INVALID_CONTAINER_ID;
            ext_container_update_id = cont_upd->u.ext_cont_details.update_id;
        }
    }

    if (ret_status == UMS_CDS_STATUS_OK)
    {
        /* this memory alloc is freed later by cbUpdateStVar */
        update = UMS_SV_alloc(sizeof(*update));

        if (update == NULL)
        {
            UMS_LOG_ERROR(("UMS_SV_alloc failed."));
        }
        else
        {
            update->type = type;
            update->list = list;

            if (cont_upd->is_reg_container == true)
            {
                update->ext_cont_upd.ext_cont_id_str = NULL;
            }
            else
            {
                update->ext_cont_upd.ext_cont_id_str =
                    UMS_SV_alloc(ustrlen(cont_upd->u.ext_cont_details.ext_cont_id_str) +  1u);

                if (update->ext_cont_upd.ext_cont_id_str != NULL)
                {
                    (void)strcpy((char *)update->ext_cont_upd.ext_cont_id_str,
                                 (char *)cont_upd->u.ext_cont_details.ext_cont_id_str);
                    update->ext_cont_upd.container_type =
                        cont_upd->u.ext_cont_details.container_type;
                    update->ext_cont_upd.priv =
                        cont_upd->u.ext_cont_details.priv;
                }
                else
                {
                    UMS_LOG_ERROR(("UMS_SV_alloc failed"));
                    (void)UMS_SV_free(update);
                    ret_status = UMS_CDS_STATUS_FAILED;
                }
            }
        }

        if (ret_status == UMS_CDS_STATUS_OK)
        {
            /* notify the CDSS dispatcher of the container update,
               regardless of update pointer value */
            UMS_CDSS_DISP_NotifySystemUpdate(false,
                                             container_id,
                                             ext_container_update_id,
                                             x_nds_ud_available,
                                             update);
        }
    }

    return ret_status;
}

/** Initialises the list of update data doc entries
 *
 */
static SYSTEM_STATUS dlistInit(void)
{
    SYSTEM_STATUS status;
    SYSTEM_STATUS sys_status;
    const struct UMS_Configuration *cfg = UMS_GetConfiguration();

    UMS_DECLARE_FN();

    status = UMS_ctxGet(&f_ums_ud_ctxt);
    if (status == UMS_STATUS_OK)
    {
        SYSTEMUTIL_DLIST_Count_t dlc = cfg->cds_options.max_ud_doc_updates;

        sys_status = SYSTEMUTIL_DLIST_Create(&f_ud_doc_list,
                                             f_ums_ud_ctxt,
                                             dlc);

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            UMS_LOG_WARN(("Failed to create ud dlist (0x%x)", sys_status));
            (void)SYSTEMUTIL_DLIST_Term();
            UMS_ctxRelease();
            status = UMS_STATUS_FAILED;
        }
    }

    return status;
}

/** Clears the list of update data doc entries
 *
 */
static void dlistTerm(void)
{
    SYSTEM_STATUS sys_status;
    SYSTEMUTIL_DLIST_ListNode_t list_node;
    SYSTEMUTIL_DLIST_ListNode_t prev_node;
    struct ud_doc_entry *entry;

    UMS_DECLARE_FN();

    list_node = SYSTEMUTIL_DLIST_First(f_ud_doc_list);

    while (list_node != NULL)
    {
        entry = SYSTEMUTIL_DLIST_NodeGet(list_node);

        if (entry != NULL)
        {
            if (entry->x_nds_ud != NULL)
            {
                /* free the update data UMS_String buffer */
                (void)udCtxFree(entry->x_nds_ud);
                entry->x_nds_ud = NULL;
            }
            (void)UMS_SV_free(entry->container_id_str);
            (void)UMS_SV_free(entry);
        }

        prev_node = list_node;
        list_node = SYSTEMUTIL_DLIST_Next(f_ud_doc_list, list_node);

        sys_status = SYSTEMUTIL_DLIST_Remove(f_ud_doc_list, prev_node);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            UMS_LOG_WARN(("Failed to remove ud node (0x%x)", sys_status));
        }

        sys_status = SYSTEMUTIL_DLIST_NodeDestroy(prev_node);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            UMS_LOG_WARN(("Failed to destroy ud node (0x%x)", sys_status));
        }
    }

    sys_status = SYSTEMUTIL_DLIST_Destroy(f_ud_doc_list);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        UMS_LOG_WARN(("Failed to destroy ud dlist (0x%x)", sys_status));
    }

    UMS_ctxRelease();
}

/** @brief Callback for vendor X_NDS_GetUpdateData CDS action.
  * @param [in] action_request - request XML document.
  * @param [in] action_result - result XML document.
  * @param [in] priv - private data passed into UMS_CDS_RegisterPropAction(). (NULL)
  * @param [in] request_handle - UMS action request handle.
  * @return upnp error
  */
static uint32_t GetUpdateDataCb(SYSTEMUTIL_XML_Node_t action_request,
                                SYSTEMUTIL_XML_Node_t action_result,
                                void *priv,
                                void *request_handle)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_INVALID_ACTION;
    struct update_data_req req = {0u};
    UMS_DECLARE_FN();
    UNUSED(priv);

    if (UMS_CDSS_ValidCDSVersion(action_request, &req.cds_version))
    {
        const UMS_String str = SYSTEMUTIL_XML_Node_getLocalName(action_request);

        if (ucstrcmp("X_NDS_GetUpdateData", str) == 0)
        {
            upnp_err = parseUpdateDataRequest(action_request, &req);
            if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                upnp_err = getUpdateData(action_result, &req);
                if (upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    if (UMS_CDS_SendVendorActionResp(request_handle,
                                                     action_result,
                                                     (uint32_t)upnp_err)
                                                     != UMS_CDS_STATUS_OK)
                    {
                        UMS_LOG_ERROR(("UMS_CDS_SendVendorActionResp for update data failed"));
                    }
                }
            }
        }
    }

    return (uint32_t)upnp_err;
}

/**********************/
/* Exported functions */
/**********************/

SYSTEM_STATUS UMS_UD_Init(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    const struct UMS_Configuration *cfg = UMS_GetConfiguration();

    UMS_DECLARE_FN();

    /* initialise file scope variables */
    f_st_var_initialised = false;
    f_total_ud_doc_size = 0u;

    status = UMS_ConfigurePool(&f_mem_pool, &cfg->ud_mem);

    if (status == UMS_STATUS_OK)
    {
        status = dlistInit();

        if (status == UMS_STATUS_OK)
        {
            if (UMS_CDS_RegisterVendorStVar(x_nds_ud_available,
                                            NULL,
                                            cbGetStVar,
                                            cbFreeStVar,
                                            cbUpdateStVar) != UMS_CDS_STATUS_OK)
            {
                status = UMS_STATUS_FAILED;
            }
            else
            {
                if (UMS_CDS_RegisterVendorAction("X_NDS_GetUpdateData",
                                                 NULL,
                                                 GetUpdateDataCb)
                                                 != UMS_CDS_STATUS_OK)
                {
                    status = UMS_STATUS_FAILED;
                }
            }

            if (status != UMS_STATUS_OK)
            {
                dlistTerm();
            }
        }

        if (status != UMS_STATUS_OK)
        {
            UMS_UnconfigurePool(f_mem_pool);
        }
    }

    if (status != UMS_STATUS_OK)
    {
        UMS_LOG_FATAL(("UMS_UD_Init failed"));
    }

    return status;
}

void UMS_UD_Term(void)
{
    dlistTerm();

    UMS_UnconfigurePool(f_mem_pool);
}

SYSTEM_STATUS UMS_CDS_InsertObjNotify(const struct UMS_CDS_Update *container_upd,
                                      UMS_CDS_LIST_HANDLE list)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("container_upd=%x list=%x", container_upd, list));

    if (list == UMS_CDS_NULL_LIST_HANDLE)
    {
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
        UMS_LOG_ERROR(("Null list"));
    }
    else
    {
        ret_status = notifySystemUpdate(INSERT_OBJS, container_upd, list);
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_DeleteObjNotify(const struct UMS_CDS_Update *container_upd,
                                      UMS_CDS_LIST_HANDLE list)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("container_upd=%x list=%x", container_upd, list));

    if (list == UMS_CDS_NULL_LIST_HANDLE)
    {
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
        UMS_LOG_ERROR(("Null list"));
    }
    else
    {
        ret_status = notifySystemUpdate(DELETE_OBJS, container_upd, list);
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_UpdateObjNotify(const struct UMS_CDS_Update *container_upd,
                                      UMS_CDS_LIST_HANDLE list)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("container_upd=%x list=%x", container_upd, list));

    if (list == UMS_CDS_NULL_LIST_HANDLE)
    {
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
        UMS_LOG_ERROR(("Null list"));
    }
    else
    {
        ret_status = notifySystemUpdate(UPDATE_OBJS, container_upd, list);
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

