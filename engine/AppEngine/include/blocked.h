/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core EPG Engine
*  Task/Module Name    :  Interface to EPG Engine used by the package
*                         EPGEngine in the microchai Java VM
*  File Name           :  Blocked.h
*  Author              :  LatishG
*  Originated          :
*
*  Description         :  application interface to the blocked channel module
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   santoshk  $$Date:   Mar 27 2007 23:48:12  $
*
******************************************************************************/


#ifndef BLOCKED_INCLUDED
#define BLOCKED_INCLUDED

#define BLOCKED_STATUS_FAILED_TO_GET_DATA	((STATUS)3)
#define BLOCKED_STATUS_FAILED_TO_SET_DATA	((STATUS)4)
/*
	This is the value held by a Blocked channel's array if the particular index is
	empty.
*/
#ifndef ILLEGAL_CHANNEL_NUMBER
    #define ILLEGAL_CHANNEL_NUMBER			(0xfffe)
#endif

/*   if the pseudo_channel is greater than ONS_BLOCKED_BASE_OFFSET value ,
     SlotIndex will be be retrieved from PCN (Pseudo channel number) map table,
     that index will be mapped with local map value (ONS_BLOCKED_BASE_OFFSET).
     Finally result value will be considered as Pseudo channel number
     that will be stored in NVRAM.otherwise pseudo_channel no will not be changed
*/
#define ONS_BLOCKED_BASE_OFFSET			(10000)

/*
	Blocked functionality related events
*/
/* Blocked Event used for blocked handler*/
typedef enum _BLOCKED_EVENT
{
     BLOCKED_EVENT_NONE,
     BLOCKED_EVENT_CHANNEL_CHANGE,
     BLOCKED_EVENT_OVERRIDE_BLOCKING,
     BLOCKED_EVENT_FROM_STANDBY,
     BLOCKED_EVENT_SMART_CARD_REMOVAL,
     BLOCKED_EVENT_OVERRIDE_BLOCKING_ON_MASTER_LOCK_OVERRIDE,
     BLOCKED_EVENT_ENABLE_BLOCKING_ON_MASTER_LOCK_UNBLOCK
}BLOCKED_EVENT;

/* Filter used to get the blocked service list*/
typedef enum _BLOCKED_FILTER
{
    LIST_TYPE_BLOCKED =   1,
    LIST_TYPE_ALL_BLOCKED

} BLOCKED_FILTER;

typedef struct _PL_BLOCKED_STATUS
{
    BOOLEAN blocked;
    TAG private_data;
}PL_BLOCKED_STATUS;

typedef struct _PL_BLOCKED_EVENT
{
    SERVICE_REF service_ref;
    LOCATOR_CACHE_DATA cache_info;
    BOOLEAN before_tune;
    TAG private_data;
}PL_BLOCKED_EVENT;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
typedef struct
    _FILTERED_BLOCKED_LIST
    {
        UBYTE                   in_use;
        UBYTE                   list_type;
        UBYTE                   list_sub_type;
        UBYTE                   filter_count;
        USHORT                  list_size; /* which gives full size of the list */
        USHORT                  num_valid_service; /* which gives num of valid entry in the list */
        USHORT                  mark_cache_index[EPGE_NV_MAX_BLOCKED_SERVICES];
        EPG_SERVICE_LIST_FILTER service_filter[EPGE_MAX_FILTER_COUNT];
    } FILTERED_BLOCKED_LIST;
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
/*
	This is the value held by a Blocked channel's array if the particular index is
	empty.
*/


/****************External Functions Exposed ******************************/

/*************************************************************************/
/* Function:	 ENGAPIBlockedGetBlockedServiceList				         */
/*																		 */
/* Description:  Gets the blocked service list from NVRAM				 */
/* Returns:																 */
/*				STATUS 				 			     					 */
/*																		 */
/* Parameters:															 */
/*				OUT: LONG *channelNum, 									 */
/*              IN: USHORT size    									     */
/*************************************************************************/
STATUS
	ENGAPIBlockedGetBlockedServiceList (_out_ LONG *channelNum, _in_ USHORT size, _in_ USHORT filter);

