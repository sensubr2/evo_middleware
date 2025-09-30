/*****************************************************************************
*  Copyright (c) 1997-2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Default Hourglass Image
*  File Name           :  hourglas.c
*  Author              :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:27:00  $
*
******************************************************************************/

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apigui.h"

#include "apiofs.h"
#include "api_ieng.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "brow_cfg.h"
#include "jsapi.h"
#include "frame.h"
#include "browser.h"
#include "contobj.h"
#include "htmlpars.h"
#include "hourglas.h"
#include "brow_lib.h"
#include "image.h"


/*****************************************************************************
*
* Function Name :   LoadHourGlass
* Description   :   Load an HourGlass bitmap from the OFS
*
* Parameters    :   Current frame and source URL
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS LoadHourGlass(FRAME *frame, UBYTE *src)
{
    STATUS      status=OK;
	UBYTE       full_name[MAX_HREF+1];
    CONTENT_OBJ *content_obj;

    if (frame)
    {
		ResolveURL(frame, src, full_name);
		content_obj = RequestContentObject(full_name, CT_DOWNLOADED_HOURGLASS);
		if (content_obj!=NULL) /* have actually found reference */
		{
			content_obj->frame = frame;
			status = STATUS_DEFER_DEFAULT; /* continue decoding HTML later */
		}
    }

    return (status);
}

/*****************************************************************************
*
* Function Name :   SetDownloadedHourGlass
* Description   :   Set a hour glass bitmap loaded from the OFS
*
* Parameters    :   Current frame and hour glass content object
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS SetDownloadedHourGlass(FRAME *frame, CONTENT_OBJ *hourglass_obj)
{
	STATUS status=OK;

	if ((frame!=NULL) && (hourglass_obj!=NULL) && (hourglass_obj->szSrc!=NULL) && hourglass_obj->data_available)
	{
        USHORT currX, currY;
        UBYTE  currTimeout;
        status = APPMGRGetHourGlassParameters(&currX, &currY, &currTimeout);
        if (status == OK)
        {
            APPMGRConfigureHourGlass (hourglass_obj->data, hourglass_obj->size, currTimeout, currX, currY, FALSE, TRUE);
        }
		FreeContentObject(hourglass_obj);
	}

    /* continue decoding the HTML in the frame */
    TriggerHTML(frame);

	return(status);
}

/*****************************************************************************
*
* Function Name :   Browser_ShowHourGlass
* Description   :   Show or hide the loading hourglass on the screen
*
* Parameters    :   bDraw = TRUE to draw or FALSE to clear
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
void Browser_ShowHourGlass(BOOLEAN bShow)
{
#if defined(OUTPUT_DEBUG_INFO) && defined(OUTPUT_HOURGLASS_INFO)
    DEBUG_OutputDebugString("Browser_ShowHourGlass(%s)\n", (bShow?"TRUE":"FALSE"));
#endif

	if (!ContentObjectsPending() && !g_RenderingIFrameImage)
	{
		bShow=FALSE;
	}

    APPMGRShowHourGlass (bShow);
}

