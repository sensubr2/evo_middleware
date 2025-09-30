/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "system_common.h"
#include "systemutil_xml.h"
#include "systemutil_thread.h"
#include "systemutil_ctx.h"

#include "ncm_xml.h"

#include <ncm_server_memory.h>
#include <ncm_server_util.h>
#include <ncm_common.h>



/***************************************************************************
 *          Defines
 ***************************************************************************/

/** Maximum length of a printf string formatted with %u */
#define STR_FORMATTED_UINT_STORAGE      (10 + 1)



/***************************************************************************
 *          Static variables
 ***************************************************************************/
 
/** Copy of common context */
static SYSTEMUTIL_CTX_Context f_ctx = NULL;


/***************************************************************************
 *          Public Functions
 ***************************************************************************/

SYSTEM_STATUS NCM_XML_Init(SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEM_STATUS l_su_status = SYSTEMUTIL_STATUS_OK;

    NCM_LOG_FN_ENTRY("NCM_XML_Init");

    /* Get context. */
    f_ctx = ctx;
    if (NULL == f_ctx)
    {
        NCM_LOG_ERROR(("Failed to get context for ncm_xml (0x%08x)", l_status));
    }
    else
    {
        /* Initialise sysutil_xml. */
        l_su_status = SYSTEMUTIL_XML_Init();
        if (!SYSTEM_STATUS_IS_OK(l_su_status))
        {
            NCM_LOG_ERROR(("Failed to initialise sysutil_xml: %#x.",
                          l_su_status));

            /* Release context. */
            f_ctx = NULL;
            l_status = NCM_STATUS_FAILURE;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS NCM_XML_Term(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEM_STATUS l_su_status = SYSTEMUTIL_STATUS_OK;

    NCM_LOG_FN_ENTRY("NCM_XML_Term");

    if (f_ctx != NULL)
    {
        /* Terminate systemutil_xml. */
        l_su_status = SYSTEMUTIL_XML_Term();
        if (!SYSTEM_STATUS_IS_OK(l_su_status))
        {
            NCM_LOG_ERROR(("Failed to terminate sysutil_xml from ncm_xml: %#x.",
                          l_su_status));
            l_status = NCM_STATUS_FAILURE;
        }

        /* Always release context. */
        f_ctx = NULL;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEMUTIL_XML_Element_t NCM_XML_doc_getFirstElement(SYSTEMUTIL_XML_Document_t doc)
{
    SYSTEMUTIL_XML_Node_t top = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("NCM_XML_doc_getFirstElement");

    top = SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)doc);
    while (top != NULL)
    {
        if (SYSTEMUTIL_XML_Node_getNodeType(top) == eELEMENT_NODE)
        {
            break;
        }

        top = SYSTEMUTIL_XML_Node_getNextSibling(top);
    }

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return (SYSTEMUTIL_XML_Element_t)top;
}


SYSTEMUTIL_XML_Element_t NCM_XML_node_getNextElement(SYSTEMUTIL_XML_Node_t nodeptr)
{
    SYSTEMUTIL_XML_Node_t top = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("NCM_XML_node_getNextElement");

    top = SYSTEMUTIL_XML_Node_getNextSibling(nodeptr);
    while (top != NULL)
    {
        if (SYSTEMUTIL_XML_Node_getNodeType(top) == eELEMENT_NODE)
        {
            break;
        }

        top = SYSTEMUTIL_XML_Node_getNextSibling(top);
    }

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return (SYSTEMUTIL_XML_Element_t)top;
}


/* This function is written to assume that it is being passed an XML
 * fragment of the single text node inside an element,
 * e.g. <element>Text</element>.
 */
const DOMString NCM_XML_getChildTextNodeValue(SYSTEMUTIL_XML_Element_t parent)
{
    SYSTEMUTIL_XML_Node_t node = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    const DOMString string = NULL;

    NCM_LOG_FN_ENTRY("NCM_XML_getChildTextNodeValue");

    node = SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)parent);
    if (node != NULL)
    {
        if (SYSTEMUTIL_XML_Node_getNodeType(node) == eTEXT_NODE)
        {
            string = SYSTEMUTIL_XML_Node_getNodeValue(node);
        }
    }

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return string;
}


/* This function returns the first child node
 * under the supplied parent.
 */
SYSTEMUTIL_XML_Node_t NCM_XML_node_getFirstChildNode(SYSTEMUTIL_XML_Node_t nodeptr)
{
    SYSTEMUTIL_XML_Node_t test_node = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("NCM_XML_node_getFirstChildNode");

    test_node = SYSTEMUTIL_XML_Node_getFirstChild(nodeptr);

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return test_node;
}


/* This function returns the first matching node by qualified node
 * name under the supplied parent.
 */
SYSTEMUTIL_XML_Node_t NCM_XML_node_getChildNode(SYSTEMUTIL_XML_Node_t nodeptr,
                             const DOMString localname)
{
    SYSTEMUTIL_XML_Node_t test_node = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("NCM_XML_node_getChildNode");

    test_node = SYSTEMUTIL_XML_Node_getFirstChild(nodeptr);

    while (test_node != NULL)
    {
        const DOMString test_name = SYSTEMUTIL_XML_Node_getNodeName(test_node);

        if (test_name != NULL)
        {
            if (ncm_dstrcmp(test_name, localname) == 0)
            {
                break;
            }
        }

        test_node = SYSTEMUTIL_XML_Node_getNextSibling(test_node);
    }

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return test_node;
}


/* This function returns node name
 */
const DOMString NCM_XML_node_getNodeName(SYSTEMUTIL_XML_Node_t nodeptr)
{
    const DOMString test_name = NULL;

    NCM_LOG_FN_ENTRY("NCM_XML_node_getNodeName");

    test_name = SYSTEMUTIL_XML_Node_getNodeName(nodeptr);

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return test_name;
}


/* The following function assumes a node structure of the following sort:
 * <parent>
 *   <element_1>Text1</element_1>
 *   <element_2>Text2</element_2>
 *   <element_3>Text3</element_3>
 * </parent>
 */
const DOMString NCM_XML_node_getChildElementValue(SYSTEMUTIL_XML_Node_t nodeptr,
                                          const DOMString name)
{
    SYSTEMUTIL_XML_Node_t node;
    const DOMString value;

    NCM_LOG_FN_ENTRY("NCM_XML_node_getChildElementValue");

    value = NULL;
    node = NCM_XML_node_getChildNode(nodeptr, name);

    if (node != NULL)
    {
        if (SYSTEMUTIL_XML_Node_getNodeType(node) == eELEMENT_NODE)
        {
            value = NCM_XML_getChildTextNodeValue((SYSTEMUTIL_XML_Element_t)node);
        }
    }

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return value;
}


/* This function appends a text node to an existing element node */
SYSTEM_STATUS NCM_XML_appendNewTextNode(SYSTEMUTIL_XML_Element_t parent_node,
                                const DOMString text)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEM_STATUS l_su_status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_XML_Text_t text_node = SYSTEMUTIL_XML_TEXT_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Document_t owner_document = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("NCM_XML_appendNewTextNode");

    owner_document = SYSTEMUTIL_XML_Node_getOwnerDocument((SYSTEMUTIL_XML_Node_t)parent_node);

    l_su_status = SYSTEMUTIL_XML_Document_createTextNode(
                                          owner_document,
                                          text,
                                          (SYSTEMUTIL_XML_Node_t *)&text_node);
    if (!SYSTEM_STATUS_IS_OK(l_su_status))
    {
        l_status = ncm_server_util_convert_systemutil_status(l_su_status);
        goto Error;
    }

    l_su_status = SYSTEMUTIL_XML_Node_appendChild(
                                 (SYSTEMUTIL_XML_Node_t)parent_node,
                                 (SYSTEMUTIL_XML_Node_t)text_node);

    if (!SYSTEM_STATUS_IS_OK(l_su_status))
    {
        /* there is no dedicated text node free function */
        SYSTEMUTIL_XML_Node_free((SYSTEMUTIL_XML_Node_t)text_node);

        l_status = ncm_server_util_convert_systemutil_status(l_su_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/* The following function appends a new child element to an existing
 * parent node. */
SYSTEM_STATUS NCM_XML_appendNewChildElement(SYSTEMUTIL_XML_Node_t parent_node,
                          const DOMString element_name,
                          SYSTEMUTIL_XML_Element_t *new_element)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEM_STATUS l_su_status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_XML_Element_t new_element_node = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Document_t owner_document = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("NCM_XML_appendNewChildElement");

    owner_document = SYSTEMUTIL_XML_Node_getOwnerDocument(parent_node);

    l_su_status = SYSTEMUTIL_XML_Document_createElement(owner_document,
                                              element_name,
                                              &new_element_node);
    if (!SYSTEM_STATUS_IS_OK(l_su_status))
    {
        l_status = ncm_server_util_convert_systemutil_status(l_su_status);
        goto Error;
    }

    l_su_status = SYSTEMUTIL_XML_Node_appendChild(parent_node,
                                 (SYSTEMUTIL_XML_Node_t)new_element_node);

    if (!SYSTEM_STATUS_IS_OK(l_su_status))
    {
        SYSTEMUTIL_XML_Element_free(new_element_node);

        l_status = ncm_server_util_convert_systemutil_status(l_su_status);
        goto Error;
    }

    if (new_element != NULL)
    {
        *new_element = new_element_node;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/* The following function remove and free a child element from an existing
 * parent node. */
SYSTEM_STATUS NCM_XML_removeChildElement(
        SYSTEMUTIL_XML_Node_t parent_node,
        SYSTEMUTIL_XML_Element_t * element_node)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEM_STATUS l_su_status = SYSTEMUTIL_STATUS_OK;

    NCM_LOG_FN_ENTRY("NCM_XML_removeChildElement");

    l_su_status = SYSTEMUTIL_XML_Node_removeChild(parent_node,
            (SYSTEMUTIL_XML_Node_t)*element_node,
            NULL);
    if (!SYSTEM_STATUS_IS_OK(l_su_status))
    {
        NCM_LOG_ERROR(("SYSTEMUTIL_XML_Node_removeChild failed: %#x.", l_su_status));
        l_status = ncm_server_util_convert_systemutil_status(l_su_status);
        goto Error;
    }

    SYSTEMUTIL_XML_Element_free(*element_node);

    *element_node = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/* This function adds the following to an existing parent node:
 *
 * <element_name>text</element_name>
 */
SYSTEM_STATUS NCM_XML_appendChildElementAndTextNode(SYSTEMUTIL_XML_Node_t parent_node,
                                  const DOMString element_name,
                                  const DOMString text,
                                  SYSTEMUTIL_XML_Element_t *new_element)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_XML_Element_t new_element_node = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("NCM_XML_appendChildElementAndTextNode");

    l_status = NCM_XML_appendNewChildElement(parent_node,
                                       element_name,
                                       &new_element_node);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        goto Error;
    }

    if (text != NULL)
    {
        l_status = NCM_XML_appendNewTextNode(new_element_node, text);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            l_status = NCM_XML_removeChildElement(parent_node,
                    &new_element_node);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to remove child element: %#x.", l_status));
                goto Error;
            }

            goto Error;
        }
    }

    if (new_element != NULL)
    {
        *new_element = new_element_node;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/* This function formats an unsigned integer to a string and adds the
 * following to an existing parent node:
 *
 * <element_name>12345</element_name>
 */
SYSTEM_STATUS NCM_XML_appendChildElementAndTextNodeUInt(SYSTEMUTIL_XML_Node_t parent_node,
                                      const DOMString element_name,
                                      uint32_t val,
                                      SYSTEMUTIL_XML_Element_t *new_element)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint8_t buffer[STR_FORMATTED_UINT_STORAGE];

    NCM_LOG_FN_ENTRY("NCM_XML_appendChildElementAndTextNodeUInt");

    (void)snprintf((char *)buffer, sizeof(buffer), "%u", val);

    l_status = NCM_XML_appendChildElementAndTextNode(parent_node, element_name, buffer,
                                         new_element);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM_XML_appendChildElementAndTextNode failed: %#x.", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/* This function formats an unsigned integer to a string and adds an
 * attribute to an existing element with the provided name.
 */
SYSTEM_STATUS NCM_XML_elementSetAttributeUInt(SYSTEMUTIL_XML_Element_t element,
                            const DOMString attr_name,
                            uint32_t attr_val)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEM_STATUS l_su_status = SYSTEMUTIL_STATUS_OK;
    uint8_t buffer[STR_FORMATTED_UINT_STORAGE];

    NCM_LOG_FN_ENTRY("NCM_XML_elementSetAttributeUInt");

    (void)snprintf((char *)buffer, sizeof(buffer), "%u", attr_val);

    l_su_status = SYSTEMUTIL_XML_Element_setAttribute(element,
                                                 attr_name,
                                                 buffer);
    if (!SYSTEM_STATUS_IS_OK(l_su_status))
    {
        NCM_LOG_ERROR(("SYSTEMUTIL_XML_Element_setAttribute failed: %#x.", l_su_status));
        l_status = ncm_server_util_convert_systemutil_status(l_su_status);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*==============================================================================
 *      Wrappers for SYSTEMUTIL_XML-APIS dealing with SYSTEMUTIL_CONTEXT.
 *==============================================================================
 * From NCM never call those functions of SYSTEMUTIL_XML that require context
 * pointer. Always use following wrapper functions.
 */

SYSTEM_STATUS NCM_XML_CreateDocument(SYSTEMUTIL_XML_Document_t *doc)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEM_STATUS l_su_status = SYSTEMUTIL_STATUS_OK;

    NCM_LOG_FN_ENTRY("NCM_XML_CreateDocument");

    l_su_status = SYSTEMUTIL_XML_Document_createDocument(doc, f_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_su_status))
    {
        NCM_LOG_ERROR(("SYSTEMUTIL_XML_Document_createDocument failed: %#x.",
                l_su_status));
        l_status = ncm_server_util_convert_systemutil_status(l_su_status);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

