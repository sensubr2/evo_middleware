/*
 * Copyright (c) NDS Limited 2013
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

#ifndef UMS_SRS_LCC_H_
#define UMS_SRS_LCC_H_

#include <stdint.h>

#include "system_common.h"
#include "systemutil_xml.h"

#include "ums_bm.h"


/** @cond PRIVATE_API */

/** @defgroup UMS_SRS_LCC SRS Last Conflict Change Helper
 * @ingroup UMS_SRS_SERVER
 *
 * This is a helper module that is used to construct a SRS Last Conflict Change
 * XML document.
 */

/** @addtogroup UMS_SRS_LCC
 * @{
 */

/** Initialises resources used by the SRS Last Conflict Change module.
 *
 * @retval #UMS_STATUS_OK Successfully initialised.
 * @retval #UMS_STATUS_FAILED Failed to initialise.
 */
SYSTEM_STATUS UMS_SRSS_LCC_Init(void);

/** Releases resources used by the SRS Last Conflict Change module.
 *
 * @retval #UMS_STATUS_OK Successfully terminated.
 * @retval #UMS_STATUS_FAILED Failed to terminate.
 */
SYSTEM_STATUS UMS_SRSS_LCC_Term(void);

/** Adds an \<ImminentTunerConflictXXX\> or \<BookingTimeTunerConflictXXX\>
 *  element to LastConflictChange document.
 *  @param[in] action - type of action to be added to document.
 *  @param[in] sess_id - conflict session id.
 *  @param[in] booking_id - booking job id.
 *  @retval #UMS_BM_STATUS_OK - successfully added element.
 *  @retval #UMS_BM_STATUS_FAILED - failed to add element.
 *  @retval #UMS_BM_STATUS_INVALID_PARAMETER - invalid parameter.
 */
SYSTEM_STATUS UMS_SRSS_LCC_TunerCnfChange(enum UMS_BM_LCC_TUNER_ACTION action,
                                          uint32_t sess_id,
                                          uint32_t booking_id);

/** Adds a \<ImminentDiskConflictAdded\> element to LastConflictChange
 * document.
 * @param[in] sess_id - Conflict session id.
 * @param[in] booking_id - Booking job id.
 * @param[in] warn_list - array of job ids from 'warnings' list.
 * @param[in] num_warn - number of elements in \p warn_list array.
 * @param[in] sugg_list - array of job ids from 'suggestions' list.
 * @param[in] num_sugg - number of elements in \p sugg_list array.
 * @retval #UMS_STATUS_OK - successfully added element.
 * @retval #UMS_STATUS_FAILED - failed to add element.
 */
SYSTEM_STATUS UMS_SRSS_LCC_ImmDiskCnfAdd(uint32_t sess_id,
                                         uint32_t booking_id,
                                         const uint32_t *warn_list,
                                         uint32_t num_warn,
                                         const uint32_t *sugg_list,
                                         uint32_t num_sugg);

/** Adds a \<ImminentDiskConflictRemoved\> element to LastConflictChange
 * document.
 * @param[in] sess_id - Conflict session id.
 * @param[in] booking_id - Booking job id.
 * @retval #UMS_STATUS_OK - successfully added element.
 * @retval #UMS_STATUS_FAILED - failed to add element.
 */
SYSTEM_STATUS UMS_SRSS_LCC_ImmDiskCnfRem(uint32_t sess_id,
                                         uint32_t booking_id);

/** Adds a \<ImminentDiskConflictUpdated\> element to LastConflictChange
 * document.
 * @param[in] sess_id - Conflict session id.
 * @param[in] booking_id - Booking job id.
 * @param[in] warn_list - array of job ids from 'warnings' list.
 * @param[in] num_warn - number of elements in \p warn_list array.
 * @param[in] sugg_list - array of job ids from 'suggestions' list.
 * @param[in] num_sugg - number of elements in \p sugg_list array.
 * @retval #UMS_STATUS_OK - successfully added element.
 * @retval #UMS_STATUS_FAILED - failed to add element.
 */
SYSTEM_STATUS UMS_SRSS_LCC_ImmDiskCnfUpdate(uint32_t sess_id,
                                            uint32_t booking_id,
                                            const uint32_t *warn_list,
                                            uint32_t num_warn,
                                            const uint32_t *sugg_list,
                                            uint32_t num_sugg);

/** @} */

/** @endcond */

#endif /* UMS_SRS_LCC_H_ */
