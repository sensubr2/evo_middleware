/*****************************************************************************
*  Copyright (c) 2000 - 2002 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Series
*  Task/Module Name    :
*  File Name           :    xsignup.h
*  Author              :    Ruchid
*  Creation Date       :
*  Description         :    Initial Version
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   dipankard  $$Date:   Jun 05 2007 00:45:38  $
*
******************************************************************************/

#ifndef XSIGNUP_H_INCLUDED
#define XSIGNUP_H_INCLUDED

/*************************************************************************/
/* Function:     ENGAPISignupCreateSignupProperties                      */
/*                                                                       */
/* Description:  Create the sign-up property                             */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful retrieval,            */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ LOCATOR *locator                                    */
/*              _out_ XTV_SIGNUP_PROP *signup_prop                       */
/*************************************************************************/
XSTATUS
    ENGAPISignupCreateSignupProperties( _in_ LOCATOR *locator, _out_ XTV_SIGNUP_PROP *signup_prop );

/*************************************************************************/
/* Function:     ENGAPIXtvSignupCreateSignupIdListCache                  */
/*                                                                       */
/* Description:  Create the sign-up id list cache                        */
/*                                                                       */

/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful retrieval,            */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _out_ ULONG *num_of_signup                               */
/*              _in_ XTV_COLLECTION_LIST_FILTER collection_filter        */
/*************************************************************************/
XSTATUS ENGAPIXtvSignupCreateSignupIdListCache(_in_ XTV_COLLECTION_FILTER *collection_filter,
                                    _in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter,
                                    _out_ ULONG *num_of_signup);

/*************************************************************************/
/* Function:     ENGAPIXtvSeriesGetSignupIdListCache                     */
/*                                                                       */
/* Description:  Get the sign-up id list cache                           */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful retrieval,            */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _out_ XSIGNUP_ID **xsignup_id                            */
/*                                                                       */
/*              _in_ XTV_COLLECTION_TYPE collection_type                 */
/*************************************************************************/
XSTATUS
    ENGAPIXtvSignupGetSignupIdListCache(_out_ XSIGNUP_ID **xsignup_id, _in_ XTV_COLLECTION_TYPE collection_type);

/*************************************************************************/
/* Function:     ENGAPIXtvSignupDestorySignupIdListCache                 */
/*                                                                       */
/* Description:  Destroy the sign up list cache                          */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK                                       */
/*                                                                       */
/* Parameters:                                                           */
/*              __in_ XTV_COLLECTION_TYPE collection_type                */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPIXtvSignupDestorySignupIdListCache(_in_ XTV_COLLECTION_TYPE collection_type);

/*************************************************************************/
/* Function:     ENGAPIXtvSignupSetPropNumber                            */
/*                                                                       */
/* Description:  Set the series properties                               */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful set,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ XSIGNUP_ID signup_id,                               */
/*              _in_ XTV_COLLECTION_PROP_MASK prop_mask,                 */
/*              _in_ ULONG val                                           */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPIXtvSignupSetPropNumber(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_type, _in_ XTV_COLLECTION_PROP_MASK prop_mask, _in_ ULONG val);

/*************************************************************************/
/* Function:     ENGAPIXtvSignupGetPropNumber                            */
/*                                                                       */
/* Description:  Get the series properties                               */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ XSIGNUP_ID signup_id,                               */
/*              _in_ XTV_COLLECTION_PROP_MASK prop_mask,                 */
/*              _out_ ULONG val                                          */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPIXtvSignupGetPropNumber(_in_ XSIGNUP_ID signup_id, _in_ XTV_COLLECTION_TYPE collection_type, _in_ XTV_COLLECTION_PROP_MASK prop_mask, _out_ ULONG *val);

/*************************************************************************/
/* Function:     ENGAPIXtvSignupGetBooleanProperty                       */
/*                                                                       */
/* Description:  Get the series properties                               */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ XSIGNUP_ID signup_id,                               */
/*              _in_ XTV_COLLECTION_PROP_MASK prop_mask,                 */
/*              _out_ XBOOL*  val                                        */
/*                                                                       */
/*************************************************************************/
XSTATUS ENGAPIXtvSignupGetBooleanProperty(_in_ XSIGNUP_ID signup_id,
                                     _in_ XTV_COLLECTION_TYPE collection_type,
                                     _in_ XTV_COLLECTION_PROP_MASK prop_mask,
                                     _out_ XBOOL *val);
