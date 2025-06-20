/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lpsapi_signup.h
 *  \brief LPS Signup Module.
 *
 *  Interfaces to LPS Signup Module
 *
 *  \author Chinnusamy R
 *
 */

#ifndef _LPSAPI_SIGNUP_H_
#define _LPSAPI_SIGNUP_H_


/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */
typedef enum
    _XTV_COLLECTION_PROP_MASK{
        XTV_PROP_START_EXTENSION_MASK,
        XTV_PROP_END_EXTENSION_MASK,
        XTV_PROP_EXPIRATION_DATE_MASK,
        XTV_PROP_MAX_RECORDED_SERIES_EVENTS_MASK,
        XTV_PROP_PIN_PROTECTED_MASK,
        XTV_PROP_COLLECTION_MASK,
        XTV_PROP_BOOKING_TIME_MASK,
        XTV_PROP_IS_TRANSCODE,
        XTV_PROP_EPISODE_START_TIME,
        XTV_PROP_MASK_MAX
    }XTV_COLLECTION_PROP_MASK;

typedef enum _XTV_COLLECTION_SORT_TYPE
{
    XTV_COLLECTION_SORT_TYPE_PRIORITY       = 0,
    XTV_COLLECTION_SORT_TYPE_NAME           = 1,
    XTV_COLLECTION_SORT_TYPE_BOOKING_TIME           = 2,
    XTV_COLLECTION_SORT_TYPE_BOOKING_TIME_REVERSE   = 3
}XTV_COLLECTION_SORT_TYPE;

typedef enum _COLLECTION_LIST_FILTER_MASK
{
    COLLECTION_LIST_FILTER_RECORDED_EPISODE_MASK        = 0x0001,
    COLLECTION_LIST_FILTER_EVENT_CATEGORY_MASK          = 0x0002,
    COLLECTION_LIST_FILTER_NEGATION_CATEGORY_MASK       = 0x0004,
    COLLECTION_LIST_FILTER_SERVICE_MASK                 = 0x0008,
    COLLECTION_LIST_FILTER_EPG_INFO_MASK                = 0x0010
}COLLECTION_LIST_FILTER_MASK;


 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */
typedef struct
    _XTV_SIGNUP_PROP
    {
        ULONG           group_id;
        ULONG           collection_exp_date;
        XUCHAR          collection_name[MAX_SERIES_EVENT_NAME];
        BOOLEAN         pin_protected;
        XLONG           start_extension;
        XLONG           end_extension;
        XULONG          signup_priority;
        ULONG           signup_prop_type;
        ULONG           disk_quota_type;
        ULONG           deletion_action;
        ULONG           booking_deletion_criteria;
        ULONG           signup_visibility_flag;
        ULONG           planner_visibility_flag;
        ULONG           booking_play_flag;
        ULONG           booking_strategy;
        ULONG           num_content;
        ULONG           dont_book_critereia;
        XTV_COLLECTION_TYPE collection_type;
        XUSHORT         manual_record_frequency;
        XUCHAR          manual_record_select_days;
        LOCATOR         locator;
        XUSHORT         folder_id;
        XUCHAR          media_url[MAX_SIZE_SIGNUP_MEDIA_URL];
    }XTV_SIGNUP_PROP;

typedef struct _XTV_SIGN_UP_CACHE
{
    XTV_COLLECTION_TYPE     collection_type;
    XSIGNUP_ID              *signup_ids;
    XTV_COLLECTION_INFO     *collection_info;
} XTV_SIGNUP_LIST_CACHE;

typedef struct _XTV_COLLECTION_EVENT_FILTER
{
    USHORT event_category;
    USHORT event_category_mask;
    ULONG filter_mask;
    DVB_SERVICE_FILTER dvb_service_filter;
    XULONG epg_info_mask[EPGE_MAX_EPG_BIT_INFO_LENGTH +1];
    BOOLEAN negation;
}XTV_COLLECTION_EVENT_FILTER;

