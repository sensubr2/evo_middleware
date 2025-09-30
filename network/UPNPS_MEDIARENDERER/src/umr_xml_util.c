/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the xml functionality necessary to
                    support AVT and CM services.
 */

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e553 */
/* General includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "type.h"
#include "ucos.h"

#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "api_upnp.h"

#include "system_common.h"
#include "systemconfig_common.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "memman.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "systemconfig.h"
#include "systemutil_xml.h"

#include "ssm_upnp.h"
#include "ssm_upnp_device.h"

#include "umr.h"
#include "umr_xml_util.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */

#define NSURI_AVT_EVENT "urn:schemas-upnp-org:metadata-1-0/AVT/"
#define NSURI_RCS_EVENT "urn:schemas-upnp-org:metadata-1-0/RCS/"
#define NSURI_XSI_SCHEMA "http://www.w3.org/2001/XMLSchema-instance"

/* @brief SSM UPNP XML context */
extern SYSTEMUTIL_CTX_Context g_umr_xml_ctx;


/*******************************************************************************
*  Function     : UMR_XML_UTIL_doc_getFirstElement
*
*  Description  : Gets the first element of the xml doc
*
*  Parameters   : doc
*.
*******************************************************************************/
SYSTEMUTIL_XML_Element_t UMR_XML_UTIL_doc_getFirstElement(SYSTEMUTIL_XML_Document_t doc)
{
    SYSTEMUTIL_XML_Node_t top = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_XML_UTIL_doc_getFirstElement", "ENTRY"));

    top = SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)doc);
    while (top != NULL)
    {
        if (SYSTEMUTIL_XML_Node_getNodeType(top) == eELEMENT_NODE)
        {
            break;
        }

        top = SYSTEMUTIL_XML_Node_getNextSibling(top);
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_XML_UTIL_doc_getFirstElement", "EXIT"));

    return (SYSTEMUTIL_XML_Element_t)top;
}

/*******************************************************************************
*  Function     : UMR_XML_UTIL_LastChange_Add_Attr
*
*  Description  : Add the attricbute to the last change document.
*
*  Parameters   : doc
*.
*******************************************************************************/
SYSTEM_STATUS UMR_XML_UTIL_LastChange_Add_Attr(SYSTEMUTIL_XML_Document_t doc,
                                            char **ele_names,
                                            char **ele_values,
                                            int32_t num_elements)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t event_ele;
    SYSTEMUTIL_XML_Element_t new_element_node;
    SYSTEMUTIL_XML_Element_t new_child_element_node;
    int i;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_XML_UTIL_LastChange_Add_Attr", "ENTRY"));

    (void)ele_names;
    (void)ele_values;

    /* get child <Event> element that we're going to append new
        * element on to.
        */
    event_ele = UMR_XML_UTIL_doc_getFirstElement(doc);

    if (event_ele != NULL)
    {
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Document_createElement(doc,
                                                       (const DOMString)"InstanceID",
                                                       &new_element_node))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_LastChange_Add_Attr","Failed in call to SYSTEMUTIL_XML_Document_createElement"));
        }
        else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute(new_element_node,
                                                                            (const DOMString)"val",
                                                                            (const DOMString)"0"))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_LastChange_Add_Attr","Failed in call to SYSTEMUTIL_XML_Element_setAttribute"));
        }
        else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Node_appendChild(
                                    (SYSTEMUTIL_XML_Node_t)event_ele,
                                    (SYSTEMUTIL_XML_Node_t)new_element_node))
        {
           UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_LastChange_Add_Attr","Failed to append item"));
        }
        else
        {
            for(i = 0; i < num_elements; i++)
            {
                if(ele_names!=NULL)
                {
                    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Document_createElement(doc,
                                                           (const DOMString)ele_names[i],
                                                           &new_child_element_node))
                    {
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_LastChange_Add_Attr","Failed in call to SYSTEMUTIL_XML_Document_createElement"));
                    }
                    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute( new_child_element_node,
                                                                                        (const DOMString)"val",
                                                                                        (const DOMString)ele_values[i]))
                    {
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_LastChange_Add_Attr","Failed in call to SYSTEMUTIL_XML_Element_setAttribute"));
                    }
                    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)new_element_node,
                                                                                    (SYSTEMUTIL_XML_Node_t)new_child_element_node))
                    {
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_LastChange_Add_Attr","Failed in call to SYSTEMUTIL_XML_Node_appendChild"));
                    }
                    else
                    {
                        l_status = SYSTEM_STATUS_OK;
                    }
                }
                else
                {
                    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_LastChange_Add_Attr","Provided element names are invalid."));
                    break;
                }
            }

            if (l_status == SYSTEM_STATUS_NOT_OK)
            {
                SYSTEMUTIL_XML_Element_free(new_element_node);
            }
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_XML_UTIL_LastChange_Add_Attr", "EXIT status = 0x%X", l_status));

    return l_status;
}

