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
 *
 * File :        ums_prop_conv.c
 * Description : UMS property conversion helper functions
 */

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_hash.h"

#include "ums_common.h"
#include "ums_diag.h"
#include "ums_mem.h"
#include "ums_context.h"
#include "ums_bit_array.h"
#include "ums_build_cfg.h"
#include "ustring.h"

#include "ums_prop_conv.h"



/*********************/
/* Local definitions */
/*********************/

/** Terminating conditions for UPnP property strings
 * 1. NULL character (0x0)
 * 2. space character (0x20)
 * 3. comma character (0x2C)
 * 4. new line character (0x0A)
 * 5. carriage return character (0x0D)
 * 6. vertical tab character (0x0B)
 * 7. horizontal tab character (0x09)
 * 8. Form feed character (0x0C)
 */
#define IS_STRING_TERMINATOR(str)   (((str) == '\0') || ((str) == ' ')  || \
                                     ((str) == ',')  || ((str) == '\n') || \
                                     ((str) == '\r') || ((str) == '\v') || \
                                     ((str) == '\t') || ((str) == '\f'))

/***************/
/* Local types */
/***************/

/** Contains details of property registered via UMS_PROP_RegisterProp().
 *  \e cds_prop is true for a CDS property, false for SRS property.
 *  \e key is the key used in the hash tables and is of the form qname@qattr.
 *  \e parent_ums_prop_id - for independent properties this will be set to its
 *   own ums prop id. For dependent properties this will be set to its parent's
 *   ums prop id.
 *  \e priv - private data associated with the property.
 */
struct ums_prop_entry
{
    bool cds_prop;
    const UMS_String upnp_prop_qname;
    const UMS_String upnp_prop_qattr;
    UMS_String key;
    uint32_t ums_prop_id;
    uint32_t parent_ums_prop_id;
    void *priv;
};

/** Store information about a Property Group property.
 *
 * For independent property with no children
 * - parent_prop_id = its own UMS property id
 * - last_child_prop_id = UMS_PROP_UNDEFINED_ID
 * - req_child_props = NULL
 *
 * For independent property with children
 * - parent_prop_id = its own UMS property id
 * - last_child_prop_id = UMS property id of last child
 * - req_child_props - bit array of required child properties.
 *
 * As parent property and its children must be registered sequentially their
 * property ids are in the range, parent's property id to last_child_prop_id.
 *
 * For dependent property
 * - parent_prop_id = its parent's UMS property id
 * - last_child_prop_id = UMS_PROP_UNDEFINED_ID
 * - req_child_props = NULL
 *
 *
 */
struct ums_pg_prop
{
    void *priv; /* !< pivate data associated with property */
    uint32_t parent_prop_id; /* !< parent property id */
    uint32_t last_child_prop_id; /* !< last child property id */
    struct bit_array *req_child_props; /* !< bitarray of required properties */
};

/** Contains details of a Property Group.
 *
 *  pg_props is an array of pointers to properties indexed by ums property id.
 *  If an entry is NULL then this means that the property is not part of the
 *  property group.
 */
struct ums_pg_entry
{
    struct ums_pg_prop **pg_props; /*!< Array of pointers to properties in this PG */
    uint32_t max_prop_id; /*!< Maximum property id in this PG */
    struct bit_array *required_props; /*!< The required independent properties */
    void *priv; /*!< Private data associated with this PG */
    ums_prop_FreePriv free_pg_priv_cb; /*!< Callback function to free PG's priv */
    ums_prop_FreePriv free_prop_priv_cb; /*!< Callback function to free prop's priv */
};

/*******************/
/* Local variables */
/*******************/

/** Context for use with hash tables */
static SYSTEMUTIL_CTX_Context f_UMS_Context;

/** Table containing all CDS properties registered via UMS_PROP_RegisterProp() */
static struct ums_prop_entry *f_prop_table = NULL;

/** Hash table used to detect that duplicate properties are not being registered */
static SYSTEMUTIL_HASH_Table_t f_prop_hash_tbl = SYSTEMUTIL_HASH_TABLE_ILLEGAL_VALUE;

/** The UMS prop id to be used for the next registered property  */
static uint32_t f_next_ums_prop_id = 0u;

/** Property group table array */
static struct ums_pg_entry *f_pg_table = NULL;

/** Number of entries in property group table */
static uint32_t f_num_pg = 0u;

/** Bit array of sortable properties in terms of UMS property id */
struct bit_array *f_sortable_props = NULL;

/** Bit array of searchable properties in terms of UMS property id */
struct bit_array *f_searchable_props = NULL;


/***********************/
/* DEBUG ONLY FUNCTION */
/***********************/

#ifdef UMS_EXTRA_DEBUG

char *UMS_PROP_DbgGetPropStr(uint32_t ums_prop_id);

/** Converts property to corresponding string.
 *
 *  @param[in] ums_prop_id - ums property id.
 *  @return property string or NULL if failure.
 */
