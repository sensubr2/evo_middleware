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
*  File Name           :    still.c
*  Author              :    Mans Rullgard
*  Creation Date       :    05/2006
*
*  Description         :    Still plane control
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.14  $$Author:   relixj  $$Date:   May 11 2007 16:10:06  $
*
******************************************************************************/

#include <string.h>
#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "apiscrmn.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apievent.h"
#include "apigfx.h"
#include "coretask.h"
#include "davinciapi.h"
#include "legacygraphics.h"
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "davinciconfig.h"

#include "xtvtypes.h"
#include "device.h"
#include "apisvm.h"

#include "apihdtv.h"
#include "stillplane.h"
#include "apigfxex.h"

#ifdef CDI_IMPLEMENTATION
#include <blitter.h>
#include "cdi_surface.h"
#include "cdi_blender.h"
#endif //CDI_IMPLEMENTATION

#ifdef GRAPHICS_IFRAME_CACHE_USED
#include "iframecachemgr.h"
#endif


#define INVALID_RESOURCE_ID (-1) /*Interactive Iframes are not to be cached*/

#ifdef CDI_IMPLEMENTATION
extern int32_t  iframesurface_clear(uint32_t _x, uint32_t _y, uint32_t _width, uint32_t _height,uint32_t _argb);
extern int32_t iframesurface_reconfigure(uint16_t width, uint16_t height);
extern int32_t cdi_start( int32_t *pwidth, int32_t *pheight,uint8_t bFillSurface);
#endif

#ifdef WIN32
    extern g_watching_625;
#endif

#ifndef CDI_IMPLEMENTATION

static int IFRAME_WIDTH = 720;
#ifdef NTSC_LINE_STANDARD_SUPPORTED
static int IFRAME_HEIGHT = 480;
#else
static int IFRAME_HEIGHT = 576;
#endif

static hDavinciCanvas stillplane;

static int32_t init_stillplane(void)
{


#ifdef WIN32
    int16_t height = 0;

    height = daVinci3_GetCurrentOSDHeight();
     switch(height) {
    case VIDEO_VERTICAL_RESOLUTION_480:
        {IFRAME_HEIGHT = 480;IFRAME_WIDTH = 720;}
    	break;
    case VIDEO_VERTICAL_RESOLUTION_576:
        {IFRAME_HEIGHT = 576;IFRAME_WIDTH = 720;}
        break;
    case VIDEO_VERTICAL_RESOLUTION_720:
        {IFRAME_HEIGHT = 720;IFRAME_WIDTH = 1280;}
        break;
    default:
        break;
    }

#else
#ifdef NTSC_LINE_STANDARD_SUPPORTED
    /* TODO: Need to decide dynamically in STB as well */
    IFRAME_HEIGHT = 480;
#else 
    IFRAME_HEIGHT = 576;
#endif

#endif
    return daVinci3_CreateCanvas(LGClientID, "STILL_PLANE", 0, 0, IFRAME_WIDTH, IFRAME_HEIGHT,
                                 &stillplane);
}
#endif /* !CDI_IMPLEMENTATION */

