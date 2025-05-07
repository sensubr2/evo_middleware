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
*  File Name           : gfx_vid.c
*  Author              : A.J. Goodwin
*  Originated          :
*
*  Description         : Graphics Effects Task API video routines
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*               Issue             Author           Date        Time
*  $Revision:   1.5  $$Author:   umeshns  $$Date:   May 15 2007 21:55:12  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdievent.h"
#include "hdivideo.h"

/* API includes */
#include "apitype.h"
#include "apigui.h"
#include "apigfx.h"
#include "apisvm.h"
#include "apihdtv.h"

/* Intermodule includes*/
#ifdef HDTV
#include "ed_edid.h"
#include "hdtv.h"
#endif
#include "svmcontext.h"

/* Intramodule includes*/
#include "gfxcfg.h"

#ifdef BUILD_VIDEO_PLANE_SUPPORT
/* constants */  

/* local routines */

static STATUS GFXVIDConvertHDItoAPIStatus(HDI_STATUS hdi_state);

/* static variables */           

static BOOLEAN input_window_set  = FALSE; /* set to TRUE when APISetInputVideoWindow  */
static BOOLEAN output_window_set = FALSE; /* set to TRUE when APISetOutputVideoWindow */
#endif

/* Video Window API ROUTINES */  

/*******************************************************************************
*
*  Function Name :  APISetInputVideoWindow
*  Description   :  This routine sets up the input window which determines the
*                   area of incoming video to be displayed.
*
*  Parameters    :  horz_ratio -   horizontal point in the incoming video which
*                                  corresponds to the top left hand corner of the
*                                  area to be displayed.
*                   vert_ratio -   vertical point in the incoming video which
*                                  corresponds to the top left hand corner of the
*                                  area to be displayed.
*                   width_ratio  - width of area to be displayed in pixels
*                   height_ratio - height of area to be displayed in rows
*
*                   All parameters are input as a percentage of the size of the
*                   incoming video, using the range 0 (0%) to 32768 (100%)                             
*  Changes       :
*  Returns       :  status
*                      OK                - success
*                      ILLEGAL_PARAMETER - invalid parameter passed
*                      ERROR             - failure
*    
******************************************************************************/

STATUS APISetInputVideoWindow(USHORT horz_ratio, USHORT vert_ratio, USHORT width_ratio, USHORT height_ratio)
{
#ifdef BUILD_VIDEO_PLANE_SUPPORT
   STATUS retstate = OK; /* return state of routine      */
   HDI_STATUS hdi_state; /* return status of hdi routine */
   /*CQ:1277469:PIP Enabling multiple decoder based component control*/
   DEVICE_NO decoder;
   decoder=GetDefaultContextDecoder();
   /* check parameters */ 
   if ((width_ratio == 0) || (height_ratio == 0))
   {
      retstate = ILLEGAL_PARAMETER;
   }
   else
   {
      hdi_state = HDISetInputVideoWindowXt(decoder, horz_ratio, vert_ratio, width_ratio, height_ratio);
      
      retstate = GFXVIDConvertHDItoAPIStatus(hdi_state);
      
      if (retstate == OK)
      {
#ifdef HDTV
         /* inform HDTV module of change */
         
         /* was this to full screen? */
         if ((horz_ratio == 0) && (vert_ratio == 0) && 
             (width_ratio == FULL_WIDTH_RATIO) && (height_ratio == FULL_HEIGHT_RATIO))
         {
            HDTVVideoInputWinChange(TRUE);
         }
         else
         {
            HDTVVideoInputWinChange(FALSE);
         }
#endif       
         /* input window has been successfully set */
         input_window_set = TRUE;
      }
   }
   
   return (retstate);
#else
   return (ILLEGAL_FEATURE);
#endif
}

/*******************************************************************************
*
*  Function Name :  APISetOutputVideoWindow
*  Description   :  This routine specifies the output window. This window
*                   determines where on the TV display the encoded video is 
*                   shown. Unlike the input window, the output window parameters
*                   are specified in absolute values.
*
*  Parameters    :  x - horizontal value of top left corner of output window in pixels
*                   y - vertical value of top left corner of output window in rows
*                   width - width of output window in pixels
*                   height - height of output window in rows 
*
*                   All parameters are input as a percentage of the size of the
*                   incoming video, using the range 0 (0%) to 32768 (100%)                             
*  Changes       :
*  Returns       :  status
*                      OK                - success
*                      ILLEGAL_PARAMETER - invalid parameter passed
*                      ERROR             - failure
*    
******************************************************************************/

