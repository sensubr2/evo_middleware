/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_playback.c
*  Author              :  Srinivas Chandupatla
*  Originated          :  20/09/2008
*
*  Description         :  Implementation of Playback Module
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:   srinivasc  $$Date:   Oct 11 2008 19:09:29  $
*
******************************************************************************/
/*CQ=>ULive00609749 - Clone of 446327 [Handilng runtime errors from MS] Version 1.17*/
/*CQ=>ULive00794383 - Porting Mediashare changes from SHIM MNT v1.48.3 to SHIM Main v1.67*/
/* CQ=> ULive00794529-CLONE of 778267: A change required in the CDI Shim v1.72 */
/*CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.73*/
/*CQ=>ULive00865827-Compiltion warnings seen on DBS platforms v1.78 */
/*CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87*/
/*CQ=>ULive00877590 - Implementing the NonTS playback related changes v1.89*/
/*CQ=>ULive00954450 - Porting the NonTS playback related changes from dev baseline to MainStream v1.95*/
/*CQ=>ULive00899170 - SHIM2.0 changes needed for IP UDP VOD Support in SCTV Project - v2.10 */
/*CQ=>ULive00995382- No AV on IP Services, after getting invalid/Null URL v2.16*/
/*CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53 */
/*CQ=>ULive01256321 - Implementing Getduration SHIM Interface v2.65*/
/*Removing of UDP URL NULL check in case of IP UDP LIVE . i.e UDP to DEMUX MS Xcon type - v2.69 */
/*CQ=>ULive01265629 - Compilation breaks seen on STBS platform v2.70 */
/*CQ=>ULive01268528 - Changes required in SHIM2.0 for supporting Demux Sharing capability - v2.99_CI_227  */
/*CQ=>ULive01476542 - SHIM2.0 changes to support OTT VOD Playback - CI_314*/
/*CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=> ULive01750533-Implement HTTP Smooth Streaming(HSS) feature support CI_387
CQ=>ULive01506568 - Transcoding support in SHIM CI_397
CQ=>ULive01754396-CLONE of 1750465: [OTT DRM] - VOD playback will not resume when tuned back from Live Service. CI_398
CQ=> ULive01916756- Live streaming support for both Gateway server STB and IP Client STB CI_408
CQ=>ULive01940773 -  Using this CQ to support the changes for  SHIM_LIVE_TO_NET_STREAMING CI_451
CQ=>ULive01925091 - Live streaming MS interface updates CI_454
CQ=>ULive02085192 - CLONE of 1954086:[SHIM] API Get Position from position origin CI_467,CI_469
ULIVE02379521-CLONE of 2377580: PDL Playback on MGW Box CI_550
CQ=>ULive02381759-CLONE of 2379268: Requirement to add RB streaming support
CQ=>ULive02392940-Changes for enabling recorded content streaming to CD CI_587
CQ=>ULive02394698-CLONE of 2394461: Transcoding Support for DRM content CI_587
*/

#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stropts.h>
#include <pthread.h>
#include <semaphore.h>
#include <errno.h>
#include <poll.h>
#include <time.h>

#include "type.h"
#include "ucos.h"
#include "hditype.h"
#include "xtvtypes.h"
#include "hdievent.h"
#include "swconfig.h"
#include "drvinit.h"
#include "common.h"
#include "hx_vcr.h"
#include "hdishim_common.h"
#include "ms.h"
#include "shim_ip.h"
#include "shim_mswrapper.h"
#include "shim_debug.h"
#include "hdicore.h"
#include "mdm_device.h"
#include "drvinit.h"
#include "shim_decoder.h"
#include "hdishim_transcoder.h"
#include "shim_muxer.h"


#define MAX_HDI_PLAY_SPEED (120000)
#define MIN_HDI_PLAY_SPEED (-120000)
#define PLAY_GRANULARITY   (100)

#define HTTP_URL "http://"
#define HTTPS_URL  "https://"

#if ( defined(SHIM_IP_UDP_VOD_PLAYBACK) && !defined(SHIM_IP_REFACTORING))
#define MS_XCON_TYPE_UDP_CLIENT MS_XCON_TYPE_IP_CLIENT_VOD
#endif /* defined(SHIM_IP_UDP_VOD_PLAYBACK) && !defined(SHIM_IP_REFACTORING) */


extern SHIM_DECODER_CONTEXT gSHIMDecoderContext[MAX_NUM_LOGICAL_DECODER];

#if defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK) ||  defined(SHIM_IP_UDP_MULTICAST)
HDI_STATUS HDI2MSPMTProcessingComplete(XCONNECTION xconnection);
#endif

#ifdef SHIM_TRANSCODING_FEATURE
extern SHIM_MUXER gMuxer[MAX_NO_MUXER];
extern SHIM_TRANSCODER_INFO   gTransCodeInfo[MAX_NUM_OF_TRANSCODERS];
extern int  SHIM_GetTranscoderNumber(XCONNECTION xconn);
extern HDI_STATUS SHIM_UpdateTrancoderStatus( int Transcoder, TRANSCODING_DEVICES TranscodingDevice,ENCODER_STATES encStates,MUXER_STATES muxerStates );
extern int  SHIM_GetLogicalDecoderFromXconn(XCONNECTION xconn);
extern HDI_STATUS SHIM_DetachMuxerPorts( XCONNECTION xcon, TRANSCODER_STREAM_COMPS streamcomp );
#endif /* SHIM_TRANSCODING_FEATURE */

extern HDI_STATUS COREGetProducerDevInfo(XCONNECTION xconn, PRODUCER_DEV_TYPE *prod_dev_type, PRODUCER_DEV_SUB_TYPE *prod_sub_type);

extern BOOLEAN SHIM_IsLocalPlayback(  XCONNECTION xconn );

