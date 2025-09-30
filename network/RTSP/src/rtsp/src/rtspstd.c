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
*  Description         : RTSP Standard definitions.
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
#include <ctype.h>

#include "rtsptype.h"
#include "rtspdef.h"
#include "rtspintf.h"

#include "rtspeng.h"
#include "rtspsess.h"
#include "rtspcomm.h"
#include "rtspstd.h"

uint32_t UTCToSeconds(char_t* timeUTC);
uint16_t CreateDefaultConnectionHeader(RTSP_SESSION * session,char_t * command_line) ;

extern char *Transport_method_string[];

/*******************************************************************************
 *
 *  Function Name : CreateDefaultAcceptHeader
 *  Description   : This function will include the Acceprt Header to  the message
 *
 *  Parameters    : RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

uint16_t CreateDefaultAcceptHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    strcat((char_t *)command_line,(const char_t*)"Accept: text/parameters");
    strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateDefaultContentTypeHeader
 *  Description   : This function will include the Acceprt Header to  the message
 *
 *  Parameters    : RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

uint16_t CreateDefaultContentTypeHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status = (uint16_t)RTSP_ERR_OK;
    session = session; /* to shut the compiler for warnings */
    strcat((char_t *)command_line,(const char_t*)"Content-Type: text/parameters");
    strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateDefaultCseqHeader
 *  Description   : This function will include the Cseq Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/
uint16_t CreateDefaultCseqHeader(RTSP_SESSION * session, char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t buffer[BUFFER_LENGTH] = {0};

    /* CQ1125898: In GET HD PVR, Cseq sent in the RTSP request was -ve integer and
           the Cseq got from the server response was +ve integer, this was leading into
           Request timer expired. Hence changed the format specifier to %u */
    sprintf(buffer, "CSeq: %u", session->rtsp_info.sequence);
    strcat((char_t *)command_line,(const char_t *) buffer);
    strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    return status;

}

 /*******************************************************************************
 *
 *  Function Name : CreateDefaultConnectionHeader
 *  Description   : This function will include the connection Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

uint16_t CreateDefaultConnectionHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    if (0) /* this is an optional header . condition for this to be included has to be studied */
        {
             strcat((char_t *)command_line,(const char_t*)"Connection : close");
             strcat((char_t *)command_line,(const char_t *) NEW_LINE);
        }
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateDefaultRangeHeader
 *  Description   : This function will include the Range Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

uint16_t CreateDefaultRangeHeader(RTSP_SESSION * session,char_t * command_line )
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t buffer[BUFFER_LENGTH] = {0};
    memset(buffer, 0, sizeof(buffer));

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
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateDefaultScaleHeader
 *  Description   : This function will include the scale Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/
uint16_t CreateDefaultScaleHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t buffer[BUFFER_LENGTH] = {0};

    memset(buffer, 0, sizeof(buffer));

    if(session->rtsp_info.scale_num == 0)
    {
        session->rtsp_info.scale_num = 1; /* CQ 875150 - Play command should not be sent with scale 0 */
    }

    if(session->rtsp_info.scale_denom==1)
        {
            sprintf(buffer, "Scale: %d",session->rtsp_info.scale_num);
        }
    else
        {
            sprintf(buffer, "Scale: %d.%d",(session->rtsp_info.scale_num/session->rtsp_info.scale_denom),(session->rtsp_info.scale_num%session->rtsp_info.scale_denom));
        }
    strcat((char_t *)command_line, (const char_t *)buffer);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateDefaultSessionHeader
 *  Description   : This function will include the session Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

