/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Video handler
*  File Name           :  video.c
*  Author              :  Steve Taylor
*
*  Description         :  This modules handles full screen video and, optionally,
*                      :  embedded video windows in HTML pages.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.43.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 11:04:04  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "device.h"
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "apigui32.h"
#include "apigfx.h"
#include "api_ieng.h"
#include "appmgr.h"
#include "jsapi.h"
#include "apiscrmn.h"

#include "frame.h"
#include "browser.h"
#include "apiofs.h"
#include "contobj.h"
#include "bpalette.h"
#include "htmltag.h"
#include "css.h"
#include "actobj.h"
#ifdef FORMS_INCLUDED
#include "form.h"
#endif
#include "table.h"
#include "video.h"

#define VIDEO_WINDOW_FRAME_WIDTH    (8)

/* Y coordinate offset for the start of the OSD area relative to full
   screen video */
#define OSD_Y_START_OFFSET          (4)

static BOOLEAN f_bFullScreenVideo = FALSE;
static BOOLEAN f_bVideoShown = FALSE;
static BOOLEAN f_bInputWindowSet = FALSE;

static FRAME *f_videoFrame = NULL;

/*****************************************************************************
*
* Function Name :   Video_Initialise
* Description   :   Initialise video status
*
* Parameters    :   bVideoShown - whether video is currently showing
* Changes       :
* Returns       :
*
*****************************************************************************/
void Video_Initialise(BOOLEAN bVideoShown)
{
    COMPONENT_STATUS status;
    SERVICE_REF      Service;
    TAG              tempConn;
    APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;	


#ifndef PLATFORM_RETAIN_DISPLAYFORMAT_ON_BROWSER_STARTUP /* CQ - 958238 */

#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("Video_Initialise(): Moving to full screen video\n");
#endif

    /* We need to know that the video window is in a given state -- i.e. full screen */
#ifdef INPUT_VIDEO_WINDOW_SUPPORTED
	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_SET_INPUT_WINDOW;
	control_info.control_param.input_window_info.x =0;
	control_info.control_param.input_window_info.y =0;	
	control_info.control_param.input_window_info.width=32768;	
	control_info.control_param.input_window_info.height=32768;		
	status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);	
#endif
	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_MOVE_OUTPUT_WINDOW;
	control_info.control_param.move_output_window_info.out_win.x = (USHORT)0;
	control_info.control_param.move_output_window_info.out_win.y = (USHORT)0;	
	control_info.control_param.move_output_window_info.out_win.width= (USHORT)0;	
	control_info.control_param.move_output_window_info.out_win.height= (USHORT)0;		
	control_info.control_param.move_output_window_info.steps= (USHORT)OSD_MOVE_STEPS;		
       status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);	
    if (status!=OK)
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Failed while zooming video window to fullscreen : APIMoveOutputVideoWindow(...) failed (%d) - trying APISetOutputVideoWindow\n", status);
#endif

	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_SET_OUTPUT_WINDOW;
	control_info.control_param.output_window_info.x = (USHORT)0;
	control_info.control_param.output_window_info.y = (USHORT)0;	
	control_info.control_param.output_window_info.width= (USHORT)0;
	control_info.control_param.output_window_info.height= (USHORT)0;		
       status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);	
        if (status!=OK)
        {
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("Failed while setting video window to fullscreen : APISetOutputVideoWindow(...) failed (%d)\n", status);
#endif
        }
    }

#else

#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("Video_Initialise(): retaining display format\n");
#endif

	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
	control_info.control_param.enable_IO_window_info.input_win_enable = FALSE;
	control_info.control_param.enable_IO_window_info.output_win_enable = FALSE;
	status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);

#endif

    f_bFullScreenVideo = TRUE;
    f_bInputWindowSet = FALSE;

    f_bVideoShown = bVideoShown;

    f_videoFrame = NULL;

    APPMGRGetCurrentXConnection (&tempConn);
    APPMGRServiceCurrentComponentStatus(&Service, CT_VIDEO,  &status, tempConn);
    if ( (status != CS_RUNNING) &&
         (status != CS_WAITING_RUNNING) &&
         (status != CS_AWAITING_CW_VALID))
    {
        	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_PLANE;
		control_info.control_param.enable_plane_info =FALSE;
	       APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);	
		
		f_bVideoShown = FALSE;
    }
}