/*******************************************************************************
*  Function     : UMR_XML_UTIL_AppendNewChildElementNS
*
*  Description  : Create the last change document by appending new child element
*                   with name space.
*
*  Parameters   : parent_xml_node, child_element_name, namespaceURI,
*                   attribute_name, attribute_value, child_element
*.
*******************************************************************************/
SYSTEM_STATUS UMR_XML_UTIL_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                    SYSTEMUTIL_XML_Element_t *child_element,
                                    const uint8_t* child_element_name,
                                    const char* namespaceURI,
                                    const uint8_t* attribute_name,
                                    const uint8_t* attribute_value)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t new_element = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_XML_UTIL_AppendNewChildElementNS", "ENTRY"));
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
                status = SYSTEM_STATUS_OK;
                *child_element = new_element;
            }
            else
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_AppendNewChildElementNS", \
                                "Failed to set Attribute %s", attribute_name));
            }
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_AppendNewChildElementNS", \
                                    "appending child to parent failed. Pls check  !! "));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_AppendNewChildElementNS", \
                                "element creation failed. Pls check  !! "));
    }


    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_XML_UTIL_AppendNewChildElementNS", "EXIT status = 0x%X", status));
    return status;
}

/*******************************************************************************
*  Function     : UMR_XML_UTIL_AppendNewChildElement
*
*  Description  : Create the last change document by appending new child element
*                   without name space.
*                   appends a new child element to an existing parent node.
*
*  Parameters   : parent_xml_node, element_name, new_element
*.
*******************************************************************************/
/* The following function appends a new child element to an existing parent node. */
SYSTEM_STATUS  UMR_XML_UTIL_AppendNewChildElement(SYSTEMUTIL_XML_Node_t parent_node,
                                                const DOMString element_name,
                                                SYSTEMUTIL_XML_Element_t *new_element)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t l_new_element_node = NULL;
    SYSTEMUTIL_XML_Document_t l_owner_document = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_XML_UTIL_AppendNewChildElement", "ENTRY"));

    l_owner_document = SYSTEMUTIL_XML_Node_getOwnerDocument(parent_node);

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Document_createElement(l_owner_document,
                                              element_name,
                                              &l_new_element_node))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_AppendNewChildElement","Failed to create new element from owner document."));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Node_appendChild(parent_node,
                                                                    (SYSTEMUTIL_XML_Node_t)l_new_element_node))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_AppendNewChildElement","Failed to append child node."));
        SYSTEMUTIL_XML_Element_free(l_new_element_node);
    }
    else
    {
        *new_element = l_new_element_node;
        l_status = SYSTEM_STATUS_OK;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_XML_UTIL_AppendNewChildElement", "EXIT status = 0x%X", l_status));

    return l_status;
}


/*******************************************************************************
*  Function     : UMR_XML_UTIL_SetAttribute
*
*  Description  : Set an attribute to an element.
                  NOTE: The element to which the attribute needs to be set, should be
                        created before calling this function
*
*  Parameters   : element => The element to which the attribute should be set
*                 name => Attribute name
*                 value => Attribute value
*
*******************************************************************************/
SYSTEM_STATUS UMR_XML_UTIL_SetAttribute(SYSTEMUTIL_XML_Element_t element,
                                         const DOMString name,
                                         const DOMString value)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_XML_UTIL_SetAttribute", "ENTRY"));

    if((element != NULL) && (name != NULL) &&(value != NULL))
    {
        status = SYSTEMUTIL_XML_Element_setAttribute(element,name,value);
        if(status != SYSTEMUTIL_STATUS_OK)
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_SetAttribute","Failed to set attribute"));
        }
        else
        {
            status = SYSTEM_STATUS_OK;
        }

    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_XML_UTIL_SetAttribute", "EXIT status = 0x%X",status));

    return status;
}

