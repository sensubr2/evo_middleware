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
 * File :        ums_ixml.h
 * Description :
 */

#ifndef UMS_IXML_H_
#define UMS_IXML_H_

#include <stdint.h>
#include <stdbool.h>

#include "system_common.h"
#include "systemutil_xml.h"

#include "ums_common.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_IXML XML helpers
 * @ingroup UMS_COMMON
 *
 * This module provides helper functions that wrap commonly used
 * functionality of the IXML library.
 */

/** @addtogroup UMS_IXML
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
SYSTEMUTIL_XML_Element_t UMS_IXML_DocGetFirstElement(SYSTEMUTIL_XML_Document_t doc);

/** Get the value of a text node of an element
 *
 * @param[in] parent - element containing the text node
 *
 * @return Value of the text node or NULL if it is not present.
 */
const UMS_String UMS_IXML_GetChildTextNodeValue(SYSTEMUTIL_XML_Element_t parent);

/** Get the first named child node of a node.
 *
 * @param[in] nodeptr - Node containing child nodes to search.
 *
 * @param[in] name - qualified name of node to locate.
 *
 * @return First element node to match, or NULL.
 */
SYSTEMUTIL_XML_Node_t UMS_IXML_NodeGetChildNode(SYSTEMUTIL_XML_Node_t nodeptr,
                                                const UMS_String name);

/** Get the value of the text node in a named child element.
 *
 * @param[in] nodeptr - Node containing child elements to search.
 *
 * @param[in] name - qualified name of node to get the value for.
 *
 * @return Value of the text node or NULL if it is not present.
 */
const UMS_String UMS_IXML_NodeGetChildElementValue(SYSTEMUTIL_XML_Node_t nodeptr,
                                                   const UMS_String name);

/** Get the first named child node of an element.
 *
 * @param[in] nodeptr - Node containing child nodes to search.
 *
 * @param[in] namespaceURI - namespace of node to locate.
 *
 * @param[in] localname - local name of node to locate.
 *
 * @return First element node to match, or NULL.
 */
SYSTEMUTIL_XML_Node_t UMS_IXML_NodeGetChildNodeNS(SYSTEMUTIL_XML_Node_t nodeptr,
                                                  const UMS_String namespaceURI,
                                                  const UMS_String localname);

/** Get the value of the text node in a named child element.
 *
 * @param[in] nodeptr - Element containing child elements to search.
 *
 * @param[in] namespaceURI - namespace of node to locate.
 *
 * @param[in] localname - local name of node to get the value for.
 *
 * @return Value of the text node or NULL if it is not present.
 */
const UMS_String UMS_IXML_NodeGetChildElementValueNS(SYSTEMUTIL_XML_Node_t nodeptr,
                                                     const UMS_String namespaceURI,
                                                     const UMS_String localname);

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
SYSTEM_STATUS UMS_IXML_AppendNewTextNode(SYSTEMUTIL_XML_Element_t parent_node, const UMS_String text);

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
SYSTEM_STATUS UMS_IXML_AppendNewChildElement(SYSTEMUTIL_XML_Node_t parent_node,
                                          const UMS_String element_name,
                                          SYSTEMUTIL_XML_Element_t *new_element);

/** Create an element which declares a namespace and prefix, and add
 * it as a child to an existing element.
 *
 * @note Due to a problem in the XML library handling of default
 * namespaces, additional namespace attributes for this element should
 * be added using SYSTEMUTIL_XML_Element_setAttribute rather than
 * SYSTEMUTIL_XML_Element_setAttributeNS.
 *
 * @param[in] parent_node - parent element
 *
 * @param[in] element_name - the fully qualified node name of the
 * element to create
 *
 * @param[in] attr_ns_node_name - the XML namespace attribute which
 * also identifies the namespace prefix. For example "xmlns:dc". When
 * setting the default namespace, this is "xmlns".
 *
 * @param[in] attr_ns_value - the XML namespace. For example
 * "urn:schemas-upnp-org:metadata-1-0"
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
 * @retval SYSTEMUTIL_STATUS_NAMESPACE_ERR indicates either the qualified name
 * or namespace URI is malformed.
 *
 * @retval SYSTEMUTIL_STATUS_FAILED indicates the operation could not be
 * completed.
 *
 * @retval SYSTEMUTIL_STATUS_HIERARCHY_REQUEST_ERR indicates conflict in type
 * of child or ancestor.
 *
 * @retval SYSTEMUTIL_STATUS_INVALID_OBJECT indicates indicates new child was
 * created from a different document.
 *
 * @retval SYSTEMUTIL_STATUS_BUSY indicates node is read-only.
 */
