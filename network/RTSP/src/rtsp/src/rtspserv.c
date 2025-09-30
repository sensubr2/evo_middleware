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
*  File Name           :  rtspserv.c
*  Author              :  Mohammed Nazeel
*  Originated          :
*
*  Description         : RTSP Vendor specific information.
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
#include <time.h>
#include "rtsptype.h"
#include "rtspdef.h"
#include "rtspintf.h"
#include "rtspeng.h"
#include "rtspsess.h"
#include "rtspcomm.h"
#include "rtspstd.h"

#define RTSP_LEAPYEAR(year) (!((year) % 4) && (((year) % 100) || !((year) % 400)))
#define RTSP_YEARSIZE(year) (RTSP_LEAPYEAR(year) ? 366 : 365)
#define RTSP_EPOCH_YEAR (1970)
#define RTSP_SECS_DAY (24 * 60 * 60)
#define RTSP_YEAR_0 (1900)

#define     MOD_QAM_64    3
#define     MOD_QAM_256   5
#define     MOD_QAM_1024  7

/* CQ899404 */
#define DEFAULT_TUNING_VALUE 0
#define INVALID_SERVICE_ID   0


static const uint32_t f_yeartable[2][12] =
                                     {
                                         { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 },
                                         { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 }
                                     };


/* CQ899404 */
/* This has to be in sync with enum STREAM_TRANSPORT_METHOD, made this global
    since it is needed for all the clients */

char *Transport_method_string[]=
{
    UDP_AVP_STRING,
    RAW_AVP_STRING,
    RTP_AVP_STRING,
    RTP_AVP_UDP_STRING,
    RTP_AVP_TCP_STRING,
    MP2T_DVBC_QAM_STRING,
    MP2T_DVBC_UDP_STRING,
    RAW_RAW_UDP_STRING,
    MP2T_AVP_UDP_STRING
};

/* Default RTSP Client */

const uint16_t DEFAULT_REQUEST_SETUP_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_TRANSPORT,
        RTSP_HEADER_NONE
    };

const uint16_t DEFAULT_REQUEST_PLAY_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_RANGE,
        RTSP_HEADER_SCALE,
        RTSP_HEADER_SPEED,
        RTSP_HEADER_NONE
    };

const uint16_t  DEFAULT_REQUEST_PAUSE_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_NONE
    };

const uint16_t DEFAULT_REQUEST_DESCRIBE_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_ACCEPT,
        RTSP_HEADER_USERAGENT,
        RTSP_HEADER_NONE
    };

const uint16_t DEFAULT_REQUEST_TEARDOWN_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_NONE
    };

const uint16_t  DEFAULT_REQUEST_GETPARAMETER_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_NONE
    };

const uint16_t DEFAULT_REQUEST_OPTIONS_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_NONE
    };

const uint16_t  DEFAULT_REQUEST_REDIRECT_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_LOCATION,
        RTSP_HEADER_RANGE,
        RTSP_HEADER_NONE
    };

const uint16_t  DEFAULT_REQUEST_ANNOUNCE_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_NONE
    };

const HEADER_HANDLER default_request_header_handler[] =
    {
        {RTSP_HEADER_ACCEPT,CreateDefaultAcceptHeader},
        {RTSP_HEADER_CSEQ,CreateDefaultCseqHeader},
        {RTSP_HEADER_RANGE,CreateDefaultRangeHeader},
        {RTSP_HEADER_SCALE, CreateDefaultScaleHeader},
        {RTSP_HEADER_SESSION,CreateDefaultSessionHeader},
        {RTSP_HEADER_SPEED,CreateDefaultSpeedHeader},
        {RTSP_HEADER_TRANSPORT,CreateDefaultTransportHeader},
        {RTSP_HEADER_USERAGENT,CreateDefaultUserAgentHeader},
        {RTSP_HEADER_NONE,NULL}
    };

const METHOD_HANDLER default_method_request_handler[] =
    {
        {DESCRIBE,DEFAULT_REQUEST_DESCRIBE_HEADER_LIST},
        {SETUP,DEFAULT_REQUEST_SETUP_HEADER_LIST},
        {PLAY,DEFAULT_REQUEST_PLAY_HEADER_LIST},
        {PAUSE,DEFAULT_REQUEST_PAUSE_HEADER_LIST},
        {ANNOUNCE,DEFAULT_REQUEST_ANNOUNCE_HEADER_LIST},
        {TEARDOWN,DEFAULT_REQUEST_TEARDOWN_HEADER_LIST},
        {REDIRECT,DEFAULT_REQUEST_REDIRECT_HEADER_LIST},
        {GET_PARAMETER,DEFAULT_REQUEST_GETPARAMETER_HEADER_LIST},
        {OPTIONS,DEFAULT_REQUEST_OPTIONS_HEADER_LIST},
        {COMMAND_NONE,NULL}

    };


const uint16_t DEFAULT_RESPONSE_SETUP_HEADER_LIST []=
    {

        RTSP_HEADER_SESSION,
        RTSP_HEADER_TRANSPORT,
        SDP_INFO,
        RTSP_HEADER_NONE
    };

const uint16_t DEFAULT_RESPONSE_PLAY_HEADER_LIST []=
    {
        RTSP_HEADER_RANGE,
        RTSP_HEADER_SCALE,
        RTSP_HEADER_SPEED,
        RTSP_HEADER_NONE
    };

const uint16_t  DEFAULT_RESPONSE_PAUSE_HEADER_LIST []=
    {
        RTSP_HEADER_RANGE,
        RTSP_HEADER_NONE
    };

const uint16_t DEFAULT_RESPONSE_DESCRIBE_HEADER_LIST []=
    {
        SDP_INFO,
        RTSP_HEADER_NONE
    };

const uint16_t DEFAULT_RESPONSE_TEARDOWN_HEADER_LIST []=
    {
        RTSP_HEADER_NONE
    };

const uint16_t  DEFAULT_RESPONSE_GETPARAMETER_HEADER_LIST []=
    {
        RTSP_HEADER_NONE
    };

const uint16_t DEFAULT_RESPONSE_OPTIONS_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_NONE
    };

const uint16_t  DEFAULT_RESPONSE_REDIRECT_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_LOCATION,
        RTSP_HEADER_RANGE,
        RTSP_HEADER_NONE
    };

const uint16_t  DEFAULT_RESPONSE_ANNOUNCE_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_XNOTICE,
        RTSP_HEADER_NONE
    };

const HEADER_HANDLER default_response_header_handler[] =
    {
        {RTSP_HEADER_CSEQ,ProcessDefaultCseqHeader},
        {RTSP_HEADER_RANGE,ProcessDefaultRangeHeader},
        {RTSP_HEADER_SCALE, ProcessDefaultScaleHeader},
        {RTSP_HEADER_SESSION,ProcessDefaultSessionHeader},
        {RTSP_HEADER_SPEED,ProcessDefaultSpeedHeader},
        {RTSP_HEADER_TRANSPORT,ProcessDefaultTransportHeader},
        {SDP_INFO,ProcessDefaultSDP},
        {RTSP_HEADER_NONE,NULL}
    };

const METHOD_HANDLER default_method_response_handler[] =
    {
        {DESCRIBE,DEFAULT_RESPONSE_DESCRIBE_HEADER_LIST},
        {SETUP,DEFAULT_RESPONSE_SETUP_HEADER_LIST},
        {PLAY,DEFAULT_RESPONSE_PLAY_HEADER_LIST},
        {PAUSE,DEFAULT_RESPONSE_PAUSE_HEADER_LIST},
        {ANNOUNCE,DEFAULT_RESPONSE_ANNOUNCE_HEADER_LIST},
        {TEARDOWN,DEFAULT_RESPONSE_TEARDOWN_HEADER_LIST},
        {REDIRECT,DEFAULT_RESPONSE_REDIRECT_HEADER_LIST},
        {GET_PARAMETER,DEFAULT_RESPONSE_GETPARAMETER_HEADER_LIST},
        {OPTIONS,DEFAULT_RESPONSE_OPTIONS_HEADER_LIST},
        {COMMAND_NONE,NULL}

    };

/*  CQ899404, Next Generation On Demand(NGOD) compatible clients : Harmonic & Eventis for KBW, Seachange for SCTV */
uint32_t UTCToSeconds(char_t* timeUTC);

static uint8_t ConvertModulationTypeToValue(uint16_t modulation);

static uint16_t CreateNGODVTransportHeader(RTSP_SESSION *session, char_t *command_line);
static uint16_t CreateNGODVContentLengthHeader(RTSP_SESSION * session,char_t * command_line);
static uint16_t CreateNGODVClientSessionIdHeader(RTSP_SESSION * session,char_t * command_line);
static uint16_t CreateNGODVOnDemandSessionIdHeader(RTSP_SESSION * session,char_t * command_line);
static uint16_t CreateNGODVRequireHeaderS1(RTSP_SESSION * session,char_t * command_line);
static uint16_t CreateNGODVRequireHeaderC1(RTSP_SESSION * session,char_t * command_line);
static uint16_t CreateNGODVStreamCtrlProtoHeader(RTSP_SESSION * session,char_t * command_line);

static uint16_t ProcessNGODVNoticeHeader(RTSP_SESSION * session,char_t * command_line);
static uint16_t ProcessNGODVTransportHeader(RTSP_SESSION * session,char_t * command_line);
static uint16_t ProcessNGODVODSessionIdHeader(RTSP_SESSION * session,char_t* response);
static uint16_t ProcessNGODVSDP(RTSP_SESSION * session,char_t* response);

const uint16_t NGODV_REQUEST_SETUP_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_USERAGENT,
        RTSP_HEADER_REQUIRE_S1,
        RTSP_HEADER_STREAM_CONTROL_PROTO,
        RTSP_HEADER_TRANSPORT,
        RTSP_HEADER_CLIENT_SESSION_ID,
        RTSP_HEADER_NONE
    };

const uint16_t NGODV_REQUEST_PING_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_REQUIRE_S1,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_NONE
    };

const uint16_t NGODV_REQUEST_TEARDOWN_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_REQUIRE_S1,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_ONDEMAND_SESSION_ID,
        RTSP_HEADER_NONE
    };

const uint16_t NGODV_REQUEST_PLAY_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_REQUIRE_C1,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_RANGE,
        RTSP_HEADER_SCALE,
        RTSP_HEADER_NONE
    };

const uint16_t NGODV_REQUEST_PAUSE_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_REQUIRE_C1,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_NONE
    };

const uint16_t NGODV_REQUEST_GETPARAMETER_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_REQUIRE_C1,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_CONTENT_TYPE,
        RTSP_HEADER_CONTENT_LENGTH,
        RTSP_HEADER_NONE
    };

const HEADER_HANDLER ngodv_request_header_handler[] =
    {
        {RTSP_HEADER_ACCEPT,CreateDefaultAcceptHeader},
        {RTSP_HEADER_CSEQ,CreateDefaultCseqHeader},
        {RTSP_HEADER_RANGE,CreateDefaultRangeHeader},
        {RTSP_HEADER_SCALE, CreateDefaultScaleHeader},
        {RTSP_HEADER_SESSION,CreateDefaultSessionHeader},
        {RTSP_HEADER_SPEED,CreateDefaultSpeedHeader},
        {RTSP_HEADER_TRANSPORT,CreateNGODVTransportHeader},
        {RTSP_HEADER_USERAGENT,CreateDefaultUserAgentHeader},
        {RTSP_HEADER_CONTENT_LENGTH,CreateNGODVContentLengthHeader},
        {RTSP_HEADER_ONDEMAND_SESSION_ID, CreateNGODVOnDemandSessionIdHeader},
        {RTSP_HEADER_REQUIRE_S1,CreateNGODVRequireHeaderS1},
        {RTSP_HEADER_REQUIRE_C1,CreateNGODVRequireHeaderC1},
        {RTSP_HEADER_STREAM_CONTROL_PROTO,CreateNGODVStreamCtrlProtoHeader},
        {RTSP_HEADER_CLIENT_SESSION_ID,CreateNGODVClientSessionIdHeader},
        {RTSP_HEADER_CONTENT_TYPE,CreateDefaultContentTypeHeader},
        {RTSP_HEADER_NONE,NULL}
    };

