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

#ifndef UMS_SRS_PRIV_H_
#define UMS_SRS_PRIV_H_

#include <stdint.h>
#include <stddef.h>

#include "systemutil_xml.h"
#include "ums_common.h"
#include "ustring.h"
#include "ums_bm.h"
#include "ums_cat.h"


/** @cond PRIVATE_API */

/** @defgroup UMS_SRS_PRIV Internal SRS Interface
 *
 * @ingroup UMS_SRS_SERVER
 *
 * Module containing common SRS internal functions.
 */

/** @addtogroup UMS_SRS_PRIV
 * @{
 */

/** Implemented version of SRS */
#define SRS_IMPL_VER 2u

/** Implemented SRS classes */
#define SRS_CDSEPG_CLASS_STR         U("OBJECT.RECORDSCHEDULE.DIRECT.CDSEPG")
#define SRS_CDSNONEPG_CLASS_STR      U("OBJECT.RECORDSCHEDULE.DIRECT.CDSNONEPG")
#define SRS_CONTENTID_CLASS_STR      U("OBJECT.RECORDSCHEDULE.QUERY.CONTENTID")
#define SRS_PROGRAMCODE_CLASS_STR    U("OBJECT.RECORDSCHEDULE.DIRECT.PROGRAMCODE")

/** Validates the main action request node.
 *
 * The full namespace of the action is returned so that the caller can
 * construct the initial response with a matching namespace (and
 * version).
 *
 * The version of the request is returned so that the caller can
 * decide whether any special handling is required for the specified
 * action version.
 *
 * @param[in] action_request - The XML node containing the request.
 *
 * @param[in] action - Name of the expected action.
 *
 * @param[in] action_bufsize - The buffer size of \p action. Used in
 * the strcmp.
 *
 * @param[out] namespace - namespace of the action.
 *
 * @param[out] version - version of the action.
 *
 * @return A UPnP error code.
 */
int32_t UMS_SRSS_ValidateActionNode(SYSTEMUTIL_XML_Node_t action_request,
                                    const char *action,
                                    size_t action_bufsize,
                                    const UMS_String *namespace,
                                    uint32_t *version);

/** Gets the expected value of the scheduledProgramCode type attribute.
 *
 * @return scheduledProgramCode type attribute value.
 */
const UMS_String UMS_SRSS_GetProgCodeType(void);

/** Gets the expected value of the matchingID type attribute.
 *
 * @return matchingID type attribute value.
 */
const UMS_String UMS_SRSS_GetSeriesIDType(void);

/** Gets the expected value of the desiredRecordQuality type attribute.
 *
 * @return desiredRecordQuality type attribute value.
 */
const UMS_String UMS_SRSS_GetDesiredRecQualityType(void);

/** Get the NDS proprietary namespace URI.
 *
 * @return namespace URI.
 */
const UMS_String UMS_SRSS_GetProprietaryNSURI(void);

/** Get the SRS service namespace URI root (does not include version number.
 * e.g. "urn:schemas-upnp-org:service:ScheduledRecording:"
 *
 * @return namespace URI root.
 */
const UMS_String UMS_SRSS_GetSrsUriRoot(void);

/** Gets the prefix associated with the CDS services container.
 *
 *  @param[out] prefix - prefix associated with the CDS services container.
 *  @param[out] prefix_len - length of prefix. Set to NULL if not required.
 */
void UMS_SRSS_GetServicesCDSPrefix(const UMS_String *prefix, size_t *prefix_len);

/** Gets the prefix associated with the CDS EPG container.
 *
 *  @param[out] prefix - prefix associated with the CDS services container.
 *  @param[out] prefix_len - length of prefix. Set to NULL if not required.
 */
void UMS_SRSS_GetEpgCDSPrefix(const UMS_String *prefix, size_t *prefix_len);

/** Gets the prefix associated with the CDS bookings container.
 *
 *  @param[out] prefix - prefix associated with the CDS services container.
 *  @param[out] prefix_len - length of prefix. Set to NULL if not required.
 */
void UMS_SRSS_GetBookingsCDSPrefix(const UMS_String *prefix, size_t *prefix_len);

/** Gets the prefix associated with the CDS review buffer container.
 *
 *  @param[out] prefix - prefix associated with the CDS review buffer container.
 *  @param[out] prefix_len - length of prefix. Set to NULL if not required.
 */
void UMS_SRSS_GetReviewBuffCDSPrefix(const UMS_String *prefix, size_t *prefix_len);

/** Gets the Booking Manager callbacks.
 *
 *  @return Booking Manager callbacks.
 */
const struct UMS_BM_Callbacks *UMS_SRSS_GetBMCallbacks(void);

/** Gets the Catalogue callbacks.
 *
 *  @return Catalogue callbacks.
 */
const struct UMS_CAT_Callbacks *UMS_SRSS_GetCATCallbacks(void);

/** Parses RecordScheduleID to get the booking id and type.
 *
 * @param[in] request - RecordSchedule request.
 *
 * @param[out] sch_id - booking id and type.
 *
 * @return SSM UPNP error code
 */
int32_t UMS_SRSS_GetRecordScheduleId(SYSTEMUTIL_XML_Node_t request,
                                     struct rec_sch_id *sch_id);

/** Parses UMS_SRSS_XNDSGetRecordTaskIDs to get the list of booking ids.
 *
 * @param[in] request - RecordSchedule request.
 *
 * @param[out] UMS_BM_RemoveSchedParams - num of bookings, list of booking ids(bookings_list).
 *
 * @return SSM UPNP error code
 */
int32_t UMS_SRSS_XNDSGetRecordTaskIds(SYSTEMUTIL_XML_Node_t request,
                                      struct UMS_BM_RemoveSchedParams *remove_params);

/** @} */

/** @endcond */

#endif /* UMS_SRS_PRIV_H_ */

