/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        		: Evolution
*  Task/Module Name    	: Remote Ui Manager
*  File Name           		: rum_service_helper.c
*  Author              			: Sujit P
*  Originated          		: 16/09/2011
*
*  Description         		: Calls related to support service actions like xml parse
*
*
******************************************************************************/

#include "rum_service.h"
#include "rum_service_helper.h"
#include "rum_config.h"
#include "string.h"




/* This function appends a new child element with a given namespace, e.g.
 *
 * <p:element_name xmlns:p="http://mynamespace.com"> */
RUM_STATUS RUM_Requests_XML_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_node,
                                                                                          const DOMString element_name,
                                                                                          const DOMString attr_ns_node_name,
                                                                                          const DOMString attr_ns_value,
                                                                                          SYSTEMUTIL_XML_Element_t *new_element)
{
    RUM_STATUS retval = RUM_HELPER_STATUS_NOT_OK;
    SYSTEM_STATUS sysretval = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;
    SYSTEMUTIL_XML_Document_t parent_doc;


    RUM_DIAG_LOG_FN_ENTRY(( "RUM_Requests_XML_AppendNewChildElementNS"));

    /* Get pointer to owner document of parent node. */
    parent_doc = SYSTEMUTIL_XML_Node_getOwnerDocument(parent_node);

    /* create element node as part of the input namespace*/
    sysretval = SYSTEMUTIL_XML_Document_createElementNS(parent_doc,
                                            attr_ns_value,
                                            element_name,
                                            &new_element_node);

    if (SYSTEM_STATUS_IS_OK(sysretval))
    {
        retval = SYSTEMUTIL_XML_Element_setAttributeNS(new_element_node,
                                            (const DOMString)("http://www.w3.org/2000/xmlns/"),
                                            attr_ns_node_name,
                                            attr_ns_value);

        if (SYSTEM_STATUS_IS_OK(sysretval))
        {
            retval = SYSTEMUTIL_XML_Node_appendChild(parent_node,
                                (SYSTEMUTIL_XML_Node_t)new_element_node);

            if (SYSTEM_STATUS_IS_OK(sysretval) && (new_element != NULL))
            {
                *new_element = new_element_node;
            }
        }
        else
        {
            RUM_DIAG_LOG_ERROR(("Failed to set Attribute NS"));
        }
    }

    if (!SYSTEM_STATUS_IS_OK(sysretval) &&
        (new_element_node != NULL))
    {
        SYSTEMUTIL_XML_Element_free(new_element_node);
    }
    else
    {
        retval = RUM_HELPER_STATUS_OK;
    }

    RUM_DIAG_LOG_FN_EXIT( (retval));
    return retval;

}


/* This function adds the following to an existing parent node:
 *
 * <element_name>text</element_name>
 */
RUM_STATUS RUM_Requests_XML_AppendChildElementAndTextNode(SYSTEMUTIL_XML_Node_t parent_node,
                                                                                                 const DOMString element_name,
                                                                                                 const DOMString text )
{
    SYSTEMUTIL_XML_Element_t new_element_node;
    RUM_STATUS l_status = RUM_HELPER_STATUS_NOT_OK;

    RUM_DIAG_LOG_FN_ENTRY(("RUM_Requests_XML_AppendChildElementAndTextNode" ));

    if(RUM_HELPER_STATUS_OK != RUM_Requests_XML_AppendNewChildElement(parent_node,
                                                                                    element_name,
                                                                                    &new_element_node))
    {
        RUM_DIAG_LOG_ERROR(("Failed to append child node to parent."));
    }
    else
    {
        if(text !=NULL)
        {

            if(RUM_HELPER_STATUS_OK != RUM_Requests_XML_AppendNewTextNode(new_element_node, text))
            {
                RUM_DIAG_LOG_ERROR(("Failed to append text node to new child node."));
                SYSTEMUTIL_XML_Element_free(new_element_node);
            }
            else
            {
                l_status = RUM_HELPER_STATUS_OK;
            }

        }
    }


    RUM_DIAG_LOG_FN_EXIT(( l_status));
    return l_status;
}


