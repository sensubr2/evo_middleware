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
*  File Name           :  rtspsess.c
*  Author              :  Mohammed Nazeel
*  Originated          :
*
*  Description         : RTSP Session information mangaer
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
*
******************************************************************************/

#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef CDI
#include <arpa/inet.h>
#endif

#include "rtspdef.h"
#include "rtsptype.h"
#include "rtspintf.h"
#include "rtspeng.h"
#include "rtspsess.h"
#include "rtspsock.h"
#include "rtsptime.h"

extern const METHOD_HANDLER default_method_request_handler[];
extern const METHOD_HANDLER default_method_response_handler[];
extern const HEADER_HANDLER default_request_header_handler[];
extern const HEADER_HANDLER default_response_header_handler[];

extern const METHOD_HANDLER gv_method_request_handler[];
extern const METHOD_HANDLER gv_method_response_handler[];
extern const HEADER_HANDLER gv_request_header_handler[];
extern const HEADER_HANDLER gv_response_header_handler[];

extern const METHOD_HANDLER dhv_method_request_handler[];
extern const HEADER_HANDLER dhv_request_header_handler[];

extern const METHOD_HANDLER av_method_request_handler[];
extern const METHOD_HANDLER av_method_response_handler[];
extern const HEADER_HANDLER av_request_header_handler[];
extern const HEADER_HANDLER av_response_header_handler[];

/* CQ899404 */
extern const METHOD_HANDLER ngodv_method_request_handler[];
extern const METHOD_HANDLER ngodv_method_response_handler[];
extern const HEADER_HANDLER ngodv_request_header_handler[];
extern const HEADER_HANDLER ngodv_response_header_handler[];

extern const METHOD_HANDLER wenzv_method_request_handler[];
extern const METHOD_HANDLER wenzv_method_response_handler[];
extern const HEADER_HANDLER wenzv_request_header_handler[];
extern const HEADER_HANDLER wenzv_response_header_handler[];
RTSP_SESSION rtsp_session[MAX_NO_OF_SESSIONS];