const METHOD_HANDLER ngodv_method_request_handler[] =
    {
        {DESCRIBE,DEFAULT_REQUEST_DESCRIBE_HEADER_LIST},
        {SETUP,NGODV_REQUEST_SETUP_HEADER_LIST},
        {PLAY,NGODV_REQUEST_PLAY_HEADER_LIST},
        {PAUSE,NGODV_REQUEST_PAUSE_HEADER_LIST},
        {ANNOUNCE,DEFAULT_REQUEST_ANNOUNCE_HEADER_LIST},
        {TEARDOWN,NGODV_REQUEST_TEARDOWN_HEADER_LIST},
        {REDIRECT,DEFAULT_REQUEST_REDIRECT_HEADER_LIST},
        {GET_PARAMETER,NGODV_REQUEST_GETPARAMETER_HEADER_LIST},
        {PING,NGODV_REQUEST_PING_HEADER_LIST},
        {OPTIONS,DEFAULT_REQUEST_OPTIONS_HEADER_LIST},
        {COMMAND_NONE,NULL}

    };

const uint16_t NGODV_RESPONSE_SETUP_HEADER_LIST []=
    {
        RTSP_HEADER_SESSION,
        RTSP_HEADER_TRANSPORT,
        RTSP_HEADER_ONDEMAND_SESSION_ID, 
        SDP_INFO,
        RTSP_HEADER_NONE
    };

const uint16_t NGODV_RESPONSE_PLAY_HEADER_LIST []=
    {
        RTSP_HEADER_RANGE,
        RTSP_HEADER_SCALE,
        RTSP_HEADER_NONE
    };

const uint16_t  NGODV_RESPONSE_PAUSE_HEADER_LIST []=
    {
        RTSP_HEADER_RANGE,
        RTSP_HEADER_NONE
    };

const uint16_t NGODV_RESPONSE_TEARDOWN_HEADER_LIST []=
    {
        RTSP_HEADER_SESSION,
        RTSP_HEADER_ONDEMAND_SESSION_ID,
        RTSP_HEADER_NONE
    };

const uint16_t  NGODV_RESPONSE_ANNOUNCE_HEADER_LIST []= 
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_REQUIRE_C1,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_ONDEMAND_SESSION_ID,
        RTSP_HEADER_NOTICE,
        RTSP_HEADER_NONE
    };


const HEADER_HANDLER ngodv_response_header_handler[] =
    {
        {RTSP_HEADER_CSEQ,ProcessDefaultCseqHeader},
        {RTSP_HEADER_RANGE,ProcessDefaultRangeHeader},
        {RTSP_HEADER_SCALE, ProcessDefaultScaleHeader},
        {RTSP_HEADER_SESSION,ProcessDefaultSessionHeader},
        {RTSP_HEADER_SPEED,ProcessDefaultSpeedHeader},
        {RTSP_HEADER_NOTICE,ProcessNGODVNoticeHeader},
        {RTSP_HEADER_TRANSPORT,ProcessNGODVTransportHeader},
        {RTSP_HEADER_ONDEMAND_SESSION_ID,ProcessNGODVODSessionIdHeader},
        {SDP_INFO,ProcessNGODVSDP},
        {RTSP_HEADER_NONE,NULL}
    };

const METHOD_HANDLER ngodv_method_response_handler[] =
    {
        {DESCRIBE,DEFAULT_RESPONSE_DESCRIBE_HEADER_LIST},
        {SETUP,NGODV_RESPONSE_SETUP_HEADER_LIST},
        {PLAY,DEFAULT_RESPONSE_PLAY_HEADER_LIST},
        {PAUSE,DEFAULT_RESPONSE_PAUSE_HEADER_LIST},
        {ANNOUNCE,NGODV_RESPONSE_ANNOUNCE_HEADER_LIST},
        {TEARDOWN,NGODV_RESPONSE_TEARDOWN_HEADER_LIST},
        {REDIRECT,DEFAULT_RESPONSE_REDIRECT_HEADER_LIST},
        {GET_PARAMETER,DEFAULT_RESPONSE_GETPARAMETER_HEADER_LIST},
        {OPTIONS,DEFAULT_RESPONSE_OPTIONS_HEADER_LIST},
        {COMMAND_NONE,NULL}
    };

/* CQ899404, Process methods for NGODV clients, KBW and SCTV VOD */

