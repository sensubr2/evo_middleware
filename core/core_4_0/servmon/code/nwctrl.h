/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  Network Player
*  File Name           :  nwctrl.h
*  Author              :  Srikanta Agrawala, Rohit Ballurgi
*  Originated          :  24/Feb/2011
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   Srikantaa  $$Date:   Feb 24 2011 21:11:26  $
*
******************************************************************************/
#ifndef NWCTRL_H
#define NWCTRL_H

/* CQ960162: Clone of CQ870986: [IN] STB takes few seconds to display subtitle
 * after resuming the Mediashare playback */

#define NW_PLB_INVALID_SPEED (0x7fff)

/* Playback state values */
/* Caution: This is an state-table element entries used in Subtitle Display Control
 * (nwctrl.c). Donot remove / misorder the elements without proper analysis */
typedef enum _nw_plb_subtitle_states {

    NW_PLB_STATE_PAUSE, /* Should start from 0 only */
    NW_PLB_STATE_PLAY,
    NW_PLB_STATE_TRICK,
    NW_PLB_STATE_MAX

} NW_PLB_SUBTITLE_STATES;

/* Subtitle Display control state-entry */
/* Caution: This is an state-table element structure used in Subtitle Display Control
 * (nwctrl.c). Donot remove the structure elements without proper analysis */
typedef struct _nw_plb_subtitle_state_table {

    NW_PLB_SUBTITLE_STATES current_state;
    NW_PLB_SUBTITLE_STATES next_state;
    void (* func_ptr)(void);

} NW_PLB_SUBTITLE_STATE_TABLE;

#ifdef CDI
/* Structure for CDI SHIM Status */

typedef struct nw_plb_frontend_status
{
    XCONNECTION xconnection;
    ULONG nw_plb_status;

}NW_PLB_FRONTEND_STATUS;


typedef struct core_diag_error_info
{
    SHIM_ABR_DIAGNOSTIC_INFO diag_error_informations;
    ULONG time_stamp;
}CORE_DIAG_ERROR_INFO;


typedef struct tab_nwf_diag_error_info__
{
    XCONNECTION diag_xconnection;
    CORE_DIAG_ERROR_INFO abr_diag_info[2];
}NWF_DIAG_ERROR_INFO;


/* Function Prototypes */

STATUS ActionSignalStatusFromMGW(void *payload);
STATUS ActionSvmNwfPbkEventHandlerStreamFromVerticalDevice(void *payload);

/*******************************************************************************
 *
 *  Function Name : NwfPlbkServmonCallback_Generic
 *  Description   : A callback function called in SHIM context, should be treated
 *                  as signal lock
 *
 *  Parameters    : [IN] XCONNECTION xconnection
 *                  [IN] SHIM_IP_EVENT_TYPE event
 *                  [IN] void *payload
 *                  [IN] UBYTE payload_size
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void NwfPlbkServmonCallback_Generic(XCONNECTION xconnection,
                             SHIM_IP_EVENT_TYPE event,
                             void *payload,
                             size_t payload_size);

/*******************************************************************************
 *
 *  Function Name : NwfPlbkServmonCallback_Abr
 *  Description   : A callback function called in SHIM context, should be treated
 *                  as signal lock
 *
 *  Parameters    : [IN] XCONNECTION xconnection
 *                  [IN] SHIM_IP_EVENT_TYPE event
 *                  [IN] void *payload
 *                  [IN] UBYTE payload_size
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void NwfPlbkServmonCallback_Abr(XCONNECTION xconnection,
                             SHIM_IP_EVENT_TYPE event,
                             void *payload,
                             UBYTE payload_size);

/****************************************************************************
*
*  Function Name : NwfPlbkServmonCallback_AbrVod   
*  Description   : A callback function called in SHIM context
*  Parameters    : [IN] XCONNECTION xconnection
*                  [IN] SHIM_IP_EVENT_TYPE event
*                  [IN] void *payload
*                  [IN] UBYTE payload_size
*  Changes       : None
*  Returns       : None
*
*****************************************************************************/
void NwfPlbkServmonCallback_AbrVod(XCONNECTION xconnection,
                                   SHIM_IP_EVENT_TYPE event,
                                   void *payload,
                                   UBYTE payload_size);

