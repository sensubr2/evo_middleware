
/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :    Product
*  Task/Module Name    :    VG Session Support
*  File Name                  :    vg_constructor.c
*  Author                       :    Ramesh Arsam
*  Originated                  :
*
*  Description                 :    This file contains the VG Session related desc constructor functions
*
******************************************************************************/
/* General includes */
#include <string.h>
#include <stdio.h>
#include "type.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "vg_cadrm_api.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#include "pmtclass.h"
#include "n3t008.h"

/* Intramodule includes */
#include "ca_core.h"
#include "vg_common.h"
#include "casm_ev.h"
#include "vg_session.h"
#include "vg_constructor.h"
#if defined(ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_SUPPORT)
#include "ca_drm_license.h"
#endif
#include "vg_freelist.h"
/*#include "vg_cadrm_types.h"*/

#define VG_SESSION_SERVICE_INFO_DESC_TAG                0x2BU /* service info descriptor */
#define MAX_BYTE_VALUE    255

/*******************************************************************/
extern int ConvertBigEndienUShortToTwoBytes (unsigned char *bts, unsigned short *val);
extern int ConvertBigEndienULongToFourBytes (unsigned char *bts, unsigned long *val);
extern ULONG PutValueIntoBigEndien(UBYTE *buffer, int length, ULONG value);
extern void CA_ConvertHexToAscii(UBYTE *nonce_ver, UBYTE *nonce, USHORT len);
extern USHORT CA_ConvertAsciiToHex(UBYTE *str, UBYTE *hex, USHORT len);


/* ULive01931550 */
static void VGSS_BuildsContentTypeDescpValue(VG_SESSION_TYPE sessionType,
                                                        UBYTE *p_value);
static void VGSS_GetLiveStreamingToVerticalDeviceOperationInfo(OPERATION_INFO *p_oper_info);
static void VGSS_GetLiveStreamingToHorizontalDeviceOperationInfo(OPERATION_INFO *p_oper_info);

static void VGSS_GetStreamImportOperationInfo(OPERATION_INFO *p_oper_info);

static void VGSS_GetDRMPlaybackExportOperationInfo(OPERATION_INFO *p_oper_info);

/************************************************************************
*   Function      : VGSS_ConstructOpenSessionDescriptors
*   Description  : Constructs the required descriptor to open the session
*   Parameter   : sessionType, sessionInfo, descBuff, maxBuffLength
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_ConstructOpenSessionDescriptors(VG_SESSION_TYPE sessionType,
                                                      SESSION_INFO *sessionInfo,
                                                      UBYTE *descBuff,
                                                      ULONG maxBuffLength)
{
    ULONG actual_desc_length = 0;

    switch(sessionType)
    {
        case SESSION_TYPE_DATACAPTURE:
        actual_desc_length = VGSS_DataCaptureSessionDescpConstructor(sessionInfo, descBuff, maxBuffLength);
        break;

		/* ULive01931550 */
        case SESSION_TYPE_OTT_DRM_LIVE:
        actual_desc_length = VGSS_DRMLiveSessionDescpConstructor(sessionInfo, descBuff, maxBuffLength);
        break;

        case SESSION_TYPE_OTT_CLEAR_LIVE:
        actual_desc_length = VGSS_OTTClearLiveSessionDescpConstructor(sessionInfo, descBuff, maxBuffLength);
        break;

        case SESSION_TYPE_CA_LIVE:
        actual_desc_length = VGSS_CALiveSessionDescpConstructor(sessionInfo, descBuff, maxBuffLength);
        break;

        case SESSION_TYPE_RECORD:
        actual_desc_length = VGSS_RecordSessionDescpConstructor(sessionInfo, descBuff, maxBuffLength);
        break;

        case SESSION_TYPE_PLAYBACK:
        actual_desc_length = VGSS_PlaybacksessionDescpConstructor(sessionInfo, descBuff, maxBuffLength);
        break;

        case SESSION_TYPE_VOD:
        actual_desc_length = VGSS_VODSessionDescpConstructor(sessionInfo, descBuff, maxBuffLength);
        break;

#if defined(ENABLE_DRM_SUPPORT) || defined(ENABLE_DRM_SAC_SUPPORT)
        case SESSION_TYPE_DRM_RECORD:
        actual_desc_length = VGSS_DrmRecordSessionDescpConstructor(sessionInfo, descBuff, maxBuffLength); 
        break;

        case SESSION_TYPE_DRM_PLAYBACK:
        actual_desc_length = VGSS_DrmPlaybacksessionDescpConstructor(sessionInfo, descBuff, maxBuffLength);
        break;

        case SESSION_TYPE_PLAYBACK_EXPORT:
        actual_desc_length = VGSS_PlaybackExportSessionDescpConstructor(sessionInfo, descBuff, maxBuffLength);
        break;		
        case SESSION_TYPE_TRANSCODE:
        actual_desc_length = VGSS_TranscodeSessionDescpConstructor(sessionInfo, descBuff, maxBuffLength);
        break;

        case SESSION_TYPE_TRANSCODE_EXPORT:
        actual_desc_length = VGSS_TranscodeExportSessionDescpConstructor(sessionInfo, descBuff, maxBuffLength);
        break;

        case SESSION_TYPE_DRM_TRANSCODE:
        actual_desc_length = VGSS_DRMTranscodeSessionDescpConstructor(sessionInfo, descBuff, maxBuffLength);
        break;

        case SESSION_TYPE_LIVE_EXPORT:
        actual_desc_length = VGSS_LiveStreamingSessionDescpConstructor(sessionInfo, descBuff, maxBuffLength);
        break;

        case SESSION_TYPE_IMPORT:
        actual_desc_length = VGSS_StreamFromVerticalDeviceSessionDescpConstructor(sessionInfo, descBuff, maxBuffLength);
        break;
#endif
        default:
        break;
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ConstructOpenSessionDescriptors",
                    "actual_desc_length=%d", actual_desc_length));
    return actual_desc_length;
}


/************************************************************************
*   Function      : VGSS_DataCaptureSessionDescpConstructor
*   Description  : Constructs the descriptor for background data acquisition
*   Parameter   : rec_info - points to recordig informaion to be passed to verifier
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_DataCaptureSessionDescpConstructor (SESSION_INFO *session_info,
                                                          UBYTE *open_session_desc,
                                                          ULONG open_session_buff_len)
{
    ULONG desc_length = 0;
    desc_length = VGSS_ConstructSessionMandatoryDescp (session_info,
                                                                    open_session_desc,
                                                                    open_session_buff_len);
    return desc_length;
}

/* ULive01931550 */
/************************************************************************
*   Function      : VGSS_ConstructContentTypeDescp
*   Description  : Opens the Session with VG for DRM Live service
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                             -contains SESSION_TYPE
*                       [OUT] open_session_desc - buffer to fill the descriptor details
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_ConstructContentTypeDescp(SESSION_INFO *session_info,
                                                UBYTE *open_session_desc)
{
    ULONG indx = 0;
    UBYTE value = 0;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGSS_ConstructContentTypeDescp",
            "session_info->sessionType = %#X", session_info->sessionType));

    /* Tag */
    open_session_desc[indx++] = VG_SESSION_CONTENT_TYPE_DESC_TAG;

    /* Length */
    open_session_desc[indx++] = VGSS_CONTENT_TYPE_DESC_LENGTH;

    /* Value */
    VGSS_BuildsContentTypeDescpValue(session_info->sessionType, &value);
    open_session_desc[indx++] = value;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGSS_ConstructContentTypeDescp",
            "value = %#X, indx = %#X", value, indx));

    return indx;
}

/************************************************************************
*   Function      : VGSS_BuildsContentTypeDescpValue
*   Description  : Opens the Session with VG for DRM Live service
*   Parameter   : [IN] sessionType - TYPE OF SESSION
*                       [OUT] p_value -value of content type descriptor
*   Returns       :   Descriptor length
*
*************************************************************************/
static void VGSS_BuildsContentTypeDescpValue(VG_SESSION_TYPE sessionType,
                                                        UBYTE *p_value)
{
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGSS_BuildsContentTypeDescpValue",
            "sessionType = %#X", sessionType));

    /* Value */
    switch(sessionType)
    {
        case SESSION_TYPE_OTT_DRM_LIVE: /* Intentional fall through */
        case SESSION_TYPE_OTT_CLEAR_LIVE:
        {
            *p_value = VG_SESSION_CONTENT_OTT_FLAG;
            break;
        }

        case SESSION_TYPE_VOD:
        {
            *p_value = VG_SESSION_CONTENT_VOD_FLAG | VG_SESSION_CONTENT_OTT_FLAG;
            break;
        }

        default:
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_BuildsContentTypeDescpValue",
                    "Not supported for this sessionType"));
            break;
        }
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGSS_BuildsContentTypeDescpValue",
            "*p_value = %#X", *p_value));
}


