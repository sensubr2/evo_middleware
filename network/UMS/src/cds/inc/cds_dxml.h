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

#ifndef CDS_DXML_H_
#define CDS_DXML_H_


#include "ums_common.h"

#include "ums_dxml.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_CDS_DXML CDS server DXML wrapper
 * @ingroup UMS_CDS_SERVER
 *
 * This module provides cds server functions that wrap commonly used
 * functionality of the DXML library.
 */

/** @addtogroup UMS_CDS_DXML
 * @{
 */

/** Adds a \<DIDL-Lite> namespace element node.
 *
 * An optional NDS proprietary namespace URL may be supplied. This should be
 * NULL if not required.
 *
 * @param[in] xdoc - result document
 * @param[in] nds_ns - NDS proprietary namespace (may be NULL).
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
SYSTEM_STATUS UMS_CDSS_DXML_AddDIDLLiteNSElement(struct dxml_doc *xdoc,
                                                 const UMS_String nds_ns);

/** Adds a \<container\> element node along with the following attributes:
 *  parentID, id, childCount, restricted and searchable.
 *
 * @param[in] xdoc - result document
 * @param[in] parent_id - parent CDS Container ID attribute
 * @param[in] id - CDS Container ID attribute
 * @param[in] child_count - number of child containers
 * @param[in] restricted - restricted attribute
 * @param[in] searchable - searchable attribute
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
SYSTEM_STATUS UMS_CDSS_DXML_AddContainerNode(struct dxml_doc *xdoc,
                                             const UMS_String parent_id,
                                             const UMS_String id,
                                             uint32_t child_count,
                                             bool restricted,
                                             bool searchable);

/** Adds an \<item\> element node along with the following attributes:
 *  id, restricted, parentID and optionally refID.
 *
 * @param[in] xdoc - result document
 * @param[in] parent_id - parent CDS Container ID attribute
 * @param[in] id - CDS Item ID attribute
 * @param[in] ref_id - CDS Item refID attribute - empty string if not to be added
 * @param[in] restricted - restricted attribute
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
SYSTEM_STATUS UMS_CDSS_DXML_AddItemNode(struct dxml_doc *xdoc,
                                        const UMS_String parent_id,
                                        const UMS_String id,
                                        const UMS_String ref_id,
                                        bool restricted);

/** Adds a \<vx:updateData> namespace element node.
 * @note the NDS proprietary namespace URL is always added
 *
 * @param[in] xdoc - result document
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
SYSTEM_STATUS UMS_CDSS_DXML_AddVxUpdateDataNSElement(struct dxml_doc *xdoc);

/** Adds a transform element with the name ele_name and the following common attributes to it
 * xmlns= \namespace_val
 * xmlns:xsd="http://www.w3.org/2001/XMLSchema"
 * xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance"
 * xsi:schemaLocation= \schema_loc
 *
 * @param[in] xdoc - result document
 * @param[in] ele_name - Name of the XML element
 * @param[in] namespace_val - the xml namespace to be added to xmlns attribute
 * @param[in] schema_loc - the schema location to be added to xsi:schemaLocation attribute
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_FORMAT_INCORRECT
 * @retval #UMS_STATUS_DXML_PARAM_ERROR
 */
SYSTEM_STATUS UMS_CDSS_DXML_AddTransformNSElement(struct dxml_doc *xdoc,
                                                  const UMS_String ele_name,
                                                  const UMS_String namespace_val,
                                                  const UMS_String schema_loc);

/** @} */

/** @endcond */

#endif /* CDS_DXML_H_ */
