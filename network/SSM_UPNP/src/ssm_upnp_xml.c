/*
    Copyright (c) NDS Limited 2009

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

     Description:   SSM XML helper functions

*************************************************************************/

#include "systemutil_xml.h"
#include "systemutil_ctx.h"
#include "ssm_upnp_common.h"
#include "ssm_upnp_debug_private.h"
#include "ssm_upnp_xml_private.h"

#ifdef SSM_COMPONENT_TEST
extern SYSTEMUTIL_CTX_Context g_SSM_UPNP_TEST_ctx;
#endif


/**@brief Append new child element and text node
   @param[in] parent_xml_node Parent xml node
   @param[in] text
*/
SYSTEM_STATUS SSM_UPNP_XML_AppendChildElementAndText(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                       const char* child_element_name,
                                       const uint8_t* text)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_Element_t child_element = NULL;
    SYSTEMUTIL_XML_Text_t text_node = NULL;
#ifdef SSM_COMPONENT_TEST
    uint8_t *p = NULL;
#endif

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_XML_AppendChildElementAndText");

    if (SYSTEMUTIL_XML_Document_createElement(SYSTEMUTIL_XML_Node_getOwnerDocument(parent_xml_node),
                                              (const DOMString)child_element_name,
                                              &child_element) == SYSTEMUTIL_STATUS_OK)
    {
        SSM_UPNP_DBG_INFO(("Create child element"));
        if (SYSTEMUTIL_XML_Node_appendChild(parent_xml_node,(SYSTEMUTIL_XML_Node_t)child_element) == SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_INFO(("Append child element"));
            if (SYSTEMUTIL_XML_Document_createTextNode(SYSTEMUTIL_XML_Node_getOwnerDocument(parent_xml_node),
                                                       text,
                                                       (SYSTEMUTIL_XML_Node_t *)&text_node) == SYSTEMUTIL_STATUS_OK)
            {
                SSM_UPNP_DBG_INFO(("Create text node"));
                if (SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)child_element, (SYSTEMUTIL_XML_Node_t)text_node)== SYSTEMUTIL_STATUS_OK)
                {
                    SSM_UPNP_DBG_INFO(("Append text node"));
#ifdef SSM_COMPONENT_TEST
                    p = SYSTEMUTIL_XML_NodetoString((SYSTEMUTIL_XML_Node_t) child_element, g_SSM_UPNP_TEST_ctx);
                    SSM_UPNP_DBG_INFO(("SSM_UPNP_XML_AppendChildElementAndText %s", p));
                    SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
#endif
                    status = SSM_UPNP_STATUS_OK;
                }
            }
        }
        else
        {
            SYSTEMUTIL_XML_Element_free(child_element);
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Append new child element with namespace
   @param[in] parent_xml_node Parent xml node
   @param[in] child_element_name Child element name
   @param[in] namespaceURI namespace URI
   @param[in] attribute_name name of the attribute to be created
   @param[in] attribute_value attribute value
   @param[out] child_element
*/
SYSTEM_STATUS SSM_UPNP_XML_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                    SYSTEMUTIL_XML_Element_t *child_element,
                                    const uint8_t* child_element_name,
                                    const char* namespaceURI,
                                    const uint8_t* attribute_name,
                                    const uint8_t* attribute_value)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_Element_t new_element = NULL;
#ifdef SSM_COMPONENT_TEST
    uint8_t *p = NULL;
#endif

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_XML_AppendNewChildElementNS");

    /*Create child element*/
    if (SYSTEMUTIL_XML_Document_createElement(SYSTEMUTIL_XML_Node_getOwnerDocument(parent_xml_node),
                                              child_element_name,
                                              &new_element) == SYSTEMUTIL_STATUS_OK)
    {
        if (SYSTEMUTIL_XML_Node_appendChild(parent_xml_node,(SYSTEMUTIL_XML_Node_t) new_element) == SYSTEMUTIL_STATUS_OK)
        {
            if (SYSTEMUTIL_XML_Element_setAttribute(new_element,
                                         attribute_name,
                                         attribute_value) == SYSTEMUTIL_STATUS_OK)
            {
#ifdef SSM_COMPONENT_TEST
                p = SYSTEMUTIL_XML_NodetoString((SYSTEMUTIL_XML_Node_t) new_element, g_SSM_UPNP_TEST_ctx);
                SSM_UPNP_DBG_INFO(("Appended new child element %s", p));
                SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
#endif
                status = SSM_UPNP_STATUS_OK;
                *child_element = new_element;
            }
            else
            {
                SSM_UPNP_DBG_ERROR(("Failed to set attribute %s", attribute_name));
            }
        }
    }


    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Append new child element with namespace and text
   @param[in] parent_xml_node Parent xml node
   @param[in] child_element_name Child element name
   @param[in] namespaceURI namespace URI
   @param[in] attribute_name name of the attribute to be created
   @param[in] attribute_value attribute value
   @param[in] text
   @param[out] child_element
*/
SYSTEM_STATUS SSM_UPNP_XML_AppendNewChildElementNSWithText(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                    const uint8_t* child_element_name,
                                    const char* namespaceURI,
                                    const uint8_t* attribute_name,
                                    const uint8_t* attribute_value,
                                    const uint8_t* text)
{
    SYSTEMUTIL_XML_Element_t child_element = NULL;

    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;

    SYSTEMUTIL_XML_Text_t text_node = NULL;

#ifdef SSM_COMPONENT_TEST
    uint8_t *p = NULL;
#endif

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_XML_AppendNewChildElementNSWithText");

    /* Call the function to add child element in namespace */
    if (SSM_UPNP_XML_AppendNewChildElementNS(parent_xml_node,
                                         &child_element,
                                         (const uint8_t*)child_element_name,
                                         namespaceURI,
                                         attribute_name,
                                         attribute_value) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_DBG_WARN(("Failed to create child element"));
    }
    /* create the text node for this element */
    else if (SYSTEMUTIL_XML_Document_createTextNode(SYSTEMUTIL_XML_Node_getOwnerDocument(parent_xml_node),
                                                    text,
                                                    (SYSTEMUTIL_XML_Node_t *)&text_node) != SYSTEMUTIL_STATUS_OK)
    {
        SSM_UPNP_DBG_WARN(("Failed to create text node"));
    }
    else if (SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)child_element, (SYSTEMUTIL_XML_Node_t)text_node) != SYSTEMUTIL_STATUS_OK)
    {
        SSM_UPNP_DBG_WARN(("Failed append text node to new child element"));
    }
    else
    {
#ifdef SSM_COMPONENT_TEST
        p = SYSTEMUTIL_XML_NodetoString((SYSTEMUTIL_XML_Node_t) child_element, g_SSM_UPNP_TEST_ctx);
        SSM_UPNP_DBG_INFO(("SSM_UPNP_XML_AppendNewChildElementNSWithText %s", p));
        SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
#endif
        status = SSM_UPNP_STATUS_OK;
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