/************************************************************************
*   Function      : VGSS_DRMLiveSessionDescpConstructor
*   Description  : Opens the Session with VG for DRM Live service
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                           -contains xconnection information
*                                           - Record information -refer to RECORD_INFO
*                       [OUT] session_handle - unique handle to identify the session between
*                                                           casm  and VG session
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_DRMLiveSessionDescpConstructor (SESSION_INFO *session_info,
                                           UBYTE *open_session_desc,
                                           ULONG open_session_buff_len)
{
    ULONG desc_length = 0;

    desc_length = VGSS_ConstructSessionMandatoryDescp(session_info,
                                                      &open_session_desc[desc_length],
                                                      open_session_buff_len);

    /* Construct Session content type descriptor - ULive01931550 */
    desc_length += VGSS_ConstructContentTypeDescp(session_info,
                                                &open_session_desc[desc_length]);

    desc_length += VGSS_ConstructAssetDescp(session_info->drm_session_info.assetId_tag,
                                            session_info->drm_session_info.assetId_len,
                                            &open_session_desc[desc_length],
                                            open_session_buff_len);

    desc_length += VGSS_ConstructSecureSessionIdentifierDescp(&(session_info->secureSessionId),
                                                            &open_session_desc[desc_length]);

    if( session_info->drm_session_info.is_abr_session_man_enabled == FALSE)
    {
        /* Construct  HFECM Descriptor */
        desc_length += VGSS_ConstructHFECMDescriptor (session_info->drm_session_info.drm_token_tag,
                                                      session_info->drm_session_info.drm_token_len,
                                                      &open_session_desc[desc_length],
                                                      open_session_buff_len);
    }
    else
    {
 #ifdef ENABLE_ABR_SESSION_MANAGEMENT
        /* Construct  DRM TToken Descriptor */
        desc_length += VGSS_ConstructDRMTokenDescriptor (session_info->drm_session_info.drm_token_tag,
                                                         session_info->drm_session_info.drm_token_len,
                                                         &open_session_desc[desc_length],
                                                         open_session_buff_len);
 #endif
    }
    return desc_length;
}

/* ULive01931550 */
/************************************************************************
*   Function      : VGSS_OTTClearLiveSessionDescpConstructor
*   Description  : Opens the Session with VG for DRM Live service
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                           -contains xconnection information
*                                           - Record information -refer to RECORD_INFO
*                       [OUT] session_handle - unique handle to identify the session between
*                                                           casm  and VG session
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_OTTClearLiveSessionDescpConstructor (SESSION_INFO *session_info,
                                                       UBYTE *open_session_desc,
                                                       ULONG open_session_buff_len)

{
    ULONG desc_length = 0;

    desc_length = VGSS_ConstructSessionMandatoryDescp(session_info,
                                                      &open_session_desc[desc_length],
                                                      open_session_buff_len);

    /* Construct Session content type descriptor - ULive01931550 */
    desc_length += VGSS_ConstructContentTypeDescp(session_info,
                                                &open_session_desc[desc_length]);

    desc_length += VGSS_ConstructAssetDescp(session_info->drm_session_info.assetId_tag,
                                            session_info->drm_session_info.assetId_len,
                                            &open_session_desc[desc_length],
                                            open_session_buff_len);

    desc_length += VGSS_ConstructSecureSessionIdentifierDescp(&(session_info->secureSessionId),
                                                            &open_session_desc[desc_length]);


    if( session_info->drm_session_info.is_abr_session_man_enabled == FALSE)
    {
        /* Construct a dummy HFECM Descriptor */
        desc_length += VGSS_ConstructHFECMDescriptor (session_info->drm_session_info.drm_token_tag,
                                                      0,
                                                      &open_session_desc[desc_length],
                                                      open_session_buff_len);

    }
    else
    {
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
        /* Construct Dummy DRM TToken Descriptor */
        desc_length += VGSS_ConstructDRMTokenDescriptor (session_info->drm_session_info.drm_token_tag,
                                                         0,
                                                         &open_session_desc[desc_length],
                                                         open_session_buff_len);
 #endif
    }

    return desc_length;
}

/************************************************************************
*   Function      : VGSS_VODSessionDescpConstructor
*   Description  : Open the Session with VG for VOD service
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                           -contains xconnection information
*                                           -contains PLAYBACK info [refer PLAYBACK_INFO]
*                       [OUT] session_handle - unique handle to identify the session between
*                                                           casm  and VG session.
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_VODSessionDescpConstructor (SESSION_INFO * session_info,
                                                 UBYTE * open_session_desc,
                                                 ULONG open_session_buff_len)
{
    ULONG desc_length = 0;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_VODSessionDescpConstructor",
                                    "ENTRY session_info = %d", session_info));

    desc_length = VGSS_ConstructSessionMandatoryDescp(session_info,
                                                      &open_session_desc[desc_length],
                                                      open_session_buff_len);

    /* Construct Session content type descriptor - ULive01931550 */
    desc_length += VGSS_ConstructContentTypeDescp(session_info,
                                                &open_session_desc[desc_length]);
/*Approach for Widevine Clear content needs to be concluded. Code needs to changed*/
#ifndef TEMP_VOD_HANG_FIX
    desc_length += VGSS_ConstructAssetDescp(session_info->drm_session_info.assetId_tag,
                                            session_info->drm_session_info.assetId_len,
                                            &open_session_desc[desc_length],
                                            open_session_buff_len);

    desc_length += VGSS_ConstructSecureSessionIdentifierDescp(&(session_info->secureSessionId),
                                                            &open_session_desc[desc_length]);

    if( session_info->drm_session_info.is_abr_session_man_enabled == FALSE)
    {
        /* Construct HFECM Descriptor */
        desc_length += VGSS_ConstructHFECMDescriptor(session_info->drm_session_info.drm_token_tag,
                                                     session_info->drm_session_info.drm_token_len,
                                                     &open_session_desc[desc_length],
                                                     open_session_buff_len);
    }
    else
    {
#ifdef ENABLE_ABR_SESSION_MANAGEMENT

        /* Construct DRM Token Descriptor */
        desc_length += VGSS_ConstructDRMTokenDescriptor(session_info->drm_session_info.drm_token_tag,
                                                        session_info->drm_session_info.drm_token_len,
                                                        &open_session_desc[desc_length],
                                                        open_session_buff_len);
#endif

    }
#endif
    return desc_length;
}

/************************************************************************
*   Function      : VGSS_CALiveSessionDescpConstructor
*   Description  : Opens the Session with VG for CA Live service
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                           -contains xconnection information
*                                           - Record information -refer to RECORD_INFO
*                       [OUT] session_handle - unique handle to identify the session between
*                                                           casm  and VG session
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_CALiveSessionDescpConstructor (SESSION_INFO *session_info,
                                                    UBYTE *open_session_desc,
                                                    ULONG open_session_buff_len)
{
    ULONG desc_length = 0;

    desc_length = VGSS_ConstructSessionMandatoryDescp ( session_info,
                                                                    &open_session_desc[desc_length],
                                                                    open_session_buff_len);

    return desc_length;
}

/************************************************************************
*   Function      : VGSS_RecordSessionDescpConstructor
*   Description  : Opens the Session with VG for RECORDING service
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                           -contains xconnection information
*                                           - Record information -refer to RECORD_INFO
*                       [OUT] session_handle - unique handle to identify the session between
*                                                           casm  and VG session
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_RecordSessionDescpConstructor (SESSION_INFO *session_info,
                                                   UBYTE *open_session_desc,
                                                   ULONG open_session_buff_len)
{
    ULONG desc_length = 0;

    desc_length = VGSS_ConstructSessionMandatoryDescp (session_info,
                                                       &open_session_desc[desc_length],
                                                       open_session_buff_len);

    desc_length += VGSS_ConstructRecordDescriptor (session_info->flags,
                                                   &open_session_desc[desc_length]);
    return desc_length;
}

/************************************************************************
*   Function      : VGSS_PlaybacksessionDescpConstructor
*   Description  : Open the Session with VG for PLAYBACK service
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                           -contains xconnection information
*                                           -contains PLAYBACK info [refer PLAYBACK_INFO]
*                       [OUT] session_handle - unique handle to identify the session between
*                                                           casm  and VG session.
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_PlaybacksessionDescpConstructor (SESSION_INFO * sessionInfo,
                                                      UBYTE * openSessionDesc,
                                                      ULONG openSessionBufflen)
{
    ULONG desc_length = 0;

    desc_length = VGSS_ConstructSessionMandatoryDescp (sessionInfo,
                                                                    &openSessionDesc[desc_length],
                                                                    openSessionBufflen);


   desc_length += VGSS_ConstructPlaybackDescriptor ( sessionInfo->flags,
                                                                        &openSessionDesc[desc_length]);
    return desc_length;
}

#if defined(ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_SUPPORT)

/************************************************************************
*   Function      : VGSS_DrmRecordSessionDescpConstructor
*   Description  : Opens the Session with VG for DRM RECORDING
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                           -contains xconnection information
*                                           - Record information -refer to RECORD_INFO
*                       [OUT] open_session_desc - descriptor list to be given to VG-Session
*                       [OUT] open_session_buff_len    - descriptor list length
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_DrmRecordSessionDescpConstructor (SESSION_INFO *session_info,
                                                   UBYTE *open_session_desc,
                                                   ULONG open_session_buff_len)
{
    ULONG desc_length = 0;

    desc_length = VGSS_ConstructSessionMandatoryDescp (session_info,
                                                       &open_session_desc[desc_length],
                                                       open_session_buff_len);

    desc_length += VGSS_ConstructRecordDescriptor (session_info->flags,
                                                   &open_session_desc[desc_length]);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DrmRecordSessionDescpConstructor",
                                                    "session_info->flags = %x", session_info->flags ));

    if(VGSS_APPEND_RECORDING_FLAG & session_info->flags)
    {
        desc_length += VGSS_GetLicenseIdentifierAndConstructDesc(session_info,
                                                    &open_session_desc[desc_length]);
    }

    return desc_length;
}

/************************************************************************
*   Function      : VGSS_DrmPlaybacksessionDescpConstructor
*   Description  : Open the Session with VG for PLAYBACK service
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                           -contains xconnection information
*                                           -contains PLAYBACK info [refer PLAYBACK_INFO]
*                       [OUT] session_handle - unique handle to identify the session between
*                                                           casm  and VG session.
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_DrmPlaybacksessionDescpConstructor (SESSION_INFO * sessionInfo,
                                                      UBYTE * openSessionDesc,
                                                      ULONG openSessionBufflen)
{
    ULONG desc_length = 0;

    desc_length = VGSS_ConstructSessionMandatoryDescp (sessionInfo,
                                                                    &openSessionDesc[desc_length],
                                                                    openSessionBufflen);


   desc_length += VGSS_ConstructPlaybackDescriptor ( sessionInfo->flags,
                                                                        &openSessionDesc[desc_length]);
   desc_length += VGSS_GetLicenseIdentifierAndConstructDesc(sessionInfo,&openSessionDesc[desc_length]);
    return desc_length;
}

/************************************************************************
*   Function      : VGSS_PlaybackExportSessionDescpConstructor
*   Description  :
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                           -contains xconnection information
*                                           -contains PLAYBACK info [refer PLAYBACK_INFO]
*                       [OUT] open_session_desc - points to session descriptor
*                                                           casm  and VG session.
*                       [IN] open_session_buff_len - length of session buffer
*
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_PlaybackExportSessionDescpConstructor (SESSION_INFO * session_info,
                                                   UBYTE * open_session_desc,
                                                   ULONG open_session_buff_len)
{
    ULONG desc_length = 0;
    UBYTE p_license_id_hex[VGC_DRM_LICENSE_IDENTIFIER_LEN] = {0};
    ULONG license_id_hex_len = VGC_DRM_LICENSE_IDENTIFIER_LEN;
    VG_SESSION *p_vg_session = NULL;
    VGC_DRM_STATUS vgc_drm_status;

    desc_length = VGSS_ConstructSessionMandatoryDescp(session_info,
                                                      &open_session_desc[desc_length],
                                                      open_session_buff_len);

    desc_length += VGSS_ConstructServiceInfoDescp(&(session_info->service_info),
                                                &open_session_desc[desc_length]);

    desc_length += VGSS_ConstructSecureSessionIdentifierDescp(&(session_info->secureSessionId),
                                                            &open_session_desc[desc_length]);

    if(session_info->drm_session_info.drm_protected == TRUE)
    {
         /* Construct License Identifier Descriptor - Get the license identifier from the stored vg session node */
        p_vg_session = VGSS_CASession_GetSessionObjectByXconnection(session_info->xconnection);

        if(NULL != p_vg_session)
        {
            vgc_drm_status = VGC_DRM_License_GetIdentifier(
                                                    p_vg_session->license_object,
                                                    p_license_id_hex,
                                                    (uint32_t*)&license_id_hex_len);

            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_PlaybackExportSessionDescpConstructor",
                    "Retrieved license identifier string from VGC DRM: status:0x[%x]", vgc_drm_status));


            if(VGC_DRM_STATUS_OK == vgc_drm_status)
            {
                VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_PlaybackExportSessionDescpConstructor",
                        "license_id_hex_len=%d", license_id_hex_len));

                desc_length += VGSS_ConstructLicenseIdentifierDescriptor(p_license_id_hex,
                                                                        license_id_hex_len,
                                                                        &open_session_desc[desc_length]);
            }
        }
    }

    return desc_length;
}