/*******************************************************************************
*  Function     : UMR_XML_UTIL_AppendNewTextNode
*
*  Description  : appends a text node to an existing element node.
*
*  Parameters   : parent_xml_node, element_name, new_element
*.
*******************************************************************************/
SYSTEM_STATUS UMR_XML_UTIL_AppendNewTextNode(SYSTEMUTIL_XML_Element_t parent_node,
                                            const DOMString text)
{
    SYSTEMUTIL_XML_Text_t l_text_node;
    SYSTEMUTIL_XML_Document_t l_owner_document;
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_XML_UTIL_AppendNewTextNode", "ENTRY"));

    l_owner_document = SYSTEMUTIL_XML_Node_getOwnerDocument((SYSTEMUTIL_XML_Node_t)parent_node);

    if(l_owner_document == NULL)
    {
       UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_AppendNewTextNode","doc owner is NULL"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Document_createTextNode( l_owner_document,
                                                                       text,
                                                                       (SYSTEMUTIL_XML_Node_t *)&l_text_node))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_AppendNewTextNode","Failed to create text node."));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)parent_node,
                                                                    (SYSTEMUTIL_XML_Node_t)l_text_node))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_AppendNewTextNode","Failed to append text node."));
        SYSTEMUTIL_XML_Node_free((SYSTEMUTIL_XML_Node_t)l_text_node);
    }
    else
    {
        l_status = SYSTEM_STATUS_OK;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_XML_UTIL_AppendNewTextNode", "EXIT status = 0x%X", l_status));

    return l_status;
}

/*******************************************************************************
*  Function     : UMR_XML_UTIL_AppendChildElementAndTextNode
*
*  Description  : appends a element and text node to an existing element node.
*                   <element_name>text</element_name>
*
*  Parameters   : parent_xml_node, element_name, new_element
*.
*******************************************************************************/
SYSTEM_STATUS UMR_XML_UTIL_AppendChildElementAndTextNode(SYSTEMUTIL_XML_Node_t parent_node,
                                                     const DOMString element_name,
                                                     const DOMString text )
{
    SYSTEMUTIL_XML_Element_t new_element_node;
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_XML_UTIL_AppendChildElementAndTextNode",
             "ENTRY"));

    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_XML_UTIL_AppendChildElementAndTextNode",
             "element_name = %s text = %s",element_name, text));

    if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendNewChildElement(parent_node,
                                                                element_name,
                                                                &new_element_node))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_AppendChildElementAndTextNode","Failed to append child node to parent."));
    }
    else
    {
        if(text !=NULL)
        {

            if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendNewTextNode(new_element_node, text))
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_AppendChildElementAndTextNode","Failed to append text node to new child node."));
                SYSTEMUTIL_XML_Element_free(new_element_node);
            }
            else
            {
                l_status = SYSTEM_STATUS_OK;
            }

        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_XML_UTIL_AppendChildElementAndTextNode", "EXIT status = 0x%X", l_status));

    return l_status;
}


