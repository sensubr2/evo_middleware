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
*  File Name           : gfx_sp.c
*  Author              : A.J. Goodwin
*  Originated          :
*
*  Description         : Graphics Effects Task Still Plane api routines
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*               Issue             Author           Date        Time
*  $Revision:   1.11  $$Author:   CERQUEIA  $$Date:   31 Jan 2003 11:38:20  $
*
******************************************************************************/
                                 
    
/* include files */

#include <stdio.h>

#include "type.h"
#include "ucos.h"

#include "hditype.h"
#include "hdistill.h"
#include "hdivideo.h"

#include "apitype.h"
#include "apigui.h"
#include "apigfx.h"

#include "coretask.h"
#include "scrnman.h"
#include "svmcontext.h"
#include "gfxcfg.h"

#include "gfx.h"
#include "gfxevent.h"
#include "gfx_sp.h"

/* constants */

#define MAX_X_COORDS       719
#define MAX_PAL_Y_COORDS   575 
#define MAX_NTSC_Y_COORDS  479

/* local routines */

/* CQ11654 - need this global variable so that we can make sure that FrameDecoded() does not call 
    APIEnableStillPlane() when the App has asked for the still plane to be disabled */
static BOOLEAN api_still_plane_enabled = TRUE;

volatile static BOOLEAN f_gfx_sp_reset_supported = TRUE;

/* STILL PLANE API ROUTINES */  

/*******************************************************************************
 *
 *  Function Name :  APIEnableStillPlane
 *  Description   :  This routine allows the application to control whether the
 *                   still plane is enabled or disabled The still plane should
 *                   first have been drawn using APIDrawStillPictMem() or
 *                   APIDrawStillPictObj()
 *
 *  Parameters    :  None
 *  Changes       :
 *  Returns       :  status
 *                      OK                - success 
 *                      ILLEGAL_FEATURE   - feature not supported 
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *                      ERROR             - failure
 *    
 ******************************************************************************/
 
STATUS APIEnableStillPlane(BOOLEAN still_plane_enabled)
{
#ifdef BUILD_STILL_PLANE_SUPPORT
    static BOOLEAN bInitialised=FALSE;
    static BOOLEAN bStillPlaneEnabled=FALSE;
    STATUS retstate = OK; /* return state of routine      */
    HDI_STATUS hdi_state; /* return status of hdi routine */
	/*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    api_still_plane_enabled = still_plane_enabled;
    if ((still_plane_enabled != TRUE) && (still_plane_enabled != FALSE))
    {
        retstate = ILLEGAL_PARAMETER;
    }
    else 
    {
        if (bInitialised && (bStillPlaneEnabled == still_plane_enabled))
        {
            /* state not changed - don't call HDI */
            retstate=OK;
        }
        else
        {
            hdi_state = HDIEnableStillPlaneXt(decoder, still_plane_enabled);
    
            retstate = GFXSPConvertHDItoAPIStatus(hdi_state, FALSE);

            if (retstate==OK)
            {
                bInitialised=TRUE;
                bStillPlaneEnabled=still_plane_enabled;
            }
        }
    }

#ifdef _INC_CLI
    cli_print("APIEnableStillPlane(%s) - returning %d\n", still_plane_enabled ? "TRUE" : "FALSE", retstate);
#endif
    
    return (retstate);
#else
    return (ILLEGAL_FEATURE);
#endif
}


/* CQ11654 - This function is called from FrameDecoded().  It is needed to ensure that FrameDecoded() does  */
/*    not call APIEnableStillPlane() when the App has asked for the still plane to be disabled.                             */
BOOLEAN stillPlaneEnabled(void)
{
    return api_still_plane_enabled;
}

