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

#ifndef CDS_FEATURE_LIST_H_
#define CDS_FEATURE_LIST_H_

#include <stdint.h>

#include "system_common.h"

#include "systemutil_xml.h"

#include "ums_common.h"
/** @cond PRIVATE_API */

/** @defgroup UMS_CDS_FEATURE_LIST CDS server Feature List
 * @ingroup UMS_CDS_SERVER
 *
 * This module handles the registration of features for the CDS
 * Server Feature List and formats the response to the GetFeatureList action.
 *
 */

/** @addtogroup UMS_CDS_FEATURE_LIST
 * @{
 */

/** Initialise the CDS Server Feature List module
 *
 * @retval #UMS_STATUS_OK - CDS Feature List initialisation ok
 *
 * @retval #UMS_STATUS_FAILED - CDS CDS Feature List initialisation failed
 */
SYSTEM_STATUS UMS_CDSS_FL_Init(void);

/** Terminate CDS Server Feature List module
 *
 */
void UMS_CDSS_FL_Term(void);

/** Registers features to be included in the CDS Server Feature List.
 *
 * @param[in] name - feature name, e.g. "EPG", "TUNER" etc.
 * @param[in] object_ids - CSV list of container object ids
 * @param[in] version - version number
 *
 * @retval #UMS_STATUS_OK
 * @retval #UMS_STATUS_FAILED
 */
SYSTEM_STATUS UMS_CDSS_FL_RegisterFeature(const UMS_String name,
                                          const UMS_String object_ids,
                                          uint32_t version);

/** Populates the action result.
 *
 * @param[in] action_request - iXML action request parameters
 * @param[out] action_result - iXML action result node
 * @param[out] p_error_code - UPnP error code
 * @param[out] p_error_text - error text
 */
void UMS_CDSS_FL_GetFeatureList(SYSTEMUTIL_XML_Node_t action_request,
                                SYSTEMUTIL_XML_Node_t action_result,
                                int32_t *p_error_code,
                                char **p_error_text);
/** @} */

/** @endcond */

#endif /* CDS_FEATURE_LIST_H_ */