/************************************************************************
*   Function      : VGSS_TranscodeSessionDescpConstructor
*   Description  :
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                           -contains xconnection information
*                                           -contains PLAYBACK info [refer PLAYBACK_INFO]
*                       [OUT] open_session_desc - points to session descriptor
*                                                           casm  and VG session.
*                       [IN] open_session_buff_len - length of session buffer
*
*   Returns       :   Descriptor length
*
*************************************************************************/

ULONG VGSS_TranscodeSessionDescpConstructor (SESSION_INFO * session_info,
                                                   UBYTE * open_session_desc,
                                                   ULONG open_session_buff_len)
{
    ULONG desc_length = 0;
    UBYTE p_license_id_hex[VGC_DRM_LICENSE_IDENTIFIER_LEN] = {0};
    ULONG license_id_hex_len = VGC_DRM_LICENSE_IDENTIFIER_LEN;
    VG_SESSION *p_vg_session = NULL;
    VGC_DRM_STATUS vgc_drm_status;

    desc_length = VGSS_ConstructSessionMandatoryDescp(session_info,
                                                      &open_session_desc[desc_length],
                                                      open_session_buff_len);

    desc_length += VGSS_ConstructServiceInfoDescp(&(session_info->service_info),
                                                &open_session_desc[desc_length]);

    desc_length += VGSS_ConstructPlaybackDescriptor(session_info->flags,
                                                    &open_session_desc[desc_length]);

    if(VGSS_APPEND_RECORDING_FLAG & session_info->flags)
    {
        /* Construct Record descriptor  */
        desc_length += VGSS_ConstructRecordDescriptor(session_info->flags,
                                            &open_session_desc[desc_length]);

        /* Get the license identifier from the stored vg session node */
        p_vg_session = VGSS_CASession_GetSessionObjectByXconnection(session_info->xconnection);

        if(NULL != p_vg_session)
        {
            vgc_drm_status = VGC_DRM_License_GetIdentifier(
                                                    p_vg_session->license_object,
                                                    p_license_id_hex,
                                                    (uint32_t*)&license_id_hex_len);

            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_TranscodeSessionDescpConstructor",
                    "Retrieved license identifier string from VGC DRM: status:0x[%x]", vgc_drm_status));

            if(VGC_DRM_STATUS_OK == vgc_drm_status)
            {
                VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_TranscodeSessionDescpConstructor",
                        "license_id_hex_len=%d", license_id_hex_len));

                desc_length += VGSS_ConstructLicenseIdentifierDescriptor(p_license_id_hex,
                                                                        license_id_hex_len,
                                                                        &open_session_desc[desc_length]);
            }
        }
    }
    return desc_length;
}

/************************************************************************
*   Function      : VGSS_DRMTranscodeSessionDescpConstructor
*   Description  :
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                           -contains xconnection information
*                                           -contains PLAYBACK info [refer PLAYBACK_INFO]
*                       [OUT] open_session_desc - points to session descriptor
*                                                           casm  and VG session.
*                       [IN] open_session_buff_len - length of session buffer
*
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_DRMTranscodeSessionDescpConstructor (SESSION_INFO * session_info,
                                                   UBYTE * open_session_desc,
                                                   ULONG open_session_buff_len)
{
    ULONG desc_length = 0;
    UBYTE p_license_id_hex[VGC_DRM_LICENSE_IDENTIFIER_LEN] = {0};
    ULONG license_id_hex_len = VGC_DRM_LICENSE_IDENTIFIER_LEN;
    VG_SESSION *p_vg_session = NULL;
    VGC_DRM_STATUS vgc_drm_status;

    desc_length = VGSS_ConstructSessionMandatoryDescp(session_info,
                                                      &open_session_desc[desc_length],
                                                      open_session_buff_len);

    desc_length += VGSS_ConstructServiceInfoDescp(&(session_info->service_info),
                                                &open_session_desc[desc_length]);

    desc_length += VGSS_ConstructPlaybackDescriptor(session_info->flags,
                                                    &open_session_desc[desc_length]);

    	if(VGSS_APPEND_RECORDING_FLAG & session_info->flags)
    	{
	        /* Construct Record descriptor  */
	        desc_length += VGSS_ConstructRecordDescriptor(session_info->flags,
	                                            &open_session_desc[desc_length]);
    	}

        /* Get the license identifier from the stored vg session node */
        p_vg_session = VGSS_CASession_GetSessionObjectByXconnection(session_info->xconnection);

        if(NULL != p_vg_session)
        {
            vgc_drm_status = VGC_DRM_License_GetIdentifier(
                                                    p_vg_session->license_object,
                                                    p_license_id_hex,
                                                    (uint32_t*)&license_id_hex_len);

            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMTranscodeSessionDescpConstructor",
                    "Retrieved license identifier string from VGC DRM: status:0x[%x]", vgc_drm_status));

            if(VGC_DRM_STATUS_OK == vgc_drm_status)
            {
                VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_DRMTranscodeSessionDescpConstructor",
                        "license_id_hex_len=%d", license_id_hex_len));

                desc_length += VGSS_ConstructLicenseIdentifierDescriptor(p_license_id_hex,
                                                                        license_id_hex_len,
                                                                        &open_session_desc[desc_length]);
            }
        }
    return desc_length;
}

/************************************************************************
*   Function      : VGSS_TranscodeExportSessionDescpConstructor
*   Description  :
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                           -contains xconnection information
*                                           -contains PLAYBACK info [refer PLAYBACK_INFO]
*                       [OUT] open_session_desc - points to session descriptor
*                                                           casm  and VG session.
*                       [IN] open_session_buff_len - length of session buffer
*
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_TranscodeExportSessionDescpConstructor (SESSION_INFO * session_info,
                                                               UBYTE * open_session_desc,
                                                               ULONG open_session_buff_len)
{
    ULONG desc_length = 0;
    UBYTE p_license_id_hex[VGC_DRM_LICENSE_IDENTIFIER_LEN] = {0};
    ULONG license_id_hex_len = VGC_DRM_LICENSE_IDENTIFIER_LEN;
    VG_SESSION *p_vg_session = NULL;
    VGC_DRM_STATUS vgc_drm_status;

    desc_length = VGSS_ConstructSessionMandatoryDescp(session_info,
                                                      &open_session_desc[desc_length],
                                                      open_session_buff_len);

    desc_length += VGSS_ConstructServiceInfoDescp(&(session_info->service_info),
                                                &open_session_desc[desc_length]);

    desc_length += VGSS_ConstructPlaybackDescriptor(session_info->flags,
                                                    &open_session_desc[desc_length]);

    desc_length += VGSS_ConstructSecureSessionIdentifierDescp (&(session_info->secureSessionId),
                                                            &open_session_desc[desc_length]);

    /* Construct License Identifier Descriptor - Get the license identifier from the stored vg session node */
    p_vg_session = VGSS_CASession_GetSessionObjectByXconnection(session_info->xconnection);

    if(NULL != p_vg_session)
    {
        vgc_drm_status = VGC_DRM_License_GetIdentifier(
                                                p_vg_session->license_object,
                                                p_license_id_hex,
                                                (uint32_t*)&license_id_hex_len);

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_TranscodeExportSessionDescpConstructor",
                "Retrieved license identifier string from VGC DRM: status:0x[%x]", vgc_drm_status));

        if(VGC_DRM_STATUS_OK == vgc_drm_status)
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_TranscodeExportSessionDescpConstructor",
                    "license_id_hex_len=%d", license_id_hex_len));

            desc_length += VGSS_ConstructLicenseIdentifierDescriptor(p_license_id_hex,
                                                                    license_id_hex_len,
                                                                    &open_session_desc[desc_length]);
        }
    }
    return desc_length;
}

