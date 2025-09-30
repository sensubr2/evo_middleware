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

#ifndef UMS_SRS_H_
#define UMS_SRS_H_

#include <stdint.h>

#include "system_common.h"
#include "systemutil_xml.h"

#include "ums_common.h"
#include "ums_srs_callbacks.h"

/** @defgroup UMS_SRS SRS Interface
 *
 * This is the main SRS interface that is used to:
 *
 * - Initialise the SRS interface.
 * - Start/stop the SRS service.
 * - Configure the containers supported by the CDS service so that they can be
 *   referenced by SRS.
 * - Set SRS UPnP error codes.
 *
 * UMS can be built to include or exclude SRS. To include SRS in the build define
 * the UMS_PRJ_USE_SRS profiling option.
 *
 * SRS has the following related interfaces:
 *
 * - @ref UMS_BM
 * - @ref UMS_CAT
 *
 * @section InitTerm Initialisation and Termination
 *
 * Before calls are made to any of the SRS methods, the interface must be initialised.
 * This must be after the UMS component has been initialised via UMS_Init().
 *
 * @code

 SYSTEM_STATUS status;

 ...

 status = UMS_SRS_Init();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }
 ...
 @endcode
 *
 * If a CDS service is being used then the containers being used should be
 * configured via UMS_SRS_ConfigureCDS().
 *
 * Next the Booking Manager and Catalogue interfaces should be initialised and
 * relevant callbcaks registered.
 *
 * @code

 SYSTEM_STATUS status;

 ...

 status = UMS_BM_Init();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }

 status = UMS_BM_RegisterCallbacks(&bm_cbs);
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }

 status = UMS_CAT_Init();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }

 status = UMS_CAT_RegisterCallbacks(&cat_cbs);
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }
@endcode
 *
 * If the client wants to return proprietary UPnP error codes or provide
 * alternative text for an error code it can do the following.
 *
@code

// register a propietary error code
#define NO_SPACE UMS_CDS_MAKE_UPNP_ERROR_CODE(950);

status = UMS_SRS_SetUpnpErrorText(NO_SPACE, "No more space");
.
.
.
// sometimes the client might want to return the same upnp error code but with
// different text depending on the scenario
#define NO_SPACE_DISK UMS_SRS_MAKE_ALT_UPNP_ERROR_CODE(1, 950);
#define NO_SPACE_USB  UMS_SRS_MAKE_ALT_UPNP_ERROR_CODE(2, 950);

status = UMS_SRS_SetUpnpErrorText(NO_SPACE_DISK, "No more space on disk");
status = UMS_SRS_SetUpnpErrorText(NO_SPACE_USB,  "No more space on USB");

@endcode
 *
 * Finally the SRS service can be started by calling UMS_SRS_StartService().
 *
 * When shutting down UMS, the SRS interface must be terminated
 * first before terminating UMS. The SRS service must have been stopped first
 * via UMS_SRS_StopService().
 *
 *@code
 SYSTEM_STATUS status;

 ...
 status = UMS_SRS_StopService();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }

 status = UMS_SRS_Term();
 if (!SYSTEM_STATUS_IS_OK(status))
 {
     // Error
 }
 ...
 @endcode
 */

