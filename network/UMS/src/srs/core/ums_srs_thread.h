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

#ifndef UMS_SRS_THREAD_H_
#define UMS_SRS_THREAD_H_

#include <stddef.h>
#include <stdint.h>
#include "system_common.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_SRS_THREAD SRS Thread instance
 * @ingroup UMS_SRS_SERVER
 *
 * SRS server thread for the component.
 *
 * The SRS server thread deals with the following:
 * @li SRS Server Thread initialisation
 * @li SRS Server Thread termination
 * @li SRS Server IPC communication
 */

/** @addtogroup UMS_SRS_THREAD
 * @{
 */
#define UMS_SRS_S_ITC_EV_START                  0x10u
#define UMS_SRS_S_ITC_EV_THR_ACTION             (UMS_SRS_S_ITC_EV_START + 0u)
#define UMS_SRS_S_ITC_EV_LAST_CHANGE            (UMS_SRS_S_ITC_EV_START + 1u)
#define UMS_SRS_S_ITC_EV_BOOKING_RESPONSE       (UMS_SRS_S_ITC_EV_START + 2u)
#define UMS_SRS_S_ITC_EV_STATUS_RESPONSE        (UMS_SRS_S_ITC_EV_START + 3u)
#define UMS_SRS_S_ITC_EV_CATALOGUE_UPDATED      (UMS_SRS_S_ITC_EV_START + 4u)
#define UMS_SRS_S_ITC_EV_ST_VAR_UPDATED         (UMS_SRS_S_ITC_EV_START + 5u)
#define UMS_SRS_S_ITC_EV_UPDATE_ALARM           (UMS_SRS_S_ITC_EV_START + 6u)
#define UMS_SRS_S_ITC_EV_GET_RT_CNF_RESP        (UMS_SRS_S_ITC_EV_START + 7u)
#define UMS_SRS_S_ITC_EV_GET_SESSION_HDL_RESP   (UMS_SRS_S_ITC_EV_START + 8u)
#define UMS_SRS_S_ITC_EV_HANDLE_CNF_RES_RESP    (UMS_SRS_S_ITC_EV_START + 9u)
#define UMS_SRS_S_ITC_EV_IGNORE_CONFLICT_RESP   (UMS_SRS_S_ITC_EV_START + 10u)

/** Create the SRS server thread to handle calls
 *
 * @retval #UMS_STATUS_OK - thread created
 *
 * @retval #UMS_STATUS_FAILED - thread not created
 */
SYSTEM_STATUS UMS_SRSS_THR_Init(void);

/** Destroy the SRS server thread
 *
 * @retval #UMS_STATUS_OK - thread destroyed cleanly
 *
 * @retval #UMS_STATUS_FAILED - thread not destroyed cleanly
 */
SYSTEM_STATUS UMS_SRSS_THR_Term(void);

/** Post an event to the SRS server thread
 *
 * @param[in] event
 *
 * @param[in] payload - data.
 *
 * @param[in] payloadsize - size of \p payload in bytes.
 *
 * @retval #UMS_STATUS_OK Event posted.
 *
 * @retval #UMS_STATUS_FAILED Event could not be posted.
 */
SYSTEM_STATUS UMS_SRSS_THR_Post(uint32_t event,
                                const void *payload,
                                size_t payloadsize);

/** @} */

/** @endcond */

#endif /* UMS_SRS_THREAD_H_ */

