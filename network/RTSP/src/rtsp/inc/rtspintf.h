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
*  Task/Module Name    : RTSP
*  File Name           :  rtspintf.h
*  Author              :  Mohammed Nazeel
*  Originated          :
*
*  Description         : RTSP Client Generic interface.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
*
******************************************************************************/

#ifndef RTSP_INTERFACE_H
#define RTSP_INTERFACE_H

#define MAX_NO_OF_SESSIONS  2

typedef enum _RESPONSE
{
    RESPONSE_NOT_EXPECTED,
    RESPONSE_OK,
    RESPONSE_AWAITED,
    RESPONSE_TIMEDOUT,
    RESPONSE_ERROR
} RESPONSE_STATUS;


typedef struct auth_data
{
char_t username[AUTH_USERNAME_LENGTH];
char_t nonce[AUTH_RESPONSE_LENGTH];
char_t response[AUTH_NONCE_LENGTH];
char_t Stoken[AUTH_STOKEN_LENGTH];
}AUTHORISE_DATA;


#define EV_RTSP_START_SESSION             1003
#define EV_RTSP_STOP_SESSION               1004
#define EV_RTSP_FAST_FORWARD              1007
#define EV_RTSP_FAST_BACKWARD            1008
#define EV_RTSP_SERVER_MESSAGE           1012
#define EV_RTSP_TIMER                              1014
#define EV_RTSP_GET_SDP                          1015
#define EV_RTSP_REDIRECT                        1018
#define EV_RTSP_CONFIGURE_SESSION     1021

/* the below values should not clash with the events defined in rtsptype.h */

#define EV_RTSP_CLIENT_AUTHORISATION           (1033)
#define EV_RTSP_ERR_SRM_AUTHORIZATION_FAIL     (1034)
#define EV_RTSP_SRM_PING                       (1035)


void RtspInitialise (void);
uint32_t RtspSessionCreate (void);
uint16_t RtspSetContentUrl (uint32_t session_handle, Content_URL *cont_url_list,uint8_t cont_url_list_len );
uint16_t  RtspCopyConfigurationParameters(uint32_t session_handle,RTSP_CONFG_PARAMS * configuration);
uint16_t RtspConfigureSession (uint32_t  session_handle);
uint16_t RtspSetSessionConfigurationParameter (uint32_t  session_handle, PARAM_TYPE parameter, void * value);
uint16_t RtspGetSDPInfo(uint32_t session_handle);
uint16_t RtspStartSession (uint32_t session_handle);
uint16_t RtspStartPlay (uint32_t session_handle);
uint16_t RtspPlayEx(uint32_t  session_handle, PLAY_EX play);
uint16_t RtspPause (uint32_t session_handle);
uint16_t RtspResumePlay (uint32_t session_handle);
uint16_t RtspFastForward (uint32_t session_handle,int32_t scale_num,uint32_t scale_denom);
uint16_t RtspFastBackward (uint32_t session_handle,int32_t scale_num,uint32_t scale_denom);
uint16_t RtspGetPositionUpdate (uint32_t session_handle);
uint16_t RtspSetSpeed (uint32_t session_handle,uint8_t speed_num, uint8_t speed_denom);
uint16_t RtspSetPosition (uint32_t session_handle,uint32_t position);
uint16_t RtspGetStreamPosition (uint32_t session_handle, uint32_t *position);
uint16_t RtspGetContentDuration (uint32_t session_handle, uint32_t *duration);
uint16_t RtspStopSession (uint32_t session_handle);
uint16_t RtspDestroySession (uint32_t session_handle, uint8_t forced);
uint16_t RtspGetStreamSpeed (uint32_t session_handle, uint8_t * speed_num, uint8_t * speed_denom);
uint16_t RtspGetStreamState (uint32_t session_handle, STREAM_STATE * state);
uint16_t RtspGetStreamScale (uint32_t session_handle, int32_t * scale_num, uint32_t *scale_denom);
uint16_t RtspGetSessionId (uint32_t session_handle,char_t *session_id);
uint16_t RtspGetSessionTimeout(uint32_t session_handle,uint16_t *session_timeout);
uint16_t RtspGetVendorSpecificParameters(uint32_t session_handle,VENDOR_SPECIFIC_DATA * vs_data);
uint16_t RtspGetContentAuthor (uint32_t session_handle, char_t * author);
uint16_t RtspGetContentTitle (uint32_t session_handle, char_t * title);
uint16_t  RtspGetCurrentSSRCValue (uint32_t session_handle, uint32_t* ssrc);
uint16_t RtspGetLastServerErrorCode(uint32_t session_handle,uint32_t* server_error_code);

uint16_t RtspHandleServerMessage (int32_t  sock);
uint16_t RtspRegisterResponseCallback(uint32_t session_handle, RTSP_RESPONSE_CB function_ptr);
uint16_t RtspUnregisterResponseCallback(uint32_t  session_handle);
uint16_t RtspTimerExpired(uint32_t timer_id); /* ULive01717772 */
bool RtspIsClientAuthorisationRequired(uint32_t session_handle);
bool RtspIsNATTraversalRequired(uint32_t session_handle);
uint16_t RtspNATTraversalInit(uint32_t session_handle);
uint16_t RtspUpdateASXFileBuffer(uint32_t session_handle,uint8_t * asx_buffer,uint16_t asx_buffer_size);
uint16_t RtspUpdateAsxContentUrls(uint32_t  session_handle,uint8_t * url,uint8_t priority);

#ifdef RTSP_DEBUG_ENABLE/* Use this to enable debugging */


#if (defined(RTSP_DEBUG_COMPLETE_LEVEL)||defined(RTSP_DEBUG_ERROR_LEVEL))
#define RTSP_DEBUG_ERROR(x) \
	{ printf x; }
#else
#define RTSP_DEBUG_ERROR(x)      { }
#endif

#if (defined(RTSP_DEBUG_COMPLETE_LEVEL)||defined(RTSP_DEBUG_MESSAGE_LEVEL))
#define RTSP_DEBUG_MESSAGE(x) \
	{ printf x; }
#else
#define RTSP_DEBUG_MESSAGE(x)      { }
#endif

#if (defined(RTSP_DEBUG_COMPLETE_LEVEL)||defined(RTSP_DEBUG_SOCKET_LEVEL))
#define RTSP_DEBUG_SOCKET(x) \
	{ printf x; }
#else
#define RTSP_DEBUG_SOCKET(x)      { }
#endif

#if (defined(RTSP_DEBUG_COMPLETE_LEVEL)||defined(RTSP_DEBUG_TRACE_LEVEL))
#define RTSP_DEBUG_TRACE(x) \
	{ printf x; }
#else
#define RTSP_DEBUG_TRACE(x)      { }
#endif

#else

#define RTSP_DEBUG_ERROR(x)      { }
#define RTSP_DEBUG_MESSAGE(x)   { }
#define RTSP_DEBUG_SOCKET(x)   { }
#define RTSP_DEBUG_TRACE(x)   { }

#endif

#endif /* RTSP_INTERFACE_H*/

