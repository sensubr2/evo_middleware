/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y		C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name 	   :  NDS Core EPG Engine
*  Task/Module Name    :  Interface to EPG Engine used by the package
*						  EPGEngine in the microchai Java VM
*  File Name		   :  Favourites.h
*  Author			   :  LatishG
*  Originated		   :
*
*  Description		   :  application interface to the favourite channel management
*					   :  module
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   baskara  $$Date:   Jul 02 2007 15:02:40  $
*
******************************************************************************/

#ifndef FAVOURITES_INCLUDED
#define FAVOURITES_INCLUDED

#include "service_common.h"

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif


/*
This is the value held by a Favourite channel's array if the particular index is
empty.
*/
#ifndef ILLEGAL_CHANNEL_NUMBER
    #define ILLEGAL_CHANNEL_NUMBER			(0xfffe)
#endif

#define ALL_USER_ID					(0xfd)

#define USER_NAME							"USER"

/*
This is the value held by a Favourite User's array if the particular index is
empty.
*/
#define ILLEGAL_USER_ID 				(0xfe)

#define BASE_ONS_FAV_INDEX			(10000)

typedef enum _FAVOURITES_FILTER
{
    FAVOURITES_LIST =   1,
	FAVOURITES_LIST_UNIQUE,
    FAVOURITES_ALL

} FAVOURITES_FILTER;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

typedef struct _FAVOURITE_SLOTS
{
    USHORT  no_of_favourite;
	USHORT  slots[EPGE_NV_MAX_FAV_SERVICES];
} FAVOURITE_SLOTS;

typedef struct
    _FILTERED_FAVOURITE_LIST
    {
        UBYTE                   in_use;
        UBYTE                   list_index;
        UBYTE                   list_type;
        UBYTE                   list_sub_type;
        UBYTE                   user_id;
        UBYTE                   filter_count;
        USHORT                  list_size;  /* which gives full size of the list */
        USHORT                  num_valid_service; /* which gives num of valid entry in the list */
        USHORT                  mark_cache_index[EPGE_NV_MAX_FAV_SERVICES];
        EPG_SERVICE_LIST_FILTER service_filter[EPGE_MAX_FILTER_COUNT];
    } FILTERED_FAVOURITE_LIST;

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

/* User Service List Source Type */
typedef enum _USER_SERVICE_LIST_SOURCE_TYPE
{
    USER_SERVICE_LIST_SOURCE_TYPE_BLOCKED = 1,
    USER_SERVICE_LIST_SOURCE_TYPE_FAVOURITE = 2,
    USER_SERVICE_LIST_SOURCE_TYPE_PROFILE_SERVICE = 3
#ifdef FEATURE_SKIPPED_SERVICE
    , USER_SERVICE_LIST_SOURCE_TYPE_SKIPPED_SERVICE =  5
#endif /* FEATURE_SKIPPED_SERVICE */
} USER_SERVICE_LIST_SOURCE_TYPE;


/* Favourite List refresh Mode */
typedef enum _LIST_REFRESH_MODE
{
    LIST_REFRESH_ON_BROADCASTER_SERVICES_UPDATE,
    LIST_REFRESH_ON_FTA_UPDATE,
    LIST_REFRESH_ON_PROFILE_SERVICE_UPDATE
#ifdef FEATURE_SKIPPED_SERVICE
    , LIST_REFRESH_ON_SKIPPED_SERVICE_UPDATE
#endif /* FEATURE_SKIPPED_SERVICE */
} LIST_REFRESH_MODE;

/* Function prototypes */

/****************External Functions Exposed ******************************/

/**************************************************************************/
/* Function:	 ENGAPIFavouritesMaxNumOfFavServices					  */
/*																		  */
/* Description:  Get the maximum number of favourite services can be added*/
/*				 by user												  */
/* Returns: 															  */
/*		USHORT	size of the favourite users 							  */
/*																		  */
/* Parameters:	NONE													  */
/**************************************************************************/
USHORT
	ENGAPIFavouritesUserMaxNumOfFavServices (void);