SYSTEM_STATUS UMS_IXML_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_node,
                                           const UMS_String element_name,
                                           const UMS_String attr_ns_node_name,
                                           const UMS_String attr_ns_value,
                                           SYSTEMUTIL_XML_Element_t *new_element);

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
SYSTEM_STATUS UMS_IXML_AppendChildElementAndTextNode(SYSTEMUTIL_XML_Node_t parent_node,
                                          const UMS_String element_name,
                                          const UMS_String text,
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
SYSTEM_STATUS UMS_IXML_AppendChildElementAndTextNodeUInt(SYSTEMUTIL_XML_Node_t parent_node,
                                          const UMS_String element_name,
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
SYSTEM_STATUS UMS_IXML_ElementSetAttributeUInt(SYSTEMUTIL_XML_Element_t element,
                                               const UMS_String name,
                                               uint32_t val);

/** This function initialises SYSTEMUTIL_XML and acquires the SYSTEMUTIL
 * Context.
 *
 * @retval #UMS_STATUS_OK     indicates successful completion of operation.
 *
 * @retval #UMS_STATUS_FAILED indicates error in operation.
 */
SYSTEM_STATUS UMS_IXML_Init(void);

/** This function terminates SYSTEMUTIL_XML and releases the SYSTEMUTIL
 * Context.
 *
 * @retval #UMS_STATUS_OK     indicates successful completion of operation.
 *
 * @retval #UMS_STATUS_FAILED indicates error in operation.
 */
SYSTEM_STATUS UMS_IXML_Term(void);

/** This function returns a pre-allocated buffer for use by
 * UMS_IXML_DocumentToStringInBuffer.
 *
 * @param[out] size - optional parameter to obtain the buffer size (may be NULL)
 *
 * @return buffer for UMS_IXML_DocumentToStringInBuffer to use
 *         or NULL on failure.
 */
uint8_t *UMS_IXML_GetOutputBuffer(uint32_t *size);

/** This function releases the buffer returned by UMS_IXML_GetOutputBuffer back
 * into the available pool of buffers for UMS_IXML_DocumentToStringInBuffer.
 */
void UMS_IXML_ReleaseOutputBuffer(const uint8_t *buf);

/** This function prints an XML document into a pre-allocated buffer.
 *
 * @param[in] doc - The XML document to be printed.
 *
 * @param[in] buf - The buffer to hold the printed XML document.
 *
 * @return Status code returned by SYSTEMUTIL_XML_DocumenttoStringInBuffer.
 */
SYSTEM_STATUS UMS_IXML_DocumentToStringInBuffer(SYSTEMUTIL_XML_Document_t doc,
                                                uint8_t *buf);

/** This function creates an XML document.
 *
 * @param[in] doc - Pointer to hold pointer to the XML document.
 *
 * @return Status code returned by SYSTEMUTIL_XML_Document_createDocument().
 */
SYSTEM_STATUS UMS_IXML_CreateDocument(SYSTEMUTIL_XML_Document_t *doc);

/** This function parses a buffer into an XML document.
 *
 * @param[in]  buffer - Pointer to the buffer to be parsed in to an XML
 *                      document.
 *
 * @param[out] doc    - Pointer to hold pointer to an XML document.
 *
 * @return Status code returned by SYSTEMUTIL_XML_ParseBuffer().
 */
SYSTEM_STATUS UMS_IXML_ParseBuffer(const uint8_t *buffer,
                                   SYSTEMUTIL_XML_Document_t *doc);

/** This function converts an XML node to a UMS_String.
 *
 * @param[in] nodeptr - Pointer to an XML node.
 *
 * @return UMS_String containing value of the node or NULL.
 */
UMS_String UMS_IXML_NodeToString(SYSTEMUTIL_XML_Node_t nodeptr);

/** This function converts an XML document to a UMS_String.
 *
 * @param[in] doc - Pointer to the XML document.
 *
 * @return UMS_String pointer containing value of the document or NULL.
 */
UMS_String UMS_IXML_DocumentToString(SYSTEMUTIL_XML_Document_t doc);

/** This function frees the specified UMS_String.
 *
 * @param[in] buf - UMS_String to be freed.
 *
 * @retval None.
 */
void UMS_IXML_FreeUMS_String(UMS_String buf);

/** This function clones an XML node.
 *
 * @param[in] nodeptr - Pointer to XML node.
 *
 * @param[in] deep - Specifies whether clone should be deep or shallow copy.
 *
 * @return Pointer to the node's clone or NULL.
 */
SYSTEMUTIL_XML_Node_t UMS_IXML_CloneNode(SYSTEMUTIL_XML_Node_t nodeptr,
                                         bool deep);

/** This function loads an XML document.
 *
 * @param[in]  xmlFile - Data to be loaded in XML Document.
 *
 * @param[out] doc - Pointer to store the pointer to XML document.
 *
 * @return Status code returned by SYSTEMUTIL_XML_LoadDocument().
 */
SYSTEM_STATUS UMS_IXML_LoadDocument(const char* xmlFile,
                                    SYSTEMUTIL_XML_Document_t *doc);

/** This function returns a clone of the specified UMS_String.
 *
 * @param[in] src - UMS_String to be cloned.
 *
 * @return clone of the UMS_String or NULL if it is not present.
 */
UMS_String UMS_IXML_CloneUMS_String(const UMS_String src);
/** @} */

/** @endcond */

#endif /* UMS_IXML_H_ */

