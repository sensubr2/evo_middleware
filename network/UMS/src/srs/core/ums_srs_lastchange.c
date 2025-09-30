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

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "system_common.h"
#include "systemutil_xml.h"

#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_ixml.h"
#include "ustring.h"
#include "ums_av.h"

#include "ums_srs_lastchange.h"



/*******************/
/* Local Functions */
/*******************/

/**
 * Adds an element to the supplied LastChange document that represents an update
 * to a recordSchedule or recordTask instance.
 *
 * @param[in,out] doc - LastChange document.
 *
 * @param[in] ele_name - element name to add.
 *
 * @param[in] srs_id - object id of updated recordSchedule or recordTask instance.
 *
 * @param[in] update_id - value of StateUpdateID state variable at the time of
 * the update.
 */
static SYSTEM_STATUS addSRSelement(SYSTEMUTIL_XML_Document_t doc,
                                   const UMS_String ele_name,
                                   const UMS_String srs_id,
                                   uint32_t update_id)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    SYSTEM_STATUS status;
    SYSTEMUTIL_XML_Element_t state_event_ele;
    SYSTEMUTIL_XML_Element_t new_element_node;

    /* get child <StateEvent> element that we're going to append new
     * element on to.
     */
    state_event_ele = UMS_IXML_DocGetFirstElement(doc);

    if (state_event_ele != NULL)
    {
        status = SYSTEMUTIL_XML_Document_createElement(doc,
                                                       ele_name,
                                                       &new_element_node);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            char update_str[STR_FORMATTED_UINT_STORAGE];

            (void)snprintf(update_str, sizeof(update_str), "%u", update_id);

            status = SYSTEMUTIL_XML_Element_setAttribute(
                                new_element_node,
                                U("updateID"),
                                (UMS_String)update_str);

            if (SYSTEM_STATUS_IS_OK(status))
            {
                status = SYSTEMUTIL_XML_Element_setAttribute(
                                    new_element_node,
                                    U("objectID"),
                                    srs_id);

                if (SYSTEM_STATUS_IS_OK(status))
                {
                    status = SYSTEMUTIL_XML_Node_appendChild(
                                    (SYSTEMUTIL_XML_Node_t)state_event_ele,
                                    (SYSTEMUTIL_XML_Node_t)new_element_node);

                    if (SYSTEM_STATUS_IS_OK(status))
                    {
                        ret_status = UMS_STATUS_OK;
                    }
                }
            }

            if (ret_status == UMS_STATUS_FAILED)
            {
                SYSTEMUTIL_XML_Element_free(new_element_node);
            }
        }
    }

    return ret_status;
}


/**********************/
/* Exported functions */
/**********************/


SYSTEM_STATUS UMS_SRSS_LC_Create(SYSTEMUTIL_XML_Document_t *doc)
{
    SYSTEM_STATUS ret_status = UMS_STATUS_FAILED;
    SYSTEM_STATUS status;
    SYSTEMUTIL_XML_Element_t new_element_node;

    status = UMS_IXML_CreateDocument(doc);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = UMS_IXML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) *doc,
                                         U("StateEvent"), U("xmlns"),
                                         U(NSURI_AV_SRS_EVENT),
                                         &new_element_node);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = SYSTEMUTIL_XML_Element_setAttribute(
                                new_element_node,
                                U("xmlns:xsi"),
                                U(NSURI_XSI_SCHEMA));

            if (SYSTEM_STATUS_IS_OK(status))
            {
                status = SYSTEMUTIL_XML_Element_setAttribute(
                                new_element_node,
                                U("xsi:schemaLocation"),
                                U("urn:schemas-upnp-org:av:srs-event "
                                "http://www.upnp.org/schemas/av/srs-event.xsd"));

                if (SYSTEM_STATUS_IS_OK(status))
                {
                    ret_status = UMS_STATUS_OK;
                }
            }
        }

        if (ret_status == UMS_STATUS_FAILED)
        {
            SYSTEMUTIL_XML_Document_free(*doc);
        }
    }

    return ret_status;
}


SYSTEM_STATUS UMS_SRSS_LC_RSAdd(SYSTEMUTIL_XML_Document_t doc,
                                const UMS_String srs_id,
                                uint32_t update_id)
{
    return addSRSelement(doc,
                         U("RecordScheduleCreated"),
                         srs_id,
                         update_id);
}


SYSTEM_STATUS UMS_SRSS_LC_RSMod(SYSTEMUTIL_XML_Document_t doc,
                                const UMS_String srs_id,
                                uint32_t update_id)
{
    return addSRSelement(doc,
                         U("RecordScheduleModified"),
                         srs_id,
                         update_id);
}


SYSTEM_STATUS UMS_SRSS_LC_RSDel(SYSTEMUTIL_XML_Document_t doc,
                                const UMS_String srs_id,
                                uint32_t update_id)
{
    return addSRSelement(doc,
                         U("RecordScheduleDeleted"),
                         srs_id,
                         update_id);
}


SYSTEM_STATUS UMS_SRSS_LC_RTAdd(SYSTEMUTIL_XML_Document_t doc,
                                const UMS_String srs_id,
                                uint32_t update_id)
{
    return addSRSelement(doc,
                         U("RecordTaskCreated"),
                         srs_id,
                         update_id);
}


SYSTEM_STATUS UMS_SRSS_LC_RTMod(SYSTEMUTIL_XML_Document_t doc,
                                const UMS_String srs_id,
                                uint32_t update_id)
{
    return addSRSelement(doc,
                         U("RecordTaskModified"),
                         srs_id,
                         update_id);
}


SYSTEM_STATUS UMS_SRSS_LC_RTDel(SYSTEMUTIL_XML_Document_t doc,
                                const UMS_String srs_id,
                                uint32_t update_id)
{
    return addSRSelement(doc,
                         U("RecordTaskDeleted"),
                         srs_id,
                         update_id);
}

