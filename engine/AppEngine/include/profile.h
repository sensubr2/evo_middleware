/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Profile module	                              *
*  File Name           :  profile.h                                       *
*  Author              :  Surendra Singh                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Profile         *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.20  $$Author:   surendras  $$Date:   14 Jun 2007 13:13:28  $ *
*                                                                             *
******************************************************************************/

#ifndef _PROFILE_H_
#define _PROFILE_H_


#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#define BASE_ONS_PROFILE_INDEX          (10000)

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
typedef struct
    _FILTERED_PROFILE_SERVICE_LIST
    {
        UBYTE                   in_use;
        UBYTE                   list_index;
        UBYTE                   list_type;
        UBYTE                   list_sub_type;
        UBYTE                   user_id;
        UBYTE                   filter_count;
        USHORT                  list_size;  /* which gives full size of the list */
        USHORT                  num_valid_service; /* which gives num of valid entry in the list */
        USHORT                  cache_index[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NUM_PROFILE_SERVICES)];
        EPG_SERVICE_LIST_FILTER service_filter[EPGE_MAX_FILTER_COUNT];
    } FILTERED_PROFILE_SERVICE_LIST;
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

/*below callback function poiner is used to notify the status to native layer*/
typedef void (*ViewingTimeStatusClBk)(USHORT status);

/****************Function Exposed from AppEngine Module****************************************/

/*********************************************************************
* Function    : ENGAPIProfileRegisterViewingTimeStatusHandler
*
* Description : Method to register viewing time status callback function,
*
* Parameters  : _in_ ViewingTimeStatusClBk : callback function
*
* Returns     : void
*********************************************************************/
void ENGAPIProfileRegisterViewingTimeStatusHandler(
    _in_ ViewingTimeStatusClBk clbkFunc);


/****************************************************************************
* Function    : ENGAPIProfileGetViewingTimeStatus
*
* Description : Method to get viewing time status
*
* Parameters  :_out_ USHORT *viewing_status
*
* Returns     :STATUS_OK on success, Other STATUS value if an error occurred.
*
******************************************************************************/
STATUS ENGAPIProfileGetViewingTimeStatus(_out_ USHORT *viewing_status);


/****************************************************************************
* Function    : ENGAPIProfileRefreshServiceList
*
* Description : Method to refresh Profile Service List in NVRAM
*
* Parameters  :_in_ LIST_REFRESH_MODE refresh_mode
*
* Returns     :STATUS_OK on success, Other STATUS value if an error occurred.
*
******************************************************************************/
STATUS ENGAPIProfileRefreshServiceList(_in_ LIST_REFRESH_MODE refresh_mode);

/****************************************************************************
* Function    : ENGAPIProfileUpdateAvatarImage
*
* Description : Method to download avatar url image for the profile
*
* Parameters  : _in_ USHORT user_id
*               _in_ UBYTE *avatar_url
*
* Returns     :STATUS_OK on success, Other STATUS value if an error occurred.
*
******************************************************************************/
STATUS ENGAPIProfileUpdateAvatarImage(_in_ USHORT user_id, _in_ UBYTE *avatar_url);

/****************Functions Internal To AppEngine Module****************************************/

/*************************************************************************************
*
*Function Name		:PROFILE_UpdateSettings
*
*Description 		:This function is used to upadate the profile module.
*
*Arguments  		:None.
*
*Returns     		:STATUS_OK on success, Other STATUS value if an error occurred.
*
****************************************************************************************/
STATUS PROFILE_UpdateSettings(void);

/*************************************************************************************
*
*Function Name		:PROFILE_HandleTimeAvailable
*
*Description 		:This function is handle Time arrival in Profile module.
*Arguments  		:None.
*
*Returns     		:STATUS_OK on success, Other STATUS value if an error occurred.
*
****************************************************************************************/