extern XCONNECTION SHIM_GetDummyXconnetion ( PRODUCER_DEV_TYPE devtype,DEVICE_NO prod_device,XCONNECTION xconnection );
#ifdef SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES
MemoryFrontEndDevice MemoryFEDevice[SHIM_MAX_MEMORY_FRONT_ENDS];
#endif
extern HDI_STATUS shim_remux_device_open(DEVICE_NO vdemux_id, bool is_remux_reuse);
extern HDI_STATUS shim_remux_prepare(DEVICE_NO vdemux_id);
HDI_STATUS HDISHIM_SetPATPMTHandle(XCONNECTION xconnection);
extern HDI_STATUS HDISHIM_SetFileVirtualBoundary (TAG tag, ULONG start_pos_in_ms, ULONG end_pos_in_ms);
#ifdef SHIM_TRANSCODING_FEATURE
extern HDI_STATUS   HDI2MSSetPATPMTHandle(XCONNECTION xconnection);
#endif /* SHIM_TRANSCODING_FEATURE */
#if (defined SHIM_TRANSCODING_FEATURE) || (defined SHIM_LIVE_TO_NET_STREAMING)
extern HDI_STATUS HDI2MSSendAppInfo(XCONNECTION xconnection, char *app_info, BOOLEAN is_update);
extern HDI_STATUS HDI2MSSetGrowingStatus(XCONNECTION xconnection, BOOLEAN growing_status);
#endif /* SHIM_TRANSCODING_FEATURE */

HDI_STATUS HDIOpenPlayXt(XCONNECTION xconnection, UBYTE *path_p, TAG *tag_p)
{
#ifndef PLAYBACK_SUPPORTED
    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR, "Status  : FEATURE_NOT_IMPLEMENTED - Playback not supported");
    return FEATURE_NOT_IMPLEMENTED;
#else
    HDI_STATUS status = OK;
    SHIM_HDI2MS_OPEN_PARAMS play_open_params;
    DEVICE_NO  device_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d DiskPath = %s ", xconnection, path_p);

    do
    {
        if(XCONNECTION_INVALID == xconnection)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid XConnection !! ");
            status = PARAMETER_ERROR;
            break;
        }

        if(NULL == tag_p)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid Path or Tag !! ");
            status = PARAMETER_ERROR;
            break;
        }

        *tag_p = (TAG)xconnection;

        status = COREResolveXconnectionXt(xconnection, &device_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"***Demux_StartStopVideoElementryFilter: COREResolveXconnectionXt returned %u\n", status);
            return  NOT_OK;
        }

        /* In case of Playback PATH should be mentioned */
        if((PDT_FILE == x_prod_type) && (NULL == path_p))
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid Path or Tag !! ");
            status = PARAMETER_ERROR;
            break;
        }

        /* FELIXJ - FIXME !!! - Need to find the proper place for this call */
        CORESetPlaySpeedLimitsXt(MIN_HDI_PLAY_SPEED, MAX_HDI_PLAY_SPEED, PLAY_GRANULARITY);
        switch(x_prod_type)
        {
            case PDT_FILE:
                play_open_params.conn_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
                play_open_params.open_params.pb_params.disk_path = (char *)path_p;
                break;
#ifdef IP_VOD_SUPPORTED
            case PDT_IPFRONTEND: /* In case of VOD it uses Play sequence where the producer type is different. */
                play_open_params.conn_type = MS_XCON_TYPE_CLIENT_VOD;
                break;
#endif
            default:
                status = NOT_OK;
                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid producer type = %d!!\n",x_prod_type);
                break;
        }
        if (status == OK)
        {
            status = HDI2MSOpenItem(xconnection, play_open_params, NULL);
            if(status != OK)
            {
                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"HDI2MSOpenItem returned NOT_OK - Status = %d !! ", status);
                break;
            }
        }
    }while(FALSE);

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_EXIT,"Status = %d Tag  :%d \n ",status,*tag_p);
    return status;
#endif
}


