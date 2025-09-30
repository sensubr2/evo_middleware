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
 * File :        ums_cds_if.c
 * Description : This file contains the UMS CDS interfaces exposed to the
 *               UMS client to perform all the CDS related operations.
 *
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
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
#include "ssm_upnp.h"

#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_mem.h"
#include "ustring.h"
#include "ums_build_cfg.h"
#include "cds_dispatcher.h"
#include "cds_feature_list.h"
#include "ums_prop_conv.h"
#include "ums_upnp_err.h"
#include "ums_generic_actions.h"
#include "ums_cds_callbacks.h"
#include "ums_cds.h"
#include "ums_cds_srs.h"
#include "ums_update_data.h"
#include "cds.h"
#include "cds_scp.h"

#ifdef UMS_PRJ_USE_TRANSFORMS
#include "ums_tfm.h"
#include "cds_transforms.h"
#endif /* UMS_PRJ_USE_TRANSFORMS */

/*****************/
/* Local defines */
/*****************/

/* prefix for vendor (proprietary) actions and state variables */
#define VENDOR_PREFIX "X_NDS_"
#define VENDOR_PREFIX_LEN 6u

/*******************/
/* Local variables */
/*******************/

static bool f_cds_init = false;
static bool f_cds_started = false;

/**********************/
/* Local functions */
/**********************/

/** Converts the property to the corresponding UMS property equivalent
 *  Also checks whether the property is searchable or not and conversion is done
 *  only if it is searchable.
 *
 * @param[in] property  - The CDS property string
 *
 * @return Equivalent UMS property id or UMS_PROP_UNDEFINED_ID if conversion failed.
 *
 */
static uint32_t ConvertScpPropToUmsPropId(const UMS_String property)
{
    uint32_t ums_prop_id = UMS_PROP_UNDEFINED_ID;
    const struct bit_array *search_caps = NULL;

    UMS_DECLARE_FN();

    if (NULL == property)
    {
        UMS_LOG_ERROR(("NULL property passed !!!"));
    }
    else if (UMS_PROP_UpnpToUmsProp(property, &ums_prop_id) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("Failed to convert %s to ums prop id", property));
    }
    else if (ums_prop_id == UMS_PROP_UNDEFINED_ID)
    {
        UMS_LOG_ERROR(("Failed to convert %s to ums prop id", property));
    }
    else
    {
        search_caps = UMS_PROP_GetSearchableProps();

        if (UMS_BITARRAY_CheckBit(search_caps, ums_prop_id) == false)
        {
            ums_prop_id = UMS_PROP_UNDEFINED_ID;
            UMS_LOG_ERROR(("Property %s is not searchable", property));
        }
    }

    return ums_prop_id;
}

/** Registers a property with a property group. Common function used to register
 *  properties for both container and item types.
 *
 *  @param[in] pg_id - id of property group.
 *  @param[in] ums_prop_id - identifies property to be registered.
 *  @param[in] required_property - true if this property should always be added
 *             in the XML response.
 *  @param[in] client_prop_id - used to identify registered property in
 *             #UMS_CDS_PropertyCbs.
 *  @param[in] property_cbs - callbacks that should be used by UMS to read, write
 *             and delete a property.
 *
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_PROP_EXISTS
 */
static SYSTEM_STATUS RegisterPgProperty(uint32_t pg_id,
                                        uint32_t ums_prop_id,
                                        bool required_property,
                                        void *client_prop_id,
                                        const struct UMS_CDS_PropertyCbs *property_cbs)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_FAILED;
    struct ums_property *prop_priv;
    UMS_DECLARE_FN();

    prop_priv = UMS_SV_alloc(sizeof(*prop_priv));

    if (prop_priv == NULL)
    {
        UMS_LOG_ERROR(("UMS_SV_alloc failed"));
    }
    else
    {
        bool register_prop = false;
        SYSTEM_STATUS st;
        bool is_pg_prop;

        prop_priv->client_prop_id = client_prop_id;
        prop_priv->property_cbs = *property_cbs;

        /* The two required CDS properties must be registered first. dc:title
         * must be registered first then upnp:class. This is to ensure that the
         * UMS client always registers the required CDS properties for each
         * container.
         */
        if (UMS_PROP_PgIsPgProp(pg_id, UMS_PROP_DC_TITLE_PROP_ID, &is_pg_prop)
                == UMS_STATUS_OK)
        {
            /* Has dc:title been registered? */
            if (is_pg_prop == false)
            {
                /* No, are we registering it now? */
                if (ums_prop_id != UMS_PROP_DC_TITLE_PROP_ID)
                {
                    ret_status = UMS_CDS_STATUS_NOT_REQ_PROP;
                    UMS_LOG_ERROR(("Expected dc:title"));
                }
                else
                {
                    if (required_property == false)
                    {
                        ret_status = UMS_CDS_STATUS_NOT_REQ_PROP;
                        UMS_LOG_ERROR(("dc:title is a required prop"));
                    }
                    else
                    {
                        register_prop = true;
                    }
                }
            }
            else
            {
                /* dc:title has been registered but has upnp:class ? */
                if (UMS_PROP_PgIsPgProp(pg_id, UMS_PROP_UPNP_CLASS_PROP_ID, &is_pg_prop)
                        == UMS_STATUS_OK)
                {
                    /* Has upnp:class been registered? */
                    if (is_pg_prop == false)
                    {
                        /* No, are we registering it now? */
                        if (ums_prop_id != UMS_PROP_UPNP_CLASS_PROP_ID)
                        {
                            ret_status = UMS_CDS_STATUS_NOT_REQ_PROP;
                            UMS_LOG_ERROR(("Expected upnp:class"));
                        }
                        else
                        {
                            if (required_property == false)
                            {
                                ret_status = UMS_CDS_STATUS_NOT_REQ_PROP;
                                UMS_LOG_ERROR(("upnp:class is a required prop"));
                            }
                            else
                            {
                                /* we're registering upnp:class now */
                                register_prop = true;
                            }
                        }
                    }
                    else
                    {
                        /* dc:title and upnp:class have already been registered
                         * so we can register the new property. */
                        register_prop = true;
                    }
                }
            }
        }
        else
        {
            UMS_LOG_ERROR(("UMS_PROP_PgIsPgProp failed"));
        }

        if (register_prop == true)
        {
            st = UMS_PROP_AddPropToPG(pg_id,
                                      ums_prop_id,
                                      required_property,
                                      prop_priv);

            if (st == UMS_STATUS_PROP_EXISTS)
            {
                UMS_LOG_ERROR(("Property already registered %u", ums_prop_id));
                ret_status = UMS_CDS_STATUS_PROP_EXISTS;
            }
            else if (st != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("UMS_PROP_AddPropToPG failed"));
            }
            else
            {
                ret_status = UMS_CDS_STATUS_OK;
            }
        }

        if (ret_status != UMS_CDS_STATUS_OK)
        {
            (void)UMS_SV_free(prop_priv);

        }
    }

    return ret_status;
}

