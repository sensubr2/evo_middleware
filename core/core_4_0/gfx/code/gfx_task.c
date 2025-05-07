/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 2.5
*  Task/Module Name    : GFX Task
*  File Name           :  gfx_task.c
*  Author              :  Alan J. Goodwin
*  Originated          :  17/02/97
*
*  Description         : The Graphics Effects (GFX) task module
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.17  $$Author:   dharmendrap  $$Date:   Jul 04 2007 12:14:00  $
*
******************************************************************************/ 

#include <stdio.h> 
#include "type.h"
#include "xtvtypes.h"

#include "ucos.h"
#include "hditype.h"
#include "hdiosd.h"
#include "hdistill.h"

#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "apigfx.h" 
#ifdef CMM_USED
#include "cmi_cmm.h"
#else
#include "api_cmm.h"
#endif
#include "apirtc.h"

#include "coretask.h"
#include "svmcontext.h"
#include "gfxcfg.h"

#include "gfx.h"   
#include "gfxevent.h"
#include "gfx_sp.h"
#include "hdievent.h"
#include "scrnman.h"

#ifndef GIFTASK_USED
#ifdef GIFDECODE_USED
#include "gif_event.h"
#include "gif_agif.h"
#include "rtc.h"
#endif /* GIFDECODE_USED */
#endif /* GIFTASK_USED */

#ifdef ZEG02MS
/* Define this to enable debug output on Zenith TP3+ */
/*#define _INC_CLI*/
#endif

/* SYSTEM TIMEOUT */
#define NO_TIMEOUT 0    /* queue timeout value */

/* Define the Graphics Effects task queue */
OS_EVENT *GFX_EV_QUEUE;

#ifndef GIFTASK_USED
	#ifdef GIFDECODE_USED
		TAG gif_data_partition_tag;
		extern TAG first_gif_tag;
			UBYTE GifDataArray[GIF_PARTITION_SIZE];
	#endif
#endif /*GIFTASK_USED*/

/* Module definitions */

#define MAX_FRAME_LOADS     8    /* maximum number of iframe loads pending */
#define MAX_USHORT         65535 /* maximum value of a USHORT              */

/* Internal states for GFX task */
#define GFX_INITIALISED               0
#define GFX_WAITING_FOR_LOAD_COMPLETE 1
#define GFX_WAITING_FOR_DECODE        2

/* static variables */
#if defined(BUILD_STILL_PLANE_SUPPORT) || defined(BUILD_VIDEO_PLANE_SUPPORT)
static UBYTE       draw_event_qualifier;        /* event qualifier of current draw command        */
static IMAGE_PLANE draw_plane;                  /* current plane we are drawing to VIDEO or STILL */
static USHORT      draw_x_offset;               /* x coord of where to draw Still Pict from       */
static USHORT      draw_y_offset;               /* y coord of where to draw still pict from       */
static UBYTE       gfx_state = GFX_INITIALISED; /* current GFX task state                         */
static ULONG       gfx_bytes_to_load;           /* number of bytes of iframe data to load         */
static UBYTE      *gfx_iframe_data;             /* pointer to iframe data to load                 */
static UBYTE       loads_to_complete = 0;       /* number of outstanding load requests            */
#endif

/* Function Prototype */
#ifdef BUILD_STILL_PLANE_SUPPORT
static void DrawStillPictMem(GFX_PL_DRAW_STILL_PICT_MEM *pict);
static void ClearStillPlane(GFX_PL_CLEAR_STILL_PLANE *pict);
#endif
#if defined(BUILD_STILL_PLANE_SUPPORT) || defined(BUILD_VIDEO_PLANE_SUPPORT)
static void FrameLoadComplete(HDI_PL_FRAME_LOAD_COMPLETE_XT  *payload);
static void FrameDecoded(IMAGE_PLANE image_plane);
#endif
#ifdef PNGDECODE_USED
extern STATUS DecodePng(GFX_PL_DECODE_PNG *payload);
extern STATUS PostImageDecodeStatus(IMAGE_TYPE image_type, TAG image_tag, STATUS status);
#endif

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