HDI_STATUS HDISHIM_OpenPlayXt(XCONNECTION xconnection, SHIM_OPEN_PARAMS *params , TAG *tag_p)
{
#ifndef PLAYBACK_SUPPORTED
    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED - Playback not supported");

    return FEATURE_NOT_IMPLEMENTED;
#else
    HDI_STATUS status = NOT_OK;
    SHIM_HDI2MS_OPEN_PARAMS play_open_params;
    DEVICE_NO  device_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
    PRODUCER_DEV_TYPE t_prod_dev_type;
    PRODUCER_DEV_SUB_TYPE t_prod_sub_type = PRODUCER_DEV_SUB_TYPE_UNAVAILABLE;

#ifdef SHIM_CONFIG_REMUX_SHARING_SUPPORT
    BOOLEAN is_remux_opened = FALSE;
#endif /*SHIM_CONFIG_REMUX_SHARING_SUPPORT*/

#if !defined(SHIM_IP_UDP_VOD_PLAYBACK) &&  !defined(SHIM_IP_UDP_MULTICAST)
    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d, params_type = %d, URL = %s \n", xconnection,params->type,params->open_params.http_params.url_path);
#else
    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d, params_type = %d, URL = %s \n", xconnection,params->type,params->open_params.udp_params.url_path);
#endif    /* SHIM_IP_UDP_VOD_PLAYBACK, SHIM_IP_UDP_MULTICAST */
    do
    {
        if(XCONNECTION_INVALID == xconnection)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid XConnection !! ");
            break;
        }

        /* Make sure that the open params are of the type SHIM_PLAYER_TYPE_HTTP/SHIM_PLAYER_TYPE_UDP */
        if ((params->type != SHIM_PLAYER_TYPE_HTTP)
		&& (params->type != SHIM_PLAYER_TYPE_UDP)
		&& (params->type != SHIM_PLAYER_TYPE_DRM_TO_NETWORK)
              && (params->type != SHIM_PLAYER_TYPE_DRM_TO_HDD)
              && (params->type != SHIM_PLAYER_TYPE_EXTERNAL_ENCODING_TO_NETWORK)
              &&(params->type != SHIM_PLAYER_TYPE_CONTENT_TRANSFER)
		&&(params->type != SHIM_PLAYER_TYPE_LIVE_TO_NETWORK)
            &&(params->type != SHIM_PLAYER_TYPE_LIVE_TO_HORIZONTAL_CLIENT)
            &&(params->type != SHIM_PLAYER_TYPE_STREAM_FROM_NETWORK)
            && (params->type != SHIM_PLAYER_TYPE_FROM_HDD)
            &&(params->type != SHIM_PLAYER_TYPE_PLAY_TO_CD)
            &&(params->type != SHIM_PLAYER_TYPE_PLAY_TO_VERTICAL_DEVICE)
            )
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid params passed %u\n", params->type);
            return  NOT_OK;
        }

        status = COREResolveXconnectionXt(xconnection, &device_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned %u\n", status);
            return  NOT_OK;
        }

        if (NULL == tag_p)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid Path or Tag !! ");
            break;
        }

        status = COREGetProducerDevInfo(
                        xconnection,
                        &t_prod_dev_type,
                        &t_prod_sub_type );

        if (OK != status )
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR," xconnection :%d status:%d",xconnection,status);
            break;
        }
        else
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,LOG_DEBUG_MSG," xconnection :%d status:%d t_prod_dev_type:%d t_prod_sub_type:%d",xconnection,status,t_prod_dev_type,t_prod_sub_type);
        }

        /* In case of HTTP Playback url_path should be mentioned */
        if ((PDT_MEMORYFRONTEND == x_prod_type)
            || (params->type == SHIM_PLAYER_TYPE_DRM_TO_NETWORK)
            || (params->type == SHIM_PLAYER_TYPE_DRM_TO_HDD)
            || (params->type == SHIM_PLAYER_TYPE_EXTERNAL_ENCODING_TO_NETWORK)
            ||(params->type == SHIM_PLAYER_TYPE_CONTENT_TRANSFER)
            ||(params->type == SHIM_PLAYER_TYPE_STREAM_FROM_NETWORK))
        {
            if((params->type == SHIM_PLAYER_TYPE_HTTP) && (strlen((char *)params->open_params.http_params.url_path)==0))
            {
                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid URL Path !! ");
                status = PARAMETER_ERROR;
                break;
            }
            else if((params->type == SHIM_PLAYER_TYPE_UDP) && (strlen((char *)params->open_params.udp_params.url_path)==0) && (t_prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE ))
            {
                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid URL Path !! ");
                status = PARAMETER_ERROR;
                break;
            }
            else if((params->type == SHIM_PLAYER_TYPE_DRM_TO_NETWORK) && (strlen((char *)params->open_params.p2ndrm_params.file_name)==0))
            {
                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid URL Path !! ");
                status = PARAMETER_ERROR;
                break;
            }
            else if((params->type == SHIM_PLAYER_TYPE_DRM_TO_HDD) && (strlen((char *)params->open_params.p2hdrm_params.file_name)==0))
            {
                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid URL Path !! ");
                status = PARAMETER_ERROR;
                break;
            }
            else if((params->type == SHIM_PLAYER_TYPE_EXTERNAL_ENCODING_TO_NETWORK) && (strlen((char *)params->open_params.p2next_params.file_name)==0))
            {
                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid URL Path !! ");
                status = PARAMETER_ERROR;
                break;
            }
            else if((params->type == SHIM_PLAYER_TYPE_CONTENT_TRANSFER) && (strlen((char *)params->open_params.ct_params.file_name)==0))
            {
                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid URL Path !! ");
                status = PARAMETER_ERROR;
                break;
            }
            else if((params->type == SHIM_PLAYER_TYPE_STREAM_FROM_NETWORK) && (strlen((char *)params->open_params.streamFromNet_params.gw_service_locator)==0))
            {
                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid URL(gw_service_locator) Path !! ");
                status = PARAMETER_ERROR;
                break;
            }
        }
     else if  (( x_prod_type == PDT_SATFRONTEND
                || x_prod_type == PDT_CABLEFRONTEND
                || x_prod_type == PDT_DTTVFRONTEND)
                && ((params->type == SHIM_PLAYER_TYPE_LIVE_TO_NETWORK)||
                    (params->type == SHIM_PLAYER_TYPE_LIVE_TO_HORIZONTAL_CLIENT)))
    {
        if((params->type == SHIM_PLAYER_TYPE_LIVE_TO_NETWORK)
            && (strlen((char *)params->open_params.live2net_params.unique_device_name)==0))
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid URL(unique_device_name) Path !! ");
            status = PARAMETER_ERROR;
            break;
        }
        else if ((params->type == SHIM_PLAYER_TYPE_LIVE_TO_HORIZONTAL_CLIENT)
        && (strlen((char *)params->open_params.live2_horizontal_client_params.content_url)==0))
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid URL!! ");
            status = PARAMETER_ERROR;
            break;
        }
        }
     /* In case of Playback PATH should be mentioned */
    else if(PDT_FILE == x_prod_type)
    {
        if((params->type == SHIM_PLAYER_TYPE_FROM_HDD)&&(params->open_params.pfromHdd_params.disk_path == NULL))
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid Path or Tag !! ");
            status = PARAMETER_ERROR;
            break;
        }

        if((params->type == SHIM_PLAYER_TYPE_PLAY_TO_CD)&&(strlen((char *)params->open_params.live2_horizontal_client_params.content_url)==0))
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid Path or Tag !! ");
            status = PARAMETER_ERROR;
            break;
        }
    }
        else
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR," Producer Type = %d ", x_prod_type);
        }


        CORESetPlaySpeedLimitsXt(MIN_HDI_PLAY_SPEED, MAX_HDI_PLAY_SPEED, PLAY_GRANULARITY);

           switch(t_prod_sub_type)
           {
#ifdef SHIM_IP_HTTP_TS_PLAYBACK
               case PRODUCER_DEV_SUB_TYPE_TS:
                   play_open_params.conn_type = MS_XCON_TYPE_PLAYBACK_FROM_HORIZONTAL_SERVER; /* SGM: This has to be changed to the new value */
                   play_open_params.open_params.http_params.pUrl_path = (char *) params->open_params.http_params.url_path;
                   play_open_params.open_params.http_params.pParams = (char *)params->open_params.http_params.params;
                   break;
#endif /* SHIM_IP_HTTP_TS_PLAYBACK */
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
               case PRODUCER_DEV_SUB_TYPE_NONTS:
                   play_open_params.conn_type = MS_XCON_TYPE_PLAY_USER_CONTENT;
                   play_open_params.open_params.http_params.is_secure = FALSE;
                   play_open_params.open_params.http_params.pUrl_path = (char *)params ->open_params.http_params.url_path;
                   play_open_params.open_params.http_params.pParams = (char *)params->open_params.http_params.params;
                    play_open_params.open_params.http_params.content_type = params->open_params.http_params.content_type;

               case PRODUCER_DEV_SUB_TYPE_NONTS_SECURE:
                   play_open_params.conn_type = MS_XCON_TYPE_PLAY_USER_CONTENT;
                   play_open_params.open_params.http_params.is_secure = params ->open_params.http_params.is_secure;
                   play_open_params.open_params.http_params.pUrl_path = (char *)params ->open_params.http_params.url_path;
                   play_open_params.open_params.http_params.pParams = (char *)params->open_params.http_params.params;
                   play_open_params.open_params.http_params.content_type = params->open_params.http_params.content_type;
                   break;

               case PRODUCER_DEV_SUB_TYPE_MSS_VOD:
                   play_open_params.conn_type = MS_XCON_TYPE_MS_SMOOTH_STREAMING_VOD;
                   play_open_params.open_params.http_params.pUrl_path = (char *)params ->open_params.http_params.url_path;
                   play_open_params.open_params.http_params.pParams = (char *)params->open_params.http_params.params;
                   break;
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
#ifdef SHIM_IP_OTT_PLAYBACK
               case PRODUCER_DEV_SUB_TYPE_ABR:
                   play_open_params.conn_type = MS_XCON_TYPE_ADAPTIVE_BITRATE_LIVE; /* SGM: This has to be changed to the new value */
                   play_open_params.open_params.http_params.pUrl_path = (char *)params->open_params.http_params.url_path;
                   play_open_params.open_params.http_params.pParams = (char *)params->open_params.http_params.params;
                   break;
#endif /* SHIM_IP_OTT_PLAYBACK */
#ifdef SHIM_IP_OTT_VOD_PLAYBACK
            case PRODUCER_DEV_SUB_TYPE_ABR_VOD:
                play_open_params.conn_type = MS_XCON_TYPE_ADAPTIVE_BITRATE_VOD;
                play_open_params.open_params.http_params.pUrl_path = (char *)params->open_params.http_params.url_path;
                play_open_params.open_params.http_params.pParams = (char *)params->open_params.http_params.params;
                break;
#endif /* SHIM_IP_OTT_VOD_PLAYBACK */
#ifdef SHIM_IP_UDP_VOD_PLAYBACK
               case PRODUCER_DEV_SUB_TYPE_IP_VOD:

                   play_open_params.conn_type = MS_XCON_TYPE_UDP_CLIENT;
                   play_open_params.open_params.udp_params.pUrl_path = (char *)params->open_params.udp_params.url_path;
                   play_open_params.open_params.udp_params.pParams = (char *)params->open_params.udp_params.params;
                   break;
#endif /* SHIM_IP_UDP_VOD_PLAYBACK */

#ifdef SHIM_IP_UDP_MULTICAST
               case PRODUCER_DEV_SUB_TYPE_IP_LIVE:

                   play_open_params.conn_type = MS_XCON_TYPE_UDP_TO_DEMUX;
                   play_open_params.open_params.udp_params.pUrl_path = (char *)params->open_params.udp_params.url_path;
                   play_open_params.open_params.udp_params.pParams = (char *)params->open_params.udp_params.params;
                   xconnection = SHIM_GetDummyXconnetion(x_prod_type,x_prod_dev_no,xconnection);
                   break;
#endif /* SHIM_IP_UDP_MULTICAST */

#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
                      case PRODUCER_DEV_SUB_TYPE_STREAM_FROM_NET:
                     {
                            play_open_params.conn_type = MS_XCON_TYPE_STREAM_FROM_NETWORK;
                            play_open_params.open_params.stream_from_net_params.connection_manager_id = params->open_params.streamFromNet_params.connection_manager_id;
                            play_open_params.open_params.stream_from_net_params.http_request_id  = params->open_params.streamFromNet_params.http_request_id;
                            play_open_params.open_params.stream_from_net_params.gw_service_locator  = params->open_params.streamFromNet_params.gw_service_locator;
                     }
                        break;
#endif

                 case PRODUCER_DEV_SUB_TYPE_UNAVAILABLE:
                 {
                 switch(params->type)
                 {
#ifdef SHIM_TRANSCODING_FEATURE
                      case SHIM_PLAYER_TYPE_DRM_TO_NETWORK:
                     {
                            play_open_params.conn_type = MS_XCON_TYPE_TRANSCODE_PLAYBACK_TO_NET; /* SGM: This has to be changed to the new value */
                            play_open_params.open_params.drm2file_params.file_name = (UBYTE *) params->open_params.p2ndrm_params.file_name;
                            play_open_params.open_params.drm2net_params.client_address = (UBYTE *)params->open_params.p2ndrm_params.client_address;
                            play_open_params.open_params.drm2net_params.content_url = (UBYTE *)params->open_params.p2ndrm_params.content_url;
							play_open_params.open_params.drm2net_params.is_rb		= (BOOLEAN) params->open_params.p2ndrm_params.is_rb;
				if(params->open_params.p2ndrm_params.encryption_type == SHIM_ENCRYPTION_TYPE_DRM)
				{
					play_open_params.open_params.drm2net_params.content_encryption_type  = SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE_DRM;
				}
				else
				{
					play_open_params.open_params.drm2net_params.content_encryption_type  = SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE_CA;
				}
                     }
                        break;

#ifdef SHIM_SYNC_AND_GO_FEATURE
                      case SHIM_PLAYER_TYPE_DRM_TO_HDD:
                     {
                            play_open_params.conn_type = MS_XCON_TYPE_TRANSCODE_TO_DISK; /* SGM: This has to be changed to the new value */
                            play_open_params.open_params.drm2file_params.file_name = (UBYTE *) params->open_params.p2hdrm_params.file_name;

                            if(params->open_params.p2hdrm_params.encryption_type == SHIM_ENCRYPTION_TYPE_DRM)
                            {
	                            play_open_params.open_params.drm2file_params.content_encryption_type  = SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE_DRM;
                            }
                            else
                            {
	                            play_open_params.open_params.drm2file_params.content_encryption_type  = SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE_CA;
                            }
                     }
                        break;
#if 0
                      case SHIM_PLAYER_TYPE_EXTERNAL_ENCODING_TO_NETWORK:
                     {
                            play_open_params.conn_type = MS_XCON_TYPE_TRANSCODE_EXTERNAL_ENCODING; /* SGM: This has to be changed to the new value */
                            play_open_params.open_params.ext_enc_params.file_name = (UBYTE *) params->open_params.p2next_params.file_name;
                     }
                        break;

#endif
                      case SHIM_PLAYER_TYPE_CONTENT_TRANSFER:
                     {
                            play_open_params.conn_type = MS_XCON_TYPE_TRANSFER_TO_NET; /* SGM: This has to be changed to the new value */
                            play_open_params.open_params.cont_trans_params.file_name = (UBYTE *) params->open_params.ct_params.file_name;
                            play_open_params.open_params.cont_trans_params.client_address  = (UBYTE *) params->open_params.ct_params.client_address;
                            play_open_params.open_params.cont_trans_params.content_url  = (UBYTE *) params->open_params.ct_params.content_url;
                     }
                        break;
#endif /* SHIM_SYNC_AND_GO_FEATURE */

#endif /* SHIM_TRANSCODING_FEATURE */

#ifdef SHIM_LIVE_TO_NET_STREAMING
                      case SHIM_PLAYER_TYPE_LIVE_TO_NETWORK:
                     {
                            play_open_params.conn_type = MS_XCON_TYPE_LIVE_TO_NET;
                            play_open_params.open_params.live_to_net_params.connection_manager_id = params->open_params.live2net_params.connection_manager_id;
                            play_open_params.open_params.live_to_net_params.http_request_id  = params->open_params.live2net_params.http_request_id;
                            play_open_params.open_params.live_to_net_params.unique_device_name  = params->open_params.live2net_params.unique_device_name;
                     }
                        break;

                    case SHIM_PLAYER_TYPE_LIVE_TO_HORIZONTAL_CLIENT:
                    {
                        play_open_params.conn_type = MS_XCON_TYPE_LIVE_TO_HORIZONTAL_CLIENT;
                        play_open_params.open_params.live2_horizontal_client_params.client_address = params->open_params.live2_horizontal_client_params.client_address;
                        play_open_params.open_params.live2_horizontal_client_params.content_url  = params->open_params.live2_horizontal_client_params.content_url;
                    }
                    break;

                    case SHIM_PLAYER_TYPE_PLAY_TO_CD:
                    {
                        play_open_params.conn_type = MS_XCON_TYPE_PLAYBACK_TO_CD;
                        play_open_params.open_params.drm2file_params.file_name = (UBYTE *) params->open_params.p2ndrm_params.file_name;
                        play_open_params.open_params.drm2net_params.client_address = (UBYTE *)params->open_params.p2ndrm_params.client_address;
                        play_open_params.open_params.drm2net_params.content_url = (UBYTE *)params->open_params.p2ndrm_params.content_url;
                    }
                    break;

                    case SHIM_PLAYER_TYPE_PLAY_TO_VERTICAL_DEVICE:
                    {
                        play_open_params.conn_type = MS_XCON_TYPE_PLAYBACK_TO_NETWORK;
                        play_open_params.open_params.drm2netv_params.connection_manager_id = params->open_params.p2nvdrm_params.connection_manager_id;
                        play_open_params.open_params.drm2netv_params.http_request_id  = params->open_params.p2nvdrm_params.http_request_id;
                        play_open_params.open_params.drm2netv_params.unique_device_name  = params->open_params.p2nvdrm_params.unique_device_name;
                        play_open_params.open_params.drm2netv_params.file_name= params->open_params.p2nvdrm_params.file_name;
                    }
                    break;

#endif
                    case SHIM_PLAYER_TYPE_FROM_HDD:
                    {
                        play_open_params.conn_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
                        play_open_params.open_params.pb_params.disk_path = (char *)params->open_params.pfromHdd_params.disk_path;

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
                        play_open_params.open_params.pb_params.fusion_vfile_locator = (char *)params->open_params.pfromHdd_params.fusion_vfile_locator;
#endif
                        if(params->open_params.pfromHdd_params.encryption_type == SHIM_ENCRYPTION_TYPE_DRM)
                        {
                            play_open_params.open_params.pb_params.content_encryption_type  = SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE_DRM;
                        }
                        else
                        {
                            play_open_params.open_params.pb_params.content_encryption_type  = SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE_CA;
                        }
                    }
                    break;

               default:
                         PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid SHIM_PLAYER_TYPE = %d!!\n",params->type);
                         status = NOT_OK;
                 }
                   PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH,"producer sub type UNAVAILABLE!!\n",t_prod_sub_type);
                 }
                  break;
               default:
                   PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid producer sub type = %d!!\n",t_prod_sub_type);
                   status = NOT_OK;
                   break;
           }