/*******************************************************************************
*  Function     : UMR_XML_UTIL_LastChangeDoc_Create
*
*  Description  : Creates the last change document.
*
*  Parameters   : parent_xml_node, element_name, new_element
*.
*******************************************************************************/
SYSTEM_STATUS UMR_XML_UTIL_LastChangeDoc_Create(SYSTEMUTIL_XML_Document_t *doc)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t new_element_node;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_XML_UTIL_LastChangeDoc_Create", "ENTRY"));

    if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Document_createDocument(doc, g_umr_xml_ctx))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_LastChangeDoc_Create","Failed in call to SYSTEMUTIL_XML_Document_createDocument"));
    }
    else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t)*doc,
                                                                &new_element_node,
                                                                (const DOMString)"Event",
                                                                "http://www.w3.org/2000/xmlns/",
                                                                (const DOMString)"xmlns",
                                                                (const DOMString)NSURI_AVT_EVENT))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_LastChangeDoc_Create","Failed in call to AVT_PRV_XML_AppendNewChildElementNS"));
    }
    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute( new_element_node,
                                                                 (const DOMString)"xmlns:xsi",
                                                                 (const DOMString)NSURI_XSI_SCHEMA))
    {
         UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_LastChangeDoc_Create","Failed in call to SYSTEMUTIL_XML_Element_setAttribute"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute( new_element_node,
                                                    (const DOMString)"xsi:schemaLocation",
                                                    (const DOMString)NSURI_AVT_EVENT
                                                    "http://www.upnp.org/schemas/av/avt-event-v1-20060531.xsd"))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_LastChangeDoc_Create","Failed in call to SYSTEMUTIL_XML_Element_setAttribute"));
    }
    else
    {
        l_status = SYSTEM_STATUS_OK;
    }

    if (l_status == SYSTEM_STATUS_NOT_OK)
    {
        SYSTEMUTIL_XML_Document_free(*doc);
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_XML_UTIL_LastChangeDoc_Create", "EXIT status = 0x%X", l_status));

    return l_status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_XML_UTIL_Str_GetChildNodeValue
 *  Description   : Parses the given xml and on finding the specific name,
 *                  retruns the particular node.
 *
 *  Parameters    : IN: nodeptr, name
 *                  OUT:
 *
 *  Returns       : SYSTEM_STATUS_OK, SYSTEM_STATUS_NOT_OK
 *
 ******************************************************************************/

const DOMString UMR_XML_UTIL_Str_GetChildNodeValue(SYSTEMUTIL_XML_Node_t nodeptr,
                                                   const DOMString name)
{
    SYSTEMUTIL_XML_Node_t arg_node      = NULL;
    SYSTEMUTIL_XML_NodeList_t node_list = NULL;
    SYSTEMUTIL_XML_Node_t curr_node     = NULL;
    const DOMString rtnValue            = NULL;
    const DOMString test_name           = NULL;
    ULONG node_list_len, prop_idx;

    /* Get the root argument node */
    arg_node = SYSTEMUTIL_XML_Node_getFirstChild(nodeptr);

    while (arg_node != NULL)
    {
        /* get the child list */
        node_list = SYSTEMUTIL_XML_Node_getChildNodes(arg_node);
        if (node_list != NULL)
        {
            node_list_len = SYSTEMUTIL_XML_NodeList_length(node_list);

            /* iterate through each property */
            for (prop_idx = 0u; prop_idx < node_list_len; prop_idx++)
            {
                curr_node = SYSTEMUTIL_XML_NodeList_item(node_list, prop_idx);
                test_name = SYSTEMUTIL_XML_Node_getNodeName(arg_node);

                if(test_name != NULL)
                {
                    if (strcmp((const char *)(test_name), (const char *)(name)) == 0)
                    {
                        if (SYSTEMUTIL_XML_Node_getNodeType(curr_node) == eTEXT_NODE)
                        {
                            /* CQ 1479510 - Create a duplicate for the string that is returned */
                            rtnValue = (DOMString)UMR_STRDUP((char *)SYSTEMUTIL_XML_Node_getNodeValue(curr_node));

                            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_XML_UTIL_Str_GetChildNodeValue", \
                                       "rtnValue is %s !!!", rtnValue));
                            break;
                        }
                        else
                        {
                            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_XML_UTIL_Str_GetChildNodeValue", \
                                   "Invalid node type for node %s!", test_name));
                        }
                    }
                    else
                    {
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_XML_UTIL_Str_GetChildNodeValue", \
                               "Node name %s does not match %s !",  test_name, name ));
                    }
                }
            }
            /* CQ 1479510 */
            SYSTEMUTIL_XML_NodeList_free(node_list);
        }
        arg_node = SYSTEMUTIL_XML_Node_getNextSibling(arg_node);
    }

    return rtnValue;
}

SYSTEM_STATUS UMR_XML_RCS_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_node,
                                                  const DOMString element_name,
                                                  const DOMString attr_ns_node_name,
                                                  const DOMString attr_ns_value,
                                                  SYSTEMUTIL_XML_Element_t *new_element)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;
    SYSTEMUTIL_XML_Document_t parent_doc;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_XML_UTIL_AppendNewChildElementNS", "ENTRY"));

    /* Get pointer to owner document of parent node. */
    parent_doc = SYSTEMUTIL_XML_Node_getOwnerDocument(parent_node);

    /* create element node as part of the input namespace*/
    l_status = SYSTEMUTIL_XML_Document_createElementNS(parent_doc,
                                            attr_ns_value,
                                            element_name,
                                            &new_element_node);

    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        l_status = SYSTEMUTIL_XML_Element_setAttributeNS(new_element_node,
                                            (const DOMString)("http://www.w3.org/2000/xmlns/"),
                                            attr_ns_node_name,
                                            attr_ns_value);

        if (SYSTEM_STATUS_IS_OK(l_status))
        {
            l_status = SYSTEMUTIL_XML_Node_appendChild(parent_node,
                                (SYSTEMUTIL_XML_Node_t)new_element_node);

            if (SYSTEM_STATUS_IS_OK(l_status) && (new_element != NULL))
            {
                *new_element = new_element_node;
            }
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_AppendNewChildElementNS","Failed to set Attribute NS"));
        }
    }

    if (!SYSTEM_STATUS_IS_OK(l_status) &&
        (new_element_node != NULL))
    {
        SYSTEMUTIL_XML_Element_free(new_element_node);
    }
    else
    {
        l_status = SYSTEM_STATUS_OK;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_XML_UTIL_AppendNewChildElementNS", "EXIT status = 0x%X", l_status));

    return l_status;
}

