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

#ifndef CDS_H_
#define CDS_H_

#include "system_common.h"

#include "cds_dispatcher.h"


/** @cond PRIVATE_API */

/** @defgroup UMS_CDS_SERVER CDS server core
 * @ingroup UMS_INTERNAL
 *
 * Implements CDS server functionality.
 *
 * The CDS server core deals with the following:
 * @li CDS Server initialisation and shutdown
 * @li CDS Server initial activation
 * @li CDS Server entering and leaving the PVR run level
 */

/** @addtogroup UMS_CDS_SERVER
 * @{
 */

/* Forward declarations of DXML and bit array structures.
 */
struct dxml_doc;
struct bit_array;

/** Initialise the CDS server
 *
 * @param[in] service_desc_filename - event data.
 * @param[in] cont_cbs - generic container callbacks.
 * @param[in] item_cbs - generic item callbacks.
 *
 * @retval #UMS_STATUS_OK - CDS server initialised ok
 *
 * @retval #UMS_STATUS_FAILED - CDS server initialisation failed
 */
SYSTEM_STATUS UMS_CDSS_Init(const char *service_desc_filename,
                            const struct cdss_cont_cbs *cont_cbs,
                            const struct cdss_item_cbs *item_cbs);

/** Start the CDS server
 *
 * @retval #UMS_STATUS_OK - CDS server entered PVR run level ok
 *
 * @retval #UMS_STATUS_FAILED - CDS server failed to enter PVR run level
 */
SYSTEM_STATUS UMS_CDSS_Start(void);

/** Stop the CDS server
 *
 * @retval #UMS_STATUS_OK - CDS server left PVR run level ok
 *
 * @retval #UMS_STATUS_FAILED - CDS server failed to leave PVR run level
 */
SYSTEM_STATUS UMS_CDSS_Stop(void);

/** Terminate the CDS server
 *
 * @retval #UMS_STATUS_OK - return this value regardless
 */
SYSTEM_STATUS UMS_CDSS_Term(void);

/** Handler for UMS_CDS_ITC_EV_CB_BROWSE event. Calls CDS actions Browse
 * function.
 *
 * @param[in] payload - event data.
 *
 */
void UMS_CDSS_handleBrowseEv(const void *payload);

/** Handler for UMS_CDS_ITC_EV_CB_SEARCH event. Calls CDS actions Search
 * function
 *
 * @param[in] payload - event data.
 *
 */
void UMS_CDSS_handleSearchEv(const void *payload);

/** Handler for UMS_CDS_ITC_EV_CB_DESTROY_OBJECT event. Calls CDS actions
 * [X_NDS_]DestroyObject handling function
 *
 * @param[in] payload - event data.
 *
 */
void UMS_CDSS_handleDestroyObjEv(const void *payload);

/** Handler for UMS_CDS_ITC_EV_CB_UPDATE_OBJECT event. Calls CDS actions
 * [X_NDS_]UpdateObject handling function
 *
 * @param[in] payload - event data.
 *
 */
void UMS_CDSS_handleUpdateObjEv(const void *payload);

/** Handler for UMS_CDS_ITC_EV_CB_GET_SYS_UP_ID event. Calls CDS actions
 * GetSystemUpdateID function.
 *
 * @param[in] payload - event data.
 *
 */
void UMS_CDSS_handleGetSystemUIDEv(const void *payload);

/** Handler for UMS_CDS_ITC_EV_CB_VENDOR_ACTION event.
 *
 * @param[in] payload - event data.
 *
 */
void UMS_CDSS_handleVendorAction(const void *payload);

/** Handler for UMS_CDS_ITC_EV_CB_DELETE_RES event.
 *
 * @param[in] payload - event data.
 *
 */
void UMS_CDSS_handleDeleteResEv(const void *payload);

/** Handler for UMS_CDS_ITC_EV_GET_OFFER_DETAILS_RESP event.
 *
 * @param[in] payload - event data.
 *
 */
void UMS_CDSS_handleGetOfferDetailsResp(const void *payload);

/** Handler for UMS_CDS_ITC_EV_CB_TRANSFORM event.
 *
 * @param[in] payload - event data.
 *
 */
void UMS_CDSS_handleTransformEv(const void *payload);

/** Handler for UMS_CDS_ITC_EV_START_TFM_TASK_RESP event.
 *
 * @param[in] payload - event data.
 *
 */
void UMS_CDSS_handleStartTfmTaskResp(const void *payload);

/** Handler for UMS_CDS_ITC_EV_CUR_TFM_STATUS_LIST_RESP event.
 *
 * @param[in] payload - event data.
 *
 */
void UMS_CDSS_handleCurTfmStatusListResp(const void *payload);

/** Handler for UMS_CDS_ITC_EV_GET_ALL_AVAIL_TFMS_RESP event.
 *
 * @param[in] payload - event data.
 *
 */
void UMS_CDSS_handleGetAllAvailTfmsResp(const void *payload);

/** Handler for UMS_CDS_ITC_EV_GET_ALLOWED_TFMS_RESP event.
 *
 * @param[in] payload - event data.
 *
 */
void UMS_CDSS_handleGetAllowedTfmsResp(const void *payload);

/** Handler for UMS_CDS_ITC_EV_CANCEL_TFM_TASK_RESP event.
 *
 * @param[in] payload - event data.
 *
 */
void UMS_CDSS_handleCancelTransformTaskResp(const void *payload);

/** Handler for UMS_CDS_ITC_EV_GET_TFM_TASK_RESULT_RESP event.
 *
 * @param[in] payload - event data.
 *
 */
void UMS_CDSS_handleGetTfmTaskResultResp(const void *payload);

/** Handler for UMS_CDS_ITC_EV_GET_TFM_TASK_POS_RESP event.
 *
 * @param[in] payload - event data.
 *
 */
void UMS_CDSS_handleGetTfmTaskPositionResp(const void *payload);

/** Handler for UMS_CDS_ITC_EV_SET_TFM_TASK_POS_RESP event.
 *
 * @param[in] payload - event data.
 *
 */
void UMS_CDSS_handleSetTfmTaskPositionResp(const void *payload);


/** @brief Calls custom handler based on CDS Id.
 *  @param [in] cds_id - CDS Id to process.
 *  @param [in] payload - private data to pass into handler
 *  @retval #UMS_STATUS_OK
 *  @retval #UMS_STATUS_FAILED
 *
 *
 *  This function looks up the item associated with the CDS Id and then
 *  calls the handler that was registered with the the item passing in \p payload.
 *  This function therefore allows the client to perform an action based on the
 *  CDS Id.
 */
SYSTEM_STATUS UMS_CDSS_DispatchToCdsIdHandler(const UMS_String cds_id,
                                              void *payload);

/** Validates and returns CDS version in action request.
 *
 * @param[in] request - action request xml
 * @param[out] version - cds version.
 *
 * @return true if valid, false if invalid.
 */
bool UMS_CDSS_ValidCDSVersion(SYSTEMUTIL_XML_Node_t request, uint8_t *version);

/** Returns CDS server namespace URI for given version.
 *
 * @param[in] version - cds version.
 *
 * @return CDS namespace URI UMS_String.
 */
const UMS_String UMS_CDSS_GetCDSNSURI(uint8_t version);

/** @} */

/** @endcond */

#endif /* CDS_SERVER_H_ */