#ifdef SHIM_LIVE_TO_NET_STREAMING
            if ((params->type == SHIM_PLAYER_TYPE_LIVE_TO_NETWORK)
            || (params->type == SHIM_PLAYER_TYPE_LIVE_TO_HORIZONTAL_CLIENT))
            {

#ifdef SHIM_CONFIG_REMUX_SHARING_SUPPORT
                shim_share_remux_device(device_no, x_cons_type, FALSE, &is_remux_opened);

                if (is_remux_opened == FALSE)
#endif /*SHIM_CONFIG_REMUX_SHARING_SUPPORT*/
            	{
	                /* Perform Opening of remux device. */
	                if((status = shim_remux_device_open(device_no, FALSE))!= NOT_OK)
	                {
	                    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH, "Record device open is successfull");
	                }
	                else
	                {
	                    PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "Record device open not successfull");
		                break;
	                }
            	}

#ifdef SHIM_CONFIG_REMUX_SHARING_SUPPORT
            	else
            	{
            		PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH, "Remux Shared");
            	}
#endif /*SHIM_CONFIG_REMUX_SHARING_SUPPORT*/
            }
#endif /* SHIM_LIVE_TO_NET_STREAMING */

        if ( OK == status  )
        {
            if ((SHIM_PLAYER_TYPE_CONTENT_TRANSFER == params->type)||
                (SHIM_PLAYER_TYPE_LIVE_TO_NETWORK == params->type)||
                (SHIM_PLAYER_TYPE_LIVE_TO_HORIZONTAL_CLIENT == params->type)||
                (SHIM_PLAYER_TYPE_PLAY_TO_VERTICAL_DEVICE == params->type)||
                (SHIM_PLAYER_TYPE_PLAY_TO_CD == params->type))
             {
                 SHIM_HDI2MS_XCONN_DEVICE_INFO xconn_devices_info;

                 xconn_devices_info .consumer = x_cons_dev_no;
                 xconn_devices_info.cons_dev_type =x_cons_type;
                 xconn_devices_info.demux = device_no;
                 xconn_devices_info.prepareItemCount = 1;
                 xconn_devices_info.producer = x_prod_dev_no;
                 xconn_devices_info.prod_dev_type = x_prod_type;

	            status = HDI2MSOpenItem(xconnection, play_open_params, &xconn_devices_info);
	            if(status != OK)
	            {
	                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"HDISHIM_IPOpenPlayXt returned NOT_OK - Status = %d !! ", status);
	                break;
	            }

                 status = HDI2MSPrepareItem(xconnection, xconn_devices_info);
				if(status != OK)
				{
					PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "<critical> HDI2MSPrepareItem failed after HDI2MSOpenItem! Status = %d", status);
					*tag_p = (TAG)xconnection;
					break;
				}