#ifdef __cplusplus
extern "C" {
#endif

/** @addtogroup UMS_SRS
 * @{
 */

/** @brief Macro for constructing return status. */
#define UMS_SRS_STATUS(status, severity)                     \
    SYSTEM_MAKE_COMPONENT_STATUS(UMS_COMP_ID, UMS_MAKE_IF_ID(UMS_SRS_IF_ID), \
                                 (severity), (status))

/** @brief Generic success */
#define UMS_SRS_STATUS_OK UMS_SRS_STATUS(0u, SEVERITY_NONE)

/** @brief Generic failure, unknown reason. */
#define UMS_SRS_STATUS_FAILED UMS_SRS_STATUS(1u, SEVERITY_SEVERE)

/** @brief Invalid input parameter passed into API (null pointer, array index
 * out of range, size too large)
 */
#define UMS_SRS_STATUS_INVALID_PARAMETER UMS_SRS_STATUS(2u, SEVERITY_SEVERE)

/* @brief Buffer size needed to hold SRS object id i.e RecordTaskID or
 * RecordScheduleID.
 *
 * SRS obj id is RSS:\<signup id\>, RSE:\<booking job id\> or RT:\<booking job id\>.
 * The \<id\> will be an 8 digit hexadecimal integer. Includes NULL terminator.
 */
#define UMS_SRS_OBJ_ID_BUFF_LEN      13u

/** @brief Maximum string length of vendor state variable name. */
#define UMS_SRS_MAX_SV_NAME_LEN             (31u)

/** @brief Maximum buffer length including null terminator of vendor state variable name. */
#define UMS_SRS_MAX_SV_NAME_BUFSIZE         (UMS_SRS_MAX_SV_NAME_LEN + 1u)

/** @brief Macro to create a standard or proprietary UPnP error code.
 *
 *  This macro expects \p upnp_error_code to be uint32_t and
 *  returns a uint32_t for use with UMS_SRS_SetUpnpErrorText().
 */
#define UMS_SRS_MAKE_UPNP_ERROR_CODE(upnp_error_code) (upnp_error_code & 0xFFF)

/** Macro to create UPnP error code for alternative error text.
 *
 *  In certain circumstances a client may wish to use a standard UPnP error code
 *  but use its own alternative error text. It may also want to have different
 *  error text for the same UPnP error code in different cases.
 *  In this case a special UPnP error code must be constructed using this macro.
 *  \p upnp_error_code should be set to the error code whose error text is to have
 *  alternatives. For each alternative, \p alt_version should be set to a unique
 *  number > 0.
 *
 *  This macros expects \p alt_version and \p upnp_error_code to be uint32_t and
 *  returns a uint32_t for use with #UMS_SRS_SetUpnpErrorText.
 */
#define UMS_SRS_MAKE_ALT_ERROR_CODE(alt_version, upnp_error_code) \
    ((upnp_error_code & 0xFFFu) | ((alt_version & 0xFFFFFu) << 12u))

/* pvr mode type */
typedef enum _ums_srs_pvr_mode
{
    UMS_SRS_PVR_MODE_LIVE = 0,
    UMS_SRS_PVR_MODE_PDL,
    UMS_SRS_PVR_MODE_PVR,
    UMS_SRS_PVR_MODE_LAST
}UMS_SRS_PVR_MODE;

/** @brief Callback for obtaining the buffer that contains the value of a vendor state variable.
 *  @param[in] st_var_priv - private data registered with UMS_SRS_RegisterVendorStVar().
 *  @param[out] buffer - buffer containing formatted state variable.
 *  @post \p buffer must not be updated after returning from this callback.
 *
 *
 * This can be a blocking function.
 *
 * UMS will call UMS_SRS_FreeStVar() after it has finished using \p buffer.
 */
typedef void (*UMS_SRS_GetStVar)(void* st_var_priv, char **buffer);

/** @brief Callback for initialising a vendor state variable.
 *  @param[in] st_var_priv - private data registered with UMS_SRS_RegisterVendorStVar().
 *
 *
 * This can be a blocking function.
 *
 * UMS will call this whenever the SRS service is started so that the UMS client
 * can set the initial value. UMS will then call UMS_SRS_GetStVar() in order to
 * get the value to pass to SSM.
 */
typedef void (*UMS_SRS_InitStVar)(void* st_var_priv);

/** @brief Callback for freeing buffer that contains a vendor state variable value.
 *  @param[in] st_var_priv - private data registered with UMS_SRS_RegisterVendorStVar().
 *  @param[in] buffer - buffer containing formatted state variable.
 *
 *
 * This can be a blocking function.
 *
 * Frees State Variable buffer obtained via UMS_SRS_GetStVar().
 */
typedef void (*UMS_SRS_FreeStVar)(void* st_var_priv, char *buffer);

/** @brief Callback for updating a vendor state variable value.
 *
 *  @param[in] st_var_priv - private data registered with UMS_SRS_RegisterVendorStVar().
 *  @param[in] state_update_id - StateUpdateID at time of change.
 *  @param[in] upd_var_priv - private data corresponding to update supplied via
 *             UMS_SRS_VendorStVarUpdate().
 *
 *
 * This can be a blocking function.
 *
 *  Vendor state variable updates are signalled to UMS by calling UMS_SRS_VendorStVarUpdate()
 *  and passing in the data associated with that update as \p st_var_priv.
 *  UMS will then update the StateUpdateID and will then call this
 *  function with the updated StateUpdateId. This allows the UMS client to
 *  atomically associate the update id with the state variable change. UMS will
 *  then invoke #UMS_SRS_GetStVar callback to get the updated value of the state
 *  variable to pass to SSM.
 *
 */
typedef void (*UMS_SRS_StVarUpdate)(void *st_var_priv,
                                    uint32_t state_update_id,
                                    void *upd_var_priv);


/** @brief Initialises the SRS server.
 *  @retval #UMS_SRS_STATUS_OK
 *  @retval #UMS_SRS_STATUS_FAILED
 *  @pre None
 *  @post SRS Server initialised and ready to be configured.
 */
SYSTEM_STATUS UMS_SRS_Init(void);

/** @brief Terminates the SRS server.
 *  @retval #UMS_SRS_STATUS_OK
 *  @retval #UMS_SRS_STATUS_FAILED
 *  @pre SRS Service has been stopped via #UMS_SRS_StopService.
 *  @post SRS Server terminated.
 */
SYSTEM_STATUS UMS_SRS_Term(void);

/** @brief Configures the SRS server for references to CDS.
 *  @param[in] epg_container_id - identifies CDS EPG container id.
 *  @param[in] services_container_id - identifies CDS services container id.
 *  @param[in] bookings_container_id - identifies CDS bookings container id.
 *  @param[in] review_buffer_container_id - identifies CDS review buffer container id.
 *  @retval #UMS_SRS_STATUS_OK
 *  @retval #UMS_SRS_STATUS_FAILED
 *  @pre Must be called after #UMS_SRS_Init but before #UMS_SRS_StartService
 *
 * This method should be called if SRS is being used together with CDS.
 * srs:cdsReference, srs:recordedCDSObjectID and srs:scheduledCDSObjectID
 * properties will be added where appropriate.
 * Also the CDS properties associated with each container will be advertised
 * in the response to the \e GetPropertyList action. They can then be referenced in
 * the \e Filter argument for \e BrowseRecordTasks etc.
 *
 * srs:recordedCDSObjectID is an optional property so if \p bookings_container_id
 * is set to #UMS_CDS_INVALID_CONTAINER_ID then this property will not be added
 * to recordTasks.
 *
 * srs:scheduledCDSObjectID is a required property for cdsEPG and cdsNonEPG SRS
 * classes, however, if one or both of these classes is not supported then the
 * corresponding container id can be set to #UMS_CDS_INVALID_CONTAINER_ID.
 * i.e. \p epg_container_id for cdsEPG and \p services_container_id and
 * \p review_buffer_container_id for cdsNonEPG.
 */
SYSTEM_STATUS UMS_SRS_ConfigureCDS(uint32_t epg_container_id,
                                   uint32_t services_container_id,
                                   uint32_t bookings_container_id,
                                   uint32_t review_buffer_container_id);

/** @brief Sets the error text for a SRS UPnP error code.
 *  @param[in] upnp_error_code - may be standard or proprietary.
 *  @param[in] upnp_error_text - corresponding text. Recommended < 256 caharacters.
 *  @retval #UMS_CDS_STATUS_OK
 *  @retval #UMS_CDS_STATUS_FAILED
 *  @retval #UMS_CDS_STATUS_INVALID_PARAMETER
 *
 *
 *  UMS CDS supports UPnP error codes 401 to 404, 501, 701 to 706 , 708 to  720
 *  and the corresponding text. If the client returns additional error codes
 *  for example via #UMS_BM_BookingComplete then it must register the error code
 *  and the corresponding error text.
 *
 *  If the client wishes to register additional error codes (standard or
 *  proprietaray) then this interface should be used and \p upnp_error_code must
 *  be in the range 0 to 0xFFF.
 *
 *  In certain circumstances a client may wish to use a standard UPnP error code
 *  but use its own alternative error text. In this case the \p upnp_error_code
 *  should be constructed using #UMS_SRS_MAKE_ALT_ERROR_CODE.
 */
SYSTEM_STATUS UMS_SRS_SetUpnpErrorText(uint32_t upnp_error_code,
                                       const UMS_String upnp_error_text);

/** @brief Returns an SRS RecordTaskID for the specified booking.
 *
 *  @param[in] booking_id - booking id to be used to construct RecordTaskID.
 *  @param[out] srs_obj_id_buff - buffer to write RecordTaskID into. Must be
 *                                at least of size #UMS_SRS_OBJ_ID_BUFF_LEN.
 *  @param[in] srs_obj_id_buff_len - size of buffer.
 *  @retval #UMS_SRS_STATUS_OK
 *  @retval #UMS_SRS_STATUS_INVALID_PARAMETER
 *
 *  This function returns a RecordTaskID suitable for inclusion in a CDS
 *  upnp:srsRecordTaskID property.
 */
SYSTEM_STATUS UMS_SRS_GetRecordTaskID(uint32_t booking_id,
                                      char *srs_obj_id_buff,
                                      uint32_t srs_obj_id_buff_len);

/** @brief Returns an SRS RecordScheduleID for the specified booking or signup.
 *
 *  @param[in] record_id - booking or signup id to be used to construct RecordScheduleID.
 *  @param[in] is_signup_id - true if \p record_id is a signup id.
 *                            false if \p record_id is a booking id.
 *  @param[out] srs_obj_id_buff - buffer to write RecordScheduleID into. Must be
 *                                at least of size #UMS_SRS_OBJ_ID_BUFF_LEN.
 *  @param[in] srs_obj_id_buff_len - size of buffer.
 *  @retval #UMS_SRS_STATUS_OK
 *  @retval #UMS_SRS_STATUS_INVALID_PARAMETER
 *
 *  This function returns a RecordScheduleID suitable for inclusion in a CDS
 *  upnp:srsRecordScheduleID property.
 */
SYSTEM_STATUS UMS_SRS_GetRecordScheduleID(uint32_t record_id,
                                          bool is_signup_id,
                                          char *srs_obj_id_buff,
                                          uint32_t srs_obj_id_buff_len);

/** @brief Parses an SRS RecordScheduleID and returns the booking id or signup id.
 *
 *  @param[in]  rec_sched_id - RecordScheduleID string.
 *  @param[out] record_id - booking or signup id
 *  @param[out] is_signup_id - true if \p record_id is a signup id.
 *                             false if \p record_id is a booking id.
 *  @retval #UMS_SRS_STATUS_OK
 *  @retval #UMS_SRS_STATUS_INVALID_PARAMETER
 *  @retval #UMS_SRS_STATUS_FAILED
 */

SYSTEM_STATUS UMS_SRS_ParseRecordScheduleID(const UMS_String rec_sched_id,
                                            uint32_t *record_id,
                                            bool *is_signup_id);

/** @brief Parses an SRS RecordTaskID and returns the booking id
 *
 *  @param[in]  rec_task_id - SRS RecordTaskID string
 *  @param[out] booking_id - booking id
 *  @retval #UMS_SRS_STATUS_OK
 *  @retval #UMS_SRS_STATUS_INVALID_PARAMETER
 *  @retval #UMS_SRS_STATUS_FAILED
 */

SYSTEM_STATUS UMS_SRS_ParseRecordTaskID(const UMS_String rec_task_id,
                                        uint32_t *booking_id);

/** @brief Starts SRS server.
 *  @retval #UMS_SRS_STATUS_OK
 *  @retval #UMS_SRS_STATUS_FAILED
 *  @pre SRSS Service has been initialised via UMS_SRS_Init() and UMS_SRS_ConfigureCDS()
 *  may have been called. BM and CAT interfaces have been initialised and configured.
 *  @post SRS Server started and ready to receive requests.
 */
SYSTEM_STATUS UMS_SRS_StartService(void);

/** @brief Stops previously started SRS server.
 *  @retval #UMS_SRS_STATUS_OK
 *  @retval #UMS_SRS_STATUS_FAILED
 *  @pre SRS Service has been started via UMS_SRS_StartService().
 *  @post SRS Server stopped.
 */
SYSTEM_STATUS UMS_SRS_StopService(void);

/** @brief Registers an asynchronous vendor (proprietary) action.
* @param [in] action_name - vendor action name.
* @param [in] priv - private data to be supplied in UMS_SRS_VendorAction() callback.
* @param [in] action_cb - callback to handle proprietary action.
* @retval #UMS_SRS_STATUS_OK
* @retval #UMS_SRS_STATUS_FAILED
* @retval #UMS_SRS_STATUS_INVALID_PARAMETER
*
*
* The proprietary action name must begin with "X_NDS_".
* When the proprietary action is received, UMS will invoke \p action_cb
* callback passing in \p priv.
*
* All actions have to be registered before UMS_SRS_StartService() is called.
*/
SYSTEM_STATUS UMS_SRS_RegisterVendorAction(const char *action_name,
                                           void *priv,
                                           UMS_SRS_VendorAction action_cb);

/** @brief Sends the response to an asynchronous vendor (proprietary) action.
* @param [in] request_handle - from #UMS_SRS_VendorAction callback.
* @param [in] action_result - XML document containing action result.
* @param [in] upnp_error_code - upnp error code for action result.
* @retval #UMS_SRS_STATUS_OK
* @retval #UMS_SRS_STATUS_FAILED
* @retval #UMS_SRS_STATUS_INVALID_PARAMETER
*
*
* This function is part of an asynchronous interface. Following a
* #UMS_SRS_VendorAction callback to signal a proprietary action request,
* this function should be called to post the response.
*/
SYSTEM_STATUS UMS_SRS_SendVendorActionResp(void *request_handle,
                                           SYSTEMUTIL_XML_Node_t action_result,
                                           int32_t upnp_error_code);

/** @brief Registers a vendor (proprietary) state variable.
 *  @param[in] st_var_name - state variable name.
 *  @param[in] st_var_priv - private data to be returned in callbacks.
 *  @param[in] get_cb - callback function to get variable value.
 *  @param[in] init_cb - callback to initialise state variable.
 *  @param[in] free_cb - callback function to free variable (may be NULL).
 *  @param[in] update_cb - callback function to update state variable.
 *  @retval #UMS_SRS_STATUS_OK
 *  @retval #UMS_SRS_STATUS_FAILED
 *  @retval #UMS_SRS_STATUS_INVALID_PARAMETER
 *
 *
 *  Vendor state variables should be registered using this function,
 *  along with three callback functions.
 *  The maximum state variable name length is #UMS_SRS_MAX_SV_NAME_LEN. All
 *  vendor state variable names MUST begin with X_NDS_ i.e X_NDS_<st var name>
 *
 *  When the value of the state variable is to be updated the client must
 *  notify UMS by calling UMS_SRS_VendorStVarUpdate(). UMS will then call
 *  \p update_cb with the updated StateUpdateID and if appropriate, the client
 *  should then update its internal copy of the state variable, possibly using
 *  the supplied update id to tag the change. After the event moderation period
 *  has expired, UMS will call \p get_cb in order to get a buffer containing the
 *  updated value of the variable and will pass it to SSM. Finally it will call
 *  \p free_cb to free the client supplied buffer containing
 *  the updated state variable value. If the client is not using dynamically
 *  allocated memory then \p free_cb can be set to NULL.
 *
 *  Whenever the SRS service is started, UMS will call \p init_cb in order to
 *  inform the UMS client that the state variable should be initialised. UMS
 *  will then call \p get_cb etc. and will pass the value to SSM.
 *
 *  @note The \p priv data registered here is returned in the \p get_cb, \p free_cb
 *  and \p update_cb callbacks.
 */
SYSTEM_STATUS UMS_SRS_RegisterVendorStVar(const char *st_var_name,
                                          void *st_var_priv,
                                          UMS_SRS_GetStVar get_cb,
                                          UMS_SRS_InitStVar init_cb,
                                          UMS_SRS_FreeStVar free_cb,
                                          UMS_SRS_StVarUpdate update_cb);

/** @brief Informs UMS of an update to a vendor state variable.
 *  @param[in] st_var_name - Vendor state variable name associated with change
 *             (it should match a variable previously registered with #UMS_SRS_RegisterVendorStVar).
 *  @param[in] upd_var_priv - Optional private data relating to the state
 *             variable change (may be NULL).
 *  @retval #UMS_SRS_STATUS_OK
 *  @retval #UMS_SRS_STATUS_FAILED
 *  @retval #UMS_SRS_STATUS_INVALID_PARAMETER
 *
 *
 * This can be called to inform UMS of a change to a vendor state variable
 * registered via UMS_SRS_RegisterVendorStVar().
 *
 * This should be called with \p st_var_name set to the registered vendor state
 * variable name.
 *
 * StateUpdateID is always incremented by UMS.
 *
 * For vendor state variable updates, the update function registered with
 * UMS_SRS_RegisterVendorStVar() will be called by UMS passing in \p st_var_priv and
 * the updated StateUpdateID for the UMS client to update its copy of the state
 * variable. UMS will ensure that state variables are evented at the appropriate
 * rate and will request the updated value of the variable via the get function
 * registered with UMS_SRS_RegisterVendorStVar() when it is time to event the variable.
 * The event moderation period is set via UMS's config file, [ST_VAR_PERIOD_MS]
 * in [SRS_SERVER] section.
 */
SYSTEM_STATUS UMS_SRS_VendorStVarUpdate(const char *st_var_name,
                                        void *upd_var_priv);


/** @brief Update the PVR mode type.
 *  @param[in] param_pvr_mode - identifies PVR mode type.
 *  @retval #UMS_SRS_STATUS_OK
 *  @retval #UMS_SRS_STATUS_FAILED
 */
void UMS_SRS_UpdatePVRMode(UMS_SRS_PVR_MODE param_pvr_mode);

/** @} */

#ifdef __cplusplus
};
#endif

#endif /* UMS_SRS_H_ */