char *UMS_PROP_DbgGetPropStr(uint32_t ums_prop_id)
{
    static char buffer[100];

    const UMS_String prop_qname;
    const UMS_String prop_qattr;
    char *ret_str = NULL;
    UMS_DECLARE_FN();

    if (UMS_PROP_UmsPropToUpnp(ums_prop_id,
                               &prop_qname,
                               &prop_qattr) == UMS_STATUS_OK)
    {
        if (prop_qattr == NULL)
        {
            snprintf(buffer, sizeof(buffer), "%s ", prop_qname);
        }
        else
        {
            snprintf(buffer, sizeof(buffer), "%s@%s ", prop_qname, prop_qattr);
        }
        ret_str = buffer;
    }
    else
    {
        UMS_LOG_ERROR(("UMS_PROP_UmsPropToUpnp failed for prop %u", ums_prop_id));
    }

    return ret_str;
}
#endif /* UMS_EXTRA_DEBUG */

/*******************/
/* Local functions */
/*******************/


/** Hash table node key comparison function for UPnP property strings
 *
 * To allow UPnP properties to be passed in directly from CDS filter
 * and sort criteria, the implementation allows a variety of
 * whitespace to terminate the property string.
 *
 * Note that all the whitespace character values are in the range 0x0
 * to 0x2F, so terminated strings will compare less than
 * non-terminated strings.
 *
 * @param[in] key1 - string key1
 *
 * @param[in] key2 - string key2
 *
 * @retval integer less than 0 if \p key1 is less that \p key2.
 * @retval integer equal to 0 if \p key1 is equal to \p key2.
 * @retval integer greater than 0 if \p key1 is greater that \p key2.
 */
static int32_t StringCompareMethod(const void *key1, const void *key2)
{
    const char *str1 = key1;
    const char *str2 = key2;
    int32_t res;

    int i = 0;

    while (true)
    {
        /* Has string 1 terminated? */
        if (IS_STRING_TERMINATOR(str1[i]))
        {
            /* Has string 2 terminated? */
            if (IS_STRING_TERMINATOR(str2[i]))
            {
                /* Both strings terminated. Even if the termination
                 * characters are different, the strings should
                 * compare the same.
                 */
                res = 0;
                break;
            }
            res = (int32_t)str1[i] - (int32_t)str2[i];
            break;
        }

        if (str1[i] == str2[i]) /* Non termination character and they
                                 * are both the same */
        {
            i++;
        }
        else
        {
            res = (int32_t)str1[i] - (int32_t)str2[i];
            break;
        }
    }
    return res;
}

/** Hash table key generation for UPnP property strings
 *
 * @param[in] key - string from which the hash is calculated
 *
 * @retval hash_key
 */
