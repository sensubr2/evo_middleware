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
 */

#ifndef UMS_DXML_H_
#define UMS_DXML_H_

#include <stddef.h>
#include <stdint.h>

#include "system_common.h"

#include "ums_common.h"
#include "ums_common_priv.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_DXML XML direct formatting library
 * @ingroup UMS_COMMON
 *
 * XML library for formatting directly into a buffer. This library is to
 * facilitate efficient XML authoring into a user supplied text buffer. It can
 * be used to format an entire or partial document. Namespaces are not handled
 * directly, these are treated like normal attributes.
 *
 * @addtogroup UMS_DXML
 * @{
 */


/** Macro to define status return codes. */
#define UMS_STATUS_DXML_ST(status, severity)                     \
    UMS_STATUS(UMS_STATUS_DXML | (status), (severity))

/** Generic success */
#define UMS_STATUS_DXML_OK UMS_STATUS_DXML_ST(0u, SEVERITY_NONE)

/** An unexpected error has occurred. */
#define UMS_STATUS_DXML_INTERNAL_ERROR UMS_STATUS_DXML_ST(1u, SEVERITY_SEVERE)

/** Not enough room in buffer for requested addition. */
#define UMS_STATUS_DXML_BUFFER_FULL UMS_STATUS_DXML_ST(2u, SEVERITY_WARNING)

/** The user is attempting invalid formatting - e.g. adding attributes to an
 * element after creating a text node. */
#define UMS_STATUS_DXML_FORMAT_INCORRECT UMS_STATUS_DXML_ST(3u, SEVERITY_SEVERE)

/** The user has passed an invalid parameter (e.g. NULL pointer). */
#define UMS_STATUS_DXML_PARAM_ERROR UMS_STATUS_DXML_ST(4u, SEVERITY_SEVERE)

/** The user has attempted to surpass the maximum element depth. */
#define UMS_STATUS_DXML_EL_DEPTH_EXCEED UMS_STATUS_DXML_ST(5u, SEVERITY_SEVERE)

/** Maximum depth of the XML element tree. */
#define DXML_ELEMENT_DEPTH   (6u)

/** State enumeration.
 */
enum dxml_state
{
    XST_START,        /**< Initial state */
    XST_EL_OPEN,      /**< Element open, attributes may be added. */
    XST_CHILD_TN,     /**< Child text node added. */
    XST_CHILD_EL,     /**< Child element node added and terminated. */
    XST_CLOSED        /**< Document closed. */
};

/** Element info structure
 */
struct dxml_element
{
    const uint8_t* el_name;    /**< element name, pointer to const data */
    size_t el_name_len;         /**< element length */
};

/** XML buffer details
 */
struct dxml_buff
{
    void *p;        /**< buffer pointer */
    size_t size;    /**< buffer size */
    size_t pos;     /**< buffer position at end of formatted string */
};

/** XML document structure
 * Must not be modified by clients, for internal use only.
 */
struct dxml_doc
{
    struct dxml_buff buff;   /**< Text buffer details */
    size_t term_req;        /**< Required space for XML tag termination */
    uint32_t num_el;        /**< Number of open elements */
    enum dxml_state state;   /**< State of the current write position */
    struct dxml_element el[DXML_ELEMENT_DEPTH]; /**< Open element history */
};

/** XML formatting function typedef.
 * @param[in] buff - pointer to buffer beginning
 * @param[in] buff_size - available buffer size
 * @param[in] priv - private data for formatting function
 *
 * @return SYSTEM_STATUS
 */
typedef SYSTEM_STATUS (*dxml_format_fn) (struct dxml_buff* buff,
                                         size_t buff_size,
                                         void *priv);

/** Start an XML document formatting session.
 * Initialises the dxml_doc structure for use with formatting functions. This
 * function must be called first.
 *
 * @param[in] xdoc - structure to initialise
 * @param[in] buff - buffer pointer
 * @param[in] buff_size - available buffer size
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
SYSTEM_STATUS UMS_DXML_create_doc(struct dxml_doc *xdoc,
                                  void *buff,
                                  size_t buff_size);

/** Add a new XML element.
 * The new element should be closed via the function #UMS_DXML_close_element.
 *
 * @param[in] xdoc - pointer to xdoc instance
 * @param[in] el_name - element name
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
SYSTEM_STATUS UMS_DXML_open_element(struct dxml_doc *xdoc,
                                   const uint8_t *el_name);

/** Close the last open XML element.
 *
 * @param[in] xdoc - pointer to xdoc instance
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
SYSTEM_STATUS UMS_DXML_close_element(struct dxml_doc *xdoc);

/** Add a attribute to an open element, performing escaping as necessary.
 * This function must be called after #UMS_DXML_open_element but before
 * #UMS_DXML_add_text_node or #UMS_DXML_close_doc.
 *
 * @param[in] xdoc - pointer to xdoc instance
 * @param[in] attr_name - attribute name
 * @param[in] attr_val - attribute value
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
SYSTEM_STATUS UMS_DXML_add_attribute(struct dxml_doc *xdoc,
                                     const uint8_t *attr_name,
                                     const uint8_t *attr_val);

/** Add a text node inside an open element, performing escaping as necessary.
 * This function should be called after #UMS_DXML_open_element and before
 * #UMS_DXML_close_doc.
 *
 * @param[in] xdoc - pointer to xdoc instance
 * @param[in] text - unescaped text to be added
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
SYSTEM_STATUS UMS_DXML_add_text_node(struct dxml_doc *xdoc,
                                     const uint8_t *text);

/** Closes an open document.
 * All open tags should be closed before calling this function.
 *
 * @param[in] xdoc - pointer to xdoc instance
 * @param[out] len - final string length
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
SYSTEM_STATUS UMS_DXML_close_doc(struct dxml_doc *xdoc,
                                 size_t *len);

/** Retrieves buffer pointer that \p xdoc was initialised with.
 *
 * @param[in] xdoc - pointer to xdoc instance
 *
 * @return buffer pointer
 */
void *UMS_DXML_get_buffer(const struct dxml_doc *xdoc);

/** @} */

/** @endcond */

#endif /* UMS_DXML_H_ */