/************************************************************************
*   Function      : VGSS_StreamFromVerticalDeviceSessionDescpConstructor
*   Description  :
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                           -contains xconnection information
*                                           -contains PLAYBACK info [refer PLAYBACK_INFO]
*                       [OUT] open_session_desc - points to session descriptor
*                                                           casm  and VG session.
*                       [IN] open_session_buff_len - length of session buffer
*
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_StreamFromVerticalDeviceSessionDescpConstructor (SESSION_INFO * session_info,
                                                               UBYTE * open_session_desc,
                                                               ULONG open_session_buff_len)
{
    ULONG desc_length = 0;
    UBYTE p_license_id_hex[VGC_DRM_LICENSE_IDENTIFIER_LEN] = {0};
     ULONG license_id_hex_len = VGC_DRM_LICENSE_IDENTIFIER_LEN;
    VG_SESSION *p_vg_session = NULL;
    VGC_DRM_STATUS vgc_drm_status;

    desc_length = VGSS_ConstructSessionMandatoryDescp(session_info,
                                                      &open_session_desc[desc_length],
                                                      open_session_buff_len);


    /* Construct License Identifier Descriptor - Get the license identifier from the stored vg session node */
    p_vg_session = VGSS_CASession_GetSessionObjectByXconnection(session_info->xconnection);

    if(NULL != p_vg_session)
    {
        vgc_drm_status = VGC_DRM_License_GetIdentifier(
                                                p_vg_session->license_object,
                                                p_license_id_hex,
                                                (uint32_t*)&license_id_hex_len);

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_StreamFromVerticalDeviceSessionDescpConstructor",
                "Retrieved license identifier string from VGC DRM: status:0x[%x]", vgc_drm_status));


        if(VGC_DRM_STATUS_OK == vgc_drm_status)
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_StreamFromVerticalDeviceSessionDescpConstructor",
                    "license_id_hex_len=%d", license_id_hex_len));

            desc_length += VGSS_ConstructLicenseIdentifierDescriptor(p_license_id_hex,
                                                                    license_id_hex_len,
                                                                    &open_session_desc[desc_length]);
        }
    }
    return desc_length;
}

#endif


/************************************************************************
*   Function      : VGSS_LiveStreamingSessionDescpConstructor
*   Description  :
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                           -contains xconnection information
*                                           -contains PLAYBACK info [refer PLAYBACK_INFO]
*                       [OUT] open_session_desc - points to session descriptor
*                                                           casm  and VG session.
*                       [IN] open_session_buff_len - length of session buffer
*
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_LiveStreamingSessionDescpConstructor (SESSION_INFO * session_info,
                                                               UBYTE * open_session_desc,
                                                               ULONG open_session_buff_len)
{
    ULONG desc_length = 0;

    desc_length = VGSS_ConstructSessionMandatoryDescp(session_info,
                                                      &open_session_desc[desc_length],
                                                      open_session_buff_len);

    desc_length += VGSS_ConstructSecureSessionIdentifierDescp (&(session_info->secureSessionId),
                                                            &open_session_desc[desc_length]);

    return desc_length;
}


/************************************************************************
*   Function      : VGSS_ConstructSessionMandatoryDescp
*   Description  : Mandatory Operation Desscriptor and media connection descriptor are
*                       constructed here
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                           -contains xconnection information
*                                           - Record information -refer to RECORD_INFO
*                       [OUT] session_handle - unique handle to identify the session between
*                                                           casm  and VG session
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_ConstructSessionMandatoryDescp (SESSION_INFO *session_info,
                                                     UBYTE *open_session_desc,
                                                     ULONG open_session_buff_len)
{
    ULONG desc_length = 0;
    OPERATION_INFO oper_info = {0};

    VGSS_GetOperationDetails(session_info, &oper_info);

    desc_length =  VGSS_ConstructOperationDescp (&oper_info,
                                            &open_session_desc[desc_length]);

    desc_length += VGSS_ConstructMediaConnectionDescp (session_info->xconnection,
                                                  &open_session_desc[desc_length]);

#if defined (ENABLE_DEMUX_SHARING) && defined (ENABLE_MEDIA_GATEWAY)
    if (session_info->sharing_xconnection != INVALID_XCONNECTION)
    {
        desc_length += VGSS_ConstructSharingSessionDescp (session_info->sharing_xconnection,
                                                  &open_session_desc[desc_length]);

    }
#endif

    return desc_length;
}


/************************************************************************
*   Function: VGSS_ConstructHFECMDescriptor
*   Description : HFECM is and identifier used by DRM end-to-end system for content
                        business rules binding. HFECM is created by the Headend and exposed
                        to the device as a part of asset information. HFECM shall be passed by
                        the device to the DRM server when device requests DRM Server to
                        generate the license
*   Parameter:
*   Returns :   Descriptor length
*
*************************************************************************/
ULONG VGSS_ConstructHFECMDescriptor (void *hfecm_tag,
                                              ULONG hfecm_len,
                                              UBYTE *ca_descriptor,
                                              ULONG ca_descp_len)
{
    ULONG descp_len = 0;
    UBYTE *hfecm = NULL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_ConstructHFECMDescriptor", " Entry"));

    hfecm = CORE_MLock(hfecm_tag);

    ca_descriptor[descp_len++] = VG_SESSION_HFECM_DESC_TAG;

    if ((hfecm != NULL) && (hfecm_len > 0) && (ca_descp_len >= hfecm_len + 2))
    {
        /* Need to use extended descriptor if the length is more than 255*/
        if(hfecm_len > MAX_BYTE_VALUE)
        {
            ca_descriptor[descp_len++] = 0;
            ConvertBigEndienULongToFourBytes(&(ca_descriptor[descp_len]),&hfecm_len);
            descp_len += 4;
        }
        else
        {
            ca_descriptor[descp_len++] = hfecm_len;
        }

        memcpy(&ca_descriptor[descp_len], hfecm, hfecm_len);
        descp_len = descp_len + hfecm_len;

        CORE_MUnlock(hfecm_tag);
    }
    else
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_ConstructHFECMDescriptor",
                                    " len = %d, ca_descp_len = %d\n", hfecm_len, ca_descp_len));

        /* Dummy HFECM has to be sent */
        ca_descriptor[descp_len++] = 2;
        ca_descriptor[descp_len++] = 0;
        ca_descriptor[descp_len++] = 0;
        descp_len++;
    }
    CORE_MFree(hfecm_tag);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_ConstructHFECMDescriptor",
                                                    " exit descp_len = %d\n", descp_len));

    return descp_len;
}


/************************************************************************
*   Function: VGSS_ConstructDRMTokenDescriptor
*   Description : DRM TOKEN  is and identifier used by DRM end-to-end system for content
                        business rules binding. DMR TOKEN  is created by the Headend and exposed
                        to the device as a part of asset information. HFECM shall be passed by
                        the device to the DRM server when device requests DRM Server to
                        generate the license
*   Parameter:
*   Returns :   Descriptor length
*
*************************************************************************/
#ifdef ENABLE_ABR_SESSION_MANAGEMENT

ULONG VGSS_ConstructDRMTokenDescriptor (void *drmtoken_tag,
                                                  ULONG drmtoken_len,
                                                  UBYTE *ca_descriptor,
                                                  ULONG ca_descp_len)
{
    ULONG descp_len = 0;
    UBYTE *drmtoken = NULL;


    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_ConstructDRMTokenDescriptor", " Entry"));

    drmtoken = CORE_MLock(drmtoken_tag);

    ca_descriptor[descp_len++] = VG_SESSION_LICENSE_AUTH_TOKEN_DESC_TAG;

    if ((drmtoken != NULL) && (drmtoken_len > 0) && (ca_descp_len >= drmtoken_len + 2))
    {
        /* Need to use extended descriptor if the length is more than 255*/
        if(drmtoken_len > MAX_BYTE_VALUE)
        {
            ca_descriptor[descp_len++] = 0;
            ConvertBigEndienULongToFourBytes(&(ca_descriptor[descp_len]),&drmtoken_len);
            descp_len += 4;
        }
        else
        {
            ca_descriptor[descp_len++] = drmtoken_len;
        }

        memcpy(&ca_descriptor[descp_len], drmtoken, drmtoken_len);
        descp_len = descp_len + drmtoken_len;

        CORE_MUnlock(drmtoken_tag);
    }
    else
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_ConstructDRMTokenDescriptor",
                                    " len = %d, ca_descp_len = %d\n", drmtoken_len, ca_descp_len));

        /* Dummy DRM TOKEN has to be sent */
        ca_descriptor[descp_len++] = 2;
        ca_descriptor[descp_len++] = 0;
        ca_descriptor[descp_len++] = 0;
        descp_len++;
    }
    CORE_MFree(drmtoken_tag);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_ConstructDRMTokenDescriptor",
                                                    " exit descp_len = %d\n", descp_len));

    return descp_len;
}

