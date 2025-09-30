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
*  File Name           :  rtspeng.c
*  Author              :  Mohammed Nazeel
*  Originated          :  The rtsp internal api's.
*
*  Description         : The RTSP TASK and Queues.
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

#include "rtsptype.h"
#include "rtspdef.h"
#include "rtspintf.h"

#include "rtspeng.h"
#include "rtspsess.h"
#include "rtspcomm.h"
#include "rtspsock.h"
#include "rtsptime.h"
#include "rtspnat.h"



static uint16_t RtspStateMachine( RTSP_SESSION * session,uint32_t event);
static uint16_t RtspStateMachineTransition( RTSP_SESSION * session, STATE_MACHINE current , STATE_MACHINE next,uint32_t event);
static uint16_t RtspExtractServerIpAndPortNumber(RTSP_SESSION *session,char_t * url, uint32_t * address, uint16_t * port_value);
static uint32_t RtspConvertAnnounceEventToStateMachineEvent(RTSP_SESSION * session);
static uint16_t RtspCommand(RTSP_SESSION * session, RTSP_COMMAND command);
static uint16_t RtspSetNextUrl(RTSP_SESSION * session);
static uint16_t RtspHandleResponseError(RTSP_SESSION *session,uint16_t status);
static void RtspTakeBackup(RTSP_SESSION * session);
static void RtspRestoreBackup(RTSP_SESSION * session);
static void RtspDiscardBackup(RTSP_SESSION * session);
static void RtspGetMinimalLoadServer(RTSP_SESSION *session);
static void RtspSetVendorSpecificConfigParams(RTSP_SESSION * session,VENDOR_SPECIFIC_CFG *cfg_params);
static void RtspCheckDirectPlay(RTSP_SESSION * session,DIRECT_PLAY dplay);
static void RtspAddRequestToPlayQueue(RTSP_SESSION *session);
static void RtspRemoveRequestFromPlayQueue(RTSP_SESSION *session,uint8_t entry);
static uint8_t RtspGetEntryFromPlayQueueBySeq(RTSP_SESSION *session,uint32_t sequence);
static uint8_t RtspGetEntryFromPlayQueueByTimerId(RTSP_SESSION *session,uint32_t timer);
static bool IsAnyPlayRequestInProgress(RTSP_SESSION *session);
static bool IsRequestTimerValid(RTSP_SESSION *session,uint32_t timer_id);
static void RtspCheckPositionUpdateMechanism(RTSP_SESSION * session,POSITION_UPDATE_PARAMS pos_upd_params);
static void  RtspNATTraversalFinish(RTSP_SESSION * session);
static uint32_t RtspConvertAnnounceEventToRtspEvent(RTSP_SESSION * session);
static bool IsRtspTimerExpiryNotify(RTSP_COMMAND command,RTSP_SESSION * session);


BACKUP_RTSP_INFO backup[MAX_NO_OF_SESSIONS];

/*******************************************************************************
 *
 *  Function Name : RtspInitialise
 *  Description   : This function needs to be called only one time when the RTSP
 *                        client is initialised. This function will generate the session handles and
 *                        reset the session datastructures.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/

void RtspInitialise()
{

    uint32_t  i;
    RTSP_DEBUG_TRACE(("\nentering rtsp initialise \n"));
    RtspSetSessionhandles();

    for(i=0;i<MAX_NO_OF_SESSIONS;i++)
    {
        RtspSessionResetDatastructure((RTSP_SESSION *)RtspGetSessionFromSessionHandle(i+1), _TRUE);
        backup[i].is_used=_FALSE;
        backup[i].scale_num = 1;
        backup[i].scale_denom = 1;
        backup[i].speed_num = 1;
        backup[i].speed_denom = 1;
    }
    RTSP_DEBUG_TRACE(("\nexiting rtsp initialise \n"));

}

/*******************************************************************************
 *
 *  Function Name : RtspSessionCreate
 *  Description   : This function allocates a free session handle to the application.
 *                        It also initiates the RTSP client state machine.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : uint32_t    session handle
 *
 ******************************************************************************/

uint32_t RtspSessionCreate(void)
{

    uint32_t i;
    RTSP_SESSION * session;
    RTSP_DEBUG_TRACE(("\nentering rtsp session create \n"));
    for(i=0;i<MAX_NO_OF_SESSIONS;i++)
    {
        session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(i+1);
        if(!session->in_progress)
        {
            break;
        }
    }
    if(i==MAX_NO_OF_SESSIONS)
    {
        RTSP_DEBUG_ERROR(("\nRtspSessionCreate No Free Sessions !!\n"));
        return RTSP_INVALID_SESSION_HANDLE;
    }
    else
    {
        RtspSessionResetDatastructure(session,_TRUE);
        session->in_progress=_TRUE;
        RtspStateMachine(session,EV_STATE_MACHINE_CREATE);
        RTSP_DEBUG_TRACE(("\nSession handle created %d\n",(session->session_handle+1)));
        return (session->session_handle+1);
    }
    RTSP_DEBUG_TRACE(("\nexiting rtsp session create \n"));

}

/*******************************************************************************
 *
 *  Function Name : RtspSetContentUrl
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

uint16_t RtspSetContentUrl(uint32_t session_handle, Content_URL *cont_url_list,uint8_t cont_url_list_len )
{

    RTSP_SESSION *session;
    uint8_t i=0;
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_DEBUG_TRACE(("\nentering  rtsp set content url  : session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
    {
        if(cont_url_list==NULL) /* Delete all */
        {
            for(i=0;i<MAX_NUMBER_OF_SERVERS;i++)
            {
                memset((void *)session->rtsp_info.server_info[i].rtsp_url,0,sizeof(session->rtsp_info.server_info[i].rtsp_url));
            }
        }
        else
        {
            for(i=0;i<cont_url_list_len;i++)
            {
                if(cont_url_list->rtsp_url==NULL)
                {
                    memset((void *)session->rtsp_info.server_info[i].rtsp_url,0,sizeof(session->rtsp_info.server_info[i].rtsp_url));
                }
                else
                {
                    if(session->rtsp_info.configuration.ssl==SERVER_PRIORITY)
                    {
                        if ( strlen( cont_url_list->rtsp_url ) <= MAX_RTSP_URL_LENGTH )
                        {
                            memcpy((void *)session->rtsp_info.server_info[cont_url_list->priority].rtsp_url, (const void *) cont_url_list->rtsp_url,strlen( (const char *)  cont_url_list->rtsp_url));
                        }
                        else
                        {
                            status = RTSP_ERR_URL_INVALID;
                        }
                    }
                    else
                    {
                        if ( strlen( cont_url_list->rtsp_url ) <= MAX_RTSP_URL_LENGTH )
                        {
                            memcpy((void *)session->rtsp_info.server_info[i].rtsp_url, (const void *) cont_url_list->rtsp_url,strlen( (const char *)  cont_url_list->rtsp_url));
                        }
                        else
                        {
                            status = RTSP_ERR_URL_INVALID;
                        }
                    }
                }
                cont_url_list++;
            }
        }
    }
    else
    {
        status=RTSP_ERR_INVALID_SESSION;
        RTSP_DEBUG_ERROR(("\nRtspSetContentUrl RTSP_ERR_INVALID_SESSION\n"));
    }
    RTSP_DEBUG_TRACE(("\nexiting rtsp set content url  status= %d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspUpdateASXFileBuffer
 *  Description   : This function updates the ASX Buffer to a RTSP Session
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        RTSP_CONFG_PARAMS * configuration : the configuration params.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t RtspUpdateASXFileBuffer(uint32_t session_handle,uint8_t * asx_buffer,uint16_t asx_buffer_size)
{

    uint16_t status=RTSP_ERR_OK;
    RTSP_SESSION *temp_session;
    RTSP_DEBUG_TRACE(("\nentering  Rtsp Update ASX File Buffer : session handle = %d\n",session_handle));
    temp_session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(temp_session!=NULL)
    {
        temp_session->rtsp_info.configuration.asx_file=asx_buffer;
        temp_session->rtsp_info.configuration.asx_file_size=asx_buffer_size;
    }
    else
    {
        status=RTSP_ERR_INVALID_SESSION;
        RTSP_DEBUG_ERROR(("\nRtspUpdateASXFileBuffer RTSP_ERR_INVALID_SESSION\n"));
    }
    RTSP_DEBUG_TRACE(("\nexiting  Rtsp Update ASX File Buffer : status = %d\n",status));
    return status;
}
/*******************************************************************************
 *
 *  Function Name : RtspUpdateAsxContentUrls
 *  Description   : This function updates the ASX Buffer to a RTSP Session
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RtspUpdateAsxContentUrls(uint32_t  session_handle,uint8_t * url,uint8_t priority)
{
    uint16_t status=RTSP_ERR_OK;
    RTSP_SESSION *temp_session;
    RTSP_DEBUG_TRACE(("\nentering  Rtsp Update Asx Content Urls : session handle = %d\n",session_handle));
    temp_session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if( temp_session != NULL )
    {
        if ( strlen( url ) <= MAX_RTSP_URL_LENGTH )
        {
            memcpy(temp_session->rtsp_info.server_info[priority].rtsp_url, url,MAX_RTSP_URL_LENGTH);
        }
        else
        {
            status = RTSP_ERR_URL_INVALID;
        }
    }
    else
    {
        status=RTSP_ERR_INVALID_SESSION;
        RTSP_DEBUG_ERROR(("\nRtspUpdateAsxContentUrls RTSP_ERR_INVALID_SESSION\n"));
    }
    RTSP_DEBUG_TRACE(("\nexiting  Rtsp Update Asx Content Urls : status = %d\n",status));
    return status;


}
/*******************************************************************************
 *
 *  Function Name : RtspCopyConfigurationParameters to a
 *  Description   : This function copies the config parameters to a RTSP Session
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        RTSP_CONFG_PARAMS * configuration : the configuration params.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t  RtspCopyConfigurationParameters(uint32_t session_handle,RTSP_CONFG_PARAMS * configuration)
{
    uint16_t status=RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering  rtsp copy configuration parameters : session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
    {
        session->rtsp_info.configuration.client_details.client_port=configuration->client_details.client_port;
        session->rtsp_info.configuration.alt_srvr_switching=configuration->alt_srvr_switching;
        session->rtsp_info.configuration.life_time=configuration->life_time;
        session->rtsp_info.configuration.notify_mech=configuration->notify_mech;
        session->rtsp_info.configuration.response_timeout=configuration->response_timeout;
        session->rtsp_info.configuration.retries=configuration->retries;
        session->rtsp_info.configuration.ssl=configuration->ssl;
        session->rtsp_info.configuration.url_count=configuration->url_count;
        session->rtsp_info.configuration.stm=configuration->stm;
        session->rtsp_info.configuration.sock_type=configuration->sock_type;
        session->rtsp_info.configuration.use_ssrc=configuration->use_ssrc;
        memcpy(session->rtsp_info.user_agent,configuration->user_agent,MAX_RTSP_USER_AGENT_LENGTH);
        strcpy(session->rtsp_info.configuration.stream_ctrl_proto,configuration->stream_ctrl_proto);
        session->rtsp_info.asset_type = configuration->asset_type;
        memcpy(session->rtsp_info.configuration.client_details.client_ip,configuration->client_details.client_ip,MAX_IP_ADDRESS_LENGTH);
        RtspSetVendorSpecificConfigParams(session,&configuration->vsc_params);
        RtspCheckDirectPlay(session,configuration->dplay);
        RtspCheckPositionUpdateMechanism(session,configuration->pos_up_params);
        session->rtsp_info.ssrc = configuration->ssrc;
        memcpy(&session->rtsp_info.configuration.sgw_params,&configuration->sgw_params,sizeof(SGW_PARAMS));
        memcpy(&session->rtsp_info.configuration.nat_traversal,&configuration->nat_traversal,sizeof(NAT_TRAVERSAL));
    }
    else
    {
        status=(uint16_t)RTSP_ERR_INVALID_SESSION;
        RTSP_DEBUG_ERROR(("\nRtspCopyConfigurationParameters RTSP_ERR_INVALID_SESSION\n"));
    }

    RTSP_DEBUG_TRACE(("\nexiting  rtsp copy configuration parameters \n"));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : RtspClientAutherisationInit
 *  Description   : This function initialises the client authorisation schema
 *  Parameters    :uint32_t  session_handle: reference to the session
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t RtspClientAutherisationInit(uint32_t session_handle)
{

    uint16_t status=RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering  RtspClientAutherisationInit : session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
    {
        memcpy(session->rtsp_info.control_track_url,
               session->rtsp_info.server_info[session->current_server].rtsp_url,
               MAX_RTSP_URL_LENGTH);

        status= RtspExtractServerIpAndPortNumber(session,session->rtsp_info.configuration.sgw_params.sgw_url,
                &session->rtsp_info.server_info[session->current_server].ip_address,
                &session->rtsp_info.server_info[session->current_server].server_port);

        if(status==RTSP_ERR_OK)
        {
            status=RtspStateMachine(session, EV_STATE_MACHINE_INIT_SERVER_COMMN);

            if(status==RTSP_ERR_OK)
            {
                status=RtspStateMachine(session, EV_STATE_MACHINE_SETUP);
            }
            else
            {
                if(status == RTSP_ERR_CONNECTION_FAILED)
                {
                    status = RTSP_ERR_SGW_PROXY_CONNECTION_FAILED;
                }
                else
                {
                    status = RTSP_ERR_PROXY_UNKNOWN;
                }
                RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1),EV_RTSP_CLIENT_AUTHORISATION,status ));
                session->rtsp_info.rtsp_resp_CB((session->session_handle+1),EV_RTSP_CLIENT_AUTHORISATION,status,NULL);
            }
        }
        else if(RTSP_ERR_SERVER_NAME_RES_FAILED == status)
        {
            status = RTSP_ERR_PROXY_NAME_RES_FAILED;
            session->rtsp_info.rtsp_resp_CB((session->session_handle+1),
                                            EV_RTSP_CLIENT_AUTHORISATION,
                                            status,NULL);
        }
        else
        {
            RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1),EV_RTSP_CLIENT_AUTHORISATION,status ));
            session->rtsp_info.rtsp_resp_CB((session->session_handle+1),EV_RTSP_CLIENT_AUTHORISATION,status,NULL);
        }
    }
    else
    {
        status=RTSP_ERR_INVALID_SESSION;
        RTSP_DEBUG_ERROR(("\nRtspClientAutherisationInit RTSP_ERR_INVALID_SESSION\n"));
    }

    RTSP_DEBUG_TRACE(("\nexiting  RtspClientAutherisationInit\n"));

    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspClientAutherisationFinished
 *  Description   : This function finishes the client authorisation schema
 *  Parameters    :RTSP_SESSION *session: reference to the session
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t RtspClientAutherisationFinished(RTSP_SESSION *session)
{

    uint16_t status=RTSP_ERR_OK;

    RTSP_DEBUG_TRACE(("\nentering  RtspClientAutherisationFinished : session handle = %d\n",(session->session_handle+1)));

    if(session!=NULL)
    {
        if(session->rtsp_info.auth_status==AUTH_SUCCESS)
        {
            status=RtspExtractServerIpAndPortNumber(session,session->rtsp_info.server_info[session->current_server].rtsp_url,(uint32_t *) &session->rtsp_info.server_info[session->current_server].ip_address,(uint16_t *) &session->rtsp_info.server_info[session->current_server].server_port);
        }
        else
        {
            status=RTSP_ERR_AUTHORIZATION_FAILED;
            RTSP_DEBUG_ERROR(("\nRtspClientAutherisationFinished RTSP_ERR_AUTHORIZATION_FAILED\n"));
        }

        RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1),EV_RTSP_CLIENT_AUTHORISATION,status ));
        session->rtsp_info.rtsp_resp_CB((session->session_handle+1),EV_RTSP_CLIENT_AUTHORISATION,status,NULL);

    }
    else
    {
        status=RTSP_ERR_INVALID_SESSION;
        RTSP_DEBUG_ERROR(("\nRtspClientAutherisationFinished RTSP_ERR_INVALID_SESSION\n"));
    }

    RTSP_DEBUG_TRACE(("\nexiting  RtspClientAutherisationFinished status=%d\n",status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : RtspNATTraversalInit
 *  Description   : This function initialises the NAT Traversal schema
 *  Parameters    :uint32_t  session_handle: reference to the session
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t RtspNATTraversalInit(uint32_t session_handle)
{
    uint16_t status=RTSP_ERR_OK;
    RTSP_SESSION *session;

    RTSP_DEBUG_TRACE(("\nentering  RtspNATTraversalInit : session handle = %d\n",session_handle));

    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
    {
        status=RtspStateMachine(session, EV_STATE_MACHINE_NAT_TRAVERSAL);
        if(status == RTSP_ERR_OK)
        {
            session->rtsp_info.nat_timer = RtspTimerCreate(session->rtsp_info.configuration.nat_traversal.firewall_packet_frequency_min);
            session->rtsp_info.nat_packets_send ++;
        }
        else
        {
           if(session->rtsp_info.nat_socket != INVALID_SOCKET)
            {
                RtspSocketClose(session->rtsp_info.nat_socket);
            }

            RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_NAT_TRAVERSAL,RTSP_ERR_NAT_TRAVERSAL_FAILED));
            session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_NAT_TRAVERSAL,RTSP_ERR_NAT_TRAVERSAL_FAILED,NULL);

        }
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspNATTraversalFinish
 *  Description   : This function closes the NAT Traversal schema
 *  Parameters    :uint32_t  session_handle: reference to the session
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void  RtspNATTraversalFinish(RTSP_SESSION * session)
{

    if(session!=NULL)
    {
        RTSP_DEBUG_TRACE(("\nentering  RtspNATTraversalFinish : session handle = %d\n",(session->session_handle+1)));

        /* Clean up */
        if(session->rtsp_info.nat_socket != INVALID_SOCKET)
        {
            RtspSocketClose(session->rtsp_info.nat_socket);
        }
        if(session->rtsp_info.nat_timer != INVALID_TIMER)
        {
            RtspTimerDelete(session->rtsp_info.nat_timer);
        }
    }

}

/*******************************************************************************
 *
 *  Function Name : RtspIsClientAuthorisationRequired
 *  Description   : This function checks whether authorisation is reqd for current session
 *  Parameters    :uint32_t session_handle: reference to the session
 *  Changes       :
 *  Returns       : bool    TRUE / FALSE
 *
 ******************************************************************************/