uint16_t CreateDefaultSessionHeader(RTSP_SESSION * session, char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t buffer[BUFFER_LENGTH] = {0};
    memset(buffer, 0, sizeof(buffer));
    sprintf(buffer, "Session: %s", session->rtsp_info.session_id);
    strcat((char_t *)command_line,(const char_t *)buffer);
    strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateDefaultTransportHeader
 *  Description   : This function will include the Transport Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/

uint16_t CreateDefaultTransportHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t buffer[BUFFER_LENGTH] = {0};

    memset(buffer, 0, sizeof(buffer));
    strcat((char_t *)command_line, "Transport: ");
    sprintf(buffer,"%s",Transport_method_string[session->rtsp_info.configuration.stm]);
    strcat((char_t *)command_line,(const char_t *)buffer);
    strcat((char_t *)command_line, ";unicast;client_port=");
    memset(buffer, 0, sizeof(buffer));
    sprintf(buffer,"%d-%d",session->rtsp_info.configuration.client_details.client_port,(session->rtsp_info.configuration.client_details.client_port+1));
    strcat((char_t *)command_line,(const char_t *)buffer);
    memset(buffer, 0, sizeof(buffer));
    if(session->rtsp_info.configuration.client_details.client_ip[0]!=0)
        {
            sprintf(buffer,";client_ip=%s:%d",session->rtsp_info.configuration.client_details.client_ip,session->rtsp_info.configuration.client_details.client_port);
            strcat((char_t *)command_line,(const char_t *)buffer);
        }
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateDefaultUserAgentHeader
 *  Description   : This function will include the User Agent Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/
uint16_t CreateDefaultUserAgentHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    strcat((char_t*)command_line,(const char_t*)"User-Agent: ");
    strcat((char_t*)command_line,session->rtsp_info.user_agent);
    strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateDefaultStreamCtrlProtHeader
 *  Description   : This function will include the Stream Ctrl Protocol Header
 *                  to the message
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                 char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/
uint16_t CreateDefaultStreamCtrlProtoHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status = (uint16_t)RTSP_ERR_OK;
    strcat((char_t*)command_line,(const char_t*)"StreamControlProto: ");
    strcat((char_t*)command_line,session->rtsp_info.configuration.stream_ctrl_proto);
    strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateDefaultSpeedHeader
 *  Description   : This function will include the Speed Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/
uint16_t CreateDefaultSpeedHeader(RTSP_SESSION * session, char_t * command_line)
 {

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t buffer[BUFFER_LENGTH] = {0};
    memset(buffer, 0, sizeof(buffer));
    if(session->rtsp_info.speed_denom==1)
        {
            sprintf(buffer, "Speed: %d",session->rtsp_info.speed_num);
        }
    else
        {
            sprintf(buffer, "Scale: %d.%d",(session->rtsp_info.speed_num/session->rtsp_info.speed_denom),(session->rtsp_info.speed_num%session->rtsp_info.speed_denom));
        }
    strcat((char_t *)command_line, (const char_t *)buffer);
    strcat((char_t *)command_line, (const char_t *)NEW_LINE);
    return status;

}

 /*******************************************************************************
 *
 *  Function Name : CreateDefault RTP-Info Header
 *  Description   : This function will include the RTP-Info Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/
uint16_t CreateDefaultRTP_InfoHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t buffer[BUFFER_LENGTH] = {0};
    memset(buffer, 0, sizeof(buffer));
    strcat((char_t*)command_line,(const char_t*)"RTP-Info: ");
    if(session->rtsp_info.configuration.use_ssrc)
        {
            sprintf(buffer, "ssrc=%d",session->rtsp_info.ssrc);
            strcat((char_t *)command_line, (const char_t *)buffer);
        }
    strcat((char_t *)command_line,(const char_t *) NEW_LINE);
    return status;

}

/*******************************************************************************
 *
 *  Function Name : CreateDefaultAuthorizationHeader
 *  Description   : This function will include the Authorization Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/
uint16_t CreateDefaultAuthorizationHeader ( RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;

    if(session->rtsp_info.auth_status==AUTH_CHALLENGED)
        {
            char_t buffer[BUFFER_LENGTH] = {0};
            memset(buffer, 0, sizeof(buffer));
            strcat((char_t*)command_line,(const char_t*)"Authorization: ");
            strcat((char_t*)command_line,(const char_t*)"Digest username=\"");
            sprintf(buffer, "%s",session->rtsp_info.auth_data.username);
            strcat((char_t *)command_line, (const char_t *)buffer);
            strcat((char_t*)command_line,(const char_t*)"\",realm=\"default\",nonce=\"");
            memset(buffer, 0, sizeof(buffer));
            sprintf(buffer, "%s",session->rtsp_info.auth_data.nonce);
            strcat((char_t *)command_line, (const char_t *)buffer);
            strcat((char_t*)command_line,(const char_t*)"\",uri=\"");
            memset(buffer, 0, sizeof(buffer));
            snprintf(buffer, sizeof(buffer),"%s",session->rtsp_info.server_info[session->current_server].rtsp_url);/* ULive01298551 */
            strcat((char_t *)command_line, (const char_t *)buffer);
            strcat((char_t*)command_line,(const char_t*)"\",response=\"");
            memset(buffer, 0, sizeof(buffer));
            sprintf(buffer, "%s",session->rtsp_info.auth_data.response);
            strcat((char_t *)command_line, (const char_t *)buffer);
            strcat((char_t*)command_line,(const char_t*)"\",algorithm=\"NDS\",opaque=\"1\"");
            strcat((char_t *)command_line,(const char_t *) NEW_LINE);

        }
