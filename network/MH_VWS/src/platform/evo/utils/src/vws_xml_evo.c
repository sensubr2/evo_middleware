/*
 * Copyright (c) Cisco System, Inc. 2014
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in 
 * Cisco and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco.  Use of
 * this material without an express licence from Cisco shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        vws_xml_fusionc
 * Description : VWS FUSION XML encode 
 */

#include "system_common.h"
#include "systemutil_xml.h"
#include "vws_xml_evo.h"
#include "vws_mem.h"
#include "vwss_diag.h"
#include "vwss_conv.h"
#include "vws_platform.h"
#include <string.h>
#include <stdlib.h>


#define VWS_XML_STR_NODE_LEN            32
#define VWS_XML_TIMEDATE_NODE_LEN       40

/* This function appends a new child element with a given namespace, e.g.
*
* <p:element_name xmlns:p="http://mynamespace.com"> */
SYSTEM_STATUS VWS_XML_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_node,
                                                           const DOMString element_name,
                                                           const DOMString attr_ns_node_name,
                                                           const DOMString attr_ns_value,
                                                           SYSTEMUTIL_XML_Element_t *new_element)
{
    SYSTEM_STATUS retval = VWS_STATUS_FAILED;
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;
    SYSTEMUTIL_XML_Document_t parent_doc;

    VWSS_DECLARE_FN();

    /* Get pointer to owner document of parent node. */
    parent_doc = SYSTEMUTIL_XML_Node_getOwnerDocument(parent_node);

    /* create element node as part of the input namespace*/
    retval = SYSTEMUTIL_XML_Document_createElementNS(parent_doc,
                                         attr_ns_value,
                                         element_name,
                                         &new_element_node);

    if (SYSTEM_STATUS_IS_OK(retval))
    {
         retval = SYSTEMUTIL_XML_Element_setAttributeNS(new_element_node,
                                             (const DOMString)("http://www.w3.org/2000/xmlns/"),
                                             attr_ns_node_name,
                                             attr_ns_value);

         if (SYSTEM_STATUS_IS_OK(retval))
         {
             retval = SYSTEMUTIL_XML_Node_appendChild(parent_node,
                                 (SYSTEMUTIL_XML_Node_t)new_element_node);

             if (SYSTEM_STATUS_IS_OK(retval) && (new_element != NULL))
             {
                 *new_element = new_element_node;
             }
         }
         else
         {
             VWSS_LOG_ERROR(("Fail to SYSTEMUTIL_XML_Element_setAttributeNS"));
         }
    }

    if (!SYSTEM_STATUS_IS_OK(retval) &&
     (new_element_node != NULL))
    {
         SYSTEMUTIL_XML_Element_free(new_element_node);
    }
    else
    {
         retval = VWS_STATUS_OK;
    } 
    return retval;

}

/* The following function appends a new child element to an existing parent node. */
SYSTEM_STATUS  VWS_XML_AppendNewChildElement(SYSTEMUTIL_XML_Node_t parent_node,
                                                         const DOMString element_name,
                                                         SYSTEMUTIL_XML_Element_t *new_element)
{
    SYSTEM_STATUS l_status = VWS_STATUS_FAILED;

    SYSTEMUTIL_XML_Element_t l_new_element_node = NULL;
    SYSTEMUTIL_XML_Document_t l_owner_document = NULL;

    VWSS_DECLARE_FN();

    l_owner_document = SYSTEMUTIL_XML_Node_getOwnerDocument(parent_node);


    if(SYSTEMUTIL_STATUS_OK !=SYSTEMUTIL_XML_Document_createElement(l_owner_document,
                                           element_name,
                                           &l_new_element_node))
    {
        VWSS_LOG_ERROR(("Failed to create new element from owner document."));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Node_appendChild(parent_node,
                                                                 (SYSTEMUTIL_XML_Node_t)l_new_element_node))
    {
         VWSS_LOG_ERROR(("Failed to append child node."));
         SYSTEMUTIL_XML_Element_free(l_new_element_node);
    }
    else
    {
        if(new_element != NULL)
        {
            *new_element = l_new_element_node;
        }
        l_status = VWS_STATUS_OK;
    }

    return l_status;

}

