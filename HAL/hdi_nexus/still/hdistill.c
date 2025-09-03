/***************************************************************************
 *     Copyright (c) 2002-2012, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/11 $
 * $brcm_Date: 3/23/12 10:09p $
 *
 * Module Description: NDS Still Plane Driver Module
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/still/hdistill.c $
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/11   3/23/12 10:09p ksk
 * CSP513984: Still Surface format changed from YCBYCR to AYUV8888.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/10   2/13/12 6:02p ksk
 * CSP499258: BPXL_MAKE_PIXEL(BPXL_eY08_Cb8_Y18_Cr8, Y, Y,Cr, Cb).
 * BPXL_MAKE_PIXEL(BPXL_eY08_Cb8_Y18_Cr8, 0x0, 0x0,0x80, 0x80) for
 * transparent black and BPXL_MAKE_PIXEL(BPXL_eY08_Cb8_Y18_Cr8, colour_p-
 * >y, colour_p->y,colour_p->u, colour_p->v).
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/9   11/10/11 9:41p ksk
 * CSP472105: Adjust back ground color.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/8   10/31/11 3:55p ksk
 * CSP467283: Made playback fifo size bigger than CDB size.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/7   10/26/11 12:50a ksk
 * CSP467283: Optimization of playback fifo size for still
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/6   10/18/11 9:49p ksk
 * CSP463074: BCMSTILL_P_Refresh_Timer_Callback added.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/5   10/18/11 6:07p ksk
 * CSP463074: Still surface's default color is fixed.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/4   10/17/11 5:50p ksk
 * CSP463699: Still heap will be assgined from nexus.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/3   10/15/11 12:07a ksk
 * CSP463699: Move Still Surface Heap from General Heap to Gfx Heap
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/2   10/13/11 3:08p ksk
 * CSP463699: Check Still optional features.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   10/10/11 8:18p ksk
 * CSP462945: Redefined BSPCFG_DecoderConfig
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/cnovak_NDS_HDI4_M3.1/1   6/16/10 10:06a cnovak
 * CSP321407: Add bpxl.h since bvdc.h was removed from bspcfg.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1   5/3/10 9:12p ksk
 * CSP312971: To handle StillDecoder X/Y offset
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/18   6/30/09 10:24a cnovak
 * CSP240064: No that graphics is configured for SameAsSurface, we must
 * convert the fill color into the color format of the surface.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/17   4/29/09 3:57p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/16   3/19/09 6:24p cnovak
 * CSP218306: Fix release build compile warnings.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/1   3/13/09 6:21a ksk
 * CSP217004: To clear stillplane with default color to block garbage
 * picture
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/14   11/14/08 3:51p cnovak
 * CSP179517: Fix parameters for NEXUS_Graphics2D_DestripeToSurface to
 * match latest Nexus.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/13   9/25/08 10:47a cnovak
 * CSP179961: Only need to get the default still settings on init.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/12   9/24/08 4:01p cnovak
 * CSP179517: Still driver should be about done.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/11   9/19/08 1:11p cnovak
 * CSP179517: Development and Debug on-going.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/10   9/11/08 12:21p cnovak
 * CSP179517: Checkpoint.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/9   9/9/08 10:20a cnovak
 * CSP179517: Forgot to add HDISTILL_DisableDecoder.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/8   9/9/08 9:58a cnovak
 * CSP179517: Checkpoint.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/7   9/3/08 1:22p cnovak
 * CSP179517: Checkpoint. Test and debug ongoing.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/6   9/2/08 1:18p cnovak
 * CSP179517: Porting still to Nexus.

 ***************************************************************************/

#include "ucos.h"

/* NDS include files */
#include "hditype.h"
#include "xtvtypes.h"

#include "bstd.h"
#include "type.h"
#include "bkni.h"
#include "bpxl.h"

#include "hdistill.h"
#include "hdievent.h"

#include "nexus_platform.h"
#include "nexus_display.h"
#include "nexus_core_utils.h"
#include "nexus_component_output.h"
#include "nexus_video_decoder.h"
#include "nexus_still_decoder.h"
#include "nexus_surface.h"
#include "nexus_graphics2d.h"
#include "nexus_playpump.h"