return status;

}
/*******************************************************************************
 *
 *  Function Name : CreateDefaultSTokenHeader
 *  Description   : This function will include the SToken Header to  the message
 *
 *  Parameters    :RTSP_SESSION * session : The pointer to session datatstructure
 *                         char_t * command_line : The message pointer.
 *  Changes       :
 *  Returns       : uint16_t status
 *
 ******************************************************************************/
uint16_t CreateDefaultSTokenHeader ( RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;

    if(session->rtsp_info.auth_status==AUTH_SUCCESS)
        {

            strcat((char_t*)command_line,(const char_t*)session->rtsp_info.auth_data.Stoken);
            strcat((char_t *)command_line,(const char_t *) NEW_LINE);
        }
    return status;

}
/* Standard Parsers */

/*******************************************************************************
 *
 *  Function Name : ProcessDefaultCseqHeader
 *  Description   : This function will Parse the Cseq Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t ProcessDefaultCseqHeader(RTSP_SESSION * session,char_t * command_line)
{

    char_t* string;
    uint16_t status=(uint16_t)RTSP_ERR_OK;

    string = (char_t *)strstr((const char_t *)command_line, (const char_t *)"CSeq: ");
    if(string ==NULL)
        {
            string = (char_t *)strstr((const char_t *)command_line, (const char_t *)"Cseq: ");
        }
    if(string)
        {
            string = string + ( sizeof("CSeq: ")-1 );
            if(*string != 0)
                {
                    session->rtsp_info.server_sequence= atoi(string);
                }
        }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessDefaultSessionHeader
 *  Description   : This function will Parse the Session Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t ProcessDefaultSessionHeader(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    if(session->rtsp_info.session_id[0] == 0)   /* Get the session only if it has not been set earler */
        {
            RtspSessionSetSessionId(session,command_line) ;
            RtspSetSessionTimeout(session,command_line);
        }
    return status;

}


