/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Home Network streaming manager
*  Task/Module Name    : XML module for HNSM
*  File Name           : hnsmxmlutil.c
*  Author              : Kunal Kishor
*
*  Description         : TODO
******************************************************************************/
#include <string.h>
#include <stdlib.h>
/* General includes */
#include "type.h"
#include "xtvtypes.h"

    /* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"

/*cmcf include */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_xml.h"


#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#include "parambagtypes.h"
#include "parambagapi.h"

#include "navitypes.h"
#include "naviapi.h"
#endif

#include "coredbg.h"

/* Component Includes */
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_xml.h"
#include"hnsm_xml_util.h"
#include "hnsm_log.h"


/****************************************************************************
*
*  Function Name:  HNSM_XML_UTIL_ConvertString2UInt
*  Description   : Converts String to Unsinged long Integer
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/

HNSM_INT_STATUS HNSM_XML_UTIL_ConvertString2UInt(const DOMString str, ULONG *integer)
{
      HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_UTIL_ConvertString2Int"));
    HNSM_LOG_FN_ENTRY() ;

    if ((str != NULL ) && (integer != NULL))
    {
        *integer = strtoul((const char *) str, NULL, 10);
        status = HNSM_INT_STATUS_OK;
    }

    HNSM_LOG_FN_EXIT();
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSM_XML_UTIL_ConvertString2Int
*  Description   : Converts String to Integer
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSM_XML_UTIL_ConvertString2Int(const DOMString str, LONG *integer)
{
      HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_UTIL_ConvertString2Int"));
    HNSM_LOG_FN_ENTRY() ;

    if ((str != NULL ) && (integer != NULL))
    {
        *integer = strtol((const BYTE *) str, NULL, 10);
        status = HNSM_INT_STATUS_OK;
    }

    HNSM_LOG_FN_EXIT();
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSM_XML_UTIL_GetNextElemTextValueWithCheck
*  Description   : Gets the text value of the next element, but verifies that it's the right element
*  Parameters    :
*  Returns       : DOMString
*
*****************************************************************************/
const DOMString HNSM_XML_UTIL_GetNextElemTextValueWithCheck(_HNSM_IN_ SYSTEMUTIL_XML_Node_t *child_xml_node,
             _HNSM_IN_ const BYTE *elem_name)
{
    SYSTEMUTIL_XML_Node_t child_elem;
    SYSTEMUTIL_XML_Node_t val_elem;
    const DOMString node_name;
    size_t namelen;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_UTIL_GetNextElemTextValueWithCheck"));
    HNSM_LOG_FN_ENTRY() ;

    child_elem = SYSTEMUTIL_XML_Node_getNextSibling(*child_xml_node);

    *child_xml_node = child_elem;

    val_elem = SYSTEMUTIL_XML_Node_getFirstChild(child_elem);

    if ((val_elem != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE) && (elem_name != NULL))
    {
        namelen = strlen(elem_name); /* does not include terminator */
        node_name = SYSTEMUTIL_XML_Node_getNodeName(child_elem);
        if ((node_name != NULL) && (!strncmp((const BYTE *) node_name, elem_name, namelen + 1U)))
        {
            return SYSTEMUTIL_XML_Node_getNodeValue(val_elem);
        }
    }

    HNSM_LOG_FN_EXIT();

    return NULL;
}