#ifdef SHIM_LIVE_TO_NET_STREAMING
                if ((SHIM_PLAYER_TYPE_LIVE_TO_NETWORK == params->type)||
                    (SHIM_PLAYER_TYPE_LIVE_TO_HORIZONTAL_CLIENT == params->type))
				{

#ifdef SHIM_CONFIG_REMUX_SHARING_SUPPORT
	            	if (is_remux_opened == FALSE)
#endif /*SHIM_CONFIG_REMUX_SHARING_SUPPORT*/

	            	{
						if( (status = shim_remux_prepare(device_no))!= NOT_OK)
						{
							PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_DEBUG_HIGH, "Remux device configure is successfull");
						}
						else
						{
							PVR_DBG(FEATURE_PVR_RECORD,SHIM_LOG_ERROR, "<critical> Remux device configure is not successfull");
							*tag_p = (TAG)xconnection;
							break;
						}
	            	}
				}
#endif /* SHIM_LIVE_TO_NET_STREAMING */
             }
             else
             {
	            status = HDI2MSOpenItem(xconnection, play_open_params, NULL);
	            if(status != OK)
	            {
	                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"HDISHIM_IPOpenPlayXt returned NOT_OK - Status = %d !! ", status);
	                break;
	            }
             }

            *tag_p = (TAG)xconnection;
        }
    }while(FALSE);

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_EXIT," Status = %d Tag  :%d",status,*tag_p);


    return status;
