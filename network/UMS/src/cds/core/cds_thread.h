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

#ifndef CDS_THREAD_H_
#define CDS_THREAD_H_

#include <stddef.h>
#include <stdint.h>
#include "system_common.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_CDS_THREAD CDS server thread instance
 * @ingroup UMS_CDS_SERVER
 *
 * CDS server thread for the component.
 *
 * The CDS server thread deals with the following:
 * @li CDS Server Thread initialisation
 * @li CDS Server Thread termination
 * @li CDS Server IPC communication
 */

/** @addtogroup UMS_CDS_THREAD
 * @{
 */
#define UMS_CDS_ITC_EV_START                     0x80u
#define UMS_CDS_ITC_EV_UPDATE_ALARM              (UMS_CDS_ITC_EV_START + 0u)
#define UMS_CDS_ITC_EV_UPDATE_EVENT              (UMS_CDS_ITC_EV_START + 1u)
#define UMS_CDS_ITC_EV_REG_CONTAINER             (UMS_CDS_ITC_EV_START + 2u)
#define UMS_CDS_ITC_EV_UNREG_CONTAINER           (UMS_CDS_ITC_EV_START + 3u)
#define UMS_CDS_ITC_EV_SRS_BROWSEMD              (UMS_CDS_ITC_EV_START + 4u)

#define UMS_CDS_ITC_EV_CB_BROWSE                 (UMS_CDS_ITC_EV_START + 10u)
#define UMS_CDS_ITC_EV_CB_SEARCH                 (UMS_CDS_ITC_EV_START + 11u)
#define UMS_CDS_ITC_EV_CB_GET_SYS_UP_ID          (UMS_CDS_ITC_EV_START + 12u)
#define UMS_CDS_ITC_EV_CB_DESTROY_OBJECT         (UMS_CDS_ITC_EV_START + 13u)
#define UMS_CDS_ITC_EV_CB_UPDATE_OBJECT          (UMS_CDS_ITC_EV_START + 14u)
#define UMS_CDS_ITC_EV_CB_VENDOR_ACTION          (UMS_CDS_ITC_EV_START + 15u)
#define UMS_CDS_ITC_EV_CB_DELETE_RES             (UMS_CDS_ITC_EV_START + 16u)

#define UMS_CDS_ITC_EV_GET_OFFER_DETAILS_RESP    (UMS_CDS_ITC_EV_START + 17u)

#define UMS_CDS_ITC_TFM_EV_START                 (0x100u)
#define UMS_CDS_ITC_EV_CB_TRANSFORM              (UMS_CDS_ITC_TFM_EV_START + 0u)
#define UMS_CDS_ITC_EV_START_TFM_TASK_RESP       (UMS_CDS_ITC_TFM_EV_START + 1u)
#define UMS_CDS_ITC_EV_CUR_TFM_STATUS_LIST_RESP  (UMS_CDS_ITC_TFM_EV_START + 2u)
#define UMS_CDS_ITC_EV_GET_ALL_AVAIL_TFMS_RESP   (UMS_CDS_ITC_TFM_EV_START + 3u)
#define UMS_CDS_ITC_EV_GET_ALLOWED_TFMS_RESP     (UMS_CDS_ITC_TFM_EV_START + 4u)
#define UMS_CDS_ITC_EV_CANCEL_TFM_TASK_RESP      (UMS_CDS_ITC_TFM_EV_START + 10u)
#define UMS_CDS_ITC_EV_GET_TFM_TASK_RESULT_RESP  (UMS_CDS_ITC_TFM_EV_START + 11u)
#define UMS_CDS_ITC_EV_TFM_STATUS_UPDATE_ALARM   (UMS_CDS_ITC_TFM_EV_START + 12u)
#define UMS_CDS_ITC_EV_TFM_STATUS_UPDATE_EVENT   (UMS_CDS_ITC_TFM_EV_START + 13u)
#define UMS_CDS_ITC_EV_GET_TFM_TASK_POS_RESP     (UMS_CDS_ITC_TFM_EV_START + 14u)
#define UMS_CDS_ITC_EV_SET_TFM_TASK_POS_RESP     (UMS_CDS_ITC_TFM_EV_START + 15u)


/** Create the CDS server thread to handle calls
 *
 * @retval #UMS_STATUS_OK - thread created
 *
 * @retval #UMS_STATUS_FAILED - thread not created
 */
SYSTEM_STATUS UMS_CDSS_THR_Init(void);

/** Destroy the CDS server thread
 *
 */
void UMS_CDSS_THR_Term(void);

/** Post an event to the CDS server thread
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
SYSTEM_STATUS UMS_CDSS_THR_Post(uint32_t event,
                                const void *payload,
                                size_t payloadsize);

/** @} */

/** @endcond */

#endif /* CDS_THREAD_H_ */