static SYSTEMUTIL_HASH_HashValue_t StringKeyComputationMethod(const void *key)
{
    static const uint32_t randbox[] = {
        0x49848f1bU, 0xe6255dbaU, 0x36da5bdcU, 0x47bf94e9U,
        0x8cbcce22U, 0x559fc06aU, 0xd268f536U, 0xe10af79aU,
        0xc1af4d69U, 0x1d2917b5U, 0xec4c304dU, 0x9ee5016cU,
        0x69232f74U, 0xfead7bb3U, 0xe9089ab6U, 0xf012f6aeU,
    };

    const uint8_t *str = key;
    uint32_t acc = 0u;

    while ((*str) && (!IS_STRING_TERMINATOR((char)*str)))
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

/** This generates the key that will be used to insert the property into a
 *  hash table.
 *
 *  @param[in] upnp_prop_qname - qualified UPnP property name e.g. dc:title.
 *  @param[in] upnp_prop_qattr - qualified attribute name.
 *  @return key
 */
static UMS_String generate_key(const UMS_String upnp_prop_qname,
                               const UMS_String upnp_prop_qattr)
{
    size_t len = 0u;
    UMS_String key = NULL;

    len += ustrlen(upnp_prop_qname);

    if (upnp_prop_qattr != NULL)
    {
        /* include space for '@' */
        len += ustrlen(upnp_prop_qattr) + 1u;
    }

    if (len > 0u)
    {
        /* include space for terminator */
        key = UMS_SV_alloc(len + 1u);
        if (key != NULL)
        {
            key[0] = 0u;

            if (upnp_prop_qname != NULL)
            {
                (void)ustrcat(key, upnp_prop_qname);
            }
            if (upnp_prop_qattr != NULL)
            {
                (void) ucstrcat(key, "@");
                (void) ustrcat(key, upnp_prop_qattr);
            }
        }
    }

    return key;
}

/** Construct a hash node and insert into hash table.
 *
 * @param[in] record - data to add to hash.
 * @param[in] table - hash table to add to.
 * @param[in] key - hash key to use.
 * @retval #UMS_STATUS_OK - Node correctly inserted.
 * @retval #UMS_STATUS_FAILED - Failure to initialise create/insert node.
 * @retval #UMS_STATUS_PROP_EXISTS - Property already in hash table
 */
static SYSTEM_STATUS hash_build_and_insert_node(const void *record,
                                                SYSTEMUTIL_HASH_Table_t table,
                                                const void *key)
{
    SYSTEMUTIL_HASH_Node_t hnode = NULL;
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    UMS_DECLARE_FN();

    /* Check we don't already have the key in the hash. */
    hnode = SYSTEMUTIL_HASH_Lookup(table, key);

    if (hnode != NULL)
    {
        status = UMS_STATUS_PROP_EXISTS;
        UMS_LOG_ERROR(("%s property already exists", key));
    }
    else
    {
        SYSTEM_STATUS hstatus;

        hstatus = SYSTEMUTIL_HASH_NodeCreate(&hnode, f_UMS_Context,
                                             (void *)record);
        if (hstatus == SYSTEMUTIL_STATUS_OK)
        {
            hstatus = SYSTEMUTIL_HASH_Insert(table, hnode, key);
            if (hstatus != SYSTEMUTIL_STATUS_OK)
            {
                UMS_LOG_ERROR(("SYSTEMUTIL_HASH_Insert failed %d", hstatus));
                (void)SYSTEMUTIL_HASH_NodeDestroy(hnode);
            }
            else
            {
                status = UMS_STATUS_OK;
            }
        }
        else
        {
            UMS_LOG_ERROR(("SYSTEMUTIL_HASH_NodeCreate failed %d", hstatus));
        }
    }

    return status;
}


/** @brief Returns the Parent Group property record for the specified property.
 *
 *  @param[in] pg_id - property group id.
 *  @param[in] ums_prop_id - UMS property id.
 *  @return Parent Group property record else NULL if \p pg_id or \p ums_prop_id
 *                 are invalid.
 */
static struct ums_pg_prop *GetPgPropRec(uint32_t pg_id,
                                        uint32_t ums_prop_id)
{
    struct ums_pg_prop *pg_prop = NULL;

    if (UMS_PROP_PgIsValidPg(pg_id))
    {
        if (ums_prop_id < UMS_BCFG_MaxNumProps())
        {
            pg_prop = f_pg_table[pg_id].pg_props[ums_prop_id];
        }
    }

    return pg_prop;
}


/**********************/
/* Exported functions */
/**********************/


SYSTEM_STATUS UMS_PROP_Init(void)
{
    SYSTEM_STATUS ret_status;
    bool ctx_init = false;
    UMS_DECLARE_FN();

    ret_status = UMS_ctxGet(&f_UMS_Context);

    if (ret_status == UMS_STATUS_OK)
    {
        ctx_init = true;
    }

    if (ret_status == UMS_STATUS_OK)
    {
        f_prop_table = UMS_SV_calloc((size_t)UMS_BCFG_MaxNumProps(),
                                     sizeof(*f_prop_table));

        if (f_prop_table == NULL)
        {
            UMS_LOG_FATAL(("UMS_SV_calloc failed"));
            ret_status = UMS_STATUS_FAILED;
        }
    }

    if (ret_status == UMS_STATUS_OK)
    {
        if (SYSTEMUTIL_HASH_Create(&f_prop_hash_tbl,
                                   f_UMS_Context,
                                   UMS_BCFG_MaxNumProps(),
                                   StringCompareMethod,
                                   StringKeyComputationMethod)
                                   != SYSTEMUTIL_STATUS_OK)
        {
            UMS_LOG_FATAL(("SYSTEMUTIL_HASH_Create failed"));
            ret_status = UMS_STATUS_FAILED;
        }
    }

    if (ret_status == UMS_STATUS_OK)
    {
        f_sortable_props = UMS_BITARRAY_Alloc(UMS_PROP_GetMaxUmsPropId());

        if (f_sortable_props == NULL)
        {
            UMS_LOG_FATAL(("UMS_BITARRAY_Alloc failed"));
            ret_status = UMS_STATUS_FAILED;
        }
    }

    if (ret_status == UMS_STATUS_OK)
    {
        f_searchable_props = UMS_BITARRAY_Alloc(UMS_PROP_GetMaxUmsPropId());

        if (f_searchable_props == NULL)
        {
            UMS_LOG_FATAL(("UMS_BITARRAY_Alloc failed"));
            ret_status = UMS_STATUS_FAILED;
        }
    }

    if (ret_status != UMS_STATUS_OK)
    {
        if (f_prop_hash_tbl != SYSTEMUTIL_HASH_TABLE_ILLEGAL_VALUE)
        {
            (void)SYSTEMUTIL_HASH_Destroy(f_prop_hash_tbl);
        }

        if (f_prop_table != NULL)
        {
            (void)UMS_SV_free(f_prop_table);
        }

        if (f_sortable_props != NULL)
        {
            UMS_BITARRAY_Free(f_sortable_props);
        }

        if (f_searchable_props != NULL)
        {
            UMS_BITARRAY_Free(f_searchable_props);
        }

        if (ctx_init)
        {
            UMS_ctxRelease();
        }
    }

    return ret_status;
}


SYSTEM_STATUS UMS_PROP_Term(void)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;
    UMS_DECLARE_FN();

    if (f_sortable_props != NULL)
    {
        UMS_BITARRAY_Free(f_sortable_props);
        f_sortable_props = NULL;
    }

    if (f_searchable_props != NULL)
    {
        UMS_BITARRAY_Free(f_searchable_props);
        f_searchable_props = NULL;
    }

    /* Free Property group tables */
    if (f_pg_table != NULL)
    {
        uint32_t i;

        for (i = 0u; i < f_num_pg; i++)
        {
            (void)UMS_PROP_DestroyPG(i);
        }

        (void)UMS_SV_free(f_pg_table);
        f_pg_table = NULL;
        f_num_pg = 0u;
    }

    /* Free UMS property table */
    if (f_prop_table != NULL)
    {
        uint32_t i;

        for (i = 0u; i <= UMS_PROP_GetMaxUmsPropId(); i++)
        {
            if (f_prop_table[i].key != NULL)
            {
                (void)UMS_SV_free(f_prop_table[i].key);
            }
        }

        (void)UMS_SV_free(f_prop_table);
        f_prop_table = NULL;
        f_next_ums_prop_id = 0u;
    }

    if (f_prop_hash_tbl != SYSTEMUTIL_HASH_TABLE_ILLEGAL_VALUE)
    {
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_RemoveAndDestroyNodes(f_prop_hash_tbl)))
        {
            ret_status = UMS_STATUS_FAILED;
        }

        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_Destroy(f_prop_hash_tbl)))
        {
            ret_status = UMS_STATUS_FAILED;
        }

        f_prop_hash_tbl = SYSTEMUTIL_HASH_TABLE_ILLEGAL_VALUE;
    }

    UMS_ctxRelease();

    return ret_status;
}