/*****************************************************************************
*
* Function Name :   Video_Reset
* Description   :   Reset video status
*
* Parameters    :   None
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS Video_Reset(void)
{
    STATUS status;
    APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;	

    if (!f_bVideoShown)
    {
#ifdef VIDEOPLANE_SUPPORTED
        if (!f_bFullScreenVideo)
        {

#ifndef PLATFORM_RETAIN_DISPLAYFORMAT_ON_BROWSER_STARTUP

#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("Video_Initialise(): Moving to full screen video\n");
#endif
            /* set the default video size to full screen, so the user doesn't see any small video windows */
#ifdef INPUT_VIDEO_WINDOW_SUPPORTED
	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_SET_INPUT_WINDOW;
	control_info.control_param.input_window_info.x =0;
	control_info.control_param.input_window_info.y =0;	
	control_info.control_param.input_window_info.width=32768;	
	control_info.control_param.input_window_info.height=32768;		
	status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);	
#endif
	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_MOVE_OUTPUT_WINDOW;
	control_info.control_param.move_output_window_info.out_win.x = (USHORT)0;
	control_info.control_param.move_output_window_info.out_win.y = (USHORT)0;	
	control_info.control_param.move_output_window_info.out_win.width= (USHORT)0;	
	control_info.control_param.move_output_window_info.out_win.height= (USHORT)0;		
	control_info.control_param.move_output_window_info.steps= (USHORT)OSD_MOVE_STEPS;		
       status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);	
            if (status!=OK)
            {
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("Failed while zooming video window to fullscreen : APIMoveOutputVideoWindow(...) failed (%d) - trying APISetOutputVideoWindow\n", status);
#endif

		control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_SET_OUTPUT_WINDOW;
		control_info.control_param.output_window_info.x = (USHORT)0;
		control_info.control_param.output_window_info.y = (USHORT)0;	
		control_info.control_param.output_window_info.width= (USHORT)0;	
		control_info.control_param.output_window_info.height= (USHORT)0;		
	       status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);	
                if (status!=OK)
                {
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("Failed while setting video window to fullscreen : APISetOutputVideoWindow(...) failed (%d)\n", status);
#endif
                }
            }
            	    	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
	    	control_info.control_param.enable_IO_window_info.input_win_enable = FALSE;
	    	control_info.control_param.enable_IO_window_info.output_win_enable = TRUE;		
	       status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);			

#else

#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("Video_Initialise(): retaining display format\n");
#endif
		control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
		control_info.control_param.enable_IO_window_info.input_win_enable = FALSE;
		control_info.control_param.enable_IO_window_info.output_win_enable = FALSE;
		status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);
#endif

            f_bFullScreenVideo = TRUE;
            f_bInputWindowSet = FALSE;
            f_videoFrame = NULL;
        }
#endif
    }

    return (OK);
}

/*****************************************************************************
*
* Function Name :   Video_RecoverAfterApp
* Description   :   Called on termination of another iTV Engine & returning to Browser.
*					Reset video to last state known to Browser before running another App
*					Engine (eg VM). Since we do not know how the video was left after
*					that application.
*
* Parameters    :   None
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS Video_RecoverAfterApp(void)
{
	STATUS status = OK;

	if (!f_bFullScreenVideo || !f_bVideoShown)
	{
		/* If we had a video window then we should leave it to the current frameset to
		 * re-render it.
		 * At this point we should simply reset the video to full screen but ensure it is
		 * hidden first.
		 *
		 * If we had no video, assume state was changed in JVM so set it back
		 */
		f_bVideoShown = TRUE;	/* Need to toggle flag to allow Hide to occur. */
		Video_Hide(NULL);
	}

	return(status);
}