typedef struct _XTV_COLLECTION_FILTER
{
    ULONG   collection_type;
    ULONG   sort_type;
    ULONG   minimum_num_of_recorded_episodes;
    ULONG   filter_mask;
    ULONG   collection_query_type;
} XTV_COLLECTION_FILTER;


/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */
/*! \brief Creates the sign-up property
 *
 *  \param[in] *locator
 *  \param[out] *signup_prop
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupCreateSignupProperties( _in_ LOCATOR *locator,
    _out_ XTV_SIGNUP_PROP *signup_prop);

/*! \brief Creates the sign-up id list, buffer for list of signup ids & size should come from user
 *
 *  \param[in] *collection_filter
 *  \param[in] *xtv_collection_event_filter
 *  \param[in_out] *signup_list_cache -signup_list_cache->signup_ids, reference to buffer
 *  \param[in_out] *num_of_signup -  in terms of XSIGNUP_ID, which should carry size of buffer allocated,
 *								API will override how much valid iems added in buffer
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupCreateSignupIdListCache(_in_ XTV_COLLECTION_FILTER *collection_filter,
    _in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter,
    _in_out_ XTV_SIGNUP_LIST_CACHE *signup_list_cache, _out_ ULONG *num_of_signup);

/*! \brief Sets the series properties which are type of Numbers
 *
 *  \param[in] signup_id
 *  \param[in] collection_type
 *  \param[in] prop_mask
 *  \param[in] val
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupSetPropNumber(_in_ XSIGNUP_ID signup_id,
    _in_ XTV_COLLECTION_TYPE collection_type, _in_ XTV_COLLECTION_PROP_MASK prop_mask,
    _in_ ULONG val);

/*! \brief Get the Group Lock status
 *
 *  \param[in] locator
 *  \param[in] pref_type
 *  \param[out] is_locked
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_GetGroupLockStatus(_in_ LOCATOR *group_locator, _in_ XULONG pref_type,
    _out_ BOOLEAN *is_locked);

/*! \brief Gets the series properties which are type of Numbers
 *
 *  \param[in] signup_id
 *  \param[in] collection_type
 *  \param[in] prop_mask
 *  \param[out] *val
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupGetPropNumber(_in_ XSIGNUP_ID signup_id,
    _in_ XTV_COLLECTION_TYPE collection_type, _in_ XTV_COLLECTION_PROP_MASK prop_mask,
    _out_ ULONG *val);

/*! \brief Gets the series properties which are type of Boolean
 *
 *  \param[in] signup_id
 *  \param[in] collection_type
 *  \param[in] prop_mask
 *  \param[out] *val
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupGetBooleanProperty(_in_ XSIGNUP_ID signup_id,
    _in_ XTV_COLLECTION_TYPE collection_type, _in_ XTV_COLLECTION_PROP_MASK prop_mask,
    _out_ XBOOL *val);

/*! \brief Sets the Disk Store Type/
 *
 *  \param[in] *xtv_event_locator
 *  \param[in] pref_type
 *  \param[in] *disk_store_option
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */

XSTATUS LPS_API_XSignupSetDiskStoreType(_in_ LOCATOR *locator,
    _in_ XULONG pref_type, _in_ DISK_STORE_OPTION *disk_store_option);