/*************************************************************************/
/* Function:     ENGAPIXtvSignupGetSignupIdFromXtvLocator                */
/*                                                                       */
/* Description:  Get the sign up id from the XTVEventLocator             */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ LOCATOR *xtv_event_locator,                         */
/*              _out_ XSIGNUP_ID *signup_id                              */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPIXtvSignupGetSignupIdFromXtvLocator(_in_ LOCATOR * xtv_event_locator, _out_ XSIGNUP_ID * signup_id);

/*************************************************************************/
/* Function:     ENGAPISignupProcessSignupAction                         */
/*                                                                       */
/* Description:  Set the signup property                                 */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ XTV_SIGNUP_PROP *signup_prop,                       */
/*              _out_ XSIGNUP_HANDLE *signup_handle                      */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPISignupProcessSignupAction(_in_ XTV_SIGNUP_PROP *signup_prop, _in_ XSIGNUP_HANDLE signup_handle);
/*************************************************************************/
/* Function:     ENGAPISignupValidateSignup                              */
/*                                                                       */
/* Description:  Validate the signup                                     */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*             _in_ XTV_SIGNUP_PROP *signup_prop,                        */
/*             _out_ XSIGNUP_HANDLE *signup_handle                       */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPISignupValidateSignup(_in_ XTV_SIGNUP_PROP *signup_prop, _out_ XSIGNUP_HANDLE *signup_handle);

/*************************************************************************/
/* Function:     ENGAPIXtvSignupGetManualRecordFrequency                 */
/*                                                                       */
/* Description:  Gets the manualRecord frequency value                   */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/* Parameters:                                                           */
/*             _in_ XSIGNUP_ID signup_id,                                */
/*             _out_ XULONG  *manual_record_frequency                    */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPIXtvSignupGetManualRecordFrequency(_in_ XSIGNUP_ID signup_id,_out_ XULONG* manual_record_frequency);


/*************************************************************************/
/* Function:     ENGAPIXtvSignupGetGroupName                             */
/*                                                                       */
/* Description:  Get the series name                                     */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ XSIGNUP_ID signup_id,                               */
/*              _in_ XTV_COLLECTION_TYPE collection_tpe                  */
/*              _out_ XSTRING series_name                                */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPIXtvSignupGetGroupName(_in_ XSIGNUP_ID signup_id,_in_ XTV_COLLECTION_TYPE collection_tpe,_out_ XSTRING series_name);

/*************************************************************************/
/* Function:     ENGAPIXtvSignupSetGroupName                             */
/*                                                                       */
/* Description:  Set the series name                                     */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful set,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ XSIGNUP_ID signup_id,                               */
/*              _in_ XTV_COLLECTION_TYPE collection_tpe                  */
/*              _in_ XSTRING series_name                                 */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPIXtvSignupSetGroupName(_in_ XSIGNUP_ID signup_id,_in_ XTV_COLLECTION_TYPE collection_tpe, _in_ XSTRING series_name);


/*************************************************************************/
/* Function:     ENGAPIXtvSignupIsEventPartOfCollection                          */
/*                                                                       */
/* Description:  Check whether the event has booked or not     */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              BOOLEAN true if the event booked, false      */
/*              otherwise.                                               */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ LOCATOR *event_loc,                                 */
/*              _in_out_ XTV_COLLECTION_INFO *xtv_collection_info               */
/*                                                                       */
/*************************************************************************/
BOOLEAN
    ENGAPIXtvSignupIsEventPartOfCollection(_in_ LOCATOR *event_loc, _in_out_ XTV_COLLECTION_INFO *xtv_collection_info);


/*************************************************************************/
/* Function:     ENGAPIXtvSignupGetCollectionInfo                        */
/*                                                                       */
/* Description:  Get the entire collection information                       */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful retrieval,            */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_out_ XTV_COLLECTION_INFO *collection_info            */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPIXtvSignupGetCollectionInfo(_in_out_ XTV_COLLECTION_INFO *collection_info);

/*************************************************************************/
/* Function:     XTVSIGNUP_Handler                                       */
/*                                                                       */
/* Description:  Once application task gets the notification from XSIGNUP*/
/*               that signup DB is ready, we internally post an event to */
/*               us to handle this event. This is to avoid process       */
/*               appengine code in XTV task context                      */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ XULONG event,                                       */
/*              _out_ void *payload                                      */
/*                                                                       */
/*************************************************************************/
STATUS
    XTVSIGNUP_Handler(_in_ XULONG event, _in_ void * payload);

/* Basic catalog view operations */
/*************************************************************************/
/* Function:     ENGAPIXtvSignupGetManualRecordServiceLocator            */
/*                                                                       */
/* Description:  Gets the manualRecord service locator from CRID         */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful get,                  */
/*              XSTATUS_ERROR otherwise                                  */
/* Parameters:                                                           */
/*             _in_ XSIGNUP_ID signup_id,                                */
/*             _out_ LOCATOR  *service locator                           */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPIXtvSignupGetManualRecordServiceLocator(_in_ XSIGNUP_ID signup_id,_out_ LOCATOR* srv_loc);