#endif
}

HDI_STATUS HDISHIM_PMTProcessingComplete( XCONNECTION xconnection )
{
#if defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK) || defined(SHIM_IP_UDP_MULTICAST)
   HDI_STATUS hdi_status = NOT_OK;

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_ENTRY,"xconnection = %u ", (XCONNECTION)xconnection);

    if(XCONNECTION_INVALID == xconnection)
    {
       PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid XConnection !! ");
    }
    else
    {
        hdi_status =  HDI2MSPMTProcessingComplete ( xconnection );
        if ( OK != hdi_status )
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Status = %d Tag  :%d",hdi_status);
        }
    }

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_EXIT,"Status = %u ", hdi_status);
    return hdi_status;
#else
    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED - HTTP_TS_PLAYBACK not supported");
    return FEATURE_NOT_SUPPORTED;
#endif /*#if defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK)  || defined(SHIM_IP_UDP_MULTICAST) */
}


HDI_STATUS HDIStartPlayXt(TAG handle)
{
#ifndef PLAYBACK_SUPPORTED
    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Status  : FEATURE_NOT_IMPLEMENTED - Playback not supported");
    return FEATURE_NOT_IMPLEMENTED;
#else
    HDI_STATUS status = OK;
    /* This is done because RUN_ITEM is happening from
        start decoder function. */

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_ENTRY,"Tag = %u ", (XCONNECTION)handle);

    do
    {
        if(NULL == handle)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid TAG supplied !! ");
            break;
        }

        /* MS_PrepareItem() done in HDIDemuxRouteXt()
           Reasoning: Cannot be done in HDIOpenPlayXt(), because TSChannel needs to
                      be open before prepare, as chunk input is opened by MS in PrepareItem.
                      Cannot be done in HDIStartPlayXt() because HDISetConsumerPidsXt()
                      would fail. */

        if ( FALSE == SHIM_IsLocalPlayback( (XCONNECTION)handle ) )
        {
            status = HDI2MSRunItem((XCONNECTION)handle);
            if(status != OK)
            {
                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"HDI2MSRunItem returned NOT_OK - Status = %d !! ", status);
                break;
            }
        }
    }while(FALSE);

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_EXIT,"Status = %d ",status);
    return status;
#endif
}

HDI_STATUS HDISHIM_SetFileVirtualBoundary (TAG tag, ULONG start_pos_in_ms, ULONG end_pos_in_ms)
{
    HDI_STATUS status = NOT_OK;

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d start_pos_in_ms:%d end_pos_in_ms:%d", (XCONNECTION)tag,start_pos_in_ms, end_pos_in_ms);
    do
    {
        if(NULL == tag)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid TAG Supplied !!");
            status = PARAMETER_ERROR;
            break;
        }
#ifdef SHIM_TRANSCODING_FEATURE
        status = HDI2MSSetBoundary((XCONNECTION)tag, start_pos_in_ms, end_pos_in_ms);
#else
    status = FEATURE_NOT_SUPPORTED;
#endif

    }while(FALSE);

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_EXIT,"Status = %d \n",status);

    return status;
}

HDI_STATUS HDISHIM_SendAppInfo(XCONNECTION xconnection, char *app_info, BOOLEAN is_update)
{
    HDI_STATUS status = NOT_OK;

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d app_info = %s is_update = %d", xconnection,app_info,is_update);
#ifdef SHIM_TRANSCODING_FEATURE
    status = HDI2MSSendAppInfo(xconnection, app_info, is_update);
    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_EXIT,"Status = %d \n",status);