STATUS APISetOutputVideoWindow(USHORT x, USHORT y, USHORT width, USHORT height)
{
#ifdef BUILD_VIDEO_PLANE_SUPPORT
   STATUS retstate = OK; /* return state of routine      */
   HDI_STATUS hdi_state; /* return status of hdi routine */
   /*CQ:1277469:PIP Enabling multiple decoder based component control*/
   DEVICE_NO decoder;
   decoder=GetDefaultContextDecoder();
   {
      hdi_state = HDISetOutputVideoWindowXt(decoder, x, y, width, height);
      
      
      retstate = GFXVIDConvertHDItoAPIStatus(hdi_state);
      
      if (retstate == OK)
      {
         /* output window has been successfully set */
         
         output_window_set = TRUE;
      }
      
   }
   
   return (retstate);
#else
   return (ILLEGAL_FEATURE);
#endif
}

/*******************************************************************************
*
*  Function Name :  APIMoveOutputVideoWindow
*  Description   :  This routine is similar to  APISetOutputVideoWindow. The extra
*                   parameter is to control the speed of moving the window.  When
*                   output windows are not enabled, this command's behaviour is
*                   identical to APISetOutputVideoWindow.  When output windowing
*                   is enabled the window is moved in N stepsto the specified
*                   position and size.  Unlike the input window, the output window 
*                   parameters are specified in absolute values.
*
*  Parameters    :  x - horizontal value of top left corner of output window in pixels
*                   y - vertical value of top left corner of output window in rows
*                   width - width of output window in pixels
*                   height - height of output window in rows 
*                   steps - Number of steps (frames ) to execute the move.
*
*  Changes       :
*  Returns       :  status
*                      OK                - success
*                      ILLEGAL_PARAMETER - invalid parameter passed
*                      ERROR             - failure
*    
******************************************************************************/
STATUS APIMoveOutputVideoWindow( USHORT x,  USHORT y,       USHORT width, 
                                            USHORT height,  USHORT steps )
{
#if defined BUILD_VIDEO_PLANE_SUPPORT && defined MOVE_VIDEO_WINDOW_SUPPORT
   STATUS retstate = OK; /* return state of routine      */
   HDI_STATUS hdi_state; /* return status of hdi routine */ 
   /*CQ:1277469:PIP Enabling multiple decoder based component control*/
   DEVICE_NO decoder;
   decoder=GetDefaultContextDecoder();
   
   /* check parameters */   
   
   {
      hdi_state = HDIMoveOutputVideoWindowXt(decoder, x, y, width, height, steps);
      
      
      retstate = GFXVIDConvertHDItoAPIStatus(hdi_state);
      
      if (retstate == OK)
      {
         /* output window has been successfully set */
         
         output_window_set = TRUE;
      }
      
   }
   
   return (retstate);
#else
   return (ILLEGAL_FEATURE);
#endif
}


/*******************************************************************************
*
*  Function Name :  APIEnableIOVideoWindows
*  Description   :  This routine allows the application to individually enable/disable
*                   the input and output video windows.
*
*  Parameters    :  input_enable -  TRUE enables the input window
*                                   FALSE disables the output window
*                   output_enable - TRUE enables the input window
*                                   FALSE enables the output window
*                          
*  Changes       :
*  Returns       :  status
*                      OK                - success
*                      ILLEGAL_PARAMETER - invalid parameter passed
*                      ERROR             - failure
*    
******************************************************************************/

STATUS APIEnableIOVideoWindows(BOOLEAN input_enable, BOOLEAN output_enable)
{
#ifdef BUILD_VIDEO_PLANE_SUPPORT
   STATUS retstate = OK; /* return state of routine      */
   HDI_STATUS hdi_state; /* return status of hdi routine */
   /*CQ:1277469:PIP Enabling multiple decoder based component control*/
   DEVICE_NO decoder;
   decoder=GetDefaultContextDecoder();
   /* check parameters */ 
   if (((input_enable != TRUE) && (input_enable != FALSE)) ||
      ((output_enable != TRUE) && (output_enable != FALSE)))
   {
      retstate = ILLEGAL_PARAMETER;
   }
   else if ((input_enable == TRUE) && (input_window_set == FALSE)) 
   {
      retstate = INPUT_WINDOW_NOT_SET;
   }
   else if ((output_enable == TRUE) && (output_window_set == FALSE)) 
   {
      retstate = OUTPUT_WINDOW_NOT_SET;
   }
   else
   {
      hdi_state = HDIEnableIOVideoWindowsXt(decoder, input_enable, output_enable);
      retstate = GFXVIDConvertHDItoAPIStatus(hdi_state);
   }
   
   return (retstate);
#else
   return (ILLEGAL_FEATURE);
#endif
}

