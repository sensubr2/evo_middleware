/*****************************************************************************
*  Copyright (c) 1996-2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  METRO
*  Task/Module Name    : RTSP CLIENT
*  File Name           : rtspapi.h
*  Author              :  Mohammed Nazeel
*  Originated          :
*
*  Description         : RTSP API's header file
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
*
******************************************************************************/
#ifndef RTSP_API_H
#define RTSP_API_H

int32_t RTSPInitialise();

/* Session Handling Api's */

/*******************************************************************************
 *
 *  Function Name : RTSPCreateHandle
 *  Description   : This functions will create the session_handle
 *
 *  Parameters    : uint32_t  *session_handle: will contain reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    0 if ok.
 *
 ******************************************************************************/

uint16_t RTSPCreateHandle(uint32_t *session_handle);

/*******************************************************************************
 *
 *  Function Name : RtspCreateSession
 *  Description   : This functions initiates the client server communication and a session with server
 *                       will be setup.
 *
 *  Parameters    : uint32_t  session_handle: contains previously created session handle
 *                         RTSP_CONFG_PARAMS * configuration : the configuration params.
 *                         RTSP_RESPONSE_CB  Call back function for notifications.
 *  Changes       :
 *  Returns       : uint16_t    0 if ok.
 *
 ******************************************************************************/

uint16_t RTSPCreateSession (uint32_t session_handle, RTSP_CONFG_PARAMS * configuration, RTSP_RESPONSE_CB cb_fn_ptr);

/*******************************************************************************
 *
 *  Function Name : RTSPSetSessionURL
 *  Description   : This function sets the list of content (video/audio) URL, using which
 *                       the RTSP client connects to the URL which has the highest priority,
 *                       and goes in the decreasing order of the priority.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        Content_URL *cont_url_list : list of urls
 *                        uint8_t  cont_url_list_len : the no of urls
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RTSPUpdateSessionURLList (uint32_t session_handle, URL_ACTION mode,Content_URL *cont_url_list, uint8_t  cont_url_list_len );

/*******************************************************************************
 *
 *  Function Name : RTSPSetSessionConfigurationParameter
 *  Description   : This API is used to update the session parameter after initial configuration
 *                        has happened. This provides the mechanism for updating the individual
 *                        configuration parameter, which will overwrite the existing configuration information.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        PARAM_TYPE parameter : Configuration param type
 *                        void * value : The value to be set.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RTSPSetSessionConfigurationParameter (uint32_t  session_handle, PARAM_TYPE parameter, void * value);

/*******************************************************************************
 *
 *  Function Name : RTSPDestroySession
 *  Description   : This function will destroy the particular session with server and
 *                       session handle is made invalid.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RTSPDestroySession (uint32_t  session_handle);

/*Play back api 's */

/*******************************************************************************
 *
 *  Function Name : RTSPPlayEx
 *  Description   : This function starts the playback by sending the PLAY request to the server .
 *                        It can perform all kinds of trickmodes and accepts position also as input.
 *
 *  Parameters    :uint32_t  session_handle: reference to the session.
 *                        uint32_t  position : position in the stream.
 *                        int32_t offset  :  offset from the position.
 *                        uint32_t  duration :  duration of playback
 *                        int32_t  scale_num  : numerator of scale parameter. ( + for FF, - for FB)
 *                        uint32_t  scale_denom  :  denominator of scale parameter.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

 uint16_t RTSPPlayEx(uint32_t session_handle, PLAY_EX play);

/*******************************************************************************
 *
 *  Function Name : RTSPStartPlay
 *  Description   : This function starts the playback by sending the PLAY request to the server .
 *
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RTSPStartPlay (uint32_t session_handle);

/*******************************************************************************
 *
 *  Function Name : RTSPPause
 *  Description   : This function will freeze the current playback by sending the PAUSE
 *                        request to the server .
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RTSPPause (uint32_t  session_handle);

/*******************************************************************************
 *
 *  Function Name : RTSPSetScale
 *  Description   : TThis function will request the fast forwarding of the Playback media
 *                        by sending the PLAY request to the server.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        int32_t  scale_num  : numerator of scale parameter.
 *                        uint32_t  scale_denom  :  denominator of scale parameter.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

 uint16_t RTSPSetScale(uint32_t session_handle, int32_t scale_num, uint32_t scale_denom);

/*******************************************************************************
 *
 *  Function Name : RTSPResumePlay
 *  Description   : This function will resume the playback by sending the PLAY
 *                        request to the server.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RTSPResumePlay (uint32_t  session_handle);

/* Stream control api's */
/*******************************************************************************
 *
 *  Function Name : RTSPSetSpeed
 *  Description   : This function will speed up / down the stream ( Bitrate )
 *                        by sending the PLAY request to the server.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        uint8_t speed_num  : numerator of speed parameter.
 *                        uint8_t speed_denom  :  denominator of speed parameter.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t	RTSPSetSpeed(uint32_t  session_handle,uint8_t speed_num, uint8_t 	speed_denom);

/*******************************************************************************
 *
 *  Function Name : RTSPSetPosition
 *  Description   : This function will set the play position as per user need.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        bool absolute_flag  : flag shows whether position value is absolute or relative
 *                        uint32_t position :  position value. for abs value in milli secs.. for relative refer rtsp icd.
 *			      int32_t offset : offset from position
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t  RTSPSetPosition(uint32_t  session_handle, bool absolute_flag,uint32_t position,int32_t offset);


/* Call back api */

/*******************************************************************************
 *
 *  Function Name : RTSPGetPositionUpdate
 *  Description   : This function will query the server for current position.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RTSPRegisterResponseCallBack(uint32_t session_handle,RTSP_RESPONSE_CB function_ptr);

/* Stream info api's */

/*******************************************************************************
 *
 *  Function Name : RTSPGetPositionUpdate
 *  Description   : This function will query the server for current position.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RTSPGetPositionUpdate (uint32_t  session_handle,uint32_t * position);

/* Asset Info */
/*******************************************************************************
 *
 *  Function Name : RtspRegisterResponseCallback
 *  Description   : This function registers a callback, which will be called for each of the event
 *                       and response that are received by the RTSP client to notify the application.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        RTSP_RESPONSE_CB function_ptr : the function to be called
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RTSPGetSessionInformation (uint32_t session_handle,INFO_TYPE session_info_type, void *session_info);

/*******************************************************************************
 *
 *  Function Name : RTSPGetPlayBackWindowUpdate
 *  Description   : This function will query the current PlayBack window start time and end time.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RTSPGetPlayBackWindowUpdate (uint32_t  session_handle);

#endif /* RTSP_API_H */