#else
    status = FEATURE_NOT_SUPPORTED;
#endif
    return status;
}

HDI_STATUS HDISHIM_SetGrowingStatus(XCONNECTION xconnection, BOOLEAN growing_status)
{
    HDI_STATUS status = NOT_OK;

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d growing_status = %d", xconnection,growing_status);
#ifdef SHIM_TRANSCODING_FEATURE
    status = HDI2MSSetGrowingStatus(xconnection, growing_status);
    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_EXIT,"Status = %d \n",status);
#else
    status = FEATURE_NOT_SUPPORTED;
#endif
    return status;
}


HDI_STATUS HDISetPlaySpeedXt(TAG tag, LONG speed)
{
#ifndef PLAYBACK_SUPPORTED
    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Status  : FEATURE_NOT_IMPLEMENTED - Playback not supported");
    return FEATURE_NOT_IMPLEMENTED;
#else
    HDI_STATUS status = NOT_OK;

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d Speed = %d ", (XCONNECTION)tag, speed);

    do
    {
        if(NULL == tag)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid TAG Supplied !!");
            status = PARAMETER_ERROR;
            break;
        }

        if((speed > MAX_SPEED) || (speed < MIN_SPEED))
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid Speed configuration = %d - Range supported %d - %d \n", speed, MAX_SPEED, MIN_SPEED);
            status = PARAMETER_ERROR;
            break;
        }

        status = HDI2MSSetSpeed((XCONNECTION)tag, speed);
        if((status != OK)
#if ( defined(SHIM_MEMORY_FRONDEND_SUPPORTED) && defined(SHIM_HTTP_ASYNC_INTERFACE_HANDLING) )
        &&(status != ASYNCHRONOUS)
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED, SHIM_HTTP_ASYNC_INTERFACE_HANDLING  */
        )
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"HDI2MSSetSpeed returned NOT_OK - Status = %d !! \n", status);
            break;
        }

    }while(FALSE);

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_EXIT,"Status = %d \n",status);
    return status;
#endif
}

HDI_STATUS HDISetPlayPositionXt(TAG tag, OFFSET_TYPE offset_type, LONG value)
{
#ifndef PLAYBACK_SUPPORTED
    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Status  : FEATURE_NOT_IMPLEMENTED - Playback not supported");
    return FEATURE_NOT_IMPLEMENTED;
#else

    HDI_STATUS status = OK;
    MS_POSITION ms_position;

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d OffType = %d Value = %d", (XCONNECTION)tag, offset_type, value);

    do
    {
        if(NULL == tag)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid TAG Supplied !!");
            status = PARAMETER_ERROR;
            break;
        }

        /* Translate HDI position into MS position*/
        switch(offset_type)
        {
            case FILE_START:
                ms_position.fromWhere = MS_REF_POINT_START;
                break;
            case FILE_CURRENT:
                ms_position.fromWhere = MS_REF_POINT_CURRENT;
                break;
            case FILE_END:
                ms_position.fromWhere = MS_REF_POINT_END;
                break;
            default:
                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid Offset Type.. Type = %d  !! ", offset_type);
                status = PARAMETER_ERROR;
                break;
        }

        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Unable to translate HDI Position to MS position Status = %d !! ", status);
            break;
        }

        ms_position.offset = value;

        status = HDI2MSSetPosition((XCONNECTION)tag, ms_position,TRUE);
        if((status != OK)
#if (defined(SHIM_MEMORY_FRONDEND_SUPPORTED) && defined(SHIM_HTTP_ASYNC_INTERFACE_HANDLING))
        &&(status != ASYNCHRONOUS)
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED, SHIM_HTTP_ASYNC_INTERFACE_HANDLING */
          )
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"HDI2MSSetPosition returned NOT_OK - Status = %d !! ", status);
            break;
        }

    }while(FALSE);

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_EXIT,"Status = %d ", status);
    return status;
#endif
}