/**************************************************************************/
/* Function:	 ENGAPIFavouritesMaxNumOfFavServices				  	  */
/*																		  */
/* Description:  Get the total number of favourites services 			  */
/* Returns: 															  */
/*		USHORT	size of the favourite users 							  */
/*																		  */
/* Parameters:	None													  */
/**************************************************************************/
USHORT
	ENGAPIFavouritesMaxNumOfFavServices (void);

/**************************************************************************/
/* Function:	 ENGAPIFavouritesGetListSize     						  */
/*																		  */
/* Description:  Get the num of the favourite channels set by the user    */
/*                  based on the userID and the filter                    */
/* Returns:																  */
/*			USHORT	i.e., the number favourite channels in the   list	  */
/*																		  */
/* Parameters:	NONE													  */
/**************************************************************************/
USHORT
	ENGAPIFavouritesGetListSize(_in_ USHORT userID, _in_ USHORT filter);

/**************************************************************************/
/* Function:	 ENGAPIFavouritesCopyServiceList    					  */
/*																		  */
/* Description:  Copies the fav service channel from one user to the other*/
/* Returns: 															  */
/*		USHORT	size of the favourite users 							  */
/*																		  */
/* Parameters:	USHORT IN indexFrom,									  */
/*				USHORT IN indexTo										  */
/**************************************************************************/
STATUS
	ENGAPIFavouritesCopyServiceList (_in_ USHORT indexFrom, _in_ USHORT indexTo);

/**************************************************************************/
/* Function:	 ENGAPIFavouritesMaxNumOfUsers						      */
/*																		  */
/* Description:  Get the num of the favourite users 					  */
/* Returns: 															  */
/*		USHORT	size of the favourite users 							  */
/*																		  */
/* Parameters:	NONE													  */
/**************************************************************************/
USHORT
	ENGAPIFavouritesMaxNumOfUsers(void);

/**************************************************************************/
/* Function:	 ENGAPIFavouritesIsFavourite							  */
/*																		  */
/* Description:  Determine whether the ORIGINAL channel represented by	  */
/*				 pseudoChan is in favourite channels list or not		  */
/* Returns: 															  */
/*		TRUE	If the channel is in the favourites list				  */
/*		FALSE	  otherwise 											  */
/*																		  */
/* Parameters:															  */
/*		USHORT	IN	 Pseudo channel number of the channel to be removed  */
/*		USHORT  IN	 UserID in which the pseudo channel is to be checked  */
/**************************************************************************/
BOOLEAN
	ENGAPIFavouritesIsFavourite	(_in_ USHORT pseudoChannel, _in_ USHORT favUserID);

/**************************************************************************/
/* Function:	 ENGAPIFavouritesGetUserIdOfFavCh						  */
/*																		  */
/* Description:  Determine whether the ORIGINAL channel represented by	  */
/*				 pseudoChan is in favourite channels list or not and 	  */
/*				 return that userID										  */
/* Returns: 															  */
/*		USHORT	 If the channel is in the favourites list of the userID	  */
/*				 return the userID or illegal user ID					  */
/*																		  */
/* Parameters:															  */
/*		USHORT	IN	 Pseudo channel number of the channel to be checked   */
/**************************************************************************/
USHORT
	ENGAPIFavouritesGetUserIdOfFavCh(_in_ USHORT pseudoChannel);

/**************************************************************************/
/* Function:	 ENGAPIFavouritesSetFavouriteServiceList				  */
/*																		  */
/* Description: Sets the service channel as favourite for the given user  */
/*																		  */
/* Parameters:															  */
/*				 USHORT IN channelNum,									  */
/*				 USHORT IN index										  */
/*				 USHORT IN userID										  */
/**************************************************************************/
STATUS
	ENGAPIFavouritesSetFavouriteServiceList(_in_ USHORT userID,
		_in_ FAV_SERVICE *fav_service_array, _in_ USHORT length);