/*this utility */
/****************************************************************************
*
*  Function Name:  HNSM_XML_UTIL_GetTextElemValueWithCheck
*  Description   : function returns the value of a text node,that belongs to an element (parent_xml_node)
*  Parameters    :
*  Returns       : DOMString
*
*****************************************************************************/
const DOMString HNSM_XML_UTIL_GetTextElemValueWithCheck(_HNSM_IN_ SYSTEMUTIL_XML_Node_t parent_xml_node,
    _HNSM_IN_ const BYTE *elem_name)
{
    SYSTEMUTIL_XML_Node_t val_elem;
    const DOMString node_name;
    size_t namelen;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_UTIL_GetTextElemValueWithCheck"));
    HNSM_LOG_FN_ENTRY() ;

    if ((parent_xml_node != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE) && (elem_name != NULL))
    {
        namelen = strlen(elem_name); /* does not include terminator */
        node_name = SYSTEMUTIL_XML_Node_getNodeName(parent_xml_node);

        if ((node_name != NULL) && (!strncmp((const char *) node_name, elem_name, namelen + 1U)))
        {
            val_elem = SYSTEMUTIL_XML_Node_getFirstChild(parent_xml_node);
            if (val_elem != SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
            {
                return SYSTEMUTIL_XML_Node_getNodeValue(val_elem);
            }
        }
    }

    return NULL;
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSM_XML_UTIL_AppendChildElementAndTextNodeInt
*  Description   :Append New CHild Element and Text Node
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSM_XML_UTIL_AppendChildElementAndTextNodeInt(
                                                    _HNSM_IN_ SYSTEMUTIL_XML_Node_t parent_xml_node,
                                                    _HNSM_IN_ const DOMString element_name,
                                                    _HNSM_IN_ LONG val,
                                                    _HNSM_OUT_ SYSTEMUTIL_XML_Element_t* new_element)
{

    UBYTE buffer[50];

    HNSM_DECLARE_FUNCTION(("HNSM_XML_UTIL_AppendChildElementAndTextNodeInt"));
    HNSM_LOG_FN_ENTRY() ;

    (void)snprintf((BYTE*)buffer, sizeof(buffer), "%d", val);

    return HNSM_XML_UTIL_AppendChildElementAndTextNode(
                                            parent_xml_node,
                                            element_name,
                                            (const DOMString)buffer,
                                            new_element);
}

/****************************************************************************
*
*  Function Name:  HNSM_XML_UTIL_AppendChildElementAndTextNodeInt
*  Description   :Append New CHild Element and Text Node
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSM_XML_UTIL_AppendChildElementAndTextNodeUInt(
                                                    _HNSM_IN_ SYSTEMUTIL_XML_Node_t parent_xml_node,
                                                    _HNSM_IN_ const DOMString element_name,
                                                    _HNSM_IN_ LONG val,
                                                    _HNSM_OUT_ SYSTEMUTIL_XML_Element_t* new_element)
{

    UBYTE buffer[50];

    HNSM_DECLARE_FUNCTION(("HNSM_XML_UTIL_AppendChildElementAndTextNodeUInt"));
    HNSM_LOG_FN_ENTRY() ;

    (void)snprintf((BYTE*)buffer, sizeof(buffer), "%u", val);

    return HNSM_XML_UTIL_AppendChildElementAndTextNode(
                                            parent_xml_node,
                                            element_name,
                                            (const DOMString)buffer,
                                            new_element);
}

/*DONE*/
/****************************************************************************
*
*  Function Name:  HNSM_XML_UTIL_AppendNewChildElementNS
*  Description   :Appends New Child Element with name Space
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSM_XML_UTIL_AppendNewChildElementNS(
                _HNSM_IN_ SYSTEMUTIL_XML_Node_t parent_xml_node,
                _HNSM_IN_ const DOMString element_name,
                _HNSM_IN_ const DOMString attr_ns_node_name,
                _HNSM_IN_ const DOMString attr_ns_value,
                _HNSM_OUT_ SYSTEMUTIL_XML_Element_t* element_node)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;
    SYSTEMUTIL_XML_Document_t owner_document = SYSTEMUTIL_XML_Node_getOwnerDocument(
                                                            (SYSTEMUTIL_XML_Node_t)parent_xml_node);

    HNSM_DECLARE_FUNCTION(("HNSM_XML_UTIL_AppendNewChildElementNS"));
    HNSM_LOG_FN_ENTRY() ;

    /* create element node as part of the input namespace*/
    if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_XML_Document_createElementNS(
                                                                    owner_document,
                                                                    attr_ns_value,
                                                                    element_name,
                                                                    &new_element_node)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_XML_Document_createElementNS FAILURE"));
    }
    else if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_XML_Element_setAttributeNS(
                                                                        new_element_node,
            (const DOMString)"http://www.w3.org/2000/xmlns/",
            attr_ns_node_name,
                                                                        attr_ns_value)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_XML_Element_setAttributeNS FAILURE"));
    }
    else if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_XML_Node_appendChild(
                                                                    parent_xml_node,
                                                                    (SYSTEMUTIL_XML_Node_t)new_element_node)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_XML_Node_appendChild FAILURE"));
    }
    else
    {
        if (element_node != NULL)
        {
            *element_node = new_element_node;
            status = SYSTEMUTIL_STATUS_OK;
        }
    }

    if ((status != SYSTEMUTIL_STATUS_OK)
        && (new_element_node != NULL))
    {
        SYSTEMUTIL_XML_Element_free(new_element_node);
    }

    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"ret status = [%x]", status));
    HNSM_LOG_FN_EXIT();

    return MAP_SYSTEM_STATUS_TO_HNSM_STATUS(status);
}