/*************************************************************************/
/* Function:	 ENGAPIBlockedSetBlockedServiceList 			         */
/*																		 */
/* Description:  Gets the blocked service list from NVRAM				 */
/* Returns:																 */
/*				STATUS 				 			     					 */
/*																		 */
/* Parameters:															 */
/*				OUT: LONG *channelNum, 									 */
/*              IN: USHORT size    									     */
/*************************************************************************/
STATUS
	ENGAPIBlockedSetBlockedServiceList (_in_ LONG *channelNum, _in_ USHORT size);


/**************************************************************************/
/* Function:	 ENGAPIBlockedGetBlockedListSize      					  */
/*																		  */
/* Description:  Get the num of the blocked channels set by the user      */
/* Returns:																  */
/*		OK		if sucessful											  */
/*	  ERROR		otherwise												  */
/*																		  */
/* Parameters:	USHORT	OUT size of the blocked channels list	in use	  */
/*				i.e., the number blocked channels added to list			  */
/**************************************************************************/
STATUS
	ENGAPIBlockedGetBlockedListSize(_out_ LONG* size);

/**************************************************************************/
/* Function:	 ENGAPIBlockedGetMaxBlockedListSize    					  */
/*																		  */
/* Description:  Get the Max num of the blocked channels that can be      */
/*               set by the user                                          */
/* Returns:																  */
/*		OK		if sucessful											  */
/*	  ERROR		otherwise												  */
/*																		  */
/* Parameters:	USHORT	OUT size of the blocked channels list	in use	  */
/*				i.e., the number blocked channels added to list			  */
/**************************************************************************/
STATUS
	ENGAPIBlockedGetMaxBlockedListSize(_out_ LONG* size);

/*************************************************************************/
/* Function:	 ENGAPIBlockedRemoveAllChannels 					     */
/*																		 */
/* Description:  Remove all channel from the Blocked channel's list		 */
/* Returns:																 */
/*		OK		  ALWAYS												 */
/*																		 */
/* Parameters:	 NONE													 */
/*************************************************************************/
STATUS
	ENGAPIBlockedRemoveAllChannels(void);

/*************************************************************************/
/* Function:	 ENGAPIBlockedRemoveChannelAtIndex						 */
/*																		 */
/* Description:  Remove a channel from the Blocked channel's list		 */
/*				 at the index specified									 */
/* Returns:																 */
/*		OK		  If the channel has been sucessfully removed from list	 */
/*		ERROR	  otherwise												 */
/*																		 */
/* Parameters:															 */
/*		USHORT index  IN   index from which the channel is to be removed */
/*************************************************************************/
STATUS
	ENGAPIBlockedRemoveChannelAtIndex(_in_ USHORT blocked_index);

/*************************************************************************/
/* Function:	 ENGAPIBlockedIsBlocked									 */
/*																		 */
/* Description:  To determine whether a given pseudo channel is in the   */
/*				 blocked channel list or not							 */
/* Returns:																 */
/*		TRUE	  IF the channel is in blocked channel list				 */
/*		FALSE	  otherwise												 */
/*																		 */
/* Parameters:															 */
/*		USHORT pseudo_channel  IN   pseudo channel number of desired	 */
/*									channel								 */
/*************************************************************************/
BOOLEAN
	ENGAPIBlockedIsBlocked(_in_ USHORT pseudo_channel);


/*************************************************************************/
/* Function:	 ENGAPIBlockedOverrideBlocking							 */
/*																		 */
/* Description:  Manually overrides the blocked service 				 */
/* Returns:																 */
/*		OK	    IF the channel is overriden                              */
/*		ERROR	  otherwise												 */
/*																		 */
/* Parameters:	NONE													 */
/*************************************************************************/
STATUS
    ENGAPIBlockedOverrideBlocking(BLOCKED_EVENT event);