/* ULive01471679 */
/*******************************************************************************
 *
 *  Function Name : ProcessGVSessionHeader
 *  Description   : This function will Parse the Session Header for GET vod.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t ProcessGVSessionHeader(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;

    if(session->rtsp_info.session_id[0] == 0)   /* Get the session only if it has not been set earler */
        {
            RtspSessionSetSessionId(session,command_line) ;
            RtspSetSessionTimeout(session,command_line);
            if(session->rtsp_info.state == SM_SETUP)
            {
                RtspRestartPingTimer(session);
            }
        }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : ProcessDefaultRangeHeader
 *  Description   : This function will Parse the Range Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t ProcessDefaultRangeHeader(RTSP_SESSION * session,char_t * command_line)
{
    char_t *tempstr1 = NULL;
    char_t *tempstr2 = NULL;

    if((tempstr1=(char_t*) strstr((const char_t*)command_line,(const char_t*)"Range: "))!=0)
    {
        tempstr2=tempstr1;

        /* CQ 966657 : sometimes when DESCRIBE was sent after PLAY command we get the
        response for both the commands in the same packet and also both responses have a
        npt string as a result of which the current play position was not updated properly
        if playback was started from last viewed position */

        if((tempstr1=(char_t*) strstr((const char_t*)tempstr1,(const char_t*)"npt"))!=0)
        {
            if((tempstr1=(char_t*) strstr((const char_t*)tempstr1,(const char_t*)"=")) != 0)
            {
                tempstr1++;    /*go to start of digits*/
                session->rtsp_info.current_play_position=NPTToMilliseconds(tempstr1);
            }
        }
        else if((tempstr1=(char_t*) strstr((const char_t*)command_line,(const char_t*)"clock"))!=0)
        {
            if((tempstr1=(char_t*) strstr((const char_t*)tempstr1,(const char_t*)"="))!= 0)
            {
                tempstr1++;
                session->rtsp_info.current_play_position=UTCToSeconds(tempstr1);
            }
        }
        else
        {
            tempstr1=(tempstr2+(sizeof("Range: ")-1));
            session->rtsp_info.current_play_position=NPTToMilliseconds(tempstr1);
        }
    }

    return ((uint16_t)RTSP_ERR_OK);
}

/*******************************************************************************
 *
 *  Function Name : ProcessDefaultScaleHeader
 *  Description   : This function will Parse the Scale Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t ProcessDefaultScaleHeader(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t *tempstr1;

    if((tempstr1=(char_t*) strstr((const char_t*)command_line,(const char_t*)"Scale"))!=0)
        {
            tempstr1=(char_t*) strstr((const char_t*)tempstr1,(const char_t*)": ");
            tempstr1+=2;    /*go to start of digits*/
            session->rtsp_info.scale_num=atoi(tempstr1);
        }
    return status;

}