/*******************************************************************************
 *
 *  Function Name : ProcessNGODVNoticeHeader
 *  Description   : This function will Parse the NoticeHeader .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
static uint16_t ProcessNGODVNoticeHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status =(uint16_t)RTSP_ERR_OK;
    char_t *temp;
    uint8_t scale_param = 0;
    temp=(char_t*)strstr((const char_t *)command_line,(const char_t *)"Notice: ");
    if(temp)
    {
        temp=(temp+(sizeof("Notice: ")-1));
        session->rtsp_info.notice_code=atoi((const char_t *)temp);
        session->rtsp_info.announce_event = ANNOUNCE_NO_EVENT;
        switch (session->rtsp_info.notice_code)
        {
            case 0:
            session->rtsp_info.announce_event= ANNOUNCE_NO_EVENT;
            break;
            /* CQ899404, for SCTV VOD we get Notice:001 for state change */
            case 1:
            session->rtsp_info.announce_event= ANNOUNCE_STATE_CHANGE;
            break;

            case 1103: /* Playout Stalled, broadcast of recorded program is temporarily not available  */
            session->rtsp_info.announce_event = ANNOUNCE_PLAYOUT_STALLED;
            break;

            case 1104: /* Playout Resumed,  broadcast of recorded program restores */
            session->rtsp_info.announce_event = ANNOUNCE_PLAYOUT_RESUMED;
            break;

            case 2101: /* End of stream */
            session->rtsp_info.announce_event = ANNOUNCE_END_OF_STREAM;
            break;

            case 2104: /* Locate at the current live broadcast point*/
            session->rtsp_info.announce_event=ANNOUNCE_BEGIN_OF_STREAM;
            break;
                
            case 2401: /* Ticket is expired */
            session->rtsp_info.announce_event= ANNOUNCE_TICKET_EXPIRY;
            break;

            case 2403:/* Session torn down: Heart beats missed */
            session->rtsp_info.announce_event = ANNOUNCE_SESSION_TERMINATED_HEART_BEAT_MISSED;
            break;
            
            case 2404:/* Session torn down: Asset has been forcefully deleted on server */
            session->rtsp_info.announce_event = ANNOUNCE_SESSION_TERMINATED_ASSET_DELETED;
            break;
            
            case 2406:/* Session torn down: Any other reason */
            session->rtsp_info.announce_event = ANNOUNCE_SESSION_TERMINATION;
            break;

            case 4400: /*Error reading content data */
            session->rtsp_info.announce_event  = ANNOUNCE_DATA_READ_ERROR;
            break;

            case 5200: /* Session torn down : Resource Unavailable */
            session->rtsp_info.announce_event = ANNOUNCE_SESSION_TERMINATION_RESOURCE_UNAVAILABLE;
            break;

            case 5401: /* DownStream Failure */
            session->rtsp_info.announce_event=ANNOUNCE_DOWNSTREAM_FAILURE;
            break;

            case 5402: /*Client session terminated */
            session->rtsp_info.announce_event = ANNOUNCE_CLIENT_SESSION_TERMINATED;
            break;

            case 5403: /* Server shutting down */
            session->rtsp_info.announce_event = ANNOUNCE_SERVER_ISSUE;
            break;

            case 5502: /* Internal Server Error */
            session->rtsp_info.announce_event=ANNOUNCE_SERVER_INTERNAL_ISSUE;
            break;

            case 5601: /* Inband Stream Marker Mismatch */
            session->rtsp_info.announce_event=ANNOUNCE_STREAM_MARKER_MISMATCH;
            break;

            case 5602: /* Bandwidth Exceeded Limit */
            session->rtsp_info.announce_event=ANNOUNCE_BANDWIDTH_LIMIT_EXCEEDED;
            break;
            
            case 5700: /* Session In Progress */
            session->rtsp_info.announce_event=ANNOUNCE_SESSION_IN_PROGRESS;
            break;
            
            case 6000: /* Encryption Engine Failure */
            session->rtsp_info.announce_event=ANNOUNCE_ENCRYPTION_ENGINE_FAILURE;
            break;
            
            case 6001: /* STREAM_BANDWIDTH_EXCEEDS_THAT_AVAILABLE */
            session->rtsp_info.announce_event=ANNOUNCE_STREAM_BANDWIDTH_EXCEEDS;
            break;
            
            case 6004: /* DOWNSTREAM_DESTINATION_UNREACHABLE */
            session->rtsp_info.announce_event=ANNOUNCE_DOWNSTREAM_DESTINATION_UNREACHABLE;
            break;
            
            case 6005: /* UNABLE_TO_ENCRYPT_ONE_OR_MORE_COMPONENTS */
            session->rtsp_info.announce_event=ANNOUNCE_COMPONENT_ENCRYPTION_FAILURE;
            break;
            
            case 6006: /* ECMG_SESSION_FAILURE */
            session->rtsp_info.announce_event=ANNOUNCE_ECMG_SESSION_FAILURE;
            break;

            case 8801: /* CQ899404, scale change notification in SCTV VOD */
            /* RTSP Server will send scale change notification when ever there is a 
                       change in the scale */
            temp=(char_t*)strstr((const char_t*)command_line, (const char_t*)"Scale=");
            if(temp)
            {
                temp = temp + (sizeof("Scale=") -1);
                scale_param=atoi((const char_t*)temp);
                if(scale_param == session->rtsp_info.scale_num)
                {
                    session->rtsp_info.announce_event=ANNOUNCE_SCALE_CHANGE;
                }
                if(scale_param ==1 && session->rtsp_info.scale_num > 1)
                {
/*Disable CQ01258545 now, but to enable in the future*/
#if 0
                    /* CQ01258545, Post ANNOUNCE_REACHED_LIVE when SCTV RestartTV Seachange VOD Server playback meets the LIVE point*/
                    if(SCTV_SEACHANGE == session->rtsp_info.configuration.vsc_params.vendor_type)
                    {
                        session->rtsp_info.scale_num=1;
                        session->rtsp_info.stream_state=STREAM_PLAYING;
                        session->rtsp_info.announce_event=ANNOUNCE_REACHED_LIVE;
                    }
                    else
                    {
#endif
                    /* CQ899404, we get this when we are end of the recorded content of the event in case of Restart TV and we consider this as EOF */
                    session->rtsp_info.announce_event=ANNOUNCE_END_OF_STREAM;
/*Disable CQ01258545 now, but to enable in the future*/
#if 0
                    }
#endif
                }
            }   
            break;

            default:
            session->rtsp_info.announce_event = ANNOUNCE_NO_EVENT;
            break;
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessNGODVODSessionIdHeader
 *  Description   : This function will Parse the OnDemand Session Id Header.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                  char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static uint16_t ProcessNGODVODSessionIdHeader(RTSP_SESSION * session,char_t* response)
{
    uint16_t status =(uint16_t)RTSP_ERR_OK;
    char_t * string = NULL;
    uint16_t  count = 0;

    memset(session->rtsp_info.vs_data.ngodv_info.ondemand_session_id, 0, MAX_ONDEMANDSESSIONID_LENGTH);
    if((string=(char_t*) strstr((const char_t*)response,(const char_t*)"OnDemandSessionId: "))!=0)
    {
        string = string + ( sizeof("OnDemandSessionId: ")-1 );
        if( string != NULL )
        {
            while( !( string[count] == '\r' || string[count] == '\n' ||
                    string[count] == '\0' || string[count] == ' ' ||
                    string[count] == ';' ) && (count < (MAX_ONDEMANDSESSIONID_LENGTH -1)) )
            {
                session->rtsp_info.vs_data.ngodv_info.ondemand_session_id[count] = string[count];
                count++;
            }
            session->rtsp_info.vs_data.ngodv_info.ondemand_session_id[count] = '\0';
        }
       
    }
    
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessNGODVSDP
 *  Description   : This function will Parse the SDP response .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                  char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static uint16_t ProcessNGODVSDP(RTSP_SESSION * session,char_t* response)
{

    uint16_t status = (uint16_t)RTSP_ERR_OK;
    char_t * tempStr = response;
    uint32_t contentlength = 0;
    char_t tempbuffer[COMMAND_LINE_LENGTH];
    char_t * string = NULL;
    uint16_t  count = 0;

    if((tempStr = (char_t *)strstr((const char_t*)response,(const char_t*)"Content-Length"))!= NULL)
    {
        tempStr = (char_t *)strstr((const char_t*)tempStr,(const char_t*)":");

        if(tempStr != NULL)
        {            
            tempStr++;
            contentlength=(uint32_t)atoi(tempStr);

            if(contentlength > 0)
            {
                tempStr = (char_t *)strstr((const char_t*)tempStr,(const char_t*)"\r\n\r\n");
                if(tempStr != NULL)
                {            
                    tempStr+=(sizeof("\r\n\r\n")-1);            
                    memset(tempbuffer,0,COMMAND_LINE_LENGTH);
                    memcpy(tempbuffer,tempStr,contentlength);
                }
                tempStr = tempbuffer; 

                if((string =(char_t*) strstr((const char_t*)tempStr,(const char_t*)"o=- "))!= NULL)
                {
                    string = string + ( sizeof("o=- ")-1 );
                    
                    memset(session->rtsp_info.vs_data.ngodv_info.control_session, 0 , sizeof(session->rtsp_info.vs_data.ngodv_info.control_session)); /* clear the session string */

                    while( !( string[count] == '\r' || string[count] == '\n' ||
                        string[count] == '\0' || string[count] == ' ' ||
                        string[count] == ';' ))
                    {
                        session->rtsp_info.vs_data.ngodv_info.control_session[count] = string[count];
                        count++;
                    }
                    session->rtsp_info.vs_data.ngodv_info.control_session[count] = '\0';
                

                }

                if( strstr((const char_t *)tempStr, (const char_t *)"a=control") != 0 )
                {
                    session->rtsp_info.num_streams= 1;
                    status = RtspSessionSetRTSPControlURL(session,(char_t*)tempStr);
                }
                else
                {
                    memset((void *) session->rtsp_info.control_track_url,0,MAX_RTSP_URL_LENGTH);

                    /* No control url .. use rtsp url as control url */
                    memcpy((void *)session->rtsp_info.control_track_url,(const void *)session->rtsp_info.server_info[session->current_server].rtsp_url,strlen(session->rtsp_info.server_info[session->current_server].rtsp_url));
                }
                
                if( KBW_HARMONIC_EVENTIS == session->rtsp_info.configuration.vsc_params.vendor_type )
                {
                    strcpy(session->rtsp_info.vs_data.ngodv_info.vod_server_url,session->rtsp_info.control_track_url);
                }

                /* update the video URL*/
                if( strstr((const char_t *)tempStr, (const char_t *)"m=video") != 0 )
                {
                    session->rtsp_info.num_streams= 1;
                    status = RtspSessionSetRTSPVideoURL(session,(char_t*)tempStr);
                }
                /* update the audio URL */
                if( strstr((const char_t *)tempStr, (const char_t *)"m=audio") != 0 )
                {
                    (session->rtsp_info.num_streams)++;
                    status = RtspSessionSetRTSPAudioURL(session,(char_t*)tempStr);
                }

                if(strstr((const char_t*)response,(const char_t*)"a=range")!=0)
                {
                    session->rtsp_info.presentationDuration=RtspCalculateDuration(tempStr);
                }

            }
        }
    }
    else
    { /* no SDP */

        memcpy((void *)session->rtsp_info.control_track_url,(const void *)session->rtsp_info.server_info[session->current_server].rtsp_url,strlen(session->rtsp_info.server_info[session->current_server].rtsp_url));
        status = (uint16_t)RTSP_ERR_INVALID_REQUEST;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessNGODVTransportHeader
 *  Description   : This function will Parse the Transport Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
static uint16_t ProcessNGODVTransportHeader(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status =(uint16_t)RTSP_ERR_OK;
    char_t * string = NULL;
    uint16_t modulation = 0;

    
    if((string=(char_t*) strstr((const char_t*)command_line,(const char_t*)"Transport:"))!= NULL)
    {
        string = (char_t *)strstr((const char_t *)string, (const char_t *)"destination=");
      
        if(string != NULL)
        {
            string = string + ( sizeof("destination=")-1 );
            if(NULL != string)
            {
                session->rtsp_info.vs_data.ngodv_info.tuning_freq = (uint32_t)(atoi(string))/100; /* converting hz to 10 khz unit */
            }
            else
            {
                session->rtsp_info.vs_data.ngodv_info.tuning_freq =DEFAULT_TUNING_VALUE;
            }
            string = (char_t *)strstr((const char_t *)string, (const char_t *)".");
            if(string != NULL)
            {
                string = string + ( sizeof(".")-1 );
                if( NULL!= string )
                {
                    session->rtsp_info.vs_data.ngodv_info.svc_id = (uint8_t)atoi(string);
                }
                else
                {
                    session->rtsp_info.vs_data.ngodv_info.svc_id = INVALID_SERVICE_ID;
                }
               
            }
        }
        
        string = (char_t *)strstr((const char_t *)command_line, (const char_t *)"symbol_rate=");
        if(string != NULL)
        {
            string = string + ( sizeof("symbol_rate=")-1 );
            if(NULL!= string)
            {
                session->rtsp_info.vs_data.ngodv_info.symbol_rate =(uint32_t)atoi(string);
            }
            else
            {
                session->rtsp_info.vs_data.ngodv_info.symbol_rate = DEFAULT_TUNING_VALUE;
            }
        }

    
        if( KBW_HARMONIC_EVENTIS == session->rtsp_info.configuration.vsc_params.vendor_type )
        {
            string = (char_t *)strstr((const char_t *)command_line, (const char_t *)"modulation=");
            if(string != NULL)
            {
                
                string = string + ( sizeof("modulation=")-1 );
                string = string + ( sizeof("qam")-1 );
                modulation = (uint16_t)atoi(string);
            }
            else
            {
                modulation = DEFAULT_TUNING_VALUE;
            }
        }
        if( SCTV_SEACHANGE == session->rtsp_info.configuration.vsc_params.vendor_type )
        {
            string = (char_t *)strstr((const char_t *)command_line, (const char_t *)"qam-mode=");
            if(string != NULL)
            {
                string = string + ( sizeof("qam-mode=")-1 );
                modulation = (uint16_t)atoi(string);
            }
            else
            {
                modulation = DEFAULT_TUNING_VALUE;
            }
       
        }
        session->rtsp_info.vs_data.ngodv_info.modulation = ConvertModulationTypeToValue(modulation);
        string = (char_t *)strstr((const char_t *)command_line, (const char_t *)"fec_inner=");
        if(string != NULL)
        {
            
            string = string + ( sizeof("fec_inner=")-1 );
            if( NULL!= string )
            {
                session->rtsp_info.vs_data.ngodv_info.fec_inner =(uint8_t)atoi(string);
            }
            else
            {
                session->rtsp_info.vs_data.ngodv_info.fec_inner = DEFAULT_TUNING_VALUE;
            }
        }
        string = (char_t *)strstr((const char_t *)command_line, (const char_t *)"fec_outer=");
        if(string != NULL)
        {
            string = string + ( sizeof("fec_outer=")-1 );
            if( NULL != string )
            {
                session->rtsp_info.vs_data.ngodv_info.fec_outer=(uint8_t)atoi(string);
            }
            else
            {
                session->rtsp_info.vs_data.ngodv_info.fec_outer = DEFAULT_TUNING_VALUE; 
            }
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ConvertModulationTypeToValue
 *  Description   : This function will convert modulation type to the value
 *
 *  Parameters    :uint16_t  modulation 
 *                 
 *  Changes       :
 *  Returns       : uint8_t modulation
 *
 ******************************************************************************/

static uint8_t ConvertModulationTypeToValue(uint16_t modulation)
{
    switch(modulation)
    {
        case 64:
           modulation = MOD_QAM_64;
           break;
        case 256:
           modulation = MOD_QAM_256;
           break;
        case 1024:
           modulation = MOD_QAM_1024;
           break;
        default:
           modulation = 0;
          break;

    }
    return (uint8_t)modulation;
}

/* CQ899404, Create methods for NGODV clients, KBW and SCTV as of now  */
/*******************************************************************************
 *
 *  Function Name : CreateNGODVTransportHeader
 *  Description   : This function will include the Transport Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                 char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

static uint16_t CreateNGODVTransportHeader(RTSP_SESSION *session,char_t *command_line)
{
    uint16_t status =(uint16_t)RTSP_ERR_OK;
    char_t buffer[BUFFER_LENGTH] = {0};
      
    strcat((char_t *)command_line, "Transport: ");
    sprintf(buffer,"%s",Transport_method_string[session->rtsp_info.configuration.stm]);
    strcat((char_t *)command_line,(const char_t *)buffer);
    strcat((char_t *)command_line, ";unicast;");

    memset(buffer, 0, sizeof(buffer));
    if( KBW_HARMONIC_EVENTIS == session->rtsp_info.configuration.vsc_params.vendor_type )
    {
        sprintf(buffer,"client=%011d",session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.client_id);
    }
    if( SCTV_SEACHANGE == session->rtsp_info.configuration.vsc_params.vendor_type)
    {
        if( MP2T_DVBC_QAM == session->rtsp_info.configuration.stm )
        {
            sprintf(buffer,"client=%s",session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.mac_addr);
        }
        
        else if( MP2T_AVP_UDP == session->rtsp_info.configuration.stm )
        {
            sprintf(buffer,"service_group=%d",session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.vod_serving_area_id);
            strcat((char_t *)command_line,(const char_t *)buffer);
            
            /* FOR SCTV IP VOD, we need to send client_mac = gateway MAC address 
               in addition to STB IP and port */                        
            sprintf(buffer,
                    ";destination=%s;client_port=%d;client_mac=%s",
                    session->rtsp_info.configuration.client_details.client_ip,
                    session->rtsp_info.configuration.client_details.client_port,
                    session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.gateway_mac_address);
        }
    }
    strcat((char_t *)command_line,(const char_t *)buffer);

    memset(buffer, 0, sizeof(buffer));
    
    if( (KBW_HARMONIC_EVENTIS == session->rtsp_info.configuration.vsc_params.vendor_type ) ||
        ( (SCTV_SEACHANGE == session->rtsp_info.configuration.vsc_params.vendor_type) && (MP2T_DVBC_QAM == session->rtsp_info.configuration.stm) ) )
    {
        sprintf(buffer,";qam_name=%d",session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.vod_serving_area_id);
    }
    strcat((char_t *)command_line,(const char_t *)buffer);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    return status;
}


/*******************************************************************************
 *
 *  Function Name : CreateNGODVContentLengthHeader
 *  Description   : This function will include the Content Length Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

static uint16_t CreateNGODVContentLengthHeader(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status =(uint16_t)RTSP_ERR_OK;
    session = session; /* to keep the compiler shut for warnings */
    strcat((char_t *)command_line, "Content-Length: 0");
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateNGODVStreamCtrlProtHeader
 *  Description   : This function will include the Stream Ctrl Protocol Header 
 *                  to the message
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                 char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/
static uint16_t CreateNGODVStreamCtrlProtoHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status = (uint16_t)RTSP_ERR_OK;
    if( KBW_HARMONIC_EVENTIS == session->rtsp_info.configuration.vsc_params.vendor_type )
    {
        strcat((char_t*)command_line,(const char_t*)"StreamControlProto: ");
        strcat((char_t*)command_line,session->rtsp_info.configuration.stream_ctrl_proto);
        strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateNGODClientSessionIdHeader
 *  Description   : This function will include the Stream Ctrl Protocol Header 
 *                  to the message
 *  Parameters    :RTSP_SESSION * session : The pointer to session data structure
 *                 char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/
static uint16_t CreateNGODVClientSessionIdHeader(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status = (uint16_t)RTSP_ERR_OK;
    char_t buffer[BUFFER_LENGTH] = {0};
    
    if( KBW_HARMONIC_EVENTIS == session->rtsp_info.configuration.vsc_params.vendor_type )
    {

        sprintf(buffer, "ClientSessionId: %d",
               (session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.stb_serial_no));

        strcat((char_t *)command_line, (const char_t *)buffer);

        memset(buffer, 0, sizeof(buffer));
        sprintf(buffer, "%d",
                 (session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.seq_no));
        strcat((char_t *)command_line, (const char_t *)buffer);

        strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    }
    else if( SCTV_SEACHANGE == session->rtsp_info.configuration.vsc_params.vendor_type )
    {
        strcat((char_t*)command_line, "ClientSessionId: ");
        strcat((char_t *)command_line,session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.mac_addr); 
        sprintf(buffer, "%d",session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.stb_serial_no);
        strcat((char_t *)command_line, (const char_t *)buffer);
        strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateNGODVOnDemandSessionIdHeader
 *  Description   : This function will include the Stream Ctrl Protocol Header 
 *                  to the message
 *  Parameters    :RTSP_SESSION * session : The pointer to session data structure
 *                 char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/
static uint16_t CreateNGODVOnDemandSessionIdHeader(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status = (uint16_t)RTSP_ERR_OK;
    char_t buffer[BUFFER_LENGTH] = {0};
    uint32_t ondemand_session_id_len = 0;

    ondemand_session_id_len = strlen(session->rtsp_info.vs_data.ngodv_info.ondemand_session_id);

    /* Send OnDemandSessionid if we have got this in the SETUP Response */
    /* ULive01298551 */
    if( (ondemand_session_id_len > 0) && (ondemand_session_id_len < (sizeof(buffer) - 1)) )
    {
        strcat((char_t*)command_line, "OnDemandSessionId: ");
        sprintf(buffer, "%s",
               (session->rtsp_info.vs_data.ngodv_info.ondemand_session_id));
        strcat((char_t *)command_line, (const char_t *)buffer);
        strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    }
    
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateNGODRequireHeaderS1
 *  Description   : This function will include the Require Header to  the message
 *                       This will be used in SETUP, TEARDOWN and PING to SRM in case of KBW
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                 char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/
static uint16_t CreateNGODVRequireHeaderS1(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status = (uint16_t)RTSP_ERR_OK;
    strcat((char_t*)command_line,(const char_t*)"Require: ");
    strcat((char_t*)command_line,session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.require_str_s1);
    strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateNGODRequireHeaderC1
 *  Description   : This function will include the Require Header to  the message
 *                        This Require header will be used in PLAY,PAUSE,GET_PARAMETER
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                 char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/
static uint16_t CreateNGODVRequireHeaderC1(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status = (uint16_t)RTSP_ERR_OK;
    strcat((char_t*)command_line,(const char_t*)"Require: ");
    strcat((char_t*)command_line,session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.require_str_c1);
    strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    return status;
}


/* Get Cable VOD client : Tandberg & Cisco*/


#define GV_DEFAULT_PACKAGE_ID (0)
#define GV_DEFAULT_NETWORK_ID (0)

uint16_t CreateGVTransportHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t CreateGVContentLengthHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t CreateGVUUDataHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t CreateGVSpecialURL(RTSP_SESSION * session,char_t * command_line);
uint16_t ProcessGVControlSessionHeader(RTSP_SESSION * session,char_t * response);
uint16_t ProcessGVLocationHeader(RTSP_SESSION * session,char_t * response);
uint16_t ProcessGVTuningHeader(RTSP_SESSION * session,char_t * response);
uint16_t ProcessGVChannelHeader(RTSP_SESSION * session,char_t * response);
uint16_t ProcessGVNoticeHeader(RTSP_SESSION * session,char_t * command_line);

const uint16_t GV_REQUEST_SETUP_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_USERAGENT,
        RTSP_HEADER_TRANSPORT,
        RTSP_HEADER_UUDATA,
        RTSP_HEADER_AUTHERIZATION,
        RTSP_HEADER_STOKEN,
        RTSP_HEADER_NONE
    };

const uint16_t GV_REQUEST_GETPARAMETER_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_ACCEPT,
        RTSP_HEADER_CONTENT_LENGTH,
        RTSP_HEADER_NONE
    };

const uint16_t GV_REQUEST_PLAY_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_RANGE,
        RTSP_HEADER_SCALE,
        RTSP_HEADER_NONE
    };

const uint16_t GV_REQUEST_DESCRIBE_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_NONE
    };

const uint16_t GV_REQUEST_TEARDOWN_HEADER_LIST []=
    {
        SPECIAL_URL,
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_NONE
    };

const HEADER_HANDLER gv_request_header_handler[] =
    {
        {RTSP_HEADER_ACCEPT,CreateDefaultAcceptHeader},
        {RTSP_HEADER_CSEQ,CreateDefaultCseqHeader},
        {RTSP_HEADER_RANGE,CreateDefaultRangeHeader},
        {RTSP_HEADER_SCALE, CreateDefaultScaleHeader},
        {RTSP_HEADER_SESSION,CreateDefaultSessionHeader},
        {RTSP_HEADER_SPEED,CreateDefaultSpeedHeader},
        {RTSP_HEADER_TRANSPORT,CreateGVTransportHeader},
        {RTSP_HEADER_USERAGENT,CreateDefaultUserAgentHeader},
        {RTSP_HEADER_CONTENT_LENGTH,CreateGVContentLengthHeader},
        {RTSP_HEADER_UUDATA,CreateGVUUDataHeader},
        {RTSP_HEADER_AUTHERIZATION,CreateDefaultAuthorizationHeader},
        {RTSP_HEADER_STOKEN,CreateDefaultSTokenHeader},
        {SPECIAL_URL,CreateGVSpecialURL},
        {RTSP_HEADER_NONE,NULL}
    };

const METHOD_HANDLER gv_method_request_handler[] =
    {
        {DESCRIBE,GV_REQUEST_DESCRIBE_HEADER_LIST},
        {SETUP,GV_REQUEST_SETUP_HEADER_LIST},
        {PLAY,GV_REQUEST_PLAY_HEADER_LIST},
        {PAUSE,DEFAULT_REQUEST_PAUSE_HEADER_LIST},
        {ANNOUNCE,DEFAULT_REQUEST_ANNOUNCE_HEADER_LIST},
        {TEARDOWN,GV_REQUEST_TEARDOWN_HEADER_LIST},
        {REDIRECT,DEFAULT_REQUEST_REDIRECT_HEADER_LIST},
        {GET_PARAMETER,GV_REQUEST_GETPARAMETER_HEADER_LIST},
        {OPTIONS,DEFAULT_REQUEST_OPTIONS_HEADER_LIST},
        {COMMAND_NONE,NULL}

    };



const uint16_t GV_RESPONSE_SETUP_HEADER_LIST []=
    {

        RTSP_HEADER_SESSION,
        RTSP_HEADER_CONTROL_SESSION,
        RTSP_HEADER_LOCATION,
        RTSP_HEADER_TUNING,
        RTSP_HEADER_CHANNEL,
        RTSP_HEADER_WWW_AUTHENTICATE,
        RTSP_HEADER_STOKEN,
        RTSP_HEADER_NONE
    };


const uint16_t  GV_RESPONSE_ANNOUNCE_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_NOTICE,
        RTSP_HEADER_RANGE,
        RTSP_HEADER_NONE
    };


const uint16_t GV_RESPONSE_PLAY_HEADER_LIST []=
    {
        RTSP_HEADER_RANGE,
        RTSP_HEADER_SCALE,
        RTSP_HEADER_NONE
    };


const HEADER_HANDLER gv_response_header_handler[] =
    {
        {RTSP_HEADER_CSEQ,ProcessDefaultCseqHeader},
        {RTSP_HEADER_RANGE,ProcessDefaultRangeHeader},
        {RTSP_HEADER_SCALE, ProcessDefaultScaleHeader},
        {RTSP_HEADER_SESSION,ProcessGVSessionHeader}, /* ULive01471679 */
        {RTSP_HEADER_SPEED,ProcessDefaultSpeedHeader},
        {RTSP_HEADER_CONTROL_SESSION,ProcessGVControlSessionHeader},
        {RTSP_HEADER_LOCATION,ProcessGVLocationHeader},
        {RTSP_HEADER_NOTICE,ProcessGVNoticeHeader},
        {RTSP_HEADER_TUNING,ProcessGVTuningHeader},
        {RTSP_HEADER_CHANNEL,ProcessGVChannelHeader},
        {RTSP_HEADER_WWW_AUTHENTICATE,ProcessDefaultWWWAuthenticateHeader},
        {RTSP_HEADER_STOKEN,ProcessDefaultSTokenHeader},
        {SDP_INFO,ProcessDefaultSDP},
        {RTSP_HEADER_NONE,NULL}
    };

const METHOD_HANDLER gv_method_response_handler[] =
    {
        {DESCRIBE,DEFAULT_RESPONSE_DESCRIBE_HEADER_LIST},
        {SETUP,GV_RESPONSE_SETUP_HEADER_LIST},
        {PLAY,GV_RESPONSE_PLAY_HEADER_LIST},
        {PAUSE,DEFAULT_RESPONSE_PAUSE_HEADER_LIST},
        {ANNOUNCE,GV_RESPONSE_ANNOUNCE_HEADER_LIST},
        {TEARDOWN,DEFAULT_RESPONSE_TEARDOWN_HEADER_LIST},
        {REDIRECT,DEFAULT_RESPONSE_REDIRECT_HEADER_LIST},
        {GET_PARAMETER,DEFAULT_RESPONSE_GETPARAMETER_HEADER_LIST},
        {OPTIONS,DEFAULT_RESPONSE_OPTIONS_HEADER_LIST},
        {COMMAND_NONE,NULL}

    };

/* Extra implementation  for Get Cable Vod */

/*******************************************************************************
 *
 *  Function Name : CreateGVTransportHeader
 *  Description   : This function will include the Transport Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

uint16_t CreateGVTransportHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t buffer[BUFFER_LENGTH] = {0};
    
    memset(buffer, 0, sizeof(buffer));
    strcat((char_t *)command_line, "Transport: ");
    sprintf(buffer,"%s",Transport_method_string[session->rtsp_info.configuration.stm]);
    strcat((char_t *)command_line,(const char_t *)buffer);
    strcat((char_t *)command_line, ";unicast;client=");
    memset(buffer, 0, sizeof(buffer));
    if(session->rtsp_info.configuration.stm == MP2T_DVBC_QAM)
        {
            sprintf(buffer,"%d.%d.%s",GV_DEFAULT_NETWORK_ID,session->rtsp_info.configuration.vsc_params.cfg_params.gv_params.node_id,session->rtsp_info.configuration.vsc_params.cfg_params.gv_params.mac_addr);
        }
    if(session->rtsp_info.configuration.stm == MP2T_DVBC_UDP)
        {
            sprintf(buffer,"%s|%s;port=%d",session->rtsp_info.configuration.client_details.client_ip,session->rtsp_info.configuration.vsc_params.cfg_params.gv_params.mac_addr,session->rtsp_info.configuration.client_details.client_port);
        }
    strcat((char_t *)command_line,(const char_t *)buffer);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateGVContentLengthHeader
 *  Description   : This function will include the Content Length Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

uint16_t CreateGVContentLengthHeader(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    strcat((char_t *)command_line, "Content-Length: 0");
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateGVUUDataHeader
 *  Description   : This function will include the UU Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/
uint16_t CreateGVUUDataHeader(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t buffer[BUFFER_LENGTH] = {0};
#if 0
    char *app_req_string[]=
        {
            "purchase",
            "view",
            "preview"
        };
#endif
    memset(buffer, 0, sizeof(buffer));
    strcat((char_t *)command_line, "UUData: Service=");
    sprintf(buffer,"%s",session->rtsp_info.configuration.vsc_params.cfg_params.gv_params.service_name);
    strcat((char_t *)command_line,(const char_t *)buffer);
    strcat((char_t *)command_line, ";AppReq=");
    if(session->rtsp_info.asset_type == ASSET_TRAILER)
        {
            strcat((char_t *)command_line, "Preview");
        }
        else
        {
            strcat((char_t *)command_line, "view");
        }
    memset(buffer, 0, sizeof(buffer));
    strcat((char_t *)command_line, ";AssetID=");
    snprintf(buffer,sizeof(buffer),"%d|%s",GV_DEFAULT_PACKAGE_ID,session->rtsp_info.configuration.vsc_params.cfg_params.gv_params.offering_type);/* ULive01298551 */
    strcat((char_t *)command_line,(const char_t *)buffer);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateGVSpecialURL
 *  Description   : This function will create special url to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

uint16_t CreateGVSpecialURL(RTSP_SESSION * session,char_t * command_line)
{

/******************************************************************************
Command_line before :   TEARDOWN rtsp://10.201.232.12:554 RTSP/1.0
command line after:     TEARDOWN * RTSP/1.0

*********************************************************************************/

    uint16_t status=(uint16_t)RTSP_ERR_OK;

    memset(command_line,0,COMMAND_LINE_LENGTH);
    strcpy((char_t *)command_line,(const char_t *) TEARDOWN_COMMAND);
    strcat((char_t *)command_line,"*");
    strcat((char_t *)command_line, (const char_t *)PROTOCOL_VERSION);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);

    return status;

}


/*******************************************************************************
 *
 *  Function Name : ProcessGVControlSessionHeader
 *  Description   : This function will Parse the Control Session Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t ProcessGVControlSessionHeader(RTSP_SESSION * session,char_t * response)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t * string = NULL;
    uint16_t  count = 0;
    memset(session->rtsp_info.vs_data.gv_info.control_session, 0 , sizeof(session->rtsp_info.vs_data.gv_info.control_session)); /* clear the session string */
    string = (char_t *)strstr((const char_t *)response, (const char_t *)"ControlSession: ");
    if(string != NULL)
        {
            string = string + ( sizeof("ControlSession: ")-1 );
            while( !( string[count] == '\r' || string[count] == '\n' ||
            string[count] == '\0' || string[count] == ' ' ||
            string[count] == ';' ))
                {
                    session->rtsp_info.vs_data.gv_info.control_session[count] = string[count];
                    count++;
                }
            session->rtsp_info.vs_data.gv_info.control_session[count] = '\0';
        }
    return status;

}

/*******************************************************************************
 *
 *  Function Name : ProcessGCVLocationHeader
 *  Description   : This function will Parse the Location Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t ProcessGVLocationHeader(RTSP_SESSION * session,char_t * response)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t * string = NULL;
    uint16_t  count = 0;
    memset(session->rtsp_info.vs_data.gv_info.vod_server_url, 0 , MAX_RTSP_URL_LENGTH);
    string = (char_t *)strstr((const char_t *)response, (const char_t *)"Location: ");
    if(string != NULL)
        {
            string = string + ( sizeof("Location: ")-1 );
            while( !( string[count] == '\r' || string[count] == '\n' ||
            string[count] == '\0' || string[count] == ' ' ||
            string[count] == ';' ))
                {
                    session->rtsp_info.vs_data.gv_info.vod_server_url[count] = string[count];
                    count++;
                }
            session->rtsp_info.vs_data.gv_info.vod_server_url[count] = '\0';
        }
    return status;

}

/*******************************************************************************
 *
 *  Function Name : ProcessGCVTuningHeader
 *  Description   : This function will Parse the Tuning Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t ProcessGVTuningHeader(RTSP_SESSION * session,char_t * response)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t * string = NULL;

    string = (char_t *)strstr((const char_t *)response, (const char_t *)"Tuning: ");
    if(string != NULL)
        {
            string = string + ( sizeof("Tuning: ")-1 );
            string = (char_t *)strstr((const char_t *)response, (const char_t *)"frequency=");
            if(string != NULL)
                {
                    string = string + ( sizeof("frequency=")-1 );
                    session->rtsp_info.vs_data.gv_info.tuning_freq=atoi(string);
                }
            string = (char_t *)strstr((const char_t *)response, (const char_t *)"symbol_rate=");
            if(string != NULL)
                {
                    string = string + ( sizeof("symbol_rate=")-1 );
                    session->rtsp_info.vs_data.gv_info.symbol_rate=atoi(string);
                }
            string = (char_t *)strstr((const char_t *)response, (const char_t *)"modulation=");
            if(string != NULL)
                {
                    string = string + ( sizeof("modulation=")-1 );
                    session->rtsp_info.vs_data.gv_info.modulation=atoi(string);
                }
            string = (char_t *)strstr((const char_t *)response, (const char_t *)"FEC_inner=");
            if(string != NULL)
                {
                    string = string + ( sizeof("FEC_inner=")-1 );
                    session->rtsp_info.vs_data.gv_info.fec_inner=atoi(string);
                }
            string = (char_t *)strstr((const char_t *)response, (const char_t *)"FEC_outer=");
            if(string != NULL)
                {
                    string = string + ( sizeof("FEC_outer=")-1 );
                    session->rtsp_info.vs_data.gv_info.fec_outer=atoi(string);
                }

        }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessGCVChannelHeader
 *  Description   : This function will Parse the Channel Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t ProcessGVChannelHeader(RTSP_SESSION * session,char_t * response)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t * string = NULL;

    string = (char_t *)strstr((const char_t *)response, (const char_t *)"Channel: ");
    if(string != NULL)
        {
            string = string + ( sizeof("Channel: ")-1 );
            string = (char_t *)strstr((const char_t *)response, (const char_t *)"Tsid=");
            if(string != NULL)
                {
                    string = string + ( sizeof("Tsid=")-1 );
                    session->rtsp_info.vs_data.gv_info.ts_id=atoi(string);
                }
            string = (char_t *)strstr((const char_t *)response, (const char_t *)"Svcid=");
            if(string != NULL)
                {
                    string = string + ( sizeof("Svcid=")-1 );
                    session->rtsp_info.vs_data.gv_info.svc_id=atoi(string);
                }

        }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessGCVNoticeHeader
 *  Description   : This function will Parse the NoticeHeader .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t ProcessGVNoticeHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t *temp;
    
    temp=(char_t*)strstr((const char_t *)command_line,(const char_t *)"Notice: ");
    if(temp)
    {
        temp=(temp+(sizeof("Notice: ")-1));
        session->rtsp_info.announce_event=ANNOUNCE_NO_EVENT;
        session->rtsp_info.notice_code= atoi((const char_t *)temp);
        switch (session->rtsp_info.notice_code)
        {
            case 0:
            session->rtsp_info.announce_event= ANNOUNCE_NO_EVENT;
            break;

            case 1103: /* Playout Stalled, broadcast of recorded program is temporarily not available  */
            session->rtsp_info.announce_event = ANNOUNCE_PLAYOUT_STALLED;
            break;

            case 1104: /* Playout Resumed,  broadcast of recorded program restores */
            session->rtsp_info.announce_event = ANNOUNCE_PLAYOUT_RESUMED;
            break;

            case 2101: /* End of stream */
            session->rtsp_info.announce_event = ANNOUNCE_END_OF_STREAM;
            break;

            case 2104: /* Locate at the current live broadcast point*/
            session->rtsp_info.announce_event=ANNOUNCE_BEGIN_OF_STREAM;
            break;
                
            case 2401: /* Ticket is expired */
            session->rtsp_info.announce_event= ANNOUNCE_TICKET_EXPIRY;
            break;

            case 2403:/* Session torn down: Heart beats missed */
            session->rtsp_info.announce_event = ANNOUNCE_SESSION_TERMINATED_HEART_BEAT_MISSED;
            break;
            
            case 2404:/* Session torn down: Asset has been forcefully deleted on server */
            session->rtsp_info.announce_event = ANNOUNCE_SESSION_TERMINATED_ASSET_DELETED;
            break;
            
            case 2406:/* Session torn down: Any other reason */
            session->rtsp_info.announce_event = ANNOUNCE_SESSION_TERMINATION;
            break;

            case 4400: /*Error reading content data */
            session->rtsp_info.announce_event  = ANNOUNCE_DATA_READ_ERROR;
            break;

            case 5200: /* Session torn down : Resource Unavailable */
            session->rtsp_info.announce_event = ANNOUNCE_SESSION_TERMINATION_RESOURCE_UNAVAILABLE;
            break;

            case 5402: /*Client session terminated */
            session->rtsp_info.announce_event = ANNOUNCE_CLIENT_SESSION_TERMINATED;
            break;

            case 5403: /* Server shutting down */
            session->rtsp_info.announce_event = ANNOUNCE_SERVER_ISSUE;
            break;

            case 5502: /* Internal Server Error */
            session->rtsp_info.announce_event=ANNOUNCE_SERVER_INTERNAL_ISSUE;
            break;

            default:
            session->rtsp_info.announce_event = ANNOUNCE_NO_EVENT;
            break;
        }
    }
    return status;
}


