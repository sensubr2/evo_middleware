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
*  File Name           :  rtspcomm.c
*  Author              :  Mohammed Nazeel
*  Originated          :
*
*  Description         : RTSP Communication module.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
*
******************************************************************************/

#include <string.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef CDI
#include <arpa/inet.h>
#endif

#include "rtsptype.h"
#include "rtspdef.h"
#include "rtspintf.h"

#include "rtspeng.h"
#include "rtspsess.h"
#include "rtspcomm.h"
#include "rtspsock.h"
#include "rtspstd.h"


static uint16_t CreateRTSPCommand(RTSP_SESSION * session, RTSP_COMMAND command, char_t *command_line);
static uint16_t CreateOptionsMethod(RTSP_SESSION * session, char_t * command_line);
static uint16_t CreateSetupMethod(RTSP_SESSION * session, char_t * command_line);
static uint16_t CreateDescribeMethod(RTSP_SESSION *session , char_t* command_line);
static uint16_t CreatePlayMethod(RTSP_SESSION * session,char_t * command_line);
static uint16_t CreatePauseMethod(RTSP_SESSION * session,char_t * command_line);
static uint16_t CreateTeardownMethod(RTSP_SESSION * session,char_t * command_line);
static uint16_t CreateGetParameterMethod(RTSP_SESSION * session,char_t * command_line);
static uint16_t  CreatePingMethod(RTSP_SESSION * session,char_t * command_line);
static uint16_t CreateAnnounceMethod(RTSP_SESSION * session,char_t * command_line);
static uint16_t CreateHeaders (RTSP_SESSION * session,char_t* command_line,RTSP_COMMAND command);

static uint16_t ProcessDescribe(RTSP_SESSION * session,char_t* response);
static uint16_t ProcessSetup(RTSP_SESSION * session,char_t* response);
static uint16_t ProcessGet_Parameter(RTSP_SESSION * session,char_t * response);
/*	
static uint16_t ProcessOptions(char_t* response);
static uint16_t ProcessSDP(RTSP_SESSION * session,char_t* response);
*/
static uint16_t ProcessPause(RTSP_SESSION * session,char_t* response);
static uint16_t ProcessPlay(RTSP_SESSION *session, char_t * server_message);
uint16_t ProcessAnnounce(RTSP_SESSION * session,char_t* response);
static uint16_t ParseHeaders(RTSP_SESSION * session,char_t* response,RTSP_COMMAND command);
/*CQ ULive01496668*/
static uint32_t ExtractSequence(char_t *s);

/*******************************************************************************
 *
 *  Function Name : SendRTSPCommand
 *  Description   : This function will perform the message sending process.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        RTSP_COMMAND command : the command to be send.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t SendRTSPCommand(RTSP_SESSION * session, RTSP_COMMAND command)
{

    int16_t sent_count = -1;
    uint16_t status = RTSP_ERR_OK;
    char_t rtsp_command_line[COMMAND_LINE_LENGTH];
    uint8_t retry_count=0;
    int32_t socket;

    CreateRTSPCommand(session, command, rtsp_command_line);
    /* Send RTSP command to server */
    if(session->rtsp_info.state==SM_INIT)
        {
         socket=session->rtsp_info.server_info[session->current_server].test_sock;
        }
    else
        {
        socket=session->rtsp_socket_desc;
        }
    do
        {
            if(session->rtsp_info.configuration.sock_type==TCP_TYPE)
                {
                    sent_count=RtspSocketSend(socket,session->rtsp_info.configuration.sock_type,NULL, rtsp_command_line);
                }
            else
                {
                    rtsp_sockaddr_in sa;
                    memset(&sa,0,sizeof(rtsp_sockaddr_in));
                    sa.sin_addr.S_un.S_addr = session->rtsp_info.server_info[session->current_server].ip_address;
                    sa.sin_family = AF_INET;
                    sa.sin_port = htons(session->rtsp_info.server_info[session->current_server].server_port);
                    sent_count=RtspSocketSend(socket,session->rtsp_info.configuration.sock_type,&sa, rtsp_command_line);

                }
            retry_count++;
        }while(sent_count == -1 && retry_count<1);