/*************************************************************************/
/* Function:	 ENGAPIBlockedRefreshBlockedServiceList					 */
/*																		 */
/* Description:  Resfres blocked service list			 				 */
/* Returns:																 */
/*		OK	    IF the blocked list is refreshed                         */
/*		ERROR	  otherwise												 */
/*																		 */
/* Parameters:	UBYTE refresh_mode										 */
/*************************************************************************/
STATUS ENGAPIBlockedRefreshBlockedServiceList(_in_ UBYTE refresh_mode);

/*************************************************************************/
/* Function:     ENGAPIBlockedGetBlockedServiceCategoryList              */
/*                                                                       */
/* Description:  Gets the blocked service category list from NVRAM       */
/* Returns:                                                              */
/*              STATUS                                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              OUT: DVB_SERVICE_GENRE_INFO *svc_genre_info,             */
/*              IN: USHORT size                                          */
/*************************************************************************/
STATUS ENGAPIBlockedGetBlockedServiceCategoryList(DVB_SERVICE_GENRE_INFO *svc_genre_info, _in_ USHORT size);

/*************************************************************************/
/* Function:     ENGAPIBlockedSetBlockedServiceCategoryList              */
/*                                                                       */
/* Description:  Sets the blocked service category list to NVRAM       */
/* Returns:                                                              */
/*              STATUS                                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              IN: DVB_SERVICE_GENRE_INFO *svc_genre_info,              */
/*              IN: USHORT size                                          */
/*************************************************************************/
STATUS ENGAPIBlockedSetBlockedServiceCategoryList(DVB_SERVICE_GENRE_INFO *svc_genre_info, _in_ USHORT size);

/**************************************************************************/
/* Function:     ENGAPIBlockedGetMaxServiceCategoryListSize               */
/*                                                                        */
/* Description:  Get the Max num of the blocked service categories        */
/*               that can be set by the user                              */
/* Returns:                                                               */
/*      OK      if sucessful                                              */
/*    ERROR     otherwise                                                 */
/*                                                                        */
/* Parameters:  USHORT  OUT size of the mac blocked service category list */
/*              i.e., the number of maxblocked service categories         */
/**************************************************************************/
STATUS ENGAPIBlockedGetMaxServiceCategoryListSize(_out_ LONG* size);

/**************************************************************************/
/* Function:     ENGAPIBlockedGetBlockedServiceCategoryListSize           */
/*                                                                        */
/* Description:  Get the num of the blocked service categories set by user*/
/* Returns:                                                               */
/*      OK      if sucessful                                              */
/*    ERROR     otherwise                                                 */
/*                                                                        */
/* Parameters:  USHORT  OUT size of the blocked service categories list   */
/*              i.e., the number blocked service categories added to list */
/**************************************************************************/
STATUS ENGAPIBlockedGetBlockedServiceCategoryListSize(_out_ LONG* size);

/****************Functions Internal To AppEngine **************************/


/*************************************************************************/
/* Function:	 BLOCKED_Handler									     */
/*																		 */
/* Description:  Handles the events of interest to blocked module		 */
/* Returns:																 */
/*		OK		  If sucessful											 */
/*		ERROR	  otherwise												 */
/*																		 */
/* Parameters:	  NONE													 */
/*************************************************************************/
STATUS
	BLOCKED_Handler(_in_ BLOCKED_EVENT event, _in_ PL_BLOCKED_EVENT* payload);

/*************************************************************************/
/* Function:	 BLOCKED_ResetBlockedToDefault					         */
/*																		 */
/* Description:  Set all the elements of blocked channel array of NVRAM	 */
/*				 to ILLEGAL_CHANNEL_NUMBER								 */
/* Returns:																 */
/*				VOID				 			     					 */
/*																		 */
/* Parameters:															 */
/*				VOID													 */
/*************************************************************************/
void
	BLOCKED_ResetBlockedToDefault(void);

