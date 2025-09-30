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

    Description:
    This module has the UMR (Renderer) device implementation prototypes.

*************************************************************************/

#ifndef UMR_XML_UTIL_H
#define UMR_XML_UTIL_H

/* XML UTIL PROTOTYPES */

SYSTEMUTIL_XML_Element_t UMR_XML_UTIL_doc_getFirstElement(SYSTEMUTIL_XML_Document_t doc);

SYSTEMUTIL_XML_Element_t UMR_XML_UTIL_doc_getFirstElement(SYSTEMUTIL_XML_Document_t doc);

SYSTEM_STATUS UMR_XML_UTIL_LastChange_Add_Attr(SYSTEMUTIL_XML_Document_t doc,
                                            char **ele_names,
                                            char **ele_values,
                                            int32_t num_elements);

SYSTEM_STATUS UMR_XML_UTIL_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                    SYSTEMUTIL_XML_Element_t *child_element,
                                    const uint8_t* child_element_name,
                                    const char* namespaceURI,
                                    const uint8_t* attribute_name,
                                    const uint8_t* attribute_value);

/* The following function appends a new child element to an existing parent node. */
SYSTEM_STATUS  UMR_XML_UTIL_AppendNewChildElement(SYSTEMUTIL_XML_Node_t parent_node,
                                                const DOMString element_name,
                                                SYSTEMUTIL_XML_Element_t *new_element);

/* This function appends a text node to an existing element node */
SYSTEM_STATUS UMR_XML_UTIL_AppendNewTextNode(SYSTEMUTIL_XML_Element_t parent_node,
                                            const DOMString text);

/* This function appends an attribute to an existing element node */
SYSTEM_STATUS UMR_XML_UTIL_SetAttribute(SYSTEMUTIL_XML_Element_t element,
                                         const DOMString name,
                                         const DOMString value);

/* This function adds the following to an existing parent node:
 *
 * <element_name>text</element_name>
 */
SYSTEM_STATUS UMR_XML_UTIL_AppendChildElementAndTextNode(SYSTEMUTIL_XML_Node_t parent_node,
                                                     const DOMString element_name,
                                                     const DOMString text );

SYSTEM_STATUS UMR_XML_UTIL_LastChangeDoc_Create(SYSTEMUTIL_XML_Document_t *doc);

const DOMString UMR_XML_UTIL_Str_GetChildNodeValue(SYSTEMUTIL_XML_Node_t nodeptr,
                                                                const DOMString name);

SYSTEM_STATUS UMR_XML_RCS_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_node,
                                                  const DOMString element_name,
                                                  const DOMString attr_ns_node_name,
                                                  const DOMString attr_ns_value,
                                                  SYSTEMUTIL_XML_Element_t *new_element);

const DOMString UMR_XML_UTIL_GetElementValueByTagName(SYSTEMUTIL_XML_Document_t elem,
                                                                const DOMString localName);

SYSTEM_STATUS UMR_XML_UTIL_RCS_LastChangeDoc_Create(SYSTEMUTIL_XML_Document_t *doc);

SYSTEM_STATUS UMR_XML_UTIL_Create_Document(SYSTEMUTIL_XML_Document_t *doc);

SYSTEM_STATUS UMR_XML_UTIL_Create_DIDL_Element(SYSTEMUTIL_XML_Document_t doc,
                                               SYSTEMUTIL_XML_Element_t *new_element_node);

DOMString UMR_XML_UTIL_DocumentToString(SYSTEMUTIL_XML_Document_t doc);

void UMR_XML_UTIL_FreeDomString(DOMString str);

#endif /* UMR_XML_UTIL_H */

