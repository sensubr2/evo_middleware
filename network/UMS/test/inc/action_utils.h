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
 * File :        action_utils.h
 * Description : Utilities for generating CDS action requests.
 */

#ifndef ACTION_UTILS_H_INCLUDED
#define ACTION_UTILS_H_INCLUDED

#include <stdint.h>
#include <stdbool.h>

#include "ixml.h"

/* Use with starting_index and requested_count */
#define MINUS_ONE (0xFFFFFFFF)


/** Constructs a CDS Browse action request.
 *
 * @param[in] browsedc - true for BrowseDC else false for BrowseMD
 * @param[in] object_id - CDS item ID.
 * @param[in] filter - Browse filter. '*' to get all properties.
 * @param[in] sort_crit - Browse sort criteria.
 * @param[in] starting_index - initial item to get.
 * @param[in] requested_count - count of items to get.
 *
 * To test for negative \p starting_index and \p requested_count pass in #MINUS_ONE.
 *
 * @return request doc. or NULL for failure.
 */

IXML_Document *TH_ConstructBrowse(bool browsedc,
                                  const char *object_id,
                                  const char *filter,
                                  const char *sort_crit,
                                  uint32_t starting_index,
                                  uint32_t requested_count);

/** Constructs a CDS Search action request.
 *
 * @param[in] cont_id - Container Id
 * @param[in] search_criteria - Search Criteria string
 * @param[in] filter - Search filter. '*' to get all properties.
 * @param[in] sort_crit - Search sort criteria.
 * @param[in] starting_index - initial item to get.
 * @param[in] requested_count - count of items to get.
 *
 * To test for negative \p starting_index and \p requested_count pass in #MINUS_ONE.
 *
 * @return request doc. or NULL for failure.
 */

IXML_Document *TH_ConstructSearch(const char *cont_id,
                                  const char *search_criteria,
                                  const char *filter,
                                  const char *sort_crit,
                                  uint32_t starting_index,
                                  uint32_t requested_count);

/** Constructs a CDS (X_NDS_]DestroyObject action request.
 *
 * @param[in] x_nds - true if this is a X_NDS_DestroyObject action.
 *                    false if this is a DestroyObject action.
 * @param[in] object_id - CDS id of object to destroy.
 * @param[in] secure_key - value of SecureKey argument to add for when \p x_nds is true.
 *                         Set to NULL to not add SecureKey argument.
 *
 * @return request doc. or NULL for failure.
 */
IXML_Document *TH_ConstructDestroyObject(bool x_nds,
                                         const char *object_id,
                                         const char *secure_key);

/** Constructs a CDS action request for the action specified.
 *  Can be used for GetFeatureList, GetSearchCapabilities, GetSortCapabilities
 *
 * @param[in] action_name - Name of the action for which the request is to be constructed
 * @param[in] cds_version - CDS version to be used in the CDS Namespace used in request
 *
 * @return request doc. or NULL for failure.
 */
IXML_Document *TH_ConstructGenericReq(const char *action_name,
                                      uint32_t cds_version);

/** Constructs a CDS UpdateObject action request.
 *
 * @param[in] x_nds - true if this is a X_NDS_UpdateObject action.
 *                    false if this is a UpdateObject action.
 * @param[in] object_id - CDS id of object to update.
 * @param[in] curr_value - current value CSV list.
 * @param[in] new_value - new value CSV list.
 * @param[in] secure_key - value of SecureKey argument to add.
 *                         Set to NULL to not add SecureKey argument.
 *
 * @return request doc. or NULL for failure.
 */
IXML_Document *TH_ConstructUpdateObject(bool x_nds,
                                        const char *object_id,
                                        const char *curr_value,
                                        const char *new_value,
                                        const char *secure_key);

/** Constructs a CDS DeleteResource action request.
 *
 * @param[in] res_uri - URI of the resource
 *
 * @return request doc. or NULL for failure.
 */
IXML_Document *TH_ConstructDeleteResource(const char *res_uri);


/** Constructs a SRS X_NDS_UpdateSchedule action request.
 *
 * @param[in] schedule_id - SRS record Schedule ID of the schedule to be updated
 * @param[in] curr_value - current value CSV list.
 * @param[in] new_value - new value CSV list.
 *
 * @return request doc. or NULL for failure.
 */

IXML_Document *TH_ConstructUpdateSchedule(const char *schedule_id,
                                          const char *curr_value,
                                          const char *new_value);


#endif /* ACTION_UTILS_H_INCLUDED */

