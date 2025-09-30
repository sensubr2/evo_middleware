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

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "system_common.h"
#include "systemutil_xml.h"

#include "ums_common_priv.h"
#include "ums_ixml.h"
#include "ums_dxml.h"
#include "ums_dxml_help.h"

SYSTEM_STATUS UMS_DXMLH_getUpnpRespDoc(struct dxml_doc *xdoc)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_INTERNAL_ERROR;
    uint32_t size;
    uint8_t *buff;

    buff = UMS_IXML_GetOutputBuffer(&size);

    if (buff != NULL)
    {
        status = UMS_DXML_create_doc(xdoc, buff, (size_t)size);
    }

    return status;
}

SYSTEM_STATUS UMS_DXMLH_finaliseUpnpRespDoc(struct dxml_doc *xdoc,
                                            uint8_t **buff,
                                            size_t *len)
{
    SYSTEM_STATUS status;

    status = UMS_DXML_close_doc(xdoc, len);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        *buff = UMS_DXML_get_buffer(xdoc);
    }

    return status;
}

void UMS_DXMLH_releaseUpnpRespDoc(struct dxml_doc *xdoc)
{
    if (xdoc != NULL)
    {
        void *buff = UMS_DXML_get_buffer(xdoc);

        if (buff != NULL)
        {
            UMS_IXML_ReleaseOutputBuffer(buff);
        }

        memset(xdoc, 0, sizeof(*xdoc));
    }
}

SYSTEM_STATUS UMS_DXMLH_appendElementNS(struct dxml_doc *xdoc,
                                        const uint8_t *element_name,
                                        const uint8_t *attr_ns_node_name,
                                        const uint8_t *attr_ns_value)
{
    SYSTEM_STATUS retval;

    retval = UMS_DXML_open_element(xdoc,
                                   element_name);

    if (SYSTEM_STATUS_IS_OK(retval))
    {
        retval = UMS_DXML_add_attribute(xdoc,
                                        attr_ns_node_name,
                                        attr_ns_value);

    }

    return retval;
}

SYSTEM_STATUS UMS_DXMLH_appendElementTextNode(struct dxml_doc *xdoc,
                                              const uint8_t *element_name,
                                              const uint8_t *text)
{
    SYSTEM_STATUS retval = UMS_DXML_open_element(xdoc,
                                                 element_name);

    if ((SYSTEM_STATUS_IS_OK(retval)) &&
        (text != NULL))
    {
        retval = UMS_DXML_add_text_node(xdoc, text);
    }

    /* having added a text node, we must close the parent element */
    if (SYSTEM_STATUS_IS_OK(retval))
    {
        retval = UMS_DXML_close_element(xdoc);
    }

    return retval;
}

SYSTEM_STATUS UMS_DXMLH_appendElementAndTextNodeUInt(struct dxml_doc *xdoc,
                                                     const uint8_t *element_name,
                                                     uint32_t val)
{
    uint8_t buffer[STR_FORMATTED_UINT_STORAGE];

    (void)snprintf((char *)buffer, sizeof(buffer), "%u", val);

    return UMS_DXMLH_appendElementTextNode(xdoc,
                                           element_name,
                                           buffer);
}

SYSTEM_STATUS UMS_DXMLH_addAttributeUint(struct dxml_doc *xdoc,
                                         const uint8_t *attr_name,
                                         uint32_t attr_val)
{
    uint8_t buffer[STR_FORMATTED_UINT_STORAGE];

    (void)snprintf((char *)buffer, sizeof(buffer), "%u", attr_val);

    return UMS_DXML_add_attribute(xdoc, attr_name, buffer);
}

