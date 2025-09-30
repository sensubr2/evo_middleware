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

#include <stdint.h>

#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "system_common.h"
#include "systemutil_xml.h"
#include "systemutil_dlist.h"
#include "systemutil_hash.h"
#include "ssm_upnp.h"

#include "ums_common.h"
#include "ums_mem.h"
#include "ums_common_priv.h"
#include "ustring.h"
#include "ums_context.h"
#include "ums_cds.h"

#include "cds_items.h"
#include "cds_dispatcher.h"

#include "cds_containers.h"

/***************/
/* Local types */
/***************/
struct evented_cuid
{
    bool sent;                  /**< Has evented cuid value been sent? **/
    uint32_t cuid;              /**< Evented Container Update ID */
};

struct cdss_container_info
{
    /* container config provided by Dispatcher */
    struct cdss_container config;

    /* container private info */
    struct evented_cuid cuid_event; /**< Evented container update id info */
    uint32_t cont_id;               /**< Container id */
    uint32_t cuid;                  /**< Container Update ID */
    SYSTEMUTIL_DLIST_List_t children; /**< List of child containers */
};

/* Used when constructing a list of child containers */
struct child_list_info
{
    uint32_t *child_list;       /**< Buffer to hold uint32_t array of children */
    uint32_t child_list_len;    /**< Length of buffer */
    uint32_t child_list_idx;    /**< Current index into array */
};

/*******************/
/* Local Variables */
/*******************/

/* True if the root container has been registered */
static bool f_root_cont_registered;

/* Keeps track of the dynamically allocated container id. */
static uint32_t f_container_id;

/* Callback function to free container's private data. */
static cdss_FreePriv f_free_priv_fn;

/* Callback function to get update id for external container */
static cdss_GetExtContUpdateId f_get_ext_cont_update_id_fn;

/* Callback function to get CSV list string of containerids, update ids for
 * external containers */
static cdss_GetExtContsUpdateIdStr f_get_ext_conts_upd_id_str_fn;

/* Context for use with hash tables */
static SYSTEMUTIL_CTX_Context f_ums_context;

/* Hash table used to look up a container by its uint32_t container id. Key is
 * pointer to uint32_t container id. */
static SYSTEMUTIL_HASH_Table_t f_cont_hash_tbl;

/* Hash table used to look up a container by its container id string. Key is
 * container id string. */
static SYSTEMUTIL_HASH_Table_t f_cont_id_str_hash_tbl;

/*******************/
/* Local Functions */
/*******************/

/** Hash table node key comparison function for container id strings
 *
 * @param[in] key1 - string key1
 *
 * @param[in] key2 - string key2
 *
 * @retval integer less than 0 if \p key1 is less that \p key2.
 * @retval integer equal to 0 if \p key1 is equal to \p key2.
 * @retval integer greater than 0 if \p key1 is greater that \p key2.
 */
static int32_t hash_cont_id_str_key_compare_cb(const void *key1, const void *key2)
{
    const char *str1 = key1;
    const char *str2 = key2;
    int32_t retval = 0;

    if ((str1 != NULL) && (str2 != NULL))
    {
        retval = strcmp(str1, str2);
    }

    return retval;
}

/** Hash table node key comparison function for container ids.
 *
 * @param[in] key1 - container 1 id
 * @param[in] key2 - container 2 id
 *
 * @retval integer less than 0 if \p key1 is less that \p key2.
 * @retval integer equal to 0 if \p key1 is equal to \p key2.
 * @retval integer greater than 0 if \p key1 is greater that \p key2.
 */
static int32_t hash_cont_id_key_compare_cb(const void *key1, const void *key2)
{
    int32_t retval;
    uint32_t cont_id_1 = *(uint32_t *)key1;
    uint32_t cont_id_2 = *(uint32_t *)key2;

    if (cont_id_1 < cont_id_2)
    {
        retval = -1;
    }
    else if (cont_id_1 == cont_id_2)
    {
        retval = 0;
    }
    else
    {
        retval = 1;
    }

    return retval;
}

/** Hash table key generation for container id strings.
 *
 * @param[in] key - container id string from which the hash is calculated.
 *
 * @retval hash key
 */
static SYSTEMUTIL_HASH_HashValue_t compute_cont_id_string_key(const void *key)
{
    static const uint32_t randbox[] = {
        0x49848f1bU, 0xe6255dbaU, 0x36da5bdcU, 0x47bf94e9U,
        0x8cbcce22U, 0x559fc06aU, 0xd268f536U, 0xe10af79aU,
        0xc1af4d69U, 0x1d2917b5U, 0xec4c304dU, 0x9ee5016cU,
        0x69232f74U, 0xfead7bb3U, 0xe9089ab6U, 0xf012f6aeU,
    };

    const uint8_t *str = key;
    uint32_t acc = 0u;

    while (*str != 0u)
    {
        uint8_t temp;

        acc ^= randbox[(*str + acc) & 0xFu];
        acc = (acc << 1) | (acc >> 31);
        acc &= 0xffffffffU;

        temp = (*str >> 4); /* recast to uint8_t after shift */
        acc ^= randbox[(temp + acc) & 0xFu];
        acc = (acc << 2) | (acc >> 30);
        acc &= 0xffffffffU;

        str++;
    }

    return ((SYSTEMUTIL_HASH_HashValue_t) acc);
}