void PROFILE_HandleTimeAvailable(void);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/************************************************************************************
*
* Function      :PROFILE_IsProfileModeActive
*
* Description   :This function is used to check whether profile mode is active or not
*
* Arguments     : None
*
* Returns       :TRUE if profile mode is active and FALSE otherwise
*
**************************************************************************************/

BOOLEAN PROFILE_IsProfileModeActive(void);

/*************************************************************************************
*
*Function Name  :PROFILE_GetServiceListForActiveProfile
*
*Description    :Function to get Profile service list active profile
*
*Arguments      :_out_ DVB_SERVICE_LIST *srv_list
*
*Returns        :STATUS_OK on success, Other STATUS value if an error occurred.
*
****************************************************************************************/
STATUS PROFILE_GetServiceListForActiveProfile(_out_ DVB_SERVICE_LIST *srv_list);

/*************************************************************************************
*
*Function Name  :PROFILE_FindServiceInActiveProfile
*
*Description    :Function to find service in active profile
*
*Arguments      :_in_ LOCATOR *serv_locator
*
* Returns       :BOOLEAN TRUE if service is found in active profile and FALSE if not found
*
****************************************************************************************/
BOOLEAN PROFILE_FindServiceInActiveProfile(_in_ LOCATOR *serv_locator);

/*************************************************************************
*
* Function     :PROFILE_GetFilteredProfileServiceList
*
* Description  :This function gets the filtered profile service list.
*
* Arguments:
*              _in_ EPG_SERVICE_LIST_FILTER *srv_filter
*              _in_ UBYTE filter_count
*              _out_ FILTERED_PROFILE_SERVICE_LIST **profile_serv_list
*
* Returns      :STATUS OK on success,  Other STATUS value if an error occurred.
*
*************************************************************************/
STATUS
    PROFILE_GetFilteredProfileServiceList(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                            _in_ UBYTE filter_count,_out_ FILTERED_PROFILE_SERVICE_LIST **profile_serv_list);

/*************************************************************************
*
* Function     :PROFILE_GetChannelNumberFromServiceIndex
*
* Description  :This function gets the channel number from service index
*
* Arguments:
*              _in_ USHORT service_index
*              _out_ SERVICE_CHANNEL_NUM *channel_num
*              _in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list
*
* Returns      :STATUS OK on success,  Other STATUS value if an error occurred.
*
*************************************************************************/
STATUS
    PROFILE_GetChannelNumberFromServiceIndex(_in_ USHORT service_index , _out_ SERVICE_CHANNEL_NUM *channel_num,
                                                _in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list);

/*************************************************************************
*
* Function     :PROFILE_AddServiceAtIndex
*
* Description  :This function adds a service to the list
*
* Arguments:
*              _in_ LOCATOR *loc, _in_ USHORT service_index
*              _in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list
*              _in_ SERVICE_CHANNEL_NUM channel_number
*
* Returns      :STATUS OK on success,  Other STATUS value if an error occurred.
*
*************************************************************************/
STATUS
    PROFILE_AddServiceAtIndex(_in_ LOCATOR *loc, _in_ USHORT service_index,
                                    _in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list,_in_ SERVICE_CHANNEL_NUM channel_number);

/*************************************************************************
*
* Function     :PROFILE_RemoveServiceAtIndex
*
* Description  :This function removes a service from the list
*
* Arguments:
*              _out_ EPG_SERVICE_INFO *serv_info
*              _in_ USHORT service_index
*              _in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list
*
* Returns      :STATUS OK on success,  Other STATUS value if an error occurred.
*
*************************************************************************/
STATUS
    PROFILE_RemoveServiceAtIndex(_out_ EPG_SERVICE_INFO *serv_info, _in_ USHORT service_index,
                                        _in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list);

/*************************************************************************
*
* Function     :PROFILE_RemoveAllService
*
* Description  :This function removes all services of the list
*
* Arguments:
*              _in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list
*
* Returns      :STATUS OK on success,  Other STATUS value if an error occurred.
*
*************************************************************************/
STATUS
    PROFILE_RemoveAllService(_in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list);