/*******************************************************************************
 *
 *  Function Name : ProcessDefaultSpeedHeader
 *  Description   : This function will Parse the Speed Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t ProcessDefaultSpeedHeader(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t *tempstr1;

    if((tempstr1=(char_t*) strstr((const char_t*)command_line,(const char_t*)"Speed"))!=0)
        {
            tempstr1=(char_t*) strstr((const char_t*)tempstr1,(const char_t*)": ");
            tempstr1+=2;    /*go to start of digits*/
            session->rtsp_info.speed_num=atoi(tempstr1);
        }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessDefaultTransportHeader
 *  Description   : This function will Parse the Transport Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t ProcessDefaultTransportHeader(RTSP_SESSION * session,char_t * command_line)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t *tempstr1;

    if((tempstr1=(char_t*) strstr((const char_t*)command_line,(const char_t*)"Transport:"))!=0)
        {
            if((tempstr1=(char_t*) strstr((const char_t*)command_line,(const char_t*)"server_port="))!=0)
                {
                    tempstr1 = tempstr1 + ( sizeof("server_port=")-1 );
                    session->rtsp_info.nat_server_port = atoi(tempstr1);
                    session->rtsp_info.configuration.nat_traversal.is_nat_required = _TRUE;
                }
            else
            {
                    session->rtsp_info.configuration.nat_traversal.is_nat_required = _FALSE;
            }
        }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessDefaultXnoticeHeader
 *  Description   : This function will Parse the Xnotice Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t ProcessDefaultXnoticeHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t *temp;

    temp=strstr((const char_t *)command_line,(const char_t *)"x-notice: ");
    if(temp)
    {
        temp=(temp+(sizeof("x-notice: ")-1));
        session->rtsp_info.notice_code=atoi((const char_t *)temp);

        session->rtsp_info.announce_event = ANNOUNCE_NO_EVENT;
        switch (session->rtsp_info.notice_code)
        {
            case 0:
            session->rtsp_info.announce_event= ANNOUNCE_EDGE_OF_STREAM;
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

/*******************************************************************************
 *
 *  Function Name : ProcessSDP
 *  Description   : This function will Parse the SDP response .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t ProcessDefaultSDP(RTSP_SESSION * session,char_t* response)
{

    uint16_t status = (uint16_t)RTSP_ERR_OK;
    char_t * tempStr=response;
    uint32_t contentlength;
    char_t tempbuffer[COMMAND_LINE_LENGTH];

    if((tempStr = (char_t *)strstr((const char_t*)response,(const char_t*)"Content-Length"))!=0)
    {
        tempStr = (char_t *)strstr((const char_t*)tempStr,(const char_t*)":");
        tempStr++;
        contentlength=atoi(tempStr);

        if(contentlength>0)
        {
            tempStr = (char_t *)strstr((const char_t*)tempStr,(const char_t*)"\r\n\r\n");
            tempStr+=(sizeof("\r\n\r\n")-1);

            memset(tempbuffer,0,COMMAND_LINE_LENGTH);
            memcpy(tempbuffer,tempStr,contentlength);
            tempStr=tempbuffer;
            /* CQ1103950: if a=control: contains rtsp url, copy that to control_track_url */
            if( strstr((const char_t *)tempStr, (const char_t *)"a=control:rtsp://") != 0 )
            {
                session->rtsp_info.num_streams= 1;
                status = RtspSessionSetRTSPControlURL(session,(char_t*)tempStr);
            }
            else
            {
                /* No control url .. use rtsp server url which was passed by the application as control url */
                memcpy((void *)session->rtsp_info.control_track_url,(const void *)session->rtsp_info.server_info[session->current_server].rtsp_url,strlen(session->rtsp_info.server_info[session->current_server].rtsp_url));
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
            if((session->rtsp_info.presentationDuration == 0) &&
               (session->rtsp_info.configuration.vsc_params.vendor_type ==  WENZOUH_HUAWEI) &&
               (session->rtsp_info.asset_type == ASSET_TSTV))
            {
                /* For TSTV we are not bothered about presentationDuration, hence set it to RTSP_DONT_CARE */
                session->rtsp_info.presentationDuration= RTSP_DONT_CARE;
            }
        }
    }
    else
    { /* no SDP */
        memset((void *) session->rtsp_info.control_track_url,0,MAX_RTSP_URL_LENGTH);
        memcpy((void *)session->rtsp_info.control_track_url,(const void *)session->rtsp_info.server_info[session->current_server].rtsp_url,strlen(session->rtsp_info.server_info[session->current_server].rtsp_url));
        status= RTSP_ERR_INVALID_REQUEST;
    }
    return status;

}

/*******************************************************************************
 *
 *  Function Name : ProcessDefaultWWWAuthenticateHeader
 *  Description   : This function will Parse the WWW-Authenticate Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t ProcessDefaultWWWAuthenticateHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    if(session->rtsp_info.auth_status==AUTH_INIT)
        {
            char_t *temp;
            temp=strstr((const char_t *)command_line,(const char_t *)"nonce=\"");
            if(temp)
                {
                    temp=(temp+(sizeof("nonce=\"")-1));
                    memcpy(session->rtsp_info.auth_data.nonce,temp,(AUTH_NONCE_LENGTH-1));
                }
        }
     return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessDefaultSTokenHeader
 *  Description   : This function will Parse the SToken Header .
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        char_t *server_message : Pointer to message.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t ProcessDefaultSTokenHeader(RTSP_SESSION * session,char_t * command_line)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    if(session->rtsp_info.auth_status==AUTH_CHALLENGE_ACCEPTED)
        {
            char_t *temp1,*temp2;
            temp1=strstr((const char_t *)command_line,(const char_t *)"SToken: ");
            if(temp1)
                {
                    temp2=strstr((const char_t *)temp1,(const char_t *)NEW_LINE);
                    if(temp2==NULL)
                        {
                        temp2=strstr((const char_t *)temp1,(const char_t *)"\n");
                        if(temp2==NULL)
                            {
                            temp2=strstr((const char_t *)temp1,(const char_t *)"\r");
                            }
                        }
                    if(temp2)
                        {
                            memcpy(session->rtsp_info.auth_data.Stoken,temp1,(uint32_t)(temp2-temp1));
                        }

                }
        }
     return status;
}

/*Helper functions*/

