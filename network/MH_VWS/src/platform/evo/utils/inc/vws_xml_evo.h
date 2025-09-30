/*
 * Copyright (c) Cisco Systems, Inc. 2014
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Cisco and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco.  Use of
 * this material without an express licence from Cisco shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */
#ifndef VWS_XML_FUSION_H
#define VWS_XML_FUSION_H

#include "system_common.h"
#include "systemstring.h"
#include "systemutil_xml.h"
#include "systemlocator.h"


#ifdef __cplusplus
extern "C" {
#endif

SYSTEM_STATUS VWS_XML_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_node,
                                                           const DOMString element_name,
                                                           const DOMString attr_ns_node_name,
                                                           const DOMString attr_ns_value,
                                                           SYSTEMUTIL_XML_Element_t *new_element);


SYSTEM_STATUS  VWS_XML_AppendNewChildElement(SYSTEMUTIL_XML_Node_t parent_node,
                                             const DOMString element_name,
                                             SYSTEMUTIL_XML_Element_t *new_element);


SYSTEM_STATUS VWS_XML_AppendNewTextNode(SYSTEMUTIL_XML_Element_t parent_node,const DOMString text);

SYSTEM_STATUS VWS_XML_AppendChildElementAndTextNode(SYSTEMUTIL_XML_Node_t parent_node,const DOMString element_name,const DOMString text );

SYSTEM_STATUS VWSS_XML_AppendChildElementAndStrHandleNode(SYSTEMUTIL_XML_Node_t parent_node,const DOMString element_name,SYSTEMSTRING_Handle str_handle);
SYSTEM_STATUS VWS_XML_AppendChildElementAndUint32Node(SYSTEMUTIL_XML_Node_t parent_node,const DOMString element_name,uint32_t uint32_value );
SYSTEM_STATUS VWS_XML_AppendChildElementAndPinNode(SYSTEMUTIL_XML_Node_t parent_node,const DOMString element_name,uint32_t uint32_value );
SYSTEM_STATUS VWS_XML_AppendChildElementAndStrHandleNode(SYSTEMUTIL_XML_Node_t parent_node,const DOMString element_name,SYSTEMSTRING_Handle str_handle);
SYSTEM_STATUS VWS_XML_Get_Bool(SYSTEMUTIL_XML_Node_t parentNode,const char *prop_name,bool *boolVal);
SYSTEM_STATUS VWS_XML_Get_System_Locator(SYSTEMUTIL_XML_Node_t parentNode,const char *prop_name,SYSTEMLOCATOR_Handle *locator_handle);
SYSTEM_STATUS VWS_XML_Get_Integer(SYSTEMUTIL_XML_Node_t parentNode,const char *prop_name,uint32_t *intVal);
SYSTEM_STATUS VWS_Format_TIMEDATE_To_XML(SYSTEMUTIL_XML_Node_t parent_node,const char *prop_name,uint32_t timeDate);


#ifdef __cplusplus
}
#endif

#endif /* VWS_JSON_FUSION_H */