/*! \brief Gets the sign up id from the XTVEventLocator
 *
 *  \param[in] *xtv_event_locator
 *  \param[out] *signup_id
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupGetSignupIdFromXtvLocator(_in_ LOCATOR *xtv_event_locator,
    _out_ XSIGNUP_ID *signup_id);

/*! \brief Sets the signup properties
 *   \note this API can be called after adding new signup, the properties can be set at one shot.
 *
 *  \param[in] *signup_prop
 *  \param[out] signup_handle
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupProcessSignupAction(_in_ XTV_SIGNUP_PROP *signup_prop,
    _in_ XSIGNUP_HANDLE signup_handle);

/*! \brief API will return number of signups for the given collection type
 *
 *  \param[in] coll_type
 *  \param[out] *total_booked_active_signups
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupGetNumOfSignups(_in_ XTV_COLLECTION_TYPE coll_type,
    _out_ XULONG *total_booked_active_signups);

/*! \brief Validates and adds new signup in XSIGNUP DB
 *
 *  \param[in] *signup_prop
 *  \param[out] *signup_handle
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupValidate(_in_ XTV_SIGNUP_PROP *signup_prop,
    _out_ XSIGNUP_HANDLE *signup_handle);

/*! \brief API deletes sign up from XSIGNUP DB
 *
 *  \param[in] collection_type
 *  \param[in] group_id - to findout signup handle
 *  \param[in] cancel_option
 *  \param[out] *removed_signup_id - for AMS logging
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupDelete(_in_ XTV_COLLECTION_TYPE collection_type,
    _in_ ULONG group_id, _in_ XTV_EVENT_CANCEL_OPTION cancel_option,
    _out_ XSIGNUP_ID *removed_signup_id);

/*! \brief API deletes all sign up id belongs to given collection type
 *
 *  \param[in] collection_type
 *  \param[in] cancel_option
 *  \param[out] *signup_id_list - for AMS logging, memory for list should from user
 *  \param[out] *num_of_signups - number of signups removed, for AMS logging
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupDeleteAll(_in_ XTV_COLLECTION_TYPE collection_type,
    _in_ XTV_EVENT_CANCEL_OPTION cancel_option, _out_ XSIGNUP_ID *signup_id_list,
    _in_out_ XULONG *num_of_signups);

/*! \brief Checks if Group Name Signaling is Used for collection name
 *
 *  \param[in] signup_id
 *  \param[in] collection_tpe
 *  \param[out] *is_used
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupCheckGroupNameSignalingUsed(_in_ XSIGNUP_ID signup_id,
     _in_ XTV_COLLECTION_TYPE collection_tpe, _out_ XBOOL *is_used);

/*! \brief Gets the series name
 *
 *  \param[in] signup_id
 *  \param[in] collection_tpe
 *  \param[out] series_name
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupGetGroupName(_in_ XSIGNUP_ID signup_id,
    _in_ XTV_COLLECTION_TYPE collection_tpe, _out_ XSTRING series_name);

/*! \brief Gets the series name from the event name
 *
 *  \param[in] event_name
 *  \param[in] copy_default_group_name
 *  \param[out] series_name
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupGetGroupNamefromEventName(_in_ XSTRING event_name,
    _in_ XBOOL copy_default_group_name, _out_ XSTRING series_name);

/*! \brief Sets the series name
 *
 *  \param[in] signup_id
 *  \param[in] collection_tpe
 *  \param[in] series_name
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupSetGroupName(_in_ XSIGNUP_ID signup_id,
    _in_ XTV_COLLECTION_TYPE collection_tpe, _in_ XSTRING series_name);

/*! \brief API will return the Frequency of manual Record for the given signup
 *
 *  \param[in] signup_id
 *  \param[out] *manual_record_frequency
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupGetManualRecordFrequency(_in_ XSIGNUP_ID signup_id,
    _out_ XULONG* manual_record_frequency);

/*! \brief API will return the service locator for given signup id from CRID
 *
 *  \param[in] *event_loc
 *  \param[out] *srv_loc
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupGetManualRecordServiceLocator(_in_ XSIGNUP_ID signup_id,
    _out_ LOCATOR* srv_loc);

/*! \brief Checks whether the event has booked or not baased on collection type
 *
 *  \param[in] *event_loc - could be xtv event / dvb event locator
 *  \param[in_out] *xtv_collection_info - collection type as input, other srtucture properties
 *								   will be filled up if event is part of collection
 *
 *  \retval BOOLEAN - TRUE if event part of collection, FALSE otherwise.
 */
BOOLEAN LPS_API_XSignupIsEventPartOfCollection(_in_ LOCATOR *event_loc,
    _in_out_ XTV_COLLECTION_INFO *xtv_collection_info);