/*************************************************************************
*
* Function     :PROFILE_MoveService
*
* Description  :This function moves a service from one index to another index of the list
*
* Arguments:
*              _in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list
*               _in_ USHORT from_index
*               _in_ USHORT to_index
*
* Returns      :STATUS OK on success,  Other STATUS value if an error occurred.
*
*************************************************************************/
STATUS
    PROFILE_MoveService(_in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list, _in_ USHORT from_index, _in_ USHORT to_index);

/*************************************************************************
*
* Function     :PROFILE_SwapService
*
* Description  :This function swaps two services of the list
*
* Arguments:
*              _in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list
*               _in_ USHORT from_index
*               _in_ USHORT to_index
*
* Returns      :STATUS OK on success,  Other STATUS value if an error occurred.
*
*************************************************************************/
STATUS
    PROFILE_SwapService(_in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list, _in_ USHORT index1, _in_ USHORT index2);

/*************************************************************************
*
* Function     :PROFILE_Rollback
*
* Description  :This function rolls back the changes made to profile service list
*
* Arguments:
*
* Returns      :STATUS OK on success,  Other STATUS value if an error occurred.
*
*************************************************************************/
STATUS
    PROFILE_Rollback(void);

/*************************************************************************
*
* Function     :PROFILE_Commit
*
* Description  :This function commits the changes made to profile service list
*
* Arguments:
*
* Returns      :STATUS OK on success,  Other STATUS value if an error occurred.
*
*************************************************************************/
STATUS
    PROFILE_Commit(void);

/*************************************************************************
*
* Function     :PROFILE_Init
*
* Description  :This function initializes the profile service list data to avoid NVRAM read calls
*
* Arguments:
*
* Returns      :STATUS OK on success,  Other STATUS value if an error occurred.
*
*************************************************************************/
STATUS
    PROFILE_Init(void);

/*************************************************************************
*
* Function     :PROFILE_ResetProfileServiceListToDefault
*
* Description  :This function clears all Profile Service List related NVRAM data and sets to ILLEGAL
*
* Arguments:
*
* Returns      :
*
*************************************************************************/
void PROFILE_ResetProfileServiceListToDefault(void);

/*************************************************************************
*
* Function     :PROFILE_RefreshProfileServiceListOnFTAUpdate
*
* Description  :This function refreshes ONS services in the Profile Service List
*
* Arguments:
*               _out_ NVRAM_PROFILE_SERVICE_LIST* profile_serv_list
*               _in_ USHORT list_index
*               _out_ BOOLEAN *is_refreshed
*
* Returns      :STATUS OK on success,  Other STATUS value if an error occurred.
*
*************************************************************************/
STATUS
    PROFILE_RefreshProfileServiceListOnFTAUpdate(_out_ NVRAM_PROFILE_SERVICE_LIST* profile_serv_list, _out_ BOOLEAN *is_refreshed);

/*************************************************************************
*
* Function     :PROFILE_RebuildONSProfileServiceListForNVRAM
*
* Description  :This function refreshes ONS services in the Profile Service List
*
* Arguments:
*               _in_out_ NVRAM_PROFILE_SERVICE_LIST *profile_serv_list
*               _out_ BOOLEAN *is_rebuilt
*
* Returns      :STATUS OK on success,  Other STATUS value if an error occurred.
*
*************************************************************************/
STATUS
    PROFILE_RebuildONSProfileServiceListForNVRAM(_in_out_ NVRAM_PROFILE_SERVICE_LIST *profile_serv_list, _out_ BOOLEAN *is_rebuilt);

/*************************************************************************
*
* Function     :PROFILE_PutAllServiceLists
*
* Description  :This function puts all the new Profile Service Lists to NVRAM
*
* Arguments:
*               _in_ NVRAM_PROFILE_SERVICE_LIST *profile_serv_list
*
* Returns      :STATUS OK on success,  Other STATUS value if an error occurred.
*
*************************************************************************/
STATUS
    PROFILE_PutAllServiceLists(_in_ NVRAM_PROFILE_SERVICE_LIST *profile_serv_list);

