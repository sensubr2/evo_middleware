/**************************************************************************************************
*  Copyright (c) 2013  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
***************************************************************************************************
*
*  Project Name             :   Generic SAC Interface
*  Task/Module Name     :   SAC implementation
*  File Name                  :   sac_support_client.c
*  Author                      :   Sandesh Shivalingaiah
*  Originated                 :
*
*  Description                :  Implementation for SAC support
*
***************************************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:    $$Author:     $$Date:     $
*
**************************************************************************************************/

/*
***************************************************************************************************
                    INCLUDES
***************************************************************************************************
*/
/* General includes */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "_n3t008.h"
#include "netutils.h"
#include "vgc_drm.h"
#include "vgc_drm_status.h"
#include "system_common.h"

/* Intramodule includes */
#include "ca_core.h"
#include "vg_common.h"
#include "sac_support.h"
#include "vg_drm.h"
#include "sac_support_internal.h"

/* Static functions */
#ifdef ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
static STATUS ValidateSAC2DecryptInputParams(SAC2_DECRYPTION_INFO *p_sac2_decrypt_info);
static STATUS ValidateSAC2EncryptInputParams(SAC2_ENCRYPTION_INFO *p_sac2_encrypt_info);
#endif /* ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT */

/*
***************************************************************************************************
*                                   Static function definitions                                   *
***************************************************************************************************
*/

#ifdef ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
/**************************************************************************************************
 *
 *  Function Name   :ValidateSAC2EncryptInputParams
 *  Description     : This is used to validate SAC2 Encrypt input parameters
 *
 *  Parameters      :[IN]: p_sac2_encrypt_info
 *
 *  Changes         : none
 *  Returns         : STATUS
 *
 **************************************************************************************************/
static STATUS ValidateSAC2EncryptInputParams(SAC2_ENCRYPTION_INFO *p_sac2_encrypt_info)
{
    STATUS ret_status = NOT_OK;

    do
    {
        if(NULL == p_sac2_encrypt_info)
        {
            break;
        }

        if(NULL == p_sac2_encrypt_info->p_sac2_packet_info)
        {
            break;
        }

        if(NULL == p_sac2_encrypt_info->p_sac2_session_config)
        {
            break;
        }

        if(NULL == p_sac2_encrypt_info->p_sac2_session_config->target_url)
        {
            break;
        }
        ret_status = OK;
    } while(FALSE);

    return ret_status;
}

/**************************************************************************************************
 *
 *  Function Name   :ValidateSAC2DecryptInputParams
 *  Description     : This is used to validate SAC2 Decrypt input parameters
 *
 *  Parameters      : [IN]: p_sac_decryption_info
 *
 *  Changes         : none
 *  Returns         : STATUS
 *
 **************************************************************************************************/
static STATUS ValidateSAC2DecryptInputParams(SAC2_DECRYPTION_INFO *p_sac2_decrypt_info)
{
    STATUS ret_status = NOT_OK;

    do
    {
        if(NULL == p_sac2_decrypt_info)
        {
            break;
        }

        if(NULL == p_sac2_decrypt_info->sac2_packet_info.http_headers_info)
        {
            break;
        }
        ret_status = OK;
    } while(FALSE);

    return ret_status;
}
#endif /* ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT */

