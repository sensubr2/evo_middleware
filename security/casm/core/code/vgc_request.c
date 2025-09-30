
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
*  File Name                  :    vg_request.c
*  Author                       :    Ramesh Arsam
*  Originated                  :
*
*  Description                 :    This file contains the VG Session support functions
*
******************************************************************************/
/* General includes */
#include <string.h>
#include <stdio.h>
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "vg_cadrm_api.h"
#include "pmtclass.h"
#include "n3t008.h"
#include "netutils.h"

/* Intramodule includes */
#include "caoshndl.h"
#include "ca_core.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vg_common.h"
#include "vgc_drm.h"
#include "sac_support.h"
#include "vg_util.h"
#include "vg_drm.h"
#include "ca_drm_license.h"
#include "ca_drm_license_internal.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#include "casm_ev.h"
#include "vg_session.h"
#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
#include "vgc_api.h"
#include "vgc_fprnt.h"
#endif
#include "vg_constructor.h"
#include "vg_freelist.h"
#include "vg_request.h"
#include "vgc_session.h"

#if defined (ENABLE_DEMUX_SHARING) && defined (ENABLE_MEDIA_GATEWAY)
ULONG   g_vg_session_grp_id_gen = 2;
#endif

extern OS_EVENT *f_svm_vgc_sync_sem;
extern ULONG f_svm_vgc_close_xconn;

/*******************************************************************/
static BOOLEAN VGSS_CheckIfSessionAllowed(VG_SESSION_TYPE sessionType);
static void VGSS_CopyRequestData (VG_SESSION *vg_session, UBYTE *request_data, ULONG request_data_size);
static STATUS VGSS_CreateSession(UBYTE *open_session_desc,
                                        ULONG open_session_desc_length,
                                        VG_SESSION *session);
static STATUS VGSS_OpenSession(VG_SESSION * vg_session, SESSION_INFO *session_info);
static STATUS VGSS_SetDRMLicenseInfo(VG_SESSION *p_vg_session, SESSION_INFO *p_session_info);
static STATUS VGSS_SetDRMLicense(VG_SESSION *p_vg_session, SESSION_INFO *p_session_info);

#if defined (ENABLE_DEMUX_SHARING) && defined (ENABLE_MEDIA_GATEWAY)
static ULONG VGSSGetNewSessionGroupID(void);
static STATUS VGSSJoinSessionGroup(VG_SESSION * vg_session, SESSION_INFO *session_info);
#endif

/************************************************************************
*   Function      : VGSS_GenerateRequestIdentifierForPMTRequest
*   Description  :
*   Parameter   :
*   Returns       :   returns reques_identifiers
*
*************************************************************************/
ULONG VGSS_GenerateRequestIdentifierForPMTRequest(void)
{
    static ULONG request_identifier = 0;

    if (request_identifier == VGSS_MAX_PMT_REQUEST_IDENTIFIER_SIZE)
    {
        request_identifier = 0;
    }

    request_identifier++;

    return request_identifier;
}

/************************************************************************
*   Function      : VGSS_SendPMTRequest
*   Description  : sends the pmt request to VG Session
*   Parameter   :
*   Returns       :   status OK/NOT_OK
*
*************************************************************************/
STATUS VGSS_SendPMTRequest (VG_SESSION *session, PMT_REQUEST_DATA *request)
{
    STATUS status = NOT_OK;
    VG_STATUS vgc_session_status = VGC_SESSION_STATUS_FAIL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_SendPMTRequest", "PMT Request Descriptor Start"));
    VGSS_PrintDescriptorData(request->requestDescpBuffer, request->requestBufferLen);
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_SendPMTRequest", "END"));

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_SendPMTRequest", "PMT Stream Descriptor START"));
    VGSS_PrintDescriptorData(request->streamListDescpBuffer, request->streamListBufferLen);
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_SendPMTRequest", "END"));

    vgc_session_status = VGC_SESSION_PMTRequest (session->session_handle,
                                  request->requestBufferLen, request->requestDescpBuffer,
                                  request->streamListBufferLen, request->streamListDescpBuffer);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_SendPMTRequest",
        "session_handle 0x%x, ret status : 0x%X ", session->session_handle, vgc_session_status));

    if (VGC_SESSION_STATUS_OK ==  vgc_session_status)
    {
        session->pmt_request_done = TRUE;
        status = OK;
    }
    else
    {
        VGSS_DBG ((CORE_SEVERITY_NONE,INS_FILE_LINE,
                            "VGSS_SendPMTRequest",
                            " PMT Request Failed - vg_status : %d session_handle: %d !!!",
                            vgc_session_status, session->session_handle));
    }
    return status;
}

