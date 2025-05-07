/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  VG Session Support
*  File Name           :  svmvgss.c
*  Author              :  Ramesh Arsam
*  Originated          :  3-4-13
*
*  Description         :  Provides utility functions for setting the DRM related info with VG Session
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:     $
******************************************************************************/
#ifdef VG_SESSION_SUPPORT

/* ANSI includes */
#include <assert.h>
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_common.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apievent.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicontext.h"
#include "apiinit.h"
#include "api_cmm.h"

/* Intermodule includes*/
#include "tv_core.h"
#include "coretask.h"
#include "hx_vcr.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "coredbg.h"
#include "private_data.h"
#include "cmi_cmm.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "fro_prod.h"
#include "servctrl.h"
#include "hdwrctrl.h"
#include "compctrl.h"
#include "nwf_prod.h"
#include "svmdrm.h"
#include "svmvgss.h"

#ifdef ENABLE_MEDIA_GATEWAY
#include "network_cons.h"
#endif

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT

void HNSM_GetServiceRefFromGatewayContentURI(UBYTE* gateway_content_uri, SERVICE_REF *serv_ref);
#endif

static void VGSS_SetServiceInfo (SESSION_INFO *session_info, SERVICE_REF service_ref);
static void VGSS_GetXconnExtendedInformation (CORE_CONNECTION *pcc, SESSION_INFO *session_info);
static void VGSS_GetRecordInfo(XCONN_EXT_INFO  *xconn_ext_info, UBYTE *extended_info);
static void VGSS_GetPlaybackInfo(XCONN_EXT_INFO  *xconn_ext_info, UBYTE *extended_info);
static void VGSS_SetSessionInfoParams(DRM_SESSION_INFO *session_params,
                               SESSION_INFO *session_info, BOOLEAN drm_protected);

extern void XCGetServiceRefFromXLocator(const XLOCATOR *src_cfg, SERVICE_REF *new_service_ref);
static void VGSS_SetCASecureID (CORE_CONNECTION *pcc, SESSION_INFO *session_info);
#ifdef ENABLE_SYNC_AND_GO
static void VGSS_SetTranscodeAppendFlag (XCONN_EXT_INFO *xconn_ext_info, SESSION_INFO *session_info);
#endif
/*******************************************************************************
 *
 *  Function Name : VGSS_SetServiceInfo
 *  Description   : sets the service inforamtion in session_info
 *
 *  Parameters    :session_info, service_ref
 *  Changes       : session_info
 *  Returns       : none
 ******************************************************************************/