/*
***************************************************************************************************
                    FUNCTION DEFINITIONS
***************************************************************************************************
*/
/***************************************************************************************************
 *
 *  Function Name : CA_DRM_CreateSACSession
 *  Description      : This is called by the client to create SAC session. For SAC2, it is synchronous. For SAC4 it is asynchronous
 *
 *  Parameters     : [IN]: p_sac_session_config
 *                        [OUT]: p_session_handle
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 **************************************************************************************************/
CA_VGDRM_STATUS CA_DRM_CreateSACSession(SAC_SESSION_CONFIG *p_sac_session_config,
                                                SAC_SESSION_HANDLE *p_session_handle)
{
    CA_VGDRM_STATUS vg_status                   = CA_VGDRM_STATUS_FAIL;
#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT
    SAC4_SESSION_CONFIG *p_sac4_session_config  = NULL;
#endif /* ENABLE_SECURE_HOME_NETWORK_SUPPORT */

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_DRM_CreateSACSession",
            "Entry"));

    /* Validate inputs */
    if((NULL == p_sac_session_config) || (NULL == p_session_handle))
    {
        SAC_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CA_DRM_CreateSACSession",
                "Invalid input. p_sac_session_config is %s, p_session_handle is %s!!!",
                ((NULL==p_sac_session_config)?"NULL!!!":"OK"),
                ((NULL==p_session_handle)?"NULL!!!":"OK")));

        vg_status = CA_VGDRM_STATUS_INVALID_REQUEST;
    }
    else
    {
        switch(p_sac_session_config->sac_type)
        {
            case SAC_SESSION_TYPE_2_0:
            {
#ifdef ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
                /* Create SAC2 session handle */
                vg_status = VGDRM_Support_CreateSAC2Session(p_session_handle);
#else
                vg_status= CA_VGDRM_STATUS_NOT_SUPPORTED;
#endif /* ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT */
                break;
            }

            case SAC_SESSION_TYPE_4_0:
            {
#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT
                p_sac4_session_config = p_sac_session_config->sac_config.p_sac4_session_config;

                /* Validate SAC4 specific parameters */
                vg_status = VGDRM_Support_ValidateSAC4SessionInfo(p_sac4_session_config);

                if(CA_VGDRM_STATUS_OK == vg_status)
                {
                    /* Create SAC4 session */
                    vg_status = VGDRM_Support_CreateSAC4Session(p_sac4_session_config,
                                                (VGC_DRM_HANDLE*)p_session_handle);
                }
#else
                vg_status = CA_VGDRM_STATUS_NOT_SUPPORTED;
#endif /* ENABLE_SECURE_HOME_NETWORK_SUPPORT */
                break;
            }

            case SAC_SESSION_TYPE_4_1:
            {
                /* Future requirement */
                vg_status = CA_VGDRM_STATUS_NOT_IMPLEMENTED;
                break;
            }

            default:
            {
                /* Unknown SAC type */
                SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DRM_CreateSACSession",
                        "Unknown SAC type!!!"));

                vg_status = CA_VGDRM_STATUS_INVALID_REQUEST;
                break;
            }
         }
    }

    SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "<- CA_DRM_CreateSACSession",
            "Exit vg_status=%d", vg_status));

    return vg_status;
}


/**************************************************************************************************
 *
 *  Function Name : CA_DRM_DestroySACSession
 *  Description      : This is called by core to destroy SAC session.
 *
 *  Parameters     : [IN]: sac_type
 *                        [IN]: session_handle
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 **************************************************************************************************/
CA_VGDRM_STATUS CA_DRM_DestroySACSession(SAC_SESSION_TYPE sac_type,
                                                SAC_SESSION_HANDLE session_handle)
{
    CA_VGDRM_STATUS vg_status = CA_VGDRM_STATUS_FAIL;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_DRM_DestroySACSession",
            "Entry"));

    /* Validate inputs */
    if(VGC_DRM_INVALID_OBJECT_HANDLE == session_handle)
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_DestroySACSession",
                "invalid input. VGC_DRM_INVALID_OBJECT_HANDLE passed!!!"));

        vg_status = CA_VGDRM_STATUS_INVALID_REQUEST;
    }
    else
    {
        switch(sac_type)
        {
            case SAC_SESSION_TYPE_2_0:
            {
#ifdef ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
                /* Destroy SAC2 session handle */
                vg_status = VGDRM_Support_DestroySAC2SessionHandle(session_handle);
#else
                vg_status = CA_VGDRM_STATUS_NOT_SUPPORTED;
#endif /* ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT */
                break;
            }

            case SAC_SESSION_TYPE_4_0:
            {
#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT
                /* Destroy SAC$ session */
                vg_status = VGDRM_Support_DestroySAC4Session(session_handle);
#else
                vg_status = CA_VGDRM_STATUS_NOT_SUPPORTED;
#endif /* ENABLE_SECURE_HOME_NETWORK_SUPPORT */
                break;
            }

            case SAC_SESSION_TYPE_4_1:
            {
                /* Future requirement */
                vg_status = CA_VGDRM_STATUS_NOT_IMPLEMENTED;
                break;
            }

            default:
            {
                /* Unknown SAC type */
                SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DRM_DestroySACSession",
                        "Unknown SAC type!!!"));

                vg_status = CA_VGDRM_STATUS_INVALID_REQUEST;
                break;
            }
         }
    }
    SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "<- CA_DRM_DestroySACSession",
            "Exit vg_status=%d", vg_status));

    return vg_status;
}