/************************************************************************
*   Function      : VGSS_SendCATRequest
*   Description  : sends the CAT request to VG Session
*              CAT request contains - CAS ID, CA PID and Private data infomation.
*   Parameter   :  xconnection - xconection to get the ca session
*              cat_request_descp  - buffer which holds the CAT table information
*              cat_request_descp_len - length of buffer
*   Returns       :   status OK/NOT_OK
*
*************************************************************************/
STATUS  VGSS_SendCATRequest (ULONG xconnection,
                                                  UBYTE *cat_request_descp,
                                                  ULONG cat_request_descp_len)
{
   VG_STATUS vgc_session_status = VGC_SESSION_STATUS_FAIL;
   VG_SESSION *session = NULL;
   STATUS status = NOT_OK;

   session = VGSS_CASession_GetSessionObjectByXconnection (xconnection);
   if (session != NULL)
   {
      vgc_session_status = VGC_SESSION_CATRequest (session->session_handle,
                                          cat_request_descp_len,
                                          cat_request_descp);

      if (vgc_session_status != VGC_SESSION_STATUS_OK)
      {

         VGSS_DBG ((CORE_SEVERITY_NONE,INS_FILE_LINE, "VGSS_SendCATRequest",
                  " CAT Request Failed - vg_status : %d session_handle: %d !!!",
                  vgc_session_status, session->session_handle));
      }
      else
      {
         VGSS_DBG ((CORE_SEVERITY_NONE,INS_FILE_LINE, "VGSS_SendCATRequest",
                  " CAT Request sent to VGV - session_handle: %d !!!",
                  session->session_handle));

         status = OK;
      }

   }
   else
   {
      VGSS_DBG ((CORE_SEVERITY_NONE,INS_FILE_LINE,
                  "VGSS_SendCATRequest",
                  " Session doesn't exists to send CAT request  !!!"));
   }

   return status;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CopyRequestData
 *  Description      :
 *
 *  Parameters     : none
 *  Changes         :
 *  Returns          : void
 *
 ******************************************************************************/
static void VGSS_CopyRequestData (VG_SESSION *vg_session, UBYTE *request_data, ULONG request_data_size)
{
    UBYTE *memory_ptr = NULL;

    vg_session->session_info_tag = (void*)CORE_MAlloc (request_data_size);

    if  (vg_session->session_info_tag !=  NULL)
    {
        memory_ptr = (UBYTE*)CORE_MLock (vg_session->session_info_tag);

        if (memory_ptr != NULL)
        {
            memcpy (memory_ptr, request_data, request_data_size);
            CORE_MUnlock (vg_session->session_info_tag);

            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "VGSS_CopyRequestData", "Cached request data"));

         }
        else
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "VGSS_CopyRequestData", "failed to lock"));
            CORE_MFree(vg_session->session_info_tag);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CheckIfSessionAllowed
 *  Description      : Checks for Active Sessions available with VG-Session
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN VGSS_CheckIfSessionAllowed(VG_SESSION_TYPE sessionType)
{
    BOOLEAN ret_status = TRUE;
    USHORT num_of_active_sessions = 0;

    num_of_active_sessions = VGSS_CASession_GetNumOfActiveSessionByType();

    VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_CheckIfSessionAllowed",
                "sessionType=%d num_of_active_sessions=%d", sessionType, num_of_active_sessions));
    switch(sessionType)
    {
        case SESSION_TYPE_CA_LIVE:
		/* ULive01931550 */
        case SESSION_TYPE_OTT_DRM_LIVE:
        case SESSION_TYPE_OTT_CLEAR_LIVE:
        case SESSION_TYPE_PLAYBACK:
        case SESSION_TYPE_VOD:
        {
            if(num_of_active_sessions >= MAX_NUM_OF_LIVE_SESSIONS)
            {
                ret_status = FALSE;
            }
            break;
        }
        case SESSION_TYPE_TRANSCODE:
        case SESSION_TYPE_DRM_TRANSCODE:
        case SESSION_TYPE_PLAYBACK_EXPORT:
        {
            /* Check if above sessions are allowed in parallel.
                        As of now, it is returned TRUE.
                        But, need to confirm, what combinations and how many are allowed !!!*/
            break;
        }

        case SESSION_TYPE_LIVE_EXPORT:
        {
            /* Allow as of now, we will decide later */
        }
        break;

        case SESSION_TYPE_IMPORT:
            /*aS OF NOW RETURN TRUE; no check needs to be amde*/
            ret_status = TRUE;
            break;

        default:

        break;

    }

    if (ret_status == FALSE)
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSession_ProcessOpenSession",
                "MAX ACTIVE session Limit reached...Unable to create ..wait for Prev session gets closed..."));
    }

    VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_CheckIfSessionAllowed",
                                                     "ret_status=%d", ret_status));
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : VGSS_CheckPendingSessions
 *  Description      : checks for pending sessions in active session list
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void VGSS_CheckPendingSessions(void)
{
    VG_SESSION *vg_session= NULL;
    UBYTE *session_info = NULL;

    VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_CheckPendingSessions", "Entry"));

    vg_session = VGSS_GetCASessionByState(VG_SESSION_STATE_PENDING);
    if(vg_session != NULL)
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_CheckPendingSessions",
                                                "Pending session for xconn=%d", vg_session->xconnection));

        if (TRUE == VGSS_CheckIfSessionAllowed(vg_session->sessionType))
        {
            if(vg_session->session_info_tag != NULL)
            {
                session_info = (UBYTE*)CORE_MLock (vg_session->session_info_tag);
                if(session_info != NULL)
                {
                    VGSS_OpenSession(vg_session, (SESSION_INFO *)session_info);
                    CORE_MUnlock(vg_session->session_info_tag);
                }
                else
                {
                    VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_CheckPendingSessions",
                                                                     "session_info NOT cached"));

                    /*mark the obj as closed and remove from list */
                    CORE_MUnlock (vg_session->session_info_tag);
                    CORE_MFree (vg_session->session_info_tag);

                    VGSS_CASession_RemoveSessionObject (vg_session->session_handle);
                    VGSS_CASession_ReturnSessionObjectToPool (vg_session);
                }
            }
            else
            {
                VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_CheckPendingSessions",
                    "session_info_tag is NULL!!!!"));
            }
        }
        else
        {
            VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_CheckPendingSessions",
                                                                  "Opening another session is not allowed"));
            }
    }
    else
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_CheckPendingSessions",
                                                         "No Pending sessions"));
    }
}