/*****************************************************************************
*
* Function Name :   Video_ShowWindow
* Description   :   Show video in a window
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS Video_ShowWindow(FRAME *frame, USHORT x, USHORT y, USHORT width, USHORT height, ULONG bg_colour, BOOLEAN bClearOsdArea)
{
    STATUS  status;
    TAG     tempConn=0;
	    APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;	


		control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_SET_OUTPUT_WINDOW;
		control_info.control_param.output_window_info.x = (USHORT)x;
		control_info.control_param.output_window_info.y = (USHORT)y;	
		control_info.control_param.output_window_info.width= (USHORT)width;	
		control_info.control_param.output_window_info.height= (USHORT)height;		
	       status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);	
    if (status!=OK)
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Failed to set video window size - APISetOutputVideoWindow(%d, %d, %d, %d) failed (%d)\n", x, y, width, height, status);
#endif
    }

    if (status==OK)
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("INFO: Showing windowed video (%u, %u, %u, %u)\n", x, y, width, height);
#endif
                    	    	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
	    	control_info.control_param.enable_IO_window_info.input_win_enable = f_bInputWindowSet;
	    	control_info.control_param.enable_IO_window_info.output_win_enable = TRUE;		
	       status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);			

        if (!f_bVideoShown)
        {
            APPMGRGetCurrentXConnection (&tempConn);
            APPMGRServiceStartVideoDecoding(tempConn);
            /* Turn on the video */
                    	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_PLANE;
		control_info.control_param.enable_plane_info =TRUE;
	       APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);	

            f_bVideoShown=TRUE;
        }
        f_bFullScreenVideo=FALSE;

		if (bClearOsdArea)
		{
			/* Draw a transparent area in which to show the video - leaving a small border to cover overscan area */
			APIDrawRectangleTrueColour(tarea, (USHORT)(x + VIDEO_WINDOW_FRAME_WIDTH), (USHORT)(x + width - VIDEO_WINDOW_FRAME_WIDTH), (USHORT)(y + VIDEO_WINDOW_FRAME_WIDTH), (USHORT)(y + height - VIDEO_WINDOW_FRAME_WIDTH), TRANSP_COLOUR_INDEX);
		}

        f_videoFrame = frame;
    }

    return (status);
}

/*****************************************************************************
*
* Function Name :   Video_ShowFullScreen
* Description   :   Show full screen video
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS Video_ShowFullScreen(BOOLEAN bClearOsdArea)
{
    STATUS  status=OK;
    TAG     tempConn;
    APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;	

#ifndef PLATFORM_RETAIN_DISPLAYFORMAT_ON_BROWSER_STARTUP

#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("Video_Initialise(): Moving to full screen video\n");
#endif

#ifdef VIDEOPLANE_SUPPORTED
    if (!f_bFullScreenVideo)
    {
        if (f_bVideoShown)
        {
			if (bClearOsdArea)
			{
				/* Clear the screen so we can see it... */
				APIDrawRectangleTrueColour(tarea, 0, (USHORT)(g_ActiveScreenWidth + g_LeftMargin + g_RightMargin), 0, (USHORT)(g_ActiveScreenHeight + (g_TopMargin + g_BottomMargin)), TRANSP_COLOUR_INDEX);
			}
        }

        /* 'zoom' video to full screen from previous size */
#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("Video_ShowFullScreen(): Resizing to fullscreen video\n");
#endif
	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_MOVE_OUTPUT_WINDOW;
	control_info.control_param.move_output_window_info.out_win.x = (USHORT)0;
	control_info.control_param.move_output_window_info.out_win.y = (USHORT)0;	
	control_info.control_param.move_output_window_info.out_win.width= (USHORT)0;	
	control_info.control_param.move_output_window_info.out_win.height= (USHORT)0;		
	control_info.control_param.move_output_window_info.steps= (USHORT)OSD_MOVE_STEPS;		
       status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);	
       
        if (status!=OK)
        {
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("Failed while zooming video window to fullscreen : APIMoveOutputVideoWindow(...) failed (%d) - trying APISetOutputVideoWindow\n", status);
#endif

		control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_SET_OUTPUT_WINDOW;
		control_info.control_param.output_window_info.x = (USHORT)0;
		control_info.control_param.output_window_info.y = (USHORT)0;	
		control_info.control_param.output_window_info.width= (USHORT)0;	
		control_info.control_param.output_window_info.height= (USHORT)0;		
	       status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);	
            
            if (status!=OK)
            {
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("Failed while setting video window to fullscreen : APISetOutputVideoWindow(...) failed (%d)\n", status);
#endif
            }
        }
    }