/*************************************************************************
*
* Function      :PROFILE_IsProfileServiceListEnabled
*
* Description   :This function indicates if ProfileServiceList is enabled in client.h
*
* Arguments:
*
* Returns       :TRUE if ProfileServiceList is enabled and FALSE otherwise
*
*************************************************************************/
BOOLEAN
    PROFILE_IsProfileServiceListEnabled( void );


/*************************************************************************
*
* Function      :PROFILE_InitialiseUserInfo
*
* Description   :This function initializes profile service info part of user info
*
* Arguments:
*               _in_ BOOLEAN flush
*               _in_ ULONG source_mask
*
* Returns       :
*
*************************************************************************/
void PROFILE_InitialiseUserInfo(_in_ BOOLEAN flush, _in_ ULONG source_mask);

/************************************************************************/
/* Function Name: PROFILE_CheckIfPseudoChIsInProfileServiceList         */
/*                                                                      */
/* Description  : Function is used to check the given channel number    */
/*                is present in profile service list                    */
/*                                                                      */
/* Parameters   : _in_ SERVICE_CHANNEL_NUM pseudo_ch                    */
/*                _in_ UBYTE fav_user_id                                */
/*                _out_ BOOLEAN *found                                  */
/*                                                                      */
/* Returns      : STATUS  OK      if successful                         */
/*                        ERROR   otherwise                             */
/************************************************************************/

STATUS PROFILE_CheckIfPseudoChIsInProfileServiceList(_in_ SERVICE_CHANNEL_NUM pseudo_ch,
                                                     _in_ UBYTE fav_user_id,
                                                     _out_ BOOLEAN *found);

/****************************************************************************************
*
* Function      :PROFILE_IsProfileServiceListSupported
*
* Description   :This function is used to check whether the given user profile id has
*                memory reference or not
*
* Arguments:
*               _in_ UBYTE fav_user_id
*
* Returns       : TRUE if the user profile id has memory reference and FALSE otherwise
*
******************************************************************************************/

BOOLEAN PROFILE_IsProfileServiceListSupported(_in_ UBYTE fav_user_id);

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

/************************************************************************/
/* Function Name: PROFILE_HandleStatusChange                            */
/*                                                                      */
/* Description  : Function is used to handle viewing time notification  */
/*                                                                      */
/* Parameters   : _in_ UBYTE *payload                                   */
/*                _in_ void* payload                                    */
/*                                                                      */
/* Returns      : STATUS  OK      if successful                         */
/*                        ERROR   otherwise                             */
/************************************************************************/
STATUS PROFILE_HandleStatusChange(_in_ ULONG event, _in_ void* payload);

/************************************************************************/
/* Function Name: PROFILE_EventHandler                                  */
/*                                                                      */
/* Description  : Handles the event specific to profile                 */
/*                                                                      */
/* Parameters   : _in_ UBYTE event                                      */
/*                _in_ void  *payload                                   */
/*                                                                      */
/* Returns      : STATUS  OK      if successful                         */
/*                        ERROR   otherwise                             */
/************************************************************************/
STATUS PROFILE_EventHandler(_in_ ULONG event, _in_ void *payload);

/************************************************************************/
/* Function Name: PROFILE_DeleteAvatarImage                             */
/*                                                                      */
/* Description  : Delete the avatar image                               */
/*                                                                      */
/* Parameters   : _in_ UBYTE *avatar_filename                           */
/*                                                                      */
/* Returns      : STATUS  OK      if successful                         */
/*                        ERROR   otherwise                             */
/************************************************************************/
STATUS PROFILE_DeleteAvatarImage(_in_ UBYTE *avatar_filename);
#endif