/*************************************************************************/
/* Function:     BLOCKED_CheckAndUpdateList                              */
/*                                                                       */
/* Description:  This API is used to update the pseudo channel of        */
/*               Favorites from BAT/NIT format to ONS format (slot number*/
/*                + ONS_BLOCKED_BASE_OFFSET) to ILLEGAL_CHANNEL_NUMBER.  */
/*               This is used to Map the Blocked channel entry of        */
/*               Telecolombus Phase-1 to Phase-2                         */
/* Returns:                                                              */
/*              STATUS                                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              VOID                                                     */
/*************************************************************************/
STATUS
    BLOCKED_CheckAndUpdateList(void);

/*************************************************************************/
/* Function:     BLOCKED_RefreshBlockedOnBroadcasterUpdate               */
/*                                                                       */
/* Description:   Refresh the Blocked Service List in the NVRAM on BAT   */
/*                /NIT Table update                                      */
/* Returns:                                                              */
/*              STATUS                                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              VOID                                                     */
/*************************************************************************/
STATUS BLOCKED_RefreshBlockedOnBroadcasterUpdate(void);

/*************************************************************************/
/* Function:     BLOCKED_RefreshOnSDTUpdate                              */
/*                                                                       */
/* Description:   If SDTA is reieved, check whether given channel blocked*/
/*              by genre.This is to handle if SDT of the tuned service   */
/*              was not available before tune                            */
/* Returns:                                                              */
/*              STATUS                                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              VOID                                                     */
/*************************************************************************/
STATUS BLOCKED_RefreshOnSDTUpdate(USHORT sdt_ts_id);

/*************************************************************************/
/* Function:     BLOCKED_RefreshOnFTAUpdate                              */
/*                                                                       */
/* Description:   Refresh the Blocked Service List in the NVRAM on FTA   */
/*                Table update                                           */
/* Returns:                                                              */
/*              STATUS                                                   */
/*                                                                       */
/* Parameters:                                                           */
/*              VOID                                                     */
/*************************************************************************/
STATUS
    BLOCKED_RefreshOnFTAUpdate(void);

/***********************************************************************************************
 *  Function Name : BLOCKED_HideAVComponents
 *
 *  Description   : Hide/show audio and video.
 *
 *  Arguments In  : BOOLEAN hide - If TRUE AV Components are hidden. If FLASE components are shown.
 *
 *  Returns       : Ok if successful, ERROR otherwise.
 *
 **********************************************************************************************/
STATUS
    BLOCKED_HideAVComponents(_in_ TAG private_data, _in_ BOOLEAN hide, _in_ BOOLEAN before_tune);

/***********************************************************************************************
 *  Function Name : BLOCKED_IsCurrentViewingChannelBlocked
 *
 *  Description   : To know current state of tuned channel, whether it is blocked or not
 *
 *  Arguments In  : void
 *
 *  Returns       : BOOLEAN hide - If TRUE - if blocked. FLASE - if current status is not blocked.
 *
 **********************************************************************************************/
BOOLEAN
	BLOCKED_IsCurrentViewingChannelBlocked(void);

/***********************************************************************************************
 *  Function Name : BLOCKED_HandleStreamStop
 *
 *  Description   : This function is called on stream stop. This will set the channel blocked
 *                  state to "WAITING_FOR_LOCKED_CHANNEL" and also sets the timer.
 *
 *  Arguments In  : void
 *
 *  Returns       : void
 *
 **********************************************************************************************/
void BLOCKED_HandleStreamStop(TAG private_data);

/*********************************************************************/
/* Function: ENGAPIBlockedHandleCurrentChannel                       */
/*                                                                   */
/* Description: Handle the given current decoding Channel number     */
/* If the channel is blocked , it will block current decoding        */
/* other wise current channel is unblocke , it will unclock it       */
/*                                                                   */
/* Returns              : STATUS     OK   if success full otherwise  */
/*                        returns ERROR                              */
/*                                                                   */
/* Parameters:          : USHORY Actual Channel Num/LCN              */
/*********************************************************************/
STATUS  ENGAPIBlockedHandleCurrentChannel(_in_ USHORT lcn);