/**************************************************************************/
/* Function:	 ENGAPIFavouritesGetFavouriteServiceList				  */
/*																		  */
/* Description:  Gets the Favourite service channel list from NVRAM 	  */
/*																		  */
/* Parameters:															  */
/*				 USHORT IN userID,									      */
/*				 LONG [] IN channelNum									  */
/*				 USHORT IN size										      */
/*				 USHORT IN filter									      */
/**************************************************************************/
STATUS
	ENGAPIFavouritesGetFavouriteServiceList (_in_ USHORT userID,
		_out_ FAV_SERVICE *fav_service_array, _in_ USHORT filter);

/**************************************************************************/
/* Function:     ENGAPIFavouritesRefreshFavouriteServiceList              */
/*                                                                        */
/* Description:  Refreshes the Favourite service list in NVRAM            */
/*                                                                        */
/* Parameters:                                                            */
/*             LIST_REFRESH_MODE IN refresh_mode                */
/*             BOOLEAN IN defragment                                      */
/*             NOTE: Defragment is supported only if FAV LCN supported    */
/**************************************************************************/
STATUS
    ENGAPIFavouritesRefreshFavouriteServiceList (
        _in_ LIST_REFRESH_MODE refresh_mode,_in_ BOOLEAN defragment);

/**************************************************************************/
/* Function:	 ENGAPIFavouritesGetUserListCache						  */
/*																		  */
/* Description:  gets the list of userids for the given favourite		  */
/*				 channel												  */
/*				 										  */
/* Returns: 															  */
/*			 status code                                                                                          */
/*																		  */
/* Parameters:															  */
/*		SERVICE_CHANNEL_NUM	IN	 Pseudo channel number of the channel to be checked   */
/*		ULONG* 	OUT	 pointer to list of favouriteUsers for the serviceChannel Number */
/*		ULONG* 	OUT	 number of favourite users for the serviceChannel     */
/**************************************************************************/
STATUS
 ENGAPIFavouritesGetUserListCache(_in_ SERVICE_CHANNEL_NUM serviceChannelNum , _out_ USHORT *user_list, _out_ USHORT *user_list_size);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/*************************************************************************/
/* Function:     ENGAPIFavouritesAddServiceToFavourite                   */
/*                                                                       */
/* Description:  Add Service To Favourite list                           */
/*                                                                       */
/*                                                                       */
/* Returns: STATUS                                                       */
/*                returns OK if find the User id else ERROR              */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ LOCATOR *loc                                        */
/*              _in_  ULONG fav_user_id_mask                             */
/*************************************************************************/
STATUS
    ENGAPIFavouritesAddServiceToFavourite(_in_ LOCATOR *loc, _in_  ULONG fav_user_id_mask );
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

/****************Functions Internal To AppEngine **************************/

/**************************************************************************/
/* Function:	 FAVOURITES_GetNumOfFavCh								  */
/*																		  */
/* Description:  Get the num of the favourite channels set by the user    */
/* Returns:																  */
/*		USHORT	size of the favourite channels list	in use				  */
/*				i.e., the number favourite channels added to list		  */
/*																		  */
/* Parameters:	NONE													  */
/**************************************************************************/
STATUS
	FAVOURITES_GetNumOfFavCh(_in_ USHORT userID, _in_ USHORT filterType,_out_ USHORT* num_fav_ch);

/*************************************************************************/
/* Function:	 FAVOURITES_InitGlobals									 */
/*																		 */
/* Description:  Function To Initialize Unitialized global variable		 */
/* Returns: 															 */
/*				VOID													 */
/*																		 */
/* Parameters:															 */
/*				VOID													 */
/*************************************************************************/
void FAVOURITES_InitGlobals(void);

/*************************************************************************/
/* Function:	 FAVOURITES_ResetFavouritesToDefault					 */
/*																		 */
/* Description:  Set all the elements of fav channel array of NVRAM 	 */
/*				 to ILLEGAL_CHANNEL_NUMBER								 */
/* Returns: 															 */
/*				VOID													 */
/*																		 */
/* Parameters:															 */
/*				VOID													 */
/*************************************************************************/
void
	FAVOURITES_ResetFavouritesToDefault(void);