/*******************************************************************************
 *
 *  Function Name : GfxTask
 *  Description   : The Graphics Effects (GFX) task event handler which also invokes 
 *                  any initialisation required for the GFX task.
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *    
 ******************************************************************************/

void GfxTask(void *data)
{
   
   UBYTE err;       /* error code returned by OSQPend              */
   UBYTE err1;          /* error code returned by OSSemPend            */
   ULONG event;         /* holds the event read from GFX_EV_QUEUE      */
   OS_PAYLOAD *payload;  /* payload of current event                    */
   USHORT payload_size; /* size of the message payload                 */ 
#ifdef PNGDECODE_USED
   STATUS retstate;
#endif
   OSMsg *msg;
   STATUS status;
   
   /* Wait for the task syncronisation semaphore */
   OSSemPend (task_sync_sem, 0,  &err1);
   
   /* Let APIDrawDataToStillPlane know if still plane is supported */
   CheckHDIStillPlaneSupport();
   
   /* Now return the semaphore back to the system */
   OSSemPost(task_sync_sem);

#ifndef GIFTASK_USED
	#ifdef GIFDECODE_USED
		status = CMIPartitionRequest(&gif_data_partition_tag, sizeof(GifDataArray), GifDataArray);
	#endif
#endif

#ifdef FADE_OSD_AREA_SUPPORT
   fade_osd_complete = OSSemCreate(0);
#endif

#ifdef _INC_CLI
   cli_print("***GfxTask Initialised\n");
#endif
   
   /* Enter an endless loop */
   for (;;)
   {
      /* wait to extract an event from the Still Plane queue */
      /* wait indefinately if required 
      */ 
      msg = OSQPend(GFX_EV_QUEUE, NO_TIMEOUT, &err);
	  payload = msg->msg_pl;
	  event = msg->msg_ev;
	  payload_size = msg->msg_len;

      if (err == OS_NO_ERR)
      {
         
         switch (event)
         {
#ifdef BUILD_STILL_PLANE_SUPPORT
         case GFX_EV_DRAW_STILL_PICT_MEM:
            if (payload_size != 0)
            {
               DrawStillPictMem((GFX_PL_DRAW_STILL_PICT_MEM *) payload->buffer);
            }
            break;
            
         case GFX_EV_DRAW_STILL_PICT_OBJ:
            /* TBD */
            break;

         case GFX_EV_CLEAR_STILL_PLANE:
            if (payload_size != 0)
            {
               ClearStillPlane((GFX_PL_CLEAR_STILL_PLANE *) payload->buffer);
            }
            break;
            
         case HDI_EV_STILL_I_FRAME_DECODED_XT:
            if (gfx_state == GFX_WAITING_FOR_DECODE)
            {
               FrameDecoded(STILL_PLANE);
            }
            break;
#endif /* BUILD_STILL_PLANE_SUPPORT */
#ifdef BUILD_VIDEO_PLANE_SUPPORT
         case HDI_EV_VIDEO_I_FRAME_DECODED_XT:
            if (gfx_state == GFX_WAITING_FOR_DECODE)
            {
               FrameDecoded(VIDEO_PLANE);
            }
            break;
#endif /* BUILD_VIDEO_PLANE_SUPPORT */
#if defined(BUILD_STILL_PLANE_SUPPORT) || defined(BUILD_VIDEO_PLANE_SUPPORT)
         case HDI_EV_FRAME_LOAD_COMPLETE_XT:
            if ((gfx_state == GFX_WAITING_FOR_LOAD_COMPLETE) && (payload_size != 0))
            {
               FrameLoadComplete((HDI_PL_FRAME_LOAD_COMPLETE_XT *)payload->buffer);
            }
            break;
#endif /* defined(BUILD_STILL_PLANE_SUPPORT) || defined(BUILD_VIDEO_PLANE_SUPPORT) */

#ifdef PNGDECODE_USED
         case GFX_EV_DECODE_PNG:
            retstate = DecodePng((GFX_PL_DECODE_PNG *)payload->buffer);
            PostImageDecodeStatus(PNG_IMAGE, ((GFX_PL_DECODE_PNG *)(payload->buffer))->png_tag, retstate);
            break;
#endif /* PNGDECODE_USED */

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

#ifdef FADE_OSD_AREA_SUPPORT
		 case HDI_EV_OSD_FADE_COMPLETE:
			FadeOSDComplete( );
			break;
#endif /* FADE_OSD_AREA_SUPPORT */

		 case GFX_EV_MARQUEE_TIMER:		
			MarqueeTimer();
			break;

         default:
            break;
         } 
        /* Free the messagebuffer if there is a message */
        if(msg)
        {
            OSFreeMsgBuffer(msg);
        }
      }
   }
}

