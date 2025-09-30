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
 */

/** @cond PRIVATE_API */

/** @defgroup UMS_DXML_HELP UMS DXML helper functions
 * @ingroup UMS_COMMON
 *
 * This module provides simple helper functions to the UMS DXML library.
 */

/** @addtogroup UMS_DXML_HELP
 * @{
 */

#ifndef UMS_DXML_HELP_H_
#define UMS_DXML_HELP_H_

#include <stdint.h>

#include "system_common.h"
#include "systemutil_xml.h"

#include "ums_dxml.h"

/** This function obtains a UPnP response buffer and initialises the xdoc
 * document.
 *
 * @param[in] xdoc - XML document
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
SYSTEM_STATUS UMS_DXMLH_getUpnpRespDoc(struct dxml_doc *xdoc);

/** This function closes the DXML document and returns a pointer to the document
 * buffer.
 *
 * @param[in] xdoc - XML document
 * @param[out] buff - buffer with formatted XML (NULL terminated).
 * @param[out] len - length of the formatted XML, not including NULL terminator
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
SYSTEM_STATUS UMS_DXMLH_finaliseUpnpRespDoc(struct dxml_doc *xdoc,
                                            uint8_t **buff,
                                            size_t *len);

/** Releases a UPnP response buffer from a DXML document.
 *
 * @param[in] xdoc - XML document
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
void UMS_DXMLH_releaseUpnpRespDoc(struct dxml_doc *xdoc);

/** This function formats an element with a namespace attribute, e.g.
 *
   @verbatim
   <element xmlns:ns="ns_value"
   @endverbatim
 *
 * The element is not closed by this call and further attributes may be added.
 *
 * @param[in] xdoc - XML document
 * @param[in] element_name - element name
 * @param[in] attr_ns_node_name - attribute node name string
 * @param[in] attr_ns_value - attribute node value string
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
SYSTEM_STATUS UMS_DXMLH_appendElementNS(struct dxml_doc *xdoc,
                                        const uint8_t *element_name,
                                        const uint8_t *attr_ns_node_name,
                                        const uint8_t *attr_ns_value);

/** This function formats an element and text node pairing, e.g.
 *
  @verbatim
  <element_name>text</element_name>
  @endverbatim
 * The new element node is closed and nothing further can be added to it.
 *
 * @param[in] xdoc - XML document
 * @param[in] element_name - element name
 * @param[in] text - text node string
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
SYSTEM_STATUS UMS_DXMLH_appendElementTextNode(struct dxml_doc *xdoc,
                                              const uint8_t *element_name,
                                              const uint8_t *text);

/** This function formats an unsigned integer to a string and adds the
 * following to an existing parent node:
  @verbatim
   <element_name>12345</element_name>
  @endverbatim
 * The new element node is closed and nothing further can be added to it.
 *
 * @param[in] xdoc - XML document
 * @param[in] element_name - element name
 * @param[in] val - integer text node value
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 *
 */
SYSTEM_STATUS UMS_DXMLH_appendElementAndTextNodeUInt(struct dxml_doc *xdoc,
                                                     const uint8_t *element_name,
                                                     uint32_t val);

/** This function formats an unsigned integer as a string and adds an
 * attribute to an existing element with the provided name.
 *
   @verbatim
   <exist_element attr_name="1234"
   @endverbatim
 *
 * The element is not closed by this call and further attributes may be added.
 *
 * @param[in] xdoc - XML document
 * @param[in] attr_name - attribute name
 * @param[in] attr_val - integer attribute value
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
SYSTEM_STATUS UMS_DXMLH_addAttributeUint(struct dxml_doc *xdoc,
                                         const uint8_t *attr_name,
                                         uint32_t attr_val);

/** @} */

/** @endcond */

#endif /* UMS_DXML_HELP_H_ */

