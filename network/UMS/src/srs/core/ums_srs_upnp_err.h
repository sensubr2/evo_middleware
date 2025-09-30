/*
 * Copyright (c) NDS Limited 2012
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

#ifndef UMS_SRS_UPNP_ERR_H_
#define UMS_SRS_UPNP_ERR_H_


/** @cond PRIVATE_API */

/** @defgroup UMS_SRS_ERRORS SRS specific UPNP errors.
 * @ingroup  UMS_TYPES
 *
 * These SRS specific errors may be returned in response to a SRS
 * action.
 *
 *  @{
 */

/** The argument value is invalid */
#define SRS_E_ARG_VALUE_INVALID 600

/** The recordSchedule in the Elements argument has invalid syntax.
 *
 * This includes malformed XML in the Elements input argument or a
 * general schema violation. */
#define SRS_E_INVALID_SYNTAX 701

/** One or more properties in the input recordSchedule (in the
 * Elements argument) have an invalid value. */
#define SRS_E_INVALID_VALUE 703

/** The specified recordSchedule does not exist. */
#define SRS_E_INVALID_RS 704

/** One or more recordTask instances are actively recording. */
#define SRS_E_ACTIVE_RT 705

/** The action failed because the request included a request to update a read
 *  only tag.
 */
#define SRS_E_READ_ONLY_TAG      707

/** Omitting a REQUIRED property is not allowed. */
#define SRS_E_REQ_PROPERTY 708

/** The sort criteria specified are not supported or are invalid. */
#define SRS_E_INVALID_SORT 709

/** The specified recordTask does not exist. */
#define SRS_E_INVALID_RT 713

/** Cannot process the request in a reasonable amount of time. */
#define SRS_E_CANNOT_PROCESS 720

/** A recordTask in the DONE phase cannot be enabled or disabled. */
#define SRS_E_RT_DONE 741


/** The action failed because the specified tag value is invalid. */
#define SRS_E_INVALID_NEW_TAG     810

/** The action failed because a specified tag/value pair does not
 * match the current state of the SRS .
 */
#define SRS_E_INVALID_CURR_TAG    811

/** The action failed because a specified XML tag is not supported or
 * because a specified DIDL-Lite XML Document or Fragment is invalid.
 */
#define SRS_E_BAD_METADATA        812

/** The action failed because two separate references to the number of
 * tag/value pairs (including empty placeholders) do not match.
 */
#define SRS_E_PARAM_MISMATCH      813


/** The action failed because the request included an implicit request
 * to delete a required tag.
 */
#define SRS_E_REQUIRED_TAG        814


/** @} */

/** @endcond */

#endif /* UMS_SRS_UPNP_ERR_H_ */