/*******************************************************************************
 *
 *  Function Name : RtspCalculateDuration
 *  Description   : This function will get the duration of asset .
 *
 *  Parameters    : char_t * timeString : Pointer to message.
 *
 *  Changes       :
 *  Returns       : uint32_t   duration in milliseconds
 *
 ******************************************************************************/
uint32_t RtspCalculateDuration(char_t * timeString)
{

    uint32_t startTm=0,stopTm=0;
    char_t* tempStr=timeString;


    if((tempStr=(char_t*) strstr((const char_t*)tempStr,(const char_t*)"npt"))!=0)
        {
            tempStr=(char_t*) strstr((const char_t*)tempStr,(const char_t*)"=");
            tempStr++;    /*go to start of digits*/
            startTm=NPTToMilliseconds(tempStr);
            tempStr=(char_t *)strstr((const char_t*)tempStr,(const char_t*)"-");
            tempStr++; /*go to start of digits*/
            stopTm=NPTToMilliseconds(tempStr);
        }
    else
        {
            if((tempStr=(char_t*) strstr((const char_t*)tempStr,(const char_t*)"clock"))!=0)
                {
                    tempStr=(char_t*) strstr((const char_t*)tempStr,(const char_t*)"=");
                    tempStr++;    /*go to start of digits*/
                    startTm=UTCToSeconds(tempStr);
                    tempStr=(char_t *)strstr((const char_t*)tempStr,(const char_t*)"-");
                    tempStr++; /*go to start of digits*/
                    stopTm=UTCToSeconds(tempStr);
                }
        }

    return(stopTm-startTm);

}



/*******************************************************************************
 *
 *  Function Name : UTCToSeconds
 *  Description   : This function will convert UTC to seconds . Jan 1 1970 is the reference.
 *
 *  Parameters    : char_t * timeUTC : Pointer to message.
 *
 *  Changes       :
 *  Returns       : uint32_t   duration in seconds
 *
 ******************************************************************************/
uint32_t UTCToSeconds(char_t* timeUTC)
{

    char_t* tempStr = &timeUTC[0];
    char_t tempStr2[5] = {0};
    uint32_t year=0,totalyears=0,leapyears=0;
    uint32_t month=0;
    uint32_t days=0,totaldays=0;
    uint32_t hr=0;
    uint32_t minutes=0;
    uint32_t sec=0;
    uint32_t i=0;
    uint32_t ret_sec=0;

    /*parse year*/
    for(i=0;i<4;i++)
        {
            tempStr2[i]=tempStr[0];
            tempStr++;
        }
    tempStr2[4]='\0';
    year=(uint32_t)atoi(tempStr2);

    /*parse month*/
    for(i=0;i<2;i++)
        {
            tempStr2[i]=tempStr[0];
            tempStr++;
        }
    tempStr2[2]='\0';
    month=(uint32_t)atoi(tempStr2);

    /*parse days*/
    for(i=0;i<2;i++)
        {
            tempStr2[i]=tempStr[0];
            tempStr++;
        }
    tempStr2[2]='\0';
    days=(uint32_t)atoi(tempStr2);

    /*parse hours*/
    tempStr++;           /*skip 'T'*/
    for(i=0;i<2;i++)
        {
            tempStr2[i]=tempStr[0];
            tempStr++;
        }
    tempStr2[2]='\0';
    hr=(uint32_t)atoi(tempStr2);

    /*parse min*/
    for(i=0;i<2;i++)
        {
            tempStr2[i]=tempStr[0];
            tempStr++;
        }
    tempStr2[2]='\0';
    minutes=(uint32_t)atoi(tempStr2);

    /*parse sec*/
    for(i=0;i<2;i++)
        {
            tempStr2[i]=tempStr[0];
            tempStr++;
        }
    tempStr2[2]='\0';
    sec=(uint32_t)atoi(tempStr2);

    totalyears=year-1970;
    /*calculate number of days in these years--also consider leap years !!*/
    for(i=1970;i<year;i++)
        {
            if((i%400==0) || ((i%4==0)&&(i%100!=0)))
                {
                    leapyears++;
                    totalyears--;
                }
        }

    totaldays=(totalyears*365)+(leapyears*366);
    /*calculation for last year*/
    for(i=1;i<month;i++)
    {
     switch(i)
     {
           case 1:
           case 3:
           case 5:
           case 7:
           case 8:
           case 10:
           case 12: totaldays+=31;
           break;

           case 2:
           if((year%400==0) || ((year%4==0)&&(year%100!=0)))
           {
              totaldays += 29;
           }
           else
           {
              totaldays += 28;
           }
           break;

           case 4:
           case 6:
           case 9:
           case 11: totaldays+=30;
           break;
     }
    }
   totaldays += days-1; /* don't include the last day, last day is not completed until it reaches 24 hrs */



    ret_sec=(totaldays*24*60*60)  /*convert days to seconds*/
    + (hr*60*60)           /*convert hrs to seconds*/
    + (minutes*60)         /*convert min to seconds*/
    + (sec);

    return ret_sec;

}