/** Frees the private data associated with a container.
  *
  * @param[in] priv - container's private data.
  */
static void FreeContainerPriv(void *priv)
{
    UMS_DECLARE_FN();

    if (priv == NULL)
    {
        UMS_LOG_ERROR(("NULL priv"));
    }
    else
    {
        (void)UMS_SV_free(priv);
    }
}

/** Frees the private data associated with a property group.
  *
  * @param[in] priv - property group's private data.
  */
static void FreePGPriv(void *priv)
{
    UMS_DECLARE_FN();

    if (priv == NULL)
    {
        UMS_LOG_ERROR(("NULL priv"));
    }
    else
    {
        (void)UMS_SV_free(priv);
    }
}

/** Frees the private data associated with a property in a property group.
  *
  * @param[in] priv - property's private data.
  */
static void FreePropertyPriv(void *priv)
{
    UMS_DECLARE_FN();

    if (priv == NULL)
    {
        UMS_LOG_ERROR(("NULL priv"));
    }
    else
    {
        (void)UMS_SV_free(priv);
    }
}

/** Finds the corresponding ums property id for the specified client property id
 *  in the specified property group.
 *
 *  @param[in] pg_id - property group id.
 *  @param[in] client_prop_id - client property id.
 *  @param[out] ums_prop_id - equivalent ums property id.
 *  @retval #UMS_CDS_STATUS_OK - found client property id.
 *  @retval #UMS_CDS_STATUS_FAILED - error.
 */
static SYSTEM_STATUS PgClientPropToUmsProp(uint32_t pg_id,
                                           const void *client_prop_id,
                                           uint32_t *ums_prop_id)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_FAILED;
    uint32_t max_pg_prop = UMS_PROP_PgGetMaxPropId(pg_id);
    UMS_DECLARE_FN();

    if (max_pg_prop != UMS_PROP_UNDEFINED_ID)
    {
        uint32_t prop_id;
        struct ums_property *prop_priv;

        for (prop_id = 0u; prop_id <= max_pg_prop; prop_id++)
        {
            /* if the property is not part of the PG this will fail, so
             * we ignore it. */
            if (UMS_PROP_PgGetPropPriv(pg_id, prop_id, (void **)&prop_priv)
                    == UMS_STATUS_OK)
            {
                if (prop_priv != NULL)
                {
                    if (prop_priv->client_prop_id == client_prop_id)
                    {
                        *ums_prop_id = prop_id;
                        ret_status = UMS_CDS_STATUS_OK;
                        break;
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("prop_priv is NULL : pg %u prop %u", pg_id, prop_id));
                }
            }
        }
    }
    else
    {
        UMS_LOG_ERROR(("Invalid pg id %u", pg_id));
    }

    return ret_status;
}
/**********************/
/* Exported functions */
/**********************/