#endif
/************************************************************************
*   Function: ConstructMPEGCADescp
*   Description : Constructs the MPEG CA descriptor
*   Parameter:
*   Returns :   Descriptor length
*
*************************************************************************/
ULONG VGSS_ConstructMPEGCADescriptor (CA_DESCRIPTOR *CA_descriptor,
                                         UBYTE *mpeg_ca_descp,
                                         ULONG mpeg_ca_descp_length)
{
   UBYTE descp_len  = 0;
   USHORT ca_pid = 0;
   UBYTE private_data_len = 0;

   ca_pid = TRIM_USHORT(CA_descriptor->CA_PID, BITS_IN_PID);
   private_data_len = (CA_descriptor->length -SIZEOF_CA_SYSTEM_ID) - SIZEOF_CA_PID;

   mpeg_ca_descp[descp_len++] = VG_SESSION_MPEG_CA_DESC_TAG;
   mpeg_ca_descp[descp_len++] = (SIZEOF_CA_SYSTEM_ID +
                                                      SIZEOF_CA_PID +
                                                      private_data_len);

   /* Copy  CAS ID to CA Descriptor*/
   mpeg_ca_descp[descp_len++] = CA_descriptor->CA_system_ID[0];
   mpeg_ca_descp[descp_len++] = CA_descriptor->CA_system_ID[1];

   /* Copy  CA PID to CA Descriptor */
   ConvertBigEndienUShortToTwoBytes (&mpeg_ca_descp[descp_len], &ca_pid);
   descp_len += 2;

   if (private_data_len > 0 && ((mpeg_ca_descp_length - descp_len) >= private_data_len))
   {
      memcpy (&mpeg_ca_descp[descp_len],
               CA_descriptor->private_data_byte,
               private_data_len);

      descp_len += private_data_len;
   }
   VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ConstructMPEGCADescriptor",
                       "cas_id: %d ca_pid : %d private_data_len:%d",
                       GET_USHORT(CA_descriptor->CA_system_ID), ca_pid, private_data_len));

   VGSS_PrintDescriptorData(mpeg_ca_descp, descp_len);
   return descp_len;
}

/*******************************************************************************
 *
 *  Function Name :ConstructStreamDescp
 *  Description      :
 *
 *  Parameters      :
 *  Changes          :
 *  Returns            :
 *
 ******************************************************************************/
ULONG VGSS_ConstructStreamDescp(UBYTE stream_action,
                                                         UBYTE stream_type,
                                                         USHORT es_pid,
                                                         UBYTE *stream_descp)
{
   ULONG indx = 0;

   stream_descp[indx++] = VG_SESSION_STREAM_DESC_TAG;
   stream_descp[indx++] = VGSS_STREAM_DESC_LENGTH;


   VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "ConstructStreamDescp", "es_pid : 0x%x  stream_action: 0x%x stream_type: 0x%x",
                                 es_pid, stream_action, stream_type));

   ConvertBigEndienUShortToTwoBytes (&stream_descp[indx], &es_pid);
   indx += 2;

   stream_descp[indx++] = stream_action; /*1 byte*/
   stream_descp[indx++] = stream_type;

  VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConstructStreamDescp", "START"));
  VGSS_PrintDescriptorData(stream_descp, indx);
  VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConstructStreamDescp", "END"));

   return indx;
}

#ifdef NSK2_NEXUS
/*******************************************************************************
 *
 *  Function Name :VGSS_ConstructPidChannelDescpriptor
 *  Description      :Construct Nexus PID channel descriptor
 *
 *  Parameters      :xconnection,stream_type,es_pid,*pidchnl_descp
 *  Changes          :
 *  Returns            :ULONG
 *
 ******************************************************************************/
ULONG VGSS_ConstructPidChannelDescpriptor(ULONG xconnection,
                                                         UBYTE stream_type,
                                                         USHORT es_pid,
                                                         UBYTE *pidchnl_descp)
{
   ULONG indx = 0;
   ULONG *pch=NULL;
   ULONG pch_val = 0;

   pch = (ULONG *)CORE_GetPidChannel(xconnection,es_pid, stream_type);

   if(pch != NULL)
   {
        pidchnl_descp[indx++] = VG_SESSION_PID_CHANNEL_HANDLE_DESC_TAG;
        pidchnl_descp[indx++] = VGSS_PID_CHNL_DESC_LENGTH;
        pch_val = pch;

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                     "ConstructPidChnlDescp", "es_pid : 0x%x  xconn: %d stream_type: 0x%x pch:0x%x",
                                     es_pid, xconnection, stream_type,pch_val));

        ConvertBigEndienULongToFourBytes(&pidchnl_descp[indx],&pch_val);
        indx += VGSS_PID_CHNL_DESC_LENGTH;
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConstructPidChnlDescp", "START"));
        VGSS_PrintDescriptorData(pidchnl_descp, indx);
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConstructPidChnlDescp", "END"));
  }
   return indx;
}
#endif

/************************************************************************
*   Function: VGSS_ConstructRequestIdentifierDescpriptor
*   Description : Constructs the request Identifier descriptor
*   Parameter:
*   Returns :   Descriptor length
*
*************************************************************************/
ULONG VGSS_ConstructRequestIdentifierDescpriptor (UBYTE *pmt_req_descp, ULONG request_identifier)
{
    ULONG indx = 0;

    pmt_req_descp[indx++] = VG_SESSION_REQUEST_ID_DESC_TAG;
    pmt_req_descp[indx++] = VGSS_PMT_REQUEST_DESC_LENGTH;

    ConvertBigEndienULongToFourBytes (&pmt_req_descp[indx], &request_identifier);
    indx += 4;

   VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConstructRequestIdentifierDescpriptor",
                                "request_identifier:  %d  ", request_identifier));
   VGSS_PrintDescriptorData(pmt_req_descp, indx);

    return indx;
}

/************************************************************************
*   Function: VGSS_ConstructRecordDescriptor
*   Description : Constructs the Record descriptor
*   Parameter: rec_info - points to recordig informaion to be passed to verifier
*   Returns :   Descriptor length
*
*************************************************************************/
ULONG VGSS_ConstructRecordDescriptor (UBYTE flag,
                                             UBYTE *openSessionDesc)
{
    ULONG indx = 0;

    openSessionDesc[indx++] = VG_SESSION_RECORDING_DESC_TAG;
    openSessionDesc[indx++] = VGSS_RECORDING_DESC_LENGTH;
    openSessionDesc[indx++] = flag;

    return indx;
}

/************************************************************************
*   Function: VGSS_ConstructPlaybackDescriptor
*   Description : Constructs the Playback descriptor
*   Parameter: rec_info - points to recordig informaion to be passed to verifier
*   Returns :   Descriptor length
*
*************************************************************************/
ULONG VGSS_ConstructPlaybackDescriptor (UBYTE flag,
                                               UBYTE *openSessionDesc)
{
    ULONG indx = 0;

    openSessionDesc[indx++] = VG_SESSION_PLAYBACK_DESC_TAG;
    openSessionDesc[indx++] = VGSS_PLAYBACK_DESC_LENGTH;
    openSessionDesc[indx++] = flag;

    return indx;

}

/************************************************************************
*   Function      : VGSS_ConstructOperationDescp
*   Description  : Constructs the Operation descriptor
*   Parameter   : rec_info - points to recordig informaion to be passed to verifier
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_ConstructOperationDescp ( OPERATION_INFO *oper_info,
                                           UBYTE* openSessionDesc)
{
    ULONG indx = 0;

    openSessionDesc[indx++] = VG_SESSION_OPERATION_DESC_TAG;
    openSessionDesc[indx++] = VGSS_OPERATION_DESC_LENGTH;
    openSessionDesc[indx++] = oper_info->operation_type;
    openSessionDesc[indx++] = oper_info->sourceType;
    openSessionDesc[indx++] = oper_info->srcProtectionType;
    openSessionDesc[indx++] = oper_info->targetType;
    openSessionDesc[indx++] = oper_info->targetProtectionType;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "VGSS_ConstructOperationDescp",
                            ":  %d  %d  %d %d %d ",
                            oper_info->operation_type,
                            oper_info->sourceType,
                            oper_info->srcProtectionType,
                            oper_info->targetType,
                            oper_info->targetProtectionType));
    return indx;
}

/************************************************************************
*   Function      : VGSS_ConstructMediaConnectionDescp
*   Description  : Adds xconnection number
*   Parameter   : rec_info - points to recordig informaion to be passed to verifier
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_ConstructMediaConnectionDescp (ULONG xconnection,
                                                    UBYTE* open_session_desc)
{
    ULONG indx = 0;

    open_session_desc[indx++] = VG_SESSION_MEDIA_CONNECTION_DESC_TAG;
    open_session_desc[indx++] = VGSS_MEDIA_CONNECTION_DESC_LENGTH;

    ConvertBigEndienULongToFourBytes (&open_session_desc[indx], &xconnection);
    indx += VGSS_MEDIA_CONNECTION_DESC_LENGTH;

   VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "VGSS_ConstructMediaConnectionDescp",
                                "xconnection:  %d  ",
                                xconnection));
    return indx;
}

#if defined (ENABLE_DEMUX_SHARING) && defined (ENABLE_MEDIA_GATEWAY)
ULONG VGSS_ConstructSharingSessionDescp (ULONG sharing_xconnection, UBYTE* open_session_desc)
{
    ULONG indx = 0;
    VG_SESSION *p_vg_session = NULL;

    p_vg_session = VGSS_CASession_GetSessionObjectByXconnection(sharing_xconnection);

    if (p_vg_session != NULL)
    {
        open_session_desc[indx++] = VG_SESSION_SHARED_RESOURCES_SESSION_DESC_TAG /* 0x38*/;
        open_session_desc[indx++] = VGSS_MEDIA_CONNECTION_DESC_LENGTH;

        ConvertBigEndienULongToFourBytes (&open_session_desc[indx], &p_vg_session->session_handle);
        indx += VGSS_MEDIA_CONNECTION_DESC_LENGTH;

       VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "VGSS_ConstructSharingSessionDescp",
                                    "sharing_xconnection:  %d  ",
                                    sharing_xconnection));
    }

    return indx;
}
#endif /*ENABLE_DEMUX_SHARING*/