/******************************************************************************
 *
 *  Function Name : PostImageDecodeStatus
 *  Description   : This routine sends the result of an image decode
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

   retstate = GFXSendMessage(EV_IMAGE_DECODED_STATUS, &payload, sizeof(payload), APP_EV_QUEUE);

   return (retstate);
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
 

/*******************************************************************************
 *
 *  Function Name : DrawStillPictMem
 *  Description   : handler for the GFX_EV_DRAW_STILL_PICT_MEM event
 *  Parameters    : pict - pointer to payload of GFX_EV_DRAW_STILL_PICT_MEM
 *  Changes       : 
 *  Returns       : NONE
 *    
 ******************************************************************************/
#ifdef BUILD_STILL_PLANE_SUPPORT
static void DrawStillPictMem(GFX_PL_DRAW_STILL_PICT_MEM *pict)
{
    PL_DRAW_STILL_PICT_STATUS pict_status; /* holds payload of the status message      */
    HDI_STATUS                hdi_state;   /* holds return value of HDI routines       */
    ULONG                     count;        /* simple loop counter                      */
    USHORT                    load_bytes;  /* number iframe bytes to load in a request */
	/*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();
    
    hdi_state = HDIResetIFrameLoadXt(decoder);
    
    if (hdi_state != OK)
    {
        pict_status.status          = GFXSPConvertHDItoAPIStatus(hdi_state, FALSE);
        pict_status.event_qualifier = pict->event_qualifier;
    
        GFXSendMessage(EV_DRAW_STILL_PICT_STATUS, &pict_status, sizeof(pict_status), APP_EV_QUEUE); 
    }
    else
    {
        /* if currently loading or decoding from previous call send an ERROR
         * status for the previous call which has now been reset */
        if (gfx_state != GFX_INITIALISED)  
        { 
            /* send error message for previous draw call */
    
            pict_status.status          = ERROR;
            pict_status.event_qualifier = draw_event_qualifier;
    
            GFXSendMessage(EV_DRAW_STILL_PICT_STATUS, &pict_status, sizeof(pict_status), APP_EV_QUEUE);
        }

        /* current I frame has been reset so start to load the new I Frame */
        gfx_bytes_to_load = pict->num_bytes; 
        gfx_iframe_data   = pict->i_frame;
        loads_to_complete = 0;

        count = 0;

        while ((gfx_bytes_to_load > 0) && (count < MAX_FRAME_LOADS)) 
        {
            if (gfx_bytes_to_load > MAX_USHORT)
            {
                load_bytes = MAX_USHORT;
            } 
            else
            {
                load_bytes = (USHORT) gfx_bytes_to_load;
            }                              
    
            hdi_state = HDIRequestIFrameLoadXt(decoder, gfx_iframe_data, load_bytes,
                                     NULL, pict->event_qualifier);
                                 
            if (hdi_state == OK)
                {
    
                gfx_bytes_to_load     = gfx_bytes_to_load - load_bytes;
                gfx_iframe_data       = gfx_iframe_data + load_bytes;
                loads_to_complete++;
        
                gfx_state             = GFX_WAITING_FOR_LOAD_COMPLETE; 
        
                draw_event_qualifier = pict->event_qualifier;
                draw_plane           = pict->image_plane;
                draw_x_offset        = pict->x;
                draw_y_offset        = pict->y;   
            }
            else
            {
                /* send error message to event queue */
#ifdef _INC_CLI
                cli_print("DrawStillPictMem() : HDIRequestIFrameLoadXt failed(%u)\n", hdi_state);
#endif
    
                pict_status.status          = GFXSPConvertHDItoAPIStatus(hdi_state, TRUE);
                pict_status.event_qualifier = pict->event_qualifier;
    
                GFXSendMessage(EV_DRAW_STILL_PICT_STATUS, &pict_status, sizeof(pict_status), APP_EV_QUEUE); 

                gfx_state = GFX_INITIALISED;
                break;
            } 
    
            count++;
        }
    } 
}