/*! \brief Gets the collection properties for given signup id & collection type
 *
 *  \param[in_out] *xtv_collection_info - collection type & signup id as input, other srtucture
 *								   properties will be filled up
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupGetCollectionInfo(_in_out_  XTV_COLLECTION_INFO *collection_info);

/*! \brief Gets the group id from the given signup id
 *
 *  \param[in] signup_id
 *  \param[in] collection_type
 *  \param[out] *group_id
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */



STATUS LPS_API_XSignupGetGroupIdFromSignupId(_in_ XSIGNUP_ID signup_id,
    _in_ XTV_COLLECTION_TYPE collection_type, _out_ ULONG* group_id);

	/*! \brief Gets the CRID information from the given signup id
 *
 *  \param[in] collection_info->signup_id
 *  \param[in] collection_info->collection_type
 *  \param[out] collection_info-> service_ref , collection_info->start_time collection_info->duration
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupGetCollectionInfoSecondaryProperties(_in_out_  XTV_COLLECTION_INFO *collection_info);


/*! \brief Checks if the given signup id already in Signup DBs of XPUSH & Remaining All
 *
 *  \param[in] signup_id
 *  \param[out] *collection_type
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XBOOL LPS_API_XSignupIsSignupFound(_in_ XSIGNUP_ID signup_id,
    _out_ XTV_COLLECTION_TYPE *collection_type);

/*! \brief To extract the group name from the given string. The event name
 * 	        is coming in the following format
 * 		[groupname_start_delimiter]<group_name name>[chapternumber_start_delimiter]<chapter_number>[episodename_start_delimiter]<episode name>
 *
 *  \param[in] *event_name_string
 *  \param[out] *group_name
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupExtractGroupNameFromUTF8EncodedString(
	_in_  XUCHAR* event_name_string, _out_ XUCHAR* group_name, _out_ BOOLEAN * is_group_name_signaled);

/*! \brief To extract the chapter number from the given string. The event name
 * 	        is coming in the following format
 * 		[groupname_start_delimiter]<group_name name>[chapternumber_start_delimiter]<chapter_number>[episodename_start_delimiter]<episode name>
 *
 *  \param[in] *event_name_string
 *  \param[out] *chapter_number
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupExtractChapterNumberFromUTF8EncodedString(
	_in_  XUCHAR* event_name_string, _out_ XUCHAR* chapter_number);

/*! \brief To extract the episode number from the given string. The event name
 * 	        is coming in the following format
 * 		[groupname_start_delimiter]<group_name name>[chapternumber_start_delimiter]<chapter_number>[episodename_start_delimiter]<episode name>
 *
 *  \param[in] *event_name_string
 *  \param[out] *episode_name
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupExtractEpisodeNameFromUTF8EncodedString(
	_in_  XUCHAR* event_name_string, _out_ XUCHAR* episode_name);

/*! \brief API gets the signup handle from the xtv locator
 *
 *  \param[in] *xtv_event_locator
 *  \param[in] *collection_type
 *  \param[out] *signup_handle
 *
 *  \retval XSTATUS - XSTATUS_OK On success, XSTATUS_ERROR On failure.
 */
XSTATUS LPS_API_XSignupGetSignupHandleFromXtvLocator(_in_ LOCATOR *xtv_event_locator,
	_in_out_ XTV_COLLECTION_TYPE *collection_type, _out_ XSIGNUP_HANDLE *signup_handle);

#ifdef FEATURE_SYNC_AND_GO
/*! \brief
 *  Description: Add the given profiles to the transcode signup.Also signup
 *  itself marked as transcode, if it is already not marked as transcode signup
 *
 *  \retval XSTATUS
 *  XSTATUS_OK                : If successful completion
 *  E_XSIGNUP_INVALID_LIST    : Sign up list handle is invalid
 *  E_XSIGNUP_INVALID_HANDLE  : Sign up handle is invalid
 *  W_XSIGNUP_ALREADY_DELETED : sign up is already deleted
 *  E_XSIGNUP_ILLEGAL_PROFILE : Illegal profile ID is received.
 *  W_XSIGNUP_SIGNUP_EXIST    : Given profile is already added
 *  W_XSIGNUP_OVER_SIZE       : Max number profiles are already added.
 *  XSTATUS_ERROR             : If other error occured
 *
 * Parameters :
 * \param[in] signup_id           : Id of the signup to mark as transcode
 * \param[in] transcode_profileIDs: Array of profileIds to book for transcode
 * \param[in] no_of_profiles      : Number of profiles
 * \param[in] collection_type     : collection type
 * \param[in] action              : Future use:
 *                                  1) Book only future events for transcode
 *                                  2) Book future and past recorded events also
 *                                    for transcode
 */
