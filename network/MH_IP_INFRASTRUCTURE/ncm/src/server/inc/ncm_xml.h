/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        ncm_xml.h
 * Description :
 */

#ifndef NCM_XML_H_
#define NCM_XML_H_

#include <stdint.h>
#include <stdbool.h>

#include "system_common.h"
#include "systemutil_xml.h"

/** @cond PRIVATE_API */

/** @defgroup NCM_XML XML helpers
 * @ingroup NCM_COMMON
 *
 * This module provides helper functions that wrap commonly used
 * functionality of the XML library.
 */

/** @addtogroup NCM_XML
 * @{
 */

/** Retrieve the first element in an XML document
 *
 * The XML document is a wrapper node that can have processing nodes
 * (and possibly others) before the first actual XML element.
 *
 * This function just iterates through the node until we hit an
 * element node.
 *
 * @return Pointer to the first element in the document, or NULL if
 * the document does not contain an element node..
 */
SYSTEMUTIL_XML_Element_t NCM_XML_doc_getFirstElement(SYSTEMUTIL_XML_Document_t doc);


/** Retrieve the next sibling element in an XML document
 *
 * This function just iterates through the node until we hit an
 * element node.
 *
 * @return Pointer to the next element in the document, or NULL if
 * the node does not contain a next sibling node..
 */
SYSTEMUTIL_XML_Element_t NCM_XML_node_getNextElement(SYSTEMUTIL_XML_Node_t nodeptr);


/** Get the value of a text node of an element
 *
 * @param[in] parent - element containing the text node
 *
 * @return Value of the text node or NULL if it is not present.
 */
const DOMString NCM_XML_getChildTextNodeValue(SYSTEMUTIL_XML_Element_t parent);


/** Get the first child node of a node.
 *
 * @param[in] nodeptr - Node containing child nodes to search.
 *
 * @return First element node, or NULL.
 */
SYSTEMUTIL_XML_Node_t NCM_XML_node_getFirstChildNode(SYSTEMUTIL_XML_Node_t nodeptr);


/** Get the first named child node of a node.
 *
 * @param[in] nodeptr - Node containing child nodes to search.
 *
 * @param[in] name - qualified name of node to locate.
 *
 * @return First element node to match, or NULL.
 */
SYSTEMUTIL_XML_Node_t NCM_XML_node_getChildNode(SYSTEMUTIL_XML_Node_t nodeptr,
                             const DOMString name);


/** Get the node name.
 *
 * @param[in] nodeptr - Node.
 *
 * @return node name, or NULL.
 */
const DOMString NCM_XML_node_getNodeName(SYSTEMUTIL_XML_Node_t nodeptr);


/** Get the value of the text node in a named child element.
 *
 * @param[in] nodeptr - Node containing child elements to search.
 *
 * @param[in] name - qualified name of node to get the value for.
 *
 * @return Value of the text node or NULL if it is not present.
 */
const DOMString NCM_XML_node_getChildElementValue(SYSTEMUTIL_XML_Node_t nodeptr,
                                          const DOMString name);


/** Add a text node to an element
 *
 * @param[in] parent_node - parent element
 *
 * @param[in] text - text to be added to the text node
 *
 * @retval SYSTEMUTIL_STATUS_OK indicates successful completion of operation.
 *
 * @retval SYSTEMUTIL_STATUS_INVALID_PARAMETER indicates invalid parameter
 * passed.
 *
 * @retval SYSTEMUTIL_STATUS_NO_MEMORY indicates insufficient memory.
 *
 * @retval SYSTEMUTIL_STATUS_HIERARCHY_REQUEST_ERR indicates conflict in type
 * of child or ancestor.
 *
 * @retval SYSTEMUTIL_STATUS_INVALID_OBJECT indicates indicates new child was
 * created from a different document.
 *
 * @retval SYSTEMUTIL_STATUS_BUSY indicates node is read-only.
 */
SYSTEM_STATUS NCM_XML_appendNewTextNode(SYSTEMUTIL_XML_Element_t parent_node, const DOMString text);


/** Create an element and add it as a child to an existing element.
 *
 * @param[in] parent_node - parent element
 *
 * @param[in] element_name - the node name of the element to create
 *
 * @param[out] new_element - the child element that was created. The
 * caller may set this to NULL to indicate that the pointer is not
 * required.
 *
 * @retval SYSTEMUTIL_STATUS_OK indicates successful completion of operation.
 *
 * @retval SYSTEMUTIL_STATUS_INVALID_PARAMETER indicates invalid parameter
 * passed.
 *
 * @retval SYSTEMUTIL_STATUS_NO_MEMORY indicates insufficient memory.
 *
 * @retval SYSTEMUTIL_STATUS_HIERARCHY_REQUEST_ERR indicates conflict in type
 * of child or ancestor.
 *
 * @retval SYSTEMUTIL_STATUS_INVALID_OBJECT indicates indicates new child was
 * created from a different document.
 *
 * @retval SYSTEMUTIL_STATUS_BUSY indicates node is read-only.
 */
SYSTEM_STATUS NCM_XML_appendNewChildElement(SYSTEMUTIL_XML_Node_t parent_node,
                          const DOMString element_name,
                          SYSTEMUTIL_XML_Element_t *new_element);