#ifdef FEATURE_TIME_BASED_BLOCK
STATUS BLOCKED_ProcessTimeBasedBlock(void);
#endif
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/*************************************************************************/
/* Function:	 BLOCKED_GetFilteredBlockServiceList					 */
/*																		 */
/* Description:  get the filtered block list							 */
/*																		 */
/*																		 */
/* Returns	: STATUS  OK if success full otherwise returns ERROR		 */
/*																		 */
/*																		 */
/* Parameters:															 */
/*				_in_ EPG_SERVICE_LIST_FILTER *srv_filter				 */
/*				_in_ UBYTE filter_count									 */
/*				_out_ FILTERED_BLOCKED_LIST **block_serv_list			 */
/*																		 */
/*************************************************************************/
STATUS
    BLOCKED_GetFilteredBlockServiceList(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                            _in_ UBYTE filter_count, _out_ FILTERED_BLOCKED_LIST **block_serv_list);

/*************************************************************************/
/* Function:	 BLOCKED_GetChannelNumberFromServiceIndex				 */
/*																		 */
/* Description:  get the channel number from service index				 */
/*																		 */
/*																		 */
/* Returns	: STATUS  OK if success full otherwise returns ERROR		 */
/*																		 */
/*																		 */
/* Parameters:															 */
/*				_in_ service_index										 */
/*				_out_ SERVICE_CHANNEL_NUM *channel_num					 */
/*				_in_ FILTERED_BLOCKED_LIST *block_serv_list				 */
/*																		 */
/*************************************************************************/
STATUS
	BLOCKED_GetChannelNumberFromServiceIndex(_in_ USHORT service_index , _out_ SERVICE_CHANNEL_NUM *channel_num,
												_in_ FILTERED_BLOCKED_LIST *block_serv_list);

/*************************************************************************/
/* Function:	 BLOCKED_AddServiceAtIndex								 */
/*																		 */
/* Description:  Function Add Service At Index							 */
/*																		 */
/*																		 */
/* Returns	: STATUS  OK if success full otherwise returns ERROR		 */
/*														 				 */
/*																		 */
/* Parameters:															 */
/*				_in_ LOCATOR *loc										 */
/*				_in_ USHORT service_index								 */
/*				_in_ FILTERED_BLOCKED_LIST *block_serv_list				 */
/*				_in_ SERVICE_CHANNEL_NUM channel_number				     */
/*************************************************************************/
STATUS
    BLOCKED_AddServiceAtIndex(_in_ LOCATOR *loc, _in_ USHORT service_index,
                                    _in_ FILTERED_BLOCKED_LIST *block_serv_list, _in_ SERVICE_CHANNEL_NUM channel_number);

/*************************************************************************/
/* Function:	 BLOCKED_SetServiceAtIndex								 */
/*																		 */
/* Description: Set the service at given index in respective blocked     */
/*              list and return the element previously at                */
/*              the specified position.                                  */
/*																		 */
/* Returns	: STATUS  OK if success full otherwise returns ERROR		 */
/*														 				 */
/*************************************************************************/
STATUS BLOCKED_SetServiceAtIndex(_in_ LOCATOR *loc, _in_ USHORT service_index,  _in_ FILTERED_BLOCKED_LIST *block_serv_list,
        _in_ SERVICE_CHANNEL_NUM channel_number,  _out_ EPG_SERVICE_INFO *serv_info);

/*********************************************************************/
/* Function: BLOCKED_RemoveServiceAtIndex			 			 */
/*                                                                   */
/* Description          : Function remove the service At given Index */
/*  	 															 */
/*                                                                   */
/* Returns	: STATUS  OK if success full otherwise returns ERROR	 */
/*						  											 */
/*																	 */
/* Parameters           : _out_ EPG_SERVICE_INFO *serv_info			 */
/*				         _in_ USHORT service_index					 */
/*						_in_ FILTERED_BLOCKED_LIST *block_serv_list	 */
/*																	 */
/*********************************************************************/
STATUS
	BLOCKED_RemoveServiceAtIndex(_out_ EPG_SERVICE_INFO *serv_info, _in_ USHORT service_index,
										_in_ FILTERED_BLOCKED_LIST *block_serv_list);