bool RtspIsClientAuthorisationRequired(uint32_t session_handle)
{
    bool status=_FALSE;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering  RtspIsClientAuthorisationRequired : session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
    {
        if((session->rtsp_info.configuration.sgw_params.is_auth_reqd) &&
            (session->rtsp_info.auth_status != AUTH_SUCCESS))
        {
            status=_TRUE;
            RTSP_DEBUG_TRACE(("\nAuthorization Required\n"));
        }
    }
    RTSP_DEBUG_TRACE(("\nexiting  RtspIsClientAuthorisationRequired status=%d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspIsNATTraversalRequired
 *  Description   : This function checks whether NAT Traversal is reqd for current session
 *  Parameters    :uint32_t session_handle: reference to the session
 *  Changes       :
 *  Returns       : bool    TRUE / FALSE
 *
 ******************************************************************************/
bool RtspIsNATTraversalRequired(uint32_t session_handle)

{
    bool status=_FALSE;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering  RtspIsNATTraversalRequired : session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
    {
        if(session->rtsp_info.configuration.nat_traversal.is_nat_required)
        {
            status=_TRUE;
            RTSP_DEBUG_TRACE(("\nANAT Traversal Needed\n"));
        }
    }
    RTSP_DEBUG_TRACE(("\nexiting  RtspIsNATTraversalRequired status=%d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspConfigureSession
 *  Description   : This function configures the particular RTSP Session with various
 *                        configuration parameters.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        RTSP_CONFG_PARAMS * configuration : the configuration params.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RtspConfigureSession(uint32_t session_handle)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering  rtsp configure session : session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
    {
        status=RtspStateMachine(session, EV_STATE_MACHINE_CONFIGURE);
        if(status!=RTSP_ERR_OK&&(session->rtsp_info.rtsp_resp_CB ))
        {
            RTSP_DEBUG_ERROR(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1),EV_RTSP_CONFIGURE_SESSION,status ));
            session->rtsp_info.rtsp_resp_CB((session->session_handle+1),EV_RTSP_CONFIGURE_SESSION,status,NULL);
        }
    }
    else
    {
        status=(uint16_t)RTSP_ERR_INVALID_SESSION;
        RTSP_DEBUG_ERROR(("\nRtspConfigureSession RTSP_ERR_INVALID_SESSION\n"));
    }
    RTSP_DEBUG_TRACE(("\nexiting rtsp configure session status= %d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspSetVendorSpecificConfigParams
 *  Description   : This function configures the particular RTSP Session with various
 *                        endor specific configuration parameters.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        VENDOR_SPECIFIC_CFG  *vscfg_params : the configuration params.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static void RtspSetVendorSpecificConfigParams(RTSP_SESSION * session,VENDOR_SPECIFIC_CFG *vscfg_params)
{

    RTSP_TM td = {0};
    if(session!=NULL)
    {
        switch(vscfg_params->vendor_type)
        {

            case GET_TANDBERG_CISCO:
            session->rtsp_info.configuration.vsc_params.vendor_type=GET_TANDBERG_CISCO;
            memcpy(session->rtsp_info.configuration.vsc_params.cfg_params.gv_params.service_name,vscfg_params->cfg_params.gv_params.service_name,SERVICE_NAME_LENGTH);
            memcpy(session->rtsp_info.configuration.vsc_params.cfg_params.gv_params.mac_addr,vscfg_params->cfg_params.gv_params.mac_addr,MAX_RTSP_MAC_ADDR_LENGTH);
            memcpy(session->rtsp_info.configuration.vsc_params.cfg_params.gv_params.offering_type,vscfg_params->cfg_params.gv_params.offering_type,OFFERING_TYPE_LENGTH);
            session->rtsp_info.configuration.vsc_params.cfg_params.gv_params.node_id=vscfg_params->cfg_params.gv_params.node_id;
            RtspRegisterMethodList(session,vscfg_params->vendor_type);
            /* GET VOD has a requirement that Cseq should not be repeated between session timeouts
            So use the current time as a seed for Cseq */
            RtspGetCurrentTimeDate(& td);
            /*CQ ULive01496668*/

            session->rtsp_info.sequence = (td.tm_hour * 60 * 60)+ (td.tm_min * 60)+(td.tm_sec);
            break;
            case DBS_BIT_BAND:
            session->rtsp_info.configuration.vsc_params.vendor_type=DBS_BIT_BAND;
            RtspRegisterMethodList(session,vscfg_params->vendor_type);
            break;
            case ASTER_TRAXIS_CISCO:
            session->rtsp_info.configuration.vsc_params.vendor_type=ASTER_TRAXIS_CISCO;
            memcpy(session->rtsp_info.configuration.vsc_params.cfg_params.av_params.stb_id,vscfg_params->cfg_params.av_params.stb_id,MAX_RTSP_STB_ID_LENGTH);
            memcpy(session->rtsp_info.configuration.vsc_params.cfg_params.av_params.asset_id,vscfg_params->cfg_params.av_params.asset_id,ASSETID_LENGTH);
            session->rtsp_info.configuration.vsc_params.cfg_params.av_params.vod_serving_area_id=vscfg_params->cfg_params.av_params.vod_serving_area_id;
            RtspRegisterMethodList(session,vscfg_params->vendor_type);
            break;
            case KBW_HARMONIC_EVENTIS:
            session->rtsp_info.configuration.vsc_params.vendor_type = KBW_HARMONIC_EVENTIS;
            /* CQ899404 */
            session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.stb_serial_no = vscfg_params->cfg_params.ngodv_params.stb_serial_no;
            session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.seq_no = vscfg_params->cfg_params.ngodv_params.seq_no;

            session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.client_id = vscfg_params->cfg_params.ngodv_params.client_id; /* smart card id */

            session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.vod_serving_area_id = vscfg_params->cfg_params.ngodv_params.vod_serving_area_id;
            strcpy(session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.purchase_token,vscfg_params->cfg_params.ngodv_params.purchase_token);
            strncpy(session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.require_str_s1,vscfg_params->cfg_params.ngodv_params.require_str_s1, MAX_RTSP_REQUIRE_STR_LENGTH);
            strncpy(session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.require_str_c1,vscfg_params->cfg_params.ngodv_params.require_str_c1, MAX_RTSP_REQUIRE_STR_LENGTH);
            RtspRegisterMethodList(session,vscfg_params->vendor_type);

            /* Cseq should not be repeated between session timeouts
            So use the current time as a seed for Cseq */
            RtspGetCurrentTimeDate(& td);
            /*CQ ULive01496668*/

            session->rtsp_info.sequence = (td.tm_hour * 60 * 60)+ (td.tm_min * 60)+(td.tm_sec);
        /* below : 15 mins for ping in kbw ,as for kbw timeut does not come in setup response, check ProcessDefaultSessionHeader */
            session->rtsp_info.session_timeout = vscfg_params->cfg_params.ngodv_params.session_timeout;/* in seconds */

            session->rtsp_info.presentationDuration = vscfg_params->cfg_params.ngodv_params.presentationDuration;/* in seconds */
            break;
            case WENZOUH_HUAWEI:
            session->rtsp_info.configuration.vsc_params.vendor_type=WENZOUH_HUAWEI;
            /*ULive01105460*/
            /*Copy VOD QAM/STB IP Address & VOD QAM port range or STB client port*/
            strcpy(session->rtsp_info.configuration.client_details.client_ip, vscfg_params->cfg_params.huawei_params.ip_addr);
            strcpy(session->rtsp_info.configuration.client_details.client_ip_port_range, vscfg_params->cfg_params.huawei_params.ip_port_range);

            RtspRegisterMethodList(session,vscfg_params->vendor_type);
            RtspGetCurrentTimeDate(& td);
            /* sequence number starts with 1 for Wenzhou */
            session->rtsp_info.sequence = 0;
            session->rtsp_info.session_timeout = vscfg_params->cfg_params.huawei_params.session_timeout;
            break;

            /* CQ899404, added SCTV_SEACHANGE client  */
            case SCTV_SEACHANGE:
            session->rtsp_info.configuration.vsc_params.vendor_type = SCTV_SEACHANGE;

            session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.stb_serial_no = vscfg_params->cfg_params.ngodv_params.stb_serial_no;
            strncpy(session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.mac_addr, vscfg_params->cfg_params.ngodv_params.mac_addr, MAX_RTSP_MAC_ADDR_LENGTH);
            strncpy(session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.gateway_mac_address, vscfg_params->cfg_params.ngodv_params.gateway_mac_address, MAX_RTSP_MAC_ADDR_LENGTH);
            session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.vod_serving_area_id = vscfg_params->cfg_params.ngodv_params.vod_serving_area_id;
            strncpy(session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.require_str_s1,vscfg_params->cfg_params.ngodv_params.require_str_s1, MAX_RTSP_REQUIRE_STR_LENGTH);
            strncpy(session->rtsp_info.configuration.vsc_params.cfg_params.ngodv_params.require_str_c1,vscfg_params->cfg_params.ngodv_params.require_str_c1, MAX_RTSP_REQUIRE_STR_LENGTH);
            RtspRegisterMethodList(session,vscfg_params->vendor_type);
            session->rtsp_info.sequence = 0;
            session->rtsp_info.presentationDuration = vscfg_params->cfg_params.ngodv_params.presentationDuration;/* in milli seconds */
            break;


            case GENERIC_VENDOR:
            break;

        }
    }
}

/*******************************************************************************
 *
 *  Function Name : RtspCheckDirectPlay
 *  Description   : This function checks whether this session needs Session stup.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                       DIRECT_PLAY dplay : Dplay structure.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

void RtspCheckDirectPlay(RTSP_SESSION * session,DIRECT_PLAY dplay)
{
    if(session!=NULL)
    {
        if(dplay.dplay_reqd==_TRUE)
        {
            RTSP_DEBUG_TRACE(("\nDirect Play Required\n"));
            session->rtsp_info.configuration.dplay.dplay_reqd=_TRUE;
            memcpy(session->rtsp_info.session_id,dplay.session_id,SESSION_LENGTH);
            session->rtsp_info.session_timeout=dplay.session_timeout;
            session->rtsp_info.configuration.ssl=SERVER_PRIORITY;
        }
        else
        {
            session->rtsp_info.configuration.dplay.dplay_reqd=_FALSE;

        }
    }
}

/*******************************************************************************
 *
 *  Function Name : RtspCheckPositionUpdateMechanism
 *  Description   : This function checks for the position update logic.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                 POSITION_UPDATE_PARAMS pos_upd_params
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

void RtspCheckPositionUpdateMechanism(RTSP_SESSION * session,POSITION_UPDATE_PARAMS pos_upd_params)
{
    if(session!=NULL)
    {
        if(pos_upd_params.pos_upd_meth==USE_TIMER)
        {
            session->rtsp_info.configuration.pos_up_params.pos_upd_meth = USE_TIMER;
            session->rtsp_info.configuration.pos_up_params.pos_parameters.timer_resolution = pos_upd_params.pos_parameters.timer_resolution;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : RtspSetSessionConfigurationParameter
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

uint16_t  RtspSetSessionConfigurationParameter(uint32_t session_handle, PARAM_TYPE parameter, void * value)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    uint16_t * value1=NULL;
    uint8_t* value2=NULL;
    uint32_t *value3=NULL;
    RTSP_DEBUG_TRACE(("\nentering  rtsp set session configure parameter : session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
    {
        switch(parameter)
        {

            case CLIENT_PORT_USED:
            value1=(uint16_t *) value;
            session->rtsp_info.configuration.client_details.client_port=*value1;
            break;

            case SERVER_NOTIFY:
            value3=(SERVER_NOTIFY_MECHANISM*) value;
            session->rtsp_info.configuration.notify_mech=*value3;
            break;

            case ALT_SERVER_SWITCHING:
            value2=(uint8_t*) value;
            session->rtsp_info.configuration.alt_srvr_switching= *value2;
            break;

            case RTSP_RETRIES:
            value1=(uint16_t *) value;
            session->rtsp_info.configuration.retries=*value1;
            break;

            case CONTROL_CHANNEL_LIFE:
            value3=(CONTROL_CHANNEL_LIFETIME  *) value;
            session->rtsp_info.configuration.life_time=*value3;
            break;

            case RESPONSE_TIMEOUT:
            value1=(uint16_t *) value;
            session->rtsp_info.configuration.response_timeout=*value1;
            break;

            case PING_INTERVAL: /*lint fall through intentional*/
            case SYNC_ASYNC_FLAG:
            break;

        }
    }
    else
    {
        status=RTSP_ERR_INVALID_SESSION;
        RTSP_DEBUG_ERROR(("\nRtspSetSessionConfigurationParameter RTSP_ERR_INVALID_SESSION\n"));
    }
    RTSP_DEBUG_TRACE(("\nexiting rtsp set session configure parameter status= %d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspGetSDPInfo
 *  Description   : This API establishes a connection with the server and sends a
 *                        DESCRIBE command to get the session description protocol information.
 *                        After sending the request to the server the RTSP client will return the
 *                        command send status to the application.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RtspGetSDPInfo(uint32_t session_handle)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp get sdp info : session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
    {
        status=RtspStateMachine(session,EV_STATE_MACHINE_INIT_SERVER_COMMN );
        if(status==RTSP_ERR_OK && session->rtsp_info.configuration.ssl!=SERVER_LOAD )
        {
            session->rtsp_info.current_return_event=EV_RTSP_GET_SDP;
            status =RtspStateMachine(session, EV_STATE_MACHINE_GET_ASSET_INFO);
        }
        if(((status!=RTSP_ERR_OK)||((status==RTSP_ERR_OK)&&(session->rtsp_info.configuration.ssl==SERVER_LOAD)) ||session->rtsp_info.configuration.dplay.dplay_reqd==_TRUE )&&(session->rtsp_info.rtsp_resp_CB ))
        {
            RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1),EV_RTSP_GET_SDP,status ));
            session->rtsp_info.rtsp_resp_CB((session->session_handle+1),EV_RTSP_GET_SDP,status,NULL);
            session->rtsp_info.current_return_event=0;
        }
    }
    else
    {
        status=(uint16_t)RTSP_ERR_INVALID_SESSION;
        RTSP_DEBUG_ERROR(("\nRtspGetSDPInfo RTSP_ERR_INVALID_SESSION\n"));
    }
    RTSP_DEBUG_TRACE(("\nexiting rtsp get sdp info  status= %d\n",status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : RtspStartSession
 *  Description   : This Function establishes a connection with the RTSP server and starts
 *                        an RTSP session with server by sending the SETUP request. After sending
 *                        the request to the server the RTSP client will return the command send
 *                        status to the application.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t  RtspStartSession(uint32_t session_handle)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp start session: session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
    {
        /* For Wenzhou we start the communication by sending DESCRIBE first instead of SETUP which is according to the standard */
        if((session->rtsp_info.configuration.vsc_params.vendor_type == WENZOUH_HUAWEI) && (session->rtsp_info.send_describe != DESCRIBE_RESPONSE))
        {
            session->rtsp_info.rtsp_resp_CB((session->session_handle+1),EV_RTSP_GET_SDP,status,NULL);
        }
        else
        {
            if( session->rtsp_info.configuration.vsc_params.vendor_type != WENZOUH_HUAWEI )
            {
                /* Communication with the server is already established for Wenzhou, hence no need to go for INIT_SERRVER_COMMN */
                status=RtspStateMachine(session,EV_STATE_MACHINE_INIT_SERVER_COMMN );
            }
            if (status==(uint16_t)RTSP_ERR_OK )
            {
                session->rtsp_info.current_return_event=EV_RTSP_START_SESSION;
                status=RtspStateMachine(session,EV_STATE_MACHINE_SETUP);

            }
            if((status!=(uint16_t)RTSP_ERR_OK ||  session->rtsp_info.configuration.dplay.dplay_reqd==_TRUE)&&(session->rtsp_info.rtsp_resp_CB ))
            {
                RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status =    %d\n",(session->session_handle+1),EV_RTSP_START_SESSION,status ));
                session->rtsp_info.rtsp_resp_CB((session->session_handle+1),EV_RTSP_START_SESSION,status,NULL);
                session->rtsp_info.current_return_event=0;
            }
        }
    }
    else
    {
        status=(uint16_t)RTSP_ERR_INVALID_SESSION;
        RTSP_DEBUG_ERROR(("\nRtspStartSession RTSP_ERR_INVALID_SESSION\n"));
    }
    RTSP_DEBUG_TRACE(("\nexiting rtsp start session status= %d\n",status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : RtspPlayEx
 *  Description   : This function starts the playback by sending the PLAY request to the server .
 *                        It can perform all kinds of trickmodes and accepts position also as input.
 *                        After sending the request to the server the RTSP client will return the
 *                        command send status to the application.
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
uint16_t RtspPlayEx(uint32_t  session_handle, PLAY_EX play)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION * session;
    RTSP_DEBUG_TRACE(("\nentering rtsp play ex session handle = %d position = %d offset= %d duration= %d scale_num = %d scale_denom = %d \n",session_handle,play.position,play.offset,play.duration,play.scale_num,play.scale_denom));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);

    /* This is a complex and confusing api.. be careful */


    if(session!=NULL)
    {
        session->rtsp_info.current_return_event=EV_RTSP_PLAY_EX;
        if(play.flag & RTSP_RELATIVE_POSITION && play.position>POS_END) /* not possible */
        {
            status= (uint16_t)RTSP_ERR_PARAM_ERROR;
        }
        else
        {
            if(!IsAnyPlayRequestInProgress(session))
            {
                RtspTakeBackup(session);
            }
            if(play.flag & RTSP_RELATIVE_POSITION)
            {
                session->rtsp_info.start_position =  RTSP_DONT_CARE; /* duration ignored */
            }
            if(play.flag & RTSP_ABSOLUTE_POSITION)
            {
                session->rtsp_info.start_position=  play.position; /* offset & duration ignored */
            }

            if( (session->rtsp_info.start_position>session->rtsp_info.presentationDuration)&&(session->rtsp_info.presentationDuration)&&(session->rtsp_info.start_position!=RTSP_DONT_CARE))
            {
                status=(uint16_t)RTSP_ERR_INVALID_RANGE;
                RTSP_DEBUG_ERROR(("\nRtspPlayEx Invalid Range\n"));
            }
            else
            {
                /* CQ899404, For SCTV PAUSE TV, RTSP PAUSE sent followed by PLAY when user press PAUSE for the first time */
                if(play.scale_num==0 && session->rtsp_info.configuration.vsc_params.vendor_type == SCTV_SEACHANGE)
                {
                    play.scale_num = 1;
                    session->rtsp_info.pause_start = 1;

                }
                if(play.scale_num==0) /* Pause */
                    {
                        session->rtsp_info.scale_num=0; /* scale denom ignored */
                        status=RtspStateMachine(session,(uint32_t)EV_STATE_MACHINE_PAUSE);
                    }
                else
                    {
                        if((play.scale_num!=RTSP_DONT_CARE)&&(play.scale_denom!=RTSP_DONT_CARE))
                            {
                                session->rtsp_info.scale_num=play.scale_num;
                                session->rtsp_info.scale_denom=play.scale_denom;
                                if( play.scale_num<0)    /* fast backward */
                                    {
                                        if(play.duration!=RTSP_DONT_CARE)
                                            {
                                                session->rtsp_info.end_position= ( session->rtsp_info.start_position-play.duration);
                                            }
                                        else
                                            {
                                                session->rtsp_info.end_position=RTSP_DONT_CARE;
                                            }

                                    }
                                if(play.scale_num>1 && ( play.scale_num!= play.scale_denom)) /* fast forward */
                                    {

                                        if(play.duration!=RTSP_DONT_CARE)
                                            {
                                                session->rtsp_info.end_position= ( session->rtsp_info.start_position+play.duration);
                                            }
                                        else
                                            {
                                                session->rtsp_info.end_position=RTSP_DONT_CARE;
                                            }

                                    }
                                if((play.scale_num/play.scale_denom)==1) /* normal play */
                                    {

                                    if(play.duration!=RTSP_DONT_CARE)
                                        {
                                            session->rtsp_info.end_position= ( session->rtsp_info.start_position+play.duration);
                                        }
                                    else
                                        {
                                            session->rtsp_info.end_position=RTSP_DONT_CARE;
                                        }
                                    }

                            }
                        else
                            {

                                if(play.duration!=RTSP_DONT_CARE)
                                    {
                                        session->rtsp_info.end_position= ( session->rtsp_info.start_position+play.duration);
                                    }
                                else
                                    {
                                        session->rtsp_info.end_position=RTSP_DONT_CARE;
                                    }


                            }
                        if( session->rtsp_info.end_position!=RTSP_DONT_CARE &&  session->rtsp_info.end_position>session->rtsp_info.presentationDuration)
                            {
                                status=(uint16_t)RTSP_ERR_INVALID_RANGE;
                                RTSP_DEBUG_ERROR(("\nRtspPlayEx Invalid Range\n"));
                            }
                        else
                            {
                                session->rtsp_info.ssrc=play.ssrc;
                                status=RtspStateMachine(session, (uint32_t)EV_STATE_MACHINE_PLAY);
                            }
                    }
            }
        }
        if(status!=(uint16_t)RTSP_ERR_OK&&(session->rtsp_info.rtsp_resp_CB ))
            {
                RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1),EV_RTSP_PLAY_EX,status ));
                session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_PLAY_EX ,status,NULL);
                session->rtsp_info.current_return_event=0;
                if(!IsAnyPlayRequestInProgress(session))
                    {
                        RtspRestoreBackup(session);
                    }
            }

    }
    else
        {
            status=(uint16_t)RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspPlayEx  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp play status= %d\n",status));
    return status;

}

/*******************************************************************************
*
*  Function Name : RtspStartPlay
*  Description   : This function starts the playback by sending the PLAY request to the server .
*                        After sending  the request to the server the RTSP client will return the
*                        command send status to the application.
*  Parameters    :uint32_t  session_handle: reference to the session
*
*  Changes       :
*  Returns       : uint16_t    Status. 0 if OK.
*
******************************************************************************/
uint16_t RtspStartPlay(uint32_t session_handle)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp start play: session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            if(!IsAnyPlayRequestInProgress(session))
                {
                    RtspTakeBackup(session);
                }
            session->rtsp_info.start_position=0;
            session->rtsp_info.end_position=RTSP_DONT_CARE; /* temp : remove after testing */
            session->rtsp_info.scale_num=1;
            session->rtsp_info.scale_denom=1;
            session->rtsp_info.speed_num=1;
            session->rtsp_info.speed_denom=1;
            session->rtsp_info.current_return_event = EV_RTSP_START_PLAY;
            status=RtspStateMachine(session,EV_STATE_MACHINE_PLAY );
            if(status!=RTSP_ERR_OK&&(session->rtsp_info.rtsp_resp_CB ))
                {
                    RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_START_PLAY,status ));
                    session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_START_PLAY,status,NULL);
                    session->rtsp_info.current_return_event =0;
                    if(!IsAnyPlayRequestInProgress(session))
                        {
                            RtspRestoreBackup(session);
                        }
                }
        }
    else
        {
            status=(uint16_t)RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspStartPlay  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp start play status= %d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspPause
 *  Description   : This function will freeze the current playback by sending the PAUSE
 *                        request to the server .After sending  the request to the server the
 *                        RTSP client will return the command send status to the application.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t RtspPause(uint32_t session_handle)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp start pause: session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            if(!IsAnyPlayRequestInProgress(session))
                {
                    RtspTakeBackup(session);
                }
            session->rtsp_info.start_position=RTSP_DONT_CARE;
            session->rtsp_info.scale_num=0;
            session->rtsp_info.current_return_event = EV_RTSP_PAUSE;
            status=RtspStateMachine(session,EV_STATE_MACHINE_PAUSE);
            if(status!=RTSP_ERR_OK&&(session->rtsp_info.rtsp_resp_CB ))
                {
                    RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_PAUSE,status ));
                    session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_PAUSE,status,NULL);
                    session->rtsp_info.current_return_event =0;
                    if(!IsAnyPlayRequestInProgress(session))
                        {
                            RtspRestoreBackup(session);
                        }
                }
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspStartPlay  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp pause status= %d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspResumePlay
 *  Description   : This function will resume the playback by sending the PLAY
 *                        request to the server.After sending  the request to the server the
 *                        RTSP client will return the command send status to the application.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t  RtspResumePlay(uint32_t session_handle)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp resume play : session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            if(!IsAnyPlayRequestInProgress(session))
                {
                    RtspTakeBackup(session);
                }
            session->rtsp_info.start_position=RTSP_DONT_CARE;
            session->rtsp_info.end_position=RTSP_DONT_CARE;
            session->rtsp_info.scale_num=1;
            session->rtsp_info.scale_denom=1;
            session->rtsp_info.current_return_event = EV_RTSP_RESUME_PLAY;
            status=RtspStateMachine(session,EV_STATE_MACHINE_PLAY );
            if(status!=RTSP_ERR_OK&&(session->rtsp_info.rtsp_resp_CB ))
                {
                    RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_RESUME_PLAY,status ));
                    session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_RESUME_PLAY,status,NULL);
                    session->rtsp_info.current_return_event = 0;
                    if(!IsAnyPlayRequestInProgress(session))
                        {
                            RtspRestoreBackup(session);
                        }
                }
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspResumePlay  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp resume play status= %d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspFastForward
 *  Description   : TThis function will request the fast forwarding of the Playback media
 *                        by sending the PLAY request to the server.After sending  the request to
 *                        the server the  RTSP client will return the command send status to the application.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        int32_t  scale_num  : numerator of scale parameter.
 *                        uint32_t  scale_denom  :  denominator of scale parameter.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RtspFastForward (uint32_t session_handle,int32_t scale_num,uint32_t scale_denom )
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp fast forward : session handle = %d scale_num = %d scale_denom = %d\n",session_handle,scale_num,scale_denom));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            if(!IsAnyPlayRequestInProgress(session))
                {
                    RtspTakeBackup(session);
                }
            session->rtsp_info.start_position=RTSP_DONT_CARE;
            session->rtsp_info.scale_num=scale_num;
            session->rtsp_info.scale_denom=scale_denom;
            session->rtsp_info.current_return_event = EV_RTSP_FAST_FORWARD;
            status=RtspStateMachine(session,EV_STATE_MACHINE_PLAY );
            if(status!=RTSP_ERR_OK&&(session->rtsp_info.rtsp_resp_CB ))
            {
                RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_FAST_FORWARD,status ));
                session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_FAST_FORWARD,status,NULL);
                session->rtsp_info.current_return_event = 0;
                if(!IsAnyPlayRequestInProgress(session))
                    {
                        RtspRestoreBackup(session);
                    }
            }
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspFastForward  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp fast forward status= %d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspFastBackward
 *  Description   : TThis function will request the fast forwarding of the Playback media
 *                        by sending the PLAY request to the server.After sending  the request to
 *                        the server the  RTSP client will return the command send status to the application.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        int32_t  scale_num  : numerator of scale parameter.
 *                        uint32_t  scale_denom  :  denominator of scale parameter.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RtspFastBackward (uint32_t session_handle,int32_t scale_num,uint32_t scale_denom )
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    int32_t temp_scale_num;
    RTSP_DEBUG_TRACE(("\nentering rtsp backward : session handle = %d scale_num = %d scale_denom = %d\n",session_handle,scale_num,scale_denom));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            if(scale_num>0)
                {
                    scale_num= (-scale_num);
                }
            if(!IsAnyPlayRequestInProgress(session))
                {
                    RtspTakeBackup(session);
                }
            if( (session->rtsp_info.stream_state==STREAM_STOPPED_AT_END)
              && ( (session->rtsp_info.configuration.vsc_params.vendor_type==GET_TANDBERG_CISCO)
                  || (session->rtsp_info.configuration.vsc_params.vendor_type== ASTER_TRAXIS_CISCO)
                  || (session->rtsp_info.configuration.vsc_params.vendor_type==WENZOUH_HUAWEI) ) )
                {
                    if(session->rtsp_info.presentationDuration!=RTSP_DONT_CARE)
                        {
                            session->rtsp_info.start_position=session->rtsp_info.presentationDuration;
                        }
                    else
                        {
                            session->rtsp_info.start_position=session->rtsp_info.current_play_position;
                        }
                }
            else
                {
                    session->rtsp_info.start_position=RTSP_DONT_CARE;
                }
            if(session->rtsp_info.scale_num<0)
                {
                    temp_scale_num=(-session->rtsp_info.scale_num);
                }
            else
                {
                    temp_scale_num = session->rtsp_info.scale_num;
                }
            if((session->rtsp_info.scale_num>=0)||(session->rtsp_info.configuration.pos_up_params.pos_upd_meth != USE_TIMER) ||
               ((session->rtsp_info.configuration.pos_up_params.pos_upd_meth == USE_TIMER)&&(session->rtsp_info.current_play_position/1000) > temp_scale_num))
                {
                    session->rtsp_info.scale_num=scale_num;
                    session->rtsp_info.scale_denom=scale_denom;
                    session->rtsp_info.current_return_event = EV_RTSP_FAST_BACKWARD;
                    status=RtspStateMachine(session,EV_STATE_MACHINE_PLAY );
                }
            else
                {
                    status=RTSP_ERR_INVALID_RANGE;
                }
            if(status!=RTSP_ERR_OK&&(session->rtsp_info.rtsp_resp_CB ))
                {
                    RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_FAST_BACKWARD,status ));
                    session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_FAST_BACKWARD,status,NULL);
                    session->rtsp_info.current_return_event = 0;
                    if(!IsAnyPlayRequestInProgress(session))
                        {
                            RtspRestoreBackup(session);
                        }
                }
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspFastForward  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting RtspFastBackward status= %d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspGetContentDuration
 *  Description   : This function gets the time duration of the media playback in milliseconds.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        uint32_t *duration  : pointer to duration value.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/