/*************************************************************************/
/* Function:     ENGAPIXtvSignupGetCollectionInfoFromCache               */
/*                                                                       */
/* Description:  Get the Collection Info from Cache                      */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful retrieval,            */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ ULONG sign_up_id                                    */
/*              _in_ ULONG max_sign_up_id                                */
/*              _out_ XTV_COLLECTION_INFO *collection_info               */
/*                                                                       */

XSTATUS ENGAPIXtvSignupGetCollectionInfoFromCache(_in_ ULONG sign_up_id,
                _in_ USHORT end_index, _out_ XTV_COLLECTION_INFO *collection_info);

/*************************************************************************/
/* Function:     ENGAPIXtvSignupCheckGroupNameSignalingUsed               */
/*                                                                       */
/* Description:  Check if Group Name Signaling is Used for collection name */
/*                                                                       */
/* Returns:                                                              */
/*                                                                      */
/*                                                                      */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_ID signup_id                                    */
/*              _in_ XTV_COLLECTION_TYPE collection_tpe                  */
/*              _out_ XBOOL *is_used                                    */
/*                                                                       */
XSTATUS
    ENGAPIXtvSignupCheckGroupNameSignalingUsed(_in_ XSIGNUP_ID signup_id,
        _in_ XTV_COLLECTION_TYPE collection_tpe, _out_ XBOOL *is_used);

/*************************************************************************/
/* Function: ENGAPIXtvSignupExtractGroupNameFromUTF8EncodedString        */
/*                                                                       */
/* Description: Function to extract group name from the input string     */
/*                                                                       */
/* Returns: XSTATUS_OK                                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_  XUCHAR* event_name_string,                         */
/*              _out_ XUCHAR* group_name                                 */
/*************************************************************************/
XSTATUS ENGAPIXtvSignupExtractGroupNameFromUTF8EncodedString(
                                        _in_ XUCHAR* event_name_string,
                                        _out_ XUCHAR* group_name);

/*************************************************************************/
/* Function: ENGAPIXtvSignupExtractChapterNumberFromUTF8EncodedString    */
/*                                                                       */
/* Description: Function to extract chapter number from the input string */
/*                                                                       */
/* Returns: XSTATUS_OK                                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_  XUCHAR* event_name_string,                         */
/*              _out_ XUCHAR* chapter_number                             */
/*************************************************************************/
XSTATUS ENGAPIXtvSignupExtractChapterNumberFromUTF8EncodedString(
                                        _in_ XUCHAR* event_name_string,
                                        _out_ XUCHAR* chapter_number);

/*************************************************************************/
/* Function: ENGAPIXtvSignupExtractEpisodeNameFromUTF8EncodedString      */
/*                                                                       */
/* Description: Function to extract episode name from the input string   */
/*                                                                       */
/* Returns: XSTATUS_OK                                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_  XUCHAR* event_name_string,                         */
/*              _out_ XUCHAR* episode_name                               */
/*************************************************************************/
XSTATUS ENGAPIXtvSignupExtractEpisodeNameFromUTF8EncodedString(
                                        _in_ XUCHAR* event_name_string,
                                        _out_ XUCHAR* episode_name);


/*************************************************************************/
/* Function: ENGAPIXtvSignupGetCollectionInfoSecondaryProperties      */
/*                                                                       */
/* Description: Function to fetch secondary properties of Collection Info, like   */
/*                   Service Locator, Record Start Time & Record duration */
/*                                                                       */
/* Returns:     XSTATUS_OK - If secondary properties are read successfully  */
/*                  XSTATUS_ERROR - otherwise            */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_out_ XTV_COLLECTION_INFO  */
/*                                _in_ collection_info with mandatory input params signup_id & collection_type. */
/*                                _out_ collection_info filled with Secondary Properties                */
/*************************************************************************/
XSTATUS ENGAPIXtvSignupGetCollectionInfoSecondaryProperties(_in_out_ XTV_COLLECTION_INFO *collection_info);


/******************************************************************************
* Function Name : XTVSIGNUP_GetGroupIdFromSignupId
* Description   : Function to get the group id from the given signup id.
*
* Parameters    : _in_ XSIGNUP_ID signup_id
*                           Sign up id from which the group id is requested.
*                 _in_ XTV_COLLECTION_TYPE collection_type
*                           collection type of the sign up.
*                 _out_ ULONG* group_id
*                           Group id of the given signup id..
*
* Returns       : STATUS - OK if success, ERROR - otherwise
******************************************************************************/
STATUS XTVSIGNUP_GetGroupIdFromSignupId(_in_ XSIGNUP_ID signup_id,
                                        _in_ XTV_COLLECTION_TYPE collection_type,
                                        _out_ ULONG* group_id);

