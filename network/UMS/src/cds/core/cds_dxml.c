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

#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <stdio.h>

#include "system_common.h"

#include "ums_common.h"
#include "ums_diag.h"
#include "ums_cds.h"

#include "ums_dxml.h"
#include "ums_dxml_help.h"
#include "ums_av.h"
#include "ums_cfg.h"
#include "ustring.h"

#include "cds_dxml.h"

/*******************/
/* Local functions */
/*******************/

/** Adds an element node in the DIDL-Lite namespace.
 *
 * Common namespaces are declared in this element.
 *
 * An optional NDS proprietary namespace URL may be supplied. This should be
 * NULL if not required.
 *
 * @param[in] xdoc - result document
 * @param[in] ns_name - fully qualified name of the element node
 * @param[in] nds_ns - NDS proprietary namespace (may be NULL).
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
static SYSTEM_STATUS addNSElement(struct dxml_doc *xdoc,
                                  const UMS_String ns_name,
                                  const UMS_String nds_ns)
{
    SYSTEM_STATUS status;

    UMS_DECLARE_FN();

    /* Create an element with the "xmlns" attribute. */
    status = UMS_DXML_open_element(xdoc, ns_name);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        UMS_LOG_WARN(("Failed to create element and NS."));
    }
    else
    {
        status = UMS_DXML_add_attribute(xdoc, U("xmlns"), U(NSURI_DIDL_LITE));

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_WARN(("Failed to create element and NS."));
        }
        else
        {
            status = UMS_DXML_add_attribute(xdoc,
                                            U("xmlns:upnp"),
                                            U(NSURI_UPNP_CDS_MD));

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                UMS_LOG_WARN(("Failed to add upnp namespace (0x%08x).",
                              status));
            }
        }
    }

    if (SYSTEM_STATUS_IS_OK(status) && (nds_ns != NULL))
    {
        status = UMS_DXML_add_attribute(xdoc,
                                        U("xmlns:vx"),
                                        nds_ns);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_WARN(("Failed to add vx namespace (0x%08x).",
                          status));
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = UMS_DXML_add_attribute(xdoc,
                                        U("xmlns:dc"),
                                        U(NSURI_DUBLIN_CORE));

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_WARN(("Failed to add dc namespace (0x%08x).",
                          status));
        }
    }

    return status;
}

/**********************/
/* Exported functions */
/**********************/

SYSTEM_STATUS UMS_CDSS_DXML_AddDIDLLiteNSElement(struct dxml_doc *xdoc,
                                                const UMS_String nds_ns)
{
    return (addNSElement(xdoc, U("DIDL-Lite"), nds_ns));
}

SYSTEM_STATUS UMS_CDSS_DXML_AddContainerNode(struct dxml_doc *xdoc,
                                             const UMS_String parent_id,
                                             const UMS_String id,
                                             uint32_t child_count,
                                             bool restricted,
                                             bool searchable)
{
    SYSTEM_STATUS status;
    const struct UMS_Configuration *cfg = UMS_GetConfiguration();

    UMS_DECLARE_FN();

    status = UMS_DXML_open_element(xdoc, U("container"));

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        UMS_LOG_ERROR(("Failed to add node (0x%08x)", status));
    }
    else
    {
        /* add id attribute */
        status = UMS_DXML_add_attribute(xdoc, U("id"), id);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add id (0x%08x).", status));
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = UMS_DXML_add_attribute(xdoc, U("parentID"), parent_id);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add parentID (0x%08x).", status));
        }
    }

    if (SYSTEM_STATUS_IS_OK(status) && (cfg->cds_options.add_child_count_prop == true)
        && (child_count != UMS_CDS_CHILD_COUNT_NOT_AVAIL))
    {
        /* add child count attribute */
        status = UMS_DXMLH_addAttributeUint(xdoc, U("childCount"), child_count);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add child_count (0x%08x).", status));
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        uint32_t val = restricted ? 1u : 0u;

        /* add restricted attribute */
        status = UMS_DXMLH_addAttributeUint(xdoc, U("restricted"), val);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add restricted (0x%08x).", status));
        }
    }

    if ((cfg->cds_options.add_searchable_prop == true) && SYSTEM_STATUS_IS_OK(status))
    {
        uint32_t val = searchable ? 1u : 0u;

        /* add restricted attribute */
        status = UMS_DXMLH_addAttributeUint(xdoc, U("searchable"), val);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add searchable (0x%08x).", status));
        }
    }

    return status;
}

SYSTEM_STATUS UMS_CDSS_DXML_AddItemNode(struct dxml_doc *xdoc,
                                        const UMS_String parent_id,
                                        const UMS_String id,
                                        const UMS_String ref_id,
                                        bool restricted)
{
    SYSTEM_STATUS status;

    UMS_DECLARE_FN();

    status = UMS_DXML_open_element(xdoc, U("item"));

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        UMS_LOG_ERROR(("Failed to add item node (0x%08x).", status));
    }
    else
    {
        /* add id attribute */
        status = UMS_DXML_add_attribute(xdoc, U("id"), id);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add item id (0x%08x).", status));
        }
    }

    if ((SYSTEM_STATUS_IS_OK(status)) && (ref_id[0] != 0u))
    {
        /* add refID attribute */
        status = UMS_DXML_add_attribute(xdoc, U("refID"), ref_id);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add item refID (0x%08x).", status));
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        uint32_t val = restricted ? 1u : 0u;

        /* add restricted attribute */
        status = UMS_DXMLH_addAttributeUint(xdoc, U("restricted"), val);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add restricted (0x%08x).", status));
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* add parent ID attribute */
        status = UMS_DXML_add_attribute(xdoc, U("parentID"), parent_id);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add item parentID (0x%08x).", status));
        }
    }

    return status;
}

SYSTEM_STATUS UMS_CDSS_DXML_AddVxUpdateDataNSElement(struct dxml_doc *xdoc)
{
    const UMS_String nds_ns;

    nds_ns = (const UMS_String)UMS_GetConfiguration()->common_options.proprietary_ns;
    return (addNSElement(xdoc, U("vx:updateData"), nds_ns));
}

#ifdef UMS_PRJ_USE_TRANSFORMS
SYSTEM_STATUS UMS_CDSS_DXML_AddTransformNSElement(struct dxml_doc *xdoc,
                                                  const UMS_String ele_name,
                                                  const UMS_String namespace_val,
                                                  const UMS_String schema_loc)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_OK;
    UMS_DECLARE_FN();

    /* Create an element and add the xmlns attribute */
    status = UMS_DXMLH_appendElementNS(xdoc, ele_name, U("xmlns"),
                                       namespace_val);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        UMS_LOG_ERROR(("Failed to add item xmlns elememt (0x%08x).", status));
    }
    else
    {
        /* add xmlns:xsd attribute */
        status = UMS_DXML_add_attribute(xdoc, U("xmlns:xsd"), U(NSURI_XML_SCHEMA));

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add item xmlns:xsd (0x%08x).", status));
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* add xmlns:xsi attribute */
        status = UMS_DXML_add_attribute(xdoc, U("xmlns:xsi"), U(NSURI_XSI_SCHEMA));

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add item xmlns:xsi (0x%08x).", status));
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* add xsi:schemaLocation attribute */
        status = UMS_DXML_add_attribute(xdoc, U("xsi:schemaLocation"), schema_loc);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_ERROR(("Failed to add item xsi:schemaLocation (0x%08x).", status));
        }
    }

    return status;
}
#endif /* UMS_PRJ_USE_TRANSFORMS */