uint16_t RtspGetContentDuration (uint32_t session_handle, uint32_t *duration)
{

    uint16_t status = (uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp get content duration : session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            *duration=session->rtsp_info.presentationDuration;
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspGetContentDuration  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp get content duration status= %d\n",status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : RtspStopSession
 *  Description   : This function will request the server to stop the stop the play back by
 *                        sending the TEARDOWN request to the server. After sending  the request to
 *                        the server the RTSP client will return the  command send status to the application.
 *
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RtspStopSession (uint32_t session_handle)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp stop session : session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            session->rtsp_info.current_return_event = EV_RTSP_STOP_SESSION;
            status=RtspStateMachine(session, EV_STATE_MACHINE_STOP);
             if(status!=RTSP_ERR_OK&&(session->rtsp_info.rtsp_resp_CB ))
                {
                    RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_STOP_SESSION,status ));
                    session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_STOP_SESSION,status,NULL);
                    session->rtsp_info.current_return_event = 0;
                }
            if((status==RTSP_ERR_OK)&&(session->rtsp_info.configuration.dplay.dplay_reqd))
                {
                    RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_STOP_SESSION,status ));
                    session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_STOP_SESSION,status,NULL);
                }
       }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspStopSession  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp stop session status= %d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspDestroySession
 *  Description   : This function will destroy the particular session, and reset the
 *                       session handle data structure.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        uint8_t  forced : if forced > 0, the session will be destroyed irrespective
 *                                                of client state.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RtspDestroySession (uint32_t session_handle, uint8_t forced)
{
    uint16_t status;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp destroy session : session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            status=RtspStateMachine(session, EV_STATE_MACHINE_DESTROY);
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspDestroySession  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp destroy session status= %d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspChangeSpeed
 *  Description   : This function will speed up / down the stream ( Bitrate )
 *                        by sending the PLAY request to the server.After sending  the request to
 *                        the server the  RTSP client will return the command send status to the application.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        uint8_t speed_num  : numerator of speed parameter.
 *                        uint8_t speed_denom  :  denominator of speed parameter.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RtspSetSpeed (uint32_t session_handle,uint8_t speed_num, uint8_t speed_denom)
{
    uint16_t status;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp change speed : session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            if(!IsAnyPlayRequestInProgress(session))
                {
                    RtspTakeBackup(session);
                }
            session->rtsp_info.start_position=RTSP_DONT_CARE;
            session->rtsp_info.speed_num=speed_num;
            session->rtsp_info.speed_denom=speed_denom;
            session->rtsp_info.current_return_event = EV_RTSP_SET_SPEED;
            status=RtspStateMachine(session,EV_STATE_MACHINE_PLAY );
            if(status!=RTSP_ERR_OK&&(session->rtsp_info.rtsp_resp_CB ))
                {
                    RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_SET_SPEED,status ));
                    session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_SET_SPEED,status,NULL);
                    session->rtsp_info.current_return_event = 0;
                    if(!IsAnyPlayRequestInProgress(session))
                        {
                            RtspRestoreBackup(session);
                        }
                }
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspSetSpeed  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp change speed status= %d\n",status));
    return status;

}


/*******************************************************************************
 *
 *  Function Name : RtspSetPosition
 *  Description   : This function will set new play position.After sending  the request to
 *                        the server the  RTSP client will return the command send status to the application.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        uint8_t speed_num  : numerator of speed parameter.
 *                        uint8_t speed_denom  :  denominator of speed parameter.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RtspSetPosition (uint32_t session_handle,uint32_t position)
{
    uint16_t status;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp set position : session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {

            if(position <= session->rtsp_info.presentationDuration)
                {

            if(!IsAnyPlayRequestInProgress(session))
                {
                    RtspTakeBackup(session);
                }
            session->rtsp_info.start_position=position;
            session->rtsp_info.current_return_event = EV_RTSP_SET_POSITION;
            status=RtspStateMachine(session,EV_STATE_MACHINE_PLAY );
            if(status!=RTSP_ERR_OK&&(session->rtsp_info.rtsp_resp_CB ))
                {
                    RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_SET_POSITION,status ));
                    session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_SET_POSITION,status,NULL);
                    session->rtsp_info.current_return_event = 0;
                    if(!IsAnyPlayRequestInProgress(session))
                        {
                            RtspRestoreBackup(session);
                        }
                }
        }
    else
        {
                    status=RTSP_ERR_INVALID_RANGE;
                    RTSP_DEBUG_ERROR(("\nRtspSetPosition  RTSP_ERR_INVALID_SESSION\n"));
                }
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspSetPosition  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp change speed status= %d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspGetStreamSpeed
 *  Description   : This function will retrieve the current speed of the stream.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        uint8_t *speed_num  : pointer to the numerator of speed parameter.
 *                        uint8_t *speed_denom  :  pointer to the denominator of speed parameter.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RtspGetStreamSpeed (uint32_t session_handle, uint8_t * speed_num, uint8_t * speed_denom)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp get stream speed : session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            *speed_num=session->rtsp_info.speed_num;
            *speed_denom=session->rtsp_info.speed_denom;
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspGetStreamSpeed  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp get stream speed = %d\n",status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : RtspGetStreamScale
 *  Description   : This function will retrieve the current scale of the stream.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        int32_t *scale_num  : pointer to the numerator of speed parameter.
 *                        uint32_t *scale_denom  :  pointer to the denominator of speed parameter.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RtspGetStreamScale (uint32_t session_handle,int32_t * scale_num, uint32_t *scale_denom)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp get stream scale: session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            *scale_num=session->rtsp_info.scale_num;
            *scale_denom=session->rtsp_info.scale_denom;
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspGetStreamScale  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp get stream scale = %d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspGetStreamPosition
 *  Description   : This function will retrieve the current Position of the stream.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        uint32_t *position  :  pointer to the denominator of speed parameter.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RtspGetStreamPosition (uint32_t session_handle, uint32_t *position)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp get position: session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            *position=session->rtsp_info.current_play_position;
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspGetStreamPosition  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp get position= %d\n",status));
    return status;

}


/*******************************************************************************
 *
 *  Function Name : RtspGetPositionUpdate
 *  Description   : This function will query the server for current position.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t  RtspGetPositionUpdate (uint32_t session_handle)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp get position update : session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {

            if(session->rtsp_info.stream_state==STREAM_PAUSE || session->rtsp_info.configuration.pos_up_params.pos_upd_meth==USE_TIMER)
                {
                    RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_POSITION_UPDATE,status ));
                    session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_POSITION_UPDATE,status,(void *)&session->rtsp_info.current_play_position);
                    return status;
                }
            else
                {
                        if(session->rtsp_info.state==SM_SETUP)
                        {
                            uint32_t position=0;
                            if(session->rtsp_info.presentationDuration!=RTSP_DONT_CARE)
                                {
                                    position=session->rtsp_info.presentationDuration;
                                }
                            else
                                {
                                    position=session->rtsp_info.current_play_position;
                                }
                            RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_POSITION_UPDATE,status ));
                            session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_POSITION_UPDATE,status,(void *)&position);
                            return status;
                       }
            if(!IsAnyPlayRequestInProgress(session))
                {
                    RtspTakeBackup(session);
                }
                    session->rtsp_info.start_position=RTSP_DONT_CARE;
                    session->rtsp_info.end_position=RTSP_DONT_CARE;
                    session->rtsp_info.current_return_event = EV_RTSP_POSITION_UPDATE;
                    status = RtspStateMachine(session, EV_STATE_MACHINE_PING);

                }
            if(status!=RTSP_ERR_OK&&(session->rtsp_info.rtsp_resp_CB ))
                {
                    RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_POSITION_UPDATE,status ));
                    session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_POSITION_UPDATE,status,NULL);
                    session->rtsp_info.current_return_event = 0;
                    if(!IsAnyPlayRequestInProgress(session))
                        {
                            RtspRestoreBackup(session);
                        }
                }
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspGetPositionUpdate  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp get position update status= %d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspGetWindowUpdate
 *  Description   : This function will query the server for current window.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
uint16_t  RtspGetWindowUpdate (uint32_t session_handle)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    PAYLOAD_PLAYBACK_WINDOW_PARAMS window_time;
    RTSP_DEBUG_TRACE(("\nentering rtsp get window update : session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
    {

        RTSP_DEBUG_TRACE(("\ncalling rtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_WINDOW_UPDATE,status ));
        window_time.start_time = session->rtsp_info.tstv_window.window_start_time;
        window_time.end_time = session->rtsp_info.tstv_window.window_end_time;
        session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_WINDOW_UPDATE,status,(void *)&window_time);
    }
    else
    {
        status=(uint16_t)RTSP_ERR_INVALID_SESSION;
        RTSP_DEBUG_ERROR(("\nRtspGetPositionUpdate  RTSP_ERR_INVALID_SESSION\n"));
    }
    RTSP_DEBUG_TRACE(("\nexiting rtsp get position update status= %d\n",status));
    return status;

}


/*******************************************************************************
 *
 *  Function Name : RtspGetStreamState
 *  Description   : This function will retrieve the current state of the stream.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        STREAM_STATE * state : pointer to the Stream state.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RtspGetStreamState (uint32_t session_handle, STREAM_STATE * state)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp get stream state: session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            *state=session->rtsp_info.stream_state;
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspGetStreamState  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp get stream state = %d\n",status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : RtspGetSessionId
 *  Description   : This function will retrieve the session id of the current session.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        uint32_t *session_id : pointer to the session id.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RtspGetSessionId (uint32_t session_handle,char_t *session_id)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp get session Id: session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            if(session->rtsp_info.state>=SM_SETUP)
                {

                    memcpy(session_id,session->rtsp_info.session_id,SESSION_LENGTH);

                }
            else
                {
                     session_id=NULL;
                     status=RTSP_ERR_INVALID_REQUEST;
                     RTSP_DEBUG_ERROR(("\nRtspGetSessionId  RTSP_ERR_INVALID_SESSION\n"));
                }
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspGetSessionId  RTSP_ERR_INVALID_REQUEST\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp get session Id= %d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspGetSessionTimeout
 *  Description   : This function will retrieve the timeout of the current session.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        uint16_t *session_timeout : pointer to the session Timeout.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RtspGetSessionTimeout(uint32_t session_handle,uint16_t *session_timeout)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp get session timeout: session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            if(session->rtsp_info.state>=SM_SETUP)
                {
                    *session_timeout=session->rtsp_info.session_timeout;
                }
            else
                {
                     *session_timeout=0;
                     status=RTSP_ERR_INVALID_REQUEST;
                     RTSP_DEBUG_ERROR(("\nRtspGetSessionTimeout  RTSP_ERR_INVALID_REQUEST\n"));
                }
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspGetSessionTimeout  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\n exiting rtsp get session timeout = %d status %d\n",*session_timeout,status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspGetSessionTimeout
 *  Description   : This function will retrieve the timeout of the current session.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        uint16_t *session_timeout : pointer to the session Timeout.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RtspGetVendorSpecificParameters(uint32_t session_handle,VENDOR_SPECIFIC_DATA * vs_data)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp get vendor specific parameters: session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            /* CQ988282: In case of playback failure we transition to SM_INIT state,
                         we should be able to give vendor specific params when state is > SM_NONE
                      */
            if(session->rtsp_info.state > SM_NONE)
                {
                    memcpy(vs_data,&session->rtsp_info.vs_data,sizeof(VENDOR_SPECIFIC_DATA));
                }
            else
                {
                     vs_data=NULL;
                     status=RTSP_ERR_INVALID_REQUEST;
                     RTSP_DEBUG_ERROR(("\nRtspGetVendorSpecificParameters  RTSP_ERR_INVALID_REQUEST\n"));
                }
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
             RTSP_DEBUG_ERROR(("\nRtspGetVendorSpecificParameters  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp get vendor specific parameters = %d\n",status));
    return status;

}


