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
*  Project Name             :    Generic DRM Interface
*  Task/Module Name    :    SAC Initialisation and Configuration
*  File Name                  :    vg_common.c
*  Author                      :    Raviraj Bhat
*  Originated                 :
*
*  Description                :    This file contains the common routunes used by DRM and DSAM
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
#include "vgc_api.h"
/* Intramodule includes */
#include "ca_core.h"
#include "vg_common.h"
#include "vg_util.h"
#include "vg_drm.h"
#include "vg_dsam.h"
#include "casm_ev.h"
#if (defined ENABLE_DRM_CRYPTO_HANDLING  && defined VG_SESSION_SUPPORT)
#include "vg_cadrm_api.h"
#include "vg_session.h"
#include "vg_freelist.h"
#endif /*(defined ENABLE_DRM_CRYPTO_HANDLING  && defined VG_SESSION_SUPPORT)*/
#ifdef ENABLE_PROXIMITY_SUPPORT
#include "capxm.h"
#endif
#include "vgc_init.h"
#include "vgc_fprnt.h"


/*Function definitions*/
/*******************************************************************************
 *
 *  Function Name : VGC_Initialize
 *  Description      : Initialises vgc module
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
void VGC_Initialize(void)
{
    VGC_API_STATUS status = VGC_API_STATUS_FAIL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGC_Initialize", "Entry"));

    status = VGC_API_Init();
    if (VGC_API_STATUS_OK != status)
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGC_API_Init",
                        "VGC_API_Init Request Failed status %d", status));
    }
    else
    {
        VGCFPRNT_Init();
    }
}

/*******************************************************************************
 *
 *  Function Name : VGC_Term
 *  Description      : terminate vgc module
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
 
void VGC_Term(void)
{
    VGC_API_STATUS status = VGC_API_STATUS_FAIL;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGC_Term", "Entry"));

    status = VGC_API_Term();
    if (VGC_API_STATUS_OK != status)
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGC_Term",
          "VGC_API_Term Request Failed status %d", status));
    }
    else
    {
        VGCFPRNT_Term();
    }
    
}

