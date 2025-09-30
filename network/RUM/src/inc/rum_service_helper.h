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
#ifndef _INC_SERV_HELPER_RUM_
#define _INC_SERV_HELPER_RUM_

#include "rum_common.h"

/* This function appends a new child element with a given namespace, e.g.
 *
 * <p:element_name xmlns:p="http://mynamespace.com"> */
RUM_STATUS RUM_Requests_XML_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_node,
                                                                                          const DOMString element_name,
                                                                                          const DOMString attr_ns_node_name,
                                                                                          const DOMString attr_ns_value,
                                                                                          SYSTEMUTIL_XML_Element_t *new_element);

RUM_STATUS RUM_Requests_XML_AppendChildElementAndTextNode(SYSTEMUTIL_XML_Node_t parent_node,
                                                                                                 const DOMString element_name,
                                                                                                 const DOMString text );

RUM_STATUS  RUM_Requests_XML_AppendNewChildElement(SYSTEMUTIL_XML_Node_t parent_node,
                                                                    const DOMString element_name,
                                                                    SYSTEMUTIL_XML_Element_t *new_element);

RUM_STATUS RUM_Requests_XML_AppendNewTextNode(SYSTEMUTIL_XML_Element_t parent_node,
                                                                                   const DOMString text);


bool RUM_Requests_XML_CheckAttributesForSupportedProtocol(SYSTEMUTIL_XML_Document_t doc,          
                                               const DOMString namespaceURI,
                                               const DOMString localName);



#endif