/*********************************************************************/
/* Function: BLOCKED_RemoveServices			 					 */
/*                                                                   */
/* Description          : Function Remove All Service				 */
/*  	 															 */
/*                                                                   */
/* Returns	: STATUS  OK if success full otherwise returns ERROR	 */
/*						  											 */
/*																	 */
/* Parameters           : _in_ FILTERED_BLOCKED_LIST  				 */
/*								*block_serv_list					 */
/*							_in_ UBYTE remove_type					 */
/*							_out_ USHORT *num_removed_services		 */
/*																	 */
/*********************************************************************/
STATUS BLOCKED_RemoveServices(_in_ FILTERED_BLOCKED_LIST *block_serv_list,
    _in_ UBYTE remove_type, _out_ USHORT *num_removed_services);

/*********************************************************************/
/* Function: BLOCKED_MoveService									 */
/*                                                                   */
/* Description: TO swap the two services							 */
/*                                                                   */
/* Returns	: STATUS  OK if success full otherwise returns ERROR     */
/*										                             */
/*                      :                                            */
/* Parameters:  _in_ FILTERED_BLOCKED_LIST *block_serv_list			 */
/*				_in_ USHORT from_index								 */
/*				_in_ USHORT to_index								 */
/*********************************************************************/
STATUS
	BLOCKED_MoveService(_in_ FILTERED_BLOCKED_LIST *block_serv_list, _in_ USHORT from_index, _in_ USHORT to_index);


/*********************************************************************/
/* Function: BLOCKED_SwapService									 */
/*                                                                   */
/* Description: TO swap the two services							 */
/*                                                                   */
/* Returns	: STATUS  OK if success full otherwise returns ERROR     */
/*										                             */
/*                      :                                            */
/* Parameters:  _in_ FILTERED_BLOCKED_LIST *block_serv_list			 */
/*				_in_ USHORT index1									 */
/*				_in_ USHORT index2									 */
/*********************************************************************/
STATUS
	BLOCKED_SwapService(_in_ FILTERED_BLOCKED_LIST *block_serv_list, _in_ USHORT index1, _in_ USHORT index2);


/*********************************************************************/
/* Function: BLOCKED_GetFirstFreeSlot                                */
/*                                                                   */
/* Description: To get the first free slot from list                 */
/*                                                                   */
/* Returns	: Return first free slot                                 */
/*										                             */
/* Parameters:  _in_ FILTERED_BLOCKED_LIST *block_serv_list			 */
/*********************************************************************/
SHORT BLOCKED_GetFirstFreeSlot(_in_ FILTERED_BLOCKED_LIST *block_serv_list);

/*********************************************************************/
/* Function: BLOCKED_Rollback										 */
/*                                                                   */
/* Description: Rollback the block changes							 */
/*                                                                   */
/* Returns	: STATUS  OK if success full otherwise returns ERROR     */
/*																	 */
/*                                                                   */
/* Parameters:  													 */
/*																	 */
/*																	 */
/*********************************************************************/
STATUS
	BLOCKED_Rollback(void);

/*********************************************************************/
/* Function: BLOCKED_Commit											 */
/*                                                                   */
/* Description: Commit the block changes							 */
/*                                                                   */
/* Returns	: STATUS  OK if success full otherwise returns ERROR     */
/*												                     */
/*						                                             */
/* Parameters:  													 */
/*																	 */
/*																	 */
/*********************************************************************/
STATUS
	BLOCKED_Commit(void);

/*********************************************************************/
/* Function: BLOCKED_Init											 */
/*                                                                   */
/* Description: Initialize block data to avoid NVRAM read call		 */
/*                                                                   */
/* Returns				: STATUS     OK   if success full otherwise	 */
/*						  returns ERROR								 */
/*						                                             */
/* Parameters:  													 */
/*																	 */
/*																	 */
/*********************************************************************/
STATUS
	BLOCKED_Init(void);

BOOLEAN
    ENGAPIBlockedIsServiceBlockedByServiceCategory(_in_ LOCATOR *locator);

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
#endif