/*******************************************************************************
 *
 *  Function Name : RtspSetSessionhandles
 *  Description   : This function needs to be called only one time when the RTSP
 *                        client is initialised. This function will generate the session handles
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void RtspSetSessionhandles()
{

    uint32_t i=0;
    for(i=0;i<MAX_NO_OF_SESSIONS;i++)
        {
            rtsp_session[i].session_handle=i;
        }
}

/*******************************************************************************
 *
 *  Function Name : RtspSessionResetDatastructure
 *  Description   : This function will reset the datatstructure associated with a particular session
 *
 *  Parameters    : RTSP_SESSION *session : the session to be reset.
 *                         uint8_t reset_server_info : if >0 , the server related info will also be reset.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/

void RtspSessionResetDatastructure(RTSP_SESSION *session, uint8_t reset_server_info)
{

    uint16_t i = 0;

    session->rtsp_socket_desc = INVALID_SOCKET;
    session->rtsp_info.session_timeout=30;
    session->rtsp_info.ping_timer_id=INVALID_TIMER;
    session->rtsp_info.request_timer_id=INVALID_TIMER;
    session->rtsp_info.position_timer_id = INVALID_TIMER;
    session->current_server=0;
    session->invalid_message_count=0;
    session->rtsp_info.num_streams = 1;
    session->rtsp_info.start_position= 0;
    session->rtsp_info.end_position= 0;
    session->rtsp_info.scale_num= 1;
    session->rtsp_info.scale_denom=1;
    session->rtsp_info.sequence= 0;
    session->rtsp_info.state= SM_NONE;
    session->rtsp_info.last_command = COMMAND_NONE;
    session->rtsp_info.speed_num=1;
    session->rtsp_info.speed_denom=1;
    session->rtsp_info.current_play_position=0;
    session->rtsp_info.presentationDuration=RTSP_DONT_CARE;
    session->rtsp_info.stream_state=0;
    session->rtsp_info.ssrc=1;
    session->rtsp_info.rtsp_resp_CB=NULL;

    session->rtsp_info.configuration.alt_srvr_switching=0;
    session->rtsp_info.configuration.life_time=NEVER_CLOSE;
    session->rtsp_info.configuration.notify_mech=AEN1_NOTIFICATION;
    session->rtsp_info.configuration.response_timeout=10;
    session->rtsp_info.configuration.retries=10;
    session->rtsp_info.configuration.client_details.client_port=2100;
    session->rtsp_info.configuration.ssl=SERVER_PRIORITY;
    session->rtsp_info.configuration.stm=RAW_AVP;
    session->rtsp_info.configuration.use_ssrc=0;
    session->rtsp_info.configuration.dplay.dplay_reqd=_FALSE;
    session->rtsp_info.configuration.sgw_params.is_auth_reqd=_FALSE;
    memset(&session->rtsp_info.configuration.pos_up_params,0,sizeof(POSITION_UPDATE_PARAMS));
    session->rtsp_info.configuration.pos_up_params.pos_parameters.timer_resolution=1000;
    memset(&session->rtsp_info.configuration.nat_traversal,0,sizeof(NAT_TRAVERSAL));
    memset(session->rtsp_info.configuration.sgw_params.sgw_url,0,MAX_RTSP_URL_LENGTH);
    session->rtsp_info.asset_type = ASSET_ANY;

    session->rtsp_info.request_handler=default_method_request_handler;
    session->rtsp_info.response_handler=default_method_response_handler;
    session->rtsp_info.req_header_handler=default_request_header_handler;
    session->rtsp_info.resp_header_handler=default_response_header_handler;
    session->rtsp_info.auth_status=AUTH_NOT_REQUIRED;

    if(reset_server_info)
    {
        for(i = 0; i < MAX_NUMBER_OF_SERVERS; i++)
        {
            memset(session->rtsp_info.server_info[i].rtsp_url, 0, MAX_RTSP_URL_LENGTH);
            session->rtsp_info.server_info[i].configured = 0;
            session->rtsp_info.server_info[i].ip_address = 0L;
            session->rtsp_info.server_info[i].server_port = 0;
            session->rtsp_info.server_info[i].server_load=RTSP_DONT_CARE;
            session->rtsp_info.server_info[i].ttl=RTSP_DONT_CARE;
            session->rtsp_info.server_info[i].test_sock=INVALID_SOCKET;
        }
    }

    memset(session->rtsp_info.configuration.client_details.client_ip,0,MAX_IP_ADDRESS_LENGTH);
    memset(session->rtsp_info.audio_track_url, 0, MAX_RTSP_URL_LENGTH);
    memset(session->rtsp_info.video_track_url, 0, MAX_RTSP_URL_LENGTH);
    memset(session->rtsp_info.control_track_url, 0, MAX_RTSP_URL_LENGTH);
    memset(session->rtsp_info.session_id, 0, SESSION_LENGTH);
    memset(&session->rtsp_info.vs_data,0,sizeof(VENDOR_SPECIFIC_DATA));
    RtspInitPlayQueue(session);

    memset(&session->rtsp_info.auth_data,0, sizeof(AUTHORISE_DATA));




    session->rtsp_info.nat_packets_send = 0;
    session->rtsp_info.nat_server_port = 0;
    session->rtsp_info.nat_socket = INVALID_SOCKET;
    session->rtsp_info.nat_timer = INVALID_TIMER;
    session->rtsp_info.nat_firewall_pinched = _FALSE;
    session->rtsp_info.send_describe = INVALID_RESPONSE;
    session->rtsp_info.tstv_window.window_start_time = 0;
    session->rtsp_info.tstv_window.window_end_time = 0;
    /* CQ899404 */
    /* This is required in case of SCTV Pause TV, this variable is used to manage sending PAUSE
            followed by PLAY when user press PAUSE after entering into PAUSE TV*/
    session->rtsp_info.pause_start =0;




}

/*******************************************************************************
 *
 *  Function Name : RtspGetSessionFromSessionHandle
 *  Description   : This function will get the session datastructure pointer from the session handle.
 *
 *  Parameters    : uint32_t  session_handle : The session handle used by application
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
RTSP_SESSION * RtspGetSessionFromSessionHandle ( uint32_t  session_handle)
{

    uint32_t i;
    RTSP_SESSION * session;
    session=rtsp_session;
    for (i=0;i<MAX_NO_OF_SESSIONS;i++)
        {
            if(rtsp_session[i].session_handle == (session_handle-1)) /* session_handle cannot be zero.*/
                {
                    break;
                }
            session++;
        }
    if(i==MAX_NO_OF_SESSIONS)
        {
            return NULL;
        }
    else
        {
            return session;
        }

}

