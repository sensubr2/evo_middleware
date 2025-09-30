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
*  File Name           :  rtspnat.h
*  Author              :  Abhishek N
*  Originated          :  The rtsp nat module
*
*  Description         : RTSP NAT will be handled here
*                               
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  
*
******************************************************************************/


#ifndef RTSP_NAT_H
#define RTSP_NAT_H

uint32_t RtspNATCreateSocket(uint16_t client_port);
uint16_t RtspNATSendFirewallPinch(RTSP_SESSION * session);
uint16_t RtspNATRecieveMessage(int32_t socket,char_t * buffer);
uint16_t RtspNATParseRTPHeader(RTSP_SESSION * session , char_t * message);
uint16_t RtspNATParseRTPBody(RTSP_SESSION * session , char_t * message);


#endif  /*RTSP_NAT_H */