/*******************************************************************************
 *
 *  Function Name : RtspGetContentAuthor
 *  Description   : This function will retrieve the asset author.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        char_t * author: pointer to the data.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RtspGetContentAuthor (uint32_t session_handle, char_t* author)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;

/*implementation later */
    return status;
}

/*******************************************************************************
 *
 *  Function Name : RtspGetContentTitle
 *  Description   : This function will retrieve the asset title.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        char_t * author: pointer to the data.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RtspGetContentTitle (uint32_t session_handle, char_t* title)
{
    uint16_t status=(uint16_t)RTSP_ERR_OK;

/*implementation later */
    return status;
}

/*******************************************************************************
 *
 *  Function Name : RtspGetCurrentSSRCValue
 *  Description   : This function will retrieve the Current SSRC value.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        uint32_t *ssrc: pointer to the data.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RtspGetCurrentSSRCValue (uint32_t session_handle, uint32_t* ssrc)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp get current ssrc value: session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            if(session->rtsp_info.state>SM_SETUP)
                {
                    *ssrc=session->rtsp_info.ssrc;
                }
            else
                {
                     *ssrc=0;
                     status=RTSP_ERR_INVALID_REQUEST;
                     RTSP_DEBUG_ERROR(("\nRtspGetCurrentSSRCValue  RTSP_ERR_INVALID_REQUEST\n"));
                }
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspGetCurrentSSRCValue  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp get current ssrc valuet = %d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspGetLastServerErrorCode
 *  Description   : This function will retrieve the last server error code.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *                        uint32_t* server_error_code: pointer to the data.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RtspGetLastServerErrorCode(uint32_t session_handle,uint32_t* server_error_code)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_DEBUG_TRACE(("\nentering rtsp get lat server error code: session handle = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle(session_handle);
    if(session!=NULL)
        {
            *server_error_code = session->rtsp_info.response_status_code;
        }
    else
        {
            status=RTSP_ERR_INVALID_SESSION;
            RTSP_DEBUG_ERROR(("\nRtspGetLastServerErrorCode  RTSP_ERR_INVALID_SESSION\n"));
        }
    RTSP_DEBUG_TRACE(("\nexiting rtsp get lat server error code = %d\n",status));
    return status;

}
/*******************************************************************************
 *
 *  Function Name : RtspHandleServerMessage
 *  Description   : This function handles the messages which come from server.
 *  Parameters    :int32_t socket : The socket where message was recieved.
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t RtspHandleServerMessage (int32_t socket)
{
    uint16_t status= (uint16_t)RTSP_ERR_OK;
    RTSP_SESSION *session;
    RTSP_COMMAND command;
    char_t server_message[RESPONSE_STRING_LENGTH];
    char_t *server_announce_message;
    char_t *server_response_message;
    uint32_t event;
    void * param=NULL;
    uint8_t server_resp;
    uint32_t rtsp_event;
    RTSP_DEBUG_TRACE(("entering rtsp handle server message : socket = %d ",socket));
    session=(RTSP_SESSION *)RtspGetSessionFromSocket(socket);
    if(session!=NULL)
    {
        RTSP_DEBUG_TRACE(("Session_handle=%d\n",session->session_handle+1));
        /* first check the rtsp state to see whether its a response for server load check */
        if((session->rtsp_info.state==SM_INIT) && (session->rtsp_info.configuration.ssl==SERVER_LOAD)&&(session->rtsp_info.last_command!=TEARDOWN))
        {
            uint32_t count=0;
            uint32_t server_val=0;
            status=RecieveRTSPMessage(socket ,session->rtsp_info.configuration.sock_type,server_message);
            if(status==RTSP_ERR_OK)
            {
                RTSP_DEBUG_MESSAGE(("\nRTSP Command recieved: %s\n",server_message));
                status=GetResponseStatus(session,(char *)server_message);
                if(status == RTSP_ERR_OK)
                {
                    server_val=session->current_server;
                    RtspExtractServerLoad(session,(char *)server_message);
                    RtspGetMinimalLoadServer(session);
                    if(session->current_server==server_val)
                    {
                        session->rtsp_socket_desc=socket;
                        RtspParseCommand(session,server_response_message);
                    }
                    else
                    {
                        RtspSocketClose(socket);
                        session->rtsp_info.server_info[server_val].test_sock=INVALID_SOCKET;
                    }
                }
                session->rtsp_info.server_info[server_val].configured=1;
                for(count=0;count<session->rtsp_info.configuration.url_count;count++)
                {
                    if(session->rtsp_info.server_info[count].server_load==RTSP_DONT_CARE)
                    {
                        if(session->rtsp_info.server_info[count].test_sock==INVALID_SOCKET)
                        {
                            continue;
                        }
                        else
                        {
                            break;
                        }
                    }
                }
                if(count==session->rtsp_info.configuration.url_count)
                {
                    RtspTimerDelete(session->rtsp_info.request_timer_id);
                    session->rtsp_info.request_timer_id=INVALID_TIMER;
                    if((session->rtsp_info.rtsp_resp_CB ))
                    {
                        RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_CONFIGURE_SESSION,status ));
                        session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_CONFIGURE_SESSION,status,NULL);
                    }
                }
            }
            else
            {
                session->invalid_message_count++;
                if(session->invalid_message_count==MAX_INVALID_MESSAGES)
                {
                    RtspSocketClose(socket);
                }
            }
        }
        else
        {
            if(session->rtsp_socket_desc == socket)
            {
                status=RecieveRTSPMessage(socket ,session->rtsp_info.configuration.sock_type,server_message);
                if(status==RTSP_ERR_OK)
                {
                    RTSP_DEBUG_MESSAGE(("\nRTSP Command recieved: %s\n",server_message));
                    server_resp=IsServerRequest(session,(char *)server_message,&command);
                    server_announce_message=server_message;
                    server_response_message=server_message;
                    if(server_resp==RESPONSE_AND_ANNOUNCE)
                    {
                        /*extract announce info from the message */
                        GetServerMessagePointers(server_message,&server_announce_message,&server_response_message,command);
                    }
                    if(server_resp!=ANNOUNCEMENT)
                    {

                        uint8_t message_count=0;
                        uint8_t i=0;
                        uint32_t seq=0;
                        uint8_t entry;

                        message_count=GetNumberOfConcatenatedMessages(server_message);
                        if(server_resp==RESPONSE_AND_ANNOUNCE)
                        {
                            message_count--;
                        }
                        for(i=1;i<=message_count;i++)
                        {
                            GetNextMessage(&server_response_message, i);
                            seq=GetCseqNumberfromMessage(server_response_message);
                            if(IsSequenceValid(session,seq))
                            {
                                entry=RtspGetEntryFromPlayQueueBySeq(session, seq);
                                session->rtsp_info.active_rpq_entry=entry;
                                RtspTimerDelete(session->rtsp_info.rpq[entry].request_timer_id);
                                session->rtsp_info.rpq[entry].request_timer_id=INVALID_TIMER;
                                status=GetResponseStatus(session,(char *)server_response_message);
                                if(status == RTSP_ERR_OK)
                                {
                                    RtspParseCommand(session,server_response_message);
                                    if(session->rtsp_info.rpq[entry].command==TEARDOWN ||session->rtsp_info.configuration.life_time==CLOSE_PER_CALL)
                                    {
                                        if(session->rtsp_info.rpq[entry].command==TEARDOWN ||session->rtsp_info.rpq[entry].command==PLAY
                                                ||session->rtsp_info.rpq[entry].command==GET_PARAMETER ||session->rtsp_info.rpq[entry].command==PAUSE)
                                        {
                                            if(RtspSocketClose(session->rtsp_socket_desc) ==0)
                                            {
                                                session->rtsp_socket_desc = -1;
                                            }
                                            if(session->rtsp_info.rpq[entry].command==TEARDOWN )
                                            {
                                                memset(session->rtsp_info.session_id,0,SESSION_LENGTH);
                                            }
                                        }
                                    }
                                    if(session->rtsp_info.rpq[entry].return_event==EV_RTSP_POSITION_UPDATE)
                                    {
                                        uint32_t position;
                                        position=session->rtsp_info.current_play_position;
                                        param=(void *)&position;
                                    }
                                    /* CQ899404, this is needed for SCTV Restart TV, where in RTSP client sends PLAY followed by PAUSE when
                                       user enters the Restart TV by PAUSE*/
                                    if(session->rtsp_info.pause_start == 1 && session->rtsp_info.rpq[entry].command==PLAY)
                                    {
                                        session->rtsp_info.pause_start = 0;
                                        session->rtsp_info.scale_num=0;
                                        status=RtspStateMachine(session, EV_STATE_MACHINE_PAUSE);
                                        break;
                                    }
                                    RtspUpdateStreamStatus(session,session->rtsp_info.rpq[entry].return_event);
                                    if((session->rtsp_info.rpq[entry].command==PLAY || session->rtsp_info.rpq[entry].command==PAUSE)&& (session->rtsp_info.configuration.pos_up_params.pos_upd_meth == USE_TIMER))
                                    {
                                        if(session->rtsp_info.position_timer_id!=INVALID_TIMER)
                                        {
                                            RtspTimerDelete(session->rtsp_info.position_timer_id);
                                            session->rtsp_info.position_timer_id=INVALID_TIMER;
                                        }
                                        /* We will restart the position_timer on PAUSE of TSTV */
                                        if(session->rtsp_info.rpq[entry].command!=PAUSE || session->rtsp_info.asset_type == ASSET_TSTV)
                                        {
                                            session->rtsp_info.position_timer_id=RtspTimerCreate(session->rtsp_info.configuration.pos_up_params.pos_parameters.timer_resolution);
                                        }
                                    }

                                    if(session->rtsp_info.configuration.vsc_params.vendor_type == WENZOUH_HUAWEI && session->rtsp_info.rpq[entry].command == DESCRIBE )
                                    {
                                        session->rtsp_info.send_describe= DESCRIBE_RESPONSE;
                                        /* For Wenzhou we don't get playback window in the response of DESCRIBE hence
                                           we need to send GET_PARAMETER request after DESCRIBE and before SETUP */
                                        if(session->rtsp_info.asset_type == ASSET_TSTV)
                                        {
                                            status=RtspStateMachine(session, EV_STATE_MACHINE_PING);
                                        }
                                        else
                                        {
                                            session->rtsp_info.rtsp_resp_CB((session->session_handle+1),EV_RTSP_CONFIGURE_SESSION,status,NULL);
                                        }
                                        return status;
                                    }
                                    if((session->rtsp_info.rtsp_resp_CB)
                                            && (session->rtsp_info.asset_type == ASSET_TSTV)
                                            && (session->rtsp_info.rpq[entry].command == GET_PARAMETER)
                                            && (session->rtsp_info.state == SM_READY))
                                    {
                                        RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d command = %d status = %d\n",(session->session_handle+1),session->rtsp_info.rpq[entry].command,status ));
                                        session->rtsp_info.rtsp_resp_CB((session->session_handle+1),EV_RTSP_CONFIGURE_SESSION,status,NULL);
                                    }
                                    /*CQ 769887 Removed check for GET_PARAMTER and PING
                                      since callback has to go for those two commands as
                                      well to report the status to VCAL */
                                    else if(session->rtsp_info.rtsp_resp_CB)
                                    {
                                        RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1),session->rtsp_info.rpq[entry].return_event,status ));
                                        session->rtsp_info.rtsp_resp_CB( (session->session_handle + 1),session->rtsp_info.rpq[entry].return_event,status,param);
                                    }

                                    RtspDiscardBackup(session);
                                    if(IsAnyPlayRequestInProgress(session))
                                    {
                                        RtspTakeBackup(session);
                                    }
                                    RtspRemoveRequestFromPlayQueue(session,entry);
                                }
                                else
                                {
                                    if(!IsAnyPlayRequestInProgress(session))
                                    {
                                        RtspRestoreBackup(session);
                                    }
                                    status=RtspHandleResponseError(session,status);
                                    if((status==RTSP_ERR_AUTHORIZATION_FAILED)&&(session->rtsp_info.auth_status==AUTH_INIT))
                                    {
                                        RtspParseCommand(session,server_response_message);
                                        session->rtsp_info.auth_status=AUTH_CHALLENGED;
                                        status=RtspStateMachine(session, EV_STATE_MACHINE_SETUP);
                                        RTSP_DEBUG_TRACE(("\nexiting rtsp handle server message status= %d\n",status));
                                        return status;
                                    }
                                    else
                                    {
                                        if(status==RTSP_ERR_OK&&session->rtsp_info.auth_status==AUTH_CHALLENGE_ACCEPTED)
                                        {
                                            RtspParseCommand(session,server_response_message);
                                            session->rtsp_info.auth_status=AUTH_SUCCESS;
                                            status=RtspStateMachine(session, EV_STATE_MACHINE_SETUP);
                                            RTSP_DEBUG_TRACE(("\nexiting rtsp handle server message status= %d\n",status));
                                            return status;

                                        }
                                        else if((status == RTSP_ERR_SRM_AUTHORIZATION_FAIL) &&
                                                (session->rtsp_info.auth_status==AUTH_SUCCESS))
                                        {
                                            session->rtsp_info.auth_status=AUTH_FAILURE;
                                            if((session->rtsp_info.rtsp_resp_CB))
                                            {
                                                session->rtsp_info.rtsp_resp_CB( (session->session_handle + 1),EV_RTSP_ERR_SRM_AUTHORIZATION_FAIL,status,param);
                                            }
                                            RTSP_DEBUG_TRACE(("\nexiting rtsp handle server message RTSP_ERR_SRM_AUTHORIZATION_FAIL status= %d\n",status));
                                            return status;
                                        }
                                        else
                                        {
                                            if((session->rtsp_info.configuration.sgw_params.is_auth_reqd==_TRUE )&&
                                                    (session->rtsp_info.state==SM_AUTHORISE))
                                            {
                                                /* A condiition apart from the above two .. something gone wrong .. report error */
                                                session->rtsp_info.auth_status=AUTH_FAILURE;
                                                RTSP_DEBUG_TRACE(("\nexiting rtsp handle server message  condiition status= %d\n",status));
                                                if(session->rtsp_info.rtsp_resp_CB)
                                                {
                                                    session->rtsp_info.rtsp_resp_CB( (session->session_handle + 1),EV_RTSP_CLIENT_AUTHORISATION,status,param);
                                                }
                                                return status;
                                            }
                                        }
                                    }
                                    if(session->is_switching)
                                    {
                                        RtspParseCommand(session,server_response_message);
                                        status = RtspStateMachine(session,EV_STATE_MACHINE_ERROR);
                                        status= RtspStateMachine(session,EV_STATE_MACHINE_CONFIGURE);
                                        session->is_switching=0;

                                    }
                                    else
                                    {
                                        if((session->rtsp_info.response_status_code != (uint32_t)RTSP_HEADER_INVALID_RANGE) &&
                                                (session->rtsp_info.response_status_code != (uint32_t)RTSP_METHOD_NOT_VALID ))
                                        {
                                            RtspStateMachine(session, (uint32_t)EV_STATE_MACHINE_ERROR);
                                        }
                                        if((session->rtsp_info.rtsp_resp_CB))
                                        {
                                            RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1),session->rtsp_info.rpq[entry].return_event,status ));
                                            session->rtsp_info.rtsp_resp_CB( (session->session_handle + 1),session->rtsp_info.rpq[entry].return_event,status,param);
                                        }
                                    }
                                    RtspRemoveRequestFromPlayQueue(session,entry);
                                }
                            }
                        }
                    }

                    if(server_resp==ANNOUNCEMENT||server_resp==RESPONSE_AND_ANNOUNCE)        /* if its a announce */
                    {
                        if(command==ANNOUNCE)
                        {
                            ProcessAnnounce(session,server_message);
                            event=RtspConvertAnnounceEventToStateMachineEvent(session);
                            if(event!=EV_STATE_MACHINE_UNKNOWN)
                            {
                                status=RtspStateMachine(session,event);

                                if(event==EV_STATE_MACHINE_END_OF_STREAM)
                                {
                                    if(session->rtsp_info.rtsp_resp_CB)
                                    {
                                        RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1),EV_RTSP_END_OF_STREAM,RTSP_ERR_OK ));
                                        session->rtsp_info.rtsp_resp_CB((session->session_handle+1),EV_RTSP_END_OF_STREAM,RTSP_ERR_OK,NULL);
                                    }
                                    session->rtsp_info.stream_state=STREAM_STOPPED_AT_END;
                                    session->rtsp_info.end_position=RTSP_DONT_CARE;
                                    /* need to reset the scale to 0 on reaching end or begin of file */
                                    session->rtsp_info.scale_num=0;
                                }
                                if(event==EV_STATE_MACHINE_BEGIN_OF_STREAM)
                                {
                                    if(session->rtsp_info.rtsp_resp_CB)
                                    {
                                        RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1),EV_RTSP_BEGIN_OF_STREAM,RTSP_ERR_OK ));
                                        session->rtsp_info.rtsp_resp_CB((session->session_handle+1),EV_RTSP_BEGIN_OF_STREAM,RTSP_ERR_OK,NULL);
                                    }
                                    session->rtsp_info.stream_state=STREAM_STOPPED_AT_BEGIN;
                                    session->rtsp_info.start_position=0;

                                    /* need to reset the scale to 0 on reaching end or begin of file */
                                    session->rtsp_info.scale_num=0;

                                    if( session->rtsp_info.asset_type != ASSET_TSTV )
                                    {
                                        /* EPG will make use of current_play_postion to update the trickplay banner and  it should never be 0 for TSTV
                                           For TSTV current_play_position represents any position in the window and hence it can't be 0 */
                                        session->rtsp_info.current_play_position=0;
                                    }
                                }
                            }
                            else
                            {
                                rtsp_event = RtspConvertAnnounceEventToRtspEvent(session);
                                if(session->rtsp_info.rtsp_resp_CB)
                                {
                                    RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1),rtsp_event,RTSP_ERR_OK ));
                                    session->rtsp_info.rtsp_resp_CB((session->session_handle+1),rtsp_event,RTSP_ERR_OK,NULL);
                                }
                            }