/** Hash table key generation for uint32_t container ids
 *
 * @param[in] key - uint32_t container id from which the hash is calculated.
 *
 * @retval hash key
 */
static SYSTEMUTIL_HASH_HashValue_t compute_cont_id_key(const void *key)
{
    uint32_t hash_value;

    /* SYSTEMUTIL_HASH examines the least significant bits of the hash value to
     * determine the bucket to place the node in. As the hash table increases in
     * size it starts to examine more of the significant bits. Therefore we want
     * a good distribution in the lower bits of the hash value. Since the key is
     * a container id and this is going to be an incrementing integral value we
     * can just use the container id for the hash value.
     */
    hash_value = *(uint32_t *)key;

    return (SYSTEMUTIL_HASH_HashValue_t)hash_value;
}

/** DLIST callback function used with SYSTEMUTIL_DLIST_Find to locate a node in
 *  a DLIST with a particular key.
 *
 *  @param[in] data - data associated with node (container info)
 *  @param[in] key - pointer to container id to find.
 *
 *  @retval 0 if \p key matches the key of the current node else -1.
 */
static int32_t match_dlist_key(const void *data, const void *key)
{
    const uint32_t *cont_id = key;
    int32_t matches = -1;
    const struct cdss_container_info *cont = data;
    UMS_DECLARE_FN();

    if (cont != NULL)
    {
        if (cont_id != NULL)
        {
            if (cont->cont_id == *cont_id)
            {
                matches = 0;
            }
        }
        else
        {
            UMS_LOG_ERROR(("cont_id is NULL"));
        }
    }
    else
    {
        UMS_LOG_ERROR(("cont is NULL"));
    }

    return matches;
}

/** Looks up the container info for the specified container in the hash table.
 *
 *  @param[in] container_id - container to look up.
 *
 *  @return pointer to container info or NULL if container not found.
 */
static struct cdss_container_info *lookup_container_info(uint32_t container_id)
{
    SYSTEMUTIL_HASH_Node_t node;
    struct cdss_container_info *cont_info = NULL;
    UMS_DECLARE_FN();

    node = SYSTEMUTIL_HASH_Lookup(f_cont_hash_tbl, &container_id);

    if (node != NULL)
    {
        cont_info = SYSTEMUTIL_HASH_NodeGet(node);

        if (cont_info == NULL)
        {
            UMS_LOG_ERROR(("NULL cont_info"));
        }
    }

    return cont_info;
}

/** Adds the specified container to the DLIST of child containers for the parent.
 *  If the parent doesn't currently have any children then a new DLIST is created.
 *
 *  @param[in] cont - details of container to be added to its parent.
 *
 *  @retval UMS_STATUS_OK - successfully added to parent.
 *  @retval UMS_STATUS_FAILED - failed to add to parent.
 */
static SYSTEM_STATUS add_to_parent_cont(const struct cdss_container_info *cont)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    struct cdss_container_info *parent_cont_info;
    UMS_DECLARE_FN();

    parent_cont_info = lookup_container_info(cont->config.parent_id);

    if (parent_cont_info != NULL)
    {
        bool child_exists = false;
        bool adding_first_child = false;

        /* does the parent have any children? */
        if (parent_cont_info->children == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
        {
            adding_first_child = true;
            if (!SYSTEM_STATUS_IS_OK(
                    SYSTEMUTIL_DLIST_Create(&parent_cont_info->children,
                                            f_ums_context,
                                            SYSTEMUTIL_DLIST_COUNT_T_MAX)))
            {
                UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_Create failed"));
                parent_cont_info->children = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
            }
        }
        else
        {
            /* check this child hasn't already been added */
            if (SYSTEMUTIL_DLIST_Find(parent_cont_info->children,
                                      &cont->cont_id,
                                      match_dlist_key) != NULL)
            {
                child_exists = true;
                UMS_LOG_ERROR(("Child already added to parent"));
            }
        }

        if ((parent_cont_info->children != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE) &&
            (child_exists == false))
        {
            SYSTEMUTIL_DLIST_ListNode_t list_node;

            if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_NodeCreate(&list_node,
                                                                 f_ums_context,
                                                                 (void *)cont)))
            {
                UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed"));

            }
            else if (!SYSTEM_STATUS_IS_OK(
                        SYSTEMUTIL_DLIST_Append(parent_cont_info->children,
                                                list_node)))
            {
                UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed"));
                (void)SYSTEMUTIL_DLIST_NodeDestroy(list_node);
            }
            else
            {
                ret_status = UMS_STATUS_OK;
            }

            if ((ret_status == UMS_STATUS_FAILED) && (adding_first_child == true))
            {
                if (!SYSTEM_STATUS_IS_OK(
                        SYSTEMUTIL_DLIST_Destroy(parent_cont_info->children)))
                {
                    UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed"));
                }
                parent_cont_info->children = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
            }
        }
    }
    else
    {
        UMS_LOG_ERROR(("NULL container info for parent %u", cont->config.parent_id));
    }

    return ret_status;
}

/** Removes the specified container from the DLIST of child containers for the parent.
 *  If after removal the DLIST is empty it is destroyed.
 *
 *  @param[in] parent_cont_id - parent container id.
 *  @param[in] child_cont_id - child container id to remove.
 *
 *  @retval UMS_STATUS_OK - successfully removed child.
 *  @retval UMS_STATUS_FAILED - failed to remove child.
 */