/*******************************************************************************
 *
 *  Function Name : FrameLoadComplete
 *  Description   : handler for the EV_FRAME_LOAD_COMPLETE event.
 *                  called once an I Frame has been successfully loaded.
 *  Parameters    : payload - payload of EV_FRAME_LOAD_COMPLETE
 *  Changes       : 
 *  Returns       : NONE
 *    
 ******************************************************************************/ 
#if defined(BUILD_STILL_PLANE_SUPPORT) || defined(BUILD_VIDEO_PLANE_SUPPORT)
static void FrameLoadComplete(HDI_PL_FRAME_LOAD_COMPLETE_XT  *payload)
{
    PL_DRAW_STILL_PICT_STATUS pict_status;    /* holds payload of the status message      */
    USHORT load_bytes;                        /* bytes to load in particular load request */
    HDI_STATUS hdi_state;                     /* holds return value of HDI routine        */
    /* check event_qualifier is expected one otherwise ignore message */
	/*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

#ifdef _INC_CLI
    cli_print("FrameLoadComplete() : qualifer %u, expected qualifier=%u\n", payload->event_qualifier, draw_event_qualifier);
#endif
    
	if (draw_event_qualifier == payload->event_qualifier)
    {
        /* check that no more loads are required */
        loads_to_complete--;
        
        if (loads_to_complete == 0)
        {
            /* this must be the last load complete event so start decoding */
       
            if (draw_plane == VIDEO_PLANE)
            { 
                /* must be drawing to the video plane */
            
                hdi_state = HDIDecodeToVideoXt(decoder);
            }
            else
            {
                /* must be drawing to the Still Plane */
            
                hdi_state = HDIDecodeToStillXt(decoder, STILL_PAGE_0, draw_x_offset, draw_y_offset);
            } 
        
            pict_status.event_qualifier = draw_event_qualifier;
            /* send OK/error message back to the application */
            pict_status.status          = GFXSPConvertHDItoAPIStatus(hdi_state, TRUE);
            /*
            if (pict_status.status == OK)
            {
                pict_status.status = WAITING_FOR_DECODE_COMPLETE;
            }
            */
            /* SteveT: The application doesn't need to know about the waiting status - it confuses the event model */
            /* Only send error message back to the application */
            if (pict_status.status != OK)
            {
#ifdef _INC_CLI
                cli_print("FrameLoadComplete() : HDIDecodeToStillXt failed (%u)\n", hdi_state);
#endif
                GFXSendMessage(EV_DRAW_STILL_PICT_STATUS, &pict_status, sizeof(pict_status), APP_EV_QUEUE);           
            }
        
            if (hdi_state == OK)
            {
                /* decode command completed successfully so set new state */
            
                gfx_state = GFX_WAITING_FOR_DECODE;
            }
            else
            { 
                /* loading failed so reset the state */
            
                gfx_state = GFX_INITIALISED;
            }
        }
        else
        {
            /* further load completed events are required before completion */
            /* load more data if required */

#ifdef _INC_CLI
            cli_print("FrameLoadComplete() : loads_to_complete=%d, gfx_bytes_to_load=%d\n", loads_to_complete, gfx_bytes_to_load);
#endif
            
            if (gfx_bytes_to_load > 0)
            {
                /* more data to load */ 
                
                if (gfx_bytes_to_load > MAX_USHORT)
                {
                    load_bytes = (USHORT) MAX_USHORT;
                } 
                else
                {
                    load_bytes = (USHORT) gfx_bytes_to_load;
                }                              
                
                hdi_state = HDIRequestIFrameLoadXt(decoder, gfx_iframe_data, load_bytes,
                                                 NULL,draw_event_qualifier);
                                             
                if (hdi_state == OK)
                {
                
                    gfx_bytes_to_load     = gfx_bytes_to_load - load_bytes;
                    gfx_iframe_data       = gfx_iframe_data + load_bytes;
                    
                }
                else
                {
                    /* send error message to event queue */
                
                    pict_status.status          = GFXSPConvertHDItoAPIStatus(hdi_state, TRUE);
                    pict_status.event_qualifier = draw_event_qualifier;
                
#ifdef _INC_CLI
                    cli_print("FrameLoadComplete() : HDIRequestIFrameLoadXt failed (%u)\n", hdi_state);
#endif

                    GFXSendMessage(EV_DRAW_STILL_PICT_STATUS, &pict_status, sizeof(pict_status), APP_EV_QUEUE); 
        
                    gfx_state = GFX_INITIALISED;

                }
            } /* end if more data to load */
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : FrameDecoded
 *  Description   : handler for the EV_VIDEO_PLANE_DECODED or
 *                  EV_STILL_I_FRAME_DECODED events
 *  Parameters    : image_plane - plane that has been decoded
 *                                VIDEO_PLANE = EV_VIDEO_PLANE_DECODED received
 *                                STILL_PLANE = EV_STILL_I_FRAME_DECODED received
 *  Changes       : 
 *  Returns       : NONE
 *    
 ******************************************************************************/ 
static void FrameDecoded(IMAGE_PLANE image_plane)
{
    PL_DRAW_STILL_PICT_STATUS pict_status;    /* holds payload of the status message */
   
#ifdef _INC_CLI
    cli_print("FrameDecoded(%d)\n", image_plane);
#endif

    /* if event received was for a different plane then expected ignore it */
    if (image_plane == draw_plane)
    { 
        /* Enable the still/video plane */
        if (image_plane == VIDEO_PLANE)
        { 
            APIEnableVideoPlane(TRUE);
        }
        else
        {
            /* CQ 11654 During start up, Application calls APIEnableStillFrame(TRUE) 
                 but after tuning to default channel it can call APIEnableStillFrame(FALSE) 
                 This can happen so quick that Still frame is not yet completely decoded. 
                 So when core gets HDI event that frame is decoded, we need to make sure that 
                 we don't call APIEnableStillFrame(TRUE) if the App has called APIEnableStillFrame(FALSE) in 
                 the mean time */
            if(stillPlaneEnabled() == TRUE)
            {
                APIEnableStillPlane(TRUE);
            }
        }

        /* send OK message back to the application */
    
        pict_status.status          = OK;
        pict_status.event_qualifier = draw_event_qualifier;
        
        GFXSendMessage(EV_DRAW_STILL_PICT_STATUS, &pict_status, sizeof(pict_status), APP_EV_QUEUE);           
    
        /* reset the state */
    
        gfx_state = GFX_INITIALISED;
    }
}
#endif /* defined(BUILD_STILL_PLANE_SUPPORT) || defined(BUILD_VIDEO_PLANE_SUPPORT) */

/*******************************************************************************
 *
 *  Function Name : ClearStillPlane
 *  Description   : handler for the EV_CLEAR_STILL_PLANE event
 *  Parameters    : pict - pointer to payload of EV_CLEAR_STILL_PLANE
 *  Changes       : 
 *  Returns       : NONE
 *    
 ******************************************************************************/ 
 
static void ClearStillPlane(GFX_PL_CLEAR_STILL_PLANE *pict)
{
    PL_CLEAR_STILL_PLANE_STATUS pict_status;     /* holds payload of the status message */
    PL_DRAW_STILL_PICT_STATUS draw_pict_status;  /* holds payload of the status message */
    HDI_STATUS                  hdi_state;       /* holds return value of HDI routines  */
	/*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();
    
    if ((pict->height == 0) || (pict->width == 0))
    {
        pict_status.status = ILLEGAL_PARAMETER;
        
        GFXSendMessage(EV_CLEAR_STILL_PLANE_STATUS, &pict_status, sizeof(pict_status), APP_EV_QUEUE);
    }
    else
    {
        hdi_state = HDIClearStillPlaneXt(decoder, STILL_PAGE_0,pict->x, pict->y,
                                       pict->width, pict->height, 
                                       &pict->colour);
       
        if (hdi_state == OK)
        {   
            if (gfx_state != GFX_INITIALISED)
            {
                /* must have be in the middle of an API DrawStillPict routine
                 * so send a ERROR status for it and reset the state
                 */
            
                draw_pict_status.status          = ERROR;
            
                GFXSendMessage(EV_DRAW_STILL_PICT_STATUS, &draw_pict_status, sizeof(draw_pict_status), APP_EV_QUEUE);           
            }
            gfx_state = GFX_INITIALISED;
        }
        
        /* send error/OK status message to event queue */
            
        pict_status.status = GFXSPConvertHDItoAPIStatus(hdi_state, TRUE);
            
        GFXSendMessage(EV_CLEAR_STILL_PLANE_STATUS, &pict_status, sizeof(pict_status), APP_EV_QUEUE);
    }
}