static void VGSS_SetServiceInfo (SESSION_INFO *session_info, SERVICE_REF service_ref)
{
    if (session_info->sessionType != SESSION_TYPE_DATACAPTURE)
    {
        session_info->service_info.service_id = service_ref.service_id;
        session_info->service_info.original_network_id = service_ref.original_network_id;
        session_info->service_info.transport_stream_id = service_ref.transport_stream_id;
    }
    else
    {
        session_info->service_info.service_id = 0;
        session_info->service_info.original_network_id = 0;
        session_info->service_info.transport_stream_id = 0;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_UpdateXconnInfo
 *  Description   : Updates the xconn_ext_info flags based on the xconn ext type
 *
 *  Parameters    : xcon_ext_type, xconn_ext_info
 *  Changes       : session_info
 *  Returns       : none
 ******************************************************************************/
static void VGSS_UpdateXconnInfo(XCONN_EXT_INFO_TYPE xcon_ext_type,
                                 XCONN_EXT_INFO  *xconn_ext_info)
{
#if defined (ENABLE_SYNC_AND_GO) || defined (ENABLE_CONTENT_STREAMING)
    if (xcon_ext_type == TRANSCODE_EXT_INFO)
    {
        xconn_ext_info->INFO.transcode.trans_info_mask = (XULONG)(TRANSCODE_INFO_TYPE_SOURCE_CONTENT_TYPE \
                                                                  | TRANSCODE_INFO_TYPE_SOURCE_CONTENT_INFO \
                                                                  | TRANSCODE_INFO_TYPE_IS_APPEND);

    }
#endif
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetXconnExtendedInformation
 *  Description      : If the xconection type is RECORD/PLABACK then we need to get more
 *                           information to pass it to VG session.
 *                           For RECORD -
 *                            i. recording is new or getting to appended to existing one
 *                            ii.
 *
 *  Parameters    :session_info
 *  Changes       : session_info
 *  Returns       : none
 ******************************************************************************/
#if  defined (ENABLE_XTV_SUPPORT) || defined (ENABLE_MEDIA_GATEWAY_CLIENT) || defined (ENABLE_MEDIA_GATEWAY)
static void VGSS_GetXconnExtendedInformation (CORE_CONNECTION *pcc,
                                                SESSION_INFO *session_info)
{
    XCONN_EXT_INFO_TYPE xcon_type;
    XCONN_EXT_INFO  xconn_ext_info;
    XUCHAR asset_data[MAX_CA_ASSET_ID_LENGTH] = {0};
    XSTATUS xstatus = X_OK;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_GetXconnExtendedInformation",
                        "xconn: %d xconn_type: %d", pcc->xconnection, pcc->conn_type));


    memset(&xconn_ext_info, 0, sizeof(xconn_ext_info));

    /*Get the extended xconn type based on xconn type*/
    xcon_type = VGSS_GetExtendedXconnType(pcc->conn_type);

    /*Update the xconn_ext_info flags based on the xconn type */
    VGSS_UpdateXconnInfo(xcon_type, &xconn_ext_info);

    /* this memory is needed for asset id of PDL content  */
    xconn_ext_info.INFO.transcode.content_info.asset_id.data = &asset_data;
    xconn_ext_info.INFO.transcode.content_info.asset_id.length = MAX_CA_ASSET_ID_LENGTH;

    /*Get xconn extended info*/
    xstatus = X48_GetXconnExtendedInfo (pcc->xconnection,  xcon_type, &xconn_ext_info);
    if (xstatus == X_OK)
    {
        if (xcon_type == RECORD_EXT_INFO)
        {
            VGSS_GetRecordInfo(&xconn_ext_info, &session_info->flags);

            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_GetXconnExtendedInformation",
                                "Got Information for RECORD is_appended: %d record_con_type: %d" ,
                                 xconn_ext_info.INFO.record.is_appended,
                                 xconn_ext_info.INFO.record.recording_con_type));
        }
        else if (xcon_type == PLAYBACK_EXT_INFO)/*PLAYBACK_EXT_INFO*/
        {
            VGSS_GetPlaybackInfo(&xconn_ext_info, &session_info->flags);
        }
#if defined (ENABLE_SYNC_AND_GO) || defined (ENABLE_CONTENT_STREAMING)
        else if (xcon_type == TRANSCODE_EXT_INFO)
        {
            /* TODO: Need to handle PDL content here */
            switch (xconn_ext_info.INFO.transcode.content_type)
            {
                case CONTENT_TYPE_EBR:
                    session_info->service_info.service_id           = xconn_ext_info.INFO.transcode.content_info.event_ref.service_id;
                    session_info->service_info.original_network_id  = xconn_ext_info.INFO.transcode.content_info.event_ref.original_network_id;
                    break;
            }
#ifdef ENABLE_SYNC_AND_GO
            VGSS_SetTranscodeAppendFlag(&xconn_ext_info, session_info);
#endif

            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_GetXconnExtendedInformation",
                                   "Got Information for PLAYBACK play_content_type: %d",
                                   xconn_ext_info.INFO.playback.playback_content_type));
        }
#endif
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_GetXconnExtendedInformation",
                        "Failed to get Extended Information !!!!!"));
    }
}

#endif/*#if defined (ENABLE_LP64_SUPPORT ) && (defined (ENABLE_XTV_SUPPORT) || (ENABLE_MEDIA_GATEWAY_CLIENT) || (ENABLE_MEDIA_GATEWAY))*/
/*******************************************************************************
 *
 *  Function Name : VGSS_SetCASecureID
 *  Description   : sets the secure session id in the session info
 *
 *  Parameters    : pcc, session_info
 *  Changes       : session_info
 *  Returns       : none
 ******************************************************************************/