static SYSTEM_STATUS remove_from_parent_cont(uint32_t parent_cont_id,
                                             uint32_t child_cont_id)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    struct cdss_container_info *parent_cont_info;
    UMS_DECLARE_FN();

    parent_cont_info = lookup_container_info(parent_cont_id);

    if (parent_cont_info != NULL)
    {
        if (parent_cont_info->children != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
        {
            SYSTEMUTIL_DLIST_ListNode_t node;

            node = SYSTEMUTIL_DLIST_Find(parent_cont_info->children,
                                         &child_cont_id,
                                         match_dlist_key);

            if (node != NULL)
            {
                if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Remove(parent_cont_info->children,
                                                                node)))
                {
                    bool is_list_empty;

                    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_NodeDestroy(node)))
                    {
                        UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
                    }

                    if (SYSTEM_STATUS_IS_OK(
                            SYSTEMUTIL_DLIST_IsEmpty(parent_cont_info->children,
                                                     &is_list_empty)))
                    {
                        if (is_list_empty == true)
                        {
                            if (!SYSTEM_STATUS_IS_OK(
                                    SYSTEMUTIL_DLIST_Destroy(parent_cont_info->children)))
                            {
                                UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed"));
                            }
                            parent_cont_info->children =
                                SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
                            ret_status = UMS_STATUS_OK;
                        }
                    }
                    else
                    {
                        UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_IsEmpty failed"));
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed for container %u"
                                   "with parent %u", child_cont_id, parent_cont_id));
                }
            }
            else
            {
                UMS_LOG_ERROR(("Parent container %u does not have child %u",
                                parent_cont_id, child_cont_id));
            }
        }
        else
        {
            UMS_LOG_ERROR(("Parent container %u does not have any children",
                           parent_cont_id));
        }
    }
    else
    {
        UMS_LOG_ERROR(("Parent container %u does not exist", parent_cont_id));
    }

    return ret_status;
}

/** Adds the specified container to the container hash table and also to the
 *  container id string hash table.
 *
 *  @param[in] cont_info - container to add to hash table.
 *
 *  @retval UMS_STATUS_OK - successfully added to hash table.
 *  @retval UMS_STATUS_FAILED - failed to add to hash table.
 */
static SYSTEM_STATUS add_to_hash_table(const struct cdss_container_info *cont_info)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    SYSTEMUTIL_HASH_Node_t node1 = NULL;
    SYSTEMUTIL_HASH_Node_t node2 = NULL;
    UMS_DECLARE_FN();

    /* Note: SYSTEMUTIL_HASH_Insert will check that a node with the same key does
     * not exist, so we don't do a lookup first to check if the container is
     * already in the table. */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_NodeCreate(&node1,
                                                        f_ums_context,
                                                        (void *)cont_info)))
    {
        UMS_LOG_ERROR(("SYSTEMUTIL_HASH_NodeCreate failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_Insert(f_cont_id_str_hash_tbl,
                                                         node1,
                                                         cont_info->config.cont_id_str)))
    {
        UMS_LOG_ERROR(("SYSTEMUTIL_HASH_Insert failed"));
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_NodeDestroy(node1)))
        {
            UMS_LOG_ERROR(("SYSTEMUTIL_HASH_NodeDestroy failed"));
        }
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_NodeCreate(&node2,
                                                            f_ums_context,
                                                            (void *)cont_info)))
        {
            UMS_LOG_ERROR(("SYSTEMUTIL_HASH_NodeCreate failed"));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_Insert(f_cont_hash_tbl,
                                                             node2,
                                                             &cont_info->cont_id)))
        {
            UMS_LOG_ERROR(("SYSTEMUTIL_HASH_Insert failed"));
            if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_NodeDestroy(node2)))
            {
                UMS_LOG_ERROR(("SYSTEMUTIL_HASH_NodeDestroy failed"));
            }
        }
        else
        {
            ret_status = UMS_STATUS_OK;
        }

        if (ret_status != UMS_STATUS_OK)
        {
            if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_Remove(f_cont_id_str_hash_tbl,
                                                           node1)))
            {
                if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_NodeDestroy(node1)))
                {
                    UMS_LOG_ERROR(("SYSTEMUTIL_HASH_NodeDestroy failed"));
                }
            }
            else
            {
                UMS_LOG_ERROR(("SYSTEMUTIL_HASH_Remove failed"));
            }
        }
    }

    return ret_status;
}

/** Removes the specified container from the container hash table. The container
 *  to be removed must not have any child containers. If the container was bound
 *  to a specific item type then the item type will be updated so that it is no
 *  longer bound to the container.
 *
 *  @param[in] cont_id - id of container to remove.
 *
 *  @retval UMS_STATUS_OK - successfully removed from hash table.
 *  @retval UMS_STATUS_FAILED - failed to remove from hash table.
 */