/*******************************************************************************
 *
 *  Function Name : HDIGetPlayPositionXt
 *  Description   : HDI call to get the current play position
 *
 *  Parameters    : tag: given before by HDIOpenPlayXt
 *                  *offset_p: OUT
 *  Changes       : none
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/
HDI_STATUS HDIGetPlayPositionXt(TAG tag, ULONG *offset_p)
{
#ifndef PLAYBACK_SUPPORTED
    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Status  : FEATURE_NOT_IMPLEMENTED - Playback not supported");
    return FEATURE_NOT_IMPLEMENTED;
#else
    HDI_STATUS status = NOT_OK;

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d ", (XCONNECTION)tag);

    do
    {
        if((NULL == tag) || (NULL == offset_p))
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid TAG or OFFSET ptr supplied !! ");
            status = PARAMETER_ERROR;
            break;
        }

        status = HDI2MSGetPosition((XCONNECTION)tag, offset_p);
        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"HDI2MSGetPosition returned NOT_OK - Status = %d !! ", status);
            break;
        }
    }while(FALSE);

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_EXIT,"Status = %d ", status);
    return status;
#endif
}


/*******************************************************************************
 *
 *  Function Name : HDIGetDashSegTime
 *  Description   : HDI call to get the current DASH SEGMENT TIMELINE
 *
 *  Parameters    : tag: given before by HDIOpenPlayXt
 *                  *offset_p: OUT
 *  Changes       : none
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/
HDI_STATUS HDISHIM_GetDashSegTime(TAG tag, TTML_Segment_Timeline *seg_timeline)
{
#ifndef PLAYBACK_SUPPORTED
    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Status  : FEATURE_NOT_IMPLEMENTED - Playback not supported");
    return FEATURE_NOT_IMPLEMENTED;
#else
    HDI_STATUS status = NOT_OK;

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d ", (XCONNECTION)tag);

    do
    {
        if((NULL == tag) || (NULL == seg_timeline))
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid TAG or seg ptr supplied !! ");
            status = PARAMETER_ERROR;
            break;
        }

        status = HDI2MSGetDashSegTime((XCONNECTION)tag,seg_timeline);
        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"HDIGetDashSegTime returned NOT_OK - Status = %d !! ", status);
            break;
        }
    }while(FALSE);

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_EXIT,"Status = %d ", status);
    return status;
#endif
}

/*******************************************************************************
 *
 *  Function Name : HDISHIM_GetPlayPosition
 *  Description   :  call to get the current play position
 *
 *  Parameters    : tag: given before by HDIOpenPlayXt
 *                  *offset_p: OUT
 *  Changes       : none
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/
HDI_STATUS HDISHIM_GetPlayPosition(TAG tag, OFFSET_TYPE offset_type,LONG *offset_p)
{
#ifndef PLAYBACK_SUPPORTED
    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Status  : FEATURE_NOT_IMPLEMENTED - Playback not supported");
    return FEATURE_NOT_IMPLEMENTED;
#else
    HDI_STATUS status = OK;
    MS_REF_POINT ref_point;

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d ", (XCONNECTION)tag);

    do
    {
        if((NULL == tag) || (NULL == offset_p))
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid TAG or OFFSET ptr supplied !! ");
            status = PARAMETER_ERROR;
            break;
        }

        switch (offset_type)
        {
            case FILE_START:
                ref_point = MS_REF_POINT_START;
                break;
           case FILE_CURRENT:
                ref_point = MS_REF_POINT_CURRENT;
                break;
           case FILE_END:
                ref_point = MS_REF_POINT_END;
                break;
            default:
                PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid Offset Type.. Type = %d  !! ", offset_type);
                status = PARAMETER_ERROR;
                break;
        }

        if ( OK == status )
        {
           status = HDI2MSGetSignedPlayPositonFromOffset((XCONNECTION)tag, ref_point,offset_p);
           if(status != OK)
           {
               PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"HDI2MSGetPosition returned NOT_OK - Status = %d !! ", status);
               break;
           }
        }
    }while(FALSE);

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_EXIT,"Status = %d ", status);
    return status;
#endif
}

HDI_STATUS HDIStopPlayXt(TAG tag)
{
#ifndef PLAYBACK_SUPPORTED
    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Status  : FEATURE_NOT_IMPLEMENTED - Playback not supported");
    return FEATURE_NOT_IMPLEMENTED;
#else

    HDI_STATUS status = NOT_OK;

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_ENTRY, "XCon = %d ", (XCONNECTION)tag);

    do
    {
        if(NULL == tag)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid TAG supplied !! ");
            status = PARAMETER_ERROR;
            break;
        }
        status = HDI2MSStopItem((XCONNECTION)tag);
        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"HDI2MSGetPosition returned NOT_OK - Status = %d !! ", status);
            break;
        }


    }while(FALSE);

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_EXIT,"OUT - Status = %d ", status);

    return status;
#endif
}


/*******************************************************************************
 *
 *  Function Name : HDISHIMGetDurationXt
 *  Description   : HDI SHIM call to get the current streaming content duration
 *
 *  Parameters    : tag: given before by HDISHIM_OpenPlayXt/HDIOpenPlayXt
 *
 *  Changes       : none
 *  Returns       : OK, NOT_OK,FEATURE_NOT_IMPLEMENTED
 *
 ******************************************************************************/
HDI_STATUS HDISHIMGetDurationXt(TAG tag )
{
#ifndef PLAYBACK_SUPPORTED
    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Status  : FEATURE_NOT_IMPLEMENTED - Playback not supported");
    return FEATURE_NOT_IMPLEMENTED;
#else
    HDI_STATUS status = NOT_OK;

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_ENTRY,"XCon = %d ", (XCONNECTION)tag);

    do
    {
        if(NULL == tag)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"Invalid TAG or OFFSET ptr supplied !! ");
            status = PARAMETER_ERROR;
            break;
        }

        status = HDI2MSGetDuration((XCONNECTION)tag);
        if(status != OK)
        {
            PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_ERROR,"HDI2MSGetPosition returned NOT_OK - Status = %d !! ", status);
            break;
        }
    }while(FALSE);

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_EXIT,"Status = %d ", status);
    return status;
#endif
}


HDI_STATUS HDISHIM_SetPATPMTHandle(XCONNECTION xconnection)
{
   HDI_STATUS  hdi_status = OK;

   PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_ENTRY,"xconnection:%x",xconnection);

#if defined (SHIM_TRANSCODING_FEATURE) || defined (SHIM_LIVE_TO_NET_STREAMING)
   HDI2MSSetPATPMTHandle(xconnection) ;
#endif /* SHIM_TRANSCODING_FEATURE || SHIM_LIVE_TO_NET_STREAMING */

   PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_EXIT,"retval:%d",hdi_status);

   return hdi_status;
}
/* This API is introduced specifically for Netflix/Youtube/Hotstar - User Content based usecases where we
 * need to flush a specific component e.g audio/video from both the MS buffers as well as CDI Buffers
 * An ideal use case would be for Audio Language change in NONTS /Frame injection usecases
 */
HDI_STATUS HDISHIM_TriggerRefreshStream(XCONNECTION xconnection, SHIM_STREAM_TYPE stream_type)
{
    HDI_STATUS hdi_status = NOT_OK;
    MS_COMPONENT_TYPE comp_type = MS_COMPONENT_TYPE_INVALID;

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_ENTRY,"xconnection:%x stream_type:%d",xconnection,stream_type);

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH," HDISHIM_TriggerRefreshStream: xconnection %d stream_type %d\n",xconnection,stream_type);
    switch(stream_type)
    {
        case SHIM_STREAM_TYPE_AUDIO:
            comp_type = MS_COMPONENT_AUDIO;
        break;

        case SHIM_STREAM_TYPE_VIDEO:
            comp_type = MS_COMPONENT_VIDEO;
        break;

        default:
        break;
    }

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH," HDISHIM_TriggerRefreshStream:comp_type %d\n",comp_type);

    if(MS_COMPONENT_TYPE_INVALID != comp_type)
    {
        hdi_status = HDI2MSTriggerRefreshStream(xconnection,comp_type);
    }

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_DEBUG_HIGH," HDISHIM_TriggerRefreshStream:hdi_status %d\n",hdi_status);

    PVR_DBG(FEATURE_PVR_PLAYBACK,SHIM_LOG_INTERFACE_EXIT,"retval:%d",hdi_status);

    return hdi_status;
}