#if defined (ENABLE_DEMUX_SHARING) && defined (ENABLE_MEDIA_GATEWAY)
static ULONG VGSSGetNewSessionGroupID(void)
{
    ULONG   new_session_group;

    new_session_group = g_vg_session_grp_id_gen;
    g_vg_session_grp_id_gen += 2;

    return new_session_group;
}

static STATUS VGSSJoinSessionGroup(VG_SESSION * vg_session, SESSION_INFO *session_info)
{
    VG_SESSION *shared_session = NULL;

    if (session_info->sharing_xconnection != INVALID_XCONNECTION)
    {
        shared_session = VGSS_CASession_GetSessionObjectByXconnection(session_info->sharing_xconnection);

        if (shared_session != NULL)
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSSJoinSessionGroup",
                    "Shared Session Found xcon %u sharing with xcon %u session grp id %u", vg_session->xconnection, shared_session->xconnection,
                    shared_session->session_grp_id));

            vg_session->session_grp_id = shared_session->session_grp_id;
        }
        else
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSSJoinSessionGroup",
                    "Session not found for sharing xcon %u", session_info->sharing_xconnection));

            vg_session->session_grp_id =  VGSSGetNewSessionGroupID();
        }
    }
    else
    {
        vg_session->session_grp_id =  VGSSGetNewSessionGroupID();
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSSJoinSessionGroup",
            "xcon %u session grp id %u", vg_session->xconnection,
            vg_session->session_grp_id));

    return OK;
}

#endif

/************************************************************************
*   Function      : VGSS_OpenSession
*   Description  : Opens the Session with VG for LIVE service
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                           -contains xconnection information for LIVE service
*                       [OUT] session_handle - unique handle to identify the session between
*                                                           casm  and VG session
*   Returns       :   Descriptor length
*
*************************************************************************/
static STATUS VGSS_OpenSession(VG_SESSION * vg_session, SESSION_INFO *session_info)
{
    UBYTE *open_session_desc = NULL;
    ULONG actual_session_desc_length = 0;
    STATUS ret_status = NOT_OK;
    HANDLE tag = NULL;
    ULONG open_session_descp_len = MAX_OPEN_SESSION_DESC_SIZE;

    if (vg_session != NULL)
    {
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "VGSS_OpenSession", "xconn %d session_type=%d",
                            vg_session->xconnection, vg_session->sessionType));
        do{
                /* Allocate memory to form descriptors */
                tag = CORE_MAlloc (open_session_descp_len);
                if (tag != NULL)
                {
                   open_session_desc = CORE_MLock (tag);
                }

                if(open_session_desc == NULL)
                {
                    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "VGSS_OpenSession", "open_session_desc is NULL"));
                    CORE_MFree(tag);
                    break;
                }

#ifdef ENABLE_FACTORY_CARD_STREAMING_SUPPORT
                if(TRUE == VGDRM_Support_IsFactoryCardInserted())
                {
                    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_OpenSession", "Factory card inserted"));

                    if(SESSION_TYPE_PLAYBACK_EXPORT == vg_session->sessionType)
                    {
                        vg_session->sessionType = SESSION_TYPE_PLAYBACK;

                        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_OpenSession",
                                "Factory card inserted - Configure VG session for PLAYBACK instead of PLAYBACK_EXPORT operation"));
                    }
                }
#endif /* ENABLE_FACTORY_CARD_STREAMING_SUPPORT */

                /*Construct the required descriptors */
                actual_session_desc_length = VGSS_ConstructOpenSessionDescriptors(vg_session->sessionType,
                                                                                  session_info,
                                                                                  open_session_desc,
                                                                                  open_session_descp_len);
                /*Request to create session*/
                ret_status = VGSS_CreateSession (open_session_desc,
                                                                   actual_session_desc_length,
                                                                    vg_session);
#if defined (ENABLE_DEMUX_SHARING) && defined (ENABLE_MEDIA_GATEWAY)
                if (ret_status == OK)
                {
                    ret_status = VGSSJoinSessionGroup(vg_session, session_info);
                }