static SYSTEM_STATUS remove_from_hash_table(uint32_t cont_id)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    SYSTEMUTIL_HASH_Node_t node;
    UMS_DECLARE_FN();

    node = SYSTEMUTIL_HASH_Lookup(f_cont_hash_tbl, &cont_id);

    if (node != NULL)
    {
        bool removed_from_cont_id_table = false;

        struct cdss_container_info *cont_info = SYSTEMUTIL_HASH_NodeGet(node);

        if (cont_info == NULL)
        {
            UMS_LOG_ERROR(("NULL container info"));
        }
        else if (cont_info->children != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
        {
            UMS_LOG_ERROR(("Container %u has children"));
        }
        else
        {
            /* Ignore any failure so that we'll remove the container itself. */
            (void)remove_from_parent_cont(cont_info->config.parent_id,
                                          cont_info->cont_id);

            /* Remove from container id hash table */
            if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_Remove(f_cont_hash_tbl, node)))
            {
                if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_NodeDestroy(node)))
                {
                    removed_from_cont_id_table = true;
                }
                else
                {
                    UMS_LOG_ERROR(("SYSTEMUTIL_HASH_NodeDestroy failed"));
                }
            }
            else
            {
                UMS_LOG_ERROR(("SYSTEMUTIL_HASH_Remove failed"));
            }

            /* Remove from container id string hash table */
            node = SYSTEMUTIL_HASH_Lookup(f_cont_id_str_hash_tbl,
                                          cont_info->config.cont_id_str);

            if (node != NULL)
            {
                if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_Remove(f_cont_id_str_hash_tbl,
                                                               node)))
                {
                    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_NodeDestroy(node)))
                    {
                        if (removed_from_cont_id_table == true)
                        {
                            ret_status = UMS_STATUS_OK;
                        }
                    }
                    else
                    {
                        UMS_LOG_ERROR(("SYSTEMUTIL_HASH_NodeDestroy failed"));
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("SYSTEMUTIL_HASH_Remove failed"));
                }
            }
            else
            {
                UMS_LOG_ERROR(("Failed to find container %s",
                               cont_info->config.cont_id_str));
            }

            /* Free private data associated with container */
            f_free_priv_fn(cont_info->config.priv);

            if (cont_info->config.bound_item_type != UMS_CDS_INVALID_ITEM_TYPE)
            {
                /* This item type is no longer bound to this container */
                if (UMS_CDSS_ITEM_bindToContainer(
                            cont_info->config.bound_item_type,
                            UMS_CDS_INVALID_CONTAINER_ID) != UMS_STATUS_OK)
                {
                    UMS_LOG_ERROR(("UMS_CDSS_ITEM_bindToContainer failed"
                                   "for bound item_type %u",
                                   cont_info->config.bound_item_type));
                }
            }

            (void)UMS_SV_free(cont_info->config.cont_id_str);

            /* Note: we must free the memory last of all as SYSTEMUTIL_HASH_Remove
             * will reference the key, cont_info->cont_id */
            (void)UMS_SV_free(cont_info);
        }
    }
    else
    {
        UMS_LOG_ERROR(("Container %u not in hash table", cont_id));
    }

    return ret_status;
}

/** Callback function used to construct an array of child container ids.
 *
 *  @param[in] list - DLIST of child containers.
 *  @param[in] node - current node in list being examined.
 *  @param[in,out] context - contains array of child container ids.
 */
static void add_to_child_list_cb(SYSTEMUTIL_DLIST_List_t list,
                                 SYSTEMUTIL_DLIST_ListNode_t node,
                                 void *context)
{
    struct child_list_info *list_info = context;
    struct cdss_container_info *cont_info;
    NON_CONST(list);
    UMS_DECLARE_FN();

    if (list_info != NULL)
    {
        cont_info = SYSTEMUTIL_DLIST_NodeGet(node);

        if (cont_info != NULL)
        {
            if (list_info->child_list_idx < list_info->child_list_len)
            {
                list_info->child_list[list_info->child_list_idx] = cont_info->cont_id;
                list_info->child_list_idx++;
            }
            else
            {
                UMS_LOG_ERROR(("child_list_idx out of bounds [%u, %u]",
                    list_info->child_list_idx, list_info->child_list_len));
            }
        }
        else
        {
            UMS_LOG_ERROR(("NULL node data"));
        }
    }
    else
    {
        UMS_LOG_ERROR(("NULL context"));
    }
}

/** Allocates a container id for a new container. If a specific container id
 *  is specified then a check is made to see if this has already been used. If so
 *  then the id is dynamically allocated.
 *
 *  If no specific container id has been specified then the id is dynamically
 *  allocated.
 *
 *  @param[in] req_cont_id - UMS_CDS_INVALID_CONTAINER_ID to dynamically allocate
 *                           an id or a container id to statically allocate.
 *
 *  @return allocated container id or UMS_CDS_INVALID_CONTAINER_ID if could not
 *          allocate an id.
 */