/*************************************************************************/
/* Function:	 ENGAPIFavouritesGetServiceListCache					 */
/*																		 */
/* Description:  Gets the favourite list which consists of psuedo		 */
/*				channels depending on user Id and convert it into        */
/*				service list structure									 */
/* Returns: 															 */
/*				status code												 */
/*																		 */
/* Parameters:															 */
/*				USHORT userID as input									 */
/*				 DVB_SERVICE_LIST srv_list 	as output 					 */
/*************************************************************************/
STATUS ENGAPIFavouritesGetServiceListCache(_in_ USHORT userID, _out_ DVB_SERVICE_LIST *srv_list, USHORT list_size);

#ifndef ENABLE_SERVICE_DB_MANAGER
/*************************************************************************/
/* Function:     FAVOURITES_RefreshFavListOnFTAUpdate                   */
/*                                                                       */
/* Description:  Rebuild the complete favourite service by  on           */
/*              FTA update                                               */
/*                                                                       */
/*************************************************************************/
STATUS FAVOURITES_RefreshFavListOnFTAUpdate(NVRAM_FAVORITE_CHANNEL* favourite_list, BOOLEAN *is_refreshed);

/*************************************************************************/
/* Function:     FAVOURITES_RebuildONSFavListForNVRAM                    */
/*                                                                       */
/* Description: Rebuild the complete Other networks service by  reading  */
/*              favourites from NVRAM                                    */
/*************************************************************************/
STATUS FAVOURITES_RebuildONSFavListForNVRAM(NVRAM_FAVORITE_CHANNEL *favourite_list, BOOLEAN *is_rebuilt);
#endif /* ENABLE_SERVICE_DB_MANAGER */

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/*************************************************************************/
/* Function:     FAVOURITES_GetUserIDFromFavouriteUserIDMask             */
/*                                                                       */
/* Description:  Maps the user ID mask to the correct User ID value      */
/*                                                                       */
/*                                                                       */
/* Returns: STATUS                                                       */
/*                returns OK if find the User id else ERROR              */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ ULONG fav_user_id_mask                              */
/*              _out_ UBYTE *user_id                                     */
/*************************************************************************/
STATUS
    FAVOURITES_GetUserIDFromFavouriteUserIDMask(_in_ ULONG fav_user_id_mask, _out_ UBYTE *user_id);

/*************************************************************************/
/* Function:     FAVOURITES_GetFilteredFavouriteServiceList              */
/*                                                                       */
/* Description:  get the filtered favourite list                         */
/*                                                                       */
/*                                                                       */
/* Returns              : STATUS     OK  if success full otherwise       */
/*                        returns ERROR                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ EPG_SERVICE_LIST_FILTER *srv_filter                 */
/*              _in_ UBYTE filter_count                                  */
/*              _out_ FILTERED_FAVOURITE_LIST **fav_serv_list            */
/*                                                                       */
/*************************************************************************/
STATUS
    FAVOURITES_GetFilteredFavouriteServiceList(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                            _in_ UBYTE filter_count,_out_ FILTERED_FAVOURITE_LIST **fav_serv_list);

/*************************************************************************/
/* Function:     FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex     */
/*                                                                       */
/* Description:  get the channel number from service index               */
/*                                                                       */
/*                                                                       */
/* Returns              : STATUS     OK  if success full otherwise       */
/*                        returns ERROR                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ service_index                                       */
/*              _out_ SERVICE_CHANNEL_NUM *channel_num                   */
/*              _out_ UBYTE *user_id                                     */
/*                                                                       */
/*************************************************************************/
STATUS FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(_in_ USHORT service_index ,
        _out_ SERVICE_CHANNEL_NUM *channel_num, _out_ UBYTE *user_id);

/*************************************************************************/
/* Function:     FAVOURITES_AddServiceAtIndex                            */
/*                                                                       */
/* Description:  Function Add Service At Index                           */
/*                                                                       */
/*                                                                       */
/* Returns              : STATUS     OK  if success full otherwise       */
/*                        returns ERROR                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ LOCATOR *loc                                        */
/*              _in_ USHORT service_index                                */
/*              _in_ FILTERED_FAVOURITE_LIST *fav_serv_list              */
/*              _in_ SERVICE_CHANNEL_NUM channel_number                  */
/*************************************************************************/
STATUS
    FAVOURITES_AddServiceAtIndex(_in_ LOCATOR *loc, _in_ USHORT service_index,
                                    _in_ FILTERED_FAVOURITE_LIST *fav_serv_list, _in_ SERVICE_CHANNEL_NUM channel_number);


