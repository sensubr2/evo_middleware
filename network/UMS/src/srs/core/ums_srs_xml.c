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
 */

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

/*
   For Evolution ums_diag.h has to be included before systemutil_xml_private.h
   as it uses #defines for BOOLEAN TRUE/FALSE which are defined as enum in one of
   header referred inside diag_log.h causing compilation error.
*/
#include "ums_diag.h"

#include "system_common.h"
#include "systemutil_xml.h"

#include "ums_common.h"
#include "ums_common_priv.h"
#include "ustring.h"
#include "ums_mem.h"
#include "ums_conv.h"
#include "ums_ixml.h"
#include "ums_av.h"
#include "ums_mdate.h"
#include "ums_format.h"
#include "ums_srs_props.h"

#include "ums_srs_xml.h"



/*****************/
/* Local defines */
/*****************/

#define INFINITY       "INFINITY"
#define NOW            "NOW"

#define SRS_SCHEMA_LOC "urn:schemas-upnp-org:av:srs "           \
                       "http://www.upnp.org/schemas/av/srs.xsd"

/***************/
/* Local types */
/***************/

/** Structure to record property types used by particular attributes */
struct srs_property_type
{
    enum ums_srs_property prop;
    const UMS_String *type_string; /* Pointer to one of the strings below */
};

/**********************/
/* Exported functions */
/**********************/

/** Add an SRS property to a booking.
 *
 * The property may be encoded as an element or an attribute.
 *
 * @param[in] item - SRS item to add properties to.
 *
 * @param[in] prop - SRS property to add.
 *
 * @param[in] upnp_val - the value as text.
 *
 * @param[out] new_el - the created (or located) element.
 *
 * @retval #UMS_STATUS_OK - property added.
 *
 * @retval #UMS_STATUS_FAILED - generic error.
 */
static SYSTEM_STATUS add_prop(SYSTEMUTIL_XML_Element_t item,
                              enum ums_srs_property prop,
                              const UMS_String upnp_val,
                              SYSTEMUTIL_XML_Element_t *new_el)
{
    const UMS_String upnp_el;
    const UMS_String upnp_at;
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    SYSTEM_STATUS st;

    UMS_DECLARE_FN();

    UMS_SRSS_PROP_GetElAttr(prop, &upnp_el, &upnp_at);
    if (upnp_el != NULL)
    {
        SYSTEMUTIL_XML_Element_t el = NULL;
        SYSTEMUTIL_XML_NodeList_t nl;

        /* Check for any SRS NDS proprietary properties */
        if (prop != UMS_PROP_SRS_RT_ID)
        {
            /* The qualified name is returned i.e. prefixed with 'srs:'
             * The SRS doc defines a default namespace so we need to strip this
             * off before adding it.
             */
            if (strncmp("srs:", (const char *)upnp_el, 4u) == 0)
            {
                upnp_el += 4u;
            }
            else
            {
                /* Output an error, as we're not expecting to output
                 * non-srs properties in RecordScheduleParts */
                UMS_LOG_ERROR(("Prefix is not srs: %s", upnp_el));
            }
        }

        /* Check if we already have the element */
        nl = SYSTEMUTIL_XML_Element_getElementsByTagName(item, upnp_el);
        if (nl != NULL)
        {
            SYSTEMUTIL_XML_Node_t node;

            node = SYSTEMUTIL_XML_NodeList_item(nl, 0u);
            el = (SYSTEMUTIL_XML_Element_t) node;

            SYSTEMUTIL_XML_NodeList_free(nl);
        }

        if (upnp_at == NULL)
        {
            const UMS_String el_value = NULL;

            if (el != NULL)
            {
                el_value = UMS_IXML_GetChildTextNodeValue(el);
            }

            if ((el != NULL) && (el_value == NULL))
            {
                /* The attribute property has already been added
                 * with an empty element property value.
                 * Add the element property value. */
                st = UMS_IXML_AppendNewTextNode(el, upnp_val);
            }
            else
            {
                /* The element does not yet exist or this
                 * is a multi valued property. */
                st = UMS_IXML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)item,
                                                            upnp_el, upnp_val, &el);
            }

            if (SYSTEM_STATUS_IS_OK(st))
            {
                status = UMS_STATUS_OK;
            }
        }
        else
        {
            if (el == NULL)
            {
                /* No existing element, so create it */
                st = UMS_IXML_AppendNewChildElement((SYSTEMUTIL_XML_Node_t) item,
                                                    upnp_el, &el);
                if (!SYSTEM_STATUS_IS_OK(st))
                {
                    el = NULL;
                }
            }

            if (el != NULL)
            {
                st = SYSTEMUTIL_XML_Element_setAttribute(el, upnp_at, upnp_val);
                if (SYSTEM_STATUS_IS_OK(st))
                {
                    status = UMS_STATUS_OK;
                }
                else
                {
                    UMS_LOG_ERROR(("SYSTEMUTIL_XML_Element_setAttribute "
                                   "failed (0x%08x)",
                                   st));
                }
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if (new_el != NULL)
            {
                *new_el = el;
            }
        }
    }

    return status;
}