SYSTEM_STATUS UMS_CDS_Init(const char *serv_desc_filename)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_FAILED;
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("serv_desc_filename=%s", serv_desc_filename));

    if (f_cds_init == false)
    {
        if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Init()))
        {
            struct cdss_cont_cbs cont_cbs = {UMS_GenericBrowseDC,
                                             UMS_GenericSearch,
                                             UMS_GenericBrowseContMD,
                                             FreeContainerPriv,
                                             UMS_GenericGetExtContUpdateId,
                                             UMS_GenericGetExtContsUpdIdStr};

            struct cdss_item_cbs item_cbs = {UMS_GenericBrowseMD,
                                             UMS_GenericUpdateObj,
                                             UMS_GenericDestroyObj};

            if (UMS_CDSS_Init(serv_desc_filename,
                              &cont_cbs,
                              &item_cbs) == UMS_STATUS_OK)
            {
#if defined(UMS_PRJ_USE_SCP)
                if (UMS_CDSS_SCP_Init(ConvertScpPropToUmsPropId) != UMS_STATUS_OK)
                {
                    /* SCP init failed */
                }
                else
#endif
                {
                    if (UMS_UD_Init() == UMS_STATUS_OK)
                    {
                        f_cds_init = true;
                        ret_status = UMS_CDS_STATUS_OK;
                    }
                }
            }

            if (ret_status == UMS_CDS_STATUS_FAILED)
            {
                if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Term()))
                {
                    UMS_LOG_FATAL(("SYSTEMUTIL_DLIST_Term failed"));
                }
            }
        }
        else
        {
            UMS_LOG_FATAL(("SYSTEMUTIL_DLIST_Init failed"));
        }
    }
    else
    {
        /* already initialised */
        ret_status = UMS_CDS_STATUS_OK;
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_Term(void)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;
    UMS_LOG_FN_ENTRY();

    if (f_cds_init == true)
    {
        UMS_UD_Term();

        if (UMS_CDSS_Term() != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_CDSS_Term failed"));
            ret_status = UMS_CDS_STATUS_FAILED;
        }

        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Term()))
        {
            UMS_LOG_ERROR(("SYSTEMUTIL_DLIST_Term failed"));
            ret_status = UMS_CDS_STATUS_FAILED;
        }
        f_cds_init = false;
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_StartService(void)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;
    UMS_LOG_FN_ENTRY();

    if (f_cds_started == false)
    {
        if (UMS_CDSS_Start() == UMS_STATUS_OK)
        {
            f_cds_started = true;
        }
        else
        {
            UMS_LOG_ERROR(("UMS_CDSS_Start failed"));
            ret_status = UMS_CDS_STATUS_FAILED;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_StopService(void)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;
    UMS_LOG_FN_ENTRY();

    if (f_cds_started == true)
    {
        if (UMS_CDSS_Stop() != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_CDSS_Stop failed"));
            ret_status = UMS_CDS_STATUS_FAILED;
        }
        f_cds_started = false;
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_RegisterContainerType(
                               const struct UMS_CDS_ContainerCbs *container_cbs,
                               uint32_t *container_type)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_FAILED;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("container_cbs=%x container_type=%u",
                    container_cbs, *container_type));

    if (container_cbs == NULL)
    {
        UMS_LOG_ERROR(("container_cbs is NULL"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (container_type == NULL)
    {
        UMS_LOG_ERROR(("container_type is NULL"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        struct ums_type_cbs *priv_cont_cbs;

        /* Some callbacks are mandatory, check this */
        if ((container_cbs->sort_criteria_to_sort_order_cb == NULL) ||
            (container_cbs->get_default_obj_filter_cb == NULL) ||
            (container_cbs->get_obj_filter_cb == NULL) ||
            ((container_cbs->get_list_cb != NULL)
              && ((container_cbs->get_list_object_cb == NULL) ||
                 (container_cbs->get_located_object_cb == NULL) ||
                 (container_cbs->get_item_ref_id == NULL) ||
                 (container_cbs->get_item_locator_cb == NULL))))
        {
            UMS_LOG_ERROR(("Mandatory container callback not set"));
            ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
        }
        else
        {
            /* Each container type will have its own property group so that we can
             * record what properties are associated with a particular container.
             */
            priv_cont_cbs = UMS_SV_alloc(sizeof(*priv_cont_cbs));

            if (priv_cont_cbs != NULL)
            {
                priv_cont_cbs->is_item_cb = false;
                priv_cont_cbs->u.cont_cbs = *container_cbs;

                if (UMS_PROP_CreatePG(priv_cont_cbs,
                                      FreePGPriv,
                                      FreePropertyPriv,
                                      container_type) == UMS_STATUS_OK)
                {
                    UMS_LOG_RETURN(("container_type=%u", *container_type));
                    ret_status = UMS_CDS_STATUS_OK;
                }
                else
                {
                    (void)UMS_SV_free(priv_cont_cbs);
                    UMS_LOG_ERROR(("UMS_PROP_CreatePG failed"));
                }
            }
            else
            {
                UMS_LOG_ERROR(("UMS_SV_alloc failed"));
            }
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_RegisterContainerProp(
                                uint32_t container_type,
                                uint32_t ums_prop_id,
                                bool required_property,
                                void *client_prop_id,
                                const struct UMS_CDS_PropertyCbs *property_cbs)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_FAILED;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("container_type=%u ums_prop_id=%u required_property=%u"
                    "client_prop_id = %x property_cbs = %x",
                    container_type, ums_prop_id, required_property,
                    client_prop_id, property_cbs));

    if (UMS_PROP_PgIsValidPg(container_type) == false)
    {
        UMS_LOG_ERROR(("Invalid container_type %u", container_type));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (UMS_PROP_IsValidUmsPropId(ums_prop_id) == false)
    {
        UMS_LOG_ERROR(("Invalid ums_prop_id %u", ums_prop_id));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (client_prop_id == NULL)
    {
        UMS_LOG_ERROR(("NULL client_prop_id"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (property_cbs == NULL)
    {
        UMS_LOG_ERROR(("NULL property_cbs"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (property_cbs->read_prop_cb == NULL)
    {
        UMS_LOG_ERROR(("Read property cb is NULL"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        ret_status = RegisterPgProperty(container_type,
                                        ums_prop_id,
                                        required_property,
                                        client_prop_id,
                                        property_cbs);

        if (ret_status != UMS_CDS_STATUS_OK)
        {
            UMS_LOG_ERROR(("RegisterPgProperty failed"));
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_ContPropToUmsProp(uint32_t container_type,
                                        const void *client_prop_id,
                                        uint32_t *ums_prop_id)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_FAILED;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("container_type=%u client_prop_id=%x ums_prop_id=%x",
                     container_type, client_prop_id, ums_prop_id));

    if (UMS_PROP_PgIsValidPg(container_type) == false)
    {
        UMS_LOG_ERROR(("Invalid container_type %u", container_type));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (ums_prop_id == NULL)
    {
        UMS_LOG_ERROR(("NULL ums_prop_id"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        ret_status = PgClientPropToUmsProp(container_type, client_prop_id, ums_prop_id);

        if (ret_status == UMS_CDS_STATUS_OK)
        {
            UMS_LOG_RETURN(("ums_prop_id = %u", *ums_prop_id));
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_UmsPropToContProp(uint32_t container_type,
                                        uint32_t ums_prop_id,
                                        void **client_prop_id)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_FAILED;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("container_type=%u ums_prop_id=%u client_prop_id=%x",
                     container_type, ums_prop_id, client_prop_id));

    if (UMS_PROP_PgIsValidPg(container_type) == false)
    {
        UMS_LOG_ERROR(("Invalid container_type %u", container_type));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (client_prop_id == NULL)
    {
        UMS_LOG_ERROR(("NULL client_prop_id"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        struct ums_property *prop_priv;

        if (UMS_PROP_PgGetPropPriv(container_type,
                                   ums_prop_id,
                                   (void **)&prop_priv) == UMS_STATUS_OK)
        {
            *client_prop_id = prop_priv->client_prop_id;
            UMS_LOG_RETURN(("client_prop_id = %x", *client_prop_id));
            ret_status = UMS_CDS_STATUS_OK;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_RegisterContainer(const struct UMS_CDS_Container *cont,
                                        uint32_t req_cont_id,
                                        uint32_t *alloc_cont_id)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;
    struct cdss_container cds_cont;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("cont=%x req_cont_id=%u alloc_cont_id=%x",
                    cont, req_cont_id, alloc_cont_id));

    if (cont == NULL)
    {
        UMS_LOG_ERROR(("cont is NULL"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (alloc_cont_id == NULL)
    {
        UMS_LOG_ERROR(("alloc_cont_id is NULL"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (UMS_PROP_PgIsValidPg(cont->container_type) == false)
    {
        UMS_LOG_ERROR(("Invalid container_type %u", cont->container_type));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        /* is the container bound to a specific item prefix? */
        if (cont->bound_item_type != UMS_CDS_INVALID_ITEM_TYPE)
        {
            const struct cdss_item *item;

            if (UMS_CDSS_DISP_GetItemTypeDetails(cont->bound_item_type,
                                                 &item) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("UMS_CDSS_DISP_GetItemTypeDetails failed for"
                               " bound_item_type %u", cont->bound_item_type));
                ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
            }
            else if (item->bound_cont_id != UMS_CDS_INVALID_CONTAINER_ID)
            {
                UMS_LOG_ERROR(("Item type %u already bound to container %u",
                                item->bound_cont_id));
                ret_status = UMS_CDS_STATUS_FAILED;
            }
            else
            {
                /* Item not bound to any container */
            }
        }

        if (ret_status == UMS_CDS_STATUS_OK)
        {
            struct ums_container *cont_priv;

            cont_priv = UMS_SV_alloc(sizeof(*cont_priv));

            if (cont_priv == NULL)
            {
                UMS_LOG_ERROR(("UMS_SV_alloc failed"));
                ret_status = UMS_CDS_STATUS_FAILED;
            }
            else
            {
                cont_priv->container_type = cont->container_type;
                cont_priv->client_priv = cont->priv;

                cds_cont.cont_id_str = cont->cont_id_str;
                cds_cont.parent_id = cont->parent_cont_id;
                cds_cont.priv = cont_priv;
                cds_cont.bound_item_type = cont->bound_item_type;
                cds_cont.restricted = cont->restricted;
                cds_cont.searchable = cont->searchable;

                if (UMS_CDSS_DISP_RegContainer(&cds_cont,
                                               req_cont_id,
                                               alloc_cont_id)
                                               == UMS_STATUS_OK)
                {
                    /* now we've got the allocated container id if this container is
                     * bound to a specific item type, we need to update the item. */
                    if (cont->bound_item_type != UMS_CDS_INVALID_ITEM_TYPE)
                    {
                        if (UMS_CDSS_DISP_BindItemToCont(cont->bound_item_type,
                                                         *alloc_cont_id) != UMS_STATUS_OK)
                        {
                            UMS_LOG_ERROR(("UMS_CDSS_DISP_BindItemToCont failed"));
                            (void)UMS_CDSS_DISP_UnregContainer(*alloc_cont_id);
                            ret_status = UMS_CDS_STATUS_FAILED;
                        }
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("UMS_CDSS_DISP_RegisterContainer failed"));
                    ret_status = UMS_CDS_STATUS_FAILED;
                }

                if (ret_status != UMS_CDS_STATUS_OK)
                {
                    (void)UMS_SV_free(cont_priv);
                }
            }
        }
    }

    if (ret_status == UMS_CDS_STATUS_OK)
    {
        UMS_LOG_RETURN(("alloc_cont_id=%u", *alloc_cont_id));
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_UnregisterContainer(uint32_t container_id)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("container_id=%u", container_id));

    if (UMS_CDSS_DISP_UnregContainer(container_id) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_CDSS_DISP_UnregContainer failed for container_id %u",
                        container_id));
        ret_status = UMS_CDS_STATUS_FAILED;
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_RegisterFeature(const UMS_String name,
                                      const UMS_String object_ids,
                                      uint32_t version)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("name=%s object_ids=%s version=%u", name, object_ids, version));

    if ((name == NULL) || (object_ids == NULL))
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (UMS_CDSS_FL_RegisterFeature(name, object_ids, version) != UMS_STATUS_OK)
        {
            UMS_LOG_ERROR(("UMS_CDSS_FL_RegisterFeature failed"));
            ret_status = UMS_CDS_STATUS_FAILED;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_RegisterCDSProp(const UMS_String upnp_prop_qname,
                                      const UMS_String upnp_prop_qattr,
                                      bool multi_valued,
                                      bool sortable,
                                      bool searchable,
                                      void *client_cds_prop_id,
                                      uint32_t *ums_prop_id)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_FAILED;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("upnp_prop_qname=%s upnp_prop_qattr=%s multi_valued=%d sortable=%d searchable=%d",
                     upnp_prop_qname, upnp_prop_qattr, multi_valued, sortable, searchable));

    if ((upnp_prop_qname == NULL) || (ums_prop_id == NULL))
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        uint32_t num_reg_props = UMS_PROP_GetNumRegProps();

        /* We expect the two required properties dc:title and upnp:class to be
         * registered first. */
        if (num_reg_props == 0u)
        {
            if (ustrcmp(upnp_prop_qname, "dc:title") != 0)
            {
                ret_status = UMS_CDS_STATUS_NOT_REQ_PROP;
            }
        }
        else
        {
            if (num_reg_props == 1u)
            {
                if (ustrcmp(upnp_prop_qname, "upnp:class") != 0)
                {
                    ret_status = UMS_CDS_STATUS_NOT_REQ_PROP;
                }
            }
        }

        if (ret_status != UMS_CDS_STATUS_NOT_REQ_PROP)
        {
            if (UMS_PROP_RegisterProp(upnp_prop_qname, upnp_prop_qattr, true, sortable,
                                      searchable, client_cds_prop_id,
                                      ums_prop_id) == UMS_STATUS_OK)
            {
                UMS_LOG_RETURN(("ums prop id=%u", *ums_prop_id));
                ret_status = UMS_CDS_STATUS_OK;
            }
            else
            {
                UMS_LOG_ERROR(("UMS_PROP_RegisterProp failed"));
            }
        }
    }

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS UMS_CDS_CDSPropToUmsProp(const void *client_cds_prop_id,
                                       uint32_t *ums_prop_id)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("client_cds_prop_id=%x ums_prop_id=%x",
                    client_cds_prop_id, ums_prop_id));

    if (ums_prop_id == NULL)
    {
        UMS_LOG_ERROR(("NULL ums_prop_id"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (UMS_PROP_CDSPrivPropToUmsProp(client_cds_prop_id,
                                           ums_prop_id) == UMS_STATUS_FAILED)
    {
        UMS_LOG_ERROR(("Failed to find client_cds_prop_id=%x", client_cds_prop_id));
        ret_status = UMS_CDS_STATUS_FAILED;
    }
    else
    {
        UMS_LOG_RETURN(("ums_prop_id=%u", *ums_prop_id));
    }

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS UMS_CDS_UmsPropToCDSProp(uint32_t ums_prop_id,
                                       void **client_prop_id)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("ums_prop_id=%u client_prop_id=%x",
                    ums_prop_id, client_prop_id));

    if (client_prop_id == NULL)
    {
        UMS_LOG_ERROR(("NULL client_prop_id"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (UMS_PROP_UmsPropToCDSPrivProp(ums_prop_id,
                                           client_prop_id) == UMS_STATUS_FAILED)
    {
        UMS_LOG_ERROR(("Invalid ums prop id : %u", ums_prop_id));
        ret_status = UMS_CDS_STATUS_FAILED;
    }
    else
    {
        UMS_LOG_RETURN(("client_prop_id=%x", *client_prop_id));
    }

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}


SYSTEM_STATUS UMS_CDS_RegisterItemType(const UMS_String item_prefix,
                                       const struct UMS_CDS_ItemCbs *item_cbs,
                                       uint32_t *item_type)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_FAILED;
    struct cdss_item item;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("item_prefix=%s item_cbs=%x item_type=%x",
                    item_prefix, *item_cbs));

    if (item_prefix == NULL)
    {
        UMS_LOG_ERROR(("NULL item_prefix"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (item_cbs == NULL)
    {
        UMS_LOG_ERROR(("NULL item_cbs"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (item_type == NULL)
    {
        UMS_LOG_ERROR(("NULL item_type"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (ustrlen(item_prefix) > UMS_CDS_MAX_PREFIX_LEN)
    {
        UMS_LOG_ERROR(("item_prefix %s is too long", item_prefix));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        struct ums_type_cbs *priv_item_cbs = UMS_SV_alloc(sizeof(*priv_item_cbs));

        if (priv_item_cbs != NULL)
        {
            priv_item_cbs->is_item_cb = true;
            priv_item_cbs->u.item_cbs = *item_cbs;

            if (UMS_PROP_CreatePG(priv_item_cbs,
                                  FreePGPriv,
                                  FreePropertyPriv,
                                  &item.pg_id) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("UMS_PROP_CreatePG failed"));
            }
            else
            {
                item.priv = NULL;
                item.bound_cont_id = UMS_CDS_INVALID_CONTAINER_ID;
                (void)ustrncpy(item.prefix, item_prefix, sizeof(item.prefix));

                if (UMS_CDSS_DISP_RegisterItemType(&item, item_type) == UMS_STATUS_OK)
                {
                    UMS_LOG_RETURN(("item_type=%u", *item_type));
                    ret_status = UMS_CDS_STATUS_OK;
                }
                else
                {
                    UMS_LOG_ERROR(("UMS_CDSS_DISP_RegisterItemType failed"));

                    if (UMS_PROP_DestroyPG(item.pg_id) != UMS_STATUS_OK)
                    {
                        UMS_LOG_ERROR(("UMS_PROP_DestroyPG failed"));
                    }
                }
            }
        }
        else
        {
            UMS_LOG_ERROR(("UMS_SV_alloc failed"));
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_RegisterItemProp(uint32_t item_type,
                                       uint32_t ums_prop_id,
                                       bool required_property,
                                       void *client_prop_id,
                                       const struct UMS_CDS_PropertyCbs *property_cbs)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_FAILED;
    const struct cdss_item *item;
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("item_type=%u ums_prop_id=%u required_property=%d"
                    "client_prop_id=%x property_cbs=%x", item_type, ums_prop_id,
                    required_property, client_prop_id, property_cbs));

    if (UMS_CDSS_DISP_GetItemTypeDetails(item_type, &item) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("item_type %u is invalid", item_type));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (UMS_PROP_IsValidUmsPropId(ums_prop_id) == false)
    {
        UMS_LOG_ERROR(("Invalid ums_prop_id %u", ums_prop_id));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (client_prop_id == NULL)
    {
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
        UMS_LOG_ERROR(("client_prop_id is NULL"));
    }
    else if (property_cbs == NULL)
    {
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
        UMS_LOG_ERROR(("property_cbs is NULL"));
    }
    else if (property_cbs->read_prop_cb == NULL)
    {
        UMS_LOG_ERROR(("Read property cb is NULL"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        ret_status = RegisterPgProperty(item->pg_id,
                                        ums_prop_id,
                                        required_property,
                                        client_prop_id,
                                        property_cbs);

        if (ret_status != UMS_CDS_STATUS_OK)
        {
            UMS_LOG_ERROR(("RegisterPgProperty failed"));
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_ItemPropToUmsProp(uint32_t item_type,
                                        const void *client_prop_id,
                                        uint32_t *ums_prop_id)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_FAILED;
    const struct cdss_item *item;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("item_type=%u client_prop_id=%x ums_prop_id=%x",
                     item_type, client_prop_id, ums_prop_id));

    if (UMS_CDSS_DISP_GetItemTypeDetails(item_type, &item) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("item_type %u is invalid", item_type));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (ums_prop_id == NULL)
    {
        UMS_LOG_ERROR(("NULL ums_prop_id"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        ret_status = PgClientPropToUmsProp(item->pg_id, client_prop_id, ums_prop_id);

        if (ret_status == UMS_CDS_STATUS_OK)
        {
            UMS_LOG_RETURN(("ums_prop_id = %u", *ums_prop_id));
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_UmsPropToItemProp(uint32_t item_type,
                                        uint32_t ums_prop_id,
                                        void **client_prop_id)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_FAILED;
    const struct cdss_item *item;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("item_type=%u ums_prop_id=%u client_prop_id=%x",
                     item_type, ums_prop_id, client_prop_id));

    if (UMS_CDSS_DISP_GetItemTypeDetails(item_type, &item) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("item_type %u is invalid", item_type));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (client_prop_id == NULL)
    {
        UMS_LOG_ERROR(("NULL client_prop_id"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        struct ums_property *prop_priv;

        if (UMS_PROP_PgGetPropPriv(item->pg_id,
                                   ums_prop_id,
                                   (void **)&prop_priv) == UMS_STATUS_OK)
        {
            *client_prop_id = prop_priv->client_prop_id;
            UMS_LOG_RETURN(("client_prop_id = %u", *client_prop_id));
            ret_status = UMS_CDS_STATUS_OK;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}


SYSTEM_STATUS UMS_CDS_SetUpnpErrorText(uint32_t upnp_error_code,
                                       const UMS_String upnp_error_text)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_FAILED;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("upnp_error_code=%u upnp_error_text=%s", upnp_error_code,
                     upnp_error_text));

    if (upnp_error_text == NULL)
    {
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
        UMS_LOG_ERROR(("Invalid parameter"));
    }
    else
    {
        if (UMS_ERR_SetCDSErrTxt((int32_t)upnp_error_code,
                                 (const char *)upnp_error_text) == UMS_STATUS_OK)
        {
            ret_status = UMS_CDS_STATUS_OK;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_RegisterVendorStVar(const char *st_var_name,
                                          void *priv,
                                          UMS_CDS_GetStVar get_cb,
                                          UMS_CDS_FreeStVar free_cb,
                                          UMS_CDS_StVarUpdate update_cb)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_FAILED;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("st_var_name=%s priv=%x get_cb=%x free_cb=%x update_cb=%x",
                     st_var_name, priv, get_cb, free_cb, update_cb));

    if ((st_var_name == NULL) || (get_cb == NULL) || (update_cb == NULL))
    {
        UMS_LOG_ERROR(("Invalid parameters"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (strncmp(st_var_name, VENDOR_PREFIX, VENDOR_PREFIX_LEN) != 0)
    {
        UMS_LOG_ERROR(("Vendor st var must begin with X_NDS_"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (UMS_CDSS_DISP_registerStVar(st_var_name, priv,
                                        get_cb, free_cb, update_cb) == UMS_STATUS_OK)
        {
            ret_status = UMS_CDS_STATUS_OK;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_VendorStVarUpdate(uint32_t container_id,
                                        const char *st_var_name,
                                        void *st_var_priv)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;
    uint32_t container_UID;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("container_id=%u st_var_name=%s st_var_priv=%x",
                     container_id, st_var_name, st_var_priv));

    /* check this is a valid container we are updating if the container id is
       not UMS_CDS_INVALID_CONTAINER_ID */
    if (container_id != UMS_CDS_INVALID_CONTAINER_ID)
    {
        if (UMS_CDSS_DISP_GetContUID(container_id, NULL, &container_UID)
                != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_ERROR(("Invalid container id %u", container_id));
            ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
        }
    }

    if (ret_status == UMS_CDS_STATUS_OK)
    {
        UMS_CDSS_DISP_NotifySystemUpdate(false,
                                         container_id,
                                         0u,
                                         st_var_name,
                                         st_var_priv);
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

void UMS_CDS_SystemUpdate(void)
{
    UMS_LOG_FN_ENTRY();

    UMS_CDSS_DISP_NotifySystemUpdate(true,
                                     UMS_CDS_INVALID_CONTAINER_ID,
                                     0u,
                                     NULL,
                                     NULL);

    UMS_LOG_FN_EXIT(UMS_CDS_STATUS_OK);
}

SYSTEM_STATUS UMS_CDS_ContainerUpdate(uint32_t container_id)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;
    uint32_t container_UID;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("container_id=%u", container_id));

    /* check this is a valid container we are updating if the container id is
       not UMS_CDS_INVALID_CONTAINER_ID i.e. an external one */
    if (container_id != UMS_CDS_INVALID_CONTAINER_ID)
    {
        if (UMS_CDSS_DISP_GetContUID(container_id, NULL, &container_UID)
                != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        {
            UMS_LOG_ERROR(("Invalid container id %u", container_id));
            ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
        }
    }

    if (ret_status == UMS_CDS_STATUS_OK)
    {
        UMS_CDSS_DISP_NotifySystemUpdate(false,
                                         container_id,
                                         0u,
                                         NULL,
                                         NULL);
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}


SYSTEM_STATUS UMS_CDS_SendDestroyObjResp(void *request_handle,
                                         uint32_t upnp_error_code)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("request_handle=%x upnp_error_code=%u",
                     request_handle, upnp_error_code));

    if (request_handle == NULL)
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        UMS_CDSS_DISP_SendAsyncActionResp(request_handle,
                                          (int32_t)upnp_error_code);
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_RegisterVendorAction(const char *action_name,
                                          void *priv,
                                          UMS_CDS_VendorAction action_cb)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_FAILED;
    size_t action_name_len = 0u;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("action_name=%s priv=%x action_cb=%x",
                     action_name, priv, action_cb));

    if (action_name != NULL)
    {
        action_name_len = strlen(action_name);
    }

    if ((action_name == NULL) ||
        (action_name_len > UMS_CDS_MAX_ACTION_NAME_LEN) ||
        (action_cb == NULL))
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else if (strncmp(action_name, VENDOR_PREFIX, VENDOR_PREFIX_LEN) != 0)
    {
        UMS_LOG_ERROR(("Vendor action must begin with " VENDOR_PREFIX));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (UMS_CDSS_DISP_RegVendorAction(action_name, priv, action_cb)
                == UMS_STATUS_OK)
        {
            ret_status = UMS_CDS_STATUS_OK;
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_GetResponseNode(void *request_handle,
                                      SYSTEMUTIL_XML_Node_t *action_response)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("request_handle=%x action_result=%x",
                     request_handle, action_response));

    if ((request_handle == NULL) || (action_response == NULL))
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        UMS_CDSS_GetResponseNode(request_handle, action_response);
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}


SYSTEM_STATUS UMS_CDS_SendVendorActionResp(void *request_handle,
                                           SYSTEMUTIL_XML_Node_t action_result,
                                           uint32_t upnp_error_code)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("request_handle=%x action_result=%x upnp_error_code=%u",
                     request_handle, action_result, upnp_error_code));
    UNUSED(action_result);

    if ((request_handle == NULL) || (action_result == NULL))
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        UMS_CDSS_DISP_SendAsyncActionResp(request_handle, (int32_t)upnp_error_code);
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_DispatchToCdsIdHandler(const UMS_String cds_id,
                                             void *payload)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_FAILED;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("cds_id=%s payload=%x", cds_id, payload));

    if (cds_id == NULL)
    {
        UMS_LOG_ERROR(("cds_id is NULL"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        const UMS_String item_id;
        uint32_t container_id;
        uint32_t item_type;

        if (UMS_CDSS_DISP_GetCDSIdDetails(cds_id, &container_id, &item_id, &item_type)
                != UMS_STATUS_OK)
        {
            UMS_LOG_WARN(("UMS_CDSS_DISP_GetItemTypeAndId failed for cds_id %s", cds_id));
        }
        else
        {
            const struct cdss_item *item;
            struct ums_type_cbs *cbs;
            const struct cdss_container *cont_details;
            const struct UMS_CDS_ContainerCbs *cont_cbs;
            void *client_cont_priv;

            if (UMS_CDSS_DISP_GetItemTypeDetails(item_type,
                                                 &item) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("UMS_CDSS_DISP_GetItemTypeDetails failed for"
                               "item type %u", item_type));
            }
            else if (UMS_PROP_PgGetPriv(item->pg_id, (void **)&cbs) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("UMS_PROP_PgGetPriv failed for pg %u", item->pg_id));
            }
            else if (cbs->is_item_cb == false)
            {
                UMS_LOG_ERROR(("%u is a container PG", item->pg_id));
            }
            else if (UMS_GenericGetRegContInfo(container_id,
                                               &cont_details,
                                               &cont_cbs,
                                               &client_cont_priv) != UMS_STATUS_OK)
            {
                UMS_LOG_ERROR(("UMS_GenericGetRegContInfo failed for container %u",
                               container_id));
            }
            else
            {
                UMS_CDS_HandleCdsId cds_id_cb = cbs->u.item_cbs.handle_cds_id_cb;

                if (cds_id_cb != NULL)
                {
                    ret_status = cds_id_cb(client_cont_priv,
                                           item_type,
                                           item_id,
                                           payload);
                }
                else
                {
                    UMS_LOG_WARN(("No handle_cds_id_cb defined for %s", cds_id));
                    ret_status = UMS_CDS_STATUS_OK;
                }
            }
        }
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}

const UMS_String UMS_CDSS_GetContPrefix(uint32_t container_id)
{
    const UMS_String prefix = NULL;
    const struct cdss_container *cont_details;
    const struct cdss_item *item;
    UMS_DECLARE_FN();

    if (UMS_CDSS_DISP_GetContDetails(container_id,
                                     &cont_details) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_CDSS_DISP_GetContDetails failed for container %u",
                        container_id));
    }
    else if (cont_details->bound_item_type == UMS_CDS_INVALID_ITEM_TYPE)
    {
        UMS_LOG_WARN(("container %u is not bound", container_id));
    }
    else if (UMS_CDSS_DISP_GetItemTypeDetails(cont_details->bound_item_type,
                                              &item) == UMS_STATUS_OK)
    {
        prefix = item->prefix;
    }
    else
    {
        UMS_LOG_ERROR(("UMS_CDSS_DISP_GetItemTypeDetails failed for"
                       "container %u item type %u", container_id,
                       cont_details->bound_item_type));
    }

    return prefix;
}

SYSTEM_STATUS UMS_CDS_CreateCdsObjId(uint32_t reg_cont_id,
                                     const UMS_String ext_cont_id_str,
                                     uint32_t item_type,
                                     const UMS_String locator_id,
                                     UMS_String *cds_obj_id)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    const struct cdss_item *item;
    size_t cds_obj_id_buff_size;
    UMS_String cds_id = NULL;
    UMS_DECLARE_FN();

    if (item_type == UMS_CDS_INVALID_ITEM_TYPE)
    {
        UMS_LOG_ERROR(("Invalid item"));
    }
    else if (locator_id == NULL)
    {
        UMS_LOG_ERROR(("locator_id is NULL"));
    }
    else if (cds_obj_id == NULL)
    {
        UMS_LOG_ERROR(("cds_obj_id is NULL"));
    }
    else if (UMS_CDSS_DISP_GetItemTypeDetails(item_type, &item) != UMS_STATUS_OK)
    {
        UMS_LOG_ERROR(("UMS_CDSS_DISP_GetItemTypeDetails failed for type %u", item_type));
    }
    else
    {
        /* Is this is a bound container ? */
        if ((reg_cont_id != UMS_CDS_INVALID_CONTAINER_ID) &&
            (item->bound_cont_id == reg_cont_id))
        {
            /* format is <prefix>:<locator id> */
            cds_id = UMS_SV_alloc(UMS_BOUND_CDS_OBJ_ID_MAX_BUFSIZE);

            if (cds_id != NULL)
            {
                (void)snprintf((char *)cds_id,
                               UMS_BOUND_CDS_OBJ_ID_MAX_BUFSIZE,
                               "%s:%s",
                               (char *)item->prefix,
                               (char *)locator_id);
                *cds_obj_id = cds_id;
                ret_status = UMS_CDS_STATUS_OK;
            }
            else
            {
                UMS_LOG_ERROR(("UMS_SV_alloc failed"));
                ret_status = UMS_CDS_STATUS_FAILED;
            }
        }
        else
        {
            /* unbound container -  format is <container id>@<prefix>:<locator id> */
            const struct cdss_container *details;
            const UMS_String cont_id_str = NULL;

            /* external container? */
            if (reg_cont_id != UMS_CDS_INVALID_CONTAINER_ID)
            {
                if (UMS_CDSS_DISP_GetContDetails(reg_cont_id, &details) == UMS_STATUS_OK)
                {
                    cont_id_str = details->cont_id_str;
                }
                else
                {
                    UMS_LOG_ERROR(("UMS_CDSS_DISP_GetContDetails failed for cont %u",
                                   reg_cont_id));
                }
            }
            else
            {
                if (ext_cont_id_str != NULL)
                {
                    cont_id_str = ext_cont_id_str;
                }
                else
                {
                    UMS_LOG_ERROR(("ext_cont_id_str is NULL"));
                }
            }

            if (cont_id_str != NULL)
            {
                /* size of <container id>@<prefix>:<locator id> */
                cds_obj_id_buff_size =  ustrlen(cont_id_str) + 1u + UMS_CDS_MAX_PREFIX_LEN
                                        + 1u + ustrlen(locator_id) + 1u;

                cds_id = UMS_SV_alloc(cds_obj_id_buff_size);

                if (cds_id != NULL)
                {
                    (void)snprintf((char *)cds_id,
                                   cds_obj_id_buff_size,
                                   "%s@%s:%s",
                                   (char *)cont_id_str,
                                   (char *)item->prefix,
                                   (char *)locator_id);
                    *cds_obj_id = cds_id;
                    ret_status = UMS_CDS_STATUS_OK;
                }
                else
                {
                    UMS_LOG_ERROR(("UMS_SV_alloc failed"));
                    ret_status = UMS_CDS_STATUS_FAILED;
                }
            }
        }
    }

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_FreeCdsObjId( UMS_String cds_obj_id)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    UMS_DECLARE_FN();

    if (cds_obj_id == NULL)
    {
        UMS_LOG_ERROR(("cds_obj_id is NULL"));
    }
    else
    {
        (void)UMS_SV_free(cds_obj_id);
        ret_status = UMS_CDS_STATUS_OK;
    }

    return ret_status;
}

SYSTEM_STATUS UMS_CDS_RegisterOptCDSActions(const struct UMS_CDS_ActionCbs *action_cbs)
{
    SYSTEM_STATUS status = UMS_CDS_STATUS_INVALID_PARAMETER;

    if (NULL != action_cbs)
    {
        UMS_CDSS_DISP_RegOptCDSActions(action_cbs);
        status = UMS_CDS_STATUS_OK;
    }

    return status;
}

SYSTEM_STATUS UMS_CDS_SendDeleteResResp(void *request_handle,
                                        uint32_t upnp_error_code)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("request_handle=0x%x upnp_error_code=%u",
                     request_handle, upnp_error_code));

    if (request_handle == NULL)
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        UMS_CDSS_DISP_SendAsyncActionResp(request_handle,
                                          (int32_t)upnp_error_code);
    }

    UMS_LOG_FN_EXIT(ret_status);

    return ret_status;
}


#ifdef UMS_PRJ_USE_TRANSFORMS
SYSTEM_STATUS UMS_TFM_Init(void)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_OK;
    UMS_LOG_FN_ENTRY();

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS UMS_TFM_Term(void)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_OK;
    UMS_LOG_FN_ENTRY();

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS UMS_TFM_RegisterCallbacks(const struct UMS_TFM_Callbacks *cbs)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
    UMS_LOG_FN_ENTRY();

    if(NULL == cbs)
    {
        UMS_LOG_ERROR(("cbs is NULL"));
    }
    else
    {
        struct cds_tfm_int_cbs int_cbs;

        int_cbs.get_obj_info = UMSGenericTFMGetObjectInfo;
        int_cbs.free_obj_info = UMSGenericTFMFreeObjectInfo;

        UMS_CDSS_TFM_RegisterCallbacks(cbs, &int_cbs);
        ret_status = UMS_TFM_STATUS_OK;
    }

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS UMS_TFM_StartTransfmTaskResp(void *request_handle,
                                           const UMS_String transform_task_id,
                                           uint32_t upnp_error_code)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
    int32_t upnp_err;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("request_handle = %p transform_task_id = %s upnp_error_code = %u",
                    request_handle, transform_task_id, upnp_error_code));

    if (NULL == request_handle)
    {
        UMS_LOG_ERROR(("Invalid Input received "));
    }
    else
    {
        upnp_err = (int32_t)upnp_error_code;
        /* if error code is success and transform_id is NULL
           should still call handle with error code to free up
           SSM structure etc.*/
        if ((upnp_err == SSM_UPNP_SOAP_E_ACTION_SUCCESS) &&
            (NULL == transform_task_id))
        {
            upnp_err = SSM_UPNP_SOAP_E_ACTION_FAILED;
        }
        ret_status = UMS_CDSS_TFM_StartTransfmTaskResp(request_handle,
                                                       transform_task_id,
                                                       upnp_err);
    }

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS UMS_TFM_GetCurTransfmStListResp(void *request_handle,
                                              struct UMS_TFM_TransformStatus *status_array,
                                              uint32_t num_statuses,
                                              UMS_TFM_FreeRespArray free_cb,
                                              uint32_t upnp_error_code)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("request_handle = %p, status_array = %p, num_statuses = %u, free_cb = %p, upnp_error_code = %u",
                    request_handle, status_array, num_statuses , free_cb, upnp_error_code));

    if (NULL == request_handle)
    {
        UMS_LOG_ERROR(("Invalid Input received "));
    }
    else
    {
        ret_status = UMS_CDSS_TFM_GetCurTransfmStListResp(request_handle,
                                                          status_array,
                                                          num_statuses,
                                                          free_cb,
                                                          upnp_error_code);
    }

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS UMS_TFM_GetAllAvailTransfmsResp(void *request_handle,
                                              struct UMS_TFM_TransformList *transform_list,
                                              UMS_TFM_FreeResp free_cb,
                                              uint32_t upnp_error_code)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("request_handle = %p, transform_list = %p, free_cb = %p, upnp_error_code = %u",
                    request_handle, transform_list, free_cb, upnp_error_code));

    if (NULL == request_handle)
    {
        UMS_LOG_ERROR(("Invalid Input received "));
    }
    else
    {
        ret_status = UMS_CDSS_TFM_GetAllAvailTransfmsResp(request_handle,
                                                          transform_list,
                                                          free_cb,
                                                          upnp_error_code);
    }

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS UMS_TFM_GetAllowedTransfmsResp(void *request_handle,
                                             struct UMS_TFM_TransformList *transform_list,
                                             UMS_TFM_FreeResp free_cb,
                                             uint32_t upnp_error_code)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("request_handle = %p, transform_list = %p, free_cb = %p, upnp_error_code = %u",
                    request_handle, transform_list, free_cb, upnp_error_code));

    if (NULL == request_handle)
    {
        UMS_LOG_ERROR(("Invalid Input received "));
    }
    else
    {
        ret_status = UMS_CDSS_TFM_GetAllowedTransfmsResp(request_handle,
                                                         transform_list,
                                                         free_cb,
                                                         upnp_error_code);
    }

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;

}

SYSTEM_STATUS UMS_TFM_CancelTransfmTaskResp(void *request_handle,
                                            uint32_t upnp_error_code)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("request_handle = %p, upnp_error_code = %u",request_handle, upnp_error_code));

    if (NULL == request_handle)
    {
        UMS_LOG_ERROR(("Invalid Input received "));
    }
    else
    {
        ret_status = UMS_CDSS_TFM_CancelTransformTaskResp(request_handle,
                                                          upnp_error_code);
    }

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS UMS_TFM_GetTransfmTaskResultResp(void *request_handle,
                                               struct UMS_TFM_TransformTaskResult *transform_task_result,
                                               UMS_TFM_FreeResp free_cb,
                                               uint32_t upnp_error_code)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("request_handle = %p, transform_task_result = %p, free_cb = %p, upnp_error_code = %u",
                    request_handle, transform_task_result, free_cb, upnp_error_code));

    if (NULL == request_handle)
    {
        UMS_LOG_ERROR(("Invalid Input received "));
    }
    else
    {
        ret_status = UMS_CDSS_TFM_GetTransformTaskResultResp(request_handle,
                                                             transform_task_result,
                                                             free_cb,
                                                             upnp_error_code);
    }

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS UMS_TFM_TransfmStatusUpdate(void *request_handle)
{
    SYSTEM_STATUS status = UMS_TFM_STATUS_FAILED;
    UMS_LOG_FN_ENTRY();

    status = UMS_CDSS_TFM_TransfmStatusUpdate(request_handle);

    UMS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS UMS_TFM_GetTransfmTaskQueuePositionResp(void *request_handle,
                                                      uint32_t queue_position,
                                                      uint32_t queue_size,
                                                      uint32_t upnp_error_code)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("request_handle = %p, queue_position = %u, queue_size = %u, upnp_error_code = %u",
                    request_handle, queue_position, queue_size, upnp_error_code));

    if (NULL == request_handle)
    {
        UMS_LOG_ERROR(("Invalid Input received "));
    }
    else
    {
        ret_status = UMS_CDSS_TFM_GetTransfmQueuePositionResp(request_handle,
                                                              queue_position,
                                                              queue_size,
                                                              upnp_error_code);
    }

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}


SYSTEM_STATUS UMS_TFM_SetTransfmTaskQueuePositionResp(void *request_handle,
                                                      uint32_t upnp_error_code)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("request_handle = %p, upnp_error_code = %u",
                    request_handle, upnp_error_code));

    if (NULL == request_handle)
    {
        UMS_LOG_ERROR(("Invalid Input received "));
    }
    else
    {
        ret_status = UMS_CDSS_TFM_SetTransfmQueuePositionResp(request_handle,
                                                              upnp_error_code);
    }

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}


#endif /* UMS_PRJ_USE_TRANSFORMS */

SYSTEM_STATUS UMS_CDS_SendGetOfferDetailsResp(void      *request_handle,
                                              uint32_t  upnp_error_code,
                                              uint8_t   entitlement_type,
                                              uint8_t   entitlement_status,
                                              uint8_t   *currency_code,
                                              uint8_t   price_str_len,
                                              uint8_t   *price_str,
                                              uint8_t   num_problem,
                                              uint32_t  *problem_arr,
                                              uint32_t  user_problem,
                                              bool      pin_required)
{
    SYSTEM_STATUS ret_status = UMS_CDS_STATUS_OK;

    UMS_LOG_FN_ENTRY();
    UMS_LOG_PARAMS(("request_handle=0x%x upnp_error_code=%u",
                     request_handle, upnp_error_code));

    if (request_handle == NULL)
    {
        UMS_LOG_ERROR(("Invalid parameter"));
        ret_status = UMS_CDS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        ret_status = UMS_CDSS_SendGetOfferDetailsResp(request_handle,
                                                        upnp_error_code,
                                                        entitlement_type,
                                                        entitlement_status,
                                                        currency_code,
                                                        price_str_len,
                                                        price_str,
                                                        num_problem,
                                                        problem_arr,
                                                        user_problem,
                                                        pin_required);
    }

    UMS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