/*************************************************************************/
/* Function:     FAVOURITES_SetServiceAtIndex                            */
/*                                                                       */
/* Description: Set the service at given index in respective favourite   */
/*              list and return the element previously at                */
/*              the specified position.                                  */
/*                                                                       */
/*                                                                       */
/* Returns              : STATUS     OK  if success full otherwise       */
/*                                  ERROR if failure                     */
/*                                                                       */
/*************************************************************************/

STATUS FAVOURITES_SetServiceAtIndex(_in_ LOCATOR *loc, _in_ USHORT service_index,
            _in_ FILTERED_FAVOURITE_LIST *fav_serv_list, _in_ SERVICE_CHANNEL_NUM channel_number,
            _out_ EPG_SERVICE_INFO *serv_info);

/************************************************************************/
/* Function: FAVOURITES_RemoveServiceAtIndex                            */
/*                                                                      */
/* Description          : Function remove the service At given Index    */
/*                                                                      */
/*                                                                      */
/* Returns              : STATUS     OK  if success full otherwise      */
/*                        returns ERROR                                 */
/*                                                                      */
/* Parameters           : _out_ EPG_SERVICE_INFO *serv_info             */
/*                       _in_ USHORT service_index                      */
/*                      _in_ FILTERED_FAVOURITE_LIST *fav_serv_list     */
/*                                                                      */
/************************************************************************/
STATUS
    FAVOURITES_RemoveServiceAtIndex(_out_ EPG_SERVICE_INFO *serv_info, _in_ USHORT service_index,
                                        _in_ FILTERED_FAVOURITE_LIST *fav_serv_list);

/************************************************************************/
/* Function: FAVOURITES_RemoveServices                                  */
/*                                                                      */
/* Description: Function Remove All Service                             */
/*                                                                      */
/*                                                                      */
/* Returns: STATUS OK if success full otherwise returns ERROR           */
/*                                                                      */
/* Parameters: _in_ FILTERED_FAVOURITE_LIST *fav_serv_list              */
/*             _in_ UBYTE remove_type                                   */
/*             _out_ USHORT *num_removed_services                       */
/************************************************************************/
STATUS FAVOURITES_RemoveServices(_in_ FILTERED_FAVOURITE_LIST *fav_serv_list,
    _in_ UBYTE remove_type, _out_ USHORT *num_removed_services);

/*********************************************************************/
/* Function: FAVOURITES_MoveService                                  */
/*                                                                   */
/* Description: TO swap the two services                             */
/*                                                                   */
/* Returns              : STATUS     OK   if success full otherwise  */
/*                        returns ERROR                              */
/*                                                                   */
/*                      :                                            */
/* Parameters:  _in_ FILTERED_FAVOURITE_LIST *fav_serv_list          */
/*              _in_ USHORT from_index                               */
/*              _in_ USHORT to_index                                 */
/*********************************************************************/
STATUS
    FAVOURITES_MoveService(_in_ FILTERED_FAVOURITE_LIST *fav_serv_list, _in_ USHORT from_index, _in_ USHORT to_index);


/*********************************************************************/
/* Function: FAVOURITES_DeFragmentServiceList                        */
/*                                                                   */
/* Description: TO remove the holes from FAV service list            */
/*                                                                   */
/* Returns              : STATUS     OK   if successfull otherwise   */
/*                        returns ERROR                              */
/*                                                                   */
/*                      :                                            */
/* Parameters:  _in_ FILTERED_FAVOURITE_LIST *fav_serv_list          */
/*********************************************************************/
STATUS FAVOURITES_DeFragmentServiceList(_in_ FILTERED_FAVOURITE_LIST *fav_serv_list);


