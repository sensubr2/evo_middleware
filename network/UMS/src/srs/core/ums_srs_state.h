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

#ifndef UMS_SRS_STATE_H_
#define UMS_SRS_STATE_H_

#include <stdint.h>

#include "ums_cat.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_SRS_STATE SRS State
 * @ingroup UMS_SRS_SERVER
 *
 * This module keeps track of the SRS state. In particular it maintains the
 * value of the StateUpdateID, and LastChange state variables, and provides
 * interfaces for registering changes to signups and bookings.
 */

/** @addtogroup UMS_SRS_STATE
 * @{
 */

/** Initialises resources used by the SRS state module.
 *
 * @retval #UMS_STATUS_OK Successfully initialised.
 * @retval #UMS_STATUS_FAILED Failed to initialise.
 */
SYSTEM_STATUS UMS_SRSS_ST_Init(void);

/** Releases resources used by the SRS state module.
 *
 * @retval #UMS_STATUS_OK Successfully terminated.
 * @retval #UMS_STATUS_FAILED Failed to Terminate.
 */
SYSTEM_STATUS UMS_SRSS_ST_Term(void);

/** Starts the SRS state module.
 *
 * @pre #UMS_SRSS_ST_Init must have been called first.
 *
 * @retval #UMS_STATUS_OK Successfully started.
 * @retval #UMS_STATUS_FAILED Failed to start.
 */
SYSTEM_STATUS UMS_SRSS_ST_Start(void);

/** Stops the SRS state module.
 *
 * @retval #UMS_STATUS_OK Successfully stopped.
 * @retval #UMS_STATUS_FAILED Failed to stop.
 */
SYSTEM_STATUS UMS_SRSS_ST_Stop(void);

/** This function updates the StateUpdateID synchronously, and returns
 *  the updated value.
 *
 *  @param[out] update_id - update ID for this change.
 */
void UMS_SRSS_ST_IncrementUpdateID(uint32_t *update_id);

/** Retrieves the current value of the state variable StateUpdateID.
 *
 * @return Current value of the state variable StateUpdateID.
 */
uint32_t UMS_SRSS_ST_GetUpdateID(void);

/** Handle an update to the Catalogue.
 *
 * This is only called by the SRS thread.
 *
 * @param[in] payload - private payload.
 */
void UMS_SRSS_CatalogueUpdateHandler(const void *payload);

/** LastChange timeout handler.
 *
 * This sends the LastChange document after the LastChange timer has
 * expired. It will be called from within the SRS thread.
 *
 * @param[in] payload - Private payload
 */
void UMS_SRSS_SendLastChangeDoc(const void *payload);

/** @} */

/** @endcond */

#endif /* UMS_SRS_STATE_H_ */