#ifdef AR_BACKWARD_COMPATIBILITY
/*******************************************************************************
*
*  Function Name :  APISetBackground
*  Description   :  This routine sets the background plane to the specified
*                   colour.
*
*  Parameters    : colour_p - pointer to structure containing the colour to be
*                             used as the background colour. The colour is
*                             specified in 8 bit YUV format.  The transp
*                             parameter in this structure is ignored in this
*                             function
*                          
*  Changes       :
*  Returns       :  status
*                      OK                - success
*                      ILLEGAL_PARAMETER - invalid parameter passed
*                      ILLEGAL_FEATURE   - feature not supported
*                      ERROR             - failure
*    
******************************************************************************/

STATUS APISetBackground(OSDYUVCOLOUR *colour_p)
{
#ifdef BUILD_VIDEO_PLANE_SUPPORT
   STATUS retstate = OK; /* return state of routine      */
   HDI_STATUS hdi_state; /* return status of hdi routine */  
   YUV_COLOUR hdi_colour;
   /*CQ:1277469:PIP Enabling multiple decoder based component control*/
   DEVICE_NO decoder;
   decoder=GetDefaultContextDecoder();
   /* check parameters */ 
   
   
   if (colour_p == NULL)
   {
      retstate = ILLEGAL_PARAMETER;
   }
   else
   {
     hdi_colour.y = colour_p->y;
     hdi_colour.u = colour_p->u;
     hdi_colour.v = colour_p->v;

      hdi_state = HDISetBackgroundXt(decoder, &hdi_colour);
      
      retstate = GFXVIDConvertHDItoAPIStatus(hdi_state);
   }
   
   return (retstate);
#else
   return (ILLEGAL_FEATURE);
#endif
}

/*******************************************************************************
*
*  Function Name :  APIEnableVideoPlane
*  Description   :  This routine allows the application to control whether the
*                   video plane is enabled or disabled. If the video plane
*                   is enabled then its contents should be used when the various
*                   image planes are combined to form the final image.
*
*  Parameters    :  video_plane_enabled - TRUE enables the video plane
*                                         FALSE disables the video plane
*                          
*  Changes       :
*  Returns       :  status
*                      OK                - success
*                      ILLEGAL_PARAMETER - invalid parameter passed
*                      ERROR             - failure
*    
******************************************************************************/

STATUS APIEnableVideoPlane(BOOLEAN video_plane_enabled)
{
#ifdef BUILD_VIDEO_PLANE_SUPPORT
   STATUS retstate = OK; /* return state of routine      */
   HDI_STATUS hdi_state; /* return status of hdi routine */ 
   /*CQ:1277469:PIP Enabling multiple decoder based component control*/
   DEVICE_NO decoder;
   decoder=GetDefaultContextDecoder();

   /* check parameters */ 
   
   
   if ((video_plane_enabled != TRUE) && (video_plane_enabled != FALSE))
   {
      retstate = ILLEGAL_PARAMETER;
   }
   else
   {
      hdi_state = HDIEnableVideoPlaneXt(decoder, video_plane_enabled);
      
      
      retstate = GFXVIDConvertHDItoAPIStatus(hdi_state);
      
   }
   
   return (retstate);
#else
   return (ILLEGAL_FEATURE);
#endif
}
#endif

#ifdef BUILD_VIDEO_PLANE_SUPPORT
/*******************************************************************************
 *
 *  Function Name :  GFXVIDConvertHDItoAPIStatus
 *  Description   :  Given an HDI status this routine returns the relevent
 *                   API status to be returned in the API routine.
 *                   Only used for the video HDI return status.
 *
 *  Parameters    :  hdi_state - hardware return status
 *  Changes       :
 *  Returns       :  status
 *                      API equivalent status
 *    
 ******************************************************************************/

static STATUS GFXVIDConvertHDItoAPIStatus(HDI_STATUS hdi_state)
{
    STATUS retstate = ERROR;
    
    switch (hdi_state)
    {
        case OK: 
            retstate = OK;    
        break;
         
        case FEATURE_NOT_SUPPORTED:        
            retstate = ILLEGAL_FEATURE;           
        break;
        
        case NO_INPUT_WINDOW:
            retstate = INPUT_WINDOW_NOT_SET;
        break;
        
        case NO_OUTPUT_WINDOW:        
            retstate = OUTPUT_WINDOW_NOT_SET; 
        break;
        
        case PARAMETER_ERROR:
        case NOT_OK:
            retstate = ERROR;
        break;
        
        default:
            retstate = ERROR;
        break;
    }
    
    return(retstate);
}
#endif /* BUILD_VIDEO_PLANE_SUPPORT */