/* The following function appends a new child element to an existing parent node. */
RUM_STATUS  RUM_Requests_XML_AppendNewChildElement(SYSTEMUTIL_XML_Node_t parent_node,
                                                                    const DOMString element_name,
                                                                    SYSTEMUTIL_XML_Element_t *new_element)
{
    RUM_STATUS l_status = RUM_HELPER_STATUS_NOT_OK;

    SYSTEMUTIL_XML_Element_t l_new_element_node = NULL;
    SYSTEMUTIL_XML_Document_t l_owner_document = NULL;

    RUM_DIAG_LOG_FN_ENTRY(("RUM_Requests_XML_AppendNewChildElement"));

    l_owner_document = SYSTEMUTIL_XML_Node_getOwnerDocument(parent_node);


    if(SYSTEMUTIL_STATUS_OK !=SYSTEMUTIL_XML_Document_createElement(l_owner_document,
                                              element_name,
                                              &l_new_element_node))
    {
        RUM_DIAG_LOG_ERROR(("Failed to create new element from owner document."));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Node_appendChild(parent_node,
                                                                    (SYSTEMUTIL_XML_Node_t)l_new_element_node))
    {
        RUM_DIAG_LOG_ERROR(("Failed to append child node."));
        SYSTEMUTIL_XML_Element_free(l_new_element_node);
    }
    else
    {
        *new_element = l_new_element_node;
        l_status = RUM_HELPER_STATUS_OK;
    }

    RUM_DIAG_LOG_FN_EXIT( (l_status));
    return l_status;

}

/* This function appends a text node to an existing element node */
RUM_STATUS RUM_Requests_XML_AppendNewTextNode(SYSTEMUTIL_XML_Element_t parent_node,
                                                                                   const DOMString text)
{
    SYSTEMUTIL_XML_Text_t l_text_node;
    SYSTEMUTIL_XML_Document_t l_owner_document;
    RUM_STATUS l_status = RUM_HELPER_STATUS_NOT_OK;


    RUM_DIAG_LOG_FN_ENTRY(("RUM_Requests_XML_AppendNewTextNode"));

    l_owner_document = SYSTEMUTIL_XML_Node_getOwnerDocument((SYSTEMUTIL_XML_Node_t)parent_node);

    if(l_owner_document == NULL)
    {
       RUM_DIAG_LOG_ERROR(("doc owner is NULL"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Document_createTextNode( l_owner_document,
                                                                       text,
                                                                       (SYSTEMUTIL_XML_Node_t *)&l_text_node))
    {
        RUM_DIAG_LOG_ERROR(("Failed to create text node."));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)parent_node,
                                                                    (SYSTEMUTIL_XML_Node_t)l_text_node))
    {
        RUM_DIAG_LOG_ERROR(("Failed to append text node."));
        SYSTEMUTIL_XML_Node_free((SYSTEMUTIL_XML_Node_t)l_text_node);
    }
    else
    {
        l_status = RUM_HELPER_STATUS_OK;
    }

    RUM_DIAG_LOG_FN_EXIT((l_status));
    return l_status;

}



bool RUM_Requests_XML_CheckAttributesForSupportedProtocol(SYSTEMUTIL_XML_Document_t doc,          
                                               const DOMString namespaceURI,
                                               const DOMString localName)
{
	SYSTEMUTIL_XML_NodeList_t node_list = NULL;
	SYSTEMUTIL_XML_Node_t item_node = NULL;
	uint32_t	num_elem = 0;
	uint32_t	node_ct = 0;
	bool 		bProtocolSupported = false;
	const DOMString protocolString;
        char * ui_protocol = NULL;
	RUM_STATUS l_status = RUM_HELPER_STATUS_OK;

	

    RUM_DIAG_LOG_FN_ENTRY(("RUM_Requests_XML_CheckAttributesForSupportedProtocol"));
	l_status = RUM_ConfigGetValue(RUM_CONFIG_TYPE_UIPROTO_NAME,(void **) &ui_protocol);
	if (l_status != RUM_CONFIG_STATUS_OK)
	{
		RUM_DIAG_LOG_ERROR(("Unable to get config value UI Protocol"));
	}
	else
	{
		node_list = SYSTEMUTIL_XML_Document_getElementsByTagNameNS(doc, namespaceURI,localName);
		
		if (node_list)
		{
		
			num_elem = SYSTEMUTIL_XML_NodeList_length(node_list);
			
			for (node_ct = 0; node_ct < num_elem; node_ct++)
			{
			
				item_node = SYSTEMUTIL_XML_NodeList_item(node_list, node_ct);
				
				protocolString = SYSTEMUTIL_XML_Element_getAttribute((SYSTEMUTIL_XML_Element_t )item_node,(const DOMString)"shortName");
				if (protocolString != NULL)
				{
					if (0 == strcmp((const char *)protocolString, ui_protocol))
						bProtocolSupported = true;   /*Matching protocol*/
				}
			}

		}
		else
		{
		
			RUM_DIAG_LOG_INFO(("No device profile elements. SO we have to return all avaiable UI's as part of response.Return TRUE "));
			bProtocolSupported = true;
		}
	
		SYSTEMUTIL_XML_NodeList_free(node_list);
		
	}
    RUM_DIAG_LOG_FN_EXIT( bProtocolSupported);
	return 	bProtocolSupported;
}