/*******************************************************************************
 *
 *  Function Name : NwfPlbkServmonCallback_IPUnicast
 *  Description   : A callback function called in SHIM context, should be treated
 *                  as signal lock
 *
 *  Parameters    : [IN] XCONNECTION xconnection
 *                  [IN] SHIM_IP_EVENT_TYPE event
 *                  [IN] void *payload
 *                  [IN] UBYTE payload_size
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void NwfPlbkServmonCallback_IPUnicast(XCONNECTION xconnection,
                             SHIM_IP_EVENT_TYPE event,
                             void *payload,
                             UBYTE payload_size);                             

/*******************************************************************************
 *
 *  Function Name : NwfPlbkServmonCallback_IPMulticast
 *  Description   : A callback function called in SHIM context, should be treated
 *                  as signal lock
 *
 *  Parameters    : [IN] XCONNECTION xconnection
 *                  [IN] SHIM_IP_EVENT_TYPE event
 *                  [IN] void *payload
 *                  [IN] UBYTE payload_size
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void NwfPlbkServmonCallback_IPMulticast(XCONNECTION xconnection,
                             SHIM_IP_EVENT_TYPE event,
                             void *payload,
                             UBYTE payload_size);      



/*******************************************************************************
 *
 *  Function Name : NwfPlbkServmonCallback_StreamFromVerticalDevice
 *  Description   : A callback function called in SHIM context, should be treated
 *                  for handling any asynchronous event notified.
 *
 *  Parameters    : [IN] XCONNECTION xconnection
 *                  [IN] SHIM_IP_EVENT_TYPE event
 *                  [IN] void *payload
 *                  [IN] UBYTE payload_size
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void NwfPlbkServmonCallback_StreamFromVerticalDevice(
                                               XCONNECTION xconnection,
                                               SHIM_IP_EVENT_TYPE event,
                                               void *payload,
                                               UBYTE payload_size);


					

/*******************************************************************************
 *
 *  Function Name : ActionSvmNwfPbkEventHandlerGeneric
 *  Description   : handle the event coming from SHIM in SVM context for TS ans NON TS Playback
 *  Parameters    : void *in_pload
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSvmNwfPbkEventHandlerGeneric(void *in_pload);

/*******************************************************************************
 *
 *  Function Name : ActionSvmNwfPbkEventHandlerAbr for ABR Playback
 *  Description   : handle the event coming from SHIM in SVM context
 *  Parameters    : void *in_pload
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSvmNwfPbkEventHandlerAbr(void *in_pload);

/****************************************************************************
*
*  Function Name : ActionSvmNwfPbkEventHandlerAbrVod   
*  Description   : Handle ABR vod stream status events from SHIM
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*    
*****************************************************************************/
STATUS ActionSvmNwfPbkEventHandlerAbrVod(void *payload);

/*******************************************************************************
 *
 *  Function Name : ActionSvmNwfPbkEventHandlerIPMulticast for IPTV Multicast streaming
 *  Description   : handle the event coming from SHIM in SVM context
 *  Parameters    : void *in_pload
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
 STATUS ActionSvmNwfPbkEventHandlerIPMulticast(void *in_pload);

 
 /*******************************************************************************
 *
 *  Function Name : ActionSvmNwfPbkEventHandlerIPUnicast
 *  Description   : handle the event coming from SHIM in SVM context for IP VOD strreaming
 *  Parameters    : void *in_pload
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSvmNwfPbkEventHandlerIPUnicast(void *in_pload);



#endif /*CDI*/
/*******************************************************************************
 *
 *  Function Name : ActionSVMNWPBGetPosition
 *  Description   : Gets the current playback position from the Drivers
 *  Parameters    :
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSVMNWPBGetPosition(void *in_pload);

/*******************************************************************************
 *
 *  Function Name : ActionSVMNWPBSetPosition
 *  Description   : Gets the current playback position from the Drivers
 *  Parameters    :
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSVMNWPBSetPosition(void *in_pload);

/*******************************************************************************
 *
 *  Function Name : ActionSVMNWPBGetSpeed
 *  Description   : Gets the speed for playback
 *  Parameters    :
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSVMNWPBGetSpeed(void *in_pload);

/*******************************************************************************
 *
 *  Function Name : ActionSVMNWPBSetSpeed
 *  Description   : Sets the speed for Network playback
 *  Parameters    :
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSVMNWPBSetSpeed(void *in_pload);

/****************************************************************************
 *
 *  Function Name : NwPlbGetFileSpeed
 *  Description   : Returns network file playback speed for given xconnection.
 *
 *  Parameters    : IN:  xconnection
 *                  OUT: *speed
 *  Changes       : None
 *  Returns       : OK:
 *                  NOT_OK: no playback_file for given xconnection
 *
 ******************************************************************************/