#include "hdivideo_impl.h"
#include "hdiosd_impl.h"
#include "bspcfg.h"         /* Platform specific defines */
#include "ntimer.h"


BDBG_MODULE(hdistill);

/****************************************************************************  
****************************************************************************/

/****************************************************************************  
    Defines
****************************************************************************/
#define HDI_MAX_I_FRAME_REQ         8

#define PLAYPUMP_DECODER_ID         1
#define PLAYPUMP_PID                1

#define ZERO_BUFFER_SIZE            256
#define IS_ODD(x)                   ((x) & 0x01)

/****************************************************************************  
    Structures
****************************************************************************/
typedef struct {
    NEXUS_Rect  displaySize;
    uint16_t        decodingXoffset;
    uint16_t        decodingYoffset;
    NEXUS_Rect  viewWindow;
    BOOLEAN     bStillWindowEnabled;
    BOOLEAN     bStillPlaneEnabled;
    UBYTE       alpha;
    unsigned    frameReqCount;

    BOOLEAN     bStillIsDecoding;
    
    XCONNECTION xconn;
    BOOLEAN     bDecoderIsEnabled;
    unsigned    decoder;

    BCMOSD_StillSettings stillSettings;
} BCMSTILL_Context;


/* The StillPlane driver is a singleton. No real reason to put this stuff
   within a context if we don't want to
*/
static NEXUS_Graphics2DHandle   hGfx2d = NULL;
static BKNI_MutexHandle         hStillMutex = NULL;
static NEXUS_StillDecoderHandle hStillDecoder = NULL;
static NEXUS_PlaypumpHandle     hPlaypump = NULL;
static NEXUS_PidChannelHandle   hPlaybackPidChannel = NULL;
static NEXUS_SurfaceHandle      hStillSurface = NULL;

static BCMSTILL_Context gStill;

/****************************************************************************
    Static Functions
****************************************************************************/
static void	BCMSTILL_P_Refresh_Timer_Callback(void *context, int param);
static void BCMSTILL_P_DataReady_Callback(void *context, int param);

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMSTILL_Init(void)
{
    BERR_Code rc;
	NEXUS_PlatformConfiguration platformConfig;
    NEXUS_VideoFormatInfo formatInfo;
    NEXUS_DisplaySettings displaySettings;
	NEXUS_PlaypumpOpenSettings playpumpOpenSettings;
    NEXUS_PlaypumpSettings PlaypumpSettings;
    NEXUS_SurfaceCreateSettings surfaceCreateSettings;

	if((bool)BSPCFG_FEATURE_SUPPORT(StillPlane) == FALSE){
		/*Nothing to do*/
		return OK;
	}

#if 0
    BDBG_SetModuleLevel("hdistill", BDBG_eMsg);
    BDBG_SetModuleLevel("hdivideo", BDBG_eMsg);
#endif    

    /* Initialize our context */
    BKNI_Memset(&gStill, 0x00, sizeof(gStill));

    rc = BKNI_CreateMutex(&hStillMutex);
    if (rc) {
        return BERR_TRACE(rc);
    }

    gStill.alpha = 0xff;
    
    hGfx2d = g_BspCfgHandles.hGfx2d;
    hStillDecoder = g_BspCfgHandles.hStillDecoder;

    /* Get the surface information */
    NEXUS_Display_GetSettings(g_BspCfgHandles.hSdDisplay, &displaySettings);
    NEXUS_VideoFormat_GetInfo(displaySettings.format, &formatInfo);

    /* Setup the max display size */
    gStill.displaySize.x = 0;
    gStill.displaySize.y = 0;
    gStill.displaySize.width = formatInfo.width;
    gStill.displaySize.height = formatInfo.height;
    
    /* Initialize the view window */
    gStill.viewWindow = gStill.displaySize;

    /* Allocate our still surface */
	NEXUS_Platform_GetConfiguration(&platformConfig);
    NEXUS_Surface_GetDefaultCreateSettings(&surfaceCreateSettings);
    surfaceCreateSettings.width = gStill.displaySize.width;
    surfaceCreateSettings.height = gStill.displaySize.height;
    surfaceCreateSettings.pixelFormat = NEXUS_PixelFormat_eA8_Y8_Cb8_Cr8;
    hStillSurface = NEXUS_Surface_Create(&surfaceCreateSettings);
    if (!hStillSurface) {
        rc = BERR_TRACE(NEXUS_OUT_OF_DEVICE_MEMORY);
        return NOT_OK;
    }
	
	BCMOSD_FillRect(hStillSurface, &gStill.displaySize, 0x00008080);


    /* Open the playpump */
	
	NEXUS_Playpump_GetDefaultOpenSettings(&playpumpOpenSettings);
#define PLAYPUMP_STILL_FIFO_SIZE ((188/4)*4096)*3
	playpumpOpenSettings.fifoSize = PLAYPUMP_STILL_FIFO_SIZE;
    hPlaypump = NEXUS_Playpump_Open(PLAYPUMP_DECODER_ID, &playpumpOpenSettings);
    NEXUS_Playpump_GetSettings(hPlaypump, &PlaypumpSettings);
    PlaypumpSettings.transportType = NEXUS_TransportType_eEs;
    NEXUS_Playpump_SetSettings(hPlaypump, &PlaypumpSettings);

    hPlaybackPidChannel = NEXUS_Playpump_OpenPidChannel(hPlaypump, PLAYPUMP_PID, NULL);

    BCMOSD_StillPlane_GetDefaultSettings(&gStill.stillSettings);

    /* Start the playpump. Don't start the StillDecoder until we're asked to
       decode, otherwise we might end up with a decoded picture that we're 
       not ready for.
    */
    NEXUS_Playpump_Start(hPlaypump);


    return OK;
}