/***************************************************************************************************
 *
 *  Function Name : CA_DRM_EncryptPacket
 *  Description      : This is called by the client to encrypt the message.
 *
 *  Parameters     : [IN]: session_handle
 *                        [IN]: p_sac_decryption_info
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 **************************************************************************************************/
CA_VGDRM_STATUS CA_DRM_EncryptPacket(SAC_SESSION_HANDLE session_handle,
                                            SAC_ENCRYPTION_INFO *p_sac_encryption_info)
{
    CA_VGDRM_STATUS vg_status            = CA_VGDRM_STATUS_FAIL;
#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT
    SAC4_CRYPTO_INFO *p_sac4_crypto_info = NULL;
#endif /* ENABLE_SECURE_HOME_NETWORK_SUPPORT */
#ifdef ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
    SAC2_ENCRYPTION_INFO *p_sac2_encrypt_info = NULL;
#endif /* ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT */
    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_DRM_EncryptPacket",
            "Entry"));

    if((VGC_DRM_INVALID_OBJECT_HANDLE == session_handle) ||
       (NULL == p_sac_encryption_info))
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_EncryptPacket",
                "invalid input. session_handle is %s, p_sac_encryption_info is %s",
                ((VGC_DRM_INVALID_OBJECT_HANDLE == session_handle)?"VGC_DRM_INVALID_OBJECT_HANDLE!!!":"OK"),
                ((NULL == p_sac_encryption_info)?"NULL!!!":"OK")));

        vg_status = CA_VGDRM_STATUS_INVALID_REQUEST;
    }
    else
    {
        switch(p_sac_encryption_info->session_type)
        {
            case SAC_SESSION_TYPE_2_0:
            {
#ifdef ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
                p_sac2_encrypt_info = p_sac_encryption_info->encryption_info.p_sac2_encrypt_info;

                /* Encrypt SAC2 data */
                if(OK == ValidateSAC2EncryptInputParams(p_sac2_encrypt_info))
                {
                    vg_status = VGDRM_Support_EncryptSAC2Packet(session_handle,
                                                                p_sac2_encrypt_info);
                }
                else
                {
                    SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_EncryptPacket",
                            "Validation of I/P params of SAC2 encryption failed"));
                    vg_status = CA_VGDRM_STATUS_INVALID_REQUEST;
                }
#else
                vg_status = CA_VGDRM_STATUS_NOT_SUPPORTED;
#endif /* ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT */
                break;
            }

            case SAC_SESSION_TYPE_4_0:
            {
#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT
                p_sac4_crypto_info = p_sac_encryption_info->encryption_info.p_sac4_crypto_info;

                /* Validate SAC4 specific encryption parameters */
                vg_status = VGDRM_Support_ValidateSAC4CryptoInfo(p_sac4_crypto_info);

                if(CA_VGDRM_STATUS_OK == vg_status)
                {
                    /* Encrypt SAC4 data */
                    vg_status = VGDRM_Support_EncryptHomeNetworkMessage(session_handle,
                                                                    p_sac4_crypto_info);
                }
#else
                vg_status = CA_VGDRM_STATUS_NOT_SUPPORTED;
#endif /* ENABLE_SECURE_HOME_NETWORK_SUPPORT */
                break;
            }

            case SAC_SESSION_TYPE_4_1:
            {
                /* Future requirement */
                vg_status = CA_VGDRM_STATUS_NOT_IMPLEMENTED;
                break;
            }

            default:
            {
                /* Unknown SAC type */
                SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DRM_EncryptPacket",
                        "Unknown SAC type!!!"));

                vg_status = CA_VGDRM_STATUS_INVALID_REQUEST;
                break;
            }
        }
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CA_DRM_EncryptPacket",
            "vg_status = %d", vg_status));

    return vg_status;
}