/** Create an empty SRS document including an optional proprietary namespace.
 *
 * @param[in] nds_ns - NDS proprietary namespace (may be NULL).
 *
 * @param[out] doc - The created document will be returned in this
 * pointer. The caller should call SYSTEMUTIL_XML_Document_free to
 * release the document.
 *
 * @retval #UMS_STATUS_OK - Document created.
 *
 * @retval #UMS_STATUS_FAILED - Generic error.
 */
static SYSTEM_STATUS create_srs_doc(const UMS_String nds_ns,
                                    SYSTEMUTIL_XML_Document_t *doc)
{
    SYSTEMUTIL_XML_Document_t d;
    SYSTEMUTIL_XML_Element_t srs_el;
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    SYSTEM_STATUS st;

    UMS_DECLARE_FN();

    st = UMS_IXML_CreateDocument(&d);
    if (SYSTEM_STATUS_IS_OK(st))
    {
        /* Add the root element and set a default namespace. */
        st = UMS_IXML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) d,
                                     U("srs"), U("xmlns"),
                                     U(NSURI_AV_SRS),
                                     &srs_el);
        if (SYSTEM_STATUS_IS_OK(st))
        {
            if (nds_ns != NULL)
            {
                /* Add NDS proprietary namespace. */
                st = SYSTEMUTIL_XML_Element_setAttribute(srs_el, U("xmlns:vx"),
                                                         nds_ns);
                if (!SYSTEM_STATUS_IS_OK(st))
                {
                    UMS_LOG_WARN(("SYSTEMUTIL_XML_Element_setAttribute "
                                  "failed (0x%08x)",
                                  st));
                }
            }

            /* Add SRS schema location attributes. */
            st = SYSTEMUTIL_XML_Element_setAttribute(srs_el, U("xmlns:xsi"),
                                                     U(NSURI_XSI_SCHEMA));
            if (!SYSTEM_STATUS_IS_OK(st))
            {
                UMS_LOG_WARN(("SYSTEMUTIL_XML_Element_setAttribute "
                              "failed (0x%08x)",
                              st));
            }

            st = SYSTEMUTIL_XML_Element_setAttribute(srs_el,
                                                     U("xsi:schemaLocation"),
                                                     U(SRS_SCHEMA_LOC));
            if (!SYSTEM_STATUS_IS_OK(st))
            {
                UMS_LOG_WARN(("SYSTEMUTIL_XML_Element_setAttribute "
                              "failed (0x%08x)",
                              st));
            }

            *doc = d;
            status = UMS_STATUS_OK;
        }
        else
        {
            SYSTEMUTIL_XML_Document_free(d);
        }
    }

    return status;
}

/**********************/
/* Exported functions */
/**********************/

SYSTEM_STATUS UMS_SRSS_XML_CreateVxNs(const UMS_String nds_ns,
                                      SYSTEMUTIL_XML_Document_t *doc)
{
    return (create_srs_doc(nds_ns, doc));
}

SYSTEM_STATUS UMS_SRSS_XML_Create(SYSTEMUTIL_XML_Document_t *doc)
{
    return (create_srs_doc(NULL, doc));
}

