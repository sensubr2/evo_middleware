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
*  Project Name        :    Generic DRM Interface
*  Task/Module Name    :    SAC Initialisation and Configuration
*  File Name           :    vg_common.c
*  Author              :    Raviraj Bhat
*  Originated          :
*
*  Description         :    This file contains the common routunes used by DRM and DSAM
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:    $$Author:     $$Date:     $
*
******************************************************************************/

/* General includes */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "type.h"

/* API includes */
#include "apicagen.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "caoshndl.h"
#include "coredbg.h"
#include "_n3t008.h"
#include "netutils.h"
#include "sac_support.h"
#include "vgc_drm.h"
#include "vgc_drm_status.h"
#include "vgc_dsam.h"

/* Intramodule includes */
#include "ca_core.h"
#include "gca_int.h"
#include "vg_common.h"
#include "vg_util.h"
#include "vg_drm.h"
#include "vg_dsam.h"
#include "casm_ev.h"
#include "vgc_api.h"
#include "vgc_common.h"
#include "vg_cadrm_api.h"
#include "vg_session.h"
#include "vg_freelist.h"
#include "vgc_parental.h"

#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"

/*******************************************************************************
 *
 *  Function Name : VGC_GetParentalRating
 *  Description   : This function Extract the parental rating from VG Session.
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
STATUS VGC_GetParentalRating( UBYTE *desc_data, ULONG desc_list_length,
                              ULONG ca_condition_identifier, UBYTE *p_rating)
{
    VGC_API_Handle obj_handle;
    VGC_API_STATUS status = VGC_API_STATUS_FAIL;
    STATUS ret_status = NOT_OK;

    do
    {
        if (VGC_API_STATUS_OK != (status = VGC_API_ContentCaInfo_CreateObject(&obj_handle)))
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGC_GetParentalRating",
                "VGC_API_ContentCaInfo_CreateObject  failed %d", status));
            break;
        }

         if (VGC_API_STATUS_OK != (status = VGC_API_ContentCaInfo_SetBlob(obj_handle, desc_data , desc_list_length )))
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGC_GetParentalRating",
                "VGC_API_ContentCaInfo_SetBlob  failed %d", status));
            break;
        }

        if (VGC_API_STATUS_OK != (status = VGC_API_ContentCaInfo_GetParentalRating(obj_handle ,
            ca_condition_identifier, p_rating)))
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGC_GetParentalRating",
                "VGC_API_ContentCaInfo_GetParentalRating  failed %d", status));
            break;
        }

        ret_status = OK;
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGC_GetParentalRating",
            "VGC_API_ContentCaInfo_GetParentalRating  p_rating [%d] status %d", *p_rating, status));
    }while(0);

        
    if (obj_handle != VGC_INVALID_OBJECT_HANDLE)
    {
        status = VGC_API_ContentCaInfo_DestroyObject(obj_handle);
        if (VGC_API_STATUS_OK != status)
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGC_GetParentalRating",
                "VGC_API_ContentCaInfo_DestroyObject  failed %d", status));
        }
    }

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGC_GetParentalRating",
        " return status  %d vgc_status %d", ret_status, status));

    return ret_status;
}