#endif
#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
                if (ret_status == OK)
                {
                    VGCFPRNT_CreateOvetFingerPrint(OFP_SOURCE_ECM,
                                                   vg_session->sessionType,
                                                   vg_session->session_handle,
                                                   &vg_session->vgc_ecm_overt_fp_obj_handle);
                }
#endif
                /*Free the memory allocated to form the sessions descriptors*/
                if (tag != NULL)
                {
                    CORE_MUnlock (tag);
                    CORE_MFree (tag);
                }
            }while(FALSE);

    }
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_OpenSession", "ret_status=%d", ret_status));
    return ret_status;
}

/************************************************************************
*   Function      : VGSS_CreateSession
*   Description  : Opens the Session with VG
*   Parameter   : [IN] open_session_desc - points to the buffer containing information like
*                                            xconnection, asset_id, playback/record etc.. depending on the
*                                            type of xconnection created
*                       [IN] open_session_desc_length - length of open_session_desc buffer
*                       [OUT] session_handle - unique handle to identify the session between
*                                                           casm  and VG session.
*   Returns       :   Descriptor length
*
*************************************************************************/
static STATUS VGSS_CreateSession(UBYTE *open_session_desc,
                                             ULONG open_session_desc_length,
                                             VG_SESSION  *vg_session)
{
    STATUS ret_status = NOT_OK;
    VG_ULONG client_id = 0;
    VG_STATUS vgc_session_status = VGC_SESSION_STATUS_FAIL;

    if(vg_session != NULL)
    {
        VGSS_PrintDescriptorData(open_session_desc, open_session_desc_length);

        client_id = VGSS_GetClientID();
        vgc_session_status = VGC_SESSION_Open (client_id,
                                              open_session_desc_length,
                                              open_session_desc,
                                              (VG_ULONG*)&vg_session->session_handle);
        if(vgc_session_status == VGC_SESSION_STATUS_OK)
        {
            ret_status = OK;
            vg_session->session_state = VG_SESSION_STATE_OPENED;
            vg_session->pmt_request_done = FALSE;

            CORE_NotifyVGSessionStatus(vg_session->xconnection, VG_SESSION_OPEN_STATUS_SUCCESS);

            VGSS_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CreateSession",
                                "session created -  session_handle:  0x%x xconn:  %d",
                                 vg_session->session_handle, vg_session->xconnection));
        }
        else
        {
            VGSS_CASession_RemoveSessionObject (vg_session->session_handle);
            VGSS_CASession_ReturnSessionObjectToPool (vg_session);

            VGSS_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_CreateSession",
                                "session creation failed !!!vg_status=%X", vgc_session_status));

         }
    }
    return ret_status;

}

