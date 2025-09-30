/*
 * Copyright (c) NDS Limited 2010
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
#ifndef UMS_IF_ID_H_
#define UMS_IF_ID_H_

/** @defgroup UMS_IF_ID UMS Interface Identifiers
 *
 * These macros are used to identify different interfaces exposed by
 * UMS within SYSTEM_STATUS returns.
 *
 * @{
 */

/* Main interfaces to UMS */
#define UMS_IF_ID        (0u) /**< Identity of main UMS interface */
#define UMS_CDS_IF_ID    (1u) /**< Identity of CDS interface */
#define UMS_SCP_IF_ID    (2u) /**< Identity of SCP interface */
#define UMS_SRS_IF_ID    (3u) /**< Identity of SRS interface */
#define UMS_CAT_IF_ID    (4u) /**< Identity of CAT interface */
#define UMS_BM_IF_ID     (5u) /**< Identity of BM interface */
#define UMS_FMT_IF_ID    (6u) /**< Identity of CDS Formatting interface */
#define UMS_TFM_IF_ID    (7u) /**< Identity of CDS Transforms interface */

/** @} */

#endif /* UMS_IF_ID_H_ */
