/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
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
*  File Name           :  rtspstd.c
*  Author              :  Mohammed Nazeel
*  Originated          :  
*
*  Description         : RTSP standard definitions.
*                               
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
* 
*
******************************************************************************/
#ifndef RTSP_STD_H
#define RTSP_STD_H

uint16_t CreateDefaultAcceptHeader ( RTSP_SESSION * session,char_t * command);
uint16_t CreateDefaultCseqHeader ( RTSP_SESSION * session, char_t * command);
uint16_t CreateDefaultConnection_Header ( RTSP_SESSION * session,char_t * command);
uint16_t CreateDefaultRangeHeader (  RTSP_SESSION * session,char_t * command );
uint16_t CreateDefaultScaleHeader ( RTSP_SESSION * session,char_t * command);
uint16_t CreateDefaultSessionHeader (  RTSP_SESSION * session,char_t * command);
uint16_t CreateDefaultTransportHeader ( RTSP_SESSION * session,char_t * command);
uint16_t CreateDefaultUserAgentHeader ( RTSP_SESSION * session, char_t * command);
uint16_t CreateDefaultSpeedHeader( RTSP_SESSION * session, char_t * command_line);
uint16_t CreateDefaultRTP_InfoHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t CreateDefaultAuthorizationHeader ( RTSP_SESSION * session,char_t * command);
uint16_t CreateDefaultSTokenHeader ( RTSP_SESSION * session,char_t * command_line);
uint16_t CreateDefaultRequireHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t CreateDefaultStreamCtrlProtoHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t CreateDefaultClientSessionIdHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t CreateDefaultContentTypeHeader(RTSP_SESSION * session,char_t * command_line);

uint16_t ProcessDefaultXnoticeHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t ProcessDefaultSessionHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t ProcessGVSessionHeader(RTSP_SESSION * session,char_t * command_line); /* ULive01471679 */
uint16_t ProcessDefaultRangeHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t ProcessDefaultScaleHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t ProcessDefaultSpeedHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t ProcessDefaultTransportHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t ProcessDefaultSDP(RTSP_SESSION * session,char_t* response);
uint16_t ProcessDefaultCseqHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t ProcessDefaultWWWAuthenticateHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t ProcessDefaultSTokenHeader(RTSP_SESSION * session,char_t * command_line);

uint32_t NPTToMilliseconds(char_t* timeNPT);
uint32_t RtspCalculateDuration(char_t * timeString);

#endif /* RTSP_STD_H*/
