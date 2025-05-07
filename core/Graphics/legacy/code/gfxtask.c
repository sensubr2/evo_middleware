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
*  File Name           :    gfxtask.c
*  Author              :    Mans Rullgard
*  Creation Date       :    05/2006
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.4  $$Author:   janakiramr  $$Date:   Jul 12 2007 14:41:46  $
*
******************************************************************************/
#include <string.h>
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "apigfx.h"
#include "gfxevent.h"
#include "davinciapi.h"
#include "legacygraphics.h"
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "coretask.h"
#include "stillplane.h"
#include "asyncimagedecode.h"
#include "davincidebug.h"
#include "gif_event.h"
#include "gif_agif.h"
#include "davinciintraheader.h"
extern void MarqueeTimer(void);

OS_EVENT *GFX_EV_QUEUE;


#ifndef GIFTASK_USED
	#ifdef GIFDECODE_USED
		TAG gif_data_partition_tag;
		extern TAG first_gif_tag;
			UBYTE GifDataArray[GIF_PARTITION_SIZE];
	#endif
#endif /*GIFTASK_USED*/

/* Added for APIFadeOSDArea support */
#ifdef FADE_OSD_AREA_SUPPORT
/* Function prototypes for OSD effects */
OS_EVENT *fade_osd_complete;
void FadeOSDComplete( void );
static BOOLEAN sync_fade;
static BOOLEAN osd_fade_in_progress = FALSE;
#define CLOCK_TICKS_PER_SEC        100 /* Number of system ticks per second
                                          assuming clock tick time is 10 MS. */
extern OS_EVENT *fade_osd_complete;
#endif

extern OS_EVENT *OSD_EV_QUEUE;

static void iFrameDecode(OSMsg *msg)
{
    OS_PAYLOAD *payload = NULL;
    
    payload = msg->msg_pl;
    decodeIFrameFromTask(((IframeDecodePayload *)payload->buffer));
}

static void handleGFXEvent(ULONG event, OSMsg *msg)
{
    switch(event)
    {
        /* this event handles asynchronous iframe decoding */ 
         case IFRAME_DECODE_EVENT:
            iFrameDecode(msg);
            break;
            
         /* this event handles asynchronous image decoding on canvas */ 
         case ASYNC_IMAGE_DECODE_EVENT:
            asyncImageDecoder_decodeHandler();
            break;
            
#ifndef GIFTASK_USED
#ifdef GIFDECODE_USED

        /* this event handles initialisation of the Gif */
        case GIF_INITIALIZE_EVENT:
            GifEventInitialise(msg);
            break;

        /* this event handles start and show of the Gif */
        case GIF_START_EVENT:
            GifEventStartorShow(msg);
            break;
            
        /* this event handles stop and hide of the Gif */
        case GIF_STOP_EVENT:
            GifEventStoporHide(msg);
            break;
            
        /* this event handles destroying of the Gif */
        case GIF_DESTROY_EVENT:
            GifEventDestroy(msg);
            break;
            
        /* this event handles decoding and displaying of the next frames in the Gif */
        case GIF_NEXT_DECODING_FRAME:
            GifEventNextFrameDecode(msg);
            break;
            
#endif /* GIFDECODE_USED */
#endif /* GIFTASK_USED */

        case GFX_EV_MARQUEE_TIMER:
            MarqueeTimer();
            break;

#ifdef FADE_OSD_AREA_SUPPORT

        /* Added for APIFadeOSDArea support */
        case HDI_EV_OSD_FADE_COMPLETE:
            FadeOSDComplete( );
            break;
            
#endif /* FADE_OSD_AREA_SUPPORT */

#ifdef GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT
        case GRAPHICS_POWERSTANDBY_EVENT:
             OSSyncResponse( NULL, 0, APP_EV_QUEUE, GFX_TASK, APP_TASK, 0, 0);
             daVinciGLOB_PowerLock(0); /*Put Gfx task into infinite sleep mode*/
             break;

        case GRAPHICS_POWERRESUME_EVENT:
             OSSyncResponse( NULL, 0, APP_EV_QUEUE, GFX_TASK, APP_TASK, 0, 0);
             break;
#endif

        default:
            DBG((CVR_ERR, MOD_LGC, "unknown GFX event %x", event));
            break;
            
    } /* End of switch(event) */
}