/* This function appends a text node to an existing element node */
SYSTEM_STATUS VWS_XML_AppendNewTextNode(SYSTEMUTIL_XML_Element_t parent_node,const DOMString text)
{
    SYSTEMUTIL_XML_Text_t l_text_node;
    SYSTEMUTIL_XML_Document_t l_owner_document;
    SYSTEM_STATUS l_status = VWS_STATUS_FAILED;

    VWSS_DECLARE_FN();

    l_owner_document = SYSTEMUTIL_XML_Node_getOwnerDocument((SYSTEMUTIL_XML_Node_t)parent_node);

    if(l_owner_document == NULL)
    {
        VWSS_LOG_ERROR(("doc owner is NULL"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Document_createTextNode( l_owner_document,
                                                                    text,
                                                                    (SYSTEMUTIL_XML_Node_t *)&l_text_node))
    {
        VWSS_LOG_ERROR(("Failed to create text node."));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)parent_node,
                                                                 (SYSTEMUTIL_XML_Node_t)l_text_node))
    {
        VWSS_LOG_ERROR(("Failed to append text node."));
        SYSTEMUTIL_XML_Node_free((SYSTEMUTIL_XML_Node_t)l_text_node);
    }
    else
    {
        l_status = VWS_STATUS_OK;
    }

    return l_status;
}

/* This function adds the following to an existing parent node:
*
* <element_name>text</element_name>
*/
SYSTEM_STATUS VWS_XML_AppendChildElementAndTextNode(SYSTEMUTIL_XML_Node_t parent_node,const DOMString element_name,const DOMString text )
{
    SYSTEMUTIL_XML_Element_t new_element_node;
    SYSTEM_STATUS l_status = VWS_STATUS_FAILED;

    VWSS_DECLARE_FN();

    if(VWS_STATUS_OK != VWS_XML_AppendNewChildElement(parent_node,element_name,&new_element_node))
    {
        VWSS_LOG_ERROR(("Failed to append child node to parent."));
    }
    else
    {
        if(text !=NULL)
        {
            if(VWS_STATUS_OK != VWS_XML_AppendNewTextNode(new_element_node, text))
            {
                VWSS_LOG_ERROR(("Failed to append text node to new child node."));
                SYSTEMUTIL_XML_Element_free(new_element_node);
            }
            else
            {
                l_status = VWS_STATUS_OK;
            }

        }
    }
    return l_status;
}
SYSTEM_STATUS VWS_XML_AppendChildElementAndStrHandleNode(SYSTEMUTIL_XML_Node_t parent_node,const DOMString element_name,SYSTEMSTRING_Handle str_handle)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    
    char *str = (char *)VWSS_formatString(str_handle);
    if (str)
    {
        status = VWS_XML_AppendChildElementAndTextNode(parent_node,
                                             (const DOMString) element_name,
                                             (const DOMString) str);
        VWS_free(str);
    }
    return status ;

}
/* This function adds the following to an existing parent node:
*
* <element_name>1234567</element_name>
*/
SYSTEM_STATUS VWS_XML_AppendChildElementAndUint32Node(SYSTEMUTIL_XML_Node_t parent_node,const DOMString element_name,uint32_t uint32_value )
{
    char str_buffer[VWS_XML_STR_NODE_LEN] = {0}; 
    snprintf(str_buffer, sizeof(str_buffer), "%u", uint32_value);        
    return VWS_XML_AppendChildElementAndTextNode(parent_node,element_name, (const DOMString) str_buffer);

}

/* This function adds the following to an existing parent node: 4 digital pin number
*
* <element_name>1234</element_name>
*/
SYSTEM_STATUS VWS_XML_AppendChildElementAndPinNode(SYSTEMUTIL_XML_Node_t parent_node,const DOMString element_name,uint32_t uint32_value )
{
    char str_buffer[VWS_XML_STR_NODE_LEN] = {0}; 
    snprintf(str_buffer, sizeof(str_buffer), "%04u", uint32_value);
    return VWS_XML_AppendChildElementAndTextNode(parent_node,element_name, (const DOMString) str_buffer);

}

SYSTEM_STATUS VWS_Format_TIMEDATE_To_XML(SYSTEMUTIL_XML_Node_t parent_node,
                                              const char *prop_name,
                                              uint32_t timeDate)
{
    time_t t_utc;
    struct tm tm_utc;
    char str[VWS_XML_TIMEDATE_NODE_LEN]; /* YYYY-MM-DDThh:mm:ssZ */

    t_utc = timeDate;
    gmtime_r(&t_utc, &tm_utc);
    strftime(str, sizeof(str), "%FT%TZ", &tm_utc);

    return VWS_XML_AppendChildElementAndTextNode(parent_node,
                                         (const DOMString)prop_name,
                                         (const DOMString) str);
}