SYSTEM_STATUS UMS_PROP_RegisterProp(const UMS_String upnp_prop_qname,
                                    const UMS_String upnp_prop_qattr,
                                    bool cds_prop,
                                    bool sortable,
                                    bool searchable,
                                    void *priv,
                                    uint32_t *ums_prop_id)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_OK;
    uint32_t new_prop_id;
    UMS_DECLARE_FN();

    new_prop_id = f_next_ums_prop_id;

    /* Check property table isn't full.
     *
     * Also the two required CDS properties must be registered first. dc:title
     * must be registered first then upnp:class. This is to ensure that the
     * UMS client always registers the required CDS properties.
     */
    if (new_prop_id == UMS_BCFG_MaxNumProps())
    {
        UMS_LOG_ERROR(("Property table full"));
        ret_status = UMS_STATUS_FAILED;
    }
    else
    {
        bool add_property = true;
        UMS_String key;
        SYSTEMUTIL_HASH_Node_t hnode = NULL;

        /* has this property already been registered? If so then return existing
         * ums property id.
         */
        key = generate_key(upnp_prop_qname, upnp_prop_qattr);

        if (key == NULL)
        {
            UMS_LOG_ERROR(("Failed to generate key"));
            ret_status = UMS_STATUS_FAILED;
        }
        else
        {
            hnode = SYSTEMUTIL_HASH_Lookup(f_prop_hash_tbl, key);

            if (hnode != NULL)
            {
                struct ums_prop_entry *prop;

                prop = SYSTEMUTIL_HASH_NodeGet(hnode);
                if (prop != NULL)
                {
                    *ums_prop_id = prop->ums_prop_id;
                    add_property = false;
                    (void)UMS_SV_free(key);
                }
                else
                {
                    UMS_LOG_ERROR(("Unexpected null hash table node"));
                    ret_status = UMS_STATUS_FAILED;
                }
            }
        }

        if ((ret_status == UMS_STATUS_OK) && (add_property == true))
        {
            /* we need to ensure that an independent property and its children
             * (dependent properties) are registered sequentially. */
            if (upnp_prop_qattr != NULL)
            {
                /* we're adding a child property check that it isn't the first
                 * property added as this means its parent won't have been
                 * defined. */
                if (new_prop_id == 0u)
                {
                    UMS_LOG_WARN(("Parent not registered for %s@%s",
                                   upnp_prop_qname, upnp_prop_qattr));
                    ret_status = UMS_STATUS_FAILED;
                }
                else if (ustrcmp(
                            upnp_prop_qname,
                            f_prop_table[new_prop_id - 1u].upnp_prop_qname) != 0)
                {
                    UMS_LOG_WARN(("Parent and child props not added sequentially : %s@%s",
                                   upnp_prop_qname, upnp_prop_qattr));
                    ret_status = UMS_STATUS_FAILED;
                }
                else
                {
                    /* OK to add property */
                }
            }

            if (ret_status == UMS_STATUS_OK)
            {
                /* add new property to hash table.
                 */
                f_prop_table[new_prop_id].key = key;

                ret_status =  hash_build_and_insert_node(&f_prop_table[new_prop_id],
                                                         f_prop_hash_tbl,
                                                         f_prop_table[new_prop_id].key);

                if (ret_status != UMS_STATUS_OK)
                {
                    UMS_LOG_ERROR(("Failed to insert prop %s into hash table",
                                    f_prop_table[new_prop_id].key));
                    f_prop_table[new_prop_id].key = NULL;
                }
                else
                {
                    f_prop_table[new_prop_id].cds_prop = cds_prop;
                    f_prop_table[new_prop_id].upnp_prop_qname = upnp_prop_qname;
                    f_prop_table[new_prop_id].upnp_prop_qattr = upnp_prop_qattr;
                    f_prop_table[new_prop_id].ums_prop_id = new_prop_id;
                    f_prop_table[new_prop_id].priv = priv;

                    if (upnp_prop_qattr == NULL)
                    {
                        /* This is an independent property */
                        f_prop_table[new_prop_id].parent_ums_prop_id = new_prop_id;
                    }
                    else
                    {
                        /* This is a dependent property. We've previously checked
                         * that the properties are added sequentially so we can
                         * just set the parent to the previous entry's parent.
                         */
                        f_prop_table[new_prop_id].parent_ums_prop_id =
                            f_prop_table[new_prop_id - 1u].parent_ums_prop_id;
                    }

                    /* Currently searching and sorting only apply to CDS properties */
                    if (cds_prop == true)
                    {
                        if (searchable)
                        {
                            UMS_BITARRAY_SetBit(f_searchable_props, new_prop_id);
                        }
                        if (sortable)
                        {
                            UMS_BITARRAY_SetBit(f_sortable_props, new_prop_id);
                        }
                    }
                    *ums_prop_id = new_prop_id;
                    f_next_ums_prop_id++;

                    UMS_LOG_DBG(("Registered prop %s cds_prop %u sortable %u"
                                 "searchable %u ums_prop_id %u",
                                 UMS_PROP_DbgGetPropStr(*ums_prop_id),cds_prop,
                                 sortable, searchable, *ums_prop_id));
                }
            }
        }

        if ((ret_status != UMS_STATUS_OK) && (key != NULL))
        {
            (void)UMS_SV_free(key);
        }
    }

    return ret_status;
}