static void VGSS_SetCASecureID (CORE_CONNECTION *pcc, SESSION_INFO *session_info)
{
    session_info->secureSessionId.secureSessionIdType  = CA_VG_SESSION_ID_UNDEFINED;

    switch (pcc->conn_type)
    {
#if defined (ENABLE_SYNC_AND_GO) || defined (ENABLE_CONTENT_STREAMING)

        case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:

#ifdef ENABLE_FACTORY_CARD_STREAMING_SUPPORT
            if (CA_IsSAC4ValidationRequired() == FALSE)
            {
                session_info->secureSessionId.secureSessionIdType  = CA_VG_SESSION_ID_TYPE;
                session_info->secureSessionId.secureSessionIdValue.sessionIdTypeVal.sessionIDTypeValue = CA_VG_SESSION_ID_TYPE_DEFAULT;
            }
            else
#endif /* ENABLE_FACTORY_CARD_STREAMING_SUPPORT */
            {
                session_info->secureSessionId.secureSessionIdType  = CA_VG_SESSION_ID_SSID;
                SVM_GetDRMSessionIDByXconnection(
                            pcc->xconnection,
                            &session_info->secureSessionId.secureSessionIdValue.sessionId);
            }
            break;
        case XCONNTYPE_TRANSFER_TO_NETWORK:
            session_info->secureSessionId.secureSessionIdType  = CA_VG_SESSION_ID_SSID;
            SVM_GetDRMSessionIDByXconnection(
                        pcc->xconnection,
                        &session_info->secureSessionId.secureSessionIdValue.sessionId);
            break;
#endif /* ENABLE_CONTENT_STREAMING || ENABLE_SYNC_AND_GO */

        case XCONNTYPE_LIVE_VIEWING:
        case XCONNTYPE_NETWORK_FILE_PLAYBACK:
            session_info->secureSessionId.secureSessionIdType  = CA_VG_SESSION_ID_TYPE;
            session_info->secureSessionId.secureSessionIdValue.sessionIdTypeVal.sessionIDTypeValue = CA_VG_SESSION_ID_TYPE_DEFAULT;
            break;

#ifdef ENABLE_MEDIA_GATEWAY
        case XCONNTYPE_LIVE_TO_VERTICAL_DEVICE:
        case XCONNTYPE_PLAY_TO_VERTICAL_DEVICE:
        {
            session_info->secureSessionId.secureSessionIdType  = CA_VG_SESSION_ID_SSID;
            (void) GetClientVerticalDeviceSAC4SessionId(
                                pcc->xconnection,
                                &session_info->secureSessionId.secureSessionIdValue.sessionId);
        }
        break;

        case XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE:
        case XCONNTYPE_PLAY_DRM_TO_NETWORK:
        {
            session_info->secureSessionId.secureSessionIdType  = CA_VG_SESSION_ID_SSID;
            (void) GetClientHorizontalDeviceSAC4SessionId(
                                pcc->xconnection,
                                &session_info->secureSessionId.secureSessionIdValue.sessionId);
        }
        break;
#endif /* ENABLE_MEDIA_GATEWAY */

        default:
            session_info->secureSessionId.secureSessionIdType  = CA_VG_SESSION_ID_TYPE;
            session_info->secureSessionId.secureSessionIdValue.sessionIdTypeVal.sessionIDTypeValue = CA_VG_SESSION_ID_TYPE_DEFAULT;
            break;
    }
}