/*******************************************************************************
 *
 *  Function Name : Action_VGSS_ProcessOpenSession
 *  Description      :
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void Action_VGSS_ProcessOpenSession(void * payload)
{
    CA_PL_VG_SESSION_OPEN *pld = (CA_PL_VG_SESSION_OPEN *)payload;
    BOOLEAN session_allowed = FALSE;
    VG_SESSION *vg_session = NULL;
    STATUS status = NOT_OK;
#ifdef NSK2_NEXUS
    ULONG parser_band;
#endif

    VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Action_VGSS_ProcessOpenSession",
                                                     "Entry xconnection=%d sessionType=%d",
                                                     pld->session_info.xconnection,
                                                     pld->session_info.sessionType));

    if((vg_session = VGSS_CASession_GetSessionObjectByXconnection (pld->session_info.xconnection)) != NULL)
    {
       VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                       "VGSession_ProcessOpenSession",
                                       " Session exists for XCONNECTION : %d ",
                                       pld->session_info.xconnection));

      return;
    }

    vg_session  = VGSS_CASession_GetFreeSessionObjectFromPool();
    if(vg_session != NULL)
    {
        VGSS_CASession_AddSessionObjectToList (vg_session);

        vg_session->xconnection = pld->session_info.xconnection;
        vg_session->sessionType = pld->session_info.sessionType;
        vg_session->drm_protected = pld->session_info.drm_session_info.drm_protected;

        vg_session->event_ref.event_id = 0;
        vg_session->event_ref.service_id = pld->session_info.service_info.service_id;
        vg_session->event_ref.transport_stream_id = pld->session_info.service_info.xponder_id;
        vg_session->event_ref.original_network_id = pld->session_info.service_info.network_id;

        /*Check if maximum active sessions are reached*/
        session_allowed = VGSS_CheckIfSessionAllowed(vg_session->sessionType);
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Action_VGSS_ProcessOpenSession",
                                    "session_allowed=%s", session_allowed?"TRUE":"FALSE"));

        /* Set the DRMA license data for TRANSFER or RESUME_TRANSCODE cases */
        status = VGSS_SetDRMLicense(vg_session, &(pld->session_info));

        if(status != OK)
        {
            VGSS_CASession_RemoveSessionObjectFromList(vg_session);
            VGSS_CASession_ReturnSessionObjectToPool (vg_session);
            CORE_NotifyVGSessionStatus(pld->session_info.xconnection, VG_SESSION_OPEN_STATUS_FAILURE);
        }
        else
        {
            /*Opening session is allowed, so go and open the session*/
            if(session_allowed == TRUE)
            {

#ifdef NSK2_NEXUS /*This code will be removed once VGV approach to pass parser band is finalized*/
                parser_band = HDISHIM_GetParserBand(pld->session_info.xconnection);
                APIMW_SendVGVNexusParserBandHandleToVerifierProcess(parser_band);
#endif

                (void)VGSS_OpenSession(vg_session, &pld->session_info);
            }
            else
            {
                /*Cache the request data*/
                VGSS_CopyRequestData(vg_session, (UBYTE *)&pld->session_info, sizeof(SESSION_INFO));

                /*Max sessions are opened, so mark the session as pending*/
                vg_session->session_state = VG_SESSION_STATE_PENDING;

                VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Action_VGSS_ProcessOpenSession",
                                                                 "move session to VG_SESSION_STATE_PENDING"));
            }
        }
    }

    VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Action_VGSS_ProcessOpenSession", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGSS_SetDRMLicense
 *  Description      : Sets the DRM License data with DRMA
 *
 *  Parameters     : [IN] p_vg_session
 *                        [IN] p_session_info
 *
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static STATUS VGSS_SetDRMLicense(VG_SESSION *p_vg_session, SESSION_INFO *p_session_info)
{
    STATUS status = OK;

    VGSS_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGSS_SetDRMALicense", "Entry"));

    if((NULL != p_vg_session) && (NULL != p_session_info))
    {
        VGSS_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_SetDRMALicense", "p_vg_session->sessionType = %#X",
                p_vg_session->sessionType));

        switch(p_vg_session->sessionType)
        {
            case SESSION_TYPE_DRM_RECORD:
            case SESSION_TYPE_TRANSCODE:
            {
                if(VGSS_APPEND_RECORDING_FLAG & p_session_info->flags)
                {
                    status = VGSS_SetDRMLicenseInfo(p_vg_session, p_session_info);
                }
                break;
            }

            case SESSION_TYPE_DRM_TRANSCODE:
            case SESSION_TYPE_TRANSCODE_EXPORT:
            case SESSION_TYPE_IMPORT:
            {
                status = VGSS_SetDRMLicenseInfo(p_vg_session, p_session_info);
                break;
            }

            case SESSION_TYPE_PLAYBACK_EXPORT:
            {
                if(p_session_info->drm_session_info.drm_protected == TRUE)
                {
                    status = VGSS_SetDRMLicenseInfo(p_vg_session, p_session_info);
                }
                break;
            }

#ifdef ENABLE_PVR_WITH_DRM
            case SESSION_TYPE_DRM_PLAYBACK:
            {
                status = VGSS_SetDRMLicenseInfo(p_vg_session, p_session_info);
                break;
            }
#endif
            default:
            {
                VGSS_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGSS_SetDRMALicense","set DRMA license data not required"));
                break;
            }
        }

    }

    VGSS_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGSS_SetDRMALicense", "Exit"));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : VGSS_SetDRMLicenseInfo
 *  Description      : Sets the DRM License data with DRMA
 *
 *  Parameters     : [IN] p_vg_session
 *                        [IN] p_session_info
 *
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static STATUS VGSS_SetDRMLicenseInfo(VG_SESSION *p_vg_session, SESSION_INFO *p_session_info)
{
    STATUS status = NOT_OK;

#if defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_PVR_WITH_DRM) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
    CA_DRM_LICENSE_INFO license_info = {0}; /* used to get license info from CORE */
    CA_DRM_LICENSE_DATA_LEN drm_license_data_len = {0};
    HANDLE *license_data_tag = NULL;
    HANDLE *trans_license_data_tag = NULL;
    HANDLE *sub_license_index_tag = NULL;
    CA_DRM_LICENSE_IDENTIFIER_INFO drm_license_identifier_info = {0}; /* used to set with DRMA */
    UBYTE license_id_str[CA_DRM_LICENSE_IDENTIFIER_LEN] = {0}; /* used in drm_license_identifier_info */

    VGSS_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGSS_SetDRMLicenseInfo", "Entry"));

    if((NULL != p_vg_session) && (NULL != p_session_info))
    {
        do
        {
            /* Get License data length from CORE */
            if(OK != (STATUS)CORE_GetLicenseDataLength(p_session_info->xconnection, &drm_license_data_len))
            {
                VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_SetDRMLicenseInfo",
                        "CORE_GetLicenseDataLength failed "));
                break;
            }

            /* Allocate memory for license data */
            license_data_tag = (void*)CORE_MAlloc (drm_license_data_len.drm_license_blob_len);

            if(NULL == license_data_tag)
            {
                VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_SetDRMLicenseInfo",
                        "CORE_MAlloc failed "));
                break;
            }

            license_info.p_license_body = (UBYTE*)CORE_MLock (license_data_tag);
            license_info.license_body_length = drm_license_data_len.drm_license_blob_len;

            if(NULL == license_info.p_license_body)
            {
                VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_SetDRMLicenseInfo",
                        "CORE_MLock failed "));
                break;
            }
            /* Allocate memory for transcoding license data*/
            if((VGSS_APPEND_RECORDING_FLAG & p_session_info->flags) && (p_session_info->drm_session_info.drm_protected == TRUE)
                && (p_vg_session->sessionType == SESSION_TYPE_DRM_TRANSCODE))
            {
                trans_license_data_tag = (void*)CORE_MAlloc (drm_license_data_len.drm_license_blob_len);

                if(NULL == trans_license_data_tag)
                {
                    VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_SetDRMLicenseInfo",
                            "CORE_MAlloc failed "));
                    break;
                }

                license_info.p_transcoding_license = (UBYTE*)CORE_MLock (trans_license_data_tag);
                license_info.transcoding_license_body_length = drm_license_data_len.drm_license_blob_len;
                license_info.is_transcode_resume = TRUE;
                if(NULL == license_info.p_transcoding_license)
                {
                    VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_SetDRMLicenseInfo",
                            "CORE_MLock failed "));
                    break;
                }
            }
            /* Allocate memory for sublicense-index */
            sub_license_index_tag = (void*)CORE_MAlloc (drm_license_data_len.drm_sub_license_index_len);

            if(NULL == sub_license_index_tag)
            {
                VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_SetDRMLicenseInfo",
                        "CORE_MAlloc failed "));
                break;
            }

            license_info.p_sublicense_index = (UBYTE*)CORE_MLock (sub_license_index_tag);
            license_info.sublicense_index_length = drm_license_data_len.drm_sub_license_index_len;

            if(NULL == license_info.p_sublicense_index)
            {
                VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_SetDRMLicenseInfo",
                        "CORE_MLock failed "));
                break;
            }

            /* Get the drm license data, length of drm license, sub-license index are IN/OUT parameters */
            if(OK != (STATUS)CORE_GetLicenseData(p_session_info->xconnection, &license_info))
            {
                VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_SetDRMLicenseInfo",
                        "CORE_GetLicenseData failed "));
                break;
            }

            drm_license_identifier_info.length = CA_DRM_LICENSE_IDENTIFIER_LEN;
            drm_license_identifier_info.p_license_identifier_str = license_id_str;

            /* Set the drm license info with DRMA. Expect license_id_str and license obj as outputs */
            if((OK != CA_DRM_SetLicenseInfo(p_vg_session, &license_info, &drm_license_identifier_info))
                || (VGC_DRM_INVALID_OBJECT_HANDLE == p_vg_session->license_object))
            {
                VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_SetDRMLicenseInfo",
                        "CA_DRM_SetLicenseInfo failed, license_object = %#X", p_vg_session->license_object));
                break;
            }

            status = OK;

        }while(0);

        if(NULL != license_data_tag)
        {
            if(NULL != license_info.p_license_body)
            {
                CORE_MUnlock(license_data_tag);
                license_info.p_license_body = NULL;
            }
            CORE_MFree(license_data_tag);
            license_data_tag = NULL;
        }
        if((VGSS_APPEND_RECORDING_FLAG & p_session_info->flags) && (p_session_info->drm_session_info.drm_protected == TRUE)
                && (p_vg_session->sessionType == SESSION_TYPE_DRM_TRANSCODE))
        {
            if(NULL != trans_license_data_tag)
            {
                if(NULL != license_info.p_transcoding_license)
                {
                    CORE_MUnlock(trans_license_data_tag);
                    license_info.p_transcoding_license = NULL;
                }
                CORE_MFree(trans_license_data_tag);
                trans_license_data_tag = NULL;
            }
        }
        if(NULL != sub_license_index_tag)
        {
            if(NULL != license_info.p_sublicense_index)
            {
                CORE_MUnlock(sub_license_index_tag);
                license_info.p_sublicense_index = NULL;
            }
            CORE_MFree(sub_license_index_tag);
            sub_license_index_tag = NULL;
        }
    }

    VGSS_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGSS_SetDRMLicenseInfo", "status = %d", status));