static uint32_t allocate_container_id(uint32_t req_cont_id)
{
    uint32_t alloc_cont_id = UMS_CDS_INVALID_CONTAINER_ID;
    UMS_DECLARE_FN();

    /* is the client requesting a specific container ID? */
    if (req_cont_id != UMS_CDS_INVALID_CONTAINER_ID)
    {
        if (lookup_container_info(req_cont_id) != NULL)
        {
            UMS_LOG_WARN(("Container %u in use, dynamically assigning.",
                    req_cont_id));
        }
        else
        {
            alloc_cont_id = req_cont_id;
        }
    }

    if (alloc_cont_id == UMS_CDS_INVALID_CONTAINER_ID)
    {
        /* we keep incrementing the container id rather than re-using
         * container ids which have been freed, to ensure that the CDS
         * clients don't incorrectly refer to containers that have been
         * destroyed but whose container id has been reassigned to a newly
         * created container.*/
        alloc_cont_id = f_container_id++;

        /* if the UMS client is using a mixture of static and dynamic
         * container id allocation we need to make sure that this id hasn't
         * already been allocated. If it has we keep incrementing until we
         * find one not used */
        if (lookup_container_info(alloc_cont_id) != NULL)
        {
            /* this guards us from going into an infinite loop if there is
             * a problem with the lookup */
            uint32_t guard_count = 10000u;

            do
            {
                alloc_cont_id = f_container_id++;
                guard_count--;
            } while ((lookup_container_info(alloc_cont_id) != NULL) &&
                     (guard_count != 0u));

            if (guard_count == 0u)
            {
                alloc_cont_id = UMS_CDS_INVALID_CONTAINER_ID;
                UMS_LOG_ERROR(("Failed to allocate container id"));
            }
        }
    }

    return alloc_cont_id;
}

/**********************/
/* Exported Functions */
/**********************/

SYSTEM_STATUS UMS_CDSS_CONT_Init(cdss_FreePriv free_priv_fn,
                                 cdss_GetExtContUpdateId get_ext_cont_update_id_fn,
                                 cdss_GetExtContsUpdateIdStr get_ext_conts_upd_id_str_fn)
{
    SYSTEM_STATUS status = UMS_STATUS_INVALID_PARAMETER;

    UMS_DECLARE_FN();

    if (free_priv_fn == NULL)
    {
        UMS_LOG_FATAL(("NULL free_priv_fn"));
    }
    else if (get_ext_cont_update_id_fn == NULL)
    {
        UMS_LOG_FATAL(("NULL get_ext_cont_update_id_fn"));
    }
    else if (get_ext_conts_upd_id_str_fn == NULL)
    {
        UMS_LOG_FATAL(("NULL get_ext_conts_upd_id_str_fn"));
    }
    else
    {
        f_free_priv_fn = free_priv_fn;
        f_get_ext_cont_update_id_fn = get_ext_cont_update_id_fn;
        f_get_ext_conts_upd_id_str_fn = get_ext_conts_upd_id_str_fn;

        status = UMS_ctxGet(&f_ums_context);
        if (status == UMS_STATUS_OK)
        {
            /* Hash table is unbounded as we don't know the maximum number of
             * containers that will be created. */
            if (SYSTEMUTIL_HASH_Create(&f_cont_hash_tbl,
                                       f_ums_context,
                                       SYSTEMUTIL_HASHCOUNT_T_MAX,
                                       hash_cont_id_key_compare_cb,
                                       compute_cont_id_key)
                                       != SYSTEMUTIL_STATUS_OK)
            {
                UMS_ctxRelease();
                UMS_LOG_FATAL(("SYSTEMUTIL_HASH_Create failed"));
                status = UMS_STATUS_FAILED;
            }
            else if (SYSTEMUTIL_HASH_Create(&f_cont_id_str_hash_tbl,
                                            f_ums_context,
                                            SYSTEMUTIL_HASHCOUNT_T_MAX,
                                            hash_cont_id_str_key_compare_cb,
                                            compute_cont_id_string_key)
                                            != SYSTEMUTIL_STATUS_OK)
            {
                (void)SYSTEMUTIL_HASH_Destroy(f_cont_hash_tbl);
                UMS_ctxRelease();
                UMS_LOG_FATAL(("SYSTEMUTIL_HASH_Create failed"));
                status = UMS_STATUS_FAILED;
            }
            else
            {
                f_root_cont_registered = false;
                f_container_id = 0u;
            }
        }
        else
        {
            UMS_LOG_FATAL(("UMS_ctxGet failed"));
        }
    }

    return status;
}