/** Remove and free a child element from an existing parent node.
 *
 * @param[in] parent_node - parent element
 *
 * @param[in/out] element_node - the child element to remove. Pointer
 * will be set to NULL.
 *
 * @retval SYSTEMUTIL_STATUS_OK indicates successful completion of operation.
 *
 * @retval SYSTEMUTIL_STATUS_INVALID_PARAMETER indicates invalid parameter
 * passed.
 *
 * @retval SYSTEMUTIL_STATUS_NO_MEMORY indicates insufficient memory.
 *
 * @retval SYSTEMUTIL_STATUS_HIERARCHY_REQUEST_ERR indicates conflict in type
 * of child or ancestor.
 *
 * @retval SYSTEMUTIL_STATUS_INVALID_OBJECT indicates indicates new child was
 * created from a different document.
 *
 * @retval SYSTEMUTIL_STATUS_BUSY indicates node is read-only.
 */
SYSTEM_STATUS NCM_XML_removeChildElement(
        SYSTEMUTIL_XML_Node_t parent_node,
        SYSTEMUTIL_XML_Element_t * element_node);


/** Create an element with a text node and add it as a child to an
 * existing element.
 *
 * @param[in] parent_node - parent element
 *
 * @param[in] element_name - the node name of the element to create
 *
 * @param[in] text - text to be added to the text node
 *
 * @param[out] new_element - the child element that was created. The
 * caller may set this to NULL to indicate that the pointer is not
 * required.
 *
 * @retval SYSTEMUTIL_STATUS_OK indicates successful completion of operation.
 *
 * @retval SYSTEMUTIL_STATUS_INVALID_PARAMETER indicates invalid parameter
 * passed.
 *
 * @retval SYSTEMUTIL_STATUS_NO_MEMORY indicates insufficient memory.
 *
 * @retval SYSTEMUTIL_STATUS_HIERARCHY_REQUEST_ERR indicates conflict in type
 * of child or ancestor.
 *
 * @retval SYSTEMUTIL_STATUS_INVALID_OBJECT indicates indicates new child was
 * created from a different document.
 *
 * @retval SYSTEMUTIL_STATUS_BUSY indicates node is read-only.
 */
SYSTEM_STATUS NCM_XML_appendChildElementAndTextNode(SYSTEMUTIL_XML_Node_t parent_node,
                                  const DOMString element_name,
                                  const DOMString text,
                                  SYSTEMUTIL_XML_Element_t *new_element);


/** Create an element with an unsigned integer valued text node, and
 * add it as a child to an existing element.
 *
 * @param[in] parent_node - parent element
 *
 * @param[in] element_name - the node name of the element to create
 *
 * @param[in] val - the unsigned value to add to the text node
 *
 * @param[out] new_element - the child element that was created. The
 * caller may set this to NULL to indicate that the pointer is not
 * required.
 *
 * @retval SYSTEMUTIL_STATUS_OK indicates successful completion of operation.
 *
 * @retval SYSTEMUTIL_STATUS_INVALID_PARAMETER indicates invalid parameter
 * passed.
 *
 * @retval SYSTEMUTIL_STATUS_NO_MEMORY indicates insufficient memory.
 *
 * @retval SYSTEMUTIL_STATUS_HIERARCHY_REQUEST_ERR indicates conflict in type
 * of child or ancestor.
 *
 * @retval SYSTEMUTIL_STATUS_INVALID_OBJECT indicates indicates new child was
 * created from a different document.
 *
 * @retval SYSTEMUTIL_STATUS_BUSY indicates node is read-only.
 */
SYSTEM_STATUS NCM_XML_appendChildElementAndTextNodeUInt(SYSTEMUTIL_XML_Node_t parent_node,
                                     const DOMString element_name,
                                     uint32_t val,
                                     SYSTEMUTIL_XML_Element_t *new_element);


/** Add an attribute with an unsigned integer value to an existing
 * element.
 *
 * @param[in] element - parent element
 *
 * @param[in] name - attribute name
 *
 * @param[in] val - unsigned integer value of the attribute
 *
 * @return Status code returned by SYSTEMUTIL_XML_Element_setAttribute().
 */
SYSTEM_STATUS NCM_XML_elementSetAttributeUInt(SYSTEMUTIL_XML_Element_t element,
                            const DOMString name,
                            uint32_t val);


/** This function initialises SYSTEMUTIL_XML and acquires the SYSTEMUTIL
 * Context.
 *
  * @param[in] ctx - SYSTEMUTIL Context
 *
 * @retval #NCM_STATUS_OK     indicates successful completion of operation.
 *
 * @retval #NCM_STATUS_FAILED indicates error in operation.
 */
SYSTEM_STATUS NCM_XML_Init(SYSTEMUTIL_CTX_Context ctx);


/** This function terminates SYSTEMUTIL_XML and releases the SYSTEMUTIL
 * Context.
 *
 * @retval #NCM_STATUS_OK     indicates successful completion of operation.
 *
 * @retval #NCM_STATUS_FAILED indicates error in operation.
 */
SYSTEM_STATUS NCM_XML_Term(void);


/** This function creates an XML document.
 *
 * @param[in] doc - Pointer to hold pointer to the XML document.
 *
 * @return Status code returned by SYSTEMUTIL_XML_Document_createDocument().
 */
SYSTEM_STATUS NCM_XML_CreateDocument(SYSTEMUTIL_XML_Document_t *doc);

/** @} */

/** @endcond */

#endif /* NCM_XML_H_ */