#if 0
                            temp_seq=session->rtsp_info.sequence;
                            session->rtsp_info.sequence=session->rtsp_info.server_sequence;
                            status=SendRTSPCommand(session, ANNOUNCE);
                            session->rtsp_info.sequence=temp_seq;
#endif
                        }
                        if(command==REDIRECT)
                        {
                            /* handling later */
                        }

                    }
                }
                else
                {
                    session->invalid_message_count++;
                    if(session->invalid_message_count==MAX_INVALID_MESSAGES)
                    {
                        RtspSocketClose(socket);
                        session->rtsp_socket_desc=INVALID_SOCKET;
                    }
                }
            }
            else
            {
                if(session->rtsp_info.nat_socket== socket)
                {
                    do
                    {
                        if((status=RtspNATRecieveMessage(socket,server_message)) != RTSP_ERR_OK)
                        {
                            RTSP_DEBUG_TRACE(("\n RtspHandleServerMessage:  RtspNATRecieveMessage - ERROR\n"));
                            break;
                        }

                        if((status = RtspNATParseRTPHeader(session,server_message)) != RTSP_ERR_OK)
                        {
                            RTSP_DEBUG_TRACE(("\n RtspHandleServerMessage:  RtspNATParseRTPHeader - ERROR\n"));
                            break;
                        }

                        if((status = RtspNATParseRTPBody(session,server_message)) != RTSP_ERR_OK)
                        {
                            RTSP_DEBUG_TRACE(("\n RtspHandleServerMessage:  RtspNATParseRTPBody - ERROR\n"));
                            break;
                        }

                        if(!session->rtsp_info.nat_firewall_pinched)
                        {
                            session->rtsp_info.nat_firewall_pinched = _TRUE;

                            if(session->rtsp_info.nat_timer != INVALID_TIMER)
                            {
                                RtspTimerDelete(session->rtsp_info.nat_timer);
                            }

                            RtspUnRegisterSocketCallBack(session->rtsp_info.nat_socket);

                            RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1),EV_RTSP_NAT_TRAVERSAL,RTSP_ERR_OK ));

                            session->rtsp_info.rtsp_resp_CB((session->session_handle+1),EV_RTSP_NAT_TRAVERSAL,RTSP_ERR_OK,NULL);

                            RtspTimerCreate(session->rtsp_info.configuration.nat_traversal.firewall_packet_frequency_max);
                        }
                    }while(_FALSE);

                    if(status != RTSP_ERR_OK)
                    {
                        /* Wrong packet or invalid Data .. what to do
                           Ideally nothing as Timer is running and a new packet will be send*/
                    }
                }
            }

        }

    }
    else
    {
        status=RTSP_ERR_INVALID_SESSION;
        RTSP_DEBUG_ERROR(("\nRtspHandleServerMessage  RTSP_ERR_INVALID_SESSION\n"));
        RtspSocketClose(socket);
    }


    RTSP_DEBUG_TRACE(("\nexiting rtsp handle server message status= %d\n",status));
    return status;

}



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

uint16_t  RtspRegisterResponseCallback(uint32_t  session_handle,RTSP_RESPONSE_CB function_ptr)
{

    RTSP_SESSION * session;
    uint16_t status=(uint16_t)RTSP_ERR_OK;

    RTSP_DEBUG_TRACE(("\nentering rtsp register response callback : session = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle( session_handle);

    if(session!=NULL)
    {
        session->rtsp_info.rtsp_resp_CB=function_ptr;
        RTSP_DEBUG_TRACE(("\nrtsp call back registered =  %d",status));
    }
    else
    {
        status=RTSP_ERR_INVALID_SESSION;
        RTSP_DEBUG_ERROR(("\nRtspRegisterResponseCallback  RTSP_ERR_INVALID_SESSION\n"));
    }

    RTSP_DEBUG_TRACE(("\nexitng rtsp register response callback\n"));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspUnregisterResponseCallback
 *  Description   : This function unregisters the  callback.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RtspUnregisterResponseCallback(uint32_t  session_handle)
{

    RTSP_SESSION * session;
    uint16_t status=(uint16_t)RTSP_ERR_OK;

    RTSP_DEBUG_TRACE(("\nentering rtsp unregister response callback : session = %d\n",session_handle));
    session=(RTSP_SESSION *)RtspGetSessionFromSessionHandle( session_handle);

    if(session!=NULL)
    {
        session->rtsp_info.rtsp_resp_CB=NULL;
        RTSP_DEBUG_TRACE(("\nrtsp call back unregistered=%d",status));
    }
    else
    {
        status=RTSP_ERR_INVALID_SESSION;
        RTSP_DEBUG_ERROR(("\nRtspUnregisterResponseCallback  RTSP_ERR_INVALID_SESSION\n"));
    }

    RTSP_DEBUG_TRACE(("\nexitng rtsp unregister response callback\n"));
    return status;

}



/*******************************************************************************
 *
 *  Function Name : RtspTimerExpired
 *  Description   : This function will be called by application if timer expires.
 *  Parameters    :uint32_t  session_handle: reference to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

uint16_t  RtspTimerExpired(uint32_t timer_id)
{

    RTSP_SESSION * session;
    uint16_t status=(uint16_t)RTSP_ERR_OK;
    uint32_t return_event;
    RTSP_COMMAND command = COMMAND_NONE;

    RTSP_DEBUG_TRACE(("\nentering rtsp Timer Expired : Timer id = %u ",timer_id)); /* ULive01717772 */
    session= (RTSP_SESSION *)RtspGetSessionFromTimerId(timer_id);

    if(session!=NULL)
    {
        RTSP_DEBUG_TRACE(("session=%d",(session->session_handle+1)));
        if(session->rtsp_info.ping_timer_id == timer_id) /* why : because timer id can also be used fpr another events */
        {
            if((session->rtsp_info.state==SM_SETUP )|| (session->rtsp_info.state==SM_RUNNING))
            {
                if(session->rtsp_info.session_id[0]!=0)/*&&(session->session_handle)*/
                {
                    session->rtsp_info.current_return_event = EV_RTSP_GETPARAMETER;
                    /* for kbw, eventis srm needs ping to be sent to keep the session alive, for other clients GET_PARAMETER is sent for same purpose */
                    if((session->rtsp_info.configuration.vsc_params.vendor_type == KBW_HARMONIC_EVENTIS)
                            &&(session->rtsp_info.configuration.dplay.dplay_reqd ==_FALSE))
                    {
                        status = RtspStateMachine(session, (uint32_t)EV_STATE_MACHINE_SRM_PING);/* sends PING cmd to server */
                    }
                    else
                    {
                        status = RtspStateMachine(session, (uint32_t)EV_STATE_MACHINE_PING);/* sends GET_PARAMETER cmd to server */
                    }
                    RTSP_DEBUG_TRACE(("\n Ping Timer\n"));
                }
                session->rtsp_info.ping_timer_id=RtspTimerCreate(((session->rtsp_info.session_timeout-RTSP_TIMEOUT_OFFSET)*1000));
            }
            else
            {
                RtspTimerDelete( timer_id);
                session->rtsp_info.ping_timer_id=INVALID_TIMER;
            }
        }
        else
        {
            if(IsRequestTimerValid(session,timer_id))
            {

                RTSP_DEBUG_TRACE(("\nRequest Time Out Timer\n"));
                if(session->rtsp_info.state==SM_INIT && session->rtsp_info.configuration.ssl==SERVER_LOAD)
                {
                    uint32_t count;
                    RtspGetMinimalLoadServer(session);
                    for(count=0;count<session->rtsp_info.configuration.url_count;count++)
                    {
                        if(session->rtsp_info.server_info[count].test_sock!=INVALID_SOCKET&&session->rtsp_info.server_info[count].test_sock!=session->rtsp_socket_desc)
                        {
                            RtspSocketClose(session->rtsp_info.server_info[count].test_sock);
                            session->rtsp_info.server_info[count].test_sock=INVALID_SOCKET;
                        }
                    }
                    if((session->rtsp_info.rtsp_resp_CB ))
                    {
                        for(count=0;count<session->rtsp_info.configuration.url_count;count++)
                        {
                            if(session->rtsp_info.server_info[count].configured)
                            {
                                break;
                            }
                        }
                        if(count==session->rtsp_info.configuration.url_count)
                        {
                            status=RTSP_ERR_SERVER_ERROR;
                        }
                        RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_CONFIGURE_SESSION,status ));
                        session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_CONFIGURE_SESSION,status,NULL);
                    }
                }
                else
                {
                    uint8_t entry;

                    entry=RtspGetEntryFromPlayQueueByTimerId(session,timer_id);
                    session->rtsp_info.active_rpq_entry=entry;

                    status = RtspStateMachine(session, EV_STATE_MACHINE_REQUEST_TIMER_EXPIRED);

                    return_event = session->rtsp_info.rpq[entry].return_event;
                    /* CQ894810*/
                    command = session->rtsp_info.rpq[entry].command;

                    RtspRemoveRequestFromPlayQueue(session,entry);

                    if(session->rtsp_info.rtsp_resp_CB)
                    {
                        if((session->rtsp_info.auth_status == AUTH_INIT)||
                                (session->rtsp_info.auth_status == AUTH_CHALLENGED)||
                                (session->rtsp_info.auth_status == AUTH_CHALLENGE_ACCEPTED))
                        {
                            status = RTSP_ERR_PROXY_REQUEST_TIMED_OUT;
                            session->rtsp_info.rtsp_resp_CB( (session->session_handle + 1), EV_RTSP_CONFIGURE_SESSION,status,NULL);
                        }
                        /* CQ 1278578 */
                        else if(IsRtspTimerExpiryNotify(command,session))
                        {
                            /* CQ894810 : Sometimes for some reason we might not get the DESCRIBE response in that case
                               we should not notify this to application because DESCRIBE is sent along with PLAY
                               internally by RTSP and the return event might be any play request */

                            status=RTSP_ERR_REQ_TIMED_OUT;
                            session->rtsp_info.rtsp_resp_CB( (session->session_handle + 1),return_event,status,NULL);
                        }
                    }

                }
            }
            else
            {
                if(session->rtsp_info.position_timer_id == timer_id)
                {
                    RTSP_DEBUG_TRACE(("\nPOSITION Timer\n"));
                    if(session->rtsp_info.configuration.pos_up_params.pos_upd_meth==USE_TIMER)
                    {
                        if(session->rtsp_info.stream_state == STREAM_PAUSE)
                        {
                            if( session->rtsp_info.asset_type == ASSET_TSTV )
                            {
                                /* In case of TSTV, position_timer_id should not be stopped */
                                session->rtsp_info.position_timer_id = RtspTimerCreate(session->rtsp_info.configuration.pos_up_params.pos_parameters.timer_resolution);
                            }
                            else
                            {

                                /* Ignore the timer */
                                /* Dont Delete the timer .. The timer may have been already allocated to some other task*/
                                session->rtsp_info.position_timer_id=INVALID_TIMER;
                            }
                        }
                        else
                        {
                            uint32_t scale=0;
                            uint32_t position_update_value = 0;

                            session->rtsp_info.position_timer_id = RtspTimerCreate(session->rtsp_info.configuration.pos_up_params.pos_parameters.timer_resolution);

                            if(session->rtsp_info.scale_num<0)
                            {
                                scale = -(session->rtsp_info.scale_num);
                                if(session->rtsp_info.asset_type ==ASSET_TSTV)
                                {
                                    /* position_update_value will be in seconds for TSTV */
                                    position_update_value = ((scale*1000)/session->rtsp_info.configuration.pos_up_params.pos_parameters.timer_resolution);
                                }
                                else
                                {
                                    position_update_value = ((scale*1000*1000)/session->rtsp_info.configuration.pos_up_params.pos_parameters.timer_resolution);
                                }

                                /* If the current position is less than the scale to be applied then set the current position to 0
                                   so that when fast backward is done continously cyrrent play position does not go into negative
                                   and round over into some junk value */

                                if(session->rtsp_info.current_play_position <  position_update_value)
                                {
                                    session->rtsp_info.current_play_position = 0;
                                }
                                else
                                {
                                    session->rtsp_info.current_play_position-= position_update_value;
                                }
                            }
                            else
                            {
                                if(session->rtsp_info.asset_type == ASSET_TSTV)
                                {
                                    /* position_update_value will be in seconds for TSTV */
                                    position_update_value = ((uint32_t)(session->rtsp_info.scale_num*1000)/session->rtsp_info.configuration.pos_up_params.pos_parameters.timer_resolution);
                                }
                                else
                                {
                                    position_update_value = ((uint32_t)(session->rtsp_info.scale_num*1000*1000)/session->rtsp_info.configuration.pos_up_params.pos_parameters.timer_resolution);
                                }

                                /* If the position update value + current_play position exceeds the max duration of the asset
                                   set the current play position to max duration of the asset */

                                if((RTSP_DONT_CARE != session->rtsp_info.presentationDuration) &&
                                        ((session->rtsp_info.current_play_position + position_update_value) >= session->rtsp_info.presentationDuration))
                                {
                                    session->rtsp_info.current_play_position = session->rtsp_info.presentationDuration;
                                }
                                else
                                {
                                    session->rtsp_info.current_play_position+= position_update_value;
                                }
                            }
                        }
                        /* We need to update the Window start time and end time for TSTV when position timer expires*/
                        if(session->rtsp_info.asset_type == ASSET_TSTV)
                        {
                            session->rtsp_info.tstv_window.window_start_time += (1000)/(session->rtsp_info.configuration.pos_up_params.pos_parameters.timer_resolution);
                            session->rtsp_info.tstv_window.window_end_time += (1000)/(session->rtsp_info.configuration.pos_up_params.pos_parameters.timer_resolution);
                        }
                    }
                }
                else
                {
                    RTSP_DEBUG_TRACE(("\nNAT Timer\n"));

                    if((session->rtsp_info.nat_timer == timer_id) && (session->rtsp_info.configuration.nat_traversal.is_nat_required))
                    {
                        if(session->rtsp_info.nat_packets_send == session->rtsp_info.configuration.nat_traversal.firewall_packet_retries && !session->rtsp_info.nat_firewall_pinched)
                        {
                            RtspStateMachine(session, EV_STATE_MACHINE_NAT_TRAVERSAL);
                        }
                        else
                        {
                            RtspNATSendFirewallPinch(session);

                            if(!session->rtsp_info.nat_firewall_pinched)
                            {
                                session->rtsp_info.nat_timer = RtspTimerCreate(session->rtsp_info.configuration.nat_traversal.firewall_packet_frequency_min);
                            }
                            else
                            {
                                session->rtsp_info.nat_timer = RtspTimerCreate(session->rtsp_info.configuration.nat_traversal.firewall_packet_frequency_max);
                            }

                            session->rtsp_info.nat_packets_send ++;
                        }
                    }
                }

            }
        }
    }
    else
    {
        status=RTSP_ERR_INVALID_SESSION;
        RTSP_DEBUG_ERROR(("\nRtspTimerExpired  RTSP_ERR_INVALID_SESSION\n"));
    }
    RTSP_DEBUG_TRACE(("\nexiting rtsp timer expired status= %d\n",status));
    return status;

}


/* CQ 1278578 */
/*******************************************************************************
 *
 *  Function Name : IsRtspTimerExpiryNotify
 *  Description   : checks whether the timer expiry should be notified to the App.
 *
 *  Parameters    : RTSP_COMMAND command
 *              RTSP_SESSION * session: pointer to the session
 *  Changes       :
 *  Returns       : bool true or false
 *
 ******************************************************************************/
static bool IsRtspTimerExpiryNotify(RTSP_COMMAND command,RTSP_SESSION * session)
{
    bool notify = _TRUE ;

    if(command == DESCRIBE)
    {
        /* In Wenzhou we first send DESCRIBE, in the SM_READY state. If this times out it should be notified. */
        if(SM_READY != session->rtsp_info.state)
        {
            notify = _FALSE ;
        }
    }

    return notify ;
}


/*******************************************************************************
 *
 *  Function Name : IsRequestTimerValid
 *  Description   : checks whether the timer id is valid for the session..
 *
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                      uint32_t timer id
 *  Changes       :
 *  Returns       : bool true or false
 *
 ******************************************************************************/