/************************************************************************
*   Function      : VGSS_ConstructAssetDescp
*   Description  : Constructs the Asset descriptor
*   Parameter   : rec_info - points to recordig informaion to be passed to verifier
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_ConstructAssetDescp (void *asset_id_tag,
                                USHORT asset_id_len,
                                UBYTE* open_session_desc,
                                ULONG open_session_desc_len)
{
    ULONG indx = 0;
    UBYTE *asset_id = NULL;
    asset_id_len = asset_id_len + 1;

    asset_id = CORE_MLock(asset_id_tag);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ConstructAssetDescp"," Entry\n"));

    if ((asset_id != NULL) && (open_session_desc != NULL) && (open_session_desc_len >= (asset_id_len + 2)))
    {
        open_session_desc[indx++] = VG_SESSION_ASSET_DESC_TAG;
        open_session_desc[indx++] = (UBYTE)asset_id_len;

        memcpy (&open_session_desc[indx], asset_id, (asset_id_len));
        indx += asset_id_len;
        CORE_MUnlock(asset_id_tag);
    }
    else
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ConstructAssetDescp" ,"NULL\n"));
    }
    CORE_MFree(asset_id_tag);

    return indx;
}


/************************************************************************
*   Function: VGSS_ConstructLicenseIdentifierDescriptor
*   Description : Constructs the Playback descriptor
*   Parameter: rec_info - points to recordig informaion to be passed to verifier
*   Returns :   Descriptor length
*
*************************************************************************/
#if defined(ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_SUPPORT)
ULONG VGSS_ConstructLicenseIdentifierDescriptor (UBYTE *p_licese_id_hex,
                                                            ULONG licese_id_hex_len,
                                                            UBYTE *openSessionDesc)
{
    ULONG indx = 0;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGSS_ConstructLicenseIdentifierDescriptor",
            "Entry"));

    if((NULL != p_licese_id_hex) && (0 != licese_id_hex_len))
    {
        /* Tag */
        openSessionDesc[indx++] = VG_SESSION_LICENSE_IDENTIFIER_DESC_TAG;

        /* Length */
        openSessionDesc[indx++] = VGSS_LICENSE_IDENTIFIER_DESC_FIXED_LENGTH + licese_id_hex_len;

        /* Value - 1. license_identifier length */
        PutValueIntoBigEndien(&openSessionDesc[indx],
                            VGSS_LICENSE_IDENTIFIER_DESC_FIXED_LENGTH,
                            licese_id_hex_len);

        indx += VGSS_LICENSE_IDENTIFIER_DESC_FIXED_LENGTH;

        /* Value - 2. License identifier */
        /* Open point!! - Check if the static memory will be sufficient */
        memcpy((void*)&openSessionDesc[indx],
                (const void*)p_licese_id_hex,
                (size_t)licese_id_hex_len);

        indx += licese_id_hex_len;
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGSS_ConstructLicenseIdentifierDescriptor",
        "OK indx = %d", indx));

    return indx;
}
#endif

/************************************************************************
*   Function      : VGSS_ConstructSecureSessionIdentifierDescp
*   Description  : Constructs the secure session identifier descriptor
*   Parameter   : rec_info - points to recordig informaion to be passed to verifier
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_ConstructSecureSessionIdentifierDescp (CA_SECURE_SESSION_ID *p_secureSessionId,
                                                            UBYTE* open_session_desc)
{
    ULONG indx = 0;
    ULONG urlLength = 0;
    UBYTE *p_peerUrl = 0;
    CA_SESSION_ID_TYPE_VALUE sessionIdTypeVal = {0};

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGSS_ConstructSecureSessionIdentifierDescp",
            "Entry"));

#ifdef ENABLE_FACTORY_CARD_STREAMING_SUPPORT
    if(TRUE == VGDRM_Support_IsFactoryCardInserted())
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ConstructSecureSessionIdentifierDescp",
                "Factory card is inserted. So no Session ID descriptor will be added"));
    }
    else
#endif /* ENABLE_FACTORY_CARD_STREAMING_SUPPORT */
    {
        /* Descriptor tag */
        open_session_desc[indx++] = VG_SESSION_SSID_DESC_TAG;

        if(NULL != p_secureSessionId)
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ConstructSecureSessionIdentifierDescp",
                    "p_secureSessionId->secureSessionIdType = %d",
                    p_secureSessionId->secureSessionIdType));

            switch(p_secureSessionId->secureSessionIdType)
            {
                case CA_VG_SESSION_ID_SSID:
                {
                    /* Descriptor length */
                    open_session_desc[indx++] = (VGSS_FIXED_SSID_DESC_LENGTH + VGSS_SESSION_SSID_LENGTH);

                    /* Value - 1. session id type */
                    open_session_desc[indx++] = VG_SESSION_SSID_ID;

                    /* Value - 2. session id value */
                    PutValueIntoBigEndien(&open_session_desc[indx],
                                        VGSS_SESSION_SSID_LENGTH,
                                        p_secureSessionId->secureSessionIdValue.sessionId);

                    indx += VGSS_SESSION_SSID_LENGTH;
                    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ConstructSecureSessionIdentifierDescp",
                            "CA_VG_SESSION_ID_SSID sessionId = %d",
                            p_secureSessionId->secureSessionIdValue.sessionId));

                    break;
                }

                case CA_VG_SESSION_ID_TYPE:
                {
                    /* Descriptor length */
                    open_session_desc[indx++] = (VGSS_FIXED_SSID_DESC_LENGTH + VGSS_SESSION_SSID_TYPE_LENGTH);

                    /* session id type */
                    open_session_desc[indx++] = VG_SESSION_SSID_TYPE;

                    sessionIdTypeVal = p_secureSessionId->secureSessionIdValue.sessionIdTypeVal;

                    /* session id value */
                    switch(sessionIdTypeVal.sessionIDTypeValue)
                    {
                        case CA_VG_SESSION_ID_TYPE_DEFAULT:
                        {
                            open_session_desc[indx++] = VG_SESSION_TYPE_DEFAULT;
                            break;
                        }

                        default:
                        {   VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_ConstructSecureSessionIdentifierDescp",
                                    "Unknown value passed p_sessionIdTypeVal->sessionIDTypeValue = %#X",
                                    sessionIdTypeVal.sessionIDTypeValue));
                            break;
                        }
                    }
                    break;
                }

                case CA_VG_SESSION_ID_PEER_URL:
                {
                    p_peerUrl = p_secureSessionId->secureSessionIdValue.sessionPeerUrl.p_peerUrl;
                    urlLength = p_secureSessionId->secureSessionIdValue.sessionPeerUrl.urlLength;

                    if((NULL != p_peerUrl) && (0 != urlLength))
                    {
                        /* Descriptor length */
                        open_session_desc[indx++] = (VGSS_FIXED_SSID_DESC_LENGTH + urlLength);

                        /* session id type */
                        open_session_desc[indx++] = VG_SESSION_SSID_PEER_URL;

                        memcpy((void*)&open_session_desc[indx], (const void*)p_peerUrl, (size_t)urlLength);

                        indx += urlLength;

                        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_ConstructSecureSessionIdentifierDescp",
                                "CA_VG_SESSION_ID_PEER_URL descriptor is successfully filled"));
                    }

                    break;
                }

                case CA_VG_SESSION_ID_UNDEFINED:
                {
                    /* Descriptor length */
                    open_session_desc[indx++] = VGSS_FIXED_SSID_DESC_LENGTH;

                    /* session id type */
                    open_session_desc[indx++] = VG_SESSION_SSID_UNDEFINED;

                    break;
                }

                default:
                {
                    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGSS_ConstructSecureSessionIdentifierDescp",
                            "Enknow type supplied"));
                    break;
                }
            }
        }
    }
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGSS_ConstructSecureSessionIdentifierDescp",
            "Exit"));

    return indx;
}

/************************************************************************
*   Function      : VGSS_ConstructServiceInfoDescriptor
*   Description  : Constructs the service information descriptor
*   Parameter   : [IN]: service_info - points to service information
*                      [OUT]: service_info_desc - points to service info decsriptor which is built here
*   Returns       :   Descriptor length
*
*************************************************************************/
ULONG VGSS_ConstructServiceInfoDescp (SERVICE_REF *service_info,
                                                UBYTE *service_info_desc)
{
    ULONG indx = 0;

    service_info_desc[indx++] = VG_SESSION_SERVICE_INFO_DESC_TAG;
    service_info_desc[indx++] = VGSS_SESSION_SERVICE_DESC_LENGTH;

    ConvertBigEndienUShortToTwoBytes (&service_info_desc[indx], &(service_info->network_id));
    indx += 2;

    ConvertBigEndienUShortToTwoBytes (&service_info_desc[indx], &(service_info->service_id));
    indx += 2;

    service_info_desc[indx++] = VG_SESSION_SOURCE_TRANSPORT_DVB;

    ConvertBigEndienUShortToTwoBytes (&service_info_desc[indx], &(service_info->xponder_id));
    indx += 2;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "ConstructServiceInfoDescp",
                                "network_id:  %d service_id: %d xponder_id: %d",
                                service_info->network_id,
                                service_info->service_id,
                                service_info->xponder_id));

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConstructServiceInfoDescp", "START"));
    VGSS_PrintDescriptorData(service_info_desc, indx);
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ConstructServiceInfoDescp", "END"));

    return indx;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetOperationDetails
 *  Description   : Builds the required session information to be sent to VG-Session
 *
 *  Parameters    :session_info
 *  Changes       : session_info
 *  Returns       : none
 ******************************************************************************/