uint32_t UMS_PROP_GetMaxUmsPropId(void)
{
    uint32_t max_ums_prop_id = UMS_BCFG_MaxNumProps() - 1u;

    return max_ums_prop_id;
}

bool UMS_PROP_IsValidUmsPropId(uint32_t ums_prop_id)
{
    bool valid_prop_id;

    valid_prop_id = ((ums_prop_id != UMS_PROP_UNDEFINED_ID) &&
                     (ums_prop_id < f_next_ums_prop_id));

    return valid_prop_id;
}

uint32_t UMS_PROP_GetNumRegProps(void)
{
    /* Ums property ids start at 0 and increment each time one is registered so
     * number of registered properties will be equal to f_next_ums_prop_id */
    return f_next_ums_prop_id;
}

uint32_t UMS_PROP_GetMaxRegUmsPropId(void)
{
    uint32_t max_prop_id = 0u;

    if (f_next_ums_prop_id > 0u)
    {
        max_prop_id = f_next_ums_prop_id - 1u;
    }

    return max_prop_id;
}

SYSTEM_STATUS UMS_PROP_CreatePG(void *priv,
                                ums_prop_FreePriv free_pg_priv_cb,
                                ums_prop_FreePriv free_prop_priv_cb,
                                uint32_t *pg_id)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    uint32_t new_pg_id;
    struct ums_pg_entry *new_pg_table;
    UMS_DECLARE_FN();

    /* PG id corresponds to table index for quick look up */
    new_pg_id = f_num_pg;

    /* Allocate space for extra entry */
    new_pg_table = UMS_SV_realloc(
                        f_pg_table,
                        sizeof(*f_pg_table) * (size_t)(f_num_pg + 1u));

    if (new_pg_table == NULL)
    {
        UMS_LOG_ERROR(("UMS_SV_realloc failed\n"));
    }
    else
    {
        struct ums_pg_entry *new_pg_entry = &new_pg_table[new_pg_id];

        f_pg_table = new_pg_table;

        new_pg_entry->max_prop_id = UMS_PROP_UNDEFINED_ID;
        new_pg_entry->priv = priv;
        new_pg_entry->free_pg_priv_cb = free_pg_priv_cb;
        new_pg_entry->free_prop_priv_cb = free_prop_priv_cb;

        new_pg_entry->pg_props =
            UMS_SV_calloc((size_t)UMS_BCFG_MaxNumProps(),
                          sizeof(*(new_pg_entry->pg_props)));

        if (new_pg_entry->pg_props == NULL)
        {
            UMS_LOG_ERROR(("Calloc failed\n"));
        }
        else
        {
            new_pg_entry->required_props =
                UMS_BITARRAY_Alloc(UMS_PROP_GetMaxUmsPropId());

            if (new_pg_entry->required_props != NULL)
            {
                UMS_LOG_DBG(("PG %u created", new_pg_id));
                f_num_pg++;
                *pg_id = new_pg_id;
                ret_status = UMS_STATUS_OK;
            }
            else
            {
                UMS_LOG_ERROR(("UMS_BITARRAY_Alloc failed"));
            }

            if (ret_status != UMS_STATUS_OK)
            {
                if (new_pg_entry->required_props != NULL)
                {
                    (void)UMS_BITARRAY_Free(new_pg_entry->required_props);
                }
            }
        }

        if (ret_status != UMS_STATUS_OK)
        {
            if (new_pg_entry->pg_props != NULL)
            {
                (void)UMS_SV_free(new_pg_entry->pg_props);
            }

            /* we now need to realloc to free the extra memory we allocated */
            new_pg_table = UMS_SV_realloc(
                            f_pg_table,
                            sizeof(*f_pg_table) * (size_t)(f_num_pg));

            if (new_pg_table == NULL)
            {
                UMS_LOG_ERROR(("UMS_SV_realloc failed\n"));
            }
            else
            {
                f_pg_table = new_pg_table;
            }
        }
    }

    return ret_status;
}