/*************************************************************************/
/* Function: XTVSIGNUP_IsSignupFound                                     */
/*                                                                       */
/* Description: Check if the given signup id already in Signup DBs of    */
/*              XPUSH & Remaining All                                    */
/*                                                                       */
/* Returns: XTRUE if found else XFALSE                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              XSIGNUP_ID signup_id                                     */
/*              _out_ XTV_COLLECTION_TYPE *collection_type               */
/*                                                                       */
/*************************************************************************/
XBOOL XTVSIGNUP_IsSignupFound(_in_ XSIGNUP_ID signup_id,
                              _out_ XTV_COLLECTION_TYPE *collection_type);

/*************************************************************************/
/* Function:     XTVSIGNUP_GetSignupHandleFromXtvLocator                 */
/*                                                                       */
/* Description:  Get the signup handle from the xtv locator              */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On success ,                        */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ LOCATOR *xtv_event_locator,                         */
/*              _in_out_ XTV_COLLECTION_TYPE collection_tpe              */
/*             _out_ XSIGNUP_HANDLE *signup_handle                       */
/*************************************************************************/
XSTATUS XTVSIGNUP_GetSignupHandleFromXtvLocator(_in_ LOCATOR *xtv_event_locator,
                                                _in_out_ XTV_COLLECTION_TYPE *collection_type,
                                                _out_ XSIGNUP_HANDLE *signup_handle);

#ifdef FEATURE_SYNC_AND_GO
/*************************************************************************/
/* Function:     ENGAPIXtvSignupAddTranscode                             */
/*                                                                       */
/* Description: Add the given profiles to the transcode signup.          */
/* Also signup itself marked as transcode, if it is already not marked   */
/* as transcode signup                                                   */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On success ,                        */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters :                                                          */
/* param[in] signup_id           : Id of the signup to mark as transcode */
/* param[in] transcode_profileIDs: Array of profileIds to book for       */
/*                                 transcode                             */
/* param[in] no_of_profiles      : Number of profiles                    */
/* param[in] collection_type     : collection type                       */
/* param[in] action              : Future use:                           */
/*                                  1) Book only future events for       */
/*                                     transcode                         */
/*                                  2) Book future and past recorded     */
/*                                     events also for transcode         */
/*************************************************************************/
XSTATUS ENGAPIXtvSignupAddTranscode ( _in_ XSIGNUP_ID signup_id,
                                      _in_ XULONG* transcode_profileIDs,
                                      _in_ XUSHORT no_of_profiles,
                                      _in_ XTV_COLLECTION_TYPE collection_type,
                                      _in_ E_XSIGNUP_ADD_ACTION action);

/*************************************************************************/
/* Function:     ENGAPIXtvSignupDeleteTranscode                          */
/*                                                                       */
/* Description: Delete the given profies from the transcode signup and   */
/*  transcode signup.                                                    */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On success ,                        */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters :                                                          */
/* param[in] signup_id           : Id of the signup to mark as transcode */
/* param[in] transcode_profileIDs: Array of profileIds to book for       */
/*                                 transcode                             */
/* param[in] no_of_profiles      : Number of profiles                    */
/* param[in] collection_type     : collection type                       */
/* param[in] cancel_option       : Retain eposides or not                */
/*************************************************************************/
XSTATUS ENGAPIXtvSignupDeleteTranscode ( _in_ XSIGNUP_ID signup_id,
                                         _in_ XULONG* transcode_profileIDs,
                                         _in_ XUSHORT no_of_profiles,
                                         _in_ XTV_COLLECTION_TYPE collection_type,
                                         _in_ XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option);
#endif /* FEATURE_SYNC_AND_GO */

/*************************************************************************/
/* Function:     ENGAPIXtvSignupIsGroupLocked                            */
/*                                                                       */
/* Description: This API will tell whether the group is locked or not    */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On success ,                        */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters :                                                          */
/* param[in] locator             : Locator of the group event            */
/* param[in] group type          : series based grouping or signup based */
/*                                                                       */
/* param[out] is_locked          : Locked or not                         */
/*************************************************************************/
XSTATUS ENGAPIXtvSignupIsGroupLocked(_in_ LOCATOR *locator, _in_ USHORT groupType,
    _out_ BOOLEAN *is_locked);

#endif