/*******************************************************************************
 *
 *  Function Name :  APIDrawDataToStillPlane
 *  Description   :  This routine allows the application draw an I Frame onto
 *                   the Still Plane. The I Frame data is passed in directly as a
 *                   parameter.
 *
 *  Parameters    :  num_bytes       - number of bytes of I Frame data
 *                   x               - top left x-coord of area to be drawn
 *                   y               - top left y-coord of area to be drawn
 *                   event_qualifier - uniquely identifies the call
 *  Changes       :
 *  Returns       :  status
 *                      OK                - success
 *                      ERROR             - failure 
 *                      ILLEGAL_FEATURE   - feature not supported
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *    
 ******************************************************************************/
 
STATUS APIDrawDataToStillPlane(UBYTE *i_frame, ULONG num_bytes, USHORT x, USHORT y, UBYTE event_qualifier)
{
#ifdef BUILD_STILL_PLANE_SUPPORT
    STATUS retstate = OK;               /* return state of routine                        */ 
    GFX_PL_DRAW_STILL_PICT_MEM payload; /* payload of message to send to Still Plane task */
    STATUS status;                      /* return state of GFXSendMessage()               */

    if (f_gfx_sp_reset_supported == FALSE)
    {
    	retstate = ILLEGAL_FEATURE;
    }
    else if ((num_bytes == 0) || (i_frame == NULL))
    {
        retstate = ILLEGAL_PARAMETER;
    }
    else
    {
        /* parameters are OK so send off the parameters to the still plane task */
        /* set up payload */
        payload.image_plane     = STILL_PLANE;
        payload.x               = x;
        payload.y               = y;
        payload.num_bytes       = num_bytes;
        payload.i_frame         = i_frame;
        payload.event_qualifier = event_qualifier;
        
        /* send off the message */
        status = GFXSendMessage(GFX_EV_DRAW_STILL_PICT_MEM, &payload, sizeof(payload),GFX_EV_QUEUE);
        if (status != OK)
        {
            retstate = ERROR;
        }
    }

#ifdef _INC_CLI
    cli_print("APIDrawDataToStillPlane(0x%x, %u, %u, %u, %u) - returning %d\n", i_frame, num_bytes, x, y, event_qualifier, retstate);
#endif
    
    return (retstate);
#else
    return (ILLEGAL_FEATURE);
#endif
}

/*******************************************************************************
 *
 *  Function Name :  APIClearStillPlane
 *  Description   :  This routine allows the application to clear an area of the Still Plane
 *                   specified by the input parameters. The Still Plane is cleared
 *                   with a colour specified by one of the parameters.
 *
 *  Parameters    :  x        - top left x co-ordinate of area to clear
 *                   y        - top left y co-ordinate of area to clear
 *                   width    - width of area to clear in pixels
 *                   height   - height of area to clear in rows
 *                   colour_p - pointer to structure containing the colour to
 *                              clear the still plane to. The colour is
 *                              specified in 8 bit YUV format.  The transp
 *                              parameter in this structure is ignored in this
 *                              function
 *  Changes       :
 *  Returns       :  status
 *                      OK                - success 
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *                      ERROR             - failure
 *    
 ******************************************************************************/
 
STATUS APIClearStillPlane(USHORT x, USHORT y, USHORT width, USHORT height, OSDYUVCOLOUR *colour_p)
{
#ifdef BUILD_STILL_PLANE_SUPPORT
    STATUS retstate = OK;             /* return state of routine                        */  
    GFX_PL_CLEAR_STILL_PLANE payload; /* payload of message to send to Still Plane task */
    STATUS status;                    /* return state of GFXSendMessage                 */ 
    
    /* set up payload */

    payload.x        = x;
    payload.y        = y;
    payload.width    = width;
    payload.height   = height;
    payload.colour.y = colour_p->y;
    payload.colour.u = colour_p->u;
    payload.colour.v = colour_p->v;
    
    /* send off the message */
    
    status = GFXSendMessage(GFX_EV_CLEAR_STILL_PLANE, &payload, sizeof(payload),GFX_EV_QUEUE);
    
    if (status != OK)
    {
        retstate = ERROR;
    }

#ifdef _INC_CLI
    cli_print("APIClearStillPlane(%u, %u, %u, %u, ...) - returning %d\n", x, y, width, height, retstate);
#endif

    return (retstate);
#else
    return (ILLEGAL_FEATURE);
#endif
}