SYSTEM_STATUS UMS_SRSS_XML_AddBooking(SYSTEMUTIL_XML_Document_t doc,
                                      const UMS_String srs_id,
                                      SYSTEMUTIL_XML_Element_t *item)
{
    SYSTEMUTIL_XML_Element_t srs_el;
    SYSTEMUTIL_XML_Element_t item_el;
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    SYSTEM_STATUS st;

    UMS_DECLARE_FN();

    /* Just assume we've been passed an <srs> document. */
    srs_el = UMS_IXML_DocGetFirstElement(doc);
    if (srs_el != NULL)
    {
        st = UMS_IXML_AppendNewChildElement((SYSTEMUTIL_XML_Node_t) srs_el,
                                             U("item"), &item_el);
        if (SYSTEM_STATUS_IS_OK(st))
        {
            st = SYSTEMUTIL_XML_Element_setAttribute(item_el, U("id"), srs_id);

            if (SYSTEM_STATUS_IS_OK(st))
            {
                *item = item_el;
                status = UMS_STATUS_OK;
            }
            else
            {
                UMS_LOG_ERROR(("SYSTEMUTIL_XML_Element_setAttribute "
                               "failed (0x%08x)",
                               st));

                /* Cleanly remove the item */
                (void) SYSTEMUTIL_XML_Node_removeChild(
                    (SYSTEMUTIL_XML_Node_t) srs_el,
                    (SYSTEMUTIL_XML_Node_t) item_el,
                    (SYSTEMUTIL_XML_Node_t *) &item_el);

                SYSTEMUTIL_XML_Element_free(item_el);
            }
        }
    }

    return status;
}

SYSTEM_STATUS UMS_SRSS_XML_AddCDSRefProps(SYSTEMUTIL_XML_Element_t item,
                                          const UMS_String doc,
                                          const UMS_String cds_id,
                                          const UMS_String obj_prop,
                                          const UMS_String link_id)
{
    SYSTEMUTIL_XML_Element_t oid = NULL;
    SYSTEMUTIL_XML_Element_t ref = NULL;
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    SYSTEM_STATUS st;
    bool oid_created = false;
    bool ref_created = false;

    UMS_DECLARE_FN();

    st = UMS_IXML_AppendNewChildElement((SYSTEMUTIL_XML_Node_t) item,
                                         obj_prop, &oid);
    if (SYSTEM_STATUS_IS_OK(st))
    {
        oid_created = true;

        st = UMS_IXML_AppendNewTextNode(oid, cds_id);

        if (SYSTEM_STATUS_IS_OK(st))
        {
            /* only add the link attribute if there are CDS properties */
            if (doc == NULL)
            {
                status = UMS_STATUS_OK;
            }
            else
            {
                st = SYSTEMUTIL_XML_Element_setAttribute(oid, U("link"), link_id);
                if (!SYSTEM_STATUS_IS_OK(st))
                {
                    UMS_LOG_WARN(("SYSTEMUTIL_XML_Element_setAttribute failed (0x%08x) "
                                  "to set link attribute", st));
                }
            }
        }
    }

    /* only add cdsReference if there are CDS properties */
    if (SYSTEM_STATUS_IS_OK(st) && (doc != NULL))
    {
        st = UMS_IXML_AppendNewChildElement((SYSTEMUTIL_XML_Node_t) item,
                                             U("cdsReference"), &ref);

        if (SYSTEM_STATUS_IS_OK(st))
        {
            ref_created = true;

            st = SYSTEMUTIL_XML_Element_setAttribute(ref, U("link"), link_id);

            if (SYSTEM_STATUS_IS_OK(st))
            {
                st = UMS_IXML_AppendNewTextNode(ref, doc);
                if (SYSTEM_STATUS_IS_OK(st))
                {
                    status = UMS_STATUS_OK;
                }
            }
            else
            {
                UMS_LOG_WARN(("SYSTEMUTIL_XML_Element_setAttribute "
                              "failed (0x%08x) to set link attribute",
                              st));
            }
        }
    }

    if (status != UMS_STATUS_OK)
    {
        if (ref_created)
        {
            (void) SYSTEMUTIL_XML_Node_removeChild((SYSTEMUTIL_XML_Node_t)item,
                                                   (SYSTEMUTIL_XML_Node_t)ref,
                                                   (SYSTEMUTIL_XML_Node_t *)&ref);
            SYSTEMUTIL_XML_Element_free(ref);
        }

        if (oid_created)
        {
            (void) SYSTEMUTIL_XML_Node_removeChild((SYSTEMUTIL_XML_Node_t)item,
                                                   (SYSTEMUTIL_XML_Node_t)oid,
                                                   (SYSTEMUTIL_XML_Node_t *)&oid);
            SYSTEMUTIL_XML_Element_free(oid);
        }
    }

    return status;
}