#else
    status = OK;

    /* To avoid warnings */
    p_vg_session = p_vg_session;
    p_session_info = p_session_info;
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : Action_VGSS_ProcessCloseSession
 *  Description      : Closes an already opened VG session
 *
 *  Parameters     : [IN]void * payload
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
STATUS Action_VGSS_ProcessCloseSession(void *payload)
{
    STATUS ret_status = NOT_OK;
    VG_SESSION *vg_session = NULL;
    CA_PL_VG_SESSION_CLOSE *pld = (CA_PL_VG_SESSION_CLOSE *)payload;

    VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Action_VGSS_ProcessCloseSession", "Entry"));

    vg_session = VGSS_CASession_GetSessionObjectByXconnection (pld->xconnection);

    if (vg_session != NULL)
    {
        if (vg_session->session_state == VG_SESSION_STATE_OPENED)
        {
#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
        VGCFPRNT_DestroyOvetFingerPrint(vg_session->session_handle, vg_session->vgc_ecm_overt_fp_obj_handle);
#endif

            /* Close the VG Session for the given xconnection  */
            if(VGC_SESSION_STATUS_OK == VGC_SESSION_Close (vg_session->session_handle))
            {
                ret_status = OK;

                VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                    "Action_VGSS_ProcessCloseSession",
                                    " VG Session Closed for Session - Handle : 0x%x, pld->xconnection - 0x%x",
                                    vg_session->session_handle,pld->xconnection));
            }
            else
            {
                 VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                    "Action_VGSS_ProcessCloseSession",
                                    "Error While Closing Session with VGSession - Session_Handle: 0x%x, pld->xconnection - 0x%x",
                                    vg_session->session_handle,pld->xconnection));
            }
        }
        else
        {
            VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "Action_VGSS_ProcessCloseSession",
                               "Session is not opened for xconnection: 0x%x So entering here",
                               pld->xconnection));
            /* Remove the session object from the list if the session state is VG_SESSION_STATE_PENDING (or other than VG_SESSION_STATE_OPENED) */
            VGSS_CASession_RemoveSessionObjectFromList(vg_session);
        }
    }

    if(NOT_OK == ret_status)
    {
        /* Posting the semaphore for all the cases where ACK will not be coming from verifier */
        OSSemPost(f_svm_vgc_sync_sem);
    }
    VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Action_VGSS_ProcessCloseSession", "Exit ret_status=%d", ret_status));
    return ret_status;
}

