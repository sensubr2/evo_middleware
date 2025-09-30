/*
 * Copyright (c) NDS Limited 2005-2011
 *
 * PROPRIETARY & CONFIDENTIAL
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

#include <http_sac_ca_drm.h>
#include <http_dbg.h>
#include <http_mem.h>
#include <http_sac_accessors.h>
#include <http_libcurl.h>

/***************************************************************/

/**************** VGC Management ************************/
/* CA DRM initialization */
SYSTEM_STATUS HTTP_SAC_CA_DRM_Init(HTTP_SAC_SESSION_INFO *backChanHdl)
{
    SYSTEM_STATUS l_status = HTTP_API_E_INTERNAL_ERROR;

    DBG_ENTER(("HTTP_SAC_CA_DRM_Init"));

    switch (backChanHdl->sac_session_config.sac_type)
    {
        case SAC_SESSION_TYPE_2_0:
        {
            if (CA_VGDRM_STATUS_OK == CA_DRM_CreateSACSession(&(backChanHdl->sac_session_config),
                                                           &(backChanHdl->sac_session_handle)))
            {
                l_status = HTTP_API_E_OK;
            }
            break;
        }
        default:
        {
            DBG_PRINT_E(("Unknown security_scheme (%u)", (uint32_t)backChanHdl->sac_session_config.sac_type));
        }
    }

    DBG_RETURN(("HTTP_SAC_CA_DRM_Init"), l_status);
}

/* VGC Termination */
SYSTEM_STATUS HTTP_SAC_CA_DRM_Term(HTTP_SAC_SESSION_INFO backChanHdl)
{
    SYSTEM_STATUS l_status = HTTP_API_E_INTERNAL_ERROR;
    SAC_SESSION_TYPE sac_session_type = SAC_SESSION_TYPE_UNKNOWN;
    SAC_SESSION_HANDLE drm_session_handle = 0U;

    DBG_ENTER(("HTTP_SAC_CA_DRM_Term"));

    sac_session_type    = backChanHdl.sac_session_config.sac_type;
    drm_session_handle =  backChanHdl.sac_session_handle;

    if(CA_VGDRM_STATUS_OK == CA_DRM_DestroySACSession(sac_session_type, drm_session_handle))
    {
        l_status = HTTP_API_E_OK;
    }

    DBG_RETURN(("HTTP_SAC_CA_DRM_Term"), l_status);
}

/********************************************************************************/