static DOMString GetNodeValue(SYSTEMUTIL_XML_Node_t Node)
{
	SYSTEMUTIL_XML_Node_t l_Node = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
	DOMString l_NodeValue = NULL;

    VWSS_DECLARE_FN();

	if (SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE != (l_Node = SYSTEMUTIL_XML_Node_getFirstChild(Node)))
	{
		l_NodeValue = (DOMString)SYSTEMUTIL_XML_Node_getNodeValue(l_Node);
	}
	else
	{
		l_NodeValue = NULL;
	}
	return l_NodeValue;
}

SYSTEM_STATUS VWS_XML_Get_System_Locator(SYSTEMUTIL_XML_Node_t parentNode,
                                           const char *prop_name,
                                           SYSTEMLOCATOR_Handle *locator_handle)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
	SYSTEMUTIL_XML_NodeList_t l_elementList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Node_t l_node = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    VWSS_DECLARE_FN();

	l_elementList = SYSTEMUTIL_XML_Element_getElementsByTagName((SYSTEMUTIL_XML_Element_t)parentNode, (const DOMString)prop_name);

    if (l_elementList != SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE)
    {
        l_node = SYSTEMUTIL_XML_NodeList_item(l_elementList , 0);    
        const char *str =(const char *) GetNodeValue(l_node);
        VWSS_LOG_INFO(("Prop %s value %s", prop_name,str ));        
        status = VWSS_parseLocator((unsigned char*)str, locator_handle);
        if (status != VWS_STATUS_OK)
        {
            VWSS_LOG_WARN(("Invalid locator %s", str));
        }
    }
    else
    {
        VWSS_LOG_WARN(("Prop %s not found or invalid type", prop_name));
    }
    
	if(l_elementList != SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_NodeList_free(l_elementList);
	}

    return status;
}

SYSTEM_STATUS VWS_XML_Get_Bool(SYSTEMUTIL_XML_Node_t parentNode,
                                const char *prop_name,
                                bool *boolVal)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
	SYSTEMUTIL_XML_NodeList_t l_elementList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Node_t l_node = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    VWSS_DECLARE_FN();

	l_elementList = SYSTEMUTIL_XML_Element_getElementsByTagName((SYSTEMUTIL_XML_Element_t)parentNode, (const DOMString)prop_name);
    if (l_elementList != SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE)
    {
        l_node = SYSTEMUTIL_XML_NodeList_item(l_elementList , 0);
        const char *str = (const char *)GetNodeValue(l_node);
        if(0 == strcmp(str,"true"))
        {
            *boolVal = true;
            status = VWS_STATUS_OK;
        }
        else if(0 == strcmp(str,"false"))
        {
            *boolVal = false;
            status = VWS_STATUS_OK;
        }
        else
        {
            VWSS_LOG_WARN(("Prop %s invalid value %s", prop_name,str ));
        }
    }
    else
    {
        VWSS_LOG_INFO(("Prop %s not found", prop_name));    
    }

    if(l_elementList != SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE)
    {
        SYSTEMUTIL_XML_NodeList_free(l_elementList);
    }
    return status;
}


SYSTEM_STATUS VWS_XML_Get_Integer(SYSTEMUTIL_XML_Node_t parentNode,
                                const char *prop_name,
                                uint32_t *intVal)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
	SYSTEMUTIL_XML_NodeList_t l_elementList = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Node_t l_node = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    char    *end_ptr;
    uint32_t int_value;
    
    VWSS_DECLARE_FN();

	l_elementList = SYSTEMUTIL_XML_Element_getElementsByTagName((SYSTEMUTIL_XML_Element_t)parentNode, (const DOMString)prop_name);
    if (l_elementList != SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE)
    {
        l_node = SYSTEMUTIL_XML_NodeList_item(l_elementList , 0);
        const char *str = (const char *)GetNodeValue(l_node);
        int_value= strtoul(str, &end_ptr, 0);
        if(end_ptr == str )
        {
            VWSS_LOG_WARN(("Prop %s does not contain a valid integer(%s).", prop_name,str));
        }
        else
        {
            *intVal = int_value;
            status = VWS_STATUS_OK;
        }
    }
    else
    {
        VWSS_LOG_INFO(("Prop %s not found", prop_name));    
    }

    if(l_elementList != SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE)
    {
        SYSTEMUTIL_XML_NodeList_free(l_elementList);
    }
    return status;
}