/* DBS HD VOD Client : BitBand */

uint16_t CreateDHVAcceptHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t CreateDHVAcceptEncodingHeader(RTSP_SESSION * session,char_t * command_line);
const uint16_t DHV_REQUEST_SETUP_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_TRANSPORT,
        RTSP_HEADER_USERAGENT,
        RTSP_HEADER_ACCEPT_ENCODING,
        RTSP_HEADER_NONE
    };

const uint16_t DHV_REQUEST_PLAY_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_RANGE,
        RTSP_HEADER_SCALE,
        RTSP_HEADER_RTP_INFO,
        RTSP_HEADER_SPEED,
        RTSP_HEADER_USERAGENT,
        RTSP_HEADER_ACCEPT_ENCODING,
        RTSP_HEADER_NONE
    };

const uint16_t  DHV_REQUEST_PAUSE_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_USERAGENT,
        RTSP_HEADER_ACCEPT_ENCODING,
        RTSP_HEADER_NONE
    };

const uint16_t DHV_REQUEST_DESCRIBE_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_ACCEPT,
        RTSP_HEADER_NONE
    };

const HEADER_HANDLER dhv_request_header_handler[] =
    {
        {RTSP_HEADER_ACCEPT,CreateDHVAcceptHeader},
        {RTSP_HEADER_CSEQ,CreateDefaultCseqHeader},
        {RTSP_HEADER_RANGE,CreateDefaultRangeHeader},
        {RTSP_HEADER_SCALE, CreateDefaultScaleHeader},
        {RTSP_HEADER_SESSION,CreateDefaultSessionHeader},
        {RTSP_HEADER_SPEED,CreateDefaultSpeedHeader},
        {RTSP_HEADER_TRANSPORT,CreateDefaultTransportHeader},
        {RTSP_HEADER_USERAGENT,CreateDefaultUserAgentHeader},
        {RTSP_HEADER_CONTENT_LENGTH,CreateGVContentLengthHeader},
        {RTSP_HEADER_ACCEPT_ENCODING,CreateDHVAcceptEncodingHeader},
        {RTSP_HEADER_RTP_INFO,CreateDefaultRTP_InfoHeader},
        {RTSP_HEADER_NONE,NULL}
    };