#ifdef BUILD_STILL_PLANE_SUPPORT
/*******************************************************************************
 *
 *  Function Name :  GFXSPConvertHDItoAPIStatus
 *  Description   :  Given an HDI status this routine returns the relevent
 *                   API status to be returned in the API routine. Some HDI
 *                   routines with parameters are called by API routines without
 *                   parameters. In these cases a HDI error code of PARAMETER_ERROR
 *                   is converted to the API status of ERROR. In all other
 *                   cases ILLEGAL_PARAMETER is returned.
 *                   Only used for Still Plane HDI return status.
 *
 *  Parameters    :  hdi_state - hardware return status 
 *                   param_error - TRUE convert hdi parameter error to ILLEGAL_PARAMETER
 *                                 FALSE convert hdi parameter error to ERROR.
 *  Changes       :
 *  Returns       :  status
 *                      API equivalent status
 *    
 ******************************************************************************/

STATUS GFXSPConvertHDItoAPIStatus(HDI_STATUS hdi_state, BOOLEAN param_error)
{
    STATUS retstate = ERROR;
    
    switch (hdi_state)
    {
        case OK: 
            retstate = OK;    
        break;
         
        case FEATURE_NOT_SUPPORTED:
        case FEATURE_NOT_IMPLEMENTED:        
            retstate = ILLEGAL_FEATURE;           
        break;
        
        case DECODE_IN_PROGRESS:
            retstate = WAITING_FOR_DECODE_COMPLETE;
        break;
        
        case STILL_DATA_ERROR:
            retstate = STILL_PLANE_DATA_ERROR;
        break;
        
        case VIDEO_ACTIVE:
            retstate = VIDEO_IS_ACTIVE;
        break; 
            
        case HARDWARE_RESTRICTION:
        case NO_PID:
        case NO_SPACE:
        case INCOMPLETE_TRANSFER:
        case LOAD_REQUEST_OVERFLOW:
        case FRAME_BUFFER_OVERFLOW:
        case LOAD_IN_PROGRESS:
        case NOT_OK:
            retstate = ERROR;
        break;

        case PARAMETER_ERROR:
            if (param_error == TRUE)
            {
                retstate = ILLEGAL_PARAMETER;
            }
            else
            {
                retstate = ERROR;
            }
        break;
        
        default:
            retstate = ERROR;
        break;
    }
    
    return(retstate);
    
}
#endif /* BUILD_STILL_PLANE_SUPPORT */

/*******************************************************************************
 *
 *  Function Name :  CheckHDIStillPlaneSupport
 *  Description   :  Called only once at the startup of the GFX Task.
 *                   Performs dummy call to HDIResetIFrameLoad to determine if 
 *                   the still plane feature is supported by the box. If not, 
 *                   f_sp_reset_supported is set to FALSE.
 *                   This may then be used by APIDrawDataToStillPlane in order to 
 *                   return the correct FEATURE_NOT_SUPPORTED status.
 *
 *  Parameters    :  none
 *  Changes       :  f_gfx_sp_reset_supported
 *  Returns       :  none
 *    
 ******************************************************************************/

void CheckHDIStillPlaneSupport(void)
{
#ifdef BUILD_STILL_PLANE_SUPPORT
    HDI_STATUS hdi_state;
	/*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    hdi_state = HDIResetIFrameLoadXt(decoder);
    if (hdi_state == FEATURE_NOT_SUPPORTED)
    {
    	f_gfx_sp_reset_supported = FALSE;
    }
  
#endif /* BUILD_STILL_PLANE_SUPPORT */
}