/*
    When remote server closes the connection, usually send returns
    0 and raises sigpipe. we are handingly sigpipe in ucosopt.c and this would result
    in not closing the socket for ever.
*/
    if((sent_count == -1 )|| (sent_count == 0))
        {
           status = RTSP_ERR_MESSAGE_SENDING_FAILED;
        }
    RTSP_DEBUG_MESSAGE(("\nRTSP Command send: %s\n",rtsp_command_line));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateRTSPCommand
 *  Description   : This function will Create the RTSP message .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        RTSP_COMMAND command : the command to be send.
 *                        char_t *command_line : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static uint16_t CreateRTSPCommand(RTSP_SESSION * session, RTSP_COMMAND command, char_t *command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    switch(command)
        {
            case DESCRIBE:
            status=CreateDescribeMethod(session, command_line);
            break;

            case OPTIONS:
            status= CreateOptionsMethod(session, command_line);
            break;

            case PLAY:
            status=CreatePlayMethod(session, command_line);
            break;

            case SETUP:
            status=CreateSetupMethod(session, command_line);
            break;

            case PAUSE:
            status=CreatePauseMethod(session, command_line);
            break;

            case TEARDOWN:
            status=CreateTeardownMethod(session, command_line);
            break;

            case GET_PARAMETER:
            status=CreateGetParameterMethod(session, command_line);
            break;

            case PING:
            status=CreatePingMethod(session, command_line);
            break;

            case ANNOUNCE:
            status=CreateAnnounceMethod(session, command_line);
            break;

            case COMMAND_NONE:/*lint fall through intentional*/
            case SET_PARAMETER:/*lint fall through intentional*/
            case REDIRECT:
            break;
        }
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateOptionsMethod
 *  Description   : This function will create the options method.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *command_line : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static uint16_t CreateOptionsMethod(RTSP_SESSION * session, char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    strcpy((char_t *)command_line,(const char_t*)OPTIONS_COMMAND);
    strcat((char_t *)command_line,(const char_t*)"*");
    strcat((char_t *)command_line, (const char_t *)PROTOCOL_VERSION);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    CreateHeaders(session,command_line,OPTIONS);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateSetupMethod
 *  Description   : This function will create the Setup method.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *command_line : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
static uint16_t CreateSetupMethod(RTSP_SESSION * session, char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t temp_url[MAX_RTSP_URL_LENGTH] = {0};
    uint32_t url_len = 0; /* ULive01298551 */
    
    strcpy((char_t *)command_line, (const char_t *)SETUP_COMMAND);
    if(session->rtsp_info.num_streams > 1)
        {
            url_len = strlen((const char_t*)session->rtsp_info.video_track_url);
            memcpy(temp_url,(const void  *) session->rtsp_info.video_track_url, url_len);

            url_len = strlen((const char_t*)session->rtsp_info.audio_track_url);
            memcpy(temp_url, (const void  *)session->rtsp_info.audio_track_url, url_len);
        }
    else
        {
            url_len = strlen((const char_t*)session->rtsp_info.server_info[session->current_server].rtsp_url);
            memcpy(temp_url, (const void*)session->rtsp_info.server_info[session->current_server].rtsp_url, url_len);
        }
    temp_url[url_len] = '\0';
    
    strcat((char_t *)command_line, (const char_t *)temp_url);
    if(KBW_HARMONIC_EVENTIS == session->rtsp_info.configuration.vsc_params.vendor_type)
    {
        strcat((char_t *)command_line,"/;purchaseToken=");
        strcat((char_t *)command_line,session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.purchase_token);
    }
    strcat((char_t *)command_line, (const char_t *)PROTOCOL_VERSION);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    CreateHeaders(session,command_line,SETUP);                          /* header   */
    strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateDescribeMethod
 *  Description   : This function will create the Describe method.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *command_line : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
static uint16_t CreateDescribeMethod(RTSP_SESSION *session , char_t* command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    strcpy((char_t *)command_line, (const char_t *)DESCRIBE_COMMAND);
    strcat((char_t *)command_line, (const char_t *)session->rtsp_info.server_info[session->current_server].rtsp_url);
    strcat((char_t *)command_line, (const char_t *)PROTOCOL_VERSION);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    CreateHeaders(session,command_line,DESCRIBE);                               /*  header  */
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);       /*  End     */
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreatePlayMethod
 *  Description   : This function will create the Play method.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *command_line : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static uint16_t CreatePlayMethod(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    strcpy((char_t *)command_line,(const char_t *) PLAY_COMMAND);
    strcat((char_t *)command_line, (const char_t *)session->rtsp_info.control_track_url);
    strcat((char_t *)command_line, (const char_t *)PROTOCOL_VERSION);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    CreateHeaders(session,command_line,PLAY);                                   /*  header  */
    strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreatePauseMethod
 *  Description   : This function will create the Pause method.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *command_line : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static uint16_t CreatePauseMethod(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    strcpy((char_t *)command_line, (const char_t *)PAUSE_COMMAND);
    strcat((char_t *)command_line, (const char_t *)session->rtsp_info.control_track_url);
    strcat((char_t *)command_line, (const char_t *)PROTOCOL_VERSION);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    CreateHeaders(session,command_line,PAUSE);                                  /*  header  */
    strcat((char_t *)command_line,(const char_t *) NEW_LINE);        /*  End     */
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateTeardownMethod
 *  Description   : This function will create the Teardown method.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *command_line : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static uint16_t  CreateTeardownMethod(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    strcpy((char_t *)command_line, (const char_t *)TEARDOWN_COMMAND);
    strcat((char_t *)command_line, (const char_t *)session->rtsp_info.control_track_url);
    strcat((char_t *)command_line, (const char_t *)PROTOCOL_VERSION);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    CreateHeaders(session,command_line,TEARDOWN);                                   /*  header  */
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);           /*  End     */
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateGetParameterMethod
 *  Description   : This function will create the GetParameter method.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *command_line : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static uint16_t  CreateGetParameterMethod(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    strcpy((char_t *)command_line,(const char_t*)GET_PARAMETER_COMMAND);
    if(session->rtsp_info.configuration.vsc_params.vendor_type==GET_TANDBERG_CISCO)
        {
            strcat((char_t *)command_line, (const char_t *)"*");
        }
    else
        {
            strcat((char_t *)command_line, (const char_t *)session->rtsp_info.control_track_url);
        }
    strcat((char_t *)command_line, (const char_t *)PROTOCOL_VERSION);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    CreateHeaders(session,command_line,GET_PARAMETER);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreatePingMethod
 *  Description   : This function will create the Ping method.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *command_line : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static uint16_t  CreatePingMethod(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status= (uint16_t)RTSP_ERR_OK;

    strcpy((char_t *)command_line,(const char_t*)PING_COMMAND);
    strcat((char_t *)command_line, (const char_t *)session->rtsp_info.control_track_url);
    strcat((char_t *)command_line, (const char_t *)PROTOCOL_VERSION);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    CreateHeaders(session,command_line,PING);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateAnnounceMethod
 *  Description   : This function will create the Announce method.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *command_line : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static uint16_t  CreateAnnounceMethod(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    strcpy((char_t *)command_line,(const char_t*)PROTOCOL_VERSION);
    strcat((char_t *)command_line, " 200 OK");
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    CreateHeaders(session,command_line,ANNOUNCE);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    return status;

}



/*******************************************************************************
 *
 *  Function Name : CreateHeaders
 *  Description   : This function will create the Headers.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *command_line : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static uint16_t CreateHeaders (RTSP_SESSION * session,char_t* command_line,RTSP_COMMAND command)
{

    HEADER_HANDLER *h=NULL;
    uint16_t status=RTSP_ERR_OK;
    const uint16_t *header_list = NULL;
    uint8_t FoundHandler=_FALSE;
    uint16_t i=0;

    while(session->rtsp_info.request_handler[i].method!=COMMAND_NONE)
        {
            if(session->rtsp_info.request_handler[i].method==command)
                {
                    header_list = session->rtsp_info.request_handler[i].method_headers;
                    break;
                }
            i++;
        }

    i=0;
    if(header_list)
    {
        while(*(header_list+i)!=RTSP_HEADER_NONE)
        {
            h=(HEADER_HANDLER *)session->rtsp_info.req_header_handler;
            if(h)
                {
                    while(h->Handler)
                        {
                            if(h->header ==*(header_list+i))
                                {
                                    status = (*h->Handler)(session,command_line);
                                    FoundHandler=_TRUE;
                                    break;
                                }
                            h++;
                        }
                }
            i++;
        }
    }    
    return status;

}


/*******************************************************************************
 *
 *  Function Name : RecieveRTSPMessage
 *  Description   : This function will Recieve the RTSP message from server.
 *  Parameters    : int32_t socket_desc: socket to read from
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/


uint16_t RecieveRTSPMessage(int32_t socket_desc,SOCK_TYPE socktype,char_t * server_message)
{
    /* CQ587507 */
    int32_t count=0;
    /* Recieve the message */
    count=RtspSocketRecieve (socket_desc,socktype,server_message);
    if(count!=-1 && count)
        {
            return RTSP_ERR_OK;
        }
    else
        {
            return RTSP_ERR_SOCKET_ERROR;
        }
}

/*******************************************************************************
 *
 *  Function Name : RtspParseCommand
 *  Description   : This function will Parse the RTSP message from server.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RtspParseCommand(RTSP_SESSION *session,char_t * server_message)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    switch(session->rtsp_info.rpq[session->rtsp_info.active_rpq_entry].command)
        {
            case DESCRIBE:
            status=ProcessDescribe(session, server_message);
            break;
            case SETUP:
            status= ProcessSetup(session,server_message);
            break;
            case GET_PARAMETER:
            status = ProcessGet_Parameter(session,server_message);
            break;
            case PLAY:
            status=ProcessPlay(session,server_message);
            break;
            case PAUSE:
            status=ProcessPause(session,server_message);
            break;
            case PING:
            /* No Need to parse the response */
            break;
            case COMMAND_NONE: /*lint fall through intentional*/
            case OPTIONS: /*lint fall through intentional*/
            case TEARDOWN: /*lint fall through intentional*/
            case ANNOUNCE: /*lint fall through intentional*/
            case SET_PARAMETER: /*lint fall through intentional*/
            case REDIRECT:
            break;
        }
    return status;

}

/*******************************************************************************
 *
 *  Function Name : ProcessDescribe
 *  Description   : This function will Parse the Describe response .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
static uint16_t ProcessDescribe(RTSP_SESSION * session,char_t* response)
{
    uint16_t status = (uint16_t)RTSP_ERR_OK;
    status=ParseHeaders(session,response,DESCRIBE);
    return status;


}

/*******************************************************************************
 *
 *  Function Name : ProcessSetup
 *  Description   : This function will Parse the Setup response .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
static uint16_t ProcessSetup(RTSP_SESSION * session,char_t* response)
{
    uint16_t status = (uint16_t)RTSP_ERR_OK;
    
    status=ParseHeaders(session,response,SETUP);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessGet_Parameter
 *  Description   : This function will Parse the GET_PARAMETER response .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
static uint16_t ProcessGet_Parameter(RTSP_SESSION * session,char_t* response)
{

    uint16_t status = (uint16_t)RTSP_ERR_OK;
    if(ASSET_TSTV == session->rtsp_info.asset_type)
    {
        status=ParseHeaders(session,response,GET_PARAMETER);
    }
    return status;

}


/*******************************************************************************
 *
 *  Function Name : ProcessPlay
 *  Description   : This function will Parse the Play response .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
static uint16_t ProcessPlay(RTSP_SESSION *session, char_t * response)
{

    uint16_t status = (uint16_t)RTSP_ERR_OK;
    status=ParseHeaders(session,response,PLAY);
    return status;

}

/*******************************************************************************
*
*  Function Name : ProcessPause
*  Description   : This function will Parse the Pause response .
*  Parameters    : RTSP_SESSION * session: pointer to the session
*                        char_t *server_message : Pointer to message.
*  Changes       :
*  Returns       : uint16_t    Status. 0 if OK.
*
******************************************************************************/

static uint16_t ProcessPause(RTSP_SESSION * session,char_t* response)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    status=ParseHeaders(session,response,PAUSE);
    return status;

}

/*******************************************************************************
*
*  Function Name : ProcessPause
*  Description   : This function will Parse the Pause response .
*  Parameters    : RTSP_SESSION * session: pointer to the session
*                        char_t *server_message : Pointer to message.
*  Changes       :
*  Returns       : uint16_t    Status. 0 if OK.
*
******************************************************************************/

uint16_t ProcessAnnounce(RTSP_SESSION * session,char_t* response)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    status=ParseHeaders(session,response,ANNOUNCE);
    return status;

}
/*******************************************************************************
*
*  Function Name : ParseHeaders
*  Description   : This function will Parse the Pause response .
*  Parameters    : RTSP_SESSION * session: pointer to the session
*                        char_t *server_message : Pointer to message.
*  Changes       :
*  Returns       : uint16_t    Status. 0 if OK.
*
******************************************************************************/

static uint16_t ParseHeaders(RTSP_SESSION * session,char_t* response,RTSP_COMMAND command)
{

    HEADER_HANDLER *h=NULL;
    uint16_t status=RTSP_ERR_OK;
    const uint16_t *header_list = NULL;
    uint8_t FoundHandler=_FALSE;
    uint16_t i=0;

    while(session->rtsp_info.response_handler[i].method!=COMMAND_NONE)
        {
            if(session->rtsp_info.request_handler[i].method==command)
                {
                    header_list = session->rtsp_info.response_handler[i].method_headers;
                    break;
                }
            i++;
        }

    i=0;
    if(header_list)
    {
        while(*(header_list+i)!=RTSP_HEADER_NONE)
        {
            h=(HEADER_HANDLER *)session->rtsp_info.resp_header_handler;
            while(h->Handler)
                {
                    if(h->header ==*(header_list+i))
                        {
                            status = (*h->Handler)(session,response);
                            FoundHandler=_TRUE;
                            break;
                        }
                    h++;
                }
            i++;
        }
    }    
    return status;

}
/*******************************************************************************
 *
 *  Function Name : IsServerRequest
 *  Description   : This function will verify whether the message from server is response
 *                        request
 *  Parameters    : RTSP_COMMAND * command : The command (out)
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint8_t   if>1 server request
 *
 ******************************************************************************/

uint8_t IsServerRequest(RTSP_SESSION * session,char_t *message, RTSP_COMMAND * command)
{

    char_t* str=NULL;
    uint8_t result=0;

    str=(char_t*)strstr((const char_t *)message,(const char_t*)"ANNOUNCE");
    if(str==NULL)
        {
            str=(char_t*)strstr((const char_t*)message,(const char_t*)"REDIRECT");
            if(str==NULL)
                {
                    result=RESPONSE_TO_REQUEST;
                }
            else
                {
                    *command=REDIRECT;
                    result=ANNOUNCEMENT;
                }
        }
    else
        {
            *command=ANNOUNCE;
            result= ANNOUNCEMENT;
        }

    /* Ok this is added to make sure that an rtsp response is not piggy backed on
    Announce or redirect . if it is return 2 , which means both response and announce is there */

    if((!IsPlayQueueEmpty(session)) && (result==ANNOUNCEMENT))
        {
            str=(char_t*)strstr((const char_t *)message,(const char_t*)"CSeq: ");
            if(str)
                {
                    str = str + ( sizeof("CSeq: ")-1 );
                    /*CQ ULive01496668
                    if(IsSequenceValid(session, atoi(&str[0])))
                       */
                    if(IsSequenceValid(session, ExtractSequence(&str[0])))
                        {
                            /* Found the response */
                            result=RESPONSE_AND_ANNOUNCE;
                        }
                    else
                        {
                            /*check again. That would have been the ANNOUNCe seq no*/
                            str=(char_t*)strstr((const char_t *)str,(const char_t*)"CSeq: ");
                            if(str)
                                {
                                    str = str + ( sizeof("CSeq: ")-1 );
                                    /*CQ ULive01496668
                    if(IsSequenceValid(session, atoi(&str[0])))
                       */
                                    if(IsSequenceValid(session, ExtractSequence(&str[0])))
                                        {
                                            /* Found the response */
                                            result=RESPONSE_AND_ANNOUNCE;
                                        }
                                }

                        }
                }
        }

    return result;

}

/*******************************************************************************
 *
 *  Function Name : GetServerMessagePointers
 *  Description   : This function will get the corresponding locations for server response
                           and announce .
 *
 *  Parameters    : char *server_message
 *                        char **server_announce_message.
                           char **server_response_message
                           RTSP_COMMAND command
 *  Changes       :
 *  Returns       : uint8_t   if>1 sequence no is correct.
 *
 ******************************************************************************/

void GetServerMessagePointers(char *server_message,char **server_announce_message,char **server_response_message,RTSP_COMMAND command)
{
    char *str;
    if(command==REDIRECT)
        {
             *server_announce_message=(char_t*)strstr((const char_t *)server_message,(const char_t*)"REDIRECT");
        }
    else
        {
             *server_announce_message=(char_t*)strstr((const char_t *)server_message,(const char_t*)"ANNOUNCE");
        }
    if(server_message == *server_announce_message)
        {
            str=(char_t*)strstr((const char_t *)server_message,(const char_t*)"\r\n\r\n");

            if(str)
            {
                *server_response_message=(str+(sizeof("\r\n\r\n")-1));
            }
        }
    else
        {
            *server_response_message=server_message;
        }

}

/*******************************************************************************
 *
 *  Function Name : GetNumberOfConcatenatedMessages
 *  Description   : This function will get the no of messages concatenated.
 *
 *  Parameters    : char *server_message
 *
 *  Changes       :
 *  Returns       : uint8_t
 *
 ******************************************************************************/
uint8_t GetNumberOfConcatenatedMessages(char * server_message)
{

    char_t* string,*temp;
    uint8_t count=0;

    if(server_message!=NULL)
        {
            temp=server_message;
            do
                {
                    string = (char_t *)strstr((const char_t *)temp, (const char_t *)"CSeq: ");
                    if(string ==NULL)
                        {
                            string = (char_t *)strstr((const char_t *)temp, (const char_t *)"Cseq: ");
                        }
                    if(string)
                        {
                            count++;
                            string++;
                            temp=string;
                        }

                }while(string);

        }
    return count;

}

/*******************************************************************************
 *
 *  Function Name : GetNextMessage
 *  Description   : This function will get the no of messages concatenated.
 *
 *  Parameters    : char *server_message
 *                  uint8_t count
 *
 *  Changes       :
 *  Returns       : uint32_t   sequence no
 *
 ******************************************************************************/

void GetNextMessage(char **server_message,uint8_t count)
{

    char_t *string = NULL,*temp = NULL;


    if(server_message && *server_message)
    {
        temp=*server_message;
        do
        {
            count--;
            string = (char_t *)strstr((const char_t *)temp, (const char_t *)"RTSP/1.0 ");
            if(string)
            {

                if(!count)
                {
                    temp = string;
                    break;
                }
                else
                {
                    temp=string + ( sizeof("RTSP/1.0 ")-1 );;
                }
            }
        }while(string);
        *server_message = temp;
    }

}


/*******************************************************************************
 *
 *  Function Name : GetCseqNumberfromMessage
 *  Description   : This function will get the no of messages concatenated.
 *
 *  Parameters    : char *server_message
 *                  uint8_t count
 *
 *  Changes       :
 *  Returns       : uint32_t   sequence no
 *
 ******************************************************************************/

uint32_t GetCseqNumberfromMessage(char *server_message)
{

    char_t* string = NULL,*temp = NULL;
    uint32_t  sequence=0;

    if(server_message)
    {
        temp=server_message;

        string = (char_t *)strstr((const char_t *)temp, (const char_t *)"CSeq: ");

        if(string)
        {
            string = string + ( sizeof("CSeq: ")-1 );
            if(string != NULL )
            {
                sequence = ExtractSequence(&string[0]);
            }
        }
    }
    return sequence;
}

/*******************************************************************************
 *
 *  Function Name : GetResponseStatus
 *  Description   : This function will get the response status .
 *
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t * message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t
 *
 ******************************************************************************/

uint16_t GetResponseStatus(RTSP_SESSION * session,char_t * message)
{
    char_t* status_code  = NULL;
    uint16_t status=(uint16_t)RTSP_ERR_OK;

    status_code = (char_t *)strstr((const char_t *)message, " ");
    if(status_code)
    {
        status_code++;
        
        switch(*status_code)
        {
            case '2':
            status=(uint16_t)RTSP_ERR_OK;
            break;

            case '3':
            status=(uint16_t)RTSP_ERR_REDIRECT;
            break;

            case '4':
            status=(uint16_t)RTSP_ERR_CLIENT_ERROR;
            break;

            case '5':
            status=(uint16_t)RTSP_ERR_SERVER_ERROR;
            break;

            case '6':
            status=(uint16_t)RTSP_SELF_DEFINED_ERROR;
            break;

        }
        session->rtsp_info.response_status_code=atoi(status_code);
    }
    return status;

}


/*******************************************************************************
 *
 *  Function Name : RtspExtractServerLoad
 *  Description   : This function will Extract the server load value.
 *
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t * server_response_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t
 *
 ******************************************************************************/

 uint16_t RtspExtractServerLoad(RTSP_SESSION *session,char *server_response_message)
{
    char_t * string;
    uint16_t status=(uint16_t)RTSP_ERR_OK;

    string = (char_t *)strstr((const char_t *)server_response_message, (const char_t *)"a=ServerLoad:");
    if(string )
        {
            string = string+(sizeof("a=ServerLoad:")-1);
            session->rtsp_info.server_info[session->current_server].server_load=atoi(string);
        }
    else
        {
            session->rtsp_info.server_info[session->current_server].server_load=0xfffffffe;
        }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : IsSequenceValid
 *  Description   : checks whether the sequence no is valid for the session..
 *
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                      uint32_t sequence no
 *  Changes       :
 *  Returns       : bool true or false
 *
 ******************************************************************************/

bool IsSequenceValid(RTSP_SESSION *session,uint32_t sequence)
{
    if(session!=NULL)
    {

        uint8_t i=0;
        for(i=0;i<MAX_SIZE_OF_PLAY_QUEUE;i++)
            {
                if(session->rtsp_info.rpq[i].sequence==sequence)
                    {
                        return _TRUE;
                    }
            }
    }
    return _FALSE;
}

/*******************************************************************************
 *
 *  Function Name : ExtractSequence
 *  Description      : This function is the custom implementation of atoi for 32 bit unsigned int.
 *  Parameters      : char_t  to be converted into string
 *
 *  Changes       :
 *  Returns       : uint32_t    Status. 0 if OK.
 *
 ******************************************************************************/
static  uint32_t ExtractSequence(char *s)
{
   int i;
   uint32_t num=0;
   unsigned char *p = (unsigned char*)s;

   for(i=0;p[i];i++)
   {
      if(p[i]==' ')
      {
         continue;
      }  
         else 
      {
         break;
      }
         
   }

   for(;p[i] && p[i]>='0' && p[i]<='9';i++)
   { 
      num=num*10 + p[i]-'0';
   }
   return num;

}