/*******************************************************************************
 *
 *  Function Name : RtspGetSessionFromSocket
 *  Description   : This function will get the session datastructure pointer from the socket id.
 *
 *  Parameters    : int32_t socket : The socket which is used for communication
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
RTSP_SESSION * RtspGetSessionFromSocket (int32_t socket)
{

    uint32_t  i,j;
    RTSP_SESSION * session;
    session=rtsp_session;
    for (i=0;i<MAX_NO_OF_SESSIONS;i++)
        {
            if(rtsp_session[i].rtsp_socket_desc == socket || rtsp_session[i].rtsp_info.nat_socket == socket) /* session_handle cannot be zero.*/
                {
                    break;
                }
            session++;
        }

    if(i==MAX_NO_OF_SESSIONS)
        {
            session=rtsp_session;
            for (i=0;i<MAX_NO_OF_SESSIONS;i++)
                {
                    for(j=0;j<rtsp_session[i].rtsp_info.configuration.url_count;j++)
                        {
                            if(rtsp_session[i].rtsp_info.server_info[j].test_sock== socket) /* session_handle cannot be zero.*/
                                {
                                    rtsp_session[i].current_server=j;
                                    break;
                                }
                        }
                    if(j==rtsp_session[i].rtsp_info.configuration.url_count)
                        {
                            session++;
                        }
                    else
                        {
                            break;
                        }
                }
        }

    if(i==MAX_NO_OF_SESSIONS)
        {
            return NULL;
        }
    else
        {
            return session;
        }

}


/*******************************************************************************
 *
 *  Function Name : RtspGetSessionFromTimerId
 *  Description   : This function will get the session datastructure pointer from the session handle.
 *
 *  Parameters    : uint32_t  timer_id , timer_id has been changed from uint16_t to uint32_t as part of ULive01717772
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
RTSP_SESSION * RtspGetSessionFromTimerId( uint32_t timer_id)
{

    uint32_t i,j;
    RTSP_SESSION * session;
    session=rtsp_session;
    for (i=0;i<MAX_NO_OF_SESSIONS;i++)
        {
            if(rtsp_session[i].rtsp_info.ping_timer_id== timer_id||rtsp_session[i].rtsp_info.request_timer_id== timer_id || rtsp_session[i].rtsp_info.position_timer_id== timer_id || rtsp_session[i].rtsp_info.nat_timer == timer_id) /* session_handle cannot be zero.*/
                {
                    break;
                }
            else
                {
                    for(j=0;j<MAX_SIZE_OF_PLAY_QUEUE;j++)
                        {
                            if((rtsp_session[i].rtsp_info.rpq[j].request_timer_id==timer_id)&&(rtsp_session[i].rtsp_info.rpq[j].sequence!=0))
                                {
                                    break;
                                }
                        }
                    if(j<MAX_SIZE_OF_PLAY_QUEUE)
                        {
                            break;
                        }
                }
            session++;
        }
    if(i==MAX_NO_OF_SESSIONS)
        {
            return NULL;
        }
    else
        {
            return session;
        }

}



/*******************************************************************************
 *
 *  Function Name : RtspSessionSetServerInformation
 *  Description   : This function will set the server related information.
 *
 *  Parameters    :  uint32_t  session_handle :  The session handle used by application
 *                          char_t * rtsp_url : The pointer to rtsp url
 *                          char_t * ip_address : The pointer to ip address
 *                          char_t * port : The pointer to port value.
 *                          uint8_t priority : The priority of url.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/

/* This function is not currently used */