#endif /* BUILD_STILL_PLANE_SUPPORT */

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

STATUS APISlideOSDArea( TAG area, API_OSD_SLIDE_DIRECTION direction, USHORT duration )
{
#ifdef SLIDE_OSD_AREA_SUPPORT
    STATUS status;
    BOOLEAN hdi_direction_down;
    TAG hw_area;

    status = GetAreaHardwareTag(area, &hw_area);
    if (status == OK) 
    {
        if (direction == SLIDE_UP) 
        {
            hdi_direction_down = FALSE;
        }
        else
        {
            hdi_direction_down = TRUE;
        }
        status = HDISlideOSDArea(hw_area, hdi_direction_down, duration );
    }
    return (status);
#else
    return(ILLEGAL_FEATURE);
#endif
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


STATUS APIFadeOSDArea( TAG area, BOOLEAN fade_out, BOOLEAN synchronous, USHORT duration )
#ifdef FADE_OSD_AREA_SUPPORT
{
    STATUS status;
    TAG hw_area;
    UBYTE err;

	if( osd_fade_in_progress )
	{
	    return(ERROR);
	}
	osd_fade_in_progress = TRUE;

    status = GetAreaHardwareTag(area, &hw_area);
    if (status == OK) 
    {
		sync_fade = synchronous;
		HDIFadeOSDArea (hw_area, fade_out, duration);
		if( synchronous )
		{
			/* Synchronous requires the App thread to be suspended until the fade is complete */
			OSSemPend(fade_osd_complete, 10 * CLOCK_TICKS_PER_SEC, &err);
		}	
	}
    return (status);
}
#else /* not FADE_OSD_AREA_SUPPORT */
{
    return(ERROR);
}
#endif /* FADE_OSD_AREA_SUPPORT */

#ifdef FADE_OSD_AREA_SUPPORT
void FadeOSDComplete( void )
{
	osd_fade_in_progress = FALSE;
	if( sync_fade )
	{
		/* The app thread is waiting to be released */
		/* send the semaphore to App thread which is waiting in APIFadeOSDArea( ) */
		OSSemPost( fade_osd_complete );
	}
	else
	{
		/* Async operation of APIFadeOSDArea( )
		   We must post the completion event on to the App */
		OSQEasyPost( NULL, 0, APP_EV_QUEUE, OSGetTaskID(),
   					 APP_TASK, EV_OSD_FADE_COMPLETE );
	}

}
#endif /* FADE_OSD_AREA_SUPPORT */