STATUS NwPlbGetFileSpeed(XCONNECTION xconnection, LONG *speed_num);
STATUS NwPlbGetFileDuration(XCONNECTION xconnection);
STATUS AbrNwPlbSetPosition(XCONNECTION xconnection, LONG playback_position);

void NWPBEdgeStatusHandler(XCONNECTION xconn,XEOF_POSITION begin_or_end);
void NWPBSpeedStatusHandler(XCONNECTION xconn,XLONG speed,XLONG set_speed_status);
void NWPBPositionStatusHandler(XCONNECTION xconn,XLONG position,SHIM_POSITION_EVENT_TYPE event_type, int position_status);

void NWPBDurationStatusHandler(XCONNECTION xconn,ULONG duration,LONG duration_status);
void NWPBVideoProfileChangeHandler(XCONNECTION xconn, SHIM_VIDEO_PROFILE_CHANGED_INFO* new_video_profile);

/* All Player Generic events to be handled via this callback */
void NWPBEventGenericHandler(XCONNECTION xconn, void *pl_event_payload_info);

/* CQ960162: Clone of CQ870986: [IN] STB takes few seconds to display subtitle
 * after resuming the Mediashare playback */
void NwPlbUpdateSubtitleDisplay(LONG current_plb_speed, LONG requested_plb_speed);

/*Added for diagnostics for */
void NwfPlbUpdateDiagnosticsValFromGernal(void);
STATUS ActionSVMNWPBGetPositionEx(void *in_pload);


#ifdef CDI

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
void ConvertNwPlbHNSMErrCodetoConnectErrCode( HNSM_MGW_STATUS nw_plb_status,
                                          XCONN_CONNECT_RESULT *connect_result);
#endif

void ConvertNwPlbShimErrCodetoConnectErrCode( SHIM_MS_STATUS shim_status,
                                          XCONN_CONNECT_RESULT *connect_result);

/*******************************************************************************
 *
 *  Function Name : ConvertSHIMErrCodetoStopErrCode
 *  Description   : Converts SHIM Error codes to connection(core_connection) related error code.
 *
 *  Parameters    : [IN]SHIM_MS_STATUS status
 *                  [OUT]XCONN_STOP_RESULT *reason
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void ConvertSHIMErrCodetoStopErrCode( SHIM_MS_STATUS shim_status,
                                      XCONN_STOP_RESULT *stop_result);

/*******************************************************************************
 *
 *  Function Name : InitializeABRDiagSemaphore
 *  Description   : Initialize the ABR diagnostics semaphore
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : STATUS
 *
 *  ULive01157600: CLONE of 1273177: [PTM] Core and Engine Diagnostics enhancements
 ******************************************************************************/
void InitializeABRDiagSemaphore(void);

/****************************************************************************
*
*  Function Name : ABRDiagSemPend   
*  Description   : Pend on ABR diagnostic semaphore
*  Parameters    : None
*  Returns       : None
*    
*****************************************************************************/
void ABRDiagSemPend(void);

/****************************************************************************
*
*  Function Name : ABRDiagSemPost   
*  Description   : Post ABR diagnostic semaphore
*  Parameters    : None
*  Returns       : None
*    
*****************************************************************************/
void ABRDiagSemPost(void);

#endif /*CDI*/

#endif /*!NWCTRL_H*/