/*********************************************************************/
/* Function: FAVOURITES_SwapService                                  */
/*                                                                   */
/* Description: TO swap the two services                             */
/*                                                                   */
/* Returns             : STATUS     OK   if success full otherwise  */
/*                        returns ERROR                              */
/*                                                                   */
/*                      :                                            */
/* Parameters:  _in_ FILTERED_FAVOURITE_LIST *fav_serv_list          */
/*              _in_ USHORT index1                                   */
/*              _in_ USHORT index2                                   */
/*********************************************************************/
STATUS
    FAVOURITES_SwapService(_in_ FILTERED_FAVOURITE_LIST *fav_serv_list, _in_ USHORT index1, _in_ USHORT index2);


/*********************************************************************/
/* Function: FAVOURITES_GetFirstFreeSlot                             */
/*                                                                   */
/* Description: To get the first free slot from the list.            */
/*                                                                   */
/* Returns    : First free slot from the list                        */
/*                                                                   */
/* Parameters:  _in_ FILTERED_FAVOURITE_LIST *fav_serv_list          */
/*********************************************************************/
SHORT FAVOURITES_GetFirstFreeSlot(_in_ FILTERED_FAVOURITE_LIST *fav_serv_list);

/*********************************************************************/
/* Function: FAVOURITES_Rollback                                     */
/*                                                                   */
/* Description: Rollback the favourite changes                       */
/*                                                                   */
/* Returns              : STATUS     OK   if success full otherwise  */
/*                        returns ERROR                              */
/*                                                                   */
/*                      :                                            */
/* Parameters:                                                       */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
STATUS
    FAVOURITES_Rollback(void);

/*********************************************************************/
/* Function: FAVOURITES_Commit                                       */
/*                                                                   */
/* Description: Commit the favourite changes                         */
/*                                                                   */
/* Returns              : STATUS     OK   if success full otherwise  */
/*                        returns ERROR                              */
/*                                                                   */
/*                      :                                            */
/* Parameters:                                                       */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
STATUS
    FAVOURITES_Commit(void);

/*********************************************************************/
/* Function: FAVOURITES_Init                                         */
/*                                                                   */
/* Description: Initialize favourite data to avoid NVRAM read call   */
/*                                                                   */
/* Returns              : STATUS     OK   if success full otherwise  */
/*                        returns ERROR                              */
/*                                                                   */
/*                                                                   */
/* Parameters:                                                       */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
STATUS
    FAVOURITES_Init(void);

/*********************************************************************/
/* Function: FAVOURITES_GetActualChannelNumber                       */
/*                                                                   */
/* Description: To get the actual channel number which is associated */
/*              with SI table (not generated by STB)                 */
/*                                                                   */
/* Returns : STATUS OK if success full otherwise                     */
/*                        returns ERROR                              */
/*                                                                   */
/*                                                                   */
/* Parameters: _in_ SERVICE_CHANNEL_NUM chan_num,                    */
/*             _in_ _out_ SERVICE_CHANNEL_NUM *actual_chan_num       */
/*                                                                   */
/*********************************************************************/
STATUS FAVOURITES_GetActualChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
    _out_ SERVICE_CHANNEL_NUM *actual_chan_num, _in_ BOOLEAN find_nearest_serv, _out_ BOOLEAN *ch_found);

/*********************************************************************/
/* Function: FAVOURITES_FindNearestChannelNumber                     */
/*                                                                   */
/* Description: To find the nearest match if input channel number not*/
/*              found in favourite list                              */
/*                                                                   */
/* Returns : STATUS OK if success otherwise                          */
/*                        returns ERROR                              */
/*                                                                   */
/*                                                                   */
/* Parameters   _in_ SERVICE_CHANNEL_NUM chan_num                    */
/*              _out_ SERVICE_CHANNEL_NUM *fav_chan_num              */
/*              _out_ BOOLEAN *ch_found                              */
/*********************************************************************/

STATUS FAVOURITES_FindNearestChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
                _out_ SERVICE_CHANNEL_NUM *fav_chan_num, _out_ BOOLEAN *ch_found);