SYSTEM_STATUS UMS_CDSS_CONT_Term(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEMUTIL_HASH_TableScan_t iter;
    UMS_DECLARE_FN();

    /* we need to iterate through the hash table freeing the private data
     * associated with each container and then freeing the container itself.
     */
    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_ScannerBegin(&iter, f_cont_hash_tbl)))
    {
        SYSTEMUTIL_HASH_Node_t node;

        node = SYSTEMUTIL_HASH_ScannerNext(&iter);

        if (node != NULL)
        {
            struct cdss_container_info *cont;

            do
            {
                cont = SYSTEMUTIL_HASH_NodeGet(node);

                /* we must remove the node first before freeing the memory as
                 * this references the key which is stored in the memory to be
                 * freed (cont->cont_id).
                 */
                if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_ScannerRemove(f_cont_hash_tbl,
                                                                       node)))
                {
                    status = UMS_STATUS_FAILED;
                    UMS_LOG_ERROR(("SYSTEMUTIL_HASH_ScannerRemove failed"));
                }

                if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_NodeDestroy(node)))
                {
                    status = UMS_STATUS_FAILED;
                    UMS_LOG_ERROR(("SYSTEMUTIL_HASH_NodeDestroy failed"));
                }

                if (cont != NULL)
                {
                    f_free_priv_fn(cont->config.priv);

                    if (cont->children != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
                    {
                        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_DestroyNodes(cont->children)))
                        {
                            status = UMS_STATUS_FAILED;
                            UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_DestroyNodes failed"));
                        }

                        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Destroy(cont->children)))
                        {
                            status = UMS_STATUS_FAILED;
                            UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed"));
                        }
                    }

                    (void)UMS_SV_free(cont->config.cont_id_str);
                    (void)UMS_SV_free(cont);
                }
                else
                {
                    status = UMS_STATUS_FAILED;
                    UMS_LOG_ERROR(("cont is NULL"));
                }

                node = SYSTEMUTIL_HASH_ScannerNext(&iter);
            } while (node != NULL);
        }
    }
    else
    {
        UMS_LOG_ERROR(("SYSTEMUTIL_HASH_ScannerBegin failed"));
        status = UMS_STATUS_FAILED;
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_Destroy(f_cont_hash_tbl)))
    {
        UMS_LOG_FATAL(("SYSTEMUTIL_HASH_Destroy failed"));
        status = UMS_STATUS_FAILED;
    }

    f_cont_hash_tbl = NULL;

    /* The container id string hash table uses the same node data as the
     * container id hash table which we've just cleaned up and destroyed
     * so we just need to destroy the hash table */
    if (!SYSTEM_STATUS_IS_OK(
            SYSTEMUTIL_HASH_RemoveAndDestroyNodes(f_cont_id_str_hash_tbl)))
    {
        UMS_LOG_FATAL(("SYSTEMUTIL_HASH_RemoveAndDestroyNodes failed"));
        status = UMS_STATUS_FAILED;
    }

    if (!SYSTEM_STATUS_IS_OK(
            SYSTEMUTIL_HASH_Destroy(f_cont_id_str_hash_tbl)))
    {
        UMS_LOG_FATAL(("SYSTEMUTIL_HASH_Destroy failed"));
        status = UMS_STATUS_FAILED;
    }

    UMS_ctxRelease();

    return status;
}

SYSTEM_STATUS UMS_CDSS_CONT_addContainer(const struct cdss_container *cont,
                                         uint32_t req_cont_id,
                                         uint32_t *alloc_cont_id)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    uint32_t cont_id = UMS_CDS_INVALID_CONTAINER_ID;
    bool is_root_cont;
    bool is_valid_parent_cont;
    UMS_DECLARE_FN();

    is_root_cont = (req_cont_id == UMS_CDS_ROOT_CONTAINER_ID);

    is_valid_parent_cont = (lookup_container_info(cont->parent_id) != NULL);

    /* root container must be the first one registered */
    if ((f_root_cont_registered == false) && (is_root_cont == false))
    {
        UMS_LOG_WARN(("root container must be registered first"));
    }
    else if ((f_root_cont_registered == false) && (is_root_cont == true) &&
             (cont->parent_id != UMS_CDS_INVALID_CONTAINER_ID))
    {
        UMS_LOG_WARN(("invalid root container parent"));
    }
    else if ((f_root_cont_registered == true) && (is_root_cont == true))
    {
        UMS_LOG_WARN(("root container already registered"));
    }
    else if ((is_root_cont == false) && (is_valid_parent_cont == false))
    {
        UMS_LOG_WARN(("invalid container parent"));
    }
    else
    {
        struct cdss_container_info *cont_info;

        cont_id = allocate_container_id(req_cont_id);

        if (cont_id != UMS_CDS_INVALID_CONTAINER_ID)
        {
            cont_info = UMS_SV_alloc(sizeof(*cont_info));

            if (cont_info != NULL)
            {
                bool cont_id_buff_allocated = true;

                cont_info->config = *cont;
                cont_info->cont_id = cont_id;
                cont_info->cuid_event.sent = true;
                cont_info->cuid_event.cuid = 0u;
                cont_info->cuid = 0u;
                cont_info->children = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

                /* if an arbitrary container id string was not specified then
                 * we just use the container number */
                if (cont->cont_id_str == NULL)
                {
                    cont_info->config.cont_id_str =
                        UMS_SV_alloc((size_t)STR_FORMATTED_UINT_STORAGE);

                    if (cont_info->config.cont_id_str != NULL)
                    {
                        (void)snprintf((char *)cont_info->config.cont_id_str,
                                       (size_t)STR_FORMATTED_UINT_STORAGE,
                                       "%u", cont_id);
                    }
                    else
                    {
                        cont_id_buff_allocated = false;
                        UMS_LOG_ERROR(("UMS_SV_alloc failed"));
                    }
                }
                else
                {
                    /* plus 1 for NULL terminator */
                    size_t cont_id_buff_len = ustrlen(cont->cont_id_str) + 1u;

                    cont_info->config.cont_id_str = UMS_SV_alloc(cont_id_buff_len);

                    if (cont_info->config.cont_id_str != NULL)
                    {
                        (void)ustrncpy(cont_info->config.cont_id_str, cont->cont_id_str,
                                       cont_id_buff_len);
                    }
                    else
                    {
                        cont_id_buff_allocated = false;
                        UMS_LOG_ERROR(("UMS_SV_alloc failed"));
                    }
                }

                if (cont_id_buff_allocated == true)
                {
                    if (add_to_hash_table(cont_info) == UMS_STATUS_OK)
                    {
                        if (cont_id != UMS_CDS_ROOT_CONTAINER_ID)
                        {
                            ret_status = add_to_parent_cont(cont_info);

                            if (ret_status != UMS_STATUS_OK)
                            {
                                (void)remove_from_hash_table(cont_id);
                            }
                        }
                        else
                        {
                            f_root_cont_registered = true;
                            ret_status = UMS_STATUS_OK;
                        }

                        if (ret_status == UMS_STATUS_OK)
                        {
                            /* we now need to update the SystemUpdateID */
                            UMS_CDSS_DISP_NotifySystemUpdate(true,
                                                             UMS_CDS_INVALID_CONTAINER_ID,
                                                             0u,
                                                             NULL,
                                                             NULL);
                            *alloc_cont_id = cont_id;
                        }
                    }
                }

                if (ret_status != UMS_STATUS_OK)
                {
                    if (cont_id_buff_allocated == true)
                    {
                        (void)UMS_SV_free(cont_info->config.cont_id_str);
                    }

                    (void)UMS_SV_free(cont_info);
                }
            }
            else
            {
                UMS_LOG_ERROR(("UMS_SV_alloc failed"));
            }
        }
    }

    return ret_status;
}