XSTATUS LPS_API_XSignupAddTranscode ( _in_ XSIGNUP_ID signup_id,
                                      _in_ XULONG* transcode_profileIDs,
                                      _in_ XUSHORT no_of_profiles,
                                      _in_ XTV_COLLECTION_TYPE collection_type,
                                      _in_ E_XSIGNUP_ADD_ACTION action);

/*! \brief
 *  Description: Delete the given profies from the transcode signup and
 *  transcode signup.
 *
 *  \retval XSTATUS
 *  XSTATUS_OK                : If successful completion
 *  E_XSIGNUP_INVALID_LIST    : Sign up list handle is invalid
 *  E_XSIGNUP_INVALID_HANDLE  : Sign up handle is invalid
 *  W_XSIGNUP_ALREADY_DELETED : sign up is already deleted
 *  E_XSIGNUP_ILLEGAL_PROFILE : Illegal profile ID is received.
 *  W_XSIGNUP_NO_ITEM         : Given Profile does not exist in signup
 *  XSTATUS_ERROR             : If other error occured
 *
 * Parameters :
 * \param[in] signup_id           :Id of the signup to mark as transcode
 * \param[in] transcode_profileIDs:Array of profileIds to book for transcode
 * \param[in] no_of_profiles      :Number of profiles
 * \param[in] collection_type     :collection type
 * \param[in] cancel_option       :cancel option for series
 *
 */
XSTATUS LPS_API_XSignupDeleteTranscode ( _in_ XSIGNUP_ID signup_id,
                                         _in_ XULONG* transcode_profileIDs,
                                         _in_ XUSHORT no_of_profiles,
                                         _in_ XTV_COLLECTION_TYPE collection_type,
                                         _in_ XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option);

/*! \brief
 *  Description: Get the transcode profiles booked for given signup
 *
 *  \retval XSTATUS
 *  XSTATUS_OK                : If successful completion
 *  E_XSIGNUP_INVALID_LIST    : Sign up list handle is invalid
 *  E_XSIGNUP_INVALID_HANDLE  : Sign up handle is invalid
 *  XSTATUS_ERROR             : If other error occured
 *
 * Parameters :
 * \param[in] signup_id            :Id of the signup to mark as transcode
 * \param[in] collection_type      :Collection type
 * \param[out] transcode_profileIDs:The transcode profileIds of signup
 * \param[out] no_of_profiles      :Number of profiles
 *
 */
XSTATUS LPS_API_XSignupGetTranscodeProfiles (_in_ XSIGNUP_ID signup_id,
                                             _in_ XTV_COLLECTION_TYPE collection_type,
                                             _out_ XULONG* transcode_profileIDs,
                                             _out_ XUSHORT* no_of_profiles);

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT

/*! \brief
 *  Description: Get the series transcode signup id for given transcode id
 *
 *  \retval XSTATUS
 *  XSTATUS_OK                : If successful completion
 *  XSTATUS_ERROR             : If other error occured
 *
 * Parameters :
 * \param[in] transcode_id     : Already booked transcode id.
 * \param[out] trans_signup_id : Series Transcode.signup id
 *
 */
XSTATUS LPS_API_GetSeriesTranscodeSignupId(
                                            _in_ XULONG transcode_id,
                                            _out_ XSIGNUP_ID *trans_signup_id);

#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

#endif /* FEATURE_SYNC_AND_GO */

#endif /* _LPSAPI_SIGNUP_H_ */