bool UMS_PROP_PgIsValidPg(uint32_t pg_id)
{
    bool valid_pg = (pg_id < f_num_pg);

    return valid_pg;
}

SYSTEM_STATUS UMS_PROP_DestroyPG(uint32_t pg_id)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_INVALID_PARAMETER;
    uint32_t idx;
    struct ums_pg_entry *pg;
    UMS_DECLARE_FN();

    if (UMS_PROP_PgIsValidPg(pg_id))
    {
        ret_status = UMS_STATUS_OK;

        pg = &f_pg_table[pg_id];

        /* free properties etc. in PG */
        if (pg->pg_props != NULL)
        {
            for (idx = 0u; idx < UMS_BCFG_MaxNumProps(); idx++)
            {
                if (pg->pg_props[idx] != NULL)
                {
                    if (pg->pg_props[idx]->req_child_props != NULL)
                    {
                        UMS_BITARRAY_Free(pg->pg_props[idx]->req_child_props);
                    }

                    if ((pg->pg_props[idx]->priv != NULL) &&
                        (pg->free_prop_priv_cb != NULL))
                    {
                        pg->free_prop_priv_cb(pg->pg_props[idx]->priv);
                    }
                    (void)UMS_SV_free(pg->pg_props[idx]);
                }
            }
            (void)UMS_SV_free(pg->pg_props);
            pg->pg_props = NULL;
        }

        /* free any private data */
        if ((pg->priv != NULL) && (pg->free_pg_priv_cb != NULL))
        {
            pg->free_pg_priv_cb(pg->priv);
            pg->priv = NULL;
        }

        if (pg->required_props != NULL)
        {
            UMS_BITARRAY_Free(pg->required_props);
            pg->required_props = NULL;
        }
    }

    return ret_status;
}

uint32_t UMS_PROP_GetNumPgIds(void)
{
    return f_num_pg;
}

SYSTEM_STATUS UMS_PROP_AddPropToPG(uint32_t pg_id,
                                   uint32_t ums_prop_id,
                                   bool required_property,
                                   void *priv)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    UMS_DECLARE_FN();

    UMS_LOG_DBG(("Adding %s prop id %u to PG %u, required=%u",
                 UMS_PROP_DbgGetPropStr(ums_prop_id), ums_prop_id, pg_id,
                                        required_property));

    if (UMS_PROP_PgIsValidPg(pg_id) == false)
    {
        UMS_LOG_ERROR(("Invalid pg_id %u", pg_id));
    }
    else if (UMS_PROP_IsValidUmsPropId(ums_prop_id) == false)
    {
        UMS_LOG_ERROR(("Invalid ums_prop_id %u", ums_prop_id));
    }
    else if (f_pg_table[pg_id].pg_props[ums_prop_id] != NULL)
    {
        ret_status = UMS_STATUS_PROP_EXISTS;
        UMS_LOG_ERROR(("Prop %u already registered with PG %u", ums_prop_id, pg_id));
    }
    else
    {
        struct ums_pg_prop *new_pg_prop;
        struct ums_pg_entry *pg = &f_pg_table[pg_id];

        /* allocate new entry for property */
        new_pg_prop = UMS_SV_alloc(sizeof(*new_pg_prop));

        if (new_pg_prop == NULL)
        {
            UMS_LOG_ERROR(("UMS_SV_alloc failed"));
        }
        else
        {
            SYSTEM_STATUS st = UMS_STATUS_OK;

            /* is this a dependent property? */
            if (f_prop_table[ums_prop_id].upnp_prop_qattr != NULL)
            {
                uint32_t parent_prop_id;
                struct ums_pg_prop *parent_prop;

                parent_prop_id = f_prop_table[ums_prop_id].parent_ums_prop_id;
                parent_prop = pg->pg_props[parent_prop_id];

                /* if a dependent property is being added we need to check that its
                 * parent has already been added to the property group.
                 */
                if (parent_prop == NULL)
                {
                    st = UMS_STATUS_FAILED;
                    UMS_LOG_WARN(("Parent not registered for prop %u",ums_prop_id));
                }
                else
                {
                    new_pg_prop->parent_prop_id = parent_prop_id;
                    new_pg_prop->last_child_prop_id = UMS_PROP_UNDEFINED_ID;
                    new_pg_prop->req_child_props = NULL;

                    /* once the parent has been added the children can be added
                     * in any order, so see if the last child needs updating */
                    if ((parent_prop->last_child_prop_id == UMS_PROP_UNDEFINED_ID) ||
                        (ums_prop_id > parent_prop->last_child_prop_id))
                    {
                        parent_prop->last_child_prop_id = ums_prop_id;
                    }

                    /* update required child properties of parent */
                    if (required_property == true)
                    {
                        /* allocate bit_array if not already allocated */
                        if (parent_prop->req_child_props == NULL)
                        {
                            parent_prop->req_child_props =
                                UMS_BITARRAY_Alloc(UMS_PROP_GetMaxUmsPropId());
                        }

                        if (parent_prop->req_child_props != NULL)
                        {
                            UMS_BITARRAY_SetBit(parent_prop->req_child_props,
                                                ums_prop_id);
                        }
                        else
                        {
                            UMS_LOG_ERROR(("UMS_BITARRAY_Alloc failed"));
                            st = UMS_STATUS_FAILED;
                        }
                    }
                }
            }
            else
            {
                /* this is an independent property so record if this is a
                 * required property.
                 */
                if (required_property)
                {
                    UMS_BITARRAY_SetBit(pg->required_props, ums_prop_id);
                }

                new_pg_prop->parent_prop_id = ums_prop_id;
                new_pg_prop->last_child_prop_id = UMS_PROP_UNDEFINED_ID;
                new_pg_prop->req_child_props = NULL;
            }

            if (st == UMS_STATUS_OK)
            {
                new_pg_prop->priv = priv;
                /* add new property to PG */
                pg->pg_props[ums_prop_id] = new_pg_prop;

                if ((pg->max_prop_id == UMS_PROP_UNDEFINED_ID) ||
                    (ums_prop_id > pg->max_prop_id))
                {
                    pg->max_prop_id = ums_prop_id;
                }

                ret_status = UMS_STATUS_OK;
            }

            if (ret_status != UMS_STATUS_OK)
            {
                (void)UMS_SV_free(new_pg_prop);
            }
        }
    }

    return ret_status;
}

