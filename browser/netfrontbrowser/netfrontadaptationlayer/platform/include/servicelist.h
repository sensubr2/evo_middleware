/*****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Browser Menu
*  File Name           :  servicelist.h
*  Author              :  Ravi Sarda
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef _VIDEOBROADCAST_H_
#define _VIDEOBROADCAST_H_

#ifdef SLIM_CONFIG_USE_HBBTV
#if !(defined FEATURE_OPTIMIZED_SERVICE_LIST || defined FEATURE_ALL || defined WIN32)
#error "FEATURE_OPTIMIZED_SERVICE_LIST needs to be enabled if SLIM_CONFIG_USE_HBBTV is enabled."
#endif
#endif

#define MAX_CCID_LEN 16
#define CCID_PREFIX "ccid:"
#define CCID_PREFIX_LENGTH 5

#define PROGID_PREFIX "xtv:"
#define PROGID_PREFIX_LENGTH 4


#ifdef SLIM_CONFIG_USE_HBBTV
typedef TOIPFInstanceID NDSVideoBroadcastData;
typedef OIPFVideoBroadCastErrorStateEnum NDSVideoBroadcastErrorState;
typedef OIPFVideoBroadCastPlaystateEnum NDSVideoBroadcastPlayState;
#else
typedef void* NDSVideoBroadcastData;
typedef ULONG NDSVideoBroadcastErrorState;
typedef ULONG NDSVideoBroadcastPlayState;
#endif

struct VIDEOBROADCAST_OBJECT_DATA_;

typedef struct CHANNEL_CHANGE_STATUS_
{
    struct VIDEOBROADCAST_OBJECT_DATA_ *video_broadcast_data;
    UBYTE in_ccid[MAX_CCID_LEN];
    BOOLEAN channel_change_success;
    NDSVideoBroadcastErrorState error_state;
}CHANNEL_CHANGE_STATUS;


typedef void (*VideoBroadcastClbk)(CHANNEL_CHANGE_STATUS* state, NDSVideoBroadcastData *data);

typedef struct VIDEOBROADCAST_OBJECT_DATA_
{
    EPG_SERVICE_LIST serv_list;
    NDSVideoBroadcastData user_data;
    VideoBroadcastClbk clbk;
    BOOLEAN is_in_use;
    BOOLEAN is_tune_in_progress;
    NDSVideoBroadcastPlayState play_state;
}VIDEOBROADCAST_OBJECT_DATA;

/******************************************************************************
*
* Function Name :   SERVICELIST_HandleServiceStatus
* Description   :
*
* Parameters    :   ULONG event
*                   void *payload
* Returns       :   STATUS
*******************************************************************************/
STATUS SERVICELIST_HandleServiceStatus(ULONG event, void *payload);


/******************************************************************************
*
* Function Name :   SERVICELIST_HandleChannelChange
* Description   :
*
* Parameters    :   ULONG event
*                   void *payload
* Returns       :   STATUS
*******************************************************************************/
STATUS SERVICELIST_HandleChannelChange(ULONG event, void *payload);

/******************************************************************************
*
* Function Name :   SERVICELIST_HandleCAStatusChange
* Description   :
*
* Parameters    :   ULONG event
*                   void* payload
* Returns       :
*******************************************************************************/
STATUS SERVICELIST_HandleCAStatusChange(ULONG event, void* payload);

/******************************************************************************
*
* Function Name :   SERVICELIST_SetActiveObject
* Description   :   This function will set the object state.
*                   in case of multiple objects there should be only one active object.
*                   if any active object is already present this function will return ERROR.
*
* Parameters    :  VIDEOBROADCAST_OBJECT_DATA*
* returns       :  ERROR if any active object is already present and this action tries to
*                  activate another object.
*                  OK otherwise.
*******************************************************************************/
STATUS SERVICELIST_SetObjectState(VIDEOBROADCAST_OBJECT_DATA *videobroadcat_object_data,
    NDSVideoBroadcastPlayState play_state);

/******************************************************************************
*
* Function Name :   SERVICELIST_GetActiveObject
* Description   :   This function will return Active object.
*
* Returns       :  VIDEOBROADCAST_OBJECT_DATA*
*
*******************************************************************************/
VIDEOBROADCAST_OBJECT_DATA* SERVICELIST_GetActiveObject(void);