const METHOD_HANDLER dhv_method_request_handler[] =
    {
        {DESCRIBE,DHV_REQUEST_DESCRIBE_HEADER_LIST},
        {SETUP,DHV_REQUEST_SETUP_HEADER_LIST},
        {PLAY,DHV_REQUEST_PLAY_HEADER_LIST},
        {PAUSE,DHV_REQUEST_PAUSE_HEADER_LIST},
        {ANNOUNCE,DEFAULT_REQUEST_ANNOUNCE_HEADER_LIST},
        {TEARDOWN,DEFAULT_REQUEST_TEARDOWN_HEADER_LIST},
        {REDIRECT,DEFAULT_REQUEST_REDIRECT_HEADER_LIST},
        {GET_PARAMETER,DEFAULT_REQUEST_GETPARAMETER_HEADER_LIST},
        {OPTIONS,DEFAULT_REQUEST_OPTIONS_HEADER_LIST},
        {COMMAND_NONE,NULL}

    };


/* Extra implementation for DBS HD VOD */

/*******************************************************************************
 *
 *  Function Name : CreateDHVAcceptHeader
 *  Description   : This function will include the Acceprt Header to  the message
 *
 *  Parameters    : RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

uint16_t CreateDHVAcceptHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    if(session->rtsp_info.session_id[0]!=0)
        {
            strcat((char_t *)command_line,(const char_t*)"Accept: text/parameters");
        }
    else
        {
            strcat((char_t *)command_line,(const char_t*)"Accept: application/sdp");
        }
    strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateDHVAcceptEncodingHeader
 *  Description   : This function will include the Acceprt Encoding Header to  the message
 *
 *  Parameters    : RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

uint16_t CreateDHVAcceptEncodingHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    strcat((char_t *)command_line,(const char_t*)"Accept-Encoding: BOCS");
    strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    return status;

}


/* ASTER CABLE VOD Client : Cisco */

uint16_t CreateAVSpecialURL(RTSP_SESSION * session,char_t * command_line);
uint16_t CreateAVTransportHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t CreateAVContentLengthHeader(RTSP_SESSION * session,char_t * command_line);
uint16_t CreateAVGetParameterBody(RTSP_SESSION * session,char_t * command_line);
uint16_t ProcessAVGetParameterBody(RTSP_SESSION * session,char_t * response);
uint16_t ProcessAVTuningHeader(RTSP_SESSION * session,char_t * response);
uint16_t ProcessAVChannelHeader(RTSP_SESSION * session,char_t * response);
uint16_t ProcessAVLocationHeader(RTSP_SESSION * session,char_t * response);

const uint16_t AV_REQUEST_DESCRIBE_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_ACCEPT,
        RTSP_HEADER_NONE
    };

const uint16_t AV_REQUEST_SETUP_HEADER_LIST []=
    {
        SPECIAL_URL,
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_USERAGENT,
        RTSP_HEADER_TRANSPORT,
        RTSP_HEADER_AUTHERIZATION,
        RTSP_HEADER_STOKEN,
        RTSP_HEADER_NONE
    };

const uint16_t AV_REQUEST_PLAY_HEADER_LIST []=
    {
        SPECIAL_URL,
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_SCALE,
        RTSP_HEADER_RANGE,
        RTSP_HEADER_NONE
    };

const uint16_t AV_REQUEST_GETPARAMETER_HEADER_LIST []=
    {
        SPECIAL_URL,
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_ACCEPT,
        RTSP_HEADER_CONTENT_LENGTH,
        GET_PARAMETER_BODY,
        RTSP_HEADER_NONE
    };

const uint16_t AV_REQUEST_TEARDOWN_HEADER_LIST []=
    {
        SPECIAL_URL,
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_NONE
    };