void GfxTask(void *p)
{

    UBYTE err= 0;
    OSMsg *msg;

/* Added for APIFadeOSDArea support */
#ifdef FADE_OSD_AREA_SUPPORT
    fade_osd_complete = OSSemCreate(0);
#endif
    OSSemPend(task_sync_sem, OS_NO_TIMEOUT, &err);
    OSSemPost(task_sync_sem);
#ifdef GRAPHICS_DEBUG    
    davinciDebug_RegisterWithXDebug();
#endif
    for(;;)
    {
        msg = OSQPend(GFX_EV_QUEUE, 0, &err);        
        
        if ((msg == NULL) || (err != OS_NO_ERR && msg != NULL))
            continue;

        handleGFXEvent(msg->msg_ev, msg );
        OSFreeMsgBuffer(msg);
    }
}



/*******************************************************************************
 *
 *  Function Name : APISlideOSDArea
 *  Description   : Slides an OSD onto or off screen from the bottom of the screen
                    only.
 *  Parameters    : area - area tag
                    direction - up onto the screen or down off screen only allowed
                    duration - time taken to complete whole process in 10ms units
 *  Returns       : OK, ILLEGAL_FEATURE, ERROR
 *
 ******************************************************************************/
STATUS APISlideOSDArea( TAG area_tag, API_OSD_SLIDE_DIRECTION direction, USHORT duration )
{    
    OSDREFRESH_PL_SLIDE_OSD_AREA payload, dummy;  
    OSD_DIMENSIONS osdarea;
    OSD_DIMENSIONS offscreen_osdarea;
    LGDavinciArea *da = NULL, *da_offscreen = NULL;
    hDavinciCanvas active_canvas = NULL;
    USHORT offscr_y = 0, offscr_x = 0;
    TAG offscreen_area_tag = NULL;
    ULONG ret_event;
    
    DAVINCI_DECL;
    
    AreaListWaitOnSemaphore();
    da = (LGDavinciArea *)GetAreaPointer(area_tag);
    if(da == NULL)
    {
        AreaListReleaseSemaphore();
        return ILLEGAL_AREA_TAG;
    }
    
    /* Check for proper directions & hidden status */
    if( ((direction == SLIDE_UP) && (da->hidden == FALSE) ) || ( (direction == SLIDE_DOWN)&& (da->hidden == TRUE))    )
    {
            AreaListReleaseSemaphore();
            return ILLEGAL_PARAMETER;
    }
    
    osdarea.x_start = da->x;
    osdarea.y_start = da->y;
    osdarea.width   = da->w;
    osdarea.height  = da->h;
    active_canvas = GetCanvas(area_tag);
    payload.osdarea = &osdarea;
    payload.direction = (direction == SLIDE_UP) ? OSD_SLIDE_UP : OSD_SLIDE_DOWN;
    payload.duration  = duration;  

    /* Get free postion from offscreen area to keep the contents of the area to be slided down */
    offscreen_area_tag = LGGetOffScreenAreaTag();
    
    if((offscreen_area_tag == NULL) || APIGetFreeOffscreenPosition(offscreen_area_tag, osdarea.width, osdarea.height, &offscr_x, &offscr_y) != OK)
    {
        /* Provide minimal functionality of the sliding area, in case there is no offscreen area */
        ShowArea(area_tag, ((direction == SLIDE_UP)? TRUE : FALSE));
        
        AreaListReleaseSemaphore();
        return ERROR;
    }
    
    da_offscreen = GetAreaPointer(offscreen_area_tag);
    if(da_offscreen == NULL)
    {
        /* Provide minimal functionality of the sliding area, in case there is no offscreen area */
        ShowArea(area_tag, ((direction == SLIDE_UP)? TRUE : FALSE));
        
        AreaListReleaseSemaphore();
        return ERROR;
    }

    /* Copy the OSDArea to offscreen, which will be used in animation */
    DAVINCI(daVinci3_Blit(LGClientID, da_offscreen->canvas, offscr_x, offscr_y, offscr_x + da->w-1, offscr_y + da->h-1,  active_canvas, 0,  0,  da->w-1,  da->h-1, 0, BLITMODE_NO_TRANSPARENT));
        
    payload.offscreen_canvas   = da_offscreen->canvas;
    payload.offscreen_osdarea  = &offscreen_osdarea;
    offscreen_osdarea.x_start  = offscr_x;
    offscreen_osdarea.y_start  = offscr_y;
    offscreen_osdarea.width    = osdarea.width;
    offscreen_osdarea.height   = osdarea.height;
    
    if(direction == SLIDE_UP)
    {
        /* Sliding up, so, make the canvas visible */
        daVinci3_DestroyCanvas(LGClientID, &da->mem_canvas);        
        da->hidden = FALSE;
    }    
    else
    {
        /* Sliding down, so, make the canvas hidden */
        daVinci3_CreateCanvas(LGClientID, "DYNAMIC_MEMORY", 0, 0,  da->w, da->h, &da->mem_canvas );
        daVinci3_Blit(LGClientID, da->mem_canvas, 0, 0, da->w-1, da->h-1,  da->canvas, 0,  0,  da->w-1,  da->h-1, 0, BLITMODE_NO_TRANSPARENT);
        da->hidden = TRUE;
    }

    /* Post a slide-area message to osd-refresh-task and wait for the SyncResponse */
    OSQEasyPostSyncTimeout(&payload, sizeof(payload), OSD_EV_QUEUE, OSGetTaskID(), OSD_REFRESH_TASK, OSDREFRESH_EV_SLIDE_OSD_AREA, &ret_event /*APP_EV_SLIDE_COMPLETE*/, &dummy, sizeof(dummy), /*payload.duration+2*/0);

    APIReleaseOffscreenPosition(offscreen_area_tag, osdarea.width, osdarea.height, offscr_x, offscr_y);

    AreaListReleaseSemaphore();
    return CORE_STATUS;
} 