SYSTEM_STATUS UMS_PROP_PgGetPriv(uint32_t pg_id, void **priv)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_INVALID_PARAMETER;
    UMS_DECLARE_FN();

    if (UMS_PROP_PgIsValidPg(pg_id))
    {
        *priv = f_pg_table[pg_id].priv;
        ret_status = UMS_STATUS_OK;
    }
    else
    {
        UMS_LOG_ERROR(("Invalid Prop Group %d", pg_id));
    }

    return ret_status;
}

uint32_t UMS_PROP_PgGetMaxPropId(uint32_t pg_id)
{
    uint32_t max_ums_prop_id = UMS_PROP_UNDEFINED_ID;
    UMS_DECLARE_FN();

    if (UMS_PROP_PgIsValidPg(pg_id))
    {
        max_ums_prop_id = f_pg_table[pg_id].max_prop_id;
    }
    else
    {
        UMS_LOG_ERROR(("Invalid Prop Group %d", pg_id));
    }

    return max_ums_prop_id;
}

SYSTEM_STATUS UMS_PROP_PgIsPgProp(uint32_t pg_id,
                                  uint32_t ums_prop_id,
                                  bool *is_pg_prop)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_INVALID_PARAMETER;
    UMS_DECLARE_FN();

    if (UMS_PROP_PgIsValidPg(pg_id))
    {
        if (f_pg_table[pg_id].pg_props[ums_prop_id] == NULL)
        {
            *is_pg_prop = false;
        }
        else
        {
            *is_pg_prop = true;
        }
        ret_status = UMS_STATUS_OK;
    }
    else
    {
        UMS_LOG_ERROR(("Invalid Prop Group %d", pg_id));
    }

    return ret_status;
}

SYSTEM_STATUS UMS_PROP_UmsPropToUpnp(uint32_t ums_prop_id,
                                     const UMS_String *prop_qname,
                                     const UMS_String *prop_qattr)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;

    if (UMS_PROP_IsValidUmsPropId(ums_prop_id))
    {
        *prop_qname = f_prop_table[ums_prop_id].upnp_prop_qname;
        *prop_qattr = f_prop_table[ums_prop_id].upnp_prop_qattr;
        ret_status = UMS_STATUS_OK;
    }

    return ret_status;
}

SYSTEM_STATUS UMS_PROP_UpnpToUmsProp(const UMS_String upnp_prop,
                                     uint32_t *ums_prop_id)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    SYSTEMUTIL_HASH_Node_t hnode;
    UMS_DECLARE_FN();

    hnode = SYSTEMUTIL_HASH_Lookup(f_prop_hash_tbl, upnp_prop);

    if (hnode != NULL)
    {
        struct ums_prop_entry *prop;

        prop = SYSTEMUTIL_HASH_NodeGet(hnode);
        if (prop != NULL)
        {
            *ums_prop_id = prop->ums_prop_id;
            ret_status = UMS_STATUS_OK;
        }
        else
        {
            UMS_LOG_ERROR(("Unexpected null hash table node"));
        }
    }

    return ret_status;
}

SYSTEM_STATUS UMS_PROP_CDSPrivPropToUmsProp(const void *prop_priv,
                                            uint32_t *ums_prop_id)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    uint32_t idx;

    for (idx = 0u; idx < f_next_ums_prop_id; idx++)
    {
        if ((f_prop_table[idx].cds_prop == true) &&
            (f_prop_table[idx].priv == prop_priv))
        {
            *ums_prop_id = f_prop_table[idx].ums_prop_id;
            ret_status = UMS_STATUS_OK;
            break;
        }
    }

    return ret_status;
}