const DOMString UMR_XML_UTIL_GetElementValueByTagName(SYSTEMUTIL_XML_Document_t elem,
                                                                const DOMString localName)

{
    SYSTEMUTIL_XML_Node_t child_node = NULL;
    const DOMString elemValue = NULL;
    SYSTEMUTIL_XML_Element_t element = NULL;

    /*CQ 1479510 - We are interested in a single node so use getbyid here */
    element = SYSTEMUTIL_XML_Document_getElementById(elem, localName);

    if (NULL != element)
    {
        child_node = SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)element);
        /* CQ 1479510 - Create a copy of the string and return a pointer to the copy */
        elemValue = (DOMString)UMR_STRDUP((char *)SYSTEMUTIL_XML_Node_getNodeValue(child_node));
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_GetElementValueByTagName", \
                               "Invalid Name %s! ", localName));
    }
    return  elemValue;
}

SYSTEM_STATUS UMR_XML_UTIL_RCS_LastChangeDoc_Create(SYSTEMUTIL_XML_Document_t *doc)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t new_element_node;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_XML_UTIL_RCS_LastChangeDoc_Create", "ENTRY"));

    if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Document_createDocument(doc, g_umr_xml_ctx))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_RCS_LastChangeDoc_Create","Failed in call to SYSTEMUTIL_XML_Document_createDocument"));
    }
    else if(SYSTEM_STATUS_OK != UMR_XML_RCS_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t)*doc,
                                                                (const DOMString)"Event",
                                                                (const DOMString)"xmlns",
                                                                (const DOMString)NSURI_RCS_EVENT,
                                                                &new_element_node))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_RCS_LastChangeDoc_Create","Failed in call to AVT_PRV_XML_AppendNewChildElementNS"));
    }
    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute( new_element_node,
                                                                 (const DOMString)"xmlns:xsi",
                                                                 (const DOMString)NSURI_XSI_SCHEMA))
    {
         UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_RCS_LastChangeDoc_Create","Failed in call to SYSTEMUTIL_XML_Element_setAttribute"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute( new_element_node,
                                                    (const DOMString)"xsi:schemaLocation",
                                                    (const DOMString)"urn:schemas-upnp-org:metadata-1-0/RCS/ "
                                                    "http://www.upnp.org/schemas/av/rcs-event-v1-20060531.xsd"))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_RCS_LastChangeDoc_Create","Failed in call to SYSTEMUTIL_XML_Element_setAttribute"));
    }
    else
    {
        l_status = SYSTEM_STATUS_OK;
    }

    if (l_status == SYSTEM_STATUS_NOT_OK)
    {
        SYSTEMUTIL_XML_Document_free(*doc);
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_XML_UTIL_RCS_LastChangeDoc_Create", "EXIT status = 0x%X", l_status));

    return l_status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_XML_UTIL_Create_Document
 *  Description   : Wrapper over SYSTEMUTIL_XML to create a XML document
 *
 *  Parameters    : OUT: doc - Pointer to XML document created
 *
 *
 *  Returns       : SYSTEM_STATUS_OK, SYSTEM_STATUS_NOT_OK
 *
 ******************************************************************************/
SYSTEM_STATUS UMR_XML_UTIL_Create_Document(SYSTEMUTIL_XML_Document_t *doc)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_XML_UTIL_Create_Document", "ENTRY"));

    *doc = NULL;

    if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Document_createDocument(doc, g_umr_xml_ctx))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_XML_UTIL_Create_Document",
                "Failed in call to SYSTEMUTIL_XML_Document_createDocument"));
        l_status = SYSTEM_STATUS_NOT_OK;
    }
    return l_status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_XML_UTIL_Create_DIDL_Element
 *  Description   : Creates the DIDL-Lite XML element by adding the necessary
 *                  namespace declarations used for the CDS XML fragment
 *
 *  Parameters    : IN: doc - Pointer to XML document to which the element will be added
 *                  OUT: new_element_node - Pointer to the new XML element added
 *
 *  Returns       : SYSTEM_STATUS_OK, SYSTEM_STATUS_NOT_OK
 *
 ******************************************************************************/