/*done*/
/****************************************************************************
*
*  Function Name:  HNSM_XML_UTIL_AppendChildElementAndTextNode
*  Description   :Appends Child Element and TextNode
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSM_XML_UTIL_AppendChildElementAndTextNode(
                                                        _HNSM_IN_ SYSTEMUTIL_XML_Node_t parent_xml_node,
                                                        _HNSM_IN_ const DOMString element_name,
                                                        _HNSM_IN_ const DOMString text,
                                                        _HNSM_OUT_ SYSTEMUTIL_XML_Element_t* new_element)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_UTIL_AppendChildElementAndTextNode"));
    HNSM_LOG_FN_ENTRY() ;
    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"Text to append:[%s]", text));

    if ((text != NULL) && (HNSM_INT_STATUS_OK == (status = HNSM_XML_UTIL_AppendNewChildElement(
                                                                                        parent_xml_node,
                                                                                        element_name,
                                                                                        &new_element_node))))
    {
        status = HNSM_XML_UTIL_AppendNewTextNode(new_element_node, text);

        if (status != HNSM_INT_STATUS_OK)
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_UTIL_AppendNewTextNode FAILURE"));
            SYSTEMUTIL_XML_Element_free(new_element_node);
        }
    }

    if ((status == HNSM_INT_STATUS_OK) &&
        (new_element != NULL))
    {
        HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"appening chiled element and text node success; Got new element"));
        *new_element = new_element_node;
    }
    HNSM_LOG_FN_EXIT();

    return status;
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSM_XML_UTIL_AppendNewTextNode
*  Description   : Appends New Test Node
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSM_XML_UTIL_AppendNewTextNode(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t parent_xml_node,
                                        _HNSM_OUT_ const DOMString text)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_XML_Text_t text_node;
    SYSTEMUTIL_XML_Document_t owner_document = SYSTEMUTIL_XML_Node_getOwnerDocument(
                                                                    (SYSTEMUTIL_XML_Node_t)parent_xml_node);

    HNSM_DECLARE_FUNCTION(("HNSM_XML_UTIL_AppendNewTextNode"));
    HNSM_LOG_FN_ENTRY() ;

    status = SYSTEMUTIL_XML_Document_createTextNode(
                                            owner_document,
                                            text,
                                            (SYSTEMUTIL_XML_Node_t*)&text_node);

    if (status == SYSTEMUTIL_STATUS_OK)
    {
        status = SYSTEMUTIL_XML_Node_appendChild(
                                    (SYSTEMUTIL_XML_Node_t)parent_xml_node,
                                    (SYSTEMUTIL_XML_Node_t)text_node);

        if (status != SYSTEMUTIL_STATUS_OK)
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_XML_Node_appendChild FAILURE; going to free the generated node"));
            /* there is no dedicated text node free function */
            SYSTEMUTIL_XML_Node_free((SYSTEMUTIL_XML_Node_t)text_node);
        }
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SYSTEMUTIL_XML_Document_createTextNode FAILURE"));
    }

    HNSM_LOG_XML((HNSM_TRACE_INFO_INFO,"status = [%x]", status));
    HNSM_LOG_FN_EXIT();

    return MAP_SYSTEM_STATUS_TO_HNSM_STATUS(status);
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSM_XML_UTIL_AppendNewChildElement
*  Description   : Appends New Child Element
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSM_XML_UTIL_AppendNewChildElement(
                                    _HNSM_IN_ SYSTEMUTIL_XML_Node_t parent_xml_node,
                                    _HNSM_IN_ const DOMString element_name,
                                    _HNSM_OUT_ SYSTEMUTIL_XML_Element_t* element_xml_node)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;
    SYSTEMUTIL_XML_Document_t owner_document = SYSTEMUTIL_XML_Node_getOwnerDocument(parent_xml_node);

    HNSM_DECLARE_FUNCTION(("HNSM_XML_UTIL_AppendNewChildElement"));
    HNSM_LOG_FN_ENTRY() ;

    status = SYSTEMUTIL_XML_Document_createElement(
                                            owner_document,
        element_name,
        &new_element_node);

    if (status == SYSTEMUTIL_STATUS_OK)
    {
        status = SYSTEMUTIL_XML_Node_appendChild(
                                            parent_xml_node,
            (SYSTEMUTIL_XML_Node_t)new_element_node);

        if (status != SYSTEMUTIL_STATUS_OK)
        {
            SYSTEMUTIL_XML_Element_free(new_element_node);
        }
    }

    if ((status == SYSTEMUTIL_STATUS_OK) &&
        (element_xml_node != NULL))
    {
        *element_xml_node = new_element_node;
    }

    HNSM_LOG_FN_EXIT();

    return MAP_SYSTEM_STATUS_TO_HNSM_STATUS(status);
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSM_XML_UTIL_AppendChildElementWithAttr
*  Description   :Appends CHild Element with Attribute
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSM_XML_UTIL_AppendChildElementWithAttr(
                                                _HNSM_IN_ SYSTEMUTIL_XML_Node_t parent_xml_node,
                                                _HNSM_IN_ const DOMString element_name,
                                                _HNSM_IN_ const DOMString attribute_name,
                                                _HNSM_IN_ const DOMString text,
                                                _HNSM_OUT_ SYSTEMUTIL_XML_Element_t* new_element)
{

    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;

    HNSM_DECLARE_FUNCTION(("HNSM_XML_UTIL_AppendChildElementWithAttr"));
    HNSM_LOG_FN_ENTRY() ;

    if ((text != NULL) && (HNSM_INT_STATUS_OK == (status = HNSM_XML_UTIL_AppendNewChildElement(
                                                                                        parent_xml_node,
        element_name,
        &new_element_node))))
    {
        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute(new_element_node,attribute_name,text))
        {
            SYSTEMUTIL_XML_Element_free(new_element_node);
            status = HNSM_INT_STATUS_NOT_OK;
        }
    }

    if ((status == HNSM_INT_STATUS_OK) &&
        (new_element != NULL))
    {
        *new_element = new_element_node;
    }

    HNSM_LOG_FN_EXIT();
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSM_XML_UTIL_AppendChildElementWithAttrInt
*  Description   :Appends CHild Element with Attribute of value Int
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSM_XML_UTIL_AppendChildElementWithAttrInt(
                                                    SYSTEMUTIL_XML_Node_t parent_xml_node,
                               const DOMString element_name,
                               const DOMString attribute_name,
                               LONG  val,
                               SYSTEMUTIL_XML_Element_t* new_element)
{
    UBYTE buffer[50];

    (void)snprintf((BYTE*)buffer, sizeof(buffer), "%d", val);

    return HNSM_XML_UTIL_AppendChildElementWithAttr(parent_xml_node, element_name, attribute_name,(const DOMString)buffer,new_element);

}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSM_XML_UTIL_AppendChildElementWithAttrUInt
*  Description   :Appends CHild Element with Attribute unsigned int
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSM_XML_UTIL_AppendChildElementWithAttrUInt(
                               _HNSM_IN_ SYSTEMUTIL_XML_Node_t parent_xml_node,
                               _HNSM_IN_ const DOMString element_name,
                               _HNSM_IN_ const DOMString attribute_name,
                               _HNSM_IN_ ULONG  val,
                               _HNSM_IN_ SYSTEMUTIL_XML_Element_t* new_element)
{
    UBYTE buffer[50];

    (void)snprintf((BYTE*)buffer, sizeof(buffer), "%u", val);

    return HNSM_XML_UTIL_AppendChildElementWithAttr(
                                    parent_xml_node,
                                    element_name,
                                    attribute_name,
                                    (const DOMString)buffer,
                                    new_element);

}