/*******************************************************************************
 *
 *  Function Name : APIFadeOSDArea
 *  Description   : Fades an OSD into or out of view.
                    THIS RELIES ON ALL PALETTE ENTRIES CURRENTLY VISIBLE HAVING
                    A TRANSPARENCY VALUE OTHER THAN FULLY OPAQUE.
 *  Parameters    : area - area tag
                    fade_out TRUE for fading out (getting invisible with time)
                             FALSE for coming into view.
                    synchronous TRUE for allowing synchrous writing to the OSD
                    while it is fading.
                    duration - time taken to complete whole process in 10ms units
 *  Returns       : OK, ILLEGAL_FEATURE, ERROR
 *
 ******************************************************************************/

STATUS APIFadeOSDArea( TAG area_tag, BOOLEAN fade_out, BOOLEAN synchronous, USHORT duration )
{

    LGDavinciArea *da = NULL;
    DAVINCI_DECL;

    AreaListWaitOnSemaphore();
    da = (LGDavinciArea *)GetAreaPointer(area_tag);
    if(da == NULL)
    {
        AreaListReleaseSemaphore();
        return ILLEGAL_AREA_TAG;
    }
    if((da->hidden && fade_out) || (! da->hidden && !fade_out))
    {
        AreaListReleaseSemaphore();
        return ILLEGAL_PARAMETER;
    }

    core_status = ShowArea(area_tag, !fade_out);
#if 0
/*  SYNCHRONOUS / ASYNCHRONOUS NOT SUPPORTED */
    if(synchronous)
        OSTimeDly(duration); /* To match with the existing core behavior */
#endif
    AreaListReleaseSemaphore();
    return CORE_STATUS;
}

/******************************************************************************
 *
 *  Function Name : GFXSendMessage
 *  Description   : This routine sends a message whose contents and destination
 *                  are specified by the input parameters.
 *
 *  Parameters    : msg_event - The message event type to be sent
 *                  payload   - pointer to the contents of the message
 *                  payload_size - number of bytes in the payload
 *                  queue        - queue to send the message to  
 *  Changes       :
 *  Returns       : OK    - successful
 *                  ERROR - failed to send message
 *    
 ******************************************************************************/

STATUS GFXSendMessage(ULONG msg_event, void *payload, USHORT payload_size, OS_EVENT *queue)
{
    STATUS    retstate = OK; /* return state of the routine    */
    OS_STATUS status;        /* return state of OSQPostPayload */
  
    status = OSQPostPayload(queue,
                            msg_event,
                            payload,
                            payload_size);
                            
    if (status != OS_NO_ERR)
    {
        /* message not sent so FAIL the routine */ 
        
        retstate = ERROR;
    }  
    
    return (retstate);
}

/******************************************************************************
 *
 *  Function Name : PostImageDecodeStatus
 *  Description   : This routine sends the result of an image decode
 *                  Called by AnimatedGIF module
 *
 *  Parameters    : image_type - enum IMAGE_TYPE
 *                  image_tag  - Tag of image being decoded
 *                  status     - Status of decode
 *  Changes       :
 *  Returns       : OK    - successful
 *                  ERROR - failed to send message
 *    
 ******************************************************************************/
STATUS PostImageDecodeStatus(IMAGE_TYPE image_type, TAG image_tag, STATUS status)
{
   PL_IMAGE_DECODED_STATUS payload;
   STATUS retstate;

   payload.image_type = image_type;
   payload.image_tag = image_tag;
   payload.status = status;
   /* Post the imagedecoder status event to the application */
   retstate = GFXSendMessage(EV_IMAGE_DECODED_STATUS, &payload, sizeof(payload), APP_EV_QUEUE);

   return (retstate);
}

OS_EVENT* getPointerToGFXEventQueue(void)
{
    return GFX_EV_QUEUE;
}

