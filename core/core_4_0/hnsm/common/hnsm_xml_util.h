/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef __HNSM_XML_UTIL_H__ /* _HNSM_XML_UTIL_INT_H */
#define __HNSM_XML_UTIL_H__

#define MAP_SYSTEM_STATUS_TO_HNSM_STATUS(sys_status)  ((SYSTEM_STATUS_IS_OK(sys_status))? HNSM_INT_STATUS_OK: HNSM_INT_STATUS_NOT_OK)


const DOMString HNSM_XML_UTIL_GetNextElemTextValueWithCheck(SYSTEMUTIL_XML_Node_t *child_xml_node,
                                                        const BYTE *elem_name);

HNSM_INT_STATUS HNSM_XML_UTIL_ConvertString2Int(const DOMString str, LONG *integer);

HNSM_INT_STATUS HNSM_XML_UTIL_ConvertString2UInt(const DOMString str, ULONG *integer);

const DOMString HNSM_XML_UTIL_GetTextElemValueWithCheck(SYSTEMUTIL_XML_Node_t parent_xml_node,const BYTE *elem_name);

HNSM_INT_STATUS HNSM_XML_UTIL_AppendChildElementAndTextNodeInt(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                      const DOMString element_name,
                                      LONG val,
                                      SYSTEMUTIL_XML_Element_t* new_element);

HNSM_INT_STATUS HNSM_XML_UTIL_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_xml_node,
                            const DOMString element_name,
                            const DOMString attr_ns_node_name,
                            const DOMString attr_ns_value,
                            SYSTEMUTIL_XML_Element_t* element_node);

HNSM_INT_STATUS HNSM_XML_UTIL_AppendChildElementAndTextNode(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                  const DOMString element_name,
                                  const DOMString text,
                                  SYSTEMUTIL_XML_Element_t* new_element);

HNSM_INT_STATUS HNSM_XML_UTIL_AppendNewTextNode(SYSTEMUTIL_XML_Element_t parent_xml_node, const DOMString text);

HNSM_INT_STATUS HNSM_XML_UTIL_AppendNewChildElement(SYSTEMUTIL_XML_Node_t parent_xml_node,
                          const DOMString element_name,
                          SYSTEMUTIL_XML_Element_t* element_xml_node);

HNSM_INT_STATUS HNSM_XML_UTIL_AppendChildElementWithAttr(SYSTEMUTIL_XML_Node_t parent_xml_node,
                    const DOMString element_name,
                    const DOMString attribute_name,
                    const DOMString text,
                    SYSTEMUTIL_XML_Element_t* new_element);

HNSM_INT_STATUS HNSM_XML_UTIL_AppendChildElementWithAttrInt(SYSTEMUTIL_XML_Node_t parent_xml_node,
                               const DOMString element_name,
                               const DOMString attribute_name,
                               LONG  val,
                               SYSTEMUTIL_XML_Element_t* new_element);

HNSM_INT_STATUS HNSM_XML_UTIL_AppendChildElementWithAttrUInt(
                               _HNSM_IN_ SYSTEMUTIL_XML_Node_t parent_xml_node,
                               _HNSM_IN_ const DOMString element_name,
                               _HNSM_IN_ const DOMString attribute_name,
                               _HNSM_IN_ ULONG  val,
                               _HNSM_IN_ SYSTEMUTIL_XML_Element_t* new_element);

HNSM_INT_STATUS HNSM_XML_UTIL_AppendChildElementAndTextNodeUInt(
                                _HNSM_IN_ SYSTEMUTIL_XML_Node_t parent_xml_node,
                                _HNSM_IN_ const DOMString element_name,
                                _HNSM_IN_ LONG val,
                                _HNSM_OUT_ SYSTEMUTIL_XML_Element_t* new_element);


const DOMString HNSM_XmlUtilGetTextElemValue(SYSTEMUTIL_XML_Node_t parent_xml_node);

const DOMString HNSM_XmlUtilGetNextElemTextValue(SYSTEMUTIL_XML_Node_t* child_xml_node);
const DOMString HNSM_XmlUtilGetFirstElemAttrValue(SYSTEMUTIL_XML_Element_t* parent_xml_node,const DOMString attribute_name);
const DOMString HNSM_XmlUtilGetNextElemAttrValue(SYSTEMUTIL_XML_Element_t* child_xml_node,const DOMString attribute_name);


#endif /* _HNSM_XML_UTIL_INT_H */