const HEADER_HANDLER av_request_header_handler[]=
    {
        {RTSP_HEADER_ACCEPT,CreateDefaultAcceptHeader},
        {RTSP_HEADER_CSEQ,CreateDefaultCseqHeader},
        {RTSP_HEADER_RANGE,CreateDefaultRangeHeader},
        {RTSP_HEADER_SCALE, CreateDefaultScaleHeader},
        {RTSP_HEADER_SESSION,CreateDefaultSessionHeader},
        {RTSP_HEADER_SPEED,CreateDefaultSpeedHeader},
        {RTSP_HEADER_TRANSPORT,CreateAVTransportHeader},
        {RTSP_HEADER_USERAGENT,CreateDefaultUserAgentHeader},
        {RTSP_HEADER_CONTENT_LENGTH,CreateAVContentLengthHeader},
        {RTSP_HEADER_AUTHERIZATION,CreateDefaultAuthorizationHeader},
        {GET_PARAMETER_BODY,CreateAVGetParameterBody},
        {SPECIAL_URL,CreateAVSpecialURL},
        {RTSP_HEADER_NONE,NULL}
    };

const METHOD_HANDLER av_method_request_handler[] =
    {
        {DESCRIBE,AV_REQUEST_DESCRIBE_HEADER_LIST},
        {SETUP,AV_REQUEST_SETUP_HEADER_LIST},
        {PLAY,AV_REQUEST_PLAY_HEADER_LIST},
        {PAUSE,DEFAULT_REQUEST_PAUSE_HEADER_LIST},
        {ANNOUNCE,DEFAULT_REQUEST_ANNOUNCE_HEADER_LIST},
        {TEARDOWN,AV_REQUEST_TEARDOWN_HEADER_LIST},
        {REDIRECT,DEFAULT_REQUEST_REDIRECT_HEADER_LIST},
        {GET_PARAMETER,AV_REQUEST_GETPARAMETER_HEADER_LIST},
        {OPTIONS,DEFAULT_REQUEST_OPTIONS_HEADER_LIST},
        {COMMAND_NONE,NULL}

    };

const uint16_t AV_RESPONSE_SETUP_HEADER_LIST []=
    {

        RTSP_HEADER_SESSION,
        RTSP_HEADER_CHANNEL,
        RTSP_HEADER_TUNING,
        RTSP_HEADER_WWW_AUTHENTICATE,
        RTSP_HEADER_LOCATION,
        RTSP_HEADER_NONE
    };

const uint16_t  AV_RESPONSE_ANNOUNCE_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_NOTICE,
        RTSP_HEADER_NONE
    };


const uint16_t AV_RESPONSE_PLAY_HEADER_LIST []=
    {
        RTSP_HEADER_RANGE,
        RTSP_HEADER_SCALE,
        RTSP_HEADER_NONE
    };

const uint16_t AV_RESPONSE_GETPARAMETER_HEADER_LIST []=
    {
        GET_PARAMETER_BODY,
        RTSP_HEADER_NONE
    };

const HEADER_HANDLER av_response_header_handler[] =
    {
        {RTSP_HEADER_CSEQ,ProcessDefaultCseqHeader},
        {RTSP_HEADER_RANGE,ProcessDefaultRangeHeader},
        {RTSP_HEADER_SCALE, ProcessDefaultScaleHeader},
        {RTSP_HEADER_SESSION,ProcessDefaultSessionHeader},
        {RTSP_HEADER_SPEED,ProcessDefaultSpeedHeader},
        {RTSP_HEADER_NOTICE,ProcessGVNoticeHeader},
        {RTSP_HEADER_TUNING,ProcessAVTuningHeader},
        {RTSP_HEADER_CHANNEL,ProcessAVChannelHeader},
        {RTSP_HEADER_WWW_AUTHENTICATE,ProcessDefaultWWWAuthenticateHeader},
        {RTSP_HEADER_LOCATION,ProcessAVLocationHeader},
        {GET_PARAMETER_BODY,ProcessAVGetParameterBody},
        {SDP_INFO,ProcessDefaultSDP},
        {RTSP_HEADER_NONE,NULL}
    };

const METHOD_HANDLER av_method_response_handler[] =
    {
        {DESCRIBE,DEFAULT_RESPONSE_DESCRIBE_HEADER_LIST},
        {SETUP,AV_RESPONSE_SETUP_HEADER_LIST},
        {PLAY,AV_RESPONSE_PLAY_HEADER_LIST},
        {PAUSE,DEFAULT_RESPONSE_PAUSE_HEADER_LIST},
        {ANNOUNCE,AV_RESPONSE_ANNOUNCE_HEADER_LIST},
        {TEARDOWN,DEFAULT_RESPONSE_TEARDOWN_HEADER_LIST},
        {REDIRECT,DEFAULT_RESPONSE_REDIRECT_HEADER_LIST},
        {GET_PARAMETER,AV_RESPONSE_GETPARAMETER_HEADER_LIST},
        {OPTIONS,DEFAULT_RESPONSE_OPTIONS_HEADER_LIST},
        {COMMAND_NONE,NULL}

    };

/* Extra implementation  for Aster Cable Vod */

/*******************************************************************************
 *
 *  Function Name : CreateACVSpecialURL
 *  Description   : This function will create special url to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

uint16_t CreateAVSpecialURL(RTSP_SESSION * session,char_t * command_line)
{

/* This a special case for ASTER bcaus the url carries info regarding asset , service group and entitlement */
/* When this function is called the url is already embedded to the message . so we have to clear some of the string */
/* The Aster play request nneeds a * rather than URL. Change this also */

/******************************************************************************

Command_line before :  SETUP rtsp://10.201.232.12:554 RTSP/1.0
command line after:    SETUP rtsp://10.1.191.5/bb3aa32f-afee-4f4f-bd50-
                        95b4244193a1?STBId=41005573666&VODServingAreaId=
                        364053805&Entitlement=ab3c85bf-4a45-45f7-a228-8ac1e03fbe25&Signature=abcde
                        RTSP/1.0\r\n

Command_line before :   PLAY rtsp://10.201.232.12:554 RTSP/1.0
command line after:     PLAY * RTSP/1.0

*********************************************************************************/

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t buffer[BUFFER_LENGTH] = {0};
    char_t * string = NULL;

    string = (char_t *)strstr((const char_t *)command_line, (const char_t *)SETUP_COMMAND);
    if(string)
        {
            string = (char_t *)strstr((const char_t *)command_line, (const char_t *)"RTSP/1.0");
            if(string != NULL)
                {
                    string--;
                    memset(string,0,(sizeof("RTSP/1.0")+1));
                    strcat((char_t *)command_line, "/");
                    memset(buffer, 0, sizeof(buffer));
                    sprintf(buffer,"%s",session->rtsp_info.configuration.vsc_params.cfg_params.av_params.asset_id);
                    strcat((char_t *)command_line,(const char_t *)buffer);
                    strcat((char_t *)command_line, "?STBId=");
                    memset(buffer, 0, sizeof(buffer));
                    sprintf(buffer,"%s",session->rtsp_info.configuration.vsc_params.cfg_params.av_params.stb_id);
                    strcat((char_t *)command_line,(const char_t *)buffer);
                    strcat((char_t *)command_line, "&VODServingAreaId=");
                    memset(buffer, 0, sizeof(buffer));
                    sprintf(buffer,"0x%x",session->rtsp_info.configuration.vsc_params.cfg_params.av_params.vod_serving_area_id);
                    strcat((char_t *)command_line,(const char_t *)buffer);
                    strcat((char_t *)command_line, " RTSP/1.0");
                    strcat((char_t *)command_line,(const char_t *)NEW_LINE );

                }
        }
    else
        {
            string = (char_t *)strstr((const char_t *)command_line, (const char_t *)PLAY_COMMAND);
            if(string)
                {
                    memset(command_line,0,COMMAND_LINE_LENGTH);
                    strcpy((char_t *)command_line,(const char_t *) PLAY_COMMAND);
                    strcat((char_t *)command_line,"*");
                    strcat((char_t *)command_line, (const char_t *)PROTOCOL_VERSION);
                    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
                }
            else
                {

                    string = (char_t *)strstr((const char_t *)command_line, (const char_t *)GET_PARAMETER_COMMAND);
                    if(string)
        {
            memset(command_line,0,COMMAND_LINE_LENGTH);
                            strcpy((char_t *)command_line,(const char_t *) GET_PARAMETER_COMMAND);
            strcat((char_t *)command_line,"*");
            strcat((char_t *)command_line, (const char_t *)PROTOCOL_VERSION);
            strcat((char_t *)command_line, (const char_t *)NEW_LINE);
        }
                    else
                        {
                            string = (char_t *)strstr((const char_t *)command_line, (const char_t *)TEARDOWN_COMMAND);
                            if(string)
                                {
                                    memset(command_line,0,COMMAND_LINE_LENGTH);
                                    strcpy((char_t *)command_line,(const char_t *) TEARDOWN_COMMAND);
                                    strcat((char_t *)command_line,"*");
                                    strcat((char_t *)command_line, (const char_t *)PROTOCOL_VERSION);
                                    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
                                }

                        }

                }

        }

    return status;

}


/*******************************************************************************
 *
 *  Function Name : CreateACVTransportHeader
 *  Description   : This function will include the Transport Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

uint16_t CreateAVTransportHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t buffer[BUFFER_LENGTH] = {0};
    
    memset(buffer, 0, sizeof(buffer));
    strcat((char_t *)command_line, "Transport: ");
    sprintf(buffer,"%s",Transport_method_string[session->rtsp_info.configuration.stm]);
    strcat((char_t *)command_line,(const char_t *)buffer);
    strcat((char_t *)command_line, ";unicast;client=");
    memset(buffer, 0, sizeof(buffer));
    sprintf(buffer,"%s",session->rtsp_info.configuration.vsc_params.cfg_params.av_params.stb_id);
    strcat((char_t *)command_line,(const char_t *)buffer);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateACVContentLengthHeader
 *  Description   : This function will include the Content Length Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

uint16_t CreateAVContentLengthHeader(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    strcat((char_t *)command_line, "Content-Length: 31");
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateACVGetParameterBody
 *  Description   : This function will include the Get Parameter Body to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/


uint16_t CreateAVGetParameterBody(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;

    strcat((char_t *)command_line, (const char_t *)NEW_LINE); /*This new line corresponds to end
                                                                of message body*/
    strcat((char_t *)command_line, (const char_t *)"stream_state");
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    strcat((char_t *)command_line, (const char_t *)"position");
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    strcat((char_t *)command_line, (const char_t *)"Scale");

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessACVGetParameterBody
 *  Description   : This function will parse the Get Parameter Body from the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * server_message : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

uint16_t ProcessAVGetParameterBody(RTSP_SESSION * session,char_t * response)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t * string = NULL;

    string = (char_t *)strstr((const char_t *)response, (const char_t *)"position: npt=");

    if(string != NULL)
    {
        string = string + ( sizeof("position: npt=")-1 );
        session->rtsp_info.current_play_position=NPTToMilliseconds(string);
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : ProcessACVTuningHeader
 *  Description   : This function will Parse the Tuning Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t ProcessAVTuningHeader(RTSP_SESSION * session,char_t * response)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t * string = NULL;

    string = (char_t *)strstr((const char_t *)response, (const char_t *)"Tuning: ");
    if(string != NULL)
        {
            string = string + ( sizeof("Tuning: ")-1 );
            string = (char_t *)strstr((const char_t *)response, (const char_t *)"frequency=");
            if(string != NULL)
                {
                    string = string + ( sizeof("frequency=")-1 );
                    session->rtsp_info.vs_data.av_info.tuning_freq=atoi(string);
                }
            string = (char_t *)strstr((const char_t *)response, (const char_t *)"symbol_rate=");
            if(string != NULL)
                {
                    string = string + ( sizeof("symbol_rate=")-1 );
                    session->rtsp_info.vs_data.av_info.symbol_rate=atoi(string);
                }
            string = (char_t *)strstr((const char_t *)response, (const char_t *)"modulation=");
            if(string != NULL)
                {
                    string = string + ( sizeof("modulation=")-1 );
                    session->rtsp_info.vs_data.av_info.modulation=atoi(string);
                }
            string = (char_t *)strstr((const char_t *)response, (const char_t *)"FEC_inner=");
            if(string != NULL)
                {
                    string = string + ( sizeof("FEC_inner=")-1 );
                    session->rtsp_info.vs_data.av_info.fec_inner=atoi(string);
                }
            string = (char_t *)strstr((const char_t *)response, (const char_t *)"FEC_outer=");
            if(string != NULL)
                {
                    string = string + ( sizeof("FEC_outer=")-1 );
                    session->rtsp_info.vs_data.av_info.fec_outer=atoi(string);
                }

        }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessACVChannelHeader
 *  Description   : This function will Parse the Channel Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t ProcessAVChannelHeader(RTSP_SESSION * session,char_t * response)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t * string = NULL;

    string = (char_t *)strstr((const char_t *)response, (const char_t *)"Channel: ");
    if(string != NULL)
        {
            string = string + ( sizeof("Channel: ")-1 );
            string = (char_t *)strstr((const char_t *)response, (const char_t *)"Tsid=");
            if(string != NULL)
                {
                    string = string + ( sizeof("Tsid=")-1 );
                    session->rtsp_info.vs_data.av_info.ts_id=atoi(string);
                }
            string = (char_t *)strstr((const char_t *)response, (const char_t *)"Svcid=");
            if(string != NULL)
                {
                    string = string + ( sizeof("Svcid=")-1 );
                    session->rtsp_info.vs_data.av_info.svc_id=atoi(string);
                }

        }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessAVLocationHeader
 *  Description   : This function will Parse the Location Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t ProcessAVLocationHeader(RTSP_SESSION * session,char_t * response)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t * string = NULL;
    uint16_t  count = 0;
    if(session->rtsp_info.state != SM_AUTHORISE)
        {
            memset(session->rtsp_info.server_info[session->current_server].rtsp_url, 0 , MAX_RTSP_URL_LENGTH);
            string = (char_t *)strstr((const char_t *)response, (const char_t *)"Location: ");
            if(string != NULL)
                {
                    string = string + ( sizeof("Location: ")-1 );
                    while( !( string[count] == '\r' || string[count] == '\n' ||
                    string[count] == '\0' || string[count] == ' ' ||
                    string[count] == ';' ))
                        {
                            session->rtsp_info.server_info[session->current_server].rtsp_url[count] = string[count];
                            count++;
                        }
                    session->rtsp_info.server_info[session->current_server].rtsp_url[count] = '\0';
                }
        }
    return status;
}