/****************************************************************************
*
*  Function Name:  HNSM_XmlUtilGetTextElemValue
*  Description   :returns the value of a text node,that belongs to an element (parent_xml_node)
*  Parameters    :
*  Returns       : DOMString
*
*****************************************************************************/
const DOMString HNSM_XmlUtilGetTextElemValue(SYSTEMUTIL_XML_Node_t parent_xml_node)
{

    SYSTEMUTIL_XML_Node_t val_elem;

    val_elem = SYSTEMUTIL_XML_Node_getFirstChild(parent_xml_node);

    if(val_elem != NULL)
    {
         return SYSTEMUTIL_XML_Node_getNodeValue(val_elem);
    }
    else
    {
        return NULL;
    }
}

/****************************************************************************
*
*  Function Name:  HNSM_XmlUtilGetNextElemTextValue
*  Description   :Gets Next Element Text Value
*  Parameters    :
*  Returns       : DOMString
*
*****************************************************************************/
const DOMString HNSM_XmlUtilGetNextElemTextValue(SYSTEMUTIL_XML_Node_t* child_xml_node)
{

    SYSTEMUTIL_XML_Node_t child_elem,val_elem;

    child_elem = SYSTEMUTIL_XML_Node_getNextSibling(*child_xml_node);

    *child_xml_node = child_elem;


    val_elem = SYSTEMUTIL_XML_Node_getFirstChild(child_elem);

    if(val_elem != NULL)
    {
        return SYSTEMUTIL_XML_Node_getNodeValue(val_elem);
    }
    else
    {
        return NULL;
    }
}