/*******************************************************************************
 *
 *  Function Name : NPTToMilliseconds
 *  Description   : This function will convert NPT to miiliseconds .
 *
 *  Parameters    : char_t * timeNPT : Pointer to message.
 *
 *  Changes       :
 *  Returns       : uint32_t   duration in milliseconds
 *
 ******************************************************************************/
uint32_t NPTToMilliseconds(char_t* timeNPT)
{

    uint32_t time_local=0;
    uint32_t temptime=0,digIndex=0;
    char_t str[4];
    char_t* tempStr=timeNPT;
    char_t * temp1,*temp2;

    temp1= strstr((const char_t*)tempStr,(const char_t*)"-");
    temp2 = strstr((const char_t*)tempStr,(const char_t*)":");

    if( *tempStr == '\r' && *(tempStr+1) == '\n' )
    {
        /* we have not got an npt */
        time_local = 0;
    }

    else
    {
        if((temp2<temp1)  && (temp2!=NULL)) /* in the format HH:MM:SS.sss */
        {
            time_local=(atoi(tempStr))  /*convert to int*/
            *60                 /*conversion to min*/
            *60             /*conversion to sec*/
            *1000;              /*conversion to milli sec*/

            tempStr=tempStr+3; /*adjust pointer after ':' to read minutes */
            time_local = time_local
            + (atoi(tempStr) /*convert to int*/
            *60         /*conversion to sec*/
            *1000       /*conversion to milli sec*/
            );

            tempStr=tempStr+3; /*adjust pointer after ':' to read minutes */
            time_local = time_local
            + (atoi(tempStr) /*convert to int*/
            *1000       /*conversion to milli sec*/
            );

            if((tempStr=(char_t*)strstr((const char_t*)tempStr,(const char_t*)"."))!=0)
            {
            tempStr++;
            time_local = time_local + (atoi(tempStr)*1000);
            }
        }
        else
        {
            time_local=atoi(tempStr)*1000;
            if((tempStr = (char_t*)strstr((const char_t*)tempStr,(const char_t*)"."))!=0)
                {
                    tempStr++;
                    /* we will consider only 3digitis after . */
                     for(digIndex = 0; digIndex < 3; digIndex++)
                     {
                         if(!isdigit(tempStr[digIndex])) break;
                         else str[digIndex] = tempStr[digIndex];
                     }
                     str[digIndex] = '\0';
                     temptime = (atoi(str));
                     time_local+= temptime;
                }
        }
    }
    return time_local;

}


