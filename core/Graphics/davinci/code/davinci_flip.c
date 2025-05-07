/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*  
*  File Name       : davinci_flip.c
*  Description     : It contains davinci_flip functions
*  Author          : MHCGraphics@nds.com
*  Module/Component: Graphics
*  Date            : 30-06-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#include <blitter.h>
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "cdi_surface.h"
#include "cdi_blitter.h"
#include "genutil.h"
#include "davinciglob.h"
#include "dal_flip.h"

int32_t CDIScreen_Flip(void)
{
    osd_surface *osd = NULL;
#ifndef OSD_REFRESH_TIMER_USED
    OS_EVENT *OSDEventQueue = NULL;
    OS_STATUS os_status = 0;
#endif
    DavinciRect rectUpdate_flip = {0,0,0,0};

    DBG((CVR_FRQ, MOD_DAL, "CDIScreen_Flip\n"));

    /*Adding the rectangle to update*/
    rectUpdate_flip.x = 0;
    rectUpdate_flip.y = 0;
    rectUpdate_flip.width = osdresolution_getInputScreenWidth();
    rectUpdate_flip.height = osdresolution_getInputScreenHeight();
    CDI_Update_DirtyRect(rectUpdate_flip);
    osd = surface_getPointerToOnscreenParameters();
    osd->dirty = TRUE;

/*  Set the timeout to be used by this Task, based on
    the switch PLATFORM_GRAPHICS_REFRESH_TIMEOUT_TICKS used for the project */
#ifndef OSD_REFRESH_TIMER_USED
    OSDEventQueue = getPointerToOSDEventQueue();
    if((os_status = OSQPostPayload(OSDEventQueue, OSDREFRESH_EV_REFRESH,
                               NULL, 0)) != OS_NO_ERR)
    {
        DBG((CVR_ERR, MOD_DAL, "CDISurface_flip:: OSDREFRESH_EV_REFRESH posting failed OS_Status - %d\n",os_status));
    }
#endif
    return ERR_DAVINCI_OK;
}