SYSTEM_STATUS UMS_SRSS_XML_AddUintProp(SYSTEMUTIL_XML_Element_t item,
                                       enum ums_srs_property prop,
                                       uint32_t val)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    enum ums_srs_prop_type sub_type;

    /* STR_FORMATTED_DURATION_STORAGE is the largest string storage required for
     * the property types which can be returned in upnp_val */
    uint8_t upnp_val[STR_FORMATTED_DURATION_STORAGE];

    /* Check for the different uint sub-types */
    sub_type = UMS_SRSS_PROP_GetType(prop);

    switch (sub_type)
    {
    case PROP_DDUR_S:
        if (val == UMS_DURATION_INF)
        {
            strncpy((char *)upnp_val, INFINITY,
                    sizeof(INFINITY));
        }
        else
        {
            UMS_FormatDuration(val, upnp_val);
        }
        break;

    case PROP_UINT:
    default:
        UMS_FormatUint32(val, upnp_val);
        break;
    }

    if (status == UMS_STATUS_OK)
    {
        status = add_prop(item, prop, upnp_val, NULL);
    }

    return status;
}

SYSTEM_STATUS UMS_SRSS_XML_AddUint64Prop(SYSTEMUTIL_XML_Element_t item,
                                         enum ums_srs_property prop,
                                         xuint64_t val)
{
    uint8_t upnp_val[STR_FORMATTED_UINT64_STORAGE];

    UMS_FormatXuint64(val, upnp_val);

    return add_prop(item, prop, upnp_val, NULL);
}

SYSTEM_STATUS UMS_SRSS_XML_AddUMSStringProp(SYSTEMUTIL_XML_Element_t item,
                                            enum ums_srs_property prop,
                                            const UMS_String upnp_val)
{
    return (add_prop(item, prop, upnp_val, NULL));
}

SYSTEM_STATUS UMS_SRSS_XML_AddLocatorProp(SYSTEMUTIL_XML_Element_t item,
                                          enum ums_srs_property prop,
                                          SYSTEMLOCATOR_Handle val)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    UMS_String upnp_val;

    UMS_DECLARE_FN();

    /* SRS program code should always be encoded as an internal URI. */
    if (prop == UMS_PROP_SRS_PROG_CODE)
    {
        upnp_val = UMS_FormatInternalURI(val);
    }
    else
    {
        upnp_val = UMS_FormatLocator(val);
    }

    if (upnp_val != NULL)
    {
        status = add_prop(item, prop, upnp_val, NULL);

        (void) UMS_SV_free(upnp_val);
    }

    return status;
}

SYSTEM_STATUS UMS_SRSS_XML_AddTimeProp(SYSTEMUTIL_XML_Element_t item,
                                       enum ums_srs_property prop,
                                       SYSTEMTIME_TIMEDATE val)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    uint8_t upnp_val[STR_FORMATTED_DATE_TIME_STORAGE];

    if (val == UMS_TIME_NOW)
    {
        strncpy((char *)upnp_val, NOW, sizeof(NOW));
    }
    else
    {
        status = UMS_FormatUtcTime(val, upnp_val);
    }

    if (status == UMS_STATUS_OK)
    {
        status = add_prop(item, prop, upnp_val, NULL);
    }

    return status;
}

SYSTEM_STATUS UMS_SRSS_XML_AddMdateProp(SYSTEMUTIL_XML_Element_t item,
                                        enum ums_srs_property prop,
                                        const struct UMS_BM_Mdate *val)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    uint32_t num_strings;

    if (UMS_MD_NumStrings(val, &num_strings) == UMS_STATUS_OK)
    {
        uint32_t idx = 0u;
        UMS_String time_str;

        do
        {
            status = UMS_MD_AsString(val, idx, &time_str);

            if (status == UMS_STATUS_OK)
            {
                status = add_prop(item, prop, time_str, NULL);

                (void)UMS_SV_free(time_str);
            }
        } while ((++idx < num_strings) && (status == UMS_STATUS_OK));
    }

    return status;
}

SYSTEM_STATUS UMS_SRSS_XML_ValidateNode(SYSTEMUTIL_XML_Node_t node,
                                        const UMS_String ns_uri_exp,
                                        const UMS_String ele_name_exp)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    const UMS_String node_ele_name;
    const UMS_String node_ns_uri;

    node_ns_uri = SYSTEMUTIL_XML_Node_getNamespaceURI(node);
    if (node_ns_uri != NULL)
    {
        if (ustrcmp(node_ns_uri, ns_uri_exp) == 0)
        {
            node_ele_name = SYSTEMUTIL_XML_Node_getLocalName(node);
            if (node_ele_name != NULL)
            {
                if (ustrcmp(node_ele_name, ele_name_exp) == 0)
                {
                    ret_status = UMS_STATUS_OK;
                }
            }
        }
    }

    return ret_status;
}