/*********************************************************************/
/* Function: FAVOURITES_IsChannelNumberBelongsToFavourite            */
/*                                                                   */
/* Description: Validate whether the given channel number is belongs */
/*              to favourite / not.                                  */
/*                                                                   */
/* Returns : BOOLEAN TRUE - Belongs to favourite.                    */
/*                     FALSE - Not belongs to favourite.             */
/*                                                                   */
/*                                                                   */
/* Parameters: _in_ SERVICE_CHANNEL_NUM chan_num,                    */
/*                                                                   */
/*********************************************************************/
BOOLEAN FAVOURITES_IsChannelNumberBelongsToFavourite(_in_ SERVICE_CHANNEL_NUM chan_num);

/*********************************************************************/
/* Function: FAVOURITES_IsFavLCN                                     */
/*                                                                   */
/* Description: Validate whether the given channel number is belongs */
/*              to favourite / not.                                  */
/*                                                                   */
/* Returns : BOOLEAN TRUE - Belongs to favourite.                    */
/*                     FALSE - Not belongs to favourite.             */
/*                                                                   */
/*                                                                   */
/* Parameters: _in_ SERVICE_CHANNEL_NUM chan_num,                    */
/* Parameters: _in_ UBYTE user_id                                    */
/*                                                                   */
/*********************************************************************/
BOOLEAN FAVOURITES_IsFavLCN(_in_ SERVICE_CHANNEL_NUM chan_num, _in_ UBYTE user_id, _out_ USHORT *slot_index);

/******************************************************************************
* Function Name : FAVOURITES_GetServiceLocatorAtIndex
* Description   : Function to get the favourite service locator at given index
*
*
* Parameters    : IN USHORT index
*                 OUT USHORT *serv_loc
*
* Returns       : STATUS - OK if success, ERROR otherwise
******************************************************************************/
STATUS FAVOURITES_GetServiceLocatorAtIndex(_in_ USHORT list_index, _out_ LOCATOR *serv_loc );

/******************************************************************************
* Function Name : FAVOURITES_IsServiceNeedToAddInFilteredFavouriteList
* Description   : Function to check if given favourite service need to be
*                  added in the filtered list
*
*
* Parameters    : IN EPG_SERVICE_LIST_FILTER  srv_filter
*                 IN UBYTE filter_count
*                 IN USHORT  fav_index
*
* Returns       : BOOLEAN
******************************************************************************/
BOOLEAN  FAVOURITES_IsServiceNeedToAddInFilteredFavouriteList(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
    _in_ UBYTE filter_count, _in_  USHORT  fav_index, _out_ USHORT *nv_fav_ch_num);

/******************************************************************************
* Function Name : FAVOURITES_GetNewFilteredFavouriteServiceList
* Description   : Function to get the free available static Favourite service list
*
*
* Parameters    : OUT FILTERED_FAVOURITE_LIST fav_serv_list:
*                 pointer to the filtered list
*
* Returns       : STATUS - OK if success, ERROR otherwise
******************************************************************************/
STATUS  FAVOURITES_GetNewFilteredFavouriteServiceList(_out_ FILTERED_FAVOURITE_LIST **fav_serv_list);

/******************************************************************************
* Function Name : FAVOURITES_GetNumberOfFavourites
* Description   : Function to get the number of BAT services
*
*
* Parameters    : OUT USHORT : no_of_services
*
* Returns       : Void
******************************************************************************/
void FAVOURITES_GetNumberOfFavourites(_out_ FAVOURITE_SLOTS *fav_slots );

/******************************************************************************
* Function Name : FAVOURITES_GetFTAServiceSlotIndexFromFavouriteIndex
* Description   : Function to get the FTA service slot index from at given faviorite index
*
*
* Parameters    : _in_ USHORT favourite_Index,
*                 _out_ USHORT slot_num
*
* Returns       : STATUS - OK if success, ERROR otherwise
******************************************************************************/
STATUS FAVOURITES_GetFTAServiceSlotIndexFromFavouriteIndex(_in_ USHORT favourite_Index, _out_ USHORT* slot_num);

