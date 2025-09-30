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
*  File Name           :  rtspcomm.h
*  Author              :  Mohammed Nazeel
*  Originated          :
*
*  Description         : RTSP Communication module  header file.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
*
******************************************************************************/
#ifndef RTSP_COMMON_H
#define RTSP_COMMON_H




/* Send Functions */
uint16_t SendRTSPCommand(RTSP_SESSION * session, RTSP_COMMAND command);


/* Reciever functions */
uint16_t RecieveRTSPMessage(int32_t socket_desc,SOCK_TYPE socktype,char_t * server_message);
uint16_t  RtspParseCommand(RTSP_SESSION *session,char_t * server_message);

/*helper Functions*/

uint8_t IsServerRequest(RTSP_SESSION * session,char_t *message, RTSP_COMMAND * command);
bool CheckSequence(RTSP_SESSION * session,char_t * response);
uint16_t GetResponseStatus(RTSP_SESSION * session,char_t * message);
uint32_t  ExtractAnnounceEvent(RTSP_SESSION * session,char_t *server_message);

void GetServerMessagePointers(char *server_message,char **server_announce_message,char **server_response_message,RTSP_COMMAND command);
bool IsSequenceValid(RTSP_SESSION *session,uint32_t sequence);
uint16_t RtspExtractServerLoad(RTSP_SESSION *session,char *server_response_message);
uint8_t GetNumberOfConcatenatedMessages(char * server_message);
uint32_t GetCseqNumberfromMessage(char *server_message);
void GetNextMessage(char **server_message,uint8_t count);


uint16_t ProcessAnnounce(RTSP_SESSION * session,char_t* response);
uint16_t NDSRtspAuthenticateUser(AUTHORISE_DATA * auth_data);
uint16_t RtspClientAutherisationFinished(RTSP_SESSION *session);
uint16_t  RtspGetWindowUpdate (uint32_t session_handle) ;

#endif /*RTSP_COMMON_H */