void VGSS_GetOperationDetails (SESSION_INFO *session_info, OPERATION_INFO *oper_info)
{
    switch (session_info->sessionType)
    {
		/* ULive01931550 */
        case SESSION_TYPE_OTT_DRM_LIVE: /* OTT DRM Linear */
            VGSS_GetDRMLiveOperationInfo(oper_info);
        break;

        case SESSION_TYPE_OTT_CLEAR_LIVE: /* OTT Clear Linear */
            VGSS_GetOTTClearLiveOperationInfo(oper_info);
        break;

        case SESSION_TYPE_CA_LIVE: /* CA Linear (This also handles Clear Linear. How? VGV ignores CA src protection) */
            VGSS_GetCALiveOperationInfo(oper_info);
        break;

        case SESSION_TYPE_DATACAPTURE:
            VGSS_GetNullConsumerOperationInfo(oper_info);
        break;

        case SESSION_TYPE_RECORD:
            VGSS_GetScheduleRecOperationInfo(oper_info);
        break;

        case SESSION_TYPE_DRM_RECORD:
            VGSS_GetScheduleDrmRecOperationInfo(oper_info);
        break;

        case SESSION_TYPE_PLAYBACK:
            VGSS_GetPlaybackOperationInfo(oper_info);
        break;

        case SESSION_TYPE_DRM_PLAYBACK:
            VGSS_GetDrmPlaybackOperationInfo(oper_info);
        break;

        case SESSION_TYPE_VOD:
            if(!session_info->drm_session_info.drm_protected)
            {
                VGSS_GetVODOperationInfo(oper_info);
            }
            else
            {

                VGSS_GetDRMVODOperationInfo(oper_info,session_info->drm_session_info.drm_protection_type);
            }
        break;

        case SESSION_TYPE_PLAYBACK_EXPORT:
            if(session_info->drm_session_info.drm_protected == FALSE)
            {
                VGSS_GetPlaybackExportOperationInfo(oper_info);
            }
            else
            {
                VGSS_GetDRMPlaybackExportOperationInfo(oper_info);
            }
        break;

        case SESSION_TYPE_TRANSCODE:
            VGSS_GetTranscodeOperationInfo(oper_info);
        break;

        case SESSION_TYPE_TRANSCODE_EXPORT:
            VGSS_GetTranscodeExportOperationInfo(oper_info);
            break;

        case SESSION_TYPE_DRM_TRANSCODE:
                VGSS_GetDrmTranscodeOperationInfo(oper_info);
        break;

        case SESSION_TYPE_LIVE_EXPORT:
            if(session_info->flags & VGSS_EXPORT_DEVICE_TYPE_HORIZONTAL_FLAG)
            {
                VGSS_GetLiveStreamingToHorizontalDeviceOperationInfo(oper_info);
            }
            else
            {
                VGSS_GetLiveStreamingToVerticalDeviceOperationInfo(oper_info);
            }
            break;

        case SESSION_TYPE_IMPORT:
            VGSS_GetStreamImportOperationInfo(oper_info);
        break;

        default:
        break;
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGSS_GetOperationDetails",
                     "operation_type=%d sourceType=%d targetType=%d srcProtectionType=%d targetProtectionType=%d",
                     oper_info->operation_type, oper_info->sourceType, oper_info->targetType,
                        oper_info->srcProtectionType, oper_info->targetProtectionType));

}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetLiveOperationInfo
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
void VGSS_GetDRMLiveOperationInfo(OPERATION_INFO *oper_info)
{
    if(oper_info != NULL)
    {
        oper_info->operation_type = VG_SESSION_OPERATION_LIVE;
        oper_info->sourceType = VG_SESSION_CONTENT_SOURCE_LINEAR;
        oper_info->srcProtectionType = VG_SESSION_DRM_PROTECTION;
        oper_info->targetType = VG_SESSION_CONTENT_TARGET_VIEWING;
        oper_info->targetProtectionType = VG_SESSION_NO_PROTECTION;
    }
}

/* ULive01931550 */
/*******************************************************************************
 *
 *  Function Name : VGSS_GetOTTClearLiveOperationInfo
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
void VGSS_GetOTTClearLiveOperationInfo(OPERATION_INFO *oper_info)
{
    if(oper_info != NULL)
    {
        oper_info->operation_type = VG_SESSION_OPERATION_LIVE;
        oper_info->sourceType = VG_SESSION_CONTENT_SOURCE_LINEAR;
        oper_info->srcProtectionType = VG_SESSION_NO_PROTECTION;
        oper_info->targetType = VG_SESSION_CONTENT_TARGET_VIEWING;
        oper_info->targetProtectionType = VG_SESSION_NO_PROTECTION;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetLiveOperationInfo
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
void VGSS_GetCALiveOperationInfo(OPERATION_INFO *oper_info)
{
    if(oper_info != NULL)
    {
        oper_info->operation_type = VG_SESSION_OPERATION_LIVE;
        oper_info->sourceType = VG_SESSION_CONTENT_SOURCE_LINEAR;
        oper_info->targetType = VG_SESSION_CONTENT_TARGET_VIEWING;
        oper_info->targetProtectionType = VG_SESSION_NO_PROTECTION;
        oper_info->srcProtectionType = VG_SESSION_CA_PROTECTION;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetNullConsumerOperationInfo
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
void VGSS_GetNullConsumerOperationInfo(OPERATION_INFO *oper_info)
{
    if(oper_info != NULL)
    {
        oper_info->operation_type = VG_SESSION_OPERATION_DATA_CAPTURE;
        oper_info->sourceType      = VG_SESSION_CONTENT_SOURCE_LINEAR;
        oper_info->targetType       = VG_SESSION_CONTENT_TARGET_VIEWING;
        oper_info->srcProtectionType = VG_SESSION_NO_PROTECTION;
        oper_info->targetProtectionType = VG_SESSION_NO_PROTECTION;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetScheduleRecOperationInfo
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
void VGSS_GetScheduleRecOperationInfo(OPERATION_INFO *oper_info)
{
    if(oper_info != NULL)
    {
        oper_info->operation_type = VG_SESSION_OPERATION_RECORD;
        oper_info->sourceType      = VG_SESSION_CONTENT_SOURCE_LINEAR;
        oper_info->targetType       = VG_SESSION_CONTENT_TARGET_LOCAL_STORAGE;
        oper_info->srcProtectionType = VG_SESSION_CA_PROTECTION;
        oper_info->targetProtectionType = VG_SESSION_CA_PROTECTION;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetPlaybackOperationInfo
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
void VGSS_GetPlaybackOperationInfo(OPERATION_INFO *oper_info)
{
    if(oper_info != NULL)
    {
        oper_info->operation_type = VG_SESSION_OPERATION_PLAYBACK;
        oper_info->sourceType      = VG_SESSION_CONTENT_SOURCE_LOCAL_STORAGE;
        oper_info->targetType       = VG_SESSION_CONTENT_TARGET_VIEWING;
        oper_info->srcProtectionType = VG_SESSION_CA_PROTECTION;
        oper_info->targetProtectionType = VG_SESSION_NO_PROTECTION;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetVODOperationInfo
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
void VGSS_GetVODOperationInfo(OPERATION_INFO *oper_info)
{
    if(oper_info != NULL)
    {
        oper_info->operation_type = VG_SESSION_OPERATION_LIVE;
        /* ULive01931550 */
        oper_info->sourceType = VG_SESSION_CONTENT_SOURCE_LINEAR;
        oper_info->targetType = VG_SESSION_CONTENT_TARGET_VIEWING;
#ifdef TEMP_VOD_HANG_FIX
        oper_info->srcProtectionType = 0x08U;//VG_SESSION_WIDEVINE_PROTECTION; This needs to be changed once VGV header files are available
#else
        oper_info->srcProtectionType = VG_SESSION_NO_PROTECTION;
#endif
        oper_info->targetProtectionType = VG_SESSION_NO_PROTECTION;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetLiveOperationInfo
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
void VGSS_GetDRMVODOperationInfo(OPERATION_INFO *oper_info,DRM_PROTECTION_TYPE drm_protection_type)
{
    if(oper_info != NULL)
    {
        oper_info->operation_type = VG_SESSION_OPERATION_LIVE;
        /* ULive01931550 */
        oper_info->sourceType = VG_SESSION_CONTENT_SOURCE_LINEAR;
        oper_info->targetType = VG_SESSION_CONTENT_TARGET_VIEWING;
        oper_info->targetProtectionType = VG_SESSION_NO_PROTECTION;

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_GetDRMVODOperationInfo",
                                                " drm_protection_type - %d", drm_protection_type));

        switch(drm_protection_type)
        {
            case VG_DRM_PROTECTION:
                oper_info->srcProtectionType = VG_SESSION_DRM_PROTECTION;
            break;
            case PLAYREADY_DRM_PROTECTION:
                oper_info->srcProtectionType = VG_SESSION_PLAYREADY_PROTECTION;
            break;
            default:
                /* Unsupported DRM Protection */
            break;
        }


    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetDRMPlaybackExportOperationInfo
 *  Description      : This function provides the operation decsriptor info for exporting the
 *                         content(CA to DRM protected) from local storage to other device.
 *
 *  Parameters      : [OUT]: p_oper_info
 *  Changes          : None
 *  Returns           : None
 ******************************************************************************/