SYSTEM_STATUS UMR_XML_UTIL_Create_DIDL_Element(SYSTEMUTIL_XML_Document_t doc,
                                               SYSTEMUTIL_XML_Element_t *new_element_node)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_XML_UTIL_Create_DIDL_Element",
             "ENTRY"));

    do
    {
        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendNewChildElement((SYSTEMUTIL_XML_Node_t)doc,
                                        (const DOMString)"DIDL-Lite",
                                         new_element_node))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMR_XML_UTIL_Create_DIDL_Element",
                    "Failed in call to UMR_XML_UTIL_AppendNewChildElement"));
            break;
        }

        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute(*new_element_node,
                                         (const DOMString)"xmlns",
                                         (const DOMString)"urn:schemas-upnp-org:metadata-1-0/DIDL-Lite/"))
        {
             UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "UMR_XML_UTIL_Create_CDS_Document",
                     "Failed in call to SYSTEMUTIL_XML_Element_setAttribute"));
             break;
        }

        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute(*new_element_node,
                                         (const DOMString)"xmlns:upnp",
                                         (const DOMString)"urn:schemas-upnp-org:metadata-1-0/upnp/"))
        {
             UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMR_XML_UTIL_Create_DIDL_Element",
                    "Failed in call to SYSTEMUTIL_XML_Element_setAttribute"));
             break;
        }

        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute(*new_element_node,
                                         (const DOMString)"xmlns:vx",
                                         (const DOMString)"urn:schemas-nds-com:metadata-1-0"))
        {
             UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "UMR_XML_UTIL_Create_DIDL_Element",
                      "Failed in call to SYSTEMUTIL_XML_Element_setAttribute"));
             break;
        }

        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute(*new_element_node,
                                         (const DOMString)"xmlns:dc",
                                         (const DOMString)"http://purl.org/dc/elements/1.1/"))
        {
             UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "UMR_XML_UTIL_Create_DIDL_Element",
                      "Failed in call to SYSTEMUTIL_XML_Element_setAttribute"));
             break;
        }

        l_status = SYSTEM_STATUS_OK;

    }while(0);

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_XML_UTIL_Create_DIDL_Element",
             "EXIT status = 0x%X", l_status));

    return l_status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_XML_UTIL_DocumentToString
 *  Description   : Wrapper over SYSTEMUTIL_XML to convert a document to string
 *
 *  Parameters    : IN: doc - Pointer to XML document which has to be converted to string
 *
 *  Returns       : DOMString - Pointer to the document in the String format.
 *
 ******************************************************************************/
DOMString UMR_XML_UTIL_DocumentToString(SYSTEMUTIL_XML_Document_t doc)
{
    return(SYSTEMUTIL_XML_DocumenttoString(doc, g_umr_xml_ctx));
}

/*******************************************************************************
 *
 *  Function Name : UMR_XML_UTIL_FreeDomString
 *  Description   : Wrapper over SYSTEMUTIL_XML to free the DOM String
 *
 *  Parameters    : IN: str - Pointer to the DOMString to be freed
 *
 *  Returns       : None
 *
 ******************************************************************************/
void UMR_XML_UTIL_FreeDomString(DOMString str)
{
    SYSTEMUTIL_XML_FreeDOMString(str, g_umr_xml_ctx);
}

