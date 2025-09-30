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

#ifndef CDS_DISPATCHER_INT_H_
#define CDS_DISPATCHER_INT_H_

#include <stdint.h>

#include "system_common.h"
#include "systemutil_xml.h"

#include "ums_common.h"
#include "ums_dxml.h"
#include "cds_dispatcher.h"
#include "cds_int_types.h"


/** @cond PRIVATE_API */

/** @addtogroup UMS_CDSS_DISPATCHER
 * @{
 */

/* Forward declaration */
struct cds_object;

/** Function to init Dispatcher module.
 *
 * @param[in] cont_cbs - generic container callbacks.
 * @param[in] item_cbs - generic item callbacks.
 *
 * @retval UMS_STATUS_OK - Dispatcher initialised.
 * @retval UMS_STATUS_INVALID_PARAMETER - \p cont_cbs or one of the callbacks is NULL.
 * @retval UMS_STATUS_FAILED - Dispatcher not initialised.
 */
SYSTEM_STATUS UMS_CDSS_DISP_Init(const struct cdss_cont_cbs *cont_cbs,
                                 const struct cdss_item_cbs *item_cbs);

/** Function to term Dispatcher module.
 *
 * @retval UMS_STATUS_OK - Dispatcher terminated.
 * @retval UMS_STATUS_FAILED - Dispatcher not terminated.
 */
SYSTEM_STATUS UMS_CDSS_DISP_Term(void);

/** Function to activate Dispatcher module.
 *
 * @retval UMS_STATUS_OK - Handlers registered.
 * @retval UMS_STATUS_FAILED - Handlers not registered.
 */
SYSTEM_STATUS UMS_CDSS_DISP_Start(void);

/** Function to stop Dispatcher module, to be called on exiting PVR runlevel.
 *
 * @retval UMS_STATUS_OK - Dispatcher stopped.
 * @retval UMS_STATUS_FAILED - Dispatcher stop failure.
 */
SYSTEM_STATUS UMS_CDSS_DISP_Stop(void);

/** Function for dispatching a browse request to the relevant, registered module.
 *
 * @param[in] br_type - Browse type
 * @param[in] cds_obj - CDS object info
 * @param[in] req - CDS Browse request info
 * @param[in] xdoc - DXML doc to append to.
 * @param[out] number_returned - Number of objects returned.
 * @param[out] total_matches - Number of objects in container.
 *
 * @return UPNP error code
 */
int32_t UMS_CDSS_DISP_DispatchBrowseReq(enum browse_type br_type,
                                        const struct cds_object *cds_obj,
                                        const struct cdss_req *req,
                                        struct dxml_doc *xdoc,
                                        uint32_t *number_returned,
                                        uint32_t *total_matches);

/** Function for dispatching a search request to the relevant, registered module.
 *
 * @param[in] search_criteria - search criteria string
 * @param[in] cds_obj - CDS object info
 * @param[in] req - CDS Browse request info
 * @param[in] xdoc - DXML doc to append to.
 * @param[out] number_returned - Number of objects returned.
 * @param[out] total_matches - Number of objects in container.
 *
 * @return UPNP error code
 */
int32_t UMS_CDSS_DISP_DispatchSearchReq(const UMS_String search_criteria,
                                        const struct cds_object *cds_obj,
                                        const struct cdss_req *req,
                                        struct dxml_doc *xdoc,
                                        uint32_t *number_returned,
                                        uint32_t *total_matches);

/** Function for dispatching an object update request to the relevant,
 * registered module.
 *
 * @param[in] cds_obj - CDS object info
 * @param[in] upd_list_len - number of entries used in upd_list
 * @param[in] upd_list - list of updated properties
 * @param[in] secure_key_buffer - buffer containing binary secure key. Must be
 *            freed using UMS_SV_free() after use.
 * @param[in] secure_key_buffer_len - size of buffer containing binary secure key.
 *
 * @return UPNP error code
 */
int32_t UMS_CDSS_DISP_DispatchUpdObjReq(
                                    const struct cds_object *cds_obj,
                                    uint32_t upd_list_len,
                                    const struct cdss_obj_update upd_list[],
                                    const uint8_t *secure_key_buffer,
                                    uint32_t secure_key_buffer_len);

/** Function for dispatching an object destruction request to the relevant,
 * registered module.
 * @note This is an asynchronous function.
 *
 * @param[in] cds_obj - CDS object info
 * @param[in] secure_key_buffer - buffer containing binary secure key. Must be
 *            freed using UMS_SV_free() after use.
 * @param[in] secure_key_buffer_len - size of buffer containing binary secure key.
 * @param[in] req_hdl - request handle
 *
 */
void UMS_CDSS_DISP_DispatchDesObjReq(const struct cds_object *cds_obj,
                                     const uint8_t *secure_key_buffer,
                                     uint32_t secure_key_buffer_len,
                                     void *req_hdl);