SYSTEM_STATUS UMS_CDSS_CONT_removeContainer(uint32_t container_number)
{
    SYSTEM_STATUS ret_status;

    ret_status = remove_from_hash_table(container_number);

    if (ret_status == UMS_STATUS_OK)
    {
        /* we now need to update the SystemUpdateID */
        UMS_CDSS_DISP_NotifySystemUpdate(true,
                                         UMS_CDS_INVALID_CONTAINER_ID,
                                         0u,
                                         NULL,
                                         NULL);
    }

    return ret_status;
}

SYSTEM_STATUS UMS_CDSS_CONT_incrementUID(uint32_t container_number,
                                         uint32_t *container_UID)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    struct cdss_container_info *cont_info;
    UMS_DECLARE_FN();

    cont_info = lookup_container_info(container_number);

    if (cont_info != NULL)
    {
        cont_info->cuid++;

        if (container_UID != NULL)
        {
            *container_UID = cont_info->cuid;
        }
        ret_status = UMS_STATUS_OK;
    }
    else
    {
        UMS_LOG_ERROR(("Invalid container id %u", container_number));
    }

    return ret_status;
}

int32_t UMS_CDSS_CONT_getUID(uint32_t container_number,
                             const UMS_String cont_id_str,
                             uint32_t *container_UID)
{
    int32_t upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
    struct cdss_container_info *cont_info;
    UMS_DECLARE_FN();

    if (container_number == UMS_CDS_INVALID_CONTAINER_ID)
    {
        /* This is an external container */
        upnp_err = f_get_ext_cont_update_id_fn(cont_id_str, container_UID);
    }
    else
    {
        cont_info = lookup_container_info(container_number);

        if (cont_info != NULL)
        {
            *container_UID = cont_info->cuid;
            upnp_err = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
        }
        else
        {
            UMS_LOG_ERROR(("Invalid container id %u", container_number));
        }
    }

    return upnp_err;
}

SYSTEM_STATUS UMS_CDSS_CONT_getUIDString(char **container_UIDs)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;
    SYSTEMUTIL_HASH_TableScan_t iter;
    char *uid_string = NULL;
    uint32_t offset = 0u;
    size_t str_len;
    size_t uid_string_buflen = 0u;
    UMS_DECLARE_FN();

    /* get any external container updates */
    f_get_ext_conts_upd_id_str_fn(&uid_string, &str_len);

    if (uid_string != NULL)
    {
        offset = (uint32_t)str_len;

        /* add 1 for NULL terminator */
        uid_string_buflen = str_len + 1u;
    }

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_ScannerBegin(&iter, f_cont_hash_tbl)))
    {
        SYSTEMUTIL_HASH_Node_t node;

        node = SYSTEMUTIL_HASH_ScannerNext(&iter);

        if (node != NULL)
        {
            struct cdss_container_info *cont;

            do
            {
                cont = SYSTEMUTIL_HASH_NodeGet(node);

                if (cont != NULL)
                {
                    if (cont->cuid_event.sent == false)
                    {
                        char *new_uid_string;

                        /* Use max sizes for efficiency / consistency.
                         * Defines below both reserve space for a NULL terminator... this
                         * has the side effect of reserving the space for commas, which is
                         * needed here instead. Each iteration of the loop we reserve 2
                         * extra bytes which equate to 2 commas or 1 comma and a trailing
                         * NULL terminator. */
                        uid_string_buflen += (size_t)(2 * STR_FORMATTED_UINT_STORAGE);

                        new_uid_string = UMS_SV_realloc(uid_string,
                                                        uid_string_buflen);

                        if (new_uid_string != NULL)
                        {
                            int n_printed;

                            uid_string = new_uid_string;

                            if (offset > 0u)
                            {
                                (void)STRCAT(&uid_string[offset], ",");
                                offset += 1u;
                            }

                            n_printed = snprintf(&uid_string[offset],
                                                 (size_t)(uid_string_buflen - offset),
                                                 "%u,%u",
                                                 cont->cont_id,
                                                 cont->cuid_event.cuid);
                            if (n_printed > 0)
                            {
                                offset += (uint32_t)n_printed;
                                cont->cuid_event.sent = true;
                            }
                            else
                            {
                                UMS_LOG_ERROR(("unexpected error from snprintf (%d)",
                                        n_printed));
                                ret_status = UMS_STATUS_FAILED;
                            }
                        }
                        else
                        {
                            ret_status = UMS_STATUS_FAILED;
                            UMS_LOG_ERROR(("UMS_SV_realloc failed"));
                        }
                    }

                    if (ret_status == UMS_STATUS_OK)
                    {
                        node = SYSTEMUTIL_HASH_ScannerNext(&iter);
                    }
                }
                else
                {
                    ret_status = UMS_STATUS_FAILED;
                    UMS_LOG_ERROR(("cont is NULL"));
                }
            } while ((node != NULL) && (ret_status == UMS_STATUS_OK));
        }

        if (ret_status == UMS_STATUS_OK)
        {
            *container_UIDs = uid_string;
        }
    }
    else
    {
        UMS_LOG_ERROR(("SYSTEMUTIL_HASH_ScannerBegin failed"));
        ret_status = UMS_STATUS_FAILED;
    }

    if ((ret_status != UMS_STATUS_OK) && (uid_string != NULL))
    {
        (void)UMS_SV_free(uid_string);
    }

    return ret_status;
}