/****************************************************************************
*
*  Function Name:  HNSM_XmlUtilGetFirstElemAttrValue
*  Description   :returns the value of the first child text node that belongs to a parent element
*  Parameters    :
*  Returns       : DOmString
*
*****************************************************************************/
const DOMString HNSM_XmlUtilGetFirstElemAttrValue(SYSTEMUTIL_XML_Element_t* parent_xml_node,const DOMString attribute_name)
{
    SYSTEMUTIL_XML_Element_t child_elem;
    const DOMString attr = NULL;

    child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)(*parent_xml_node));

    if(child_elem!=NULL)
    {
        *parent_xml_node = child_elem;
        attr = SYSTEMUTIL_XML_Element_getAttribute(child_elem,attribute_name);
    }
    return attr;
}

/*this utility function returns the value of the next child text node that belongs to a parent element (parent_xml_node) , i.e <InstanceId>val<\InstanceId> this function returns val*/
/****************************************************************************
*
*  Function Name:  HNSM_XmlUtilGetNextElemAttrValue
*  Description   :gets Next Element Attribute Value
*  Parameters    :
*  Returns       : DOMString
*
*****************************************************************************/
const DOMString HNSM_XmlUtilGetNextElemAttrValue(SYSTEMUTIL_XML_Element_t* child_xml_node,const DOMString attribute_name)
{
    SYSTEMUTIL_XML_Element_t child_elem;
    const DOMString attr = NULL;

    child_elem = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_Node_getNextSibling((SYSTEMUTIL_XML_Node_t)(*child_xml_node));

    if(child_elem!=NULL)
    {
        *child_xml_node = child_elem;
        attr = SYSTEMUTIL_XML_Element_getAttribute(child_elem,attribute_name);
    }

    return attr;
}