#endif

#else

#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("Video_Initialise(): retaining display format\n");
#endif

#endif

    if (status==OK)
    {
#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("Video_ShowFullScreen(): Showing fullscreen video\n");
#endif
                    	    	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
	    	control_info.control_param.enable_IO_window_info.input_win_enable = FALSE;
	    	control_info.control_param.enable_IO_window_info.output_win_enable = FALSE;		
	       status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);			
        
        f_bInputWindowSet = FALSE;
#ifdef STILLPLANE_SUPPORTED
        /* Turn off the still plane */
        APIEnableStillPlane(FALSE);
#endif
        if (!f_bVideoShown)
        {
            APPMGRGetCurrentXConnection (&tempConn);
            APPMGRServiceStartVideoDecoding(tempConn);
            /* Turn on the video */
                    	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_PLANE;
		control_info.control_param.enable_plane_info =TRUE;
	       APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);	

            f_bVideoShown=TRUE;

			if (bClearOsdArea)
			{
				/* Clear the screen so we can see it... */
				APIDrawRectangleTrueColour(tarea, 0, (USHORT)(g_ActiveScreenWidth + g_LeftMargin + g_RightMargin), 0, (USHORT)(g_ActiveScreenHeight + (g_TopMargin + g_BottomMargin)), TRANSP_COLOUR_INDEX);
			}
        }
        f_bFullScreenVideo=TRUE;
    }

    return (status);
}

void Video_Hide(FRAME *frame)
{
    APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;	


    if (!frame || (!f_bFullScreenVideo && (frame == f_videoFrame)))
    {
#ifdef OUTPUT_DEBUG_INFO
		DEBUG_OutputDebugString("Video_Hide(0x%x): Hiding video\n", frame);
#endif
                    	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_PLANE;
		control_info.control_param.enable_plane_info =FALSE;
	       APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);	

        f_bVideoShown = FALSE;
        Video_Reset();
    }
}

BOOLEAN Video_IsShowingFullScreen(void)
{
    return (BOOLEAN)(f_bVideoShown && f_bFullScreenVideo);
}

BOOLEAN Video_IsShowing(void)
{
    return (f_bVideoShown);
}