/************************************************************************
*   Function      : CA_OpenSession
*   Description  : Opens the Session with VGV
*   Parameter   : [IN] session_info - points to the SESSION_INFO structure
*                                           -contains xconnection information for LIVE service
*                       [OUT] session_handle - unique handle to identify the session between
*                                                           casm  and VG session
*   Returns       :   Descriptor length
*
*************************************************************************/
void  CA_OpenSession (SESSION_INFO *session_info)
{
    CA_PL_VG_SESSION_OPEN open_session_info;
    STATUS status = NOT_OK;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_OpenSession", "Entry"));
    memcpy(&open_session_info.session_info, session_info, sizeof(SESSION_INFO));
    status = SendCasmEventDlyLoop(CA_EV_VG_SESSION_OPEN, &open_session_info, sizeof(CA_PL_VG_SESSION_OPEN));
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_OpenSession", "status=%d", status));
    status = status;
}

/*******************************************************************************
 *
 *  Function Name : CA_CloseSession
 *  Description      : Closes an already opened VG session
 *
 *  Parameters     : [IN]session_handle - session_handle to identify the session
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
void CA_CloseSession (ULONG xconnection)
{
    CA_PL_VG_SESSION_CLOSE pl_session_close;
    UBYTE err = 0;
    int post_status = NOT_OK;
    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CA_CloseSession","xconnection=%d", xconnection));
    pl_session_close.xconnection = xconnection;
    f_svm_vgc_close_xconn = xconnection;

    post_status = SendCasmEvent(CA_EV_VG_SESSION_CLOSE, &pl_session_close, sizeof(CA_PL_VG_SESSION_CLOSE));
    if (OK == post_status)
    {
        /* Pend on semaphore if event to casm task has been sucessfully posted */
        OSSemPend(f_svm_vgc_sync_sem,0,&err);
        f_svm_vgc_close_xconn = INVALID_XCONNECTION;
    }
    else
    {
        /* Post status Failed */
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CA_CloseSession","post_status : %d (0x%x)",post_status,post_status));
        f_svm_vgc_close_xconn = INVALID_XCONNECTION;
    }

}

/*******************************************************************************
 *
 *  Function Name : CA_UpdateLicenseData
 *  Description   : Updates the license data for the Xconnection
 *
 *  Parameters    : [IN]xconnection - xconnection number to identify the session
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void CA_UpdateLicenseData (ULONG xconnection)
{
    CA_PL_VG_UPDATE_LICENSE pl_session_license_update;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_UpdateLicenseData", "xconnection=%d", xconnection));
    pl_session_license_update.xconnection = xconnection;
    (void)SendCasmEvent(CASM_EV_VG_LICENSE_UPDATE, &pl_session_license_update, sizeof(CA_PL_VG_UPDATE_LICENSE));
}

#ifdef ENABLE_DRM_SUPPORT
/*******************************************************************************
 *
 *  Function Name : Action_VGSS_UpdateLicenseData
 *  Description   : Updates the license data to VGDRM
 *
 *  Parameters    : Xconnection
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
void Action_VGSS_UpdateLicenseData(void * payload)
{
#if defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_PVR_WITH_DRM) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
    VG_SESSION *p_session_info = NULL;
    CA_PL_VG_UPDATE_LICENSE *pld = (CA_PL_VG_UPDATE_LICENSE *)payload;
    CA_DRM_LICENSE_INFO license_info = {0}; /* used to get license info from CORE */
    CA_DRM_LICENSE_DATA_LEN drm_license_data_len = {0};
    HANDLE *license_data_tag = NULL;
    HANDLE *sub_license_index_tag = NULL;

    VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Action_VGSS_UpdateLicenseData", "Entry"));


    do
    {
        p_session_info = VGSS_CASession_GetSessionObjectByXconnection(pld->xconnection);

        if (p_session_info == NULL)
        {
            VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Action_VGSS_UpdateLicenseData",
                    "VGSS_CASession_GetSessionObjectByXconnection failed "));
            break;
        }

        if (p_session_info->license_object == VGC_DRM_INVALID_OBJECT_HANDLE)
        {
            VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Action_VGSS_UpdateLicenseData",
                    "license_object handle is invalid"));
            break;
        }