void VGSS_GetDRMPlaybackExportOperationInfo(OPERATION_INFO *p_oper_info)
{
    if(NULL != p_oper_info)
    {
        p_oper_info->operation_type = VG_SESSION_OPERATION_TRANSCODE;
        p_oper_info->sourceType = VG_SESSION_CONTENT_SOURCE_LOCAL_STORAGE;
        p_oper_info->targetType = VG_SESSION_CONTENT_TARGET_NETWORK;
        p_oper_info->srcProtectionType = VG_SESSION_DRM_PROTECTION;
        p_oper_info->targetProtectionType = VG_SESSION_DRM_PROTECTION;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetPlaybackExportOperationInfo
 *  Description      : This function provides the operation decsriptor info for exporting the
 *                         content(CA to DRM protected) from local storage to other device.
 *
 *  Parameters      : [OUT]: p_oper_info
 *  Changes          : None
 *  Returns           : None
 ******************************************************************************/
void VGSS_GetPlaybackExportOperationInfo(OPERATION_INFO *p_oper_info)
{
    if(NULL != p_oper_info)
    {
        p_oper_info->operation_type = VG_SESSION_OPERATION_TRANSCODE;
        p_oper_info->sourceType = VG_SESSION_CONTENT_SOURCE_LOCAL_STORAGE;
        p_oper_info->targetType = VG_SESSION_CONTENT_TARGET_NETWORK;
        p_oper_info->srcProtectionType = VG_SESSION_CA_PROTECTION;
        p_oper_info->targetProtectionType = VG_SESSION_DRM_PROTECTION;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetTranscodeOperationInfo
 *  Description      : This function provides the operation decsriptor info for transcoding the
 *                         content(CA to DRM protected) to the local storages.
 *
 *  Parameters      : [OUT]: p_oper_info
 *  Changes          : None
 *  Returns           : None
 ******************************************************************************/
void VGSS_GetTranscodeOperationInfo(OPERATION_INFO *p_oper_info)
{
    if(NULL != p_oper_info)
    {
        p_oper_info->operation_type = VG_SESSION_OPERATION_TRANSCODE;
        p_oper_info->sourceType = VG_SESSION_CONTENT_SOURCE_LOCAL_STORAGE;
        p_oper_info->targetType = VG_SESSION_CONTENT_TARGET_LOCAL_STORAGE;
        p_oper_info->srcProtectionType = VG_SESSION_CA_PROTECTION;
        p_oper_info->targetProtectionType = VG_SESSION_DRM_PROTECTION;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetDrmTranscodeOperationInfo
 *  Description      : This function provides the operation decsriptor info for transcoding the
 *                         content(DRM protected) to the local storages.
 *
 *  Parameters      : [OUT]: p_oper_info
 *  Changes          : None
 *  Returns           : None
 ******************************************************************************/
void VGSS_GetDrmTranscodeOperationInfo(OPERATION_INFO *p_oper_info)
{
    if(NULL != p_oper_info)
    {
        p_oper_info->operation_type = VG_SESSION_OPERATION_TRANSCODE;
        p_oper_info->sourceType = VG_SESSION_CONTENT_SOURCE_LOCAL_STORAGE;
        p_oper_info->targetType = VG_SESSION_CONTENT_TARGET_LOCAL_STORAGE;
        p_oper_info->srcProtectionType = VG_SESSION_DRM_PROTECTION;
        p_oper_info->targetProtectionType = VG_SESSION_DRM_PROTECTION;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetTranscodeExportOperationInfo
 *  Description      : This function provides the operation decsriptor info for transfering the
 *                         transcoded content(DRM protected) to other device.
 *
 *  Parameters      : [OUT]: p_oper_info
 *  Changes          : None
 *  Returns           : None
 ******************************************************************************/
void VGSS_GetTranscodeExportOperationInfo(OPERATION_INFO *p_oper_info)
{
    if(NULL != p_oper_info)
    {
        p_oper_info->operation_type = VG_SESSION_OPERATION_EXPORT;
        p_oper_info->sourceType = VG_SESSION_CONTENT_SOURCE_LOCAL_STORAGE;
        p_oper_info->targetType = VG_SESSION_CONTENT_TARGET_NETWORK;
        p_oper_info->srcProtectionType = VG_SESSION_DRM_PROTECTION;
        p_oper_info->targetProtectionType = VG_SESSION_DRM_PROTECTION;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetLiveStreamingToVerticalDeviceOperationInfo
 *  Description      : This function provides the operation decsriptor info for exporting the
 *                         content(CA to DRM protected) from leaner to vertical device.
 *
 *  Parameters      : [OUT]: p_oper_info
 *  Changes          : None
 *  Returns           : None
 ******************************************************************************/
static void VGSS_GetLiveStreamingToVerticalDeviceOperationInfo(OPERATION_INFO *p_oper_info)
{
    if(NULL != p_oper_info)
    {
        p_oper_info->operation_type = VG_SESSION_OPERATION_LIVE;
        p_oper_info->sourceType = VG_SESSION_CONTENT_SOURCE_LINEAR;
        p_oper_info->targetType = VG_SESSION_CONTENT_TARGET_NETWORK;
        p_oper_info->srcProtectionType = VG_SESSION_CA_PROTECTION;
        p_oper_info->targetProtectionType = VG_SESSION_DRM_PROTECTION;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetLiveStreamingToHorizontalDeviceOperationInfo
 *  Description      : This function provides the operation decsriptor info for exporting the
 *                         content(CA to DRM protected) from leaner to horizontal device.
 *
 *  Parameters      : [OUT]: p_oper_info
 *  Changes          : None
 *  Returns           : None
 ******************************************************************************/
static void VGSS_GetLiveStreamingToHorizontalDeviceOperationInfo(OPERATION_INFO *p_oper_info)
{

    if(NULL != p_oper_info)
    {
        p_oper_info->operation_type = VG_SESSION_OPERATION_TRANSCODE;
        p_oper_info->sourceType = VG_SESSION_CONTENT_SOURCE_LINEAR;
        p_oper_info->targetType = VG_SESSION_CONTENT_TARGET_NETWORK;
        p_oper_info->srcProtectionType = VG_SESSION_CA_PROTECTION;
        p_oper_info->targetProtectionType = VG_SESSION_DRM_PROTECTION;
    }
}


/*******************************************************************************
 *
 *  Function Name : VGSS_GetTranscodeExportOperationInfo
 *  Description      : This function provides the operation decsriptor info for transfering the
 *                         transcoded content(DRM protected) to other device.
 *
 *  Parameters      : [OUT]: p_oper_info
 *  Changes          : None
 *  Returns           : None
 ******************************************************************************/
void VGSS_GetStreamImportOperationInfo(OPERATION_INFO *p_oper_info)
{
    if(NULL != p_oper_info)
    {
        p_oper_info->operation_type = VG_SESSION_OPERATION_LIVE;
        p_oper_info->sourceType = VG_SESSION_CONTENT_SOURCE_NETWORK;
        p_oper_info->targetType = VG_SESSION_CONTENT_TARGET_VIEWING;
        p_oper_info->srcProtectionType = VG_SESSION_DRM_PROTECTION;
        p_oper_info->targetProtectionType = VG_SESSION_NO_PROTECTION;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetScheduleDrmRecOperationInfo
 *  Description      : This function provides the operation decsriptor info for recording the
 *                         CA protected content as Drm protected content.
 *
 *  Parameters      : [OUT]: p_oper_info
 *  Changes          : None
 *  Returns           : None
 ******************************************************************************/
void VGSS_GetScheduleDrmRecOperationInfo(OPERATION_INFO *p_oper_info)
{
    if(p_oper_info != NULL)
    {
        p_oper_info->operation_type = VG_SESSION_OPERATION_RECORD;
        p_oper_info->sourceType      = VG_SESSION_CONTENT_SOURCE_LINEAR;
        p_oper_info->targetType       = VG_SESSION_CONTENT_TARGET_LOCAL_STORAGE;
        p_oper_info->srcProtectionType = VG_SESSION_CA_PROTECTION;
        p_oper_info->targetProtectionType = VG_SESSION_DRM_PROTECTION;
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_GetScheduleDrmRecOperationInfo
 *  Description      : This function provides the operation decsriptor info for recording the
 *                         CA protected content as Drm protected content.
 *
 *  Parameters      : [OUT]: p_oper_info
 *  Changes          : None
 *  Returns           : None
 ******************************************************************************/
void VGSS_GetDrmPlaybackOperationInfo(OPERATION_INFO *p_oper_info)
{
    if(p_oper_info != NULL)
    {
        p_oper_info->operation_type = VG_SESSION_OPERATION_PLAYBACK;
        p_oper_info->sourceType      = VG_SESSION_CONTENT_SOURCE_LOCAL_STORAGE;
        p_oper_info->targetType       = VG_SESSION_CONTENT_TARGET_VIEWING;
        p_oper_info->srcProtectionType = VG_SESSION_DRM_PROTECTION;
        p_oper_info->targetProtectionType = VG_SESSION_NO_PROTECTION;
    }
}

#if defined(ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_SUPPORT)
/*******************************************************************************
 *
 *  Function Name : VGSS_GetLicenseIdentifierAndConstructDesc
 *  Description      : This function provides the License identifier decsriptor info
 *
 *  Parameters      : [OUT]: desc_length
 *  Changes          : None
 *  Returns           : None
 ******************************************************************************/
ULONG VGSS_GetLicenseIdentifierAndConstructDesc(SESSION_INFO * session_info,UBYTE * open_session_desc)
{
    ULONG desc_length = 0;
    UBYTE p_license_id_hex[VGC_DRM_LICENSE_IDENTIFIER_LEN] = {0};
    ULONG license_id_hex_len = VGC_DRM_LICENSE_IDENTIFIER_LEN;
    VG_SESSION *p_vg_session = NULL;
    VGC_DRM_STATUS vgc_drm_status;

    /* Construct License Identifier Descriptor - Get the license identifier from the stored vg session node */
    p_vg_session = VGSS_CASession_GetSessionObjectByXconnection(session_info->xconnection);

    if(NULL != p_vg_session)
    {
        vgc_drm_status = VGC_DRM_License_GetIdentifier(
                                                p_vg_session->license_object,
                                                p_license_id_hex,
                                                (uint32_t*)&license_id_hex_len);
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_GetLicenseIdentifierAndConstructDesc",
                "Retrieved license identifier string from VGC DRM: status:0x[%x]", vgc_drm_status));
        if(VGC_DRM_STATUS_OK == vgc_drm_status)
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_GetLicenseIdentifierAndConstructDesc",
                    "license_id_hex_len=%d", license_id_hex_len));

            desc_length += VGSS_ConstructLicenseIdentifierDescriptor(p_license_id_hex,
                                                                    license_id_hex_len,
                                                                    &open_session_desc[desc_length]);

        }
    }
    return desc_length;
}

#endif