/**************************************************************************************************
 *
 *  Function Name : CA_DRM_DecryptPacket
 *  Description      : This is called by core to encrypt the message.
 *
 *  Parameters     : [IN]: session_handle
 *                        [IN]: p_sac_decryption_info
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 **************************************************************************************************/
CA_VGDRM_STATUS CA_DRM_DecryptPacket(SAC_SESSION_HANDLE session_handle,
                                            SAC_DECRYPTION_INFO *p_sac_decryption_info)
{
    CA_VGDRM_STATUS vg_status            = CA_VGDRM_STATUS_FAIL;
#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT
    SAC4_CRYPTO_INFO *p_sac4_crypto_info = NULL;
#endif /* ENABLE_SECURE_HOME_NETWORK_SUPPORT */
#ifdef ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
    SAC2_DECRYPTION_INFO *p_sac2_decrypt_info = NULL;
#endif /* ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT */
    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_DRM_DecryptPacket",
            "Entry"));

    if((VGC_DRM_INVALID_OBJECT_HANDLE == session_handle) ||
       (NULL == p_sac_decryption_info))
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_DecryptPacket",
                "invalid input. session_handle is %s, p_sac_decryption_info is %s",
                ((VGC_DRM_INVALID_OBJECT_HANDLE == session_handle)?"VGC_DRM_INVALID_OBJECT_HANDLE!!!":"OK"),
                ((NULL == p_sac_decryption_info)?"NULL!!!":"OK")));

        vg_status = CA_VGDRM_STATUS_INVALID_REQUEST;
    }
    else
    {
        switch(p_sac_decryption_info->session_type)
        {
            case SAC_SESSION_TYPE_2_0:
            {
#ifdef ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
                p_sac2_decrypt_info = p_sac_decryption_info->decryption_info.p_sac2_decrypt_info;

                /* Decrypt SAC2 data */
                if(OK == ValidateSAC2DecryptInputParams(p_sac2_decrypt_info))
                {
                    vg_status = VGDRM_Support_DecryptSAC2Packet(session_handle,
                                                                    p_sac2_decrypt_info);
                }
                else
                {
                    SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_EncryptPacket",
                            "Validation of I/P params of SAC2 Decryption failed"));
                    vg_status = CA_VGDRM_STATUS_INVALID_REQUEST;
                }
#else
                vg_status = CA_VGDRM_STATUS_NOT_SUPPORTED;
#endif /* ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT */
                break;
            }

            case SAC_SESSION_TYPE_4_0:
            {
#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT
                p_sac4_crypto_info = p_sac_decryption_info->decryption_info.p_sac4_crypto_info;

                /* Validate SAC4 specific decryption parameters */
                vg_status = VGDRM_Support_ValidateSAC4CryptoInfo(p_sac4_crypto_info);

                if(CA_VGDRM_STATUS_OK == vg_status)
                {
                    /* Encrypt SAC4 data */
                    vg_status = VGDRM_Support_DecryptHomeNetworkMessage(session_handle,
                                                                    p_sac4_crypto_info);
                }
#else
                vg_status = CA_VGDRM_STATUS_NOT_SUPPORTED;
#endif /* ENABLE_SECURE_HOME_NETWORK_SUPPORT */
                break;
            }

            case SAC_SESSION_TYPE_4_1:
            {
                /* Future requirement */
                vg_status = CA_VGDRM_STATUS_NOT_IMPLEMENTED;
                break;
            }

            default:
            {
                /* Unknown SAC type */
                SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DRM_DecryptPacket",
                        "Unknown SAC type!!!"));

                vg_status = CA_VGDRM_STATUS_INVALID_REQUEST;
                break;
            }
        }
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CA_DRM_DecryptPacket",
            "vg_status = %d", vg_status));

    return vg_status;
}

#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT
/**************************************************************************************************
 *
 *  Function Name : CA_DRM_JoinRunningSessionById
 *  Description      : This is called by core to join a running session id
 *
 *  Parameters     : [IN]: p_sac4_join_session_by_id_info
 *                        [OUT]: p_session_handle
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 **************************************************************************************************/
CA_VGDRM_STATUS CA_DRM_JoinRunningSessionById(SAC4_JOIN_SESSION_BY_ID_INFO *p_sac4_join_session_by_id_info,
                                                        SAC_SESSION_HANDLE *p_session_handle)
{
    CA_VGDRM_STATUS vg_status = CA_VGDRM_STATUS_FAIL;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_DRM_JoinRunningSessionById",
            "Entry"));

    /* Validate inputs */
    if((NULL == p_session_handle) || (NULL == p_sac4_join_session_by_id_info))
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_JoinRunningSessionById",
                "Invalid input. p_session_handle is NULL"));

        vg_status = CA_VGDRM_STATUS_INVALID_REQUEST;
    }
    else
    {
        vg_status = VGDRM_Support_JoinRunningSessionById(p_sac4_join_session_by_id_info,
                                                        (VGC_DRM_HANDLE*)p_session_handle);
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CA_DRM_JoinRunningSessionById",
            "vg_status = %d", vg_status));

    return vg_status;
}

/**************************************************************************************************
 *
 *  Function Name : CA_DRM_PerformProximityCheck
 *  Description      : This is called by core to perform proximity check.
 *                         Status is returned asynchronously via session CB.
 *
 *  Parameters     : [IN]: session_handle
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 **************************************************************************************************/
CA_VGDRM_STATUS CA_DRM_PerformProximityCheck(SAC_SESSION_HANDLE session_handle)
{
    CA_VGDRM_STATUS vg_status = CA_VGDRM_STATUS_FAIL;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_DRM_PerformProximityCheck",
            "Entry"));

    /* Check if invalid session_handle passed */
    if(VGC_DRM_INVALID_OBJECT_HANDLE == session_handle)
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_PerformProximityCheck",
                "Invalid object handle passed!!!"));

        vg_status = CA_VGDRM_STATUS_INVALID_REQUEST;
    }
    else
    {
        vg_status = VGDRM_Support_PerformProximityCheck(session_handle);
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CA_DRM_PerformProximityCheck",
            "vg_status = %d", vg_status));

    return vg_status;
}