/* WENZHOU CABLE VOD Client : Huawei */

static uint16_t CreateWENZVAcceptHeader(RTSP_SESSION * session,char_t * command_line);
static uint16_t CreateWENZVTransportHeader(RTSP_SESSION * session,char_t * command_line);
static uint16_t CreateWENZVContentLengthHeader(RTSP_SESSION * session,char_t * command_line);
static uint16_t CreateWENZVGetParameterBody(RTSP_SESSION * session,char_t * command_line);
static uint16_t CreateWENZVRangeHeader(RTSP_SESSION * session,char_t * command_line );
static uint16_t ProcessWENZVLocationHeader(RTSP_SESSION * session,char_t * response);
static uint16_t ProcessWENZVXNoticeHeader(RTSP_SESSION * session,char_t * command_line);

static uint16_t ProcessWENZVTimeShiftRange(RTSP_SESSION * session,char_t* response);
static int16_t ConvertSecondsToUTC(char* utc, uint32_t time_in_secs);
static int16_t Rtsp_gmtime(uint32_t time_in_secs, struct tm *timep);

const uint16_t WENZV_REQUEST_SETUP_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_TRANSPORT,
        RTSP_HEADER_USERAGENT,
        RTSP_HEADER_NONE
    };


const uint16_t WENZV_REQUEST_TEARDOWN_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_USERAGENT,
        RTSP_HEADER_NONE
    };

const uint16_t WENZV_REQUEST_PLAY_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_SCALE,
        RTSP_HEADER_RANGE,
        RTSP_HEADER_USERAGENT,
        RTSP_HEADER_NONE
    };

const uint16_t WENZV_REQUEST_GETPARAMETER_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_SESSION,
        RTSP_HEADER_USERAGENT,
        RTSP_HEADER_CONTENT_LENGTH,
        GET_PARAMETER_BODY,
        RTSP_HEADER_NONE
    };
const uint16_t WENZV_REQUEST_DESCRIBE_HEADER_LIST []=
    {
        RTSP_HEADER_CSEQ,
        RTSP_HEADER_ACCEPT,
        RTSP_HEADER_USERAGENT,
        RTSP_HEADER_NONE
    };


const HEADER_HANDLER wenzv_request_header_handler[] =
    {
        {RTSP_HEADER_ACCEPT,CreateWENZVAcceptHeader},
        {RTSP_HEADER_CSEQ,CreateDefaultCseqHeader},
        {RTSP_HEADER_RANGE,CreateWENZVRangeHeader},
        {RTSP_HEADER_SCALE, CreateDefaultScaleHeader},
        {RTSP_HEADER_SESSION,CreateDefaultSessionHeader},
        {RTSP_HEADER_SPEED,CreateDefaultSpeedHeader},
        {RTSP_HEADER_TRANSPORT,CreateWENZVTransportHeader},
        {RTSP_HEADER_USERAGENT,CreateDefaultUserAgentHeader},
        {RTSP_HEADER_CONTENT_LENGTH,CreateWENZVContentLengthHeader},
        {GET_PARAMETER_BODY,CreateWENZVGetParameterBody},
        {RTSP_HEADER_NONE,NULL}
    };

const METHOD_HANDLER wenzv_method_request_handler[] =
    {
        {DESCRIBE,WENZV_REQUEST_DESCRIBE_HEADER_LIST},
        {SETUP,WENZV_REQUEST_SETUP_HEADER_LIST},
        {PLAY,WENZV_REQUEST_PLAY_HEADER_LIST},
        {PAUSE,DEFAULT_REQUEST_PAUSE_HEADER_LIST},
        {ANNOUNCE,DEFAULT_REQUEST_ANNOUNCE_HEADER_LIST},
        {TEARDOWN,WENZV_REQUEST_TEARDOWN_HEADER_LIST},
        {REDIRECT,DEFAULT_REQUEST_REDIRECT_HEADER_LIST},
        {GET_PARAMETER,WENZV_REQUEST_GETPARAMETER_HEADER_LIST},
        {OPTIONS,DEFAULT_REQUEST_OPTIONS_HEADER_LIST},
        {COMMAND_NONE,NULL}

    };

const uint16_t WENZV_RESPONSE_DESCRIBE_HEADER_LIST []=
    {
        (uint16_t)RTSP_HEADER_LOCATION,
        (uint16_t)RTSP_HEADER_SESSION,
        (uint16_t)SDP_INFO,
        (uint16_t)RTSP_HEADER_NONE
    };


const uint16_t WENZV_RESPONSE_SETUP_HEADER_LIST []=
{
        (uint16_t)RTSP_HEADER_SESSION,
        (uint16_t)RTSP_HEADER_TRANSPORT,
        (uint16_t)RTSP_HEADER_LOCATION,
        (uint16_t)RTSP_HEADER_NONE
};


const uint16_t WENZV_RESPONSE_ANNOUNCE_HEADER_LIST []=
{
        (uint16_t)RTSP_HEADER_CSEQ,
        (uint16_t)RTSP_HEADER_SESSION,
        (uint16_t)RTSP_HEADER_XNOTICE,
        (uint16_t)RTSP_HEADER_NONE
};

const uint16_t WENZV_RESPONSE_GETPARAMETER_HEADER_LIST []=
{
        (uint16_t)TIMESHIFT_RANGE,
        (uint16_t)RTSP_HEADER_NONE
};

const HEADER_HANDLER wenzv_response_header_handler[] =
    {
        {RTSP_HEADER_CSEQ,ProcessDefaultCseqHeader},
        {RTSP_HEADER_RANGE,ProcessDefaultRangeHeader},
        {RTSP_HEADER_SCALE, ProcessDefaultScaleHeader},
        {RTSP_HEADER_LOCATION, ProcessWENZVLocationHeader},
        {RTSP_HEADER_SESSION,ProcessDefaultSessionHeader},
        {RTSP_HEADER_SPEED,ProcessDefaultSpeedHeader},
        {RTSP_HEADER_XNOTICE,ProcessWENZVXNoticeHeader},
        {SDP_INFO,ProcessDefaultSDP},
        {TIMESHIFT_RANGE, ProcessWENZVTimeShiftRange},
        {RTSP_HEADER_NONE,NULL}
    };

const METHOD_HANDLER wenzv_method_response_handler[] =
    {
        {DESCRIBE,WENZV_RESPONSE_DESCRIBE_HEADER_LIST},
        {SETUP,WENZV_RESPONSE_SETUP_HEADER_LIST},
        {PLAY,DEFAULT_RESPONSE_PLAY_HEADER_LIST},
        {PAUSE,DEFAULT_RESPONSE_PAUSE_HEADER_LIST},
        {ANNOUNCE,WENZV_RESPONSE_ANNOUNCE_HEADER_LIST},
        {TEARDOWN,DEFAULT_RESPONSE_TEARDOWN_HEADER_LIST},
        {REDIRECT,DEFAULT_RESPONSE_REDIRECT_HEADER_LIST},
        {GET_PARAMETER,WENZV_RESPONSE_GETPARAMETER_HEADER_LIST},
        {OPTIONS,DEFAULT_RESPONSE_OPTIONS_HEADER_LIST},
        {COMMAND_NONE,NULL}
    };


/* Extra implementation  for wenzouh Cable Vod */

/*******************************************************************************
 *   Function Name : CreateWENZVAcceptHeader
 *  Description   : This function will create the Accept Header .
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                        char_t * command_line : The message pointer.
 *  Changes      :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/
static uint16_t CreateWENZVAcceptHeader(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    
    strcat((char_t *)command_line,(const char_t*)"Accept: application/sdp");
    strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    strcat((char_t *)command_line,(const char_t*)"Accept: application/x-rtsp-mh");
    strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    return status;

}

/* Extra implementation  for wenzouh Cable Vod */

/*******************************************************************************
 *
 *  Function Name : CreateWENZVTransportHeader
 *  Description   : This function will create the Transport Header .
 *  Parameters     : RTSP_SESSION * session : The pointer to session datatstructure
 *                          char_t * command_line : The message pointer.
 *  Changes      :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

static uint16_t CreateWENZVTransportHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t buffer[BUFFER_LENGTH] = {0};
        
    memset(buffer, 0, sizeof(buffer));
    strcat((char_t *)command_line, "Transport: ");
    sprintf(buffer,"%s",Transport_method_string[session->rtsp_info.configuration.stm]);
    strcat((char_t *)command_line,(const char_t *)buffer);
    strcat((char_t *)command_line, ";unicast;mode=\"PLAY\";destination=");
    memset(buffer, 0, sizeof(buffer));
    /* ULive01298551 */
    snprintf(buffer,sizeof(buffer),"%s;client_port=%s;",session->rtsp_info.configuration.client_details.client_ip,session->rtsp_info.configuration.client_details.client_ip_port_range);
    strcat((char_t *)command_line,(const char_t *)buffer);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateWENZVContentLengthHeader
 *  Description   : This function will include the Content Length Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