#ifdef INPUT_VIDEO_WINDOW_SUPPORTED
/*******************************************************************************
*
*  Function Name :  Video_SetInputWindow
*  Description   :  This routine sets up the input window which determines the
*                   area of incoming video to be displayed.
*
*  Parameters    :  horz_value -   horizontal point in the incoming video which
*                                  corresponds to the top left hand corner of the
*                                  area to be displayed.
*                   horz_value_spec - whether absolute pixel or percentage ratio spec
*                   vert_value -   vertical point in the incoming video which
*                                  corresponds to the top left hand corner of the
*                                  area to be displayed.
*                   vert_value_spec - whether absolute pixel or percentage ratio spec
*                   width_value  - width of area to be displayed in pixels
*                   width_value_spec - whether absolute pixel or percentage ratio spec
*                   height_value - height of area to be displayed in rows
*                   height_value_spec - whether absolute pixel or percentage ratio spec
*
*                   All parameters are input as a percentage of the size of the
*                   incoming video or as an absolute pixel coordinate
*  Changes       :
*  Returns       :  status
*
******************************************************************************/
STATUS Video_SetInputWindow(USHORT horz_value, WIDTH_SPECIFICATION horz_value_spec,
                            USHORT vert_value, WIDTH_SPECIFICATION vert_value_spec,
                            USHORT width_value, WIDTH_SPECIFICATION width_value_spec,
                            USHORT height_value, WIDTH_SPECIFICATION height_value_spec)
{
    STATUS       status=OK;
#ifdef VIDEOPLANE_SUPPORTED
    USHORT       api_horz_ratio, api_vert_ratio, api_width_ratio, api_height_ratio;
    VIDEO_CONFIG vid_cfg;
	TAG          tempConn;
    APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;	


    /* Must have valid width and height parameters */
    if (width_value > 0 && height_value > 0)
    {
        /* Find out what the current video resolution is */
        APPMGRGetCurrentXConnection (&tempConn);
        if (APPMGRServiceEnquireVideoParameters(&vid_cfg, tempConn)==OK)
        {
            /* The API call takes a ratio percentage from 0 to 32768 for each of the params... */
            if (horz_value_spec==WS_PERCENTAGE)
            {
                api_horz_ratio = (USHORT)((horz_value * 32768) / 100);
            }
            else
            {
                api_horz_ratio = (USHORT)((horz_value * 32768) / vid_cfg.horiz_res);
            }
            if (vert_value_spec==WS_PERCENTAGE)
            {
                api_vert_ratio = (USHORT)((vert_value * 32768) / 100);
            }
            else
            {
                api_vert_ratio = (USHORT)((vert_value * 32768) / vid_cfg.vert_res);
            }
            if (width_value_spec==WS_PERCENTAGE)
            {
                api_width_ratio = (USHORT)((width_value * 32768) / 100);
            }
            else
            {
                api_width_ratio = (USHORT)((width_value * 32768) / vid_cfg.horiz_res);
            }
            if (height_value_spec==WS_PERCENTAGE)
            {
                api_height_ratio = (USHORT)((height_value * 32768) / 100);
            }
            else
            {
                api_height_ratio = (USHORT)((height_value * 32768) / vid_cfg.vert_res);
            }

            /* Tell the API to set and use the input video window */
	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_SET_INPUT_WINDOW;
	control_info.control_param.input_window_info.x =(USHORT)api_horz_ratio;
	control_info.control_param.input_window_info.y =(USHORT)api_vert_ratio;	
	control_info.control_param.input_window_info.width=(USHORT)api_width_ratio;	
	control_info.control_param.input_window_info.height=(USHORT)api_height_ratio;		
	status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);	
            
            if (status==OK)
            {
                f_bInputWindowSet = TRUE;
            }
            else
            {
                f_bInputWindowSet = FALSE;
            }
        }
    }
    /* Invalid parameters */
    else
    {
        status = ERROR;
    }

#endif
    return(status);
}

/*****************************************************************************
*
* Function Name : Video_SetInputWindowFrame
* Description   : Sets the video input window to match the size and position
*                 of a given frame
*
* Arguments     : IN: frame - Pointer to the frame
* Modifies      :
* Returns       : OK if successful
*
*****************************************************************************/
STATUS Video_SetInputWindowFrame(FRAME *frame)
{
    STATUS rc = ERROR;
    APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;	

    if (frame != NULL)
    {
        USHORT osdX;
        USHORT osdY;
        USHORT osdWidth;
        USHORT osdHeight;

        /* Get the dimensions of the OSD area */
        rc = APIGetAreaPos(tarea, &osdX, &osdY, &osdWidth, &osdHeight);

        /* Take into consideration the Y start offset of the OSD area
           relative to the full screen video area */
        osdHeight += OSD_Y_START_OFFSET;

        if (rc == OK)
        {
            USHORT horzRatio   = (USHORT)((frame->rect.x_start * 32768) / osdWidth);
            USHORT vertRatio   = (USHORT)((frame->rect.y_start * 32768) / osdHeight);
            USHORT widthRatio  = (USHORT)((frame->rect.width * 32768) / osdWidth);
            USHORT heightRatio = (USHORT)((frame->rect.height * 32768) / osdHeight);

            /* Set the input video window */
            	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_SET_INPUT_WINDOW;
	control_info.control_param.input_window_info.x =(USHORT)horzRatio;
	control_info.control_param.input_window_info.y =(USHORT)vertRatio;	
	control_info.control_param.input_window_info.width=(USHORT)widthRatio;	
	control_info.control_param.input_window_info.height=(USHORT)heightRatio;		
	rc= APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);	


            /* Flag whether we have successfully set the input video window */
            f_bInputWindowSet = (rc == OK) ? TRUE : FALSE;
        }
    }
    return rc;
}

#endif /* INPUT_VIDEO_WINDOW_SUPPORTED */