/**************************************************************************************************
 *
 *  Function Name : CA_DRM_GetSessionId
 *  Description      : This is called by core to get session id
 *
 *  Parameters     : [IN]: session_handle
 *                        [OUT]: p_session_id
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 **************************************************************************************************/
CA_VGDRM_STATUS CA_DRM_GetSessionId(SAC_SESSION_HANDLE session_handle,
                                            ULONG *p_session_id)
{
    CA_VGDRM_STATUS vg_status = CA_VGDRM_STATUS_FAIL;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_DRM_GetSessionId",
            "Entry"));

    /* Check if invalid session_handle passed */
    if((VGC_DRM_INVALID_OBJECT_HANDLE == session_handle) || (NULL == p_session_id))
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_GetSessionId",
                "Invalid inputs!!! session_handle is %s, p_session_id is %s",
                ((VGC_DRM_INVALID_OBJECT_HANDLE == session_handle)?"VGC_DRM_INVALID_OBJECT_HANDLE":"OK"),
                ((NULL == p_session_id)?"NULL":"OK")));

        vg_status = CA_VGDRM_STATUS_INVALID_REQUEST;
    }
    else
    {
        vg_status = VGDRM_Support_GetSessionId(session_handle, p_session_id);

        SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CA_DRM_GetSessionId",
                "*p_session_id = %d", *p_session_id));
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CA_DRM_GetSessionId",
            "vg_status = %d", vg_status));

    return vg_status;
}

/*******************************************************************************
 *
 *  Function Name : CA_DRM_GetProximityInfo
 *  Description   : This is called by the client to fetch the proximity check info.
 *
 *  Parameters    : [IN]: session_handle
 *                  [OUT]: p_proximity_info
 *  Changes       : none
 *  Returns       : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS CA_DRM_GetProximityInfo(SAC_SESSION_HANDLE session_handle,
    PROXIMITY_CHECK_INFO *p_proximity_info)
{
    CA_VGDRM_STATUS vg_status = CA_VGDRM_STATUS_FAIL;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_DRM_GetProximityInfo",
            "Entry"));

    /* Check if invalid session_handle passed */
    if((VGC_DRM_INVALID_OBJECT_HANDLE == session_handle) || (NULL == p_proximity_info))
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_GetProximityInfo",
                "Invalid inputs!!! session_handle is %s, p_proximity_info is %s",
                ((VGC_DRM_INVALID_OBJECT_HANDLE == session_handle)?"VGC_DRM_INVALID_OBJECT_HANDLE":"OK"),
                ((NULL == p_proximity_info)?"NULL":"OK")));

        vg_status = CA_VGDRM_STATUS_INVALID_REQUEST;
    }
    else
    {
        vg_status = VGDRM_Support_GetProximityInfo(session_handle, p_proximity_info);
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CA_DRM_GetProximityInfo",
            "vg_status = %d", vg_status));

    return vg_status;
}

/*******************************************************************************
 *
 *  Function Name : CA_DRM_GetCurrentProximityInfo
 *  Description   : This is called by the client to fetch the current proximity info.
 *
 *  Parameters    : [OUT]: no_of_proximity_info
 *                  [OUT]: p_proximity_info
 *  Changes       : none
 *  Returns       : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS CA_DRM_GetCurrentProximityInfo(UBYTE *no_of_proximity_info, PROXIMITY_CHECK_INFO *p_proximity_info)
{
    CA_VGDRM_STATUS vg_status = CA_VGDRM_STATUS_FAIL;

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> CA_DRM_GetCurrentProximityInfo",
            "Entry"));

    if(NULL == p_proximity_info)
    {
        SAC_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_DRM_GetCurrentProximityInfo",
                "Invalid inputs!!! p_proximity_info is NULL"));
        vg_status = CA_VGDRM_STATUS_INVALID_REQUEST;
    }
    else
    {
        vg_status = VGDRM_Support_GetCurrentProximityInfo(no_of_proximity_info, p_proximity_info);
    }

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- CA_DRM_GetCurrentProximityInfo",
            "vg_status = %d", vg_status));

    return vg_status;
}

UBYTE CA_DRM_GetMaxNoOfSACObjectSupported(void)
{
    return NUM_OF_SAC_OBJECTS;
}
#endif /* ENABLE_SECURE_HOME_NETWORK_SUPPORT */