static bool IsRequestTimerValid(RTSP_SESSION *session,uint32_t timer_id)
{
    if(session!=NULL)
    {
        if(session->rtsp_info.request_timer_id==timer_id)
        {
            return _TRUE;
        }
        else
        {
            uint8_t i=0;
            for(i=0;i<MAX_SIZE_OF_PLAY_QUEUE;i++)
            {
                if(session->rtsp_info.rpq[i].request_timer_id==timer_id)
                {
                    return _TRUE;
                }
            }
        }
    }
    return _FALSE;

}
/*******************************************************************************
 *
 *  Function Name : RtspStateMachine
 *  Description   : This function will handle the the various RTSP Events.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        uint32_t event  : The RTSP events.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/


static uint16_t RtspStateMachine( RTSP_SESSION * session,uint32_t event)
{

    uint16_t status=RTSP_ERR_INVALID_REQUEST;
    uint8_t priority = session->current_server;
    uint8_t count=0;
    rtsp_sockaddr_in sa;
    uint32_t  retries=session->rtsp_info.configuration.retries;
    RTSP_DEBUG_TRACE(("\n entering state machine session_handle = %d event = %d state= %d\n",(session->session_handle+1),event,session->rtsp_info.state));
    if(session->rtsp_info.state==SM_NONE && event==EV_STATE_MACHINE_CREATE) /* first time invoking state machine*/
    {
        status=RtspStateMachineTransition(session,SM_NONE,SM_INIT,event);
    }
    else
    {
        switch (session->rtsp_info.state)
        {
            /****************************************************************************

             **************************  INIT STATE **************************************

             *****************************************************************************/
            case SM_INIT:
                switch(event)
                {
                    case EV_STATE_MACHINE_CONFIGURE:
                        /*Here I have to find the right server using some logic */
                        if(session->rtsp_info.configuration.ssl!=SERVER_PRIORITY)
                        {
                            if(session->rtsp_info.configuration.ssl==SERVER_PING_TIME)
                            {
                                uint32_t min_ttl=RTSP_DONT_CARE;
                                bool ping_flag=_FALSE;
                                for(count=0;count<session->rtsp_info.configuration.url_count;count++)
                                {
                                    status=RtspExtractServerIpAndPortNumber(session,session->rtsp_info.server_info[count].rtsp_url,(uint32_t *) &session->rtsp_info.server_info[count].ip_address,(uint16_t *) &session->rtsp_info.server_info[count].server_port);
                                    if(status==RTSP_ERR_OK)
                                    {
                                        uint32_t pingtime=RTSP_DONT_CARE;
                                        memset(&sa,0,sizeof(rtsp_sockaddr_in));
                                        sa.sin_addr.S_un.S_addr = session->rtsp_info.server_info[count].ip_address;
                                        sa.sin_family = AF_INET;
                                        sa.sin_port = htons(session->rtsp_info.server_info[count].server_port);
                                        status=RtspPingServer(&sa, &session->rtsp_info.server_info[count].ttl,&pingtime);
                                        if((status==RTSP_ERR_OK))
                                        {
                                            if(session->rtsp_info.server_info[count].ttl<min_ttl)
                                            {
                                                session->current_server=count;
                                                min_ttl=session->rtsp_info.server_info[count].ttl;
                                            }
                                            session->rtsp_info.server_info[count].configured=1;
                                            ping_flag=_TRUE;
                                        }
                                    }
                                }
                                if((ping_flag==_TRUE)&&(session->rtsp_info.rtsp_resp_CB ))
                                {
                                    RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_CONFIGURE_SESSION,RTSP_ERR_OK ));
                                    session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_CONFIGURE_SESSION,RTSP_ERR_OK,NULL);
                                }
                            }
                            if(session->rtsp_info.configuration.ssl==SERVER_LOAD)
                            {
                                bool timer_flag=_FALSE;
                                for(count=0;count<session->rtsp_info.configuration.url_count;count++)
                                {
                                    session->rtsp_info.server_info[count].test_sock = RtspSocketCreate(session->rtsp_info.configuration.sock_type);
                                    if(session->rtsp_info.server_info[count].test_sock!= -1)
                                    {
                                        memset(&sa,0,sizeof(rtsp_sockaddr_in));
                                        status=RtspExtractServerIpAndPortNumber(session,session->rtsp_info.server_info[count].rtsp_url,(uint32_t *) &session->rtsp_info.server_info[count].ip_address,(uint16_t *) &session->rtsp_info.server_info[count].server_port);
                                        if(status==RTSP_ERR_OK)
                                        {
                                            sa.sin_addr.S_un.S_addr = session->rtsp_info.server_info[count].ip_address;
                                            sa.sin_family = AF_INET;
                                            sa.sin_port = htons(session->rtsp_info.server_info[count].server_port);
                                            retries=session->rtsp_info.configuration.retries;
                                            if(session->rtsp_info.configuration.sock_type==TCP_TYPE)
                                            {
                                                do
                                                {
                                                    status=RtspSocketConnect(session->rtsp_info.server_info[count].test_sock,&sa,session->rtsp_info.configuration.response_timeout);
                                                    retries--;

                                                }while( (retries>0) && (status == RTSP_ERR_CONNECTION_FAILED || status == RTSP_ERR_SOCKET_ERROR) );
                                            }
                                            else
                                            {
                                                status=RTSP_ERR_OK;
                                            }
                                            if(status==RTSP_ERR_CONNECTION_FAILED)
                                            {
                                                RtspSocketClose(session->rtsp_info.server_info[count].test_sock);
                                                session->rtsp_info.server_info[count].test_sock=-1;
                                            }
                                            else
                                            {
                                                session->current_server=count;
                                                status=RtspCommand(session, DESCRIBE);
                                                if(status==RTSP_ERR_OK)
                                                {
                                                    timer_flag=_TRUE;
                                                }
                                            }
                                        }
                                    }
                                }
                                if(timer_flag)
                                {

                                    session->rtsp_info.request_timer_id=RtspTimerCreate(2000);
                                    status=RTSP_ERR_OK;
                                }
                            }
                        }
                        else
                        {
                            bool priority_flag=_FALSE;
                            do
                            {
                                status=RtspExtractServerIpAndPortNumber(session,session->rtsp_info.server_info[priority].rtsp_url,(uint32_t *) &session->rtsp_info.server_info[priority].ip_address,(uint16_t *) &session->rtsp_info.server_info[priority].server_port);
                                if(status==RTSP_ERR_OK)
                                {
                                    session->rtsp_info.server_info[priority].configured=1;
                                    if(!priority_flag)
                                    {
                                        priority_flag=_TRUE;
                                        session->current_server=priority;
                                    }
                                }
                                priority ++;
                            }while(priority<session->rtsp_info.configuration.url_count);

                            if((priority_flag)&&(session->rtsp_info.rtsp_resp_CB ))
                            {

                                RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_CONFIGURE_SESSION,RTSP_ERR_OK));
                                session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_CONFIGURE_SESSION,RTSP_ERR_OK,NULL);
                            }
                        }
                        break;

                    case EV_STATE_MACHINE_INIT_SERVER_COMMN:
                        if(session->rtsp_info.server_info[session->current_server].configured)
                        {
                            if(session->rtsp_info.configuration.sgw_params.is_auth_reqd==_FALSE ||(session->rtsp_info.configuration.sgw_params.is_auth_reqd==_TRUE && session->rtsp_info.auth_status==AUTH_SUCCESS))
                            {
                                status=RtspStateMachineTransition(session,SM_INIT,SM_READY,event);
                            }

                            else
                            {
                                status=RtspStateMachineTransition(session, session->rtsp_info.state, SM_AUTHORISE, event);
                            }
                        }
                        break;

                    case EV_STATE_MACHINE_STOP:
                        status=RTSP_ERR_INVALID_REQUEST;
                        break;

                    case EV_STATE_MACHINE_DESTROY:
                        session->in_progress=_FALSE;
                        status=RtspStateMachineTransition( session, session->rtsp_info.state , SM_NONE,event);
                        break;

                }
                break;

                /****************************************************************************

                 **************************  AUTHORISING STATE **************************************

                 *****************************************************************************/

            case SM_AUTHORISE:
                switch(event)
                {
                    case EV_STATE_MACHINE_SETUP:

                        if(session->rtsp_info.auth_status==AUTH_NOT_REQUIRED)
                        {
                            status=RtspCommand(session,SETUP);
                            if(status==RTSP_ERR_OK)
                            {
                                session->rtsp_info.auth_status=AUTH_INIT;
                            }
                            else
                            {
                                status=RtspClientAutherisationFinished(session);
                                RtspSocketClose(session->rtsp_socket_desc);
                                status=RtspStateMachineTransition(session, session->rtsp_info.state, SM_INIT, EV_STATE_MACHINE_ERROR);

                            }
                        }

                        if(session->rtsp_info.auth_status==AUTH_CHALLENGED)
                        {
                            status=NDSRtspAuthenticateUser(&session->rtsp_info.auth_data);
                            if(status==RTSP_ERR_OK)
                            {
                                status=RtspCommand(session,SETUP);
                                if(status==RTSP_ERR_OK)
                                {
                                    session->rtsp_info.auth_status=AUTH_CHALLENGE_ACCEPTED;
                                }
                            }
                            if(status!=RTSP_ERR_OK)
                            {
                                status=RtspClientAutherisationFinished(session);
                                RtspSocketClose(session->rtsp_socket_desc);
                                status=RtspStateMachineTransition(session, session->rtsp_info.state, SM_INIT, EV_STATE_MACHINE_ERROR);

                            }

                        }

                        if(session->rtsp_info.auth_status==AUTH_SUCCESS)
                        {
                            status=RtspClientAutherisationFinished(session);
                            RtspSocketClose(session->rtsp_socket_desc);
                            status=RtspStateMachineTransition(session, session->rtsp_info.state, SM_INIT, event);
                        }
                        break;

                    case EV_STATE_MACHINE_ERROR:
                    case EV_STATE_MACHINE_STOP:
                    case EV_STATE_MACHINE_DESTROY:

                        /* Close the socket here first, then call transition to init state */
                        RtspSocketClose(session->rtsp_socket_desc);

                        /* state machine has to be changed to Init first if we are going to destroy the session */
                        status=RtspStateMachineTransition(session, session->rtsp_info.state, SM_INIT, EV_STATE_MACHINE_ERROR);

                        RtspClientAutherisationFinished(session);


                        break;
                }
                break;

                /****************************************************************************

                 **************************  READY STATE **************************************

                 *****************************************************************************/

            case SM_READY:
                switch(event)
                {
                    case EV_STATE_MACHINE_GET_ASSET_INFO:
                        if(session->rtsp_info.configuration.dplay.dplay_reqd==_FALSE)
                        {
                            status=RtspCommand(session,DESCRIBE);
                            if(status!=RTSP_ERR_OK) /* Any error */
                            {
                                RtspStateMachineTransition(session, session->rtsp_info.state,SM_INIT,EV_STATE_MACHINE_ERROR);
                            }
                        }
                        else
                        {
                            status=RTSP_ERR_OK;
                        }
                        break;

                    case EV_STATE_MACHINE_SETUP:
                        status=RtspStateMachineTransition(session, session->rtsp_info.state, SM_SETUP, event);
                        if(status!=RTSP_ERR_OK) /* Any error */
                        {
                            RtspStateMachineTransition(session, session->rtsp_info.state,SM_INIT,EV_STATE_MACHINE_ERROR);
                        }
                        break;

                    case EV_STATE_MACHINE_INIT_SERVER_COMMN:
                        {
                            status = RTSP_ERR_OK;/* Need to have look on this return right value */
                        }
                        break;

                    case EV_STATE_MACHINE_ERROR:
                    case EV_STATE_MACHINE_DESTROY:
                    case EV_STATE_MACHINE_STOP:
                        {
                            status = RtspStateMachineTransition(session, session->rtsp_info.state,SM_INIT,EV_STATE_MACHINE_ERROR);
                        }
                        break;

                    case  EV_STATE_MACHINE_PING:
                        status=RtspCommand(session,GET_PARAMETER);
                        break;

                }
                break;

                /****************************************************************************

                 **************************  SETTING UP STATE **************************************

                 *****************************************************************************/

            case SM_SETUP:
                switch(event)
                {
                    case EV_STATE_MACHINE_PLAY:
                        status=RtspStateMachineTransition( session, session->rtsp_info.state, SM_RUNNING,event);
                        if(status!=RTSP_ERR_OK) /* Any error */
                        {
                            RtspStateMachineTransition(session, session->rtsp_info.state,SM_INIT,EV_STATE_MACHINE_ERROR);
                        }
                        break;

                        /* In TSTV we can send PAUSE after SETUP */
                    case EV_STATE_MACHINE_PAUSE:
                        status=RtspStateMachineTransition( session, session->rtsp_info.state, SM_RUNNING,event);
                        if(status!=RTSP_ERR_OK) /* Any error */
                        {
                            RtspStateMachineTransition(session, session->rtsp_info.state,SM_INIT,EV_STATE_MACHINE_ERROR);
                        }
                        break;

                    case  EV_STATE_MACHINE_PING:
                        status=RtspCommand(session,GET_PARAMETER);
                        break;

                    case  EV_STATE_MACHINE_SRM_PING:
                        status=RtspCommand(session,PING);
                        break;
                    case EV_STATE_MACHINE_STOP:
                        status= RtspStateMachineTransition(session, session->rtsp_info.state,SM_INIT, event);
                        break;

                    case EV_STATE_MACHINE_ERROR:
                        status=RtspStateMachineTransition(session, session->rtsp_info.state,SM_INIT,EV_STATE_MACHINE_ERROR);
                        break;

                    case EV_STATE_MACHINE_REQUEST_TIMER_EXPIRED:
                        if(session->rtsp_info.rpq[session->rtsp_info.active_rpq_entry].command==SETUP)
                        {
                            RtspSocketClose(session->rtsp_socket_desc);
                            RtspStateMachineTransition(session, session->rtsp_info.state, SM_INIT,EV_STATE_MACHINE_REQUEST_TIMER_EXPIRED );
                        }
                        break;

                    case EV_STATE_MACHINE_NAT_TRAVERSAL:
                        if(session->rtsp_info.nat_packets_send == session->rtsp_info.configuration.nat_traversal.firewall_packet_retries)
                        {

                            RtspNATTraversalFinish(session);
                            RTSP_DEBUG_TRACE(("\nrtsp call back : session_handle = %d event = %d status = %d\n",(session->session_handle+1), EV_RTSP_NAT_TRAVERSAL,RTSP_ERR_NAT_TRAVERSAL_FAILED));
                            session->rtsp_info.rtsp_resp_CB((session->session_handle+1),  EV_RTSP_NAT_TRAVERSAL,RTSP_ERR_NAT_TRAVERSAL_FAILED,NULL);

                        }
                        else
                        {

                            session->rtsp_info.nat_socket = RtspNATCreateSocket(session->rtsp_info.configuration.client_details.client_port);
                            if(session->rtsp_info.nat_socket != INVALID_SOCKET)
                            {
                                status = RtspNATSendFirewallPinch(session);
                            }
                        }
                        break;

                }
                break;
                /****************************************************************************

                 **************************  RUNNING STATE **************************************

                 *****************************************************************************/


            case SM_RUNNING:
                switch(event)
                {
                    case EV_STATE_MACHINE_PLAY:
                        status=RtspCommand(session,PLAY);
                        break;

                    case EV_STATE_MACHINE_PAUSE:
                        status=RtspCommand(session,PAUSE);
                        break;

                    case EV_STATE_MACHINE_STOP:
                        status= RtspStateMachineTransition(session, session->rtsp_info.state,SM_INIT, event);
                        break;

                    case  EV_STATE_MACHINE_END_OF_STREAM:
                        if(!IsAnyPlayRequestInProgress(session))
                        {
                            status= RtspStateMachineTransition(session, session->rtsp_info.state,SM_SETUP, event);
                        }
                        else
                        {
                            if(session->rtsp_info.scale_num>=1)
                            {
                                status= RtspStateMachineTransition(session, session->rtsp_info.state,SM_SETUP, event);
                            }
                        }
                        break;

                    case  EV_STATE_MACHINE_BEGIN_OF_STREAM:
                        if(!IsAnyPlayRequestInProgress(session))
                        {
                            status= RtspStateMachineTransition(session, session->rtsp_info.state,SM_SETUP, event);
                        }
                        else
                        {
                            if(session->rtsp_info.scale_num<0)
                            {
                                status= RtspStateMachineTransition(session, session->rtsp_info.state,SM_SETUP, event);
                            }
                        }
                        break;

                    case  EV_STATE_MACHINE_PING:
                        status=RtspCommand(session,GET_PARAMETER);
                        break;

                    case  EV_STATE_MACHINE_SRM_PING:
                        status=RtspCommand(session,PING);
                        break;

                    case EV_STATE_MACHINE_ERROR:

                        if(session->rtsp_socket_desc!=INVALID_SOCKET)
                        {
                            RtspSocketClose(session->rtsp_socket_desc);
                        }

                        RtspStateMachineTransition(session, session->rtsp_info.state,SM_INIT,(uint32_t)EV_STATE_MACHINE_ERROR);

                        break;

                    case EV_STATE_MACHINE_REQUEST_TIMER_EXPIRED:
                        if(session->rtsp_info.rpq[session->rtsp_info.active_rpq_entry].command==PLAY)
                        {
                            RtspStateMachineTransition(session, session->rtsp_info.state, SM_SETUP,EV_STATE_MACHINE_REQUEST_TIMER_EXPIRED );
                        }
                        break;

                }
                break;
            default:
                RTSP_DEBUG_ERROR(("\nUnhandled state :%d\n",session->rtsp_info.state));
                break;

        }
    }
    RTSP_DEBUG_TRACE(("\nexiting state machine status= %d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspStateMachineTransition
 *  Description   : This function will perform the necessary actions while entering / exiting a state.
 *  Parameters    :RTSP_SESSION * session: pointer to the session
 *                        STATE_MACHINE current  : The current state .
 *                        STATE_MACHINE next :   The next state.
 *                        uint32_t event  : The RTSP events.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static uint16_t RtspStateMachineTransition( RTSP_SESSION * session, STATE_MACHINE current , STATE_MACHINE next,uint32_t event)
{

    uint16_t status=(uint16_t)RTSP_ERR_INVALID_REQUEST;
    uint32_t  retries=session->rtsp_info.configuration.retries;
    RTSP_DEBUG_TRACE(("\nentering state machine transition session_handle = %d event = %d current state= %d next state= %d\n",(session->session_handle+1),event,current,next));
    /* Perform exit action from current state if any */

    switch ( current)
    {
        case SM_NONE:
            status=RTSP_ERR_OK;
            break;

        case SM_INIT:
            switch(event)
            {
                case EV_STATE_MACHINE_DESTROY:
                    RtspSessionResetDatastructure(session,_TRUE);
                    break;
            }
            break;

        case SM_AUTHORISE:
            /* No exit action */
            status=RTSP_ERR_OK;
            break;
        case SM_READY:
            switch(event)
            {
                case  EV_STATE_MACHINE_ERROR:
                    if(RtspSocketClose(session->rtsp_socket_desc)==0)
                    {
                        session->rtsp_socket_desc = INVALID_SOCKET;
                        status=RTSP_ERR_OK; /*So that we transit the state*/
                    }
                    break;
            }
            break;

        case SM_SETUP:
            switch(event)
            {
                case EV_STATE_MACHINE_STOP:
                    if(session->rtsp_info.configuration.dplay.dplay_reqd==_FALSE)
                    {
                        status=RtspCommand( session,TEARDOWN);
                    }
                    if((session->rtsp_info.configuration.dplay.dplay_reqd==_TRUE) ||
                            (status != (uint16_t)RTSP_ERR_OK))
                    {
                        RtspSocketClose(session->rtsp_socket_desc);
                        session->rtsp_socket_desc = -1;
                        status = (uint16_t)RTSP_ERR_OK;
                    }
                    RtspTimerDelete(session->rtsp_info.ping_timer_id);
                    session->rtsp_info.ping_timer_id=INVALID_TIMER;
                    break;

                case  EV_STATE_MACHINE_ERROR:
                    if(RtspSocketClose(session->rtsp_socket_desc) ==0)
                    {
                        session->rtsp_socket_desc = INVALID_SOCKET;
                    }
                    status=RTSP_ERR_OK;
                    break;

                case EV_STATE_MACHINE_REQUEST_TIMER_EXPIRED:
                    status=RTSP_ERR_OK;
                    break;
            }
            break;

        case SM_RUNNING:
            switch(event)
            {
                case EV_STATE_MACHINE_STOP:
                    if(session->rtsp_info.configuration.dplay.dplay_reqd==_FALSE)
                    {
                        status=RtspCommand( session,TEARDOWN);
                    }
                    if((session->rtsp_info.configuration.dplay.dplay_reqd==_TRUE) ||
                            (status !=(uint16_t) RTSP_ERR_OK))
                    {
                        RtspSocketClose(session->rtsp_socket_desc);
                        session->rtsp_socket_desc = -1;
                        status = (uint16_t)RTSP_ERR_OK;
                    }
                    RtspTimerDelete(session->rtsp_info.ping_timer_id);
                    session->rtsp_info.ping_timer_id=INVALID_TIMER;
                    break;

                case EV_STATE_MACHINE_ERROR:
                    status=(uint16_t)RTSP_ERR_OK;
                    break;

                default:
                    RtspTimerDelete(session->rtsp_info.position_timer_id);
                    session->rtsp_info.position_timer_id=INVALID_TIMER;
                    break;
            }
            break;
    }

    /* perform Entry action to perform for the new state */
    switch ( next)
    {
        case SM_NONE:
            status=(uint16_t)RTSP_ERR_OK;
            break;

        case SM_INIT:
            switch(event)
            {
                case  EV_STATE_MACHINE_ERROR:
                case  EV_STATE_MACHINE_STOP:
                    if(session->rtsp_info.ping_timer_id>=0)
                    {
                        RtspTimerDelete(session->rtsp_info.ping_timer_id);
                        session->rtsp_info.ping_timer_id=INVALID_TIMER;
                    }
                    if(session->rtsp_info.configuration.nat_traversal.is_nat_required)
                    {
                        RtspNATTraversalFinish(session);
                    }
                    break;
            }
            break;
        case SM_AUTHORISE:
            switch(event)
            {

                case EV_STATE_MACHINE_INIT_SERVER_COMMN:
                    session->rtsp_socket_desc = RtspSocketCreate(session->rtsp_info.configuration.sock_type);
                    if(session->rtsp_socket_desc != INVALID_SOCKET)
                    {
                        if(session->rtsp_info.configuration.sock_type==TCP_TYPE)
                        {
                            rtsp_sockaddr_in sa;
                            memset(&sa,0,sizeof(rtsp_sockaddr_in));
                            sa.sin_addr.S_un.S_addr = session->rtsp_info.server_info[session->current_server].ip_address;
                            sa.sin_family = AF_INET;
                            sa.sin_port = htons(session->rtsp_info.server_info[session->current_server].server_port);
                            do
                            {

                                status=RtspSocketConnect(session->rtsp_socket_desc,&sa,session->rtsp_info.configuration.response_timeout);
                                retries--;
                            }while( (retries>0) && (status == RTSP_ERR_CONNECTION_FAILED || status == RTSP_ERR_SOCKET_ERROR));
                            if(status==RTSP_ERR_CONNECTION_FAILED)
                            {
                                RtspSocketClose( session->rtsp_socket_desc);
                                session->rtsp_socket_desc=INVALID_SOCKET;
                            }
                        }
                        else
                        {
                            status=RTSP_ERR_OK;
                        }
                    }
                    break;


            }
            break;
        case SM_READY:
            do
            {
                if(session->rtsp_info.configuration.ssl==SERVER_LOAD&&session->rtsp_socket_desc!=-1)
                {
                    status=(uint16_t)RTSP_ERR_OK;
                    break;
                }
                session->rtsp_socket_desc = RtspSocketCreate(session->rtsp_info.configuration.sock_type);
                if(session->rtsp_socket_desc != INVALID_SOCKET)
                {
                    if(session->rtsp_info.configuration.sock_type==TCP_TYPE)
                    {
                        rtsp_sockaddr_in sa;
                        memset(&sa,0,sizeof(rtsp_sockaddr_in));
                        sa.sin_addr.S_un.S_addr = session->rtsp_info.server_info[session->current_server].ip_address;
                        sa.sin_family = AF_INET;
                        sa.sin_port = htons(session->rtsp_info.server_info[session->current_server].server_port);
                        do
                        {

                            status=RtspSocketConnect(session->rtsp_socket_desc,&sa,session->rtsp_info.configuration.response_timeout);
                            retries--;
                        }while( (retries>0) && (status == RTSP_ERR_CONNECTION_FAILED || status == RTSP_ERR_SOCKET_ERROR) );
                        if(status==RTSP_ERR_CONNECTION_FAILED)
                        {
                            RtspSocketClose( session->rtsp_socket_desc);
                            session->rtsp_socket_desc=INVALID_SOCKET;
                        }
                    }
                    else
                    {
                        status=(uint16_t)RTSP_ERR_OK;
                    }
                }
                else
                {
                    status = (uint16_t)RTSP_ERR_SOCKET_ERROR;
                }
            }while(status==RTSP_ERR_CONNECTION_FAILED&&RtspSetNextUrl(session)!=RTSP_ERR_INVALID_REQUEST);
            break;

        case SM_SETUP:
            switch(event)
            {
                case  EV_STATE_MACHINE_SETUP:
                    if(session->rtsp_info.configuration.dplay.dplay_reqd==_FALSE)
                    {
                        status=RtspCommand(session,SETUP);
                    }
                    else
                    {
                        memcpy(session->rtsp_info.control_track_url,session->rtsp_info.server_info[session->current_server].rtsp_url,MAX_RTSP_URL_LENGTH);
                        status=(uint16_t)RTSP_ERR_OK;
                    }
                    if(status==RTSP_ERR_OK)
                    {
                        session->rtsp_info.ping_timer_id=RtspTimerCreate((session->rtsp_info.session_timeout)*1000);
                    }
                    break;

                case  EV_STATE_MACHINE_END_OF_STREAM:
                    status=RTSP_ERR_OK;
                    break;

                case  EV_STATE_MACHINE_BEGIN_OF_STREAM:
                    status=RTSP_ERR_OK;
                    break;

                case EV_STATE_MACHINE_REQUEST_TIMER_EXPIRED:
                    /* To be handled later */
                    break;
            }
            break;

        case SM_RUNNING:
            switch(event)
            {
                case  EV_STATE_MACHINE_PAUSE:
                    status = RtspCommand(session,PAUSE);
                    break;

                case EV_STATE_MACHINE_PLAY:
                    status=RtspCommand(session,PLAY);
                    if((session->rtsp_info.presentationDuration == RTSP_DONT_CARE) &&
                            (session->rtsp_info.asset_type != ASSET_TSTV) &&
                            (session->rtsp_info.configuration.vsc_params.vendor_type != SCTV_SEACHANGE) )
                        /* For TSTV we explicitly set the presentation duration as DONT_CARE
                           so no need to send DESCRIBE again */
                    {
                        RtspCommand(session,DESCRIBE);
                    }
                    break;
            }
    }
    /* update the session info regarding new state */
    if(status==(uint16_t)RTSP_ERR_OK)
    {
        session->rtsp_info.state=next;
    }
    RTSP_DEBUG_TRACE(("\n exiting state machine transition  status= %d\n",status));
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspCommand
 *  Description   : This function will initiate the message sending process.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *                        RTSP_COMMAND command : the command to be send.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/


static uint16_t RtspCommand(RTSP_SESSION * session, RTSP_COMMAND command)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;

    if(session->rtsp_socket_desc==INVALID_SOCKET && session->rtsp_info.state !=SM_INIT)
    {
        session->rtsp_socket_desc=RtspSocketCreate(session->rtsp_info.configuration.sock_type);
        if(session->rtsp_socket_desc!=INVALID_SOCKET)
        {
            if(session->rtsp_info.configuration.sock_type==TCP_TYPE)
            {
                rtsp_sockaddr_in sa;
                uint16_t retries=session->rtsp_info.configuration.retries;
                memset(&sa,0,sizeof(rtsp_sockaddr_in));
                sa.sin_addr.S_un.S_addr = session->rtsp_info.server_info[session->current_server].ip_address;
                sa.sin_family = AF_INET;
                sa.sin_port = htons(session->rtsp_info.server_info[session->current_server].server_port);
                do
                {
                    status=RtspSocketConnect(session->rtsp_socket_desc,&sa,session->rtsp_info.configuration.response_timeout);
                    retries--;
                }while( (retries>0) && (status == RTSP_ERR_CONNECTION_FAILED || status == RTSP_ERR_SOCKET_ERROR) );
            }
            else
            {
                status=RTSP_ERR_OK;
            }
        }
        else
        {
            status=RTSP_ERR_SOCKET_ERROR;
        }
    }
    session->rtsp_info.sequence++;
    status = SendRTSPCommand(session, command);
    if(status == RTSP_ERR_OK && session->rtsp_info.state !=SM_INIT)
    {
        session->rtsp_info.last_command=command;
        session->rtsp_info.request_timer_id=RtspTimerCreate((session->rtsp_info.configuration.response_timeout*1000));
        RtspAddRequestToPlayQueue(session);
        session->rtsp_info.request_timer_id=INVALID_TIMER;

    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspHandleResponseError
 *  Description   : This function will handle the response errors.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static uint16_t RtspHandleResponseError(RTSP_SESSION *session,uint16_t status)
{

    switch(session->rtsp_info.response_status_code)
    {
        case RTSP_GONE:
        case RTSP_REQUEST_URI_TOO_LARGE:
        case RTSP_INTERNAL_SERVER_ERROR:
            /* add configuration checking and valid url checks also here */
            if(!(RtspSetNextUrl( session)))
            {
                session->is_switching=1;
            }
            break;
        case RTSP_NOT_FOUND:
            status =(uint16_t)RTSP_ERR_INVALID_ASSET;
            break;

        case RTSP_NOT_ENOUGH_BANDWIDTH:
            status =(uint16_t)RTSP_ERR_NO_BANDWIDH;
            break;

        case RTSP_PARAMETER_NOT_UNDERSTOOD:
            /* ULive01461398 */
            if(session->rtsp_info.configuration.vsc_params.vendor_type != ASTER_TRAXIS_CISCO)
            {
                status=(uint16_t)RTSP_ERR_PARAM_ERROR;
            }
            break;

        case RTSP_INVALID_SERVICE_GROUP:
            status=(uint16_t)RTSP_ERR_INVALID_SERVICE_GROUP;
            break;

        case RTSP_UNAUTHORIZED:
            if((session->rtsp_info.state==SM_AUTHORISE) &&
                    ((session->rtsp_info.auth_status==AUTH_INIT)||
                     (session->rtsp_info.auth_status==AUTH_CHALLENGED)||
                     (session->rtsp_info.auth_status==AUTH_CHALLENGE_ACCEPTED)))
            {
                status=(uint16_t)RTSP_ERR_AUTHORIZATION_FAILED;
            }
            else if(session->rtsp_info.state==SM_AUTHORISE && session->rtsp_info.auth_status == AUTH_SUCCESS)
            {
                status=(uint16_t)RTSP_ERR_SRM_AUTHORIZATION_FAIL;
            }
            else if(session->rtsp_info.configuration.vsc_params.vendor_type==KBW_HARMONIC_EVENTIS)
            {
                status=(uint16_t)RTSP_ERR_SRM_AUTHORIZATION_FAIL;
            }
            else if(session->rtsp_info.configuration.vsc_params.vendor_type==WENZOUH_HUAWEI)
            {
                status=(uint16_t)RTSP_ERR_UNAUTHORIZED;
            }

            break;

        case RTSP_MOVED_PERMENANTLY:
            if(session->rtsp_info.state==SM_AUTHORISE && session->rtsp_info.auth_status==AUTH_CHALLENGE_ACCEPTED)
            {
                status=(uint16_t)RTSP_ERR_OK;
            }
            else
            {
                session->is_switching=1;
            }
            break;
        case RTSP_HEADER_INVALID_RANGE:
            status=(uint16_t)RTSP_ERR_INVALID_RANGE;
            break;
        case RTSP_SERVICE_UNAVAILABLE:
            status = (uint16_t)RTSP_ERR_SERVER_ERROR;
            break;
        default:
            status = (uint16_t)RTSP_ERR_OK;
            break;
    }
    /* CQ899404, error handling for SCTV VOD */
    if(SCTV_SEACHANGE == session->rtsp_info.configuration.vsc_params.vendor_type)
    {
        switch(session->rtsp_info.response_status_code)
        {
            /* ULive01709629 */
            case RTSP_NOT_FOUND:
                status = (uint16_t)RTSP_CLIENT_ERR_ASSET_NOT_FOUND;
                break;
            case RTSP_PARAMETER_NOT_UNDERSTOOD:
                status = (uint16_t)RTSP_CLIENT_ERR_PARAM_NOT_UNDERSTOOD;
                break;
            case RTSP_SESSION_NOT_FOUND:
                status = (uint16_t)RTSP_CLIENT_ERR_INVALID_SESSION;
                break;
            case RTSP_METHOD_NOT_VALID:
                status = (uint16_t)RTSP_CLIENT_ERR_INVALID_METHOD;
                break;
            case RTSP_HEADER_INVALID_RANGE:
                status = (uint16_t)RTSP_CLIENT_ERR_HEADER_INVALID_RANGE;
                break;
            case RTSP_UNSUPPORTED_TRANSPORT:
                status = (uint16_t)RTSP_CLIENT_ERR_UNSUPPORTED_TRANSPORT;
                break;
            case RTSP_INTERNAL_SERVER_ERROR:
                status = (uint16_t)RTSP_SERVER_ERR_INTERNAL_ERROR;
                break;
            case RTSP_SERVICE_UNAVAILABLE:
                status = (uint16_t)RTSP_SERVER_ERR_SERVICE_UNAVAILABLE;
                break;
            case RTSP_VERSION_NOT_SUPPORTED:
                status = (uint16_t)RTSP_SERVER_ERR_VERSION_NOT_SUPPORTED;
                break;

        }
    }

    if((WENZOUH_HUAWEI== session->rtsp_info.configuration.vsc_params.vendor_type)
            &&((uint16_t)RTSP_ERR_OK == status))
    {
        switch(session->rtsp_info.response_status_code)
        {
            /* These are Huawei specific error codes */
            case RTSP_SELF_DEFINED_UNKNOWN_ERROR: /* fall thru */
            case RTSP_SERVER_BUSY:
                status = (uint16_t)RTSP_ERR_SERVER_ERROR;
                break;
            case RTSP_INSUFFICIENT_BANDWIDTH: /* fall thru */
            case RTSP_ACCESSED_BANDWIDTH_INSUFFICIENT:
                status = (uint16_t)RTSP_ERR_NO_BANDWIDH;
                break;
            case RTSP_UNAUTHORIZED_USER:
                status = (uint16_t)RTSP_ERR_UNAUTHORIZED;
                break;
            case RTSP_INSUFFICIENT_PAYMENT:
                status =(uint16_t)RTSP_ERR_PAYMENT_REQUIRED;
                break;
        }
    }
    if(((KBW_HARMONIC_EVENTIS == session->rtsp_info.configuration.vsc_params.vendor_type) ||
                (WENZOUH_HUAWEI == session->rtsp_info.configuration.vsc_params.vendor_type)) &&
            ((uint16_t)RTSP_ERR_OK == status))
    {
        switch(session->rtsp_info.response_status_code)
        {

            /* all 3xx series error codes for redirectional error */
            case RTSP_MULTIPLE_CHOICES: /* fall thru */
            case RTSP_MOVED_TEMPORARILY:  /* fall thru */
            case RTSP_SEE_OTHER: /* fall thru */
            case RTSP_NOT_MODIFIED: /* fall thru */
            case RTSP_USE_PROXY:
                session->is_switching = 1;
                /* status=RTSP_ERR_REDIRECT;*/
                break;

                /* all 4xx series error codes for request error */

                /* below errors grouped as all are errors in the request */

            case RTSP_BAD_REQUEST: /* fall thru */
            case RTSP_NOT_ACCEPTABLE: /* fall thru */
            case RTSP_CONFERENCE_NOT_FOUND: /* fall thru */
            case RTSP_HEADER_FIELD_NOT_VALID: /* fall thru */
            case RTSP_AGGREGATE_OPT_NOT_ALLOWED:
            case RTSP_ONLY_AGGREGATE_OPT_ALLOWED:
                status = (uint16_t)RTSP_ERR_INVALID_REQUEST;
                break;

            case RTSP_PAYMENT_REQUIRED:
                status = (uint16_t)RTSP_ERR_PAYMENT_REQUIRED;
                break;

                /* below errors grouped as all are method related error in the request */

            case RTSP_FORBIDDEN: /* fall thru */
            case RTSP_METHOD_NOT_ALLOWED: /* fall thru */
            case RTSP_METHOD_NOT_VALID:
                status = (uint16_t)RTSP_ERR_NOT_SUPPORTED; /* or RTSP_ERR_INVALID_REQUEST same as 405*/
                break;

            case RTSP_PROXY_AUT_REQUIRED:
                status = (uint16_t)RTSP_ERR_PROXY_UNKNOWN; /* or RTSP_ERR_PROXY_REQUEST_TIMED_OUT or RTSP_ERR_SGW_PROXY_CONNECTION_FAILED*/
                break;
            case RTSP_REQUEST_TIMEOUT:
                status = (uint16_t)RTSP_ERR_REQ_TIMED_OUT;
                break;

                /* below errors grouped as all are parameter related error in the request */

            case RTSP_LENGTH_REQUIRED: /* fall thru */
            case RTSP_PARAMETER_READ_ONLY: /* fall thru */
            case RTSP_REQUEST_ENTITY_TOO_LARGE:
                status = (uint16_t)RTSP_ERR_PARAM_ERROR;/* or RTSP_ERR_INVALID_REQUEST*/
                break;

            case RTSP_PRECONDITION_FAILED:
                status = (uint16_t)RTSP_ERR_PRECONDITION_FAILURE;
                break;
            case RTSP_UNSUPPORTED_MEDIA_TYPE:
                status = (uint16_t)RTSP_ERR_INVALID_ASSET; /* or something else */
                break;

            case RTSP_SESSION_NOT_FOUND:
                status = (uint16_t)RTSP_ERR_INVALID_SESSION;
                break;
            case RTSP_UNSUPPORTED_TRANSPORT:
            case RTSP_DESTINATION_UNREACHABLE:
                status = (uint16_t)RTSP_ERR_SERVER_ERROR;
                break;

                /* all 5xx series error code for unsupported related error */
            case RTSP_NOT_IMPLEMENTED: /* fall thru */
            case RTSP_VERSION_NOT_SUPPORTED: /* fall thru */
            case RTSP_OPTION_NOT_SUPPORTED:
                status = (uint16_t)RTSP_ERR_NOT_SUPPORTED; /* or RTSP_ERR_PARAM_ERROR */
                break;
            case RTSP_BAD_GATEWAY: /* fall thru */
            case RTSP_GATEWAY_TIME_OUT: /* fall thru */
                status = (uint16_t)RTSP_ERR_SERVER_ERROR;
                break;
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : RtspSetNextUrl
 *  Description   : This function will set the next Url from the Url list as active Url.
 *  Parameters    : RTSP_SESSION * session: pointer to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
static uint16_t RtspSetNextUrl(RTSP_SESSION * session)
{

    uint32_t i;
    uint16_t  status=RTSP_ERR_OK;
    switch(session->rtsp_info.configuration.ssl)
    {
        case SERVER_PRIORITY:
            for(i=(session->current_server+1);i<session->rtsp_info.configuration.url_count;i++)
            {
                if(session->rtsp_info.server_info[i].configured)
                {
                    session->current_server=i;
                    break;
                }
            }
            if(i==session->rtsp_info.configuration.url_count)
            {
                status=RTSP_ERR_INVALID_REQUEST;
            }
            break;

        case SERVER_PING_TIME:
            for(i=0;i<session->rtsp_info.configuration.url_count;i++)
            {
                if(i==session->current_server)
                {
                    continue;
                }
                if(session->rtsp_info.server_info[i].configured && session->rtsp_info.server_info[i].ttl>=session->rtsp_info.server_info[session->current_server].ttl)
                {
                    session->current_server=i;
                    break;
                }
            }
            if(i==session->rtsp_info.configuration.url_count)
            {
                status=RTSP_ERR_INVALID_REQUEST;
            }
            break;

        case SERVER_LOAD:
            for(i=0;i<session->rtsp_info.configuration.url_count;i++)
            {
                if(i==session->current_server)
                {
                    continue;
                }
                if(session->rtsp_info.server_info[i].configured && session->rtsp_info.server_info[i].server_load>=session->rtsp_info.server_info[session->current_server].server_load)
                {
                    session->current_server=i;
                    break;
                }
            }
            if(i==session->rtsp_info.configuration.url_count)
            {
                status=RTSP_ERR_INVALID_REQUEST;
            }
            break;

        default:
            status=RTSP_ERR_INVALID_REQUEST;
    }
    return status;

}


/*******************************************************************************
 *
 *  Function Name : RtspExtractServerIpAndPortNumber
 *  Description   : This function will extract ipaddress and port no from Url.
 *  Parameters    : char_t * url : pointer to the Url.
 *                         uint32_t * address : pointer to the address (out )
 *                         uint16_t * port_value : pointer to the port (out)
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
static uint16_t RtspExtractServerIpAndPortNumber(RTSP_SESSION *session,char_t * url, uint32_t * address, uint16_t * port_value)
{

    uint16_t status=(uint16_t)RTSP_ERR_OK;
    char_t *temp1, *temp2;
    char_t ip_address[MAX_RTSP_URL_LENGTH]; /* ULive01298551 */
    char_t server_port[10];
    uint8_t length;
    uint8_t port=0;
    bool is_dns=_FALSE;
    RTSP_DEBUG_TRACE(("\nurl is : %s\n",url) );
    temp1=strstr((const char *)url,(const char *)"rtsp://");
    if(temp1==NULL)
    {
        /*maybe the url is in a different format . so dont worry try to check again */
        temp1=strstr((const char *)url,(const char *)"//");
        if(temp1==NULL)
        {
            /* may be sgw url.potential problem but give a try again handling error in parsin again */
            temp1=url;
        }
        else
        {
            temp1=temp1+( sizeof("//")-1 );
        }

    }
    else
    {
        temp1=temp1+( sizeof("rtsp://")-1 );
    }
    if(temp1!=NULL)
    {


        temp2=strstr((const char *)temp1,(const char *)":");

        if(temp2!=NULL) /*check if port is also specified in url */
        {
            port=1; /* if no port is specified , use default port 554 */
        }
        else
        {
            temp2=strstr((const char *)temp1,(const char *)"/");
            if(temp2==NULL)
            {
                temp2=strstr((const char *)temp1,(const char *)"\0");
                if(temp2==NULL)
                {
                    RTSP_DEBUG_ERROR(("\nRTSP invalid URL\n"));
                    return RTSP_ERR_URL_INVALID;
                }
            }
            else
            {
                *port_value = RTSP_DEFAULT_PORT;
            }
        }


        length=(uint8_t) (temp2-temp1);
        memcpy((void *)ip_address,(const void *)temp1,length);
        ip_address[length]='\0'; /* make it null terminated string */
        *address=RtspInetAton(ip_address);
        if(!*address)
        {
            *address=RtspGetHostByName(ip_address);
            if(*address!=0)
            {
                is_dns=_TRUE;
            }
            else
            {
                RTSP_DEBUG_ERROR(("\nRTSP invalid URL\n"));
                return RTSP_ERR_SERVER_NAME_RES_FAILED;
            }
        }
        if(port)
        {
            temp1=strstr((const char *)temp2,(const char *)"/");
            if(temp1==NULL)
            {
                uint8_t i=0;
                while(*(temp2+i)!='\0')
                {
                    i++;
                }
                temp1=temp2+i;
                if(temp1==NULL)
                {
                    RTSP_DEBUG_ERROR(("\nRTSP invalid URL\n"));
                    return RTSP_ERR_URL_INVALID;
                }
            }


            temp2++;
            length=temp1-temp2;
            memcpy((void *)server_port,(const void *)temp2,length);
            server_port[length]='\0'; /* make it null terminated string */
            *port_value=atoi((const char *)server_port);
        }
        if(is_dns)
        {
            if(session->rtsp_info.configuration.vsc_params.vendor_type==GET_TANDBERG_CISCO || session->rtsp_info.configuration.vsc_params.vendor_type==WENZOUH_HUAWEI)
            {
                char_t buffer[BUFFER_LENGTH];
                memset(buffer,0,BUFFER_LENGTH);
                memset(url,0,MAX_RTSP_URL_LENGTH);
                strcat((char_t *)url,(const char_t *)"rtsp://");
                strcat((char_t *)url,(const char_t *)inet_ntoa(*address));
                sprintf(buffer,":%d",*port_value);
                strcat((char_t *)url,(const char_t *)buffer);
            }
        }
    }
    else
    {
        status=(uint16_t)RTSP_ERR_URL_INVALID;
        RTSP_DEBUG_ERROR(("\nRTSP invalid URL\n"));
    }
    return status;

}

/*******************************************************************************
 *
 *  Function Name : RtspConvertAnnounceEventToStateMachineEvent
 *  Description   : This function will map the announce evnt recieved to the corresponding
 *                        state machine event.
 *  Parameters    :  RTSP_SESSION * session: pointer to the session
 *                           uint32_t event  : The Announce  event.
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static uint32_t RtspConvertAnnounceEventToStateMachineEvent(RTSP_SESSION * session)
{

    STATE_MACHINE_EVENTS sm_event=EV_STATE_MACHINE_UNKNOWN;
    switch(session->rtsp_info.announce_event)
    {
        case ANNOUNCE_EDGE_OF_STREAM:
            if(session->rtsp_info.stream_state ==STREAM_PLAYING || session->rtsp_info.stream_state== STREAM_FAST_FORWARD)
            {
                sm_event=EV_STATE_MACHINE_END_OF_STREAM;
            }
            if(session->rtsp_info.stream_state == STREAM_FAST_BACKWARD)
            {
                sm_event=EV_STATE_MACHINE_BEGIN_OF_STREAM;
            }
            break;
        case ANNOUNCE_BEGIN_OF_STREAM:
            {
                sm_event=EV_STATE_MACHINE_BEGIN_OF_STREAM;
            }
            break;
        case ANNOUNCE_END_OF_STREAM:
            {
                sm_event=EV_STATE_MACHINE_END_OF_STREAM;
            }
        default:
            break;

    }
    return sm_event;

}

/*******************************************************************************
 *
 *  Function Name : RtspConvertAnnounceEventToRtspEvent
 *  Description   : This function will map the announce evnt recieved to the corresponding
 *                        Rtsp  event.
 *  Parameters    :  RTSP_SESSION * session: pointer to the session
 *                           uint32_t event  : The Announce  event.
 *  Changes       :
 *  Returns         : uint32_t    rtsp_event
 *
 ******************************************************************************/

static uint32_t RtspConvertAnnounceEventToRtspEvent(RTSP_SESSION * session)
{
    uint32_t rtsp_event;
    switch(session->rtsp_info.announce_event)
    {
        case ANNOUNCE_TICKET_EXPIRY:
            rtsp_event = EV_RTSP_TICKET_EXPIRED;
            break;

        case ANNOUNCE_SESSION_TERMINATION:
            rtsp_event = EV_RTSP_SESSION_TERMINATED;
            break;

        case ANNOUNCE_SESSION_TERMINATED_HEART_BEAT_MISSED:
            rtsp_event = EV_RTSP_SESSION_TERMINATED_HEART_BEAT_MISSED;
            break;

        case ANNOUNCE_SESSION_TERMINATED_ASSET_DELETED:
            rtsp_event = EV_RTSP_SESSION_TERMINATED_ASSET_DELETED;
            break;

        case ANNOUNCE_SESSION_TERMINATION_RESOURCE_UNAVAILABLE:
            rtsp_event = EV_RTSP_SESSION_TERMINATED_RESOURCE_UNAVAILABLE;
            break;

        case ANNOUNCE_CLIENT_SESSION_TERMINATED:
            rtsp_event = EV_RTSP_CLIENT_SESSION_TERMINATED;
            break;

        case ANNOUNCE_DATA_READ_ERROR:
            rtsp_event = EV_RTSP_DATA_READ_ERROR;
            break;

        case ANNOUNCE_PLAYOUT_STALLED:
            rtsp_event = EV_RTSP_PLAYOUT_STALLED;
            break;

        case ANNOUNCE_PLAYOUT_RESUMED:
            rtsp_event = EV_RTSP_PLAYOUT_RESUMED;
            break;

        case ANNOUNCE_SERVER_ISSUE:
            rtsp_event = EV_RTSP_SERVER_ISSUE;
            break;

        case ANNOUNCE_SERVER_INTERNAL_ISSUE:
            rtsp_event = EV_RTSP_SERVER_INTERNAL_ISSUE;
            break;

        case ANNOUNCE_BANDWIDTH_LIMIT_EXCEEDED:
            rtsp_event = EV_RTSP_BANDWIDTH_LIMIT_EXCEEDED;
            break;

        case ANNOUNCE_SESSION_IN_PROGRESS:
            rtsp_event = EV_RTSP_SESSION_IN_PROGRESS;
            break;

        case ANNOUNCE_DOWNSTREAM_FAILURE:
            rtsp_event = EV_RTSP_DOWNSTREAM_FAILURE;
            break;

        case ANNOUNCE_STREAM_MARKER_MISMATCH:
            rtsp_event = EV_RTSP_STREAM_MARKER_MISMATCH;
            break;

        case ANNOUNCE_ENCRYPTION_ENGINE_FAILURE:
            rtsp_event = EV_RTSP_ENCRYPTION_ENGINE_FAILURE;
            break;

        case ANNOUNCE_STREAM_BANDWIDTH_EXCEEDS:
            rtsp_event = EV_RTSP_STREAM_BANDWIDTH_EXCEEDS;
            break;

        case ANNOUNCE_DOWNSTREAM_DESTINATION_UNREACHABLE:
            rtsp_event = EV_RTSP_DOWNSTREAM_DESTINATION_UNREACHABLE;
            break;

        case ANNOUNCE_COMPONENT_ENCRYPTION_FAILURE:
            rtsp_event = EV_COMPONENT_ENCRYPTION_FAILURE;
            break;

        case ANNOUNCE_ECMG_SESSION_FAILURE:
            rtsp_event = EV_RTSP_ECMG_SESSION_FAILURE;
            break;

        case ANNOUNCE_PLAYOUT_CANCELLED:
            rtsp_event = EV_RTSP_PLAYOUT_CANCELLED;
            break;

        case ANNOUNCE_PLAYOUT_STARTED:
            rtsp_event = EV_RTSP_PLAYOUT_STARTED;
            break;

        case ANNOUNCE_COMPULSORY_QUIT:
            rtsp_event = EV_RTSP_COMPULSORY_QUIT;
            break;

        case ANNOUNCE_LOCATE_AT_CURRENT_LIVE:
            rtsp_event = EV_RTSP_LOCATE_AT_CURRENT_LIVE;
            break;

        case ANNOUNCE_SERVICE_NOT_SUBSCRIBED:
            rtsp_event = EV_RTSP_SERVICE_NOT_SUBSCRIBED;
            break;

        case ANNOUNCE_SESSION_EXPIRED:
            rtsp_event = EV_RTSP_SESSION_EXPIRED;
            break;

        case ANNOUNCE_BAD_FILE:
            rtsp_event = EV_RTSP_BAD_FILE;
            break;

        case ANNOUNCE_MISSING_FILE:
            rtsp_event = EV_RTSP_MISSING_FILE;
            break;

        case ANNOUNCE_INSUFFICIENT_MDS_BANDWIDTH:
            rtsp_event = EV_RTSP_INSUFFICIENT_MDS_BANDWIDTH;
            break;

        case ANNOUNCE_SERVER_RESOURCE_NOT_AVAILABLE:
            rtsp_event = EV_RTSP_SERVER_RESOURCE_NOT_AVAILABLE;
            break;

            /* CQ01258545 when SCTV RestartTV seachange VOD Server playback meets the LIVE point*/
        case ANNOUNCE_REACHED_LIVE:
            rtsp_event = EV_RTSP_REACHED_LIVE;
            break;

        case ANNOUNCE_SERVER_UNKNOWN_ERROR:
            rtsp_event = EV_RTSP_SERVER_UNKNOWN_ERROR;
            break;

        default:
            rtsp_event = EV_RTSP_UNKOWN_ISSUE;
            break;
    }
    return rtsp_event;
}

/*******************************************************************************
 *
 *  Function Name : RtspTakeBackup
 *  Description   : This function will take a backup of rtsp session parameters.
 *  Parameters    :  RTSP_SESSION * session: pointer to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static void RtspTakeBackup(RTSP_SESSION * session)
{

    uint8_t i;

    for(i=0;i<MAX_NO_OF_SESSIONS;i++)
    {
        if(backup[i].is_used==_FALSE)
        {
            backup[i].scale_denom=session->rtsp_info.scale_denom;
            backup[i].scale_num=session->rtsp_info.scale_num;
            backup[i].speed_denom=session->rtsp_info.speed_denom;
            backup[i].speed_num=session->rtsp_info.speed_num;
            backup[i].ssrc=session->rtsp_info.ssrc;
            backup[i].is_used=_TRUE;
            session->rtsp_info.backup_index=i;
            break;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : RtspRestoreBackup
 *  Description   : This function will restore the  backup of rtsp session parameters.
 *  Parameters    :  RTSP_SESSION * session: pointer to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/
static void RtspRestoreBackup(RTSP_SESSION * session)
{

    session->rtsp_info.scale_denom=backup[session->rtsp_info.backup_index].scale_denom;
    session->rtsp_info.scale_num=backup[session->rtsp_info.backup_index].scale_num;
    session->rtsp_info.speed_denom=backup[session->rtsp_info.backup_index].speed_denom;
    session->rtsp_info.speed_num=backup[session->rtsp_info.backup_index].speed_num;
    session->rtsp_info.ssrc=backup[session->rtsp_info.backup_index].ssrc;
    backup[session->rtsp_info.backup_index].is_used=_FALSE;

}

/*******************************************************************************
 *
 *  Function Name : RtspDiscardBackup
 *  Description   : This function will discard the  backup of rtsp session parameters.
 *  Parameters    :  RTSP_SESSION * session: pointer to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static void RtspDiscardBackup(RTSP_SESSION * session)
{

    backup[session->rtsp_info.backup_index].is_used=_FALSE;

}
/*******************************************************************************
 *
 *  Function Name : RtspGetMinimalLoadServer
 *  Description   : This function will internally check all the server data
 *                  and mark current server in rtsp info with the min load server  .
 *  Parameters    :  RTSP_SESSION * session: pointer to the session
 *
 *  Changes       :
 *  Returns       : uint16_t    Status. 0 if OK.
 *
 ******************************************************************************/

static void RtspGetMinimalLoadServer(RTSP_SESSION *session)
{

    uint32_t count=0;
    uint32_t min_sl=RTSP_DONT_CARE;
    for(count=0;count<session->rtsp_info.configuration.url_count;count++)
    {
        if(session->rtsp_info.server_info[count].server_load<min_sl)
        {
            session->current_server=count;
        }
    }

}

/*******************************************************************************
 *
 *  Function Name : RtspInitPlayQueue
 *  Description   : This function will Initialise the play queue with default values.
 *  Parameters    :  RTSP_SESSION * session: pointer to the session
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/

void RtspInitPlayQueue(RTSP_SESSION *session)
{

    if(session!=NULL)
    {
        uint8_t i=0;
        for(i=0;i<MAX_SIZE_OF_PLAY_QUEUE;i++)
        {
            session->rtsp_info.rpq[i].return_event=0;
            session->rtsp_info.rpq[i].request_timer_id=INVALID_TIMER;
            session->rtsp_info.rpq[i].sequence=0;
            session->rtsp_info.rpq[i].command=COMMAND_NONE;
        }
    }

}

/*******************************************************************************
 *
 *  Function Name : RtspAddRequestToPlayQueue
 *  Description   : This function will add an entry to playqueue.
 *  Parameters    :  RTSP_SESSION * session: pointer to the session
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/

static void RtspAddRequestToPlayQueue(RTSP_SESSION *session)
{

    if(session!=NULL)
    {
        /* Find a free slot */
        uint8_t i=0;
        for(i=0;i<MAX_SIZE_OF_PLAY_QUEUE;i++)
        {
            if(!session->rtsp_info.rpq[i].sequence)
            {
                session->rtsp_info.rpq[i].return_event=session->rtsp_info.current_return_event;
                session->rtsp_info.rpq[i].request_timer_id=session->rtsp_info.request_timer_id;
                session->rtsp_info.rpq[i].command=session->rtsp_info.last_command;
                session->rtsp_info.rpq[i].sequence=session->rtsp_info.sequence;
                break;

            }

        }
    }

}

/*******************************************************************************
 *
 *  Function Name : RtspRemoveRequestFromPlayQueue
 *  Description   : This function will add an remove an entry from playqueue.
 *  Parameters    :  RTSP_SESSION * session: pointer to the session.
 *                   sequence: The sequence no of message recieved
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/

static void RtspRemoveRequestFromPlayQueue(RTSP_SESSION *session,uint8_t entry)
{

    if(session!=NULL)
    {
        session->rtsp_info.rpq[entry].return_event=0;
        session->rtsp_info.rpq[entry].request_timer_id=INVALID_TIMER;
        session->rtsp_info.rpq[entry].sequence=0;
        session->rtsp_info.rpq[entry].command=COMMAND_NONE;

    }

}

/*******************************************************************************
 *
 *  Function Name : RtspGetEntryFromPlayQueueBySeq
 *  Description   : This function will afind the entry index for a message by matching seq.
 *  Parameters    :  RTSP_SESSION * session: pointer to the session.
 *                   sequence: The sequence no of message recieved
 *
 *  Changes       :
 *  Returns       : uint8_t index value
 *
 ******************************************************************************/

static uint8_t RtspGetEntryFromPlayQueueBySeq(RTSP_SESSION *session,uint32_t sequence)
{

    uint8_t i=0;
    if(session!=NULL)
    {
        /* Find the  entry slot */
        for(i=0;i<MAX_SIZE_OF_PLAY_QUEUE;i++)
        {
            if(session->rtsp_info.rpq[i].sequence==sequence)
            {
                break;
            }

        }
    }

    return i;

}

/*******************************************************************************
 *
 *  Function Name : RtspGetEntryFromPlayQueueByTimerId
 *  Description   : This function will afind the entry index for a message by matching Timer Id.
 *  Parameters    :  RTSP_SESSION * session: pointer to the session.
 *                   timer: The sequence no of message recieved
 *
 *  Changes       :
 *  Returns       : uint8_t index value
 *
 ******************************************************************************/

static uint8_t RtspGetEntryFromPlayQueueByTimerId(RTSP_SESSION *session,uint32_t timer)
{

    uint8_t i=0;
    if(session!=NULL)
    {
        /* Find the  entry slot */
        for(i=0;i<MAX_SIZE_OF_PLAY_QUEUE;i++)
        {
            if(session->rtsp_info.rpq[i].request_timer_id==timer)
            {
                break;
            }
        }
    }
    return i;

}
/*******************************************************************************
 *
 *  Function Name : IsAnyPlayRequestInProgress
 *  Description   : This function will check if any play request is in progress.
 *  Parameters    :  RTSP_SESSION * session: pointer to the session.
 *
 *
 *  Changes       :
 *  Returns       : bool true false
 *
 ******************************************************************************/
static bool IsAnyPlayRequestInProgress(RTSP_SESSION *session)
{

    uint8_t i=0;
    if(session!=NULL)
    {
        /* Find the  entry slot */
        for(i=0;i<MAX_SIZE_OF_PLAY_QUEUE;i++)
        {
            if(session->rtsp_info.rpq[i].sequence)
            {
                if(session->rtsp_info.rpq[i].command==PLAY || session->rtsp_info.rpq[i].command==PAUSE)
                {
                    return _TRUE;
                }
            }
        }
    }
    return _FALSE;

}

/*******************************************************************************
 *
 *  Function Name : IsPlayQueueEmpty
 *  Description   : This function will check if any request is in progress.
 *  Parameters    :  RTSP_SESSION * session: pointer to the session.
 *
 *
 *  Changes       :
 *  Returns       : bool true false
 *
 ******************************************************************************/
bool IsPlayQueueEmpty(RTSP_SESSION * session)
{
    int8_t i=0;
    if(session!=NULL)
    {
        /* Find the  entry slot */
        for(i=0;i<MAX_SIZE_OF_PLAY_QUEUE;i++)
        {
            if(session->rtsp_info.rpq[i].sequence)
            {
                return _FALSE;
            }
        }
    }
    return _TRUE;

}