/*************************************************************************/
/* Function:     FAVOURITES_GetUserIDMaskFromUserID                      */
/*                                                                       */
/* Description:  Maps the User ID value to the correct  user ID mask     */
/*                                                                       */
/*                                                                       */
/* Returns:      USHORT User id mask                                      */
/*                                                                       */
/* Parameters:                                                           */
/*               _in_ UBYTE user_id                                      */
/*************************************************************************/
USHORT FAVOURITES_GetUserIDMaskFromUserID(_in_ UBYTE user_id);

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

/******************************************************************************
* Function Name : FAVOURITES_LogServiceModified
* Description   : Function to log the data with AMSEngine if any service is added
*                 or removed from the favourite list.
*
* Parameters    : _in_ UBYTE ams_data_type
*                           Type of data which would be fav List or fav list modified.
*                 _in_ USHORT channel_number
*                           Channel number of which is added or deleted from fav list.
*                 _in_ UBYTE user_id
*                           User id of fav list to whcih the chage is happened.
*                 _in_ UBYTE operation_type
*                           This paraqmeter depicts the action, added or removed.
* Returns       : void
******************************************************************************/
void FAVOURITES_LogServiceModified(_in_ UBYTE ams_data_type,
                                     _in_ USHORT channel_number,
                                     _in_ UBYTE user_id,
                                     _in_ UBYTE operation_type);

/******************************************************************************
* Function Name : FAVOURITE_GetBATFavouriteList
* Description   : Function creats the favourite list. This favourite list wil be
*                 created with only BAT servies.
*
*
* Parameters    : _in_ UBYTE user id
*                           user id for which the favourite list is requested.
*
*                 _out_ USHORT* fav_list
*                           List of favourite channels.
*
*                 _out_ USHORT* size
*                           Size of the favourite list.
*
* Returns       : void
******************************************************************************/
void FAVOURITE_GetBATFavouriteList(_in_ UBYTE user_id, _in_ USHORT* fav_list,
        _in_ USHORT* size);

/******************************************************************************
* Function Name : FAVOURITES_RemoveUser
* Description   : Removes the user from the favourite list
*
*
* Parameters    : _in_ USHORT user_id
*                           user id to be removed from the list.
*
* Returns       : STATUS - OK if success, ERROR otherwise
******************************************************************************/
STATUS FAVOURITES_RemoveUser (_in_ USHORT user_id);

#ifdef FEATURE_FFS
/******************************************************************************
* Function Name : FAVOURITES_MapperRetainOldServiceList
* Description   : Retains the old service list (required for mapper)
*
*
* Parameters    : void
*
* Returns       : STATUS - OK if success, ERROR otherwise
******************************************************************************/
STATUS FAVOURITES_MapperRetainOldServiceList (void);
#endif /* FEATURE_FFS */

/******************************************************************************
* Function:     FAVOURITES_CheckAndUpdateList
* Description:  This API is used to update the pseudo channel of
*               Favorites from BAT/NIT format to ONS format (slot number +
*               BASE_ONS_FAV_INDEX) to ILLEGAL_CHANNEL_NUMBER.
*               This is used to Map the Blocked channel entry of
*               Telecolombus Phase-1 to Phase-2
*
* Parameters:  VOID
* Returns:     STATUS
******************************************************************************/
STATUS FAVOURITES_CheckAndUpdateList (void);

/*************************************************************************/
/* Function:	 FAVOURITES_GetServiceRefList                            */
/*                                                                       */
/* Description:  Gets the favourite list which consists of psuedo        */
/*              channels depending on user Id and convert it into        */
/*              service ref list structure                               */
/* Returns: STATUS : OK if success else ERROR                            */
/*                                                                       */
/* Parameters: _in_ USHORT userID                                        */
/*             _out_ SERVICE_REF *srv_ref_list                           */
/*             _out_ ULONG *num_of_services                              */
/*************************************************************************/
STATUS FAVOURITES_GetServiceRefList(_in_ USHORT userID,
    _out_ SERVICE_REF *srv_ref_list, _out_ ULONG *num_of_services);

#endif /* FAVOURITES_INCLUDED */

