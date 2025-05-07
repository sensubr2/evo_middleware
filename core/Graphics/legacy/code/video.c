/*****************************************************************************
*  Copyright (c) 1995 - 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with NDS Limited. Use of
*  this material without an express licence from NDS Limited shall be
*  an infringement of copyright and any other intellectual property
*  rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :    iEngine
*  Task/Module Name    :    Legacygraphics
*  File Name           :    video.c
*  Author              :    Mans Rullgard
*  Creation Date       :    05/2006
*
*  Description         :    Video plane control
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.3  $$Author:   relixj  $$Date:   Jun 06 2007 16:47:20  $
*
******************************************************************************/

#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "davinciapi.h"
#include "davinciapi_video.h"
#include "davincidebug.h"
#ifdef FEATURE_ANIMAGIK_V3
#include "axaniminterface.h"
#endif
#include "overtfp.h"
#include "davinciapi.h"
#include "apigui.h"
#include "apigui32.h"

extern WINDOW_MANAGER_CLIENT_ID LGClientID;

/* ######################### APIDavinci_NotifyOutputVideoWindowParams ############# 
* This funtion is called to update video window.
* If subtitles , finger prints are visible they also needs to be repostioned
* All the above activities should happen in single step ( Atomic in nature) so that 
* Jerks will not seen for subtitle fingerprint relaignement
* Hence Freeze the composition till all the steps are completed
 ######################### APIDavinci_NotifyOutputVideoWindowParams ############# */
STATUS APIDavinci_NotifyOutputVideoWindowParams(LONG x, LONG y, LONG width, LONG height)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_LGC, "APIDavinci_NotifyOutputVideoWindowParams: Enter"));
  
    status = daVinci3_OnscreenLock(LGClientID, 0);
    if (status != ERR_DAVINCI_OK)
    {
        DBG((CVR_API, MOD_LGC, "APIDavinci_NotifyOutputVideoWindowParams OnscreenLock failed status =%x",status));
        return status;
    }
    else
    {
        DBG((CVR_FRQ, MOD_LGC, "update output video window "));
        status = daVinci3_NotifyOutputVideoWindowParams(LGClientID, x, y, width, height);
    }
    
    if (status == ERR_DAVINCI_OK)
    {
#ifdef GRAPHICS_NATIVE_FP
        status = daVinciFingerPrintRender();
        if(status != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_LGC, "APIDavinci_NotifyOutputVideoWindowParams: ERROR while rendering FP - status = %d", status));
        }
#endif
#ifdef CDI_IMPLEMENTATION

        status = davinciGraphicObjectAlignToVideoWindow();
        if(status != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_LGC, "APIDavinci_NotifyOutputVideoWindowParams: ERROR while rendering ST - status = %d", status));
        }
#endif        
    }
    else
    {
         DBG((CVR_ERR, MOD_LGC, "APIDavinci_NotifyOutputVideoWindowParams NotifyOutputVideoWindowParams failed - status:0x%0X", status));
    }

    status = daVinci3_OnscreenUnlock(LGClientID);
 
    DBG((CVR_API, MOD_LGC, "APIDavinci_NotifyOutputVideoWindowParams: Exit - status:0x%0X", status));
    return status;
}

/* ######################### APIDavinci_NotifyVideoPlaneStatus ############# 
* This funtion is called to update video window.
* If subtitles , finger prints are visible they also needs to be repostioned
* All the above activities should happen in single step ( Atomic in nature) so that 
* Jerks will not seen for subtitle fingerprint relaignement
* Hence Freeze the composition till all the steps are completed
 ######################### APIDavinci_NotifyVideoPlaneStatus ############# */
STATUS APIDavinci_NotifyVideoPlaneStatus(BOOLEAN enabled)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_LGC, "APIDavinci_NotifyVideoPlaneStatus: Enter"));
    
    status = daVinci3_OnscreenLock(LGClientID, 0);
    if (status != ERR_DAVINCI_OK)
    {
        DBG((CVR_API, MOD_LGC, "APIDavinci_NotifyVideoPlaneStatus Exit1 status =%x",status));
        return status;
    }
    else
    {
        DBG((CVR_API, MOD_LGC, "NotifyVideoPlaneStatus"));
        status = daVinci3_NotifyVideoPlaneStatus(LGClientID, enabled);
    }
    if( status == ERR_DAVINCI_OK)
    {
#ifdef GRAPHICS_NATIVE_FP   
        status = daVinciFingerPrintRender();
        if(status != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_LGC, "APIDavinci_NotifyVideoPlaneStatus: ERROR while rendering FP - status = %d", status));
        }
#endif
#ifdef CDI_IMPLEMENTATION
        status = davinciGraphicObjectAlignToVideoWindow();
        if(status != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_LGC, "APIDavinci_NotifyVideoPlaneStatus: ERROR while rendering ST - status = %d", status));
        }
#endif  
    }
    else
    {
         DBG((CVR_ERR, MOD_LGC, "APIDavinci_NotifyOutputVideoWindowParams NotifyVideoPlaneStatus failed - status:0x%0X", status));
    }
    
    status = daVinci3_OnscreenUnlock(LGClientID);
    
    DBG((CVR_API, MOD_LGC, "APIDavinci_NotifyVideoPlaneStatus: Exit - status:0x%0X", status));
    return status;
}

