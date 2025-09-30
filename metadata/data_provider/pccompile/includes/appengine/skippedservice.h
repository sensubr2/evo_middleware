/*****************************************************************************
*  Copyright (c) 2013  : NDS - News Digital Systems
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
*  File Name           :  skippedservice.h
*  Author              :  Basavaraj Natikar
*  Originated          :
*
*  Description         :  application interface to the skipped channel module
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:      $$Date:     $
*
******************************************************************************/


#ifndef SKIPPEDSERVICE_INCLUDED
#define SKIPPEDSERVICE_INCLUDED

#define BASE_ONS_SKIPPEDSERVICE_INDEX          (10000)

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

typedef struct
    _FILTERED_SKIPPED_SERVICE_LIST
    {
        UBYTE                   in_use;
        UBYTE                   user_id;
        UBYTE                   filter_count;
        USHORT                  list_size;  /* which gives full size of the list */
        UBYTE                   list_index;
        USHORT                  num_valid_service; /* which gives num of valid entry in the list */
        USHORT                  cache_index[SAFE_ARRAY_SIZE(EPGE_NV_MAX_SKIPPED_SERVICES)];
        EPG_SERVICE_LIST_FILTER service_filter[EPGE_MAX_FILTER_COUNT];
    } FILTERED_SKIPPED_SERVICE_LIST;
#endif

/* Filter used to get the skipped service list*/
typedef enum _SKIPPED_FILTER
{
    LIST_TYPE_SKIPPED =   1,
    LIST_TYPE_ALL_SKIPPED

} SKIPPED_FILTER;

/****************External Functions Exposed ******************************/


/******************************************************************************
* Function Name : ENGAPISkippedServiceRefreshServiceList
* Description   : Function to Refresh Skipped Service List
*
*
* Parameters    : _in_ LIST_REFRESH_MODE refresh_modeS
*
* Returns       : STATUS
******************************************************************************/
STATUS ENGAPISkippedServiceRefreshServiceList (_in_ LIST_REFRESH_MODE refresh_mode);


/****************Functions Internal To AppEngine **************************/

/******************************************************************************
* Function Name : SKIPPEDSERVICE_GetFilteredSkippedServiceList
* Description   : Function to Get Filtered Skipped ServiceList
*
*
* Parameters    : IN EPG_SERVICE_LIST_FILTER           srv_filter
*                 IN UBYTE                             filter_count
*                 _out_ FILTERED_SKIPPED_SERVICE_LIST  skipped_serv_list
*
* Returns       : STATUS
******************************************************************************/
STATUS
    SKIPPEDSERVICE_GetFilteredSkippedServiceList (_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                            _in_ UBYTE filter_count, _out_ FILTERED_SKIPPED_SERVICE_LIST **skipped_serv_list);


/******************************************************************************
* Function Name : SKIPPEDSERVICE_RefreshSkippedChannelOnBroadcasterUpdate
* Description   : Function to Refresh Skipped Channel OnBroadcasterUpdate
*
*
* Parameters    : 
*
* Returns       : STATUS
******************************************************************************/
STATUS SKIPPEDSERVICE_RefreshSkippedServiceOnBroadcasterUpdate(void);

/******************************************************************************
* Function Name : SKIPPEDSERVICE_GetChannelNumberFromServiceIndex
* Description   : Function to Get ChannelNumber FromService Index
*
* Parameters    : USHORT service_index , 
*                 SERVICE_CHANNEL_NUM *channel_num,
*                 UBYTE *user_id
*
* Returns       : STATUS
******************************************************************************/

STATUS SKIPPEDSERVICE_GetChannelNumberFromServiceIndex(_in_ USHORT service_index,
    _out_ SERVICE_CHANNEL_NUM *channel_num, _out_ UBYTE *user_id);

/*************************************************************************/
/* Function:	 SKIPPEDSERVICE_InitGlobals							     */
/*																		 */
/* Description:  Function To Initialize Unitialized global variable		 */
/* Returns: 															 */
/*				VOID													 */
/*																		 */
/* Parameters:															 */
/*				VOID													 */
/*************************************************************************/
void SKIPPEDSERVICE_InitGlobals(void);

/*********************************************************************/
/* Function: SKIPPEDSERVICE_Init                                     */
/*                                                                   */
/* Description: Initialize skipped service data to avoid NVRAM read  */ 
/*              call                                                 */
/*                                                                   */
/* Returns    : STATUS  OK   if success full otherwise               */
/*                      returns ERROR                                */
/*                                                                   */
/*                                                                   */
/* Parameters:                                                       */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
STATUS SKIPPEDSERVICE_Init(void);

/*************************************************************************/
/* Function:     SKIPPEDSERVICE_AddServiceAtIndex                        */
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
/*              _in_ FILTERED_SKIPPED_SERVICE_LIST *skipped_serv_list    */
/*              _in_ SERVICE_CHANNEL_NUM channel_number                  */
/*************************************************************************/
STATUS SKIPPEDSERVICE_AddServiceAtIndex(_in_ LOCATOR *loc, _in_ USHORT service_index,
    _in_ FILTERED_SKIPPED_SERVICE_LIST *skipped_serv_list,_in_ SERVICE_CHANNEL_NUM channel_number);



/*****************************************************************************/
/* Function: SKIPPEDSERVICE_RemoveServiceAtIndex                             */
/*                                                                           */
/* Description          : Function remove the service At given Index         */
/*                                                                           */
/*                                                                           */
/* Returns              : STATUS     OK  if success full otherwise           */
/*                        returns ERROR                                      */
/*                                                                           */
/* Parameters           : _out_ EPG_SERVICE_INFO *serv_info                  */
/*                       _in_ USHORT service_index                           */
/*                      _in_ FILTERED_SKIPPED_SERVICE_LIST *skipped_serv_list*/
/*                                                                           */
/*****************************************************************************/
STATUS SKIPPEDSERVICE_RemoveServiceAtIndex(_out_ EPG_SERVICE_INFO *serv_info, _in_ USHORT service_index,
    _in_ FILTERED_SKIPPED_SERVICE_LIST *skipped_serv_list);

/*********************************************************************/
/* Function: SKIPPEDSERVICE_Commit                                   */
/*                                                                   */
/* Description: Commit the skipped service changes                   */
/*                                                                   */
/* Returns              : STATUS     OK   if success full otherwise  */
/*                        returns ERROR                              */
/*                                                                   */
/*                      :                                            */
/* Parameters:                                                       */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
STATUS SKIPPEDSERVICE_Commit(void);

/*********************************************************************/
/* Function: SKIPPEDSERVICE_Rollback                                 */
/*                                                                   */
/* Description: Rollback the skipped service changes                 */
/*                                                                   */
/* Returns              : STATUS     OK   if success full otherwise  */
/*                        returns ERROR                              */
/*                                                                   */
/*                      :                                            */
/* Parameters:                                                       */
/*                                                                   */
/*                                                                   */
/*********************************************************************/
STATUS SKIPPEDSERVICE_Rollback(void);
#endif

