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
*  File Name           :  rtspsess.h
*  Author              :  Mohammed Nazeel 
*  Originated          :  
*
*  Description         : RTSP Session information header file
*                               
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  
*
******************************************************************************/
#ifndef RTSP_SESSION_H
#define RTSP_SESSION_H

/* ULive01264275 */
#define HB_RATIO_SEACHANGE 0.75 /* for Seachange VOD */

void RtspSetSessionhandles(void);
void RtspSessionResetDatastructure(RTSP_SESSION * session, uint8_t reset_server_info);
RTSP_SESSION * RtspGetSessionFromSessionHandle ( uint32_t  session_handle);
RTSP_SESSION * RtspGetSessionFromSocket ( int32_t  socket);
RTSP_SESSION * RtspGetSessionFromTimerId( uint32_t timer_id); /* ULive01717772 */
uint16_t RtspSessionSetSessionId(RTSP_SESSION * session,char_t * response);
uint16_t RtspSessionSetRTSPVideoURL(RTSP_SESSION * session, char_t * response);
uint16_t RtspSessionSetRTSPAudioURL(RTSP_SESSION * session, char_t * response);
uint16_t RtspSessionSetRTSPControlURL(RTSP_SESSION * session, char_t * response);
uint16_t RtspSetSessionTimeout(RTSP_SESSION * session, char_t * response);
uint16_t RtspSessionSetServerInformation( uint32_t  session_handle, char_t * rtsp_url , char_t * ip_address, char_t * port , uint8_t priority);  
uint16_t RtspSessionGetServerInformation(uint32_t  session_handle, char_t *rtsp_url, uint32_t  *server_ip, uint16_t * port, uint8_t priority);
void RtspUpdateStreamStatus(RTSP_SESSION * session , uint32_t event);
 void RtspRegisterMethodList(RTSP_SESSION *session,VENDOR_TYPE vendor_type);
void RtspRestartPingTimer(RTSP_SESSION *session); /* ULive01471679 */

#endif /* RTSP_SESSION_H */