uint16_t RtspSessionSetServerInformation( uint32_t  session_handle, char_t * rtsp_url , char_t * ip_address, char_t * port , uint8_t priority)
{

    RTSP_SESSION *session = RtspGetSessionFromSessionHandle(session_handle);
    uint16_t status = (uint16_t)RTSP_ERR_OK;

    if(priority < MAX_NUMBER_OF_SERVERS)
        {
            strcpy((char_t *)session->rtsp_info.server_info[priority].rtsp_url, (char_t *)rtsp_url);
            session->rtsp_info.server_info[priority].ip_address = inet_addr((char_t *)ip_address);
            session->rtsp_info.server_info[priority].server_port = atoi((const char_t *)port);
            session->rtsp_info.server_info[priority].configured = 1;
            status = RTSP_ERR_OK;
        }
    return status;

}

  /*******************************************************************************
 *
 *  Function Name : RtspSessionGetServerInformation
 *  Description   : This function will get the server related information.
 *
 *  Parameters    :  uint32_t  session_handle :  The session handle used by application
 *                          char_t * rtsp_url : The pointer to rtsp url
 *                          uint32_t * ip_address : The pointer to ip address
 *                          uint16_t* port : The pointer to port value.
 *                          uint8_t priority : The priority of url.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/

/* This function is not currently used */
uint16_t RtspSessionGetServerInformation(uint32_t  session_handle, char_t *rtsp_url, uint32_t  *server_ip,uint16_t *port, uint8_t priority)
{

    RTSP_SESSION *session = RtspGetSessionFromSessionHandle(session_handle);
    uint16_t status = (uint16_t)RTSP_ERR_OK;

    if((priority < MAX_NUMBER_OF_SERVERS) &&
    ( session->rtsp_info.server_info[priority].configured))
        {
            rtsp_url = (char_t *)&(session->rtsp_info.server_info[priority].rtsp_url[0]);
            *server_ip = session->rtsp_info.server_info[priority].ip_address;
            *port = session->rtsp_info.server_info[priority].server_port;
            status = RTSP_ERR_OK;
        }
    return status;

}

  /*******************************************************************************
 *
 *  Function Name : RtspSessionSetRTSPControlURL
 *  Description   : This function will set control url from Describe / Setup response obtained.
 *
 *  Parameters    :  RTSP_SESSION * session : The pointer to session datastructure.
 *                          char_t * response :   The pointer to the response message,
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/


uint16_t RtspSessionSetRTSPControlURL(RTSP_SESSION * session, char_t * response)
{

    uint16_t init_count = 0, count = 0;
    uint16_t status = (uint16_t)RTSP_ERR_OK;
    char_t *string = response;
    
    memset((void *) session->rtsp_info.control_track_url,0,MAX_RTSP_URL_LENGTH );
    string = (char_t *)strstr((const char_t *)string,(const char_t *) "a=control:");
    if(string)
        {
            string = string + ( sizeof("a=control:")-1 );
        while( !( ( string[count] == '\r' ) ||
                   ( string[count] == '\n' ) ||
                   ( string[count] == '\0' ) ||
                   ( string[count] == ' ' ) ) &&
                 ( count < MAX_RTSP_URL_LENGTH ) )
                {
                    session->rtsp_info.control_track_url[init_count++] = string[count++];
                }
        }
    if(count > 0)
        {
            status = RTSP_ERR_OK;
        }

    return status;

}

 /*******************************************************************************
 *
 *  Function Name : RtspSessionSetRTSPVideoURL
 *  Description   : This function will set video url from Describe / Setup response obtained.
 *
 *  Parameters    :  RTSP_SESSION * session : The pointer to session datastructure.
 *                          char_t * response :   The pointer to the response message,
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/

uint16_t  RtspSessionSetRTSPVideoURL(RTSP_SESSION * session, char_t * response)
{

    uint16_t init_count = 0, count = 0;
    uint16_t  status = (uint16_t)RTSP_ERR_OK;
    char_t *string = NULL;

    init_count = strlen((const char_t*)session->rtsp_info.video_track_url);
    /* CQ899404 */
    memset((void *) session->rtsp_info.video_track_url,0,MAX_RTSP_URL_LENGTH );
    string = (char_t *)strstr((const char_t *)response,(const char_t *) "m=video");
    if(string)
        {
            string = (char_t *)strstr((const char_t *)string,(const char_t *) "a=control:");
            if(string)
                {
                    string = string + ( sizeof("a=control:")-1 );
                    while( !( ( string[count] == '\r' ) ||
                               ( string[count] == '\n' ) ||
                               ( string[count] == '\0' ) ||
                               ( string[count] == ' ' ) ) &&
                             ( count < MAX_RTSP_URL_LENGTH ) )
                        {
                            session->rtsp_info.video_track_url[init_count++] = string[count++];
                        }
                }
        }
    if(count > 0)
        {
            status = RTSP_ERR_OK;
        }
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspSessionSetRTSPAudioURL
 *  Description   : This function will set audio url from Describe / Setup response obtained.
 *
 *  Parameters    :  RTSP_SESSION * session : The pointer to session datastructure.
 *                          char_t * response :   The pointer to the response message,
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/