static uint16_t CreateWENZVContentLengthHeader(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status =(uint16_t)RTSP_ERR_OK;
    
    if(session->rtsp_info.asset_type == ASSET_TSTV )
    {
        /* 21 is the length of \r\nx-Timeshift_Range\r\n */
        strcat((char_t *)command_line, "Content-Length: 21");
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateWENZVGetParameterBody
 *  Description   : This function will include the Get Parameter Body to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/


static uint16_t CreateWENZVGetParameterBody(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;

    if(session->rtsp_info.asset_type == ASSET_TSTV )
    {
        strcat((char_t *)command_line, (const char_t *)NEW_LINE); /*This new line corresponds to begining of message body*/
        strcat((char_t *)command_line, (const char_t *)NEW_LINE);
        strcat((char_t *)command_line, (const char_t *)"x-Timeshift_Range");
        strcat((char_t *)command_line, (const char_t *)NEW_LINE); /* This new line corresponds to end of message body */
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateWENZVRangeHeader
 *  Description   : This function will include the Range Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

static uint16_t CreateWENZVRangeHeader(RTSP_SESSION * session,char_t * command_line )
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t buffer[BUFFER_LENGTH] = {0};
    char_t utc_time[BUFFER_LENGTH];
    memset(buffer, 0, sizeof(buffer));
    memset(utc_time, 0, sizeof(utc_time));

    if( session->rtsp_info.asset_type == ASSET_TSTV )
    {
        /* For TSTV when we reach BOS or if an user intends to JUMP to an
           event beyond the first event in the TSTV window we get a request to set position 0
           so we use 0 to identify that we have to start playing from beginning of the window */
        if(0 == session->rtsp_info.start_position)
        {
            sprintf(buffer, "Range: clock=beginning-");
            strcat((char_t *)command_line, (const char_t *)buffer);
            strcat((char_t *)command_line,(const char_t *) NEW_LINE);
        }
        else if(session->rtsp_info.start_position!=RTSP_DONT_CARE)
        {
            if((uint16_t)RTSP_ERR_OK == ConvertSecondsToUTC(utc_time,session->rtsp_info.start_position))
            {
                sprintf(buffer, "Range: clock=");
                strcat((char_t *)command_line, (const char_t *)buffer);
                strcat((char_t *)command_line, utc_time);
                strcat((char_t *)command_line, "Z-");
                strcat((char_t *)command_line,(const char_t *) NEW_LINE);
            }
            else
            {
                RTSP_DEBUG_ERROR(("CreateWENZVRangeHeader: Invalid epoch time\n"));
                status = (uint16_t)RTSP_ERR_INVALID_REQUEST;
            }
        }
    }
    else
    {
        if(session->rtsp_info.start_position!=RTSP_DONT_CARE)
        {
            if(session->rtsp_info.end_position==RTSP_DONT_CARE)
            {
                sprintf(buffer, "Range: npt=%u.%u-", (session->rtsp_info.start_position/1000),(session->rtsp_info.start_position%1000));
            }
            else
            {
                sprintf(buffer, "Range: npt=%u.%u-%u.%u", (session->rtsp_info.start_position/1000),(session->rtsp_info.start_position%1000),(session->rtsp_info.end_position/1000),(session->rtsp_info.end_position%1000));
            }
            strcat((char_t *)command_line, (const char_t *)buffer);
            strcat((char_t *)command_line,(const char_t *) NEW_LINE);
        }
    }
    return status;

}



/*******************************************************************************
 *
 *  Function Name : ProcessWENZVLocationHeader
 *  Description   : This function will Parse the Location Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
static uint16_t ProcessWENZVLocationHeader(RTSP_SESSION * session,char_t * response)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t * string = NULL;
    uint16_t  count = 0;
    
    if(session->rtsp_info.state != SM_AUTHORISE)
        {

            string = (char_t *)strstr((const char_t *)response, (const char_t *)"Location: ");
            if(string != NULL)
                {
                    memset(session->rtsp_info.server_info[session->current_server].rtsp_url, 0 , MAX_RTSP_URL_LENGTH);
                    string = string + ( sizeof("Location: ")-1 );
                    while( !( string[count] == '\r' || string[count] == '\n' ||
                    string[count] == '\0' || string[count] == ' ' ||
                    string[count] == ';' ))
                        {
                            session->rtsp_info.server_info[session->current_server].rtsp_url[count] = string[count];
                            count++;
                        }
                    session->rtsp_info.server_info[session->current_server].rtsp_url[count] = '\0';
                }
        }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : ProcessWENZVTimeShiftRange
 *  Description   : This function will Parse Time Shift Range .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static uint16_t ProcessWENZVTimeShiftRange(RTSP_SESSION * session,char_t* response)
{

    uint16_t status = (uint16_t)RTSP_ERR_INVALID_RANGE;
    char_t * tempStr=response;
    uint32_t contentlength;

    do
    {
        tempStr = (char_t *)strstr((const char_t*)response,(const char_t*)"Content-Length");
        if(NULL == tempStr)
            break;
            
        tempStr = (char_t *)strstr((const char_t*)tempStr,(const char_t*)":");
        if(NULL == tempStr)
            break;
            
        tempStr++;
        contentlength=atoi(tempStr);

        if(contentlength>0)
        {
            tempStr = (char_t *)strstr((const char_t*)tempStr,(const char_t*)"x-Timeshift_Range");
            if(NULL == tempStr)
                break;
                
            tempStr = (char_t *)strstr((const char_t*)tempStr,(const char_t*)"clock");
            if(NULL == tempStr)
                break;
                
            tempStr = (char_t *)strstr((const char_t*)tempStr,(const char_t*)"=");
            if(NULL == tempStr)
                break;
                
            tempStr++;
            session->rtsp_info.tstv_window.window_start_time = UTCToSeconds(tempStr);
            
            tempStr = (char_t *)strstr((const char_t*)tempStr,(const char_t*)"-");
            if(NULL == tempStr)
                break;
                
            tempStr++;
            session->rtsp_info.tstv_window.window_end_time = UTCToSeconds(tempStr);
            status = (uint16_t)RTSP_ERR_OK;
            
            if(session->rtsp_info.current_play_position == 0)
            {
               /* When the playback starts with PAUSE there won't be current play position
                 acquired from the server yet so, we use the window end time as current play position */
               session->rtsp_info.current_play_position = session->rtsp_info.tstv_window.window_end_time;
            }
        }

        else
        { /* no timeshiftwindow, invalid range */
            RTSP_DEBUG_ERROR(("ProcessWENZVTimeShiftRange: Invalid time shift range\n"));
        }
    }
    while(FALSE);
    return status;

}


/*******************************************************************************
 *
 *  Function Name : ProcessWENZVXNoticeHeader
 *  Description   : This function will Parse the NoticeHeader .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes      :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
static uint16_t ProcessWENZVXNoticeHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t *temp;
    
    temp=(char_t*)strstr((const char_t *)command_line,(const char_t *)"x-notice: ");
    if(temp)
    {
        temp=(temp+(sizeof("x-notice: ")-1));
        session->rtsp_info.notice_code=atoi((const char_t *)temp);
        session->rtsp_info.announce_event = ANNOUNCE_NO_EVENT;
        switch (session->rtsp_info.notice_code)
        {
            case 0:
            session->rtsp_info.announce_event= ANNOUNCE_NO_EVENT;
            break;

            case 1101: /* Playout Cancelled, broadcast of recorded program is cancelled */
            session->rtsp_info.announce_event=ANNOUNCE_PLAYOUT_CANCELLED;
            break;
            
            case 1102: /* Playout Started, broadcast of recorded program starts */
            session->rtsp_info.announce_event=ANNOUNCE_PLAYOUT_STARTED;
            break;

            case 1103: /* Playout Stalled, broadcast of recorded program is temporarily not available  */
            session->rtsp_info.announce_event = ANNOUNCE_PLAYOUT_STALLED;
            break;

            case 1104: /* Playout Resumed,  broadcast of recorded program restores */
            session->rtsp_info.announce_event = ANNOUNCE_PLAYOUT_RESUMED;
            break;

            case 2101: /* End of stream */
            session->rtsp_info.announce_event = ANNOUNCE_END_OF_STREAM;
            break;

            case 2102: /* Begin of stream */
            session->rtsp_info.announce_event = ANNOUNCE_BEGIN_OF_STREAM;
            break;
                
            case 2103: /* Compulsory quit */
            session->rtsp_info.announce_event=ANNOUNCE_COMPULSORY_QUIT;
            break;

            case 2104: /* Locate at the current live broadcast point*/
            session->rtsp_info.announce_event=ANNOUNCE_LOCATE_AT_CURRENT_LIVE;
            break;
                
            case 2105: /* Service has not been subscribed */
            session->rtsp_info.announce_event=ANNOUNCE_SERVICE_NOT_SUBSCRIBED;
            break;

            case 2400: /* Session Expired, the valid period of Session is detected as expired by the ticket */
            session->rtsp_info.announce_event=ANNOUNCE_SESSION_EXPIRED;
            break;

            case 2401: /* Ticket expired */
            session->rtsp_info.announce_event= ANNOUNCE_TICKET_EXPIRY;
            break;

            case 4401: /* Bad File, unable to open requested file */
            session->rtsp_info.announce_event=ANNOUNCE_BAD_FILE;
            break;

            case 4402: /* Missing File, requested file does not exist */
            session->rtsp_info.announce_event=ANNOUNCE_MISSING_FILE;
            break;

            case 5201: /* Insufficient MDS Bandwidth */
            session->rtsp_info.announce_event=ANNOUNCE_INSUFFICIENT_MDS_BANDWIDTH;
            break;

            case 5400: /* Server Resource No Longer Available */
            session->rtsp_info.announce_event=ANNOUNCE_SERVER_RESOURCE_NOT_AVAILABLE;
            break;

            case 5401: /* DownStream Failure */
            session->rtsp_info.announce_event=ANNOUNCE_DOWNSTREAM_FAILURE;
            break;

            case 5402: /*Client session terminated */
            session->rtsp_info.announce_event = ANNOUNCE_CLIENT_SESSION_TERMINATED;
            break;

            case 5403: /* Server shutting down */
            session->rtsp_info.announce_event = ANNOUNCE_SERVER_ISSUE;
            break;

            case 5500: /* Server Error, an unknown error occurs*/
            session->rtsp_info.announce_event=ANNOUNCE_SERVER_UNKNOWN_ERROR;
            break;

            case 5502: /* Internal Server Error */
            session->rtsp_info.announce_event=ANNOUNCE_SERVER_INTERNAL_ISSUE;
            break;

            default:
            session->rtsp_info.announce_event = ANNOUNCE_NO_EVENT;
            break;
        }
    }
        
    return status;
}


 
/*******************************************************************************
 *
 *  Function Name : ConvertSecondsToUTC
 *  Description   : This function will convert number of seconds elapsed since 1970 to UTC time
 *  Parameters    : char* utc: pointer to the utc time where the result will be stored,
 *                             the memory should be long enough to hold the UTC time
 *                        uint32_t time_in_secs : epoch time in seconds
 *                        The format of UTC is yyyymmddThrminsec, example: 19961108T142300
 *  Changes      :
 *  Returns       : uint16_t    Status RTSP_ERR_OK  if OK.
 *                                     RTSP_NOT_OK if Failure
 *
 ******************************************************************************/

static int16_t ConvertSecondsToUTC(char* utc, uint32_t time_in_secs)
{

    struct tm utc_time;
    int16_t status = RTSP_NOT_OK;
    char *ptr = utc;

    /* CQ 885864: On Huawei Libra STB's which use ARM toolchain gmtime() was not
       implemented so TSTV Jump was not performed everytime */

    memset(&utc_time , 0 , sizeof(utc_time));

    if(ptr)
    {
        status = Rtsp_gmtime(time_in_secs, &utc_time);

        if((int16_t)RTSP_ERR_OK == status)
        {
            utc_time.tm_year += RTSP_YEAR_0; /* since tm_year is years since 1900 */
            utc_time.tm_mon++;

            sprintf(ptr, "%04d%02d%02d%c%02d%02d%02d",
                    utc_time.tm_year, utc_time.tm_mon, utc_time.tm_mday,
                    'T', utc_time.tm_hour, utc_time.tm_min, utc_time.tm_sec);
        }
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : Rtsp_gmtime
 *  Description   : This function will convert number of seconds elapsed since 1970 to struct tm format
 *  Parameters    : uint32_t time_in_secs : EPOCH time in seconds
 *                  struct tm * - reference to the struct tm
 *  Changes      :
 *  Returns       : RTSP_ERR_OK if success
 *                  RTSP_NOT_OK if failure
 *
 ******************************************************************************/
static int16_t Rtsp_gmtime(uint32_t time_in_secs, struct tm *timep)
{
    uint32_t dayclock = 0, dayno = 0;
    int32_t year = RTSP_EPOCH_YEAR;
    int16_t status = RTSP_NOT_OK;
    uint8_t  year_index = 0;

    if(timep)
    {
        dayclock = time_in_secs % RTSP_SECS_DAY; /* No. of seconds elapsed in the current day since midnight */
        dayno = time_in_secs / RTSP_SECS_DAY;    /* Number of days since 1970 */

        timep->tm_sec = dayclock % 60;          /* No. of secs after the minute (0 , 59) */
        timep->tm_min = (dayclock % 3600) / 60; /* No. of minutes after the hour (0, 59) */
        timep->tm_hour = dayclock / 3600;       /* No. of hours since midnight (0, 23) */
        timep->tm_wday = (dayno + 4) % 7;       /* days since sunday , Jan 1st 1970 is thursday so +4 is done  */

        /* calculate no. of years since 1970 */
        while (dayno >= RTSP_YEARSIZE(year))
        {
            dayno -= RTSP_YEARSIZE(year);
            year++;
        }

        timep->tm_year = year - RTSP_YEAR_0; /* years since 1900 */
        timep->tm_yday = dayno; /* Days since beginning of the current year (0,365)*/

        timep->tm_mon = 0;

        year_index = RTSP_LEAPYEAR(year);

        /* cacluate current month  in the current year */
        while(dayno >= f_yeartable[year_index][timep->tm_mon])
        {
            dayno -= f_yeartable[year_index][timep->tm_mon];
            timep->tm_mon++;
        }

        timep->tm_mday = dayno + 1; /* day of the current month , dayno starts with 0 so +1 is done */
        timep->tm_isdst = 0;

        status = (int16_t)RTSP_ERR_OK;
    }
    return status;
}