/******************************************************************************
*
* Function Name :   SERVICELIST_GetVideobroadcastObjectData
* Description   :   This function will create the service list.
*
* Returns       :  VIDEOBROADCAST_OBJECT_DATA*
*
*******************************************************************************/
VIDEOBROADCAST_OBJECT_DATA* SERVICELIST_GetVideobroadcastObjectData();


/******************************************************************************
*
* Function Name :   SERVICELIST_CreateInstance
* Description   :   This function will create the service list.
*
* Parameters    :   INPUT NFVideoBroadcastData
                :   INPUT VideoBroadcastClbk
* Returns       :   VIDEOBROADCAST_OBJECT_DATA
*
*******************************************************************************/
VIDEOBROADCAST_OBJECT_DATA* SERVICELIST_CreateInstance(NDSVideoBroadcastData *data, VideoBroadcastClbk clbk);


/******************************************************************************
*
* Function Name :   SERVICELIST_DiscardInstance
* Description   :   service list cleanup
*                           *
* Parameters    :    in_instance list_id id of the service list needs to be destroyed
*
*******************************************************************************/
void SERVICELIST_DiscardInstance(VIDEOBROADCAST_OBJECT_DATA* videobraodcast_object_data);

/******************************************************************************
*
* Function Name :   SERVICELIST_GetServiceListSize
* Description   :   returns the servicelist size.
*
* Parameters    :    in_instance list_id
*
*******************************************************************************/

ULONG SERVICELIST_GetServiceListSize(UBYTE list_id);

/******************************************************************************
*
* Function Name :   SERVICELIST_GetServicelocAtIndex
* Description   :   returns the service locator of the service at given index.
*
* Parameters    :    in_instance list_id
*                            in_instance srv_index
*                            out_instance loc
*
*******************************************************************************/

STATUS SERVICELIST_GetServicelocAtIndex(UBYTE list_id, USHORT srv_index, LOCATOR* loc);

/******************************************************************************
*
* Function Name :   SERVICELIST_FindService
* Description   :   to check if the given service is present in the service list.
*
* Parameters    :    in_instance loc
*                            in_instance list_id
*                            out_instance srv_index
*
*******************************************************************************/
BOOLEAN SERVICELIST_FindService(LOCATOR* loc, UBYTE list_id, USHORT* srv_index);

/******************************************************************************
*
* Function Name :   SERVICELIST_GetServiceRefByCcid
* Description   :   get the  SERVICE_REF from ccid string
*
* Parameters    :   in_ccid - the ccid string
*                   srv_ref - SERVICE_REF out parameter
*******************************************************************************/
void SERVICELIST_GetServiceRefByCcid(UBYTE* in_ccid, SERVICE_REF* srv_ref);

/******************************************************************************
*
* Function Name :   SERVICELIST_GetCcidByServiceRef
* Description   :   get the ccid string from SERVICE_REF
*
* Parameters    :   serv_ref - SERVICE_REF
*                   out_ccid - the ccid string out parameter
*******************************************************************************/
void SERVICELIST_GetCcidByServiceRef(SERVICE_REF*serv_ref, UBYTE* out_ccid);

/******************************************************************************
*
* Function Name :   SERVICELIST_GetXTVProgIdString
* Description   :   get the XTV ProgramId string from programId
*
* Parameters    :   program_id - program id
*                   out_progid - the XTV program id string out parameter
*******************************************************************************/
void SERVICELIST_GetXTVProgIdString(ULONG program_id, UBYTE* out_progid);


/******************************************************************************
*
* Function Name :   SERVICELIST_GetCurrentChannelccid
* Description   :   get the current tuned channel ccid if the stream type is
*                           STREAM_TYPE_LIVE or xtv programId string if stream type is
*                           STREAM_TYPE_PLAYBACK or STREAM_TYPE_REVIEWBUFFER_PLAYBACK.
*
* Parameters    :   out_ccid - the ccid string out parameter
*******************************************************************************/
STATUS SERVICELIST_GetCurrentChannelccid(slim_char* out_ccid);


/******************************************************************************
*
* Function Name :   SERVICELIST_GetCurrentChannelccidPeer
* Description   :   Get the ccid of current tuned channel.
*
* Parameters    :   out_ccid - the ccid string out parameter
* Return        :   OK for successfull retrievel of current tuned service.
                    ERROR otherwise
*******************************************************************************/
STATUS SERVICELIST_GetCurrentChannelccidPeer(slim_char* out_ccid);

#endif

