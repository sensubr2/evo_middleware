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

#ifndef CDS_UPNP_ERR_H_
#define CDS_UPNP_ERR_H_

/** @cond PRIVATE_API */

/** @defgroup UMS_CDS_ERRORS CDS specific UPNP errors.
 * @ingroup  UMS_TYPES
 *
 * These CDS specific errors may be returned in response to a CDS
 * action.
 *
 *  @{
 */

/** The action failed because a specified object is invalid. */
#define UPNP_SOAP_E_CDS_NO_SUCH_OBJECT      701

/** The action failed because a specified tag/value pair does not
 * match the current state of the ContentDirectory service.
 */
#define UPNP_SOAP_E_CDS_INVALID_CURR_TAG    702

/** The action failed because the specified tag value is invalid. */
#define UPNP_SOAP_E_CDS_INVALID_NEW_TAG     703

/** The action failed because the request included an implicit request
 * to delete a required tag.
 */
#define UPNP_SOAP_E_CDS_REQUIRED_TAG        704

/** The action failed because the request included a request to update a read
 *  only tag.
 */
#define UPNP_SOAP_E_CDS_READ_ONLY_TAG      705

/** The action failed because two separate references to the number of
 * tag/value pairs (including empty placeholders) do not match.
 */
#define UPNP_SOAP_E_CDS_PARAM_MISMATCH      706

/** The action failed because a specified search criteria is not
 * supported or is invalid.
 */
#define UPNP_SOAP_E_CDS_SEARCH_CRIT_INVALID 708

/** The action failed because a specified sort criteria argument is
 * not supported or is invalid.
 */
#define UPNP_SOAP_E_CDS_SORT_CRIT_INVALID   709

/** The action failed because an argument specifying a container is
 * invalid or identifies an object that is not a container.
 */
#define UPNP_SOAP_E_CDS_INVALID_CONTAINER   710

/** The action failed because it would result in the modification of a
 * restricted object.
 */
#define UPNP_SOAP_E_CDS_OBJECT_RESTRICTED   711

/** The action failed because a specified XML tag is not supported or
 * because a specified DIDL-Lite XML Document or Fragment is invalid.
 */
#define UPNP_SOAP_E_CDS_BAD_METADATA        712

/** The action failed because it would result in the modification of
 * the restricted parent object of the target object.
 */
#define UPNP_SOAP_E_CDS_PARENT_RESTRICTED   713

/** The action failed because the ContentDirectory service was unable
 * to complete the necessary computations in the time allotted.
 */
#define UPNP_SOAP_E_CDS_CANNOT_PROCESS      720

/** The action failed because the ContentDirectory service was unable
 * to find the specified program ID for transcoding.
 */
#define UPNP_SOAP_E_CDS_NO_SUCH_RESOURCE     741


/** @} */

/** @endcond */

#endif /* CDS_UPNP_ERR_H_ */