/****************************************************************************
    Control whether or not the still plane is visible
****************************************************************************/
HDI_STATUS 
HDIEnableStillPlaneXt(DEVICE_NO decoder, BOOLEAN still_plane_enabled)
{
	BSPCFG_FEATURE_CHECK(StillPlane);
	BSPCFG_FEATURE_CHECK(HDIEnableStillPlaneXt);
	
    BDBG_MSG(("HDIEnableStillPlaneXt[%d]: %d", decoder, still_plane_enabled));

	if (BCMVIDEO_IsValidAVDevice(decoder) !=OK ) {
		return BERR_TRACE(PARAMETER_ERROR);
	}
	
	if ((still_plane_enabled != TRUE) && (still_plane_enabled != FALSE)) {
		return BERR_TRACE(PARAMETER_ERROR);
	}

    BKNI_AcquireMutex(hStillMutex);

    if (gStill.bStillPlaneEnabled == still_plane_enabled) {
        goto noErrComplete;
    }
    
	gStill.bStillPlaneEnabled = still_plane_enabled;
	
	NTIMER_ScheduleTimer(0, BCMSTILL_P_Refresh_Timer_Callback, NULL, 0);


    
noErrComplete:
    BKNI_ReleaseMutex(hStillMutex);
    
    return OK;
}

/****************************************************************************
    Initiate loading of I-Frame data
****************************************************************************/
HDI_STATUS 
HDIResetIFrameLoadXt(DEVICE_NO decoder)
{
    BDBG_MSG(("HDIResetIFrameLoadXt[%d]", decoder));

	BSPCFG_FEATURE_CHECK(StillPlane);
	BSPCFG_FEATURE_CHECK(HDIResetIFrameLoadXt);

    BKNI_AcquireMutex(hStillMutex);

    if (gStill.frameReqCount) {
        /* We've already started filling the playpump. Flush it now */
        NEXUS_Playpump_Flush(hPlaypump);
    }

    /* For some reason, we need to stop/start the playpump, otherwise
       subsequent load requests don't work. Need to discuss this w/ the 
       Nexus team. 
       
       Update: When the Playpump is started, it is started in a "paused" state
       and the StillDecoder un-pauses the playpump when the decode starts. There
       is no current mechanism to re-enable pause state other than to do a 
       stop/start, so it's possible that the data is just being flushed through
       somehow. Will enter a PR to look into this, but it's not a big deal.
    */
    NEXUS_Playpump_Stop(hPlaypump);
    NEXUS_Playpump_Start(hPlaypump);

    gStill.frameReqCount = 0;

    BKNI_ReleaseMutex(hStillMutex);

    return OK;
}