#ifdef ENABLE_SYNC_AND_GO
/*******************************************************************************
 *
 *  Function Name : VGSS_SetTranscodeAppendFlag
 *  Description   : sets transcode append flag based on xconnection
 *
 *  Parameters    :xconn_ext_info, session_info
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static void VGSS_SetTranscodeAppendFlag (XCONN_EXT_INFO *xconn_ext_info, SESSION_INFO *session_info)
{
        if(xconn_ext_info->INFO.transcode.is_append == XTRUE)
        {
            session_info->flags |= VGSS_APPEND_RECORDING_FLAG;

            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "VGSS_SetTranscodeAppendFlag",
                              "Transcode Append flag is %u ",
                              xconn_ext_info->INFO.transcode.is_append));
        }
}
#endif
/*******************************************************************************
 *
 *  Function Name : VGSS_GetExtendedXconnType
 *  Description   :
 *
 *  Parameters    :conn_type
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
XCONN_EXT_INFO_TYPE VGSS_GetExtendedXconnType(XCONNTYPE conn_type)
{
    XCONN_EXT_INFO_TYPE xcon_ext_type = RECORD_EXT_INFO;

   XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_GetExtendedXconnType",
                                    "conn_type = %d", conn_type));

    switch(conn_type)
    {
#if defined (ENABLE_SYNC_AND_GO) || defined (ENABLE_CONTENT_STREAMING)
        case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:
        case XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE:
        case XCONNTYPE_TRANSFER_TO_NETWORK:
            xcon_ext_type = TRANSCODE_EXT_INFO;
            break;
#endif
        case XCONNTYPE_PLAYBACK:
            xcon_ext_type = PLAYBACK_EXT_INFO;
            break;

        case XCONNTYPE_SCHEDULED_RECORD:
            xcon_ext_type = RECORD_EXT_INFO;
            break;

#ifdef ENABLE_DRM_ABR
        case XCONNTYPE_NETWORK_FILE_PLAYBACK:
            xcon_ext_type = ABR_VOD_CONFIG_INFO;
            break;
#endif /* ENABLE_DRM_ABR */

        case XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE:
            xcon_ext_type = LIVESTREAMING_IPC_INFO;
            break;

        default:
            /*we need extended info for RECORD and PLAYBACK..so break here...dont proceed..*/
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_GetExtendedXconnType",
                                                "!!Nothing to get"));
            break;
    }

    return xcon_ext_type;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetRecordInfo
 *  Description   :
 *
 *  Parameters    :xconn_ext_info, extended_info
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static void VGSS_GetRecordInfo(XCONN_EXT_INFO  *xconn_ext_info, UBYTE *extended_info)
{
    if((xconn_ext_info != NULL) && (extended_info != NULL))
    {
        if (xconn_ext_info->INFO.record.is_appended == (XBOOL)TRUE)
        {
            *extended_info |= VGSS_APPEND_RECORDING_FLAG;
        }

        /* REC is for Revier Buffer (RB) */
        if (xconn_ext_info->INFO.record.recording_con_type == CONTENT_TYPE_RB)
        {
            *extended_info |= VGSS_REVIEW_BUFFER_RECORDING_FLAG;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetPlaybackInfo
 *  Description   : Builds the required session information to be sent to casm
 *
 *  Parameters    :xconn_ext_info, extended_info
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static void VGSS_GetPlaybackInfo(XCONN_EXT_INFO  *xconn_ext_info, UBYTE *extended_info)
{
    if((xconn_ext_info != NULL) && (extended_info != NULL))
    {
        /* check playback is for timebased recording or event based recording.. 1= TBR...0 = EBR...*/
        if ((xconn_ext_info->INFO.playback.playback_content_type == CONTENT_TYPE_TBR))
        {
            *extended_info |= VGSS_APPEND_RECORDING_FLAG;
        }

        /* check playback is from RB or persistent storage ....
        if playback is from Review Buffer then 1st bit used to set  TBR/EBR will be ignored to see PB is EBR or TBR....*/
        if (xconn_ext_info->INFO.playback.playback_content_type == CONTENT_TYPE_RB)
        {
            *extended_info |= VGSS_REVIEW_BUFFER_RECORDING_FLAG;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetSessionTypeByXconnectionType
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :   VG_SESSION_TYPE
 ******************************************************************************/
VG_SESSION_TYPE VGSS_GetSessionTypeByXconnectionType (XCONNTYPE xconn_type,
                                                                     BOOLEAN ott_service,
                                                                     BOOLEAN drm_protected)
{
    VG_SESSION_TYPE session_type = SESSION_TYPE_UNDEFINED;

    switch (xconn_type)
    {
        case XCONNTYPE_LIVE_VIEWING:
        {
            /* ULive01939462 */
            if (TRUE == ott_service)
            {
                if (drm_protected == TRUE)
                {
                    session_type = SESSION_TYPE_OTT_DRM_LIVE;
                }
                else
                {
                    session_type = SESSION_TYPE_OTT_CLEAR_LIVE;
                }
            }
            else
            {
                session_type = SESSION_TYPE_CA_LIVE; /* CA Live or Clear Live - handled by VGV */
            }
        }
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_GetSessionTypeByXconnectionType",
                       "XCONNTYPE_LIVE_VIEWING ott_service = %d drm_protected = %d session_type = %d",
                       ott_service, drm_protected, session_type));
        break;

        case XCONNTYPE_SCHEDULED_RECORD:
            if(drm_protected == TRUE)
            {
                session_type = SESSION_TYPE_DRM_RECORD;
            }
            else
            {
                session_type = SESSION_TYPE_RECORD;
            }
        break;

        case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:
            session_type = SESSION_TYPE_PLAYBACK_EXPORT;
        break;

        case XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE:
            if(drm_protected == TRUE)
            {
                session_type = SESSION_TYPE_DRM_TRANSCODE;
            }
            else
            {
                session_type = SESSION_TYPE_TRANSCODE;
            }

        break;

        case XCONNTYPE_TRANSFER_TO_NETWORK:
            session_type = SESSION_TYPE_TRANSCODE_EXPORT;
        break;

        case XCONNTYPE_PLAYBACK:
            if(drm_protected == TRUE)
            {
                session_type = SESSION_TYPE_DRM_PLAYBACK;
            }
            else
            {
                session_type = SESSION_TYPE_PLAYBACK;
            }
        break;

        case XCONNTYPE_NULL_CONSUMER:
            session_type = SESSION_TYPE_DATACAPTURE;
        break;

        case XCONNTYPE_NETWORK_FILE_PLAYBACK:
            session_type = SESSION_TYPE_VOD;
        break;

        case XCONNTYPE_LIVE_TO_VERTICAL_DEVICE:
            session_type = SESSION_TYPE_LIVE_EXPORT;
        break;

        case XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE:
            /* currently setting to SESSION_TYPE_LIVE_EXPORT as we are doing only FTA */
            session_type = SESSION_TYPE_LIVE_EXPORT;
        break;

        case XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE:
            session_type = SESSION_TYPE_IMPORT;
        break;

        case XCONNTYPE_PLAY_DRM_TO_NETWORK:
        case XCONNTYPE_PLAY_TO_VERTICAL_DEVICE:

            session_type = SESSION_TYPE_PLAYBACK_EXPORT;
        break;


        default:
        break;
    }
    return session_type;
}


/*******************************************************************************
 *
 *  Function Name : VGSS_SetSessionInfoParams
 *  Description   : sets the required parameters to session information to be sent to casm
 *
 *  Parameters    :session_params
 *                 session_info
 *                 drm_protected
 *
 *  Changes       : session_info
 *  Returns       : STATUS
 ******************************************************************************/
void VGSS_SetSessionInfoParams(DRM_SESSION_INFO *session_params,
                               SESSION_INFO *session_info,
                               BOOLEAN drm_protected)
{
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_SetSessionInfoParams",
                   "drm_protected = %d", drm_protected));

    if (session_info != NULL)
    {
        if ((session_params != NULL) && (drm_protected == TRUE))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_SetSessionInfoParams", "params copied"));
            session_info->drm_session_info.assetId_tag = session_params->assetId_tag;
            session_info->drm_session_info.drm_token_tag = session_params->drm_token_tag;
            session_info->drm_session_info.assetId_len = session_params->assetId_len;
            session_info->drm_session_info.drm_token_len = session_params->drm_token_len;
            session_info->drm_session_info.drm_protected = TRUE;
            session_info->drm_session_info.drm_protection_type = session_params->drm_protection_type;
            session_info->drm_session_info.is_abr_session_man_enabled = session_params->is_abr_session_man_enabled;
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_SetSessionInfoParams", "NULL copied"));
            session_info->drm_session_info.assetId_tag = NULL;
            session_info->drm_session_info.drm_token_tag = NULL;
            session_info->drm_session_info.assetId_len = 0;
            session_info->drm_session_info.drm_token_len = 0;
            session_info->drm_session_info.drm_protected = drm_protected;
            session_info->drm_session_info.drm_protection_type = UNKOWN_DRM_PROTECTION;
            session_info->drm_session_info.is_abr_session_man_enabled = FALSE;
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_SetSessionInfoParams", "session_info is NULL"));
    }

}

/*******************************************************************************
 *
 *  Function Name : BuildSessionInfo
 *  Description   : Builds the required session information to be sent to casm
 *
 *  Parameters    :session_info
 *  Changes       : session_info
 *  Returns       : STATUS
 ******************************************************************************/
STATUS VGSS_BuildSessionInfo(CORE_CONNECTION *pcc,
                                DRM_SESSION_INFO *session_params,
                                SESSION_INFO *session_info,
                                BOOLEAN drm_protected)
{
    SERVICE_REF service_ref={0};
    STATUS status = NOT_OK;
    BOOLEAN ott_service = FALSE;

    session_info->xconnection = pcc->xconnection;
    session_info->sharing_xconnection = INVALID_XCONNECTION;

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Support SCD xconnection with DEMUX_SHARING */
#if defined(ENABLE_DEMUX_SHARING) && (defined(ENABLE_MEDIA_GATEWAY) || defined(FEATURE_DAI_SCD) || defined(IRIS_DATA_FILTER_ON_SCD_XCONN))
    if (pcc->existing_xconnection != 0)
    {
        session_info->sharing_xconnection = XCGetDemuxSharingConnection(pcc);
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_BuildSessionInfo",
                            "Tuner sharing xconn %u demux sharing xcon %u current xcon %u",
                            pcc->existing_xconnection,
                            session_info->sharing_xconnection,
                            pcc->xconnection));

#endif
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */


    /* ULive01939462 */
    ott_service = VGSS_IsServiceOTT(pcc); /* Check for OTT */
    session_info->sessionType = VGSS_GetSessionTypeByXconnectionType (pcc->conn_type, ott_service, drm_protected);

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_BuildSessionInfo", "start",
                            "session_params = 0X%x session_info = 0X%x drm_protected = %d conn_type = 0X%x session_type = 0X%x ott_service = %d",
                            session_params,
                            session_info,
                            drm_protected,
                            pcc->conn_type,
                            session_info->sessionType,
                            ott_service));

    if (session_info->sessionType != SESSION_TYPE_UNDEFINED)
    {
        /* Extract the service refernce using the XLOCATOR info */
        /*For Live streaming xconnection, we shall not have locator as event ref; this service ref is expected to be overwritten
         when a call to below fucniton uis made*/
        XCGetServiceRefFromXLocator (&pcc->src_cfg, &service_ref);

        /*Set session information like fecm and asset id in the session info*/
        VGSS_SetSessionInfoParams(session_params, session_info, drm_protected);

		/* first initialize it to zero...*/
		session_info->flags = 0;

        /* Set the device type as horizontal device */
        if(pcc->conn_type == XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE)
        {
            session_info->flags |= VGSS_EXPORT_DEVICE_TYPE_HORIZONTAL_FLAG;
        }

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
        if(pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)
        {
            /*Extract service reference from URI because vg session works on service ref; Only HNSM is aware of the URI format*/
            HNSM_GetServiceRefFromGatewayContentURI(pcc->src_cfg.type.ip_program.data.uri, &service_ref);
        }
#endif

        VGSS_SetServiceInfo(session_info, service_ref);
#if defined (ENABLE_XTV_SUPPORT) || (ENABLE_MEDIA_GATEWAY_CLIENT) || (ENABLE_MEDIA_GATEWAY)
        /* this needs to be filled for record and playback xconnection */
        VGSS_GetXconnExtendedInformation(pcc, session_info);
#endif

        VGSS_SetCASecureID(pcc, session_info);

        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_BuildSessionInfo",
                                        "xconnection = %d sessionType = %d  service_id=%d original_network_id=%d",
                                          session_info->xconnection,
                                          session_info->sessionType,
                                          session_info->service_info.service_id,
                                          session_info->service_info.original_network_id));
        status = OK;
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : VGSS_OpenVGSession
 *  Description   :
 *
 *  Parameters    : pcc: pointer to the xconnection structure.
 *  Changes       :
 *  Returns       : BOOLEAN
 ******************************************************************************/