/** Function for dispatching vendor action request.
 *
 * @param[in] action_name - name of the action
 * @param[in] action_request - original iXML request node.
 * @param[in] action_response - outgoing iXML result node.
 * @param[in] req_hdl - request handle
 * @return UPNP error code
 */
int32_t UMS_CDSS_DISP_DispVendorActReq(const char *action_name,
                                       SYSTEMUTIL_XML_Node_t action_request,
                                       SYSTEMUTIL_XML_Node_t action_response,
                                       void *req_hdl);

/** Function for dispatching the delete resource action request
 *
 * @param[in] res_uri - Resource URI for the URI to be deleted
 * @param[in] req_hdl - request handle
 * @return UPNP error code
 */
int32_t UMS_CDSS_DISP_DispatchDelResReq(const UMS_String res_uri,
                                        void *req_hdl);

/** Finds a registered object from prefix and identifier.
 *
 * @param[in] obj_id_str - full Object ID string
 * @param[out] cds_obj - CDS object found.
 *
 * @note UMS_CDSS_DISP_freeRegisteredObject() should be called when the caller
 *       has finished using \p cds_obj.
 * @return upnp error code
 */
int32_t UMS_CDSS_DISP_findRegisteredObject(const UMS_String obj_id_str,
                                           struct cds_object *cds_obj);

/**
 * Frees any dynamically allocated memory in \p cds_obj, allocated by
 * UMS_CDSS_DISP_findRegisteredObject().
 *
 * @param[in] cds_obj - Parsed CDS object id.
 */
void UMS_CDSS_DISP_freeRegisteredObject(struct cds_object *cds_obj);

/** Handler for GetSystemUpdateID CDS action request (asynchronous).
 *
 * @param[in] action_request - action request xml
 * @param[out] action_response - action response xml
 * @param[in] cookie - SSM cookie
 */
void UMS_CDSS_DISP_HandleGetSystemUpdateID(SYSTEMUTIL_XML_Node_t action_request,
                                           SYSTEMUTIL_XML_Node_t action_response,
                                           void *cookie);

/** Handler for GetSearchCapabilities CDS action request (synchronous).
 *
 * @param[in] action_request - action request xml
 * @param[out] action_result - action response xml
 * @param[out] p_error_code - action UPnP/CDS error code
 * @param[out] p_error_text - action error text
 */
void UMS_CDSS_DISP_GetSearchCaps(SYSTEMUTIL_XML_Node_t action_request,
                                 SYSTEMUTIL_XML_Node_t action_result,
                                 int32_t *p_error_code,
                                 char **p_error_text);

/** Handler for GetSortCapabilities CDS action request (synchronous).
 *
 * @param[in] action_request - action request xml
 * @param[out] action_result - action response xml
 * @param[out] p_error_code - action UPnP/CDS error code
 * @param[out] p_error_text - action error text
 */
void UMS_CDSS_DISP_GetSortCaps(SYSTEMUTIL_XML_Node_t action_request,
                               SYSTEMUTIL_XML_Node_t action_result,
                               int32_t *p_error_code,
                               char **p_error_text);

/** Checks that the Sort Criteria contains supported properties.
 *
 * @param sort_criteria - sort criteria structured array
 * @param num_sort_criteria - number of sort criteria specified
 * @return upnp error code
 */

int32_t UMS_CDSS_DISP_validateSortCriteria(
                            const struct cdss_sort_criterion *sort_criteria,
                            uint32_t num_sort_criteria);

/** Handles the UMS_CDS_S_ITC_EV_UPDATE_ALARM event.
 *
 * @param[in] payload - unused, set to NULL.
 */
void UMS_CDSS_DISP_handleUpdateAlarm(const void *payload);

/** Handles the UMS_CDS_S_ITC_EV_UPDATE_EVENT event.
 *
 * @param[in] payload - void * pointer to struct ums_ev_state_event payload
 */
void UMS_CDSS_DISP_handleUpdateEvent(const void *payload);

/** Handles the UMS_CDS_ITC_EV_REG_CONTAINER event.
 *
 * @param[in] payload - void * pointer to struct ums_ev_reg_cont payload.
 */
void UMS_CDSS_DISP_handleRegCont(const void *payload);

/** Handles the UMS_CDS_ITC_EV_UNREG_CONTAINER event.
 *
 * @param[in] payload - void * pointer to struct ums_ev_unreg_cont payload.
 */
void UMS_CDSS_DISP_handleUnregCont(const void *payload);

/** Handles the UMS_CDS_ITC_EV_SRS_BROWSEMD event.
 *
 * @param[in] payload - void * pointer to struct ums_ev_srs_browsemd payload.
 */
void UMS_CDSS_DISP_handleSrsBrowseMD(const void *payload);

/** @} */

/** @endcond */


#endif /* CDS_DISPATCHER_INT_H_ */