/****************************************************************************
    Transfer I frame data bits from the application to the driver. 
    This should be a non-blocking call.
****************************************************************************/
HDI_STATUS 
HDIRequestIFrameLoadXt(DEVICE_NO decoder, UBYTE  *buffer_p, USHORT num_bytes, 
    TAG request_tag, UBYTE event_qualifier)
{
    void *pBuffer;
    size_t bufferSize;
    NEXUS_Error rc;
    HDI_STATUS hdiStatus = OK;

	BSPCFG_FEATURE_CHECK(StillPlane);
	BSPCFG_FEATURE_CHECK(HDIRequestIFrameLoadXt);

    BDBG_MSG(("HDIRequestIFrameLoadXt[%d]: %d bytes @ %p", decoder, num_bytes, buffer_p));

    if (BCMVIDEO_IsValidAVDevice(decoder) != OK) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    if ((buffer_p == NULL) || (num_bytes == 0)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    BKNI_AcquireMutex(hStillMutex);

    if (gStill.frameReqCount >= HDI_MAX_I_FRAME_REQ) {
        hdiStatus = BERR_TRACE(LOAD_REQUEST_OVERFLOW);
        goto errComplete;
    }

    rc = NEXUS_Playpump_GetBuffer(hPlaypump, &pBuffer, &bufferSize);
    if (rc) {
        /* Failed to get the playpump buffer */
        rc = BERR_TRACE(rc);
        hdiStatus = NOT_OK;
        goto errComplete;
    }

    if (bufferSize < num_bytes) {
        hdiStatus = BERR_TRACE(FRAME_BUFFER_OVERFLOW);
        goto errComplete;
    }

    BKNI_Memcpy(pBuffer, buffer_p, num_bytes);

    gStill.frameReqCount++;

    rc = NEXUS_Playpump_ReadComplete(hPlaypump, 0, num_bytes);
    if (rc) {
        rc = BERR_TRACE(rc);
        hdiStatus = NOT_OK;
        goto errComplete;
    }

    {
        /* Let the core know we've completed this load */
        HDI_PL_FRAME_LOAD_COMPLETE_XT msgFrameLoad;
        msgFrameLoad.xconnection = gStill.xconn;
        msgFrameLoad.request_tag = request_tag;
        msgFrameLoad.event_qualifier = event_qualifier;
        OSQPostToCore(HDI_EV_FRAME_LOAD_COMPLETE_XT, &msgFrameLoad, sizeof(HDI_PL_FRAME_LOAD_COMPLETE_XT));
    }

errComplete:
    BKNI_ReleaseMutex(hStillMutex);

    return hdiStatus;
}

/****************************************************************************
    Decode the I frame to the graphics still plane
****************************************************************************/
HDI_STATUS 
HDIDecodeToStillXt(DEVICE_NO decoder, STILL_PLANE_PAGES page_id, USHORT  x_offset, USHORT  y_offset)
{
    void *pBuffer;
    size_t bufferSize;
    NEXUS_Error rc;
    HDI_STATUS hdiStatus = OK;
    NEXUS_StillDecoderStartSettings startSettings;

	BSPCFG_FEATURE_CHECK(StillPlane);
	BSPCFG_FEATURE_CHECK(HDIDecodeToStillXt);

    BDBG_MSG(("HDIDecodeToStillXt[%d]: p=%d x=%d y=%d", decoder, page_id, x_offset, y_offset));

    if (BCMVIDEO_IsValidAVDevice(decoder) != OK) {
		return BERR_TRACE(PARAMETER_ERROR);
	}

	if (page_id != STILL_PAGE_0) {
		return BERR_TRACE(PARAMETER_ERROR);
	}

    if ((x_offset >= gStill.displaySize.width) ||  IS_ODD(x_offset)) {
		return BERR_TRACE(PARAMETER_ERROR);
    }
    
    if ((y_offset >= gStill.displaySize.height) || IS_ODD(y_offset)) {
		return BERR_TRACE(PARAMETER_ERROR);
    }
    gStill.decodingXoffset = x_offset;
    gStill.decodingYoffset = y_offset;
    BKNI_AcquireMutex(hStillMutex);

    /* Send in the flush bytes and start the decoder */
    rc = NEXUS_Playpump_GetBuffer(hPlaypump, &pBuffer, &bufferSize);
    if (rc) {
        /* Failed to get the playpump buffer */
        rc = BERR_TRACE(rc);
        hdiStatus = NOT_OK;
        goto errComplete;
    }
    if (bufferSize < ZERO_BUFFER_SIZE) {
        hdiStatus = BERR_TRACE(FRAME_BUFFER_OVERFLOW);
        goto errComplete;
    }
    
    BKNI_Memset(pBuffer, 0x00, ZERO_BUFFER_SIZE);
    
    NEXUS_Playpump_ReadComplete(hPlaypump, 0, ZERO_BUFFER_SIZE);
    
    /* Clear out the load requests */
    gStill.frameReqCount = 0;
    
    /* If the StillDecoder is still running, stop it. Indicates that something
       went wrong 
    */
    if (gStill.bStillIsDecoding) {
        NEXUS_StillDecoder_Stop(hStillDecoder);
        gStill.bStillIsDecoding = FALSE;
        rc = BERR_TRACE(NEXUS_UNKNOWN);
    }

    /* We have the complete IFrame. Start the StillDecoder */
    NEXUS_StillDecoder_GetDefaultStartSettings(&startSettings);
    startSettings.codec = NEXUS_VideoCodec_eMpeg2;
    startSettings.pidChannel = hPlaybackPidChannel;
    startSettings.stillPictureReady.callback = BCMSTILL_P_DataReady_Callback;
    startSettings.stillPictureReady.context = &gStill;
    startSettings.stillPictureReady.param = 0;
    rc = NEXUS_StillDecoder_Start(hStillDecoder, &startSettings);
    if (rc != NEXUS_SUCCESS) {
        rc = BERR_TRACE(rc);
        hdiStatus = NOT_OK;
        goto errComplete;
    }
        
    gStill.bStillIsDecoding = TRUE;

errComplete:
    BKNI_ReleaseMutex(hStillMutex);
    
    return hdiStatus;
}

/****************************************************************************
    Decode the I frame to the video plane
****************************************************************************/
HDI_STATUS 
HDIDecodeToVideoXt(DEVICE_NO decoder)
{
	BSPCFG_FEATURE_CHECK(StillPlane);
	BSPCFG_FEATURE_CHECK(HDIDecodeToVideoXt);
    
    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
    Specify the area within the still plane which is to be displayed
****************************************************************************/
HDI_STATUS 
HDISetStillWindowXt(DEVICE_NO decoder, USHORT x_start, USHORT y_start, USHORT width, USHORT height)
{
	BSPCFG_FEATURE_CHECK(StillPlane);
	BSPCFG_FEATURE_CHECK(HDISetStillWindowXt);
	
    BDBG_MSG(("HDISetStillWindowXt[%d] x=%d y=%d w=%d h=%d", decoder, 
              x_start, y_start, width, height));

	if (BCMVIDEO_IsValidAVDevice(decoder) !=OK ) {
        return BERR_TRACE(PARAMETER_ERROR);
	}
	if (IS_ODD(x_start) || IS_ODD(y_start) || IS_ODD(width) || IS_ODD(height)) {
	    return BERR_TRACE(PARAMETER_ERROR);
	} 
	if (((x_start + width) > gStill.displaySize.width) || ((y_start + height) > gStill.displaySize.height)) {
	    return BERR_TRACE(PARAMETER_ERROR);
	}

    BKNI_AcquireMutex(hStillMutex);

    gStill.viewWindow.x = x_start;
    gStill.viewWindow.y = y_start;
    gStill.viewWindow.width  = width;
    gStill.viewWindow.height = height;
    
	NTIMER_ScheduleTimer(0, BCMSTILL_P_Refresh_Timer_Callback, NULL, 0);


    BKNI_ReleaseMutex(hStillMutex);
    
    return OK;
}

/****************************************************************************
    Enable/disable the still plane view window
****************************************************************************/
HDI_STATUS 
HDIEnableStillWindowXt(DEVICE_NO decoder, BOOLEAN still_window_enabled) 
{
	BSPCFG_FEATURE_CHECK(StillPlane);
	BSPCFG_FEATURE_CHECK(HDIEnableStillWindowXt);
	
    BDBG_MSG(("HDIEnableStillWindowXt[%d] %d", decoder, still_window_enabled));

	if (BCMVIDEO_IsValidAVDevice(decoder) !=OK ) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

	if ((still_window_enabled != TRUE) && (still_window_enabled != FALSE)) {
		return BERR_TRACE(PARAMETER_ERROR);
    }

    BKNI_AcquireMutex(hStillMutex);

    if (gStill.bStillWindowEnabled == still_window_enabled) {
        /* Nothing to do */
        goto noErrComplete;
    }
    
    gStill.bStillWindowEnabled = still_window_enabled;

	NTIMER_ScheduleTimer(0, BCMSTILL_P_Refresh_Timer_Callback, NULL, 0);


noErrComplete:
    BKNI_ReleaseMutex(hStillMutex);

    return OK;
}

/****************************************************************************
    Tile a still image over the entire still plane
****************************************************************************/
HDI_STATUS 
HDISetStillPlaneTilingXt(DEVICE_NO decoder, STILL_PLANE_PAGES page_id, USHORT  width, USHORT  height)
{
    NEXUS_Rect srcRect;        
    NEXUS_Rect dstRect;

	BSPCFG_FEATURE_CHECK(StillPlane);
	BSPCFG_FEATURE_CHECK(HDISetStillPlaneTilingXt);
    
    BDBG_MSG(("HDISetStillPlaneTilingXt[%d]: p=%d w=%d h=%d", decoder, page_id, width, height));

	if (BCMVIDEO_IsValidAVDevice(decoder) !=OK ) {
		return BERR_TRACE(PARAMETER_ERROR);
	}
	if ((page_id != STILL_PAGE_0) || IS_ODD(width) || IS_ODD(height)) {
		return BERR_TRACE(PARAMETER_ERROR);
	}
	if ((width > gStill.displaySize.width) || (height > gStill.displaySize.height)) {
		return BERR_TRACE(PARAMETER_ERROR);
	}

    BKNI_AcquireMutex(hStillMutex);

    srcRect.x = dstRect.x = 0;
    srcRect.y = dstRect.y = 0;
    srcRect.width = dstRect.width = width;
    srcRect.height = dstRect.height = height;

    for (dstRect.y = 0; dstRect.y < gStill.displaySize.height; dstRect.y += height) {
        /* If the remaining width and height is less than remaining height
           then clip the height */
        if ((gStill.displaySize.height - dstRect.y) < height) {
            srcRect.height = dstRect.height = gStill.displaySize.height - dstRect.y;
        } else {
            srcRect.height = dstRect.height = height;
        }

        for (dstRect.x = 0; dstRect.x < gStill.displaySize.width; dstRect.x += width) {
            if ((gStill.displaySize.width - dstRect.x) < width) {
                srcRect.width = dstRect.width = gStill.displaySize.width - dstRect.x;
            } else {
                srcRect.width = dstRect.width = width;
            }
            BCMOSD_CopyRect(hStillSurface, &srcRect, hStillSurface, &dstRect);
        }
    }

	NTIMER_ScheduleTimer(0, BCMSTILL_P_Refresh_Timer_Callback, NULL, 0);

    
    BKNI_ReleaseMutex(hStillMutex);
    

    return OK;
}

/****************************************************************************
    Clear an area of the still plane with a specific color
****************************************************************************/
HDI_STATUS 
HDIClearStillPlaneXt(DEVICE_NO decoder, STILL_PLANE_PAGES page_id, USHORT x_start,
        USHORT y_start, USHORT width, USHORT height, YUV_COLOUR *colour_p)
{
    uint32_t color;
    NEXUS_Rect srcRect;

	BSPCFG_FEATURE_CHECK(StillPlane);
	BSPCFG_FEATURE_CHECK(HDIClearStillPlaneXt);

    BDBG_MSG(("HDIClearStillPlaneXt[%d]: p=%d x=%d y=%d w=%d h=%d", decoder, page_id, 
        x_start, y_start, width, height));

	if (BCMVIDEO_IsValidAVDevice(decoder) != OK) {
		return BERR_TRACE(PARAMETER_ERROR);
	}
    if (colour_p == NULL) {
		return BERR_TRACE(PARAMETER_ERROR);
    }
	if ((page_id != STILL_PAGE_0) || IS_ODD(x_start) || IS_ODD(y_start) || IS_ODD(width) || IS_ODD(height)) {
		return BERR_TRACE(PARAMETER_ERROR);
	}
	if (((x_start + width) > gStill.displaySize.width) || ((y_start + height) > gStill.displaySize.height)) {
		return BERR_TRACE(PARAMETER_ERROR);
	}

    BKNI_AcquireMutex(hStillMutex);

    srcRect.x = x_start;
    srcRect.y = y_start;
    srcRect.width = width;
    srcRect.height = height;

    color = (((colour_p->y<<16)&0xFF0000) | ((colour_p->u<<8)&0xFF00) | (colour_p->v&0xFF));

    BCMOSD_FillRect(hStillSurface, &srcRect, color);

	NTIMER_ScheduleTimer(0, BCMSTILL_P_Refresh_Timer_Callback, NULL, 0);


    BKNI_ReleaseMutex(hStillMutex);


    return OK;
}

/****************************************************************************
    Copy a block of still plane data from one area to another
****************************************************************************/
HDI_STATUS 
HDICopyIFrameBlockXt(DEVICE_NO decoder, STILL_PLANE_PAGES src_page_id, 
    STILL_PLANE_PAGES dest_page_id, USHORT src_x, USHORT src_y, USHORT width, USHORT height, USHORT dest_x, USHORT dest_y)
{
    NEXUS_Rect srcRect;        
    NEXUS_Rect dstRect;
    HDI_STATUS hdiStatus;

	BSPCFG_FEATURE_CHECK(StillPlane);
	BSPCFG_FEATURE_CHECK(HDICopyIFrameBlockXt);

    BDBG_MSG(("HDICopyIFrameBlockXt[%d]: s=%d d=%d", decoder, src_page_id, dest_page_id));

	if (BCMVIDEO_IsValidAVDevice(decoder) !=OK) {
		return BERR_TRACE(PARAMETER_ERROR);
	}
	if ((src_page_id != STILL_PAGE_0) || IS_ODD(src_x) || IS_ODD(src_y)) {
		return BERR_TRACE(PARAMETER_ERROR);
	}
    if ((dest_page_id != STILL_PAGE_0) || IS_ODD(dest_x) || IS_ODD(dest_y)) {
		return BERR_TRACE(PARAMETER_ERROR);
    }
    if (IS_ODD(width) || IS_ODD(height)) {
		return BERR_TRACE(PARAMETER_ERROR);
    }
    if (((src_x + width) > gStill.displaySize.width) || ((src_y + height) > gStill.displaySize.height)) {
		return BERR_TRACE(PARAMETER_ERROR);
    }
    if (((dest_x + width) > gStill.displaySize.width) || ((dest_y + height) > gStill.displaySize.height)) {
		return BERR_TRACE(PARAMETER_ERROR);
    }

    BKNI_AcquireMutex(hStillMutex);

    srcRect.x = src_x;
    srcRect.y = src_y;
    srcRect.width = width;
    srcRect.height = height;

    dstRect.x = dest_x;
    dstRect.y = dest_y;
    dstRect.width = width;
    dstRect.height = height;

    hdiStatus = BCMOSD_CopyRect(hStillSurface, &srcRect, hStillSurface, &dstRect);

	NTIMER_ScheduleTimer(0, BCMSTILL_P_Refresh_Timer_Callback, NULL, 0);


    BKNI_ReleaseMutex(hStillMutex);


    return hdiStatus;
}

/****************************************************************************
    Set the transparency level of the still plane
****************************************************************************/
HDI_STATUS 
HDISetStillPlaneFadeXt(DEVICE_NO decoder, UBYTE still_transparency)

{
	BSPCFG_FEATURE_CHECK(StillPlane);
	BSPCFG_FEATURE_CHECK(HDISetStillPlaneFadeXt);
	
    BDBG_MSG(("HDISetStillPlaneFade[%d]: %d", decoder, still_transparency));

    if (BCMVIDEO_IsValidAVDevice(decoder) != OK) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    BKNI_AcquireMutex(hStillMutex);

    if (gStill.alpha == still_transparency) {
        /* Nothing to do */
        goto noErrComplete;
    }

    gStill.alpha = still_transparency;
    
	NTIMER_ScheduleTimer(0, BCMSTILL_P_Refresh_Timer_Callback, NULL, 0);



noErrComplete:
    BKNI_ReleaseMutex(hStillMutex);

    return OK;
}

/****************************************************************************
    Enable the decoder and associate it with an xconnection. The decoder 
    value should already be qualified
****************************************************************************/
HDI_STATUS 
BCMSTILL_EnableDecoder(XCONNECTION xconn, DEVICE_NO decoder)
{
    BKNI_AcquireMutex(hStillMutex);

    gStill.decoder = decoder;
    gStill.xconn = xconn;
    gStill.bDecoderIsEnabled = TRUE;

    BKNI_ReleaseMutex(hStillMutex);
    
    return OK;
}

/****************************************************************************
    Disable the decoder. Decoder number should already be qualified.
****************************************************************************/
HDI_STATUS 
BCMSTILL_DisableDecoder(DEVICE_NO decoder)
{
    BKNI_AcquireMutex(hStillMutex);

    gStill.bDecoderIsEnabled = FALSE;

    BKNI_ReleaseMutex(hStillMutex);
    
    return OK;
}

/****************************************************************************
It has two blit and one fill. Two long time so It moved to timer callback.
****************************************************************************/
static void
BCMSTILL_P_Refresh_Timer_Callback(void *context, int param)
{
    gStill.stillSettings.bIsVisible = gStill.bStillPlaneEnabled;
    gStill.stillSettings.alpha      = gStill.alpha;
    gStill.stillSettings.surface    = hStillSurface;

    if (gStill.bStillWindowEnabled) {
        gStill.stillSettings.rect = gStill.viewWindow;
    } else {
        gStill.stillSettings.rect = gStill.displaySize;
    }

    BCMOSD_StillPlane_SetSettings(&gStill.stillSettings);
}

/****************************************************************************
****************************************************************************/
static void 
BCMSTILL_P_DataReady_Callback(void *context, int param)
{
    NEXUS_Error rc = NEXUS_SUCCESS;
    NEXUS_StripedSurfaceHandle stripedSurface;
    NEXUS_StripedSurfaceStatus stripedSurfaceStatus;
    NEXUS_Rect stripedSurfaceRect;

    //BDBG_ERR(("BCMSTILL_P_DataReady_Callback"));

    BKNI_AcquireMutex(hStillMutex);

    /* Get the striped surface from the decoder and have it destriped */
    rc = NEXUS_StillDecoder_GetStripedSurface(hStillDecoder, &stripedSurface);
    if (rc) {
        rc = BERR_TRACE(rc);
        goto errComplete;
    }
    
    rc = NEXUS_StripedSurface_GetStatus(stripedSurface, &stripedSurfaceStatus);
    if (rc) {
        rc = BERR_TRACE(rc);
        goto errComplete;
    }

    if (gStill.bStillIsDecoding) {
        NEXUS_StillDecoder_Stop(hStillDecoder);
        gStill.bStillIsDecoding = FALSE;
    }
    /*By NDS spec, Target rect is set*/
    stripedSurfaceRect.x = gStill.decodingXoffset;
    stripedSurfaceRect.y = gStill.decodingYoffset;
    stripedSurfaceRect.width = stripedSurfaceStatus.width;
    stripedSurfaceRect.height= stripedSurfaceStatus.height;
    rc = NEXUS_Graphics2D_DestripeToSurface(hGfx2d, stripedSurface, hStillSurface, &stripedSurfaceRect);
    if (rc) {
        rc = BERR_TRACE(rc);
        goto errComplete;
    }


    /* We now have a still plane image */
    if (gStill.bStillPlaneEnabled) {
		NTIMER_ScheduleTimer(0, BCMSTILL_P_Refresh_Timer_Callback, NULL, 0);
    }
    
    OSQPostToCore(HDI_EV_STILL_I_FRAME_DECODED_XT, NULL, 0);
    
errComplete:
    BKNI_ReleaseMutex(hStillMutex);

}