void VGSS_OpenVGSession(CORE_CONNECTION *pcc, BOOLEAN drm_protected)
{
    SESSION_INFO session_info = {0};
    BOOLEAN open_drm_session = FALSE;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_OpenVGSession","drm_protected=%d", drm_protected));

    if(pcc != NULL)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_OpenVGSession","pcc->conn_type=%d", pcc->conn_type));
        switch (pcc->conn_type)
        {
            case XCONNTYPE_PLAYBACK:
            case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:
            case XCONNTYPE_PLAY_TO_VERTICAL_DEVICE:
            case XCONNTYPE_PLAY_DRM_TO_NETWORK:
            case XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE:
            case XCONNTYPE_SCHEDULED_RECORD:
            {
                open_drm_session = FALSE;
            }
            break;

            case XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE:
            {
                open_drm_session = TRUE;
            }
            break;

            default:
            {
                /*DRM ABR use case handled here */
                if (drm_protected == TRUE)
                {
                    open_drm_session = TRUE;
                }
            }
            break;
        }

        if(open_drm_session == TRUE)
        {
            VGSS_OpenDrmSession(pcc, drm_protected);
        }
        else
        {
            if (VGSS_BuildSessionInfo (pcc, NULL, &session_info, drm_protected) == OK)
            {
               /* Open a session with VG Session */
               CA_OpenSession (&session_info);
            }
        }
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_OpenVGSession","EXIT"));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CloseVGSession
 *  Description   : This function closes the session
 *
 *  Parameters    :  pcc: pointer to the xconnection structure.
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
void VGSS_CloseVGSession(CORE_CONNECTION *pcc)
{
#if defined (ENABLE_DRM_ABR) || defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_MEDIA_GATEWAY) || defined (ENABLE_MEDIA_GATEWAY_CLIENT) || defined(ENABLE_PVR_WITH_DRM)
    VGSS_CloseDrmSession(pcc);
#else
    (void)CA_CloseSession((ULONG)pcc->xconnection);
#endif
}

/*******************************************************************************
 *
 *  Function Name : CORE_SetCAToDRMExport
 *  Description   : This function Sets CA to DRM export attribute
 *
 *  Parameters    : xconnection, ca_to_drm_export
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
void CORE_SetCAToDRMExport(TAG xconnection, UBYTE ca_to_drm_export)
{
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)

    XCONNTYPE   xconn_type = XCONNTYPE_INVALID;
    STATUS      status = NOT_OK;
    XCONN_EXT_INFO  xconn_ext_info;
    XSTATUS xstatus = X_OK;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CORE_SetCAToDRMExport",
                        "atrib = 0x%X xconn %u",
                        ca_to_drm_export,
                        (ULONG)xconnection));

    status = XCGetXconnType((XCONNECTION)xconnection, &xconn_type);

    if (status == OK)
    {
        switch(xconn_type)
        {
            case XCONNTYPE_SCHEDULED_RECORD:
                xconn_ext_info.INFO.program.prog_info_type    = PROGRAM_INFO_CA_TO_DRM_ATTRIB;
                xconn_ext_info.INFO.program.prog_info.ca_to_drm_attrib = (ULONG)ca_to_drm_export;

                xstatus = X48_SetXconnExtendedInfo(
                                            xconnection,
                                            PROGRAM_EXT_INFO,
                                            &xconn_ext_info);
                if (xstatus != X_OK)
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CORE_SetCAToDRMExport",
                                        "X48_SetXconnExtendedInfo failed with %u xconn %u",
                                        xstatus,
                                        (ULONG)xconnection));
                }
                break;

            default:
                break;
        }
    }
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */
}

#endif /* VG_SESSION_SUPPORT */