STATUS APIDrawDataToStillPlane(UBYTE *i_frame, ULONG num_bytes, USHORT x,
                               USHORT y, UBYTE event_qualifier)
{
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIDrawDataToStillPlane"));
    if(i_frame == NULL || num_bytes == 0)
    {
        return ILLEGAL_PARAMETER;
    }
#ifndef CDI_IMPLEMENTATION
    if(stillplane == NULL)
    {
        DAVINCI(init_stillplane());
    }
#endif

#ifdef ENABLE_LP64_SUPPORT
    num_bytes |= (uint32_t)event_qualifier << 24;
#else
    num_bytes |= event_qualifier << 24;
#endif /*ENABLE_LP64_SUPPORT*/

#if !defined CDI_IMPLEMENTATION
	DAVINCI(daVinci3_DecodeIFrame(LGClientID, stillplane, x, y, i_frame, num_bytes));
#elif 0
       if (jpeg_sig_cmp((UBYTE*)i_frame, 0, 10) != 0)
	  {
	      DBG((CVR_FRQ, MOD_LGC, "APIDrawDataToStillPlane::Improper Data\n"));
		return NOT_OK;
	   }
	   else
	    {
    	       DBG((CVR_FRQ, MOD_LGC, "APIDrawDataToStillPlane::Correct Data\n"));
		 DisplayJPEG(i_frame,num_bytes);
	    }
#else
	DAVINCI(DecodeIFrame(NULL, x, y, i_frame, num_bytes, INVALID_RESOURCE_ID));
#endif

    DBG((CVR_API, MOD_LGC, "APIDrawDataToStillPlane - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIDrawDataToStillPlaneAndCache(UBYTE *iFrame, ULONG numBytes, USHORT x,
                               USHORT y, UBYTE eventQualifier, ULONG resourceid)
{
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIDrawDataToStillPlaneAndCache"));
#ifdef GRAPHICS_IFRAME_CACHE_USED 
    if (iFrame == NULL || numBytes == 0)
    {
        return ILLEGAL_PARAMETER;
    }
    numBytes |= eventQualifier << 24;

    DAVINCI(DecodeIFrame(NULL, x, y, iFrame, numBytes, resourceid));
#else 
    APIDrawDataToStillPlane(iFrame, numBytes, x, y, eventQualifier);  
#endif
    DBG((CVR_API, MOD_LGC, "APIDrawDataToStillPlaneAndCache - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIEnableStillPlane(BOOLEAN still_plane_enabled)
{
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIEnableStillPlane"));
    if(still_plane_enabled > TRUE)
        return ILLEGAL_PARAMETER;
    DAVINCI(daVinci3_EnableStillPlane(LGClientID, still_plane_enabled));
    DBG((CVR_API, MOD_LGC, "APIEnableStillPlane - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIClearStillPlane(USHORT x, USHORT y, USHORT width, USHORT height,
                          OSDYUVCOLOUR *colour_p)
{
    OSDRGBCOLOUR rgb;
    uint32_t argb;
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIClearStillPlane"));
    if(width ==0 || height == 0 || colour_p == NULL)
        return ILLEGAL_PARAMETER;

#ifndef CDI_IMPLEMENTATION
    if(stillplane == NULL)
    {
        DAVINCI(init_stillplane());
    }
#endif /* !CDI_IMPLEMENTATION */

    APIYuv2Rgb(colour_p, &rgb);
    argb = (colour_p->transp << 24) | (rgb.r << 16) | (rgb.g << 8) | rgb.b;
    
#if defined CDI_IMPLEMENTATION
    DAVINCI(iframesurface_clear(x, y, width, height, argb));
#else
    DAVINCI(daVinci3_SetBrushColorARGB(LGClientID, stillplane, argb));
    DAVINCI(daVinci3_FillRect(LGClientID, stillplane, x, y, width, height));
#endif

    DBG((CVR_API, MOD_LGC, "APIClearStillPlane - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

#if defined CDI_IMPLEMENTATION
/* ******************************************************************************
 * \Function     .      APIDecodeAndBlitIFrameOnSurface
 *
 * \brief        .      This routine allows to display an IFrame at the boot up
 *                      which helps user to know the status of the STB. This API
 *                      is called from the Main function residing in Coremain.c
 *                      after the initialization of Graphics Devices and SHIM
 *                      initialization(initialization of AV devices).
 *                      Also this routine expects the correct population of the
 *                      IFrameData structure which contains sensitive parameters 
 *                      such as pointer to the image data, number of the bytes 
 *                      for the image, width and height of the image. The width 
 *                      and height of the image has to be in accordance with the 
 *                      resolution of the IFrame surface. Example: For SD image, 
 *                      size has to be 720 X 576 and for HD image, image size 
 *                      has to be 1280 X 720 only.
 *                      The image size and parameters other than the mentioned 
 *                      above will give unexpected results.
 *                      
 * \PreRequisite .      Graphics HD/SD surface/viewport and iframe surface and 
 *                      decoder should be up before invoking this API. 
 *
 * \param[in]    .      i_frame           - I Frame Data (data, numBytes, 
 *                                          width and height)
 *
 * \return       .      status
 *                      OK                - success
 *                      ERROR             - failure
 *                      ILLEGAL_FEATURE   - feature not supported
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *
 * \NOTE         .      This feature is not tested with Android Framework.
 *
 ******************************************************************************/
STATUS APIDecodeAndBlitIFrameOnSurface(IFrameData i_frame, uint32_t outputResolution)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    uint16_t temp_screen_width  = 0;
    uint16_t temp_screen_height = 0;
    int32_t dummyWidth = 0;
    int32_t dummyHeight = 0;      

    DBG((CVR_API, MOD_LGC, "APIDecodeAndBlitIFrameOnSurface Enter"));

    if(i_frame.data == NULL ||i_frame.numBytes == 0 || i_frame.width == 0 || 
        i_frame.height == 0)
    {
        DBG((CVR_ERR, MOD_LGC, "ERROR: Input Parameters are not valid"));
        return ILLEGAL_PARAMETER;
    }

    /* Map the outputResolution passed to the Graphics usage */
    switch(outputResolution)
    {
        case DR_720X480I:
        case DR_720X480P:
            outputResolution = GRAPHICS_RESOLUTION_SD_NTSC;
            break;

        case DR_720X576I:
        case DR_720X576P:
            outputResolution = GRAPHICS_RESOLUTION_SD_PAL;
            break;

        case DR_1280X720P:
            outputResolution = GRAPHICS_RESOLUTION_HD_720p;
            break;

        case DR_1920X1080I:
            outputResolution = GRAPHICS_RESOLUTION_HD_1080i;
            break;

        case DR_640X480P:
            DBG((CVR_FRQ, MOD_LGC, "APIDecodeAndBlitIFrameOnSurface: DR_640X480P is not supported by graphics"));
            return FEATURE_NOT_SUPPORTED;

        default:
            DBG((CVR_FRQ, MOD_LGC, "APIDecodeAndBlitIFrameOnSurface: Unknown Output Resolution"));
            return ILLEGAL_PARAMETER;
    }

    

    /* The I Frame Data will be decoded on the I Frame Surface */
    if (cdiblender_isHDBlenderAvailable())
    {
        /* The below call is being made to set the input resolution to 720p which
         * in turn will not change input resoltion when EPG comes up in 720p 
         * resolution. The default resolution at boot up is 576p(SD) which causes
         * change of input resolution when EPG comes upin 720p. This change of 
         * resolution causes display of black screen for 2 sec while displaying 
         * Splash Screen. By calling the below API we avoid the mentioned problem.
         *
         * PreRequisite: EPG is in 720p. If EPG resolution is changed at later
         *               point of time then we need to take care the below API
         *               call.
         *
         * NOTE:         The black screen because of change in input resolution
         *               comes just before OMP screen.
         */
        rc = setInputResolution(GRAPHICS_RESOLUTION_HD_720p);
        if(rc != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_LGC, "ERROR: setInputResolution() Failed, rc = %d", rc));
        }

        /* The respective height and width are calculated for the resolution */
        DAL_GetWidthAndHeightForResolution(GRAPHICS_RESOLUTION_HD_720p,
                                    &temp_screen_width, 
                                    &temp_screen_height);
        
        /* This is being called as we have iframe cache enabled/disabled scenario
        * where iframe resolution is not being changed based on flag in setInputResolution API.
        * Hence this explicit call.
        */
        rc = iframesurface_reconfigure(temp_screen_width, temp_screen_height);
        if(rc != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_LGC, "ERROR: iframesurface_reconfigure() Failed, rc = %d", rc));
        }
    }

    /*
     * The below call is being made to set the output resolution to the resolution
     * provided by the Core component. This call takes care of the scenario where
     * boot-up output resolution is different from the resolution set by the user.
     * If we do not take care of the scenario where boot-up output resolution is
     * different from resolution set by User then we observe black screen for
     * approx 2 sec while displaying Splash Screen.
     * 
     * PreRequisite: The output resolution has to be read by NVRAM by the Core 
     *               component and to be provided to the Graphics component.
     *
     * NOTE:         The black screen because of change in output resolution
     *               comes sometime after the bootup.
     */
    rc = setOutputResolution(outputResolution);
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_LGC, "ERROR: setOutputResolution() Failed, rc = %d", rc));
    }

    rc = stillplane_decodeIFrame(NULL, 0, 0, i_frame.data, i_frame.numBytes);
    if(rc == ERR_DAVINCI_OK)
    {
        /* The IFrame decoded data will be blitted on Primary (HD & SD) Surfaces */
        rc = stillplane_blitIFrameOnPrimarySurface(i_frame.width, i_frame.height);
        if(rc != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_LGC, "ERROR: stillplane_blitIFrameOnPrimarySurface() Failed,rc = %d",rc));
            return rc;
        }
    }
    else
    {
        DBG((CVR_ERR, MOD_LGC, "ERROR: stillplane_decodeIFrame() Failed, rc = %d", rc));
        return rc;
    }

    /* 
     * The below API is being called to attach the HD and SD Viewports to the 
     * Blender list. The call is being explicitly because attaching the Viewport 
     * to Blender takes place when Application boots up.
     */
    rc = cdi_start( &dummyWidth, &dummyHeight, 1);
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_LGC, "ERROR:Viewport attach to Blender Failed, rc = %d", rc));
    }

    surface_EnableStillPlane();

    DBG((CVR_API, MOD_LGC, "APIDecodeAndBlitIFrameOnSurface Exit rc = %d", rc));
    return rc;
}
#endif  //CDI_IMPLEMENTATION