SYSTEM_STATUS UMS_CDSS_CONT_getDetails(uint32_t container_number,
                                       const struct cdss_container **details)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    UMS_DECLARE_FN();

    if (details != NULL)
    {
        struct cdss_container_info *cont_info;

        cont_info = lookup_container_info(container_number);

        if (cont_info != NULL)
        {
            *details = &cont_info->config;
            ret_status = UMS_STATUS_OK;
        }
        else
        {
            UMS_LOG_ERROR(("lookup_container_info failed for %u", container_number));
        }
    }
    else
    {
        UMS_LOG_ERROR(("details is NULL"));
    }

    return ret_status;
}

uint32_t UMS_CDSS_CONT_GetRegisteredId(const UMS_String cont_id_str)
{
    uint32_t reg_cont_id = UMS_CDS_INVALID_CONTAINER_ID;
    SYSTEMUTIL_HASH_Node_t node;
    struct cdss_container_info *cont_info;
    UMS_DECLARE_FN();

    node = SYSTEMUTIL_HASH_Lookup(f_cont_id_str_hash_tbl, cont_id_str);

    if (node != NULL)
    {
        cont_info = SYSTEMUTIL_HASH_NodeGet(node);

        if (cont_info != NULL)
        {
            reg_cont_id = cont_info->cont_id;
        }
        else
        {
            UMS_LOG_ERROR(("NULL cont_info"));
        }
    }

    return reg_cont_id;
}

SYSTEM_STATUS UMS_CDSS_CONT_findChildren(uint32_t container_number,
                                         uint32_t **child_list,
                                         uint32_t *child_list_len)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    struct cdss_container_info *cont_info;
    UMS_DECLARE_FN();

    cont_info = lookup_container_info(container_number);

    if (cont_info != NULL)
    {
        if (cont_info->children == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
        {
            if (child_list != NULL)
            {
                *child_list = NULL;
            }
            *child_list_len = 0u;
            ret_status = UMS_STATUS_OK;
        }
        else
        {
            struct child_list_info list;

            if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Count(cont_info->children,
                                                           &list.child_list_len)))
            {
                if (child_list == NULL)
                {
                    *child_list_len = list.child_list_len;
                    ret_status = UMS_STATUS_OK;
                }
                else
                {
                    list.child_list = UMS_SV_calloc((size_t)list.child_list_len,
                                                     sizeof(*(list.child_list)));

                    if (list.child_list != NULL)
                    {
                        list.child_list_idx = 0u;

                        if (SYSTEM_STATUS_IS_OK(
                                SYSTEMUTIL_DLIST_Process(cont_info->children,
                                                         &list,
                                                         add_to_child_list_cb)))
                        {
                            if (list.child_list_len == list.child_list_idx)
                            {
                                *child_list = list.child_list;
                                *child_list_len = list.child_list_len;
                                ret_status = UMS_STATUS_OK;
                            }
                            else
                            {
                                (void)UMS_SV_free(list.child_list);
                                UMS_LOG_ERROR(("Child list processing failed"));
                            }
                        }
                        else
                        {
                            (void)UMS_SV_free(list.child_list);
                            UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_Process failed"));
                        }
                    }
                    else
                    {
                        UMS_LOG_ERROR(("UMS_SV_calloc failed"));
                    }
                }
            }
            else
            {
                UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_Count failed"));
            }
        }
    }
    else
    {
        UMS_LOG_ERROR(("Invalid container id %u", container_number));
    }

    return ret_status;
}

void UMS_CDSS_CONT_UpdateEventedCUID(uint32_t container_number,
                                     uint32_t container_uid)
{
    struct cdss_container_info *cont_info;
    UMS_DECLARE_FN();

    cont_info = lookup_container_info(container_number);

    if (cont_info != NULL)
    {
        cont_info->cuid_event.cuid = container_uid;
        cont_info->cuid_event.sent = false;
    }
    else
    {
        UMS_LOG_ERROR(("Invalid container id %u", container_number));
    }
}