#if defined(ENABLE_DRM_ABR) || defined (ENABLE_SYNC_AND_GO) || defined(ENABLE_PVR_WITH_DRM) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)

        /* Get License data length from CORE */
        if(OK != (STATUS)CORE_GetLicenseDataLength(p_session_info->xconnection, &drm_license_data_len))
        {
            VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Action_VGSS_UpdateLicenseData",
                    "CORE_GetLicenseDataLength failed "));
            break;
        }
#endif

        /* Allocate memory for license data */
        license_data_tag = (void*)CORE_MAlloc (drm_license_data_len.drm_license_blob_len);

        if(NULL == license_data_tag)
        {
            VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Action_VGSS_UpdateLicenseData",
                    "CORE_MAlloc failed "));
            break;
        }

        license_info.p_license_body = (UBYTE*)CORE_MLock (license_data_tag);
        license_info.license_body_length = drm_license_data_len.drm_license_blob_len;

        if(NULL == license_info.p_license_body)
        {
            VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Action_VGSS_UpdateLicenseData",
                    "CORE_MLock failed "));
            break;
        }

        /* Allocate memory for sublicense-index */
        sub_license_index_tag = (void*)CORE_MAlloc (drm_license_data_len.drm_sub_license_index_len);

        if(NULL == sub_license_index_tag)
        {
            VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Action_VGSS_UpdateLicenseData",
                    "CORE_MAlloc failed "));
            break;
        }

        license_info.p_sublicense_index = (UBYTE*)CORE_MLock (sub_license_index_tag);
        license_info.sublicense_index_length = drm_license_data_len.drm_sub_license_index_len;

        if(NULL == license_info.p_sublicense_index)
        {
            VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Action_VGSS_UpdateLicenseData",
                    "CORE_MLock failed "));
            break;
        }

#if defined(ENABLE_DRM_ABR) || defined (ENABLE_SYNC_AND_GO) || defined(ENABLE_PVR_WITH_DRM) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
        /* Get the drm license data, length of drm license, sub-license index are IN/OUT parameters */
        if(OK != (STATUS)CORE_GetLicenseData(p_session_info->xconnection, &license_info))
        {
            VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Action_VGSS_UpdateLicenseData",
                    "CORE_GetLicenseData failed "));
            break;
        }
#endif

        /* Update the license data */
        if(OK != CA_DRM_SetLicensedata(p_session_info,
                                       &license_info))
        {
            VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Action_VGSS_UpdateLicenseData",
                    "CA_DRM_SetLicensedata failed update license failed"));
        }
    } while (0);

    if(NULL != license_data_tag)
    {
        if(NULL != license_info.p_license_body)
        {
            CORE_MUnlock(license_data_tag);
            license_info.p_license_body = NULL;
        }
        CORE_MFree(license_data_tag);
        license_data_tag = NULL;
    }

    if(NULL != sub_license_index_tag)
    {
        if(NULL != license_info.p_sublicense_index)
        {
            CORE_MUnlock(sub_license_index_tag);
            license_info.p_sublicense_index = NULL;
        }
        CORE_MFree(sub_license_index_tag);
        sub_license_index_tag = NULL;
    }

    VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Action_VGSS_UpdateLicenseData", "Exit"));
#else

    /* Added to avoid compiler warnings */
    payload = payload;
    VGSS_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Action_VGSS_UpdateLicenseData", "Function stubbed"));

#endif
}

#endif

/************************************************************************
*   Function     : VGSS_UpdateCAViewingProblemInSession
*   Description  : Updates the CA Viewing problem in session.
*   Parameter    : [IN] x_connection - xconnection to the be used to find the session
*                  [IN] ca_viewing_problem - viewing problem to be updated in vg session
*   Returns      : void
*
*************************************************************************/
void VGSS_UpdateCAViewingProblemInSession(ULONG x_connection, ULONG ca_viewing_problem)
{
    VG_SESSION *vg_session;

    vg_session = VGSS_CASession_GetSessionObjectByXconnection(x_connection);
    if(vg_session != NULL)
    {
        vg_session->ca_viewing_problem = ca_viewing_problem;
    }
    else
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGSS_UpdateCAViewingProblemInSession", "vg_session not found x_connection %u ca_viewing_problem 0x%x",
                    x_connection,
                    ca_viewing_problem));
    }
}

