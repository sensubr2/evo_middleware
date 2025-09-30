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

#ifndef UMS_UPDATE_DATA_H
#define UMS_UPDATE_DATA_H


/** @cond PRIVATE_API */

/** @defgroup UMS_UPDATE_DATA CDS server Update Data document
 * @ingroup UMS_CDS_SERVER
 *
 * This module handles notifications of any changes (insert, delete, update) to
 * objects within a container. It registers the proprietary action X_NDS_GetUpdateData
 * and the proprietary state variable X_NDS_UpdateDataAvailable.
 *
 * These changes result in an update to the X_NDS_UpdateDataAvailable
 * state variable.
 * The module also formats the response to the X_NDS_GetUpdateData action.
 *
 */

/** @addtogroup UMS_UPDATE_DATA
 * @{
 */

/** Initialise the CDS Server Update Data module.
 *
 * @retval #UMS_STATUS_OK - Update Data initialisation ok.
 * @retval #UMS_STATUS_FAILED - Update Data initialisation failed.
 */
SYSTEM_STATUS UMS_UD_Init(void);

/** Terminate the  CDS Server Update Data module.
 *
 */
void UMS_UD_Term(void);

/** @} */

/** @endcond */

#endif /* UMS_UPDATE_DATA_H */