SYSTEM_STATUS UMS_PROP_UmsPropToCDSPrivProp(uint32_t ums_prop_id,
                                            void **prop_priv)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;

    if ((UMS_PROP_IsValidUmsPropId(ums_prop_id) == true) &&
        (f_prop_table[ums_prop_id].cds_prop == true))
    {
        *prop_priv = f_prop_table[ums_prop_id].priv;
        ret_status = UMS_STATUS_OK;
    }

    return ret_status;
}

SYSTEM_STATUS UMS_PROP_PgGetParentProp(uint32_t pg_id,
                                       uint32_t ums_prop_id,
                                       uint32_t *parent_ums_prop_id)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    struct ums_pg_prop *pg_prop;
    UMS_DECLARE_FN();

    pg_prop = GetPgPropRec(pg_id, ums_prop_id);

    if (pg_prop != NULL)
    {
        if (pg_prop->parent_prop_id != UMS_PROP_UNDEFINED_ID)
        {
            *parent_ums_prop_id = pg_prop->parent_prop_id;
            ret_status = UMS_STATUS_OK;
        }
        else
        {
            UMS_LOG_ERROR(("Undefined parent for (%d,%d)", pg_id, ums_prop_id));
        }
    }
    else
    {
        UMS_LOG_ERROR(("No property rec for pg %d prop %d", pg_id, ums_prop_id));
    }

    return ret_status;
}


SYSTEM_STATUS UMS_PROP_PgIsParentProp(uint32_t pg_id,
                                      uint32_t ums_prop_id,
                                      bool *is_parent)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    struct ums_pg_prop *pg_prop;
    UMS_DECLARE_FN();

    pg_prop = GetPgPropRec(pg_id, ums_prop_id);

    if (pg_prop != NULL)
    {
        if (pg_prop->parent_prop_id == ums_prop_id)
        {
            *is_parent = true;
        }
        else
        {
            *is_parent = false;
        }
        ret_status = UMS_STATUS_OK;
    }
    else
    {
        UMS_LOG_ERROR(("No property rec for pg %d prop %d", pg_id, ums_prop_id));
    }

    return ret_status;
}


SYSTEM_STATUS UMS_PROP_PgGetChildProps(uint32_t pg_id,
                                       uint32_t ums_prop_id,
                                       uint32_t *first_child_prop,
                                       uint32_t *last_child_prop)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    struct ums_pg_prop *pg_prop;
    UMS_DECLARE_FN();

    pg_prop = GetPgPropRec(pg_id, ums_prop_id);

    if (pg_prop != NULL)
    {
        /* check this is an independent property */
        if (pg_prop->parent_prop_id == ums_prop_id)
        {
            /* has this got children? */
            if (pg_prop->last_child_prop_id != UMS_PROP_UNDEFINED_ID)
            {
                *first_child_prop = ums_prop_id + 1u;
                *last_child_prop = pg_prop->last_child_prop_id;
            }
            else
            {
                *first_child_prop = UMS_PROP_UNDEFINED_ID;
                *last_child_prop = UMS_PROP_UNDEFINED_ID;
            }

            ret_status = UMS_STATUS_OK;
        }
    }
    else
    {
        UMS_LOG_ERROR(("No property rec for pg %d prop %d", pg_id, ums_prop_id));
    }

    return ret_status;
}

SYSTEM_STATUS UMS_PROP_PgGetReqProps(uint32_t pg_id,
                                     const struct bit_array **required_props)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;

    if (UMS_PROP_PgIsValidPg(pg_id))
    {
        *required_props = f_pg_table[pg_id].required_props;
        ret_status = UMS_STATUS_OK;
    }

    return ret_status;
}


SYSTEM_STATUS UMS_PROP_PgGetChildReqProps(uint32_t pg_id,
                                          uint32_t ums_prop_id,
                                          const struct bit_array **required_props)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    struct ums_pg_prop *pg_prop;
    UMS_DECLARE_FN();

    pg_prop = GetPgPropRec(pg_id, ums_prop_id);

    if (pg_prop != NULL)
    {
        /* check this is an independent property */
        if (pg_prop->parent_prop_id == ums_prop_id)
        {
            *required_props = pg_prop->req_child_props;
            ret_status = UMS_STATUS_OK;
        }
    }
    else
    {
        UMS_LOG_ERROR(("No property rec for pg %d prop %d", pg_id, ums_prop_id));
    }

    return ret_status;
}


SYSTEM_STATUS UMS_PROP_PgGetPropPriv(uint32_t pg_id,
                                     uint32_t ums_prop_id,
                                     void **priv)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    struct ums_pg_prop *pg_prop;
    UMS_DECLARE_FN();

    pg_prop = GetPgPropRec(pg_id, ums_prop_id);

    if (pg_prop != NULL)
    {
        *priv = pg_prop->priv;
        ret_status= UMS_STATUS_OK;
    }
    else
    {
        UMS_LOG_ERROR(("No property rec for pg %d prop %d", pg_id, ums_prop_id));
    }

    return ret_status;
}

const struct bit_array *UMS_PROP_GetSortableProps(void)
{
    return f_sortable_props;
}


const struct bit_array *UMS_PROP_GetSearchableProps(void)
{
    return f_searchable_props;
}