uint16_t  RtspSessionSetRTSPAudioURL(RTSP_SESSION * session,  char_t * response)
{

    uint16_t  init_count, count = 0;
    uint16_t  status = (uint16_t)RTSP_ERR_OK;
    char_t *string = NULL;

    init_count = strlen((const char_t*)session->rtsp_info.audio_track_url);
    /* CQ899404 */
    memset((void *) session->rtsp_info.audio_track_url,0,MAX_RTSP_URL_LENGTH );
    string = (char_t *)strstr((const char_t *)response, (const char_t *)"m=audio");
    if(string)
        {
            string = (char_t *)strstr((const char_t *)string, (const char_t *)"a=control:");
            if(string)
                {

                    string = string + ( sizeof("a=control:")-1 );
                    while( !( ( string[count] == '\r' ) ||
                               ( string[count] == '\n' ) ||
                               ( string[count] == '\0' ) ||
                               ( string[count] == ' ' ) ) &&
                             ( count < MAX_RTSP_URL_LENGTH ) )
                        {
                            session->rtsp_info.audio_track_url[init_count++] = string[count++];
                        }
                }
        }
    if(count > 0)
        {
            status = RTSP_ERR_OK;
        }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspSessionSetSessionId
 *  Description   : This function will get the session id from Setup response obtained.
 *
 *  Parameters    :  RTSP_SESSION * session : The pointer to session datastructure.
 *                          char_t * response :   The pointer to the response message,
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
uint16_t  RtspSessionSetSessionId(RTSP_SESSION * session, char_t * response)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t * string = NULL;
    uint16_t  count = 0;
    memset(session->rtsp_info.session_id, 0 , sizeof(session->rtsp_info.session_id)); /* clear the session string */
    string = (char_t *)strstr((const char_t *)response, (const char_t *)"Session: ");
    if(string != NULL)
        {
            string = string + ( sizeof("Session: ")-1 );
            while( !( string[count] == '\r' || string[count] == '\n' ||
            string[count] == '\0' || string[count] == ' ' ||
            string[count] == ';' ))
                {
                    session->rtsp_info.session_id[count] = string[count];
                    count++;
                }
            session->rtsp_info.session_id[count] = '\0';
        }
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspSetSessionTimeout
 *  Description   : This function will get the session timeout from Setup response obtained.
 *
 *  Parameters    :  RTSP_SESSION * session : The pointer to session datastructure.
 *                          char_t * response :   The pointer to the response message,
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
uint16_t RtspSetSessionTimeout(RTSP_SESSION * session, char_t * response)
{
    char_t * string = NULL;
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    string = (char_t *)strstr((const char_t *)response, (const char_t *)"timeout=");
    if(string)
        {
            string+=( sizeof("timeout=")-1 );
			/* ULive01264275 */
            if(session->rtsp_info.configuration.vsc_params.vendor_type == SCTV_SEACHANGE)
            {
               session->rtsp_info.session_timeout = (uint16_t)(atoi(string) * HB_RATIO_SEACHANGE);
            }
            else
            {
               session->rtsp_info.session_timeout = (uint16_t)atoi(string);
            }
            RTSP_DEBUG_TRACE(("\nSession_timeout = %d\n",session->rtsp_info.session_timeout));
        }
    /* CQ899404 */
    else
    {
        string = (char_t *)strstr((const char_t *)response, (const char_t *)"Timeout: ");
        if(string)
        {
            string+=( sizeof("Timeout: ")-1 );
			/* ULive01264275 */
            if(session->rtsp_info.configuration.vsc_params.vendor_type == SCTV_SEACHANGE)
            {
               session->rtsp_info.session_timeout = (uint16_t)(atoi(string) * HB_RATIO_SEACHANGE);
            }   
            else
            {
               session->rtsp_info.session_timeout = (uint16_t)atoi(string);
            }
            RTSP_DEBUG_TRACE(("\nSession_timeout = %d\n",session->rtsp_info.session_timeout));
        }
    }
    return status;
}
/*******************************************************************************
 *
 *  Function Name : RtspUpdateStreamStatus
 *  Description   : This function will update the stream state.
 *
 *  Parameters    :  RTSP_SESSION * session : The pointer to session datastructure.
 *                         uint32_t  event :   RTSP event
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/

void RtspUpdateStreamStatus(RTSP_SESSION * session , uint32_t  event)
{
    switch(event)
        {
            case EV_RTSP_START_PLAY :
            case EV_RTSP_RESUME_PLAY:
            case EV_RTSP_SET_SPEED:
            session->rtsp_info.stream_state=STREAM_PLAYING;
            break;

            case EV_RTSP_FAST_FORWARD:
            session->rtsp_info.stream_state=STREAM_FAST_FORWARD;
            break;

            case EV_RTSP_FAST_BACKWARD:
            session->rtsp_info.stream_state=STREAM_FAST_BACKWARD;
            break;

            case EV_RTSP_PAUSE:
            session->rtsp_info.stream_state=STREAM_PAUSE;
            break;

            case EV_RTSP_STOP_SESSION:
            session->rtsp_info.stream_state=STREAM_STOP;
            break;

            case EV_RTSP_PLAY_EX:
            case EV_RTSP_SET_POSITION:
                if(session->rtsp_info.scale_num == 0)
                {
                    session->rtsp_info.stream_state=STREAM_PAUSE;
                }
                else
                {
                    if(session->rtsp_info.scale_num == 1)
                    {
                        session->rtsp_info.stream_state = STREAM_PLAYING;
                    }
                    else
                    {
                        if(session->rtsp_info.scale_num > 0)
                        {
                            session->rtsp_info.stream_state = STREAM_FAST_FORWARD;
                        }
                        else
                        {
                            session->rtsp_info.stream_state = STREAM_FAST_BACKWARD;
                        }
                    }
                }
            break;
        }
}

/*******************************************************************************
 *
 *  Function Name : RtspRegisterMethodList
 *  Description   : This function will register the method list for a typical client.
 *
 *  Parameters    :  RTSP_SESSION * session : The pointer to session datastructure.
 *                        VENDOR_TYPE vendor_type : client/vendor type.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/

void RtspRegisterMethodList(RTSP_SESSION *session,VENDOR_TYPE vendor_type)
{

    switch(vendor_type)
    {
        case GENERIC_VENDOR:
        /* do nothing. by default registered*/
        break;

        case GET_TANDBERG_CISCO:
        session->rtsp_info.request_handler=gv_method_request_handler;
        session->rtsp_info.response_handler=gv_method_response_handler;
        session->rtsp_info.req_header_handler=gv_request_header_handler;
        session->rtsp_info.resp_header_handler=gv_response_header_handler;
        break;

        case DBS_BIT_BAND:
        session->rtsp_info.request_handler=dhv_method_request_handler;
        session->rtsp_info.req_header_handler=dhv_request_header_handler;
        break;

        case ASTER_TRAXIS_CISCO:
        session->rtsp_info.request_handler=av_method_request_handler;
        session->rtsp_info.response_handler=av_method_response_handler;
        session->rtsp_info.req_header_handler=av_request_header_handler;
        session->rtsp_info.resp_header_handler=av_response_header_handler;
        break;

        case KBW_HARMONIC_EVENTIS:
        /* CQ899404 */
        /* lint fall through intentional */
        case SCTV_SEACHANGE:
        /* common mehods for KBW and SCTV VOD */
        session->rtsp_info.request_handler=ngodv_method_request_handler;
        session->rtsp_info.response_handler=ngodv_method_response_handler;
        session->rtsp_info.req_header_handler=ngodv_request_header_handler;
        session->rtsp_info.resp_header_handler=ngodv_response_header_handler;
        break;
        
        case WENZOUH_HUAWEI:
        session->rtsp_info.request_handler=wenzv_method_request_handler;
        session->rtsp_info.response_handler=wenzv_method_response_handler;
        session->rtsp_info.req_header_handler=wenzv_request_header_handler;
        session->rtsp_info.resp_header_handler=wenzv_response_header_handler;
        break;
        
        default:
        RTSP_DEBUG_ERROR(("\n RtspRegisterMethodList RTSP_ERR_INVALID_VENDOR_TYPE \n"));
        break;
    }
}


/* ULive01471679 */
/************************************************************************************
 *
 *  Function Name : RtspRestartPingTimer
 *  Description   : SETUP response has come, so delete the initial ping timer of 30s and restart it with the
 *                       timeout value obtained in SETUP response. Only for GET VOD.
 *
 *  Parameters  :  RTSP_SESSION * session : The pointer to session datastructure.
 *
 *  Changes      : session->rtsp_info.ping_timer_id
 *  Returns       : void
 *
 *************************************************************************************/
void RtspRestartPingTimer(RTSP_SESSION *session)
{
    RtspTimerDelete(session->rtsp_info.ping_timer_id);
    session->rtsp_info.ping_timer_id=INVALID_TIMER;

    session->rtsp_info.ping_timer_id = RtspTimerCreate((session->rtsp_info.session_timeout)*1000);
}


