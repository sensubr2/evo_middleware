/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lpsapi_rcm.h
 *  \brief LPS Resource conflict module.
 *
 *  Interfaces to LPS Resource Conflict Module
 *
 *  \author Chinnusamy R
 *
 */

#ifndef _LPSAPI_RCM_H_
#define _LPSAPI_RCM_H_


/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/


/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*ULive00692598 XTVRCM_MAX_CONFLICTING_ITEMS should be equal to the
    EPGE_NV_NUM_ALLOWED_BOOKINGS */
#define XTVRCM_MAX_CONFLICTING_ITEMS    ( EPGE_NV_NUM_ALLOWED_BOOKINGS )

#define LIVE_PROGRAM_ID         (10000000)

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

typedef enum _CONFLICT_TYPE_MASK
{
    CONFLICT_TYPE_TUNER_IMMEDIATE_MASK              = 0x0001,
    CONFLICT_TYPE_TUNER_PREDICTED_BOOKING_MASK      = 0x0002,
    CONFLICT_TYPE_DISK_IMMEDIATE_MASK               = 0x0004,
    CONFLICT_TYPE_DISK_PREDICTED_BOOKING_MASK       = 0x0008,
    CONFLICT_TYPE_STARTTIME_REMIDERS_MASK           = 0x0010,
    CONFLICT_TYPE_MASK_ALL                          = 0xFFFF
}CONFLICT_TYPE_MASK;

typedef enum _QUERY_TYPE
{
    QUERY_TYPE_NONE                             = 0,
    QUERY_TYPE_BOOKING_CONFLICTING_RECORDING    = 1,
    QUERY_TYPE_BOOKING_CONFLICTING_REMINDER     = 2,
    QUERY_TYPE_BOOKING_CONFLICTING_START_TIME   = 3,
    QUERY_TYPE_DISK_RECORDED_SINGLE_EVENT       = 4,
    QUERY_TYPE_DISK_RECORDED_SUFFICIENT_SET     = 5,
    QUERY_TYPE_MONITORING_AFFECTING             = 6,
    QUERY_TYPE_INITIATING_JOBS                  = 7,
    QUERY_TYPE_BOOKING_CONFLICTING_SUFFICIENT_SET = 8,
    QUERY_TYPE_DISK_QUOTA_FREE_FOR_SAVE_OFFER   = 9
}QUERY_TYPE;

/*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

typedef struct _CONFLICT_EVENT_LIST
{
    XTV_EVENT_LIST xtv_evt_list;
    XBOOL valid_xtv_evt_list;
    XRCM_CONFLICT_HANDLE conflict_handle;
    XRCM_SESSION_HANDLE session_handle;
    QUERY_TYPE query_type;
}CONFLICT_EVENT_LIST ;

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */

/*! brief Get the list of program Ids conflicting with the conflict id passed
 *        of the conflict type passed in
 *
 *        A Conflict session is opened and gets the list and closes the session
 *
 * \param : app_query_type
 * \param : conflict_handle
 * \param : conflict_list
 * \param : session_handle
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XRCMGetConflictXtvEventList(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ XULONG app_query_type,
    _out_ XTV_EVENT_LIST *conflict_list);

/*! brief Returns the conflict handle
 *
 * \param : conflict_handle
 * \param : conflict_type
 * \param : is_conflict_exists
 * \param : locator
 * \param : partition_type
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XRCMGetConflictHandle(_in_ LOCATOR *locator,
    _in_ XRCM_CONFLICT_TYPE conflict_type, _in_ XQUOTA_ID partition_type,
    _out_ XRCM_CONFLICT_HANDLE *conflict_handle, _out_ XBOOL *is_conflict_exists);

/*! brief Checks if a conflict of the specified type exists for the program
 *        id passed
 *
 * \param : app_conf_type_mask
 * \param : conflict_type_mask
 * \param : locator
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XRCMCheckConflict(_in_ LOCATOR *locator,_in_ LONG app_conf_type_mask,
    _out_ ULONG *conflict_type_mask);

/*! brief Check if conflict resolved or not
 *
 * \param : conflict_handle
 * \param : is_resolved
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XRCMIsResolved(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _out_ XBOOL *is_resolved);

/*! brief Check for the tuner availabilty
 *
 * \param : conflict_exists
 * \param : conflict_handle
 * \param : destination_locator
 * \param : src_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XRCMCheckTunerImmediateConflict(_in_ XLOCATOR *src_locator,
    _in_ XLOCATOR *destination_locator, _out_ XRCM_CONFLICT_HANDLE *conflict_handle,
    _out_ XBOOL *conflict_exists);

/*! brief TBD
 *
 * \param : app_conf_type
 * \param : conflict_handle
 *
 * \retVal : void
 */
void LPS_API_XRCMClearConflictInfo(_in_ XULONG conflict_handle,
    _in_ LONG app_conf_type);

/*! brief Set the Live locator and conflict handle involved in the conflict
 *
 * \param : conflict_handle
 * \param : context_id
 * \param : service_locator
 *
 * \retVal : void
 */
void LPS_API_XRCMSetConflictLiveInfo(_in_ LOCATOR *service_locator,
    _in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ CONTEXT_ID context_id);

/*! brief Get the Live locator involved in the conflict
 *
 * \param : service_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XRCMGetConflictLiveLocator(_out_ LOCATOR *service_locator);

/*! brief Get the Live locator(/content identifier) involved in the conflict
 *
 * \param : number_of_conflict_live_locators
 * \param : service_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XRCMGetConflictLiveLocatorEx(_out_ LOCATOR *service_locator,
    _out_ USHORT *number_of_conflict_live_locators);

/*! brief Close the opened conflict by releaseing conflict identifier
 *
 * \param : conflict_handle
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XRCMReleaseConflict(_in_ XRCM_CONFLICT_HANDLE conflict_handle);

/*! brief Open the new conflict for resolution
 *
 * \param : conflict_handle
 * \param : session_handle
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XRCMOpenConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _out_ XRCM_SESSION_HANDLE *session_handle);

/*! brief Close the conflict session
 *
 * \param : conflict_handle
 * \param : session_handle
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XRCMCloseConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle);

/*! brief Check for conflict on the open conflict session
 *
 * \param : conflict_handle
 * \param : is_resolved
 * \param : session_handle
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XRCMTestResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _out_ XBOOL *is_resolved);

/*! brief Reset the resolution by cancelling the jobs added in session
 *
 * \param : conflict_handle
 * \param : session_handle
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XRCMResetResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle);

/*! brief  Resets the cancelled job in resolution
 *
 * \param : conflict_handle
 * \param : session_handle
 * \param : xtv_event_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XRCMResetJobInResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ LOCATOR *xtv_event_locator);

/*! brief Commit the changes done on the conflict session
 *
 * \param : conflict_handle
 * \param : conflict_resolved
 * \param : is_resolved
 * \param : session_handle
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XRCMCommitResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ XBOOL conflict_resolved,
    _out_ XBOOL *is_resolved);

/*! brief Update the resolution by adding item to resolution
 *
 * \param : conflict_handle
 * \param : session_handle
 * \param : xtv_event_locator
 *
 * \retVal : XSTATUS
 */
XSTATUS LPS_API_XRCMAddItemToResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ LOCATOR *xtv_event_locator);

#endif /* _LPSAPI_RCM_H_ */

