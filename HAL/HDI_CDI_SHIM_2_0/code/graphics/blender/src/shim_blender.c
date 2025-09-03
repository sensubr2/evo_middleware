/*****************************************************************************
 *  Copyright (c) 2005  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Fusion 1 (F1)
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_blender.c
 *  Author              :
 *  Originated          :  17/08/2005
 *
 *  Description         :  Implementation of blender device component of video output module
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   vinayv  $$Date:   Oct 11 2006 15:21:58  $
 *
 *  26th Jan 06  N. Garbett  No CQ - Modified setupBlenders to terminate loop
 *                           if zlist lop count exceeds number of surfaces.
 *                           Limited the zlistdepth to max number of surfaces
 *                           as this is the size of all arrays.
 *
 *$Revision:   1.3  $$Author:   sitaramm  $$Date:   Nov 17 2008 11:00:00  $
 ******************************************************************************/
/*
CQ=>ULive00668458 - R11 Integration Error: SHIM_BLENDER_Setup () is returning error during HDI_Init(). v1.25
CQ=>ULive00677475 =>Porting SHIM2.0 for Indovision project supporting only SD video no HD.
CQ=>ULive00796811 -Unable to get the SD and HD resolution because of big endian compatibility issue v1.71
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00872470-CLONE of 865544: constraining video output on analog ports whenever CIT bit is enabled for an AV service -v1.98
CQ=>ULive00965710 - hdcp video seen on NON-HDCP COMPLIANT TV - v2.00
CQ=>ULive01127736-provide closed caption data to CORE and insert the CC data on VBI v2.50
CQ=>ULive01148252 - SHIM2.0 changes to support boxes with only HD ports and NO analog ports - v2.53
CQ=> ULive01269175 - Unable to see output on CVBS & flicker during channel change due to change of viewport configuration in Issue 18 drivers v2.86
CQ=>ULive01291349 - [Telmex] No OSDs on Component/Composite Port - vCI_228
CQ=>ULive01302334 - SHIM2.0 changes to support BLENDER_WAIT_FOR_VSYNC ioctl - vCI_247
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive01471055 - HDMI start fails after soft reboot CI_303
Hack for Android profile in setBlenderZLists() - CQ used is ULive01499298 - CI_311
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive01753563 - Compilation error in shim when D2D logging feature is enabled - CI_390
CQ=>ULive01755435 - CDI Issue 20 changes to support blender capability versions. CI_393
CQ=>ULive01506568 - Transcoding support in SHIM CI_397
CQ=>ULive01923314=>CLONE of 1719758: [CompQC][DVRLite] - A/V is not coming out after changing the resolution from 720p to 1080i CI_419
Warning Removal - CI_420
CQ=>ULive01932505 - Changes required to call PrepareItem with License Identifier for Smooth Streaming case - CI_425
CQ=>ULive01924342 Video expands and same video is displayed in all 4 quad windows in Actve Cooking interactve application after streaming. CI_429
CQ=> ULive01948364 - Removing the viewport disabling at stop video for transcoding scenario CI_447
CQ=>ULive01949258 - Avoid setBlenderZLists for SD blender when transcoding starts CI_448
CQ=>ULive02073252 - Allow Setposition call even if MS Item is not prepared for transcoding. CI_459
CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_507
CQ=>ULive02380547 - CLONE of 1747241: [SHIM]Power management Passive standby suspend support
CQ=>ULive02387056 - [Bharti 418] BLENDER_SET_BACKGROUND_COLOUR ioctl is failing during boot-up
CQ=>                          - segregate MRDVR recording and MGW code-SHIM
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <fcntl.h>
#include <stropts.h>
#include <string.h>
#include <errno.h>
#include <sys/mman.h>
#include <poll.h>
#include <signal.h>
#include <common.h>
#include <blender.h>
#include <viewport.h>
#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdicore.h"
#include "hdievent.h"
#include "swconfig.h"
#include "drvinit.h"
#include "drvvideoout.h"
#include "shim_proc_hndlr.h"
#include "shim_debug.h"
#include "shim_surface.h"
#include "shim_viewport.h"
#include "shim_blender.h"
#include "shim_decoder.h"
#include "hdishim_transcoder.h"
#include "swconfig.h"
#include "shim_videodecoder.h"
#include "hx_vcr.h"
#include "shim_ip.h"


HDI_STATUS SHIM_BLENDER_RearrangeBlenders(void );
int  SHIM_AttachBlenderPathToSurface( int decoder,int blender);
HDI_STATUS SHIM_RemoveViewportsFromBlender(int blender,int surfaceid);
extern HDI_STATUS VoDeattachViewportToSurface( int Surfaceid, int viewportid);
extern HDI_STATUS SHIM_enableBlenderZlist(int blender, bool enable);
extern HDI_STATUS SHIM_VIEWPORT_Device_Close(int viewport_no);
extern HDI_STATUS SHIM_VIEWPORT_Device_Open( int viewport,char *path);
HDI_STATUS SHIM_SD_BLENDER_Reopen(void);
extern SHIM_VIEWPORT_t g_SHIM_viewports[];
extern SHIM_VIDEO_DECODER   gVideoDecoder[];
SHIM_GRAPHICS_VIEWPORT  gSHIM_GraphicsViewport[MAX_NUM_BLENDERS];


static uint8_t SHIM_FindLeastSetBitPosition(uint8_t _X_);

#ifdef SHIM_TRANSCODING_FEATURE
extern SHIM_TRANSCODER_INFO   gTransCodeInfo[];
#endif
static uint8_t SHIM_FindLeastSetBitPosition(uint8_t _X_)
{
    uint8_t tmpBitPosition = 0;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"value(before)[%d] ",_X_);

/*  Suitable for more than 4 bits
    if (!((_X_) & 0xff))
    {
        tmpBitPosition += 8;
        (_X_) >>= 8;
    }
*/
    if (!((_X_)& 0x0f))
    {
        tmpBitPosition += 4;
        (_X_) >>= 4;
    }
    if (!((_X_) & 0x03))
    {
        tmpBitPosition += 2;
        (_X_)>>= 2;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"value(after)[%d] ",((_X_)) ? (tmpBitPosition + (((_X_)+1) & 0x01)) : 0);

    return ((_X_)) ? (tmpBitPosition + (((_X_)+1) & 0x01)) : 0;
}

static uint32_t SHIM_FindMostSetBitPosition(uint32_t _X_)
{
    static const uint32_t bval[16] = {0,1,2,2,3,3,3,3,4,4,4,4,4,4,4,4};
    uint32_t tmpBitPosition = 0;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"value(before)[%d] ",_X_);
    if ((_X_) == 0)
    {
        return 0;
    }

    if ((_X_) & 0xFFFF0000) { tmpBitPosition += 16/1; (_X_) >>= 16/1; }
    if ((_X_) & 0x0000FF00) { tmpBitPosition += 16/2; (_X_) >>= 16/2; }
    if ((_X_) & 0x000000F0) { tmpBitPosition += 16/4; (_X_) >>= 16/4; }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"value(after)[%d] ",(tmpBitPosition + bval[_X_]) - 1);
    return (tmpBitPosition + bval[_X_]) - 1;
}


extern SHIM_SURFACE_t g_SHIM_surfaces[MAX_NUM_SURFACES];
extern BOOLEAN IsBoxWakupFromPstandbySuspend;
extern BOOLEAN gIsDeviceShared;

SHIM_BLENDER_t g_SHIM_blenders[MAX_NUM_BLENDERS];



extern SHIM_VIEWPORT_t g_SHIM_viewports[MAX_NUM_VIEWPORT];
extern HD_RESOLUTION g_constrainResolution[MAX_NUM_BLENDERS];/*structure to hold the horizontal and vertical pixel value to apply constrain on a particular blender*/

/* Blender Private Function prototypes */

static HDI_STATUS SHIM_BLENDER_Device_Open( int blender_no,char *path);

static HDI_STATUS SHIM_BLENDER_GetCapablity(uint8_t blender_no);

static HDI_STATUS SHIM_BLENDER_GetViewPortZlistPostion(uint8_t blender_no);

static HDI_STATUS SHIM_BLENDER_Device_Init(uint8_t blender);
static void SHIM_GetBlenderViewportConnections (void);

/* Proc Interface  Registered Handler */
void SHIM_BLENDER_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist);

int HDI2CDIBlenderWaitForHDBlenderVSync(int vSyncCount);


HDI_STATUS SHIM_RemoveGraphicsViewports(int blender);
HDI_STATUS SHIM_RestoreGraphicsViewports(int blender);


#ifdef SHIM_BLENDER_SUPPORT
/******************************************************************************
 * Function    :  SHIM_BLENDER_Device_Open
 * Description :  This routine will open the Blender device and Caller has to ensure that Blender device is supported
 * Inputs      :  blender_no   ->  Blender Device number to be opened
 *                path         ->  Blender Device name to be opened
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_BLENDER_Device_Open( int blender_no,char *path)
{
    HDI_STATUS HdiStatus=OK;
    int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"For blender_no=%d and path=%s",blender_no,path);

    if(g_SHIM_blenders[blender_no].blender_state>=BLENDER_OPENED)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"*** Blender Device is already opened***");
        HdiStatus=NOT_OK;
    }
    else
    {
        if((g_SHIM_blenders[blender_no].fd = VIDEOOUT_BLENDER_OPEN(path, flags)) == -1)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"***Can't open %s Device,  :Error message :%s (error no = %d)", path,strerror(errno),errno);
            HdiStatus=NOT_OK;
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Opened Blender %d successfully",blender_no);
            g_SHIM_blenders[blender_no].blender_state=BLENDER_OPENED;
        }
   }

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT,"HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_BLENDER_GetCapablity
 * Description :  This routine will open the surface device and Caller has to ensure that surface device is supported
 * Inputs      :  blender_no   -> device number for which capabilities have to be retreived
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_BLENDER_GetCapablity(uint8_t blender_no)
{
    HDI_STATUS HdiStatus=OK;
    uint32_t version;
    Dimension   canvasDimensionsMax;
    uint8_t      zListDepth;
    uint8_t      backgroundColour;
    uint32_t    backgroundColourPixelFormats;
    uint8_t     numViewports;
    BlenderCapsV1 *blender_caps;
#ifdef BLENDER_CAP_V2
    BlenderCapsV2 *blender_capsV2;
#endif /*BLENDER_CAP_V2*/

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"For blender %d",blender_no);

    do
    {
        if(g_SHIM_blenders[blender_no].blender_state!=BLENDER_OPENED)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"***BlenderDevice is not in opened state current state= %d ***",g_SHIM_blenders[blender_no].blender_state);
            HdiStatus=NOT_OK;
            break;
        }

        if(VIDEOOUT_BLENDER_IOCTL(g_SHIM_blenders[blender_no].fd,BLENDER_GET_CAPS_EX_VERSIONS,&version)==-1)
        {

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"BLENDER_GET_CAPS_EX_VERSIONS failed for blender_no %d",blender_no);
            HdiStatus=NOT_OK;
            break;
        }
        if(version==BLENDER_CAP_V1)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH," Blender_No %d supports capablity version=%d",blender_no,version);
            g_SHIM_blenders[blender_no].caps.version=BLENDER_CAP_V1;
            g_SHIM_blenders[blender_no].caps.capabilitySize=sizeof(BlenderCapsV1);
            g_SHIM_blenders[blender_no].caps.capability=malloc(sizeof(BlenderCapsV1));
            if(!g_SHIM_blenders[blender_no].caps.capability)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"***Failed to allocate memory to extract blender %d capabilities",blender_no);
                HdiStatus=NOT_OK;
                break;
            }
            if(VIDEOOUT_BLENDER_IOCTL(g_SHIM_blenders[blender_no].fd,BLENDER_GET_CAPS_EX,&g_SHIM_blenders[blender_no].caps)==-1)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"***BLENDER_GET_CAPS_EX failed for blender_no %d",blender_no);
                HdiStatus=NOT_OK;
                break;
            }
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Blender Device %d capablity ",blender_no);

            blender_caps=(BlenderCapsV1 *)g_SHIM_blenders[blender_no].caps.capability;
            canvasDimensionsMax.height=blender_caps->canvasDimensionsMax.height;
            canvasDimensionsMax.width=blender_caps->canvasDimensionsMax.width;
            zListDepth=blender_caps->zListDepth;
            backgroundColour=blender_caps->backgroundColour;
            backgroundColourPixelFormats=blender_caps->backgroundColourPixelFormats;
            numViewports=blender_caps->numViewports;

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"numViewports=%x",numViewports);
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,
        "Diamension Height= %d,  Diamension width=%d, zListDepth=%d, backgroundColourPixelFormats =%x, backgroundColour=%d",
        canvasDimensionsMax.height,canvasDimensionsMax.width,zListDepth,backgroundColourPixelFormats,backgroundColour);

/* Blender Video standard type extracted from the blender canvas maximum dimensions capabilities  */
/* blender canvas maximum dimensions are driver specific.
  *  please make sure the limits are defined according to the driver specifications.
  */
     if((canvasDimensionsMax.width == MAX_SD_RESOLUTION_WIDTH)
          && (canvasDimensionsMax.height <= MAX_PAL_RESOLUTION_HEIGHT))
            {
                g_SHIM_blenders[blender_no].VideoStandardType =SD_BLENDER;

            }
            else
            {
                g_SHIM_blenders[blender_no].VideoStandardType =HD_BLENDER;

            }

        }
#ifdef BLENDER_CAP_V2
    else if(version==BLENDER_CAP_V2)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH," Blender_No %d supports capablity version=%d",blender_no,version);
        g_SHIM_blenders[blender_no].caps.version        = BLENDER_CAP_V2;
        g_SHIM_blenders[blender_no].caps.capabilitySize = sizeof(BlenderCapsV2);
        g_SHIM_blenders[blender_no].caps.capability     = malloc(sizeof(BlenderCapsV2));

        if(!g_SHIM_blenders[blender_no].caps.capability)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"***Failed to allocate memory to extract blender %d capabilities",blender_no);
            HdiStatus=NOT_OK;
            break;
        }
        if(VIDEOOUT_BLENDER_IOCTL(g_SHIM_blenders[blender_no].fd,BLENDER_GET_CAPS_EX,&g_SHIM_blenders[blender_no].caps)==-1)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"***BLENDER_GET_CAPS_EX failed for blender_no %d",blender_no);
            HdiStatus=NOT_OK;
            break;
        }
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Blender Device %d capablity ",blender_no);

        blender_capsV2                    = (BlenderCapsV2 *)g_SHIM_blenders[blender_no].caps.capability;
        canvasDimensionsMax.height      = blender_capsV2->canvasDimensionsMax.height;
        canvasDimensionsMax.width       = blender_capsV2->canvasDimensionsMax.width;
        zListDepth                        = blender_capsV2->zListDepth;
        backgroundColour                = blender_capsV2->backgroundColour;
        backgroundColourPixelFormats    = blender_capsV2->backgroundColourPixelFormats;
        numViewports                    = blender_capsV2->numViewports;


        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"numViewports=%x",numViewports);
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,
        "Features=%d, Diamension Height= %d,  Diamension width=%d, zListDepth=%d, backgroundColourPixelFormats =%x, backgroundColour=%d",  blender_capsV2->features,canvasDimensionsMax.height,canvasDimensionsMax.width,zListDepth,backgroundColourPixelFormats,backgroundColour);

        /* Blender Video standard type extracted from the blender canvas maximum dimensions capabilities  */
        /* blender canvas maximum dimensions are driver specific.
        *  please make sure the limits are defined according to the driver specifications.
        */
        if((canvasDimensionsMax.width == MAX_SD_RESOLUTION_WIDTH)
        && (canvasDimensionsMax.height <= MAX_PAL_RESOLUTION_HEIGHT))
        {
            g_SHIM_blenders[blender_no].VideoStandardType =SD_BLENDER;

        }
        else
        {
            g_SHIM_blenders[blender_no].VideoStandardType =HD_BLENDER;

        }

    }
#endif /*BLENDER_CAP_V2*/
        else if(version==BLENDER_CAP_V0)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"***Capablity version is old and not supported for blender =%d ",blender_no );
            HdiStatus=NOT_OK;
            break;
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"***Illegal  Blender capablity version for surface no=%d ",blender_no );
            HdiStatus=NOT_OK;
            break;
        }
        g_SHIM_blenders[blender_no].pzlist = malloc(zListDepth * sizeof(uint8_t));
        if(!g_SHIM_blenders[blender_no].pzlist)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"***Failed to allocate memory for blender %d Zlist",blender_no);
            HdiStatus=NOT_OK;
            break;
        }
        memset(g_SHIM_blenders[blender_no].pzlist, BLENDER_ZLIST_ENTRY_NULL, zListDepth  *  sizeof(uint8_t));

        g_SHIM_blenders[blender_no].pcur_zlist = malloc(zListDepth * sizeof(uint8_t));
        if(!g_SHIM_blenders[blender_no].pcur_zlist)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"***Failed to allocate memory for blender %d pcur_zlist",blender_no);
            HdiStatus=NOT_OK;
            break;
        }
        memset(g_SHIM_blenders[blender_no].pcur_zlist, BLENDER_ZLIST_ENTRY_NULL, zListDepth  *  sizeof(uint8_t));

		g_SHIM_blenders[blender_no].pbackup_zlist = malloc(zListDepth * sizeof(uint8_t));
			   if(!g_SHIM_blenders[blender_no].pbackup_zlist)
			   {
				   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"***Failed to allocate memory for blender %d Zlist",blender_no);
				   HdiStatus=NOT_OK;
				   break;
			   }
			   memset(g_SHIM_blenders[blender_no].pbackup_zlist, BLENDER_ZLIST_ENTRY_NULL, zListDepth	*  sizeof(uint8_t));


        g_SHIM_blenders[blender_no].pzlistPos = malloc(numViewports * sizeof(BlenderViewportZlistPositions));
        if(!g_SHIM_blenders[blender_no].pzlistPos)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"***Failed to allocate memory for blender %d Zlist Positions",blender_no);
            HdiStatus=NOT_OK;
            break;
        }

    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}


/******************************************************************************
 * Function    :  SHIM_BLENDER_RearrangeBlenders
 * Description :  This routine will rearrange the blenders based on the capabilities
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 * Note: Below is the preference
 * 1. The loop will Look for HD-SD combination and fill first MAX_NUM_BLENDERS
 * 2. If SD is not present remaing MAX_NUM_BLENDERS will be filled with HD and vice versa
 * 3. After filling the  MAX_NUM_BLENDERS remaining blenders will be arranged next to it.
 *
 ******************************************************************************/
HDI_STATUS SHIM_BLENDER_RearrangeBlenders(void )
{
   int count,reqblender = HD_BLENDER,blenderarray[SHIM_VIDEO_BLENDER_MAX] = { 0 },arrcount,count1;
   UBYTE bExit = FALSE;
   SHIM_BLENDER_t  *pSHIM_blender = NULL;

   arrcount = 0;
   pSHIM_blender = malloc(sizeof(SHIM_BLENDER_t) * (MAX_NUM_BLENDERS));

   if ( NULL == pSHIM_blender)
   {
      VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Malloc failed for number of blenders");
      return NOT_OK;
   }

   do
   {
      for (count=0;count<MAX_NUM_BLENDERS;++count)
      {
        if ( (FALSE == g_SHIM_blenders[count].VideoBlender)
              && ( reqblender == HD_BLENDER )
              && (HD_BLENDER == g_SHIM_blenders[count].VideoStandardType) )
         {
            blenderarray[arrcount] = count;
            g_SHIM_blenders[count].VideoBlender = TRUE;
            reqblender = SD_BLENDER;
            ++arrcount;
            break;
         }

        if ( (FALSE == g_SHIM_blenders[count].VideoBlender)
              && ( reqblender == SD_BLENDER )
              && (SD_BLENDER == g_SHIM_blenders[count].VideoStandardType))
         {
            blenderarray[arrcount] = count;
            g_SHIM_blenders[count].VideoBlender = TRUE;
            reqblender = HD_BLENDER;
            ++arrcount;
            break;
         }
       }

       /*If the Required blender is not present switch and look for the alternative blender,
          if we switch and did not get than it is capability error from drivers either HD/SD should be present*/
       if ( count >= (MAX_NUM_BLENDERS) )
       {
            if (FALSE  == bExit )
            {
               reqblender = (reqblender == HD_BLENDER)?SD_BLENDER:HD_BLENDER;
               bExit = TRUE;
            }
       }
   }while((arrcount < SHIM_VIDEO_BLENDER_MAX) && (FALSE == bExit) );

   /*Create the new list of blenders*/
   for (count = 0;count < SHIM_VIDEO_BLENDER_MAX ; ++count )
   {
         memcpy(&pSHIM_blender[count],&g_SHIM_blenders[blenderarray[arrcount]],sizeof(SHIM_BLENDER_t));
   }

   /*Fill remaining blenders in new structure*/
   arrcount = SHIM_VIDEO_BLENDER_MAX;
   count1 = 0;
   do
      {
         for (count = 0;count < SHIM_VIDEO_BLENDER_MAX; ++count)
         {
            if ( count1 == blenderarray[count]  )
            {
               break;
            }
         }

         if (count >= SHIM_VIDEO_BLENDER_MAX)
         {
            memcpy(&pSHIM_blender[arrcount],&g_SHIM_blenders[count1],sizeof(SHIM_BLENDER_t));
            ++arrcount;
         }

         ++count1;
      }while (count1 < MAX_NUM_BLENDERS);

   /*Copy to original structure*/
   memcpy(&g_SHIM_blenders[0],pSHIM_blender,sizeof(SHIM_BLENDER_t) * MAX_NUM_BLENDERS);

   free(pSHIM_blender);
   pSHIM_blender = NULL;

   return OK;
}

/******************************************************************************
 * Function    :  SHIM_BLENDER_GetViewPortZlistPostion
 * Description :  This routine will get the Zlist Positions for the specified blender
 * Inputs      :  blender_no   -> blender device number for which  Zlist positions have to be retrieved
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 * NOTE:
 *        This API needs to be called only during the box booting, since here the zlist position contains
 * bitmask value from driver which should not be directly used for zlist order.
 ******************************************************************************/

static HDI_STATUS SHIM_BLENDER_GetViewPortZlistPostion(uint8_t blender_no)
{
   HDI_STATUS HdiStatus=OK;
   int blender_index,viewport_index,  viewportID;
   uint8_t     numViewports=-1;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"For blender %d",blender_no);

   do
   {
        if(g_SHIM_blenders[blender_no].blender_state == BLENDER_CLOSED)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,
                "***BlenderDevice is in closed state= %d and It should be either in opened or configutred state",g_SHIM_blenders[blender_no].blender_state);
            HdiStatus=NOT_OK;
            break;
        }

    if(g_SHIM_blenders[blender_no].caps.version == BLENDER_CAP_V1)
    {
            numViewports=((BlenderCapsV1*)(g_SHIM_blenders[blender_no].caps.capability))->numViewports;
    }
#ifdef BLENDER_CAP_V2
    else if(g_SHIM_blenders[blender_no].caps.version == BLENDER_CAP_V2)
    {
         numViewports=((BlenderCapsV2*)(g_SHIM_blenders[blender_no].caps.capability))->numViewports;
    }
#endif /*BLENDER_CAP_V2*/

        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"numViewports[%d] in blenderId[%d]",numViewports, blender_no);

    if(numViewports > MAX_NUM_VIEWPORT)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,
            "***numViewports[%d] is greater than MAX_NUM_VIEWPORT[%d]",numViewports, MAX_NUM_VIEWPORT);
         HdiStatus=NOT_OK;
         break;
      }

       if(HdiStatus==NOT_OK)
     {
        break;
     }

        if(VIDEOOUT_BLENDER_IOCTL(g_SHIM_blenders[blender_no].fd,
                 BLENDER_GET_VIEWPORT_ZLIST_POSITIONS,g_SHIM_blenders[blender_no].pzlistPos)==-1)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"***BLENDER_GET_VIEWPORT_ZLIST_POSITIONS failed for blender_no %d",blender_no);
            HdiStatus=NOT_OK;
            break;
        }

        for (viewport_index = 0; viewport_index <numViewports; viewport_index++)
        {
            viewportID= g_SHIM_blenders[blender_no].pzlistPos[viewport_index].viewportId;

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,
                 "viewport  id %d: zlist position bitfield = 0x%x",viewportID, g_SHIM_blenders[blender_no].pzlistPos[viewport_index].zlistPositions);

            if(viewportID >= MAX_NUM_VIEWPORT)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,
                "***viewportID[%d] is greater than MAX_NUM_VIEWPORT[%d]",viewportID, MAX_NUM_VIEWPORT);
                //HdiStatus=NOT_OK;
                continue;
            }

            if (g_SHIM_blenders[blender_no].pzlistPos[viewport_index].zlistPositions == 0)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR, "***zlistPositions is 0!! for the viewportID[%d]",viewportID);
                //HdiStatus=NOT_OK;
                continue;
            }

            /*There may be more viwports that profile doesnot require*/
            if(g_SHIM_viewports[viewportID].viewport_state !=VIEWPORT_CLOSED)
            {
                blender_index=g_SHIM_viewports[viewportID].num_blender;
                g_SHIM_viewports[viewportID].blender[blender_index]=blender_no;
                g_SHIM_viewports[viewportID].num_blender++;
                /* here the zlist_position contains bitmask value from driver which will be properly assigned from SHIM_GetBlenderViewportConnections() */
                g_SHIM_viewports[viewportID].zlist_position = g_SHIM_blenders[blender_no].pzlistPos[viewport_index].zlistPositions;

                if((g_SHIM_viewports[viewportID].type==VO_VIEWPORT_VIDEO) && (g_SHIM_blenders[blender_no].VideoStandardType ==HD_BLENDER))
                {
                   g_SHIM_viewports[viewportID].VideoStandardType = HD_VIDEO_VIEWPORT;
                   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH," Viewport no  ::%d and blender ID :%d ",viewportID,blender_no);
                }
                else if((g_SHIM_viewports[viewportID].type==VO_VIEWPORT_VIDEO) && (g_SHIM_blenders[blender_no].VideoStandardType ==SD_BLENDER))
                {
                   g_SHIM_viewports[viewportID].VideoStandardType = SD_VIDEO_VIEWPORT;
                   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"  Viewport no  ::%d and blender ID :%d ",viewportID,blender_no);
                }
            }

         g_SHIM_blenders[blender_no].pzlist[viewport_index]=BLENDER_ZLIST_ENTRY_NULL;
        }
      /*Set here the default zlist position after viewport implimentation*/
    }while(FALSE);

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/* {{{ SHIM_CONFIG_PIP_FEATURE */


/*
*
* Assumptions:
*
* Main Video viewport shall have the capability to be at the deepest level in z-list.
* Auxilary video viewport shall have the capability to be at a zlist depth deeper than the graphics viewport
* Currently only one Graphics Viewport is allocated for each blender.
*
* Since SHIM is not reading the graphics viewport capabilities, zlist position is always zero for graphics
* therefore most bit position of zlist assigned for graphics is by (zlistdepth -1)
*
* The order of Video Viewport preference is as follows:
* 1. A non degraded viewport which can connect to only one blender is preferred as Main viewport
* 2. A non degraded viewport which is shared with other blender is the next preferred
* 3. A degraded viewport which can connect to only one blender is the next preferred
* 4. A degraded viewport which is shared with other blender is the next preferred
*
*
*/
static void SHIM_GetBlenderViewportConnections (void)
{
    uint32_t surf_idx = 0;
    uint32_t blender_idx = 0;
    uint32_t viewport_idx = 0;
    uint8_t   numViewports =0,zListDepth = 0 ;
    int32_t viewportID = -1;
    int32_t preferred_viewport = SHIM_VIEWPORT_LEVEL_INVALID;
    uint8_t preferred_level = SHIM_VIEWPORT_LEVEL_INVALID;
    bool primary_viewport = TRUE;
    uint8_t mostBitPosForVideoViewport = 0;

    SHIM_VIEWPORT_t *viewport;

    for (surf_idx=0;surf_idx<SHIM_MAX_NUM_OF_SURFACE;surf_idx++)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"surf_idx [%d] ",surf_idx);

        for (blender_idx=0;blender_idx<SHIM_VIDEO_BLENDER_MAX;blender_idx++)
        {
            if(g_SHIM_blenders[blender_idx].caps.version == BLENDER_CAP_V1)
            {
                numViewports = ((BlenderCapsV1*)(g_SHIM_blenders[blender_idx].caps.capability))->numViewports;
                zListDepth = ((BlenderCapsV1*)(g_SHIM_blenders[blender_idx].caps.capability))->zListDepth;
            }
#ifdef BLENDER_CAP_V2
            else if(g_SHIM_blenders[blender_idx].caps.version == BLENDER_CAP_V2)
            {
                 numViewports = ((BlenderCapsV2*)(g_SHIM_blenders[blender_idx].caps.capability))->numViewports;
                 zListDepth      = ((BlenderCapsV2*)(g_SHIM_blenders[blender_idx].caps.capability))->zListDepth;
            }
#endif /*BLENDER_CAP_V2*/
            preferred_viewport = SHIM_VIEWPORT_LEVEL_INVALID;
            preferred_level = SHIM_VIEWPORT_LEVEL_INVALID;

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"surf_idx [%d] blender_idx [%d] zListDepth[%d]",
                                    surf_idx, blender_idx, zListDepth);

            for (viewport_idx=0;viewport_idx <numViewports;viewport_idx++)
            {
                viewportID= g_SHIM_blenders[blender_idx].pzlistPos[viewport_idx].viewportId;
                viewport = &g_SHIM_viewports[viewportID];

                VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"surf_idx [%d] blender_idx [%d]  viewport_idx[%d] viewportID[%d] is_used[%d]",
                        surf_idx, blender_idx, viewport_idx, viewportID,viewport->is_used);

                if ((viewport->is_used == TRUE)
                    && (viewport->type == VO_VIEWPORT_VIDEO))
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Video Viewport ID[%d] blender ID :%d num_blender[%d] is_degraded[%d] zlist_position(before allocation)[%#x]",
                        viewportID,blender_idx, viewport->num_blender, viewport->is_degraded,viewport->zlist_position);

                    if ((primary_viewport == TRUE) && ((viewport->zlist_position & 0x1) !=0x1)) /* LSB bit for Primary video viewport */
                    {
                            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_WARNING,"Unable to use viewport %d for primary",viewport_idx);
                    }

                    if ((viewport->num_blender == 1)  /* Viewport is not shared with other blenders */
                        && (viewport->is_degraded == FALSE)) /* Not degraded */
                    {
                        preferred_viewport = viewportID;
                        preferred_level = SHIM_VIEWPORT_LEVEL_NON_DGRADED;

                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Video Viewport non degraded ID[%d] blender ID :%d isPrimary[%d]",
                            viewportID,blender_idx, primary_viewport);
                        break; /* no more search needed */
                    }
                    else if ((viewport->num_blender> 1)  /* Shared with other blenders */
                        && (viewport->is_degraded == FALSE))  /* Not Degraded */
                    {
                        preferred_viewport = viewportID;
                        preferred_level = SHIM_VIEWPORT_LEVEL_NON_DGRADED_SHARED;
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Video Viewport non degraded-SHARED ID[%d] blender ID :%d isPrimary[%d]",
                            viewportID,blender_idx, primary_viewport);
                    }
                    else if ((viewport->num_blender == 1)  /* Not shared with other blenders */
                        && (viewport->is_degraded == TRUE)  /* Degraded viewport */
                        && preferred_level > SHIM_VIEWPORT_LEVEL_DEGRADED)
                    {
                        preferred_viewport = viewportID;
                        preferred_level = SHIM_VIEWPORT_LEVEL_DEGRADED;
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Video Viewport degraded ID[%d] blender ID :%d isPrimary[%d]",
                            viewportID,blender_idx, primary_viewport);
                    }
                    else if ((viewport->num_blender > 1)  /* Shared with other blenders */
                        && (viewport->is_degraded == TRUE)  /* degraded  viewport */
                        && preferred_level > SHIM_VIEWPORT_LEVEL_DEGRADED_SHARED)
                    {
                        preferred_viewport = viewportID;
                        preferred_level = SHIM_VIEWPORT_LEVEL_DEGRADED_SHARED;
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Video Viewport degraded-SHARED ID[%d] blender ID :%d isPrimary[%d]",
                            viewportID,blender_idx, primary_viewport);
                    }
                }
            }

            if (preferred_level != SHIM_VIEWPORT_LEVEL_INVALID)
            {
                if ((primary_viewport == TRUE) && (preferred_level > SHIM_VIEWPORT_LEVEL_NON_DGRADED_SHARED))
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Unable to get a fully capable viewport for MAIN, blender : %d, selected viewport : %d",
                                       blender_idx,primary_viewport );
                }

                viewport = &g_SHIM_viewports[preferred_viewport];

                VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"allocated zlistPosition(before)[%d] video ViewportId[%d]",
                             g_SHIM_blenders[blender_idx].allocatedZlistPosition, preferred_viewport);

                viewport->zlist_position &= ~(g_SHIM_blenders[blender_idx].allocatedZlistPosition);
                if(viewport->zlist_position==0)
                {
                   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_FATAL,"cannot use the viewport %d",preferred_viewport);
                }

                VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"available zlist_position[%d] allocated zlistPosition(before)[%d]",
                             viewport->zlist_position, g_SHIM_blenders[blender_idx].allocatedZlistPosition);

                viewport->zlist_position = SHIM_FindLeastSetBitPosition(viewport->zlist_position);
                g_SHIM_blenders[blender_idx].allocatedZlistPosition |= (1 << viewport->zlist_position);

                VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"zlist_position[%d] allocated zlistPosition(after)[%d]",
                             viewport->zlist_position, g_SHIM_blenders[blender_idx].allocatedZlistPosition);

                if ((1 << viewport->zlist_position) < g_SHIM_blenders[blender_idx].allocatedZlistPosition)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Secondary viewport is behind Primary!!blender_idx[%d] zlist_position[%d] allocatedZlistPosition[%d]",
                            blender_idx, viewport->zlist_position,g_SHIM_blenders[blender_idx].allocatedZlistPosition);
                }

                viewport->is_used = FALSE;
                viewport->blender[0] = blender_idx;
                viewport->num_blender = 1;
                viewport->is_primary = primary_viewport;

                VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Video Viewport ID[%d] is_used[%d] is_primary[%d] blender_idx[%d] [%d]",
                    preferred_viewport,viewport->is_used, viewport->is_primary, viewport->blender[0],blender_idx);

                if(g_SHIM_blenders[blender_idx].VideoStandardType ==HD_BLENDER)
                {
                    viewport->VideoStandardType = HD_VIDEO_VIEWPORT;
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Video Viewport ID[%d] blender ID :%d (HD)",viewportID,blender_idx);
                }
                else if(g_SHIM_blenders[blender_idx].VideoStandardType ==SD_BLENDER)
                {
                    viewport->VideoStandardType = SD_VIDEO_VIEWPORT;
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Video Viewport ID[%d] blender ID :%d (SD)",viewportID,blender_idx);
                }
            }
            else
            {
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"can't find a free viewport for surface : %d blender : %d",surf_idx,blender_idx);
            }
        }

        primary_viewport = FALSE;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_LOW,"Finding Viewport position for Graphics ..");
    /* to find zlist position for Graphics viewports */
    for (surf_idx=0;surf_idx<SHIM_MAX_NUM_OF_SURFACE;surf_idx++)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"surf_idx [%d] ",surf_idx);

        for (blender_idx=0;blender_idx<SHIM_VIDEO_BLENDER_MAX;blender_idx++)
        {
            if(g_SHIM_blenders[blender_idx].caps.version == BLENDER_CAP_V1)
            {
                numViewports = ((BlenderCapsV1*)(g_SHIM_blenders[blender_idx].caps.capability))->numViewports;
                zListDepth = ((BlenderCapsV1*)(g_SHIM_blenders[blender_idx].caps.capability))->zListDepth;
            }
#ifdef BLENDER_CAP_V2
            else if(g_SHIM_blenders[blender_idx].caps.version == BLENDER_CAP_V2)
            {
                 numViewports = ((BlenderCapsV2*)(g_SHIM_blenders[blender_idx].caps.capability))->numViewports;
                 zListDepth      = ((BlenderCapsV2*)(g_SHIM_blenders[blender_idx].caps.capability))->zListDepth;
            }
#endif /*BLENDER_CAP_V2*/


            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"surf_idx [%d] blender_idx [%d] zListDepth[%d]",
                                    surf_idx, blender_idx, zListDepth);

            mostBitPosForVideoViewport = SHIM_FindMostSetBitPosition(g_SHIM_blenders[blender_idx].allocatedZlistPosition);
            mostBitPosForVideoViewport = ~(( 1<< (mostBitPosForVideoViewport+1)) -1);

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"mostBitPosForVideoViewport [%x]",mostBitPosForVideoViewport);

            for (viewport_idx=0;viewport_idx <numViewports;viewport_idx++)
            {
                viewportID= g_SHIM_blenders[blender_idx].pzlistPos[viewport_idx].viewportId;
                viewport = &g_SHIM_viewports[viewportID];

                if (viewport->type == VO_VIEWPORT_OSD) /* Currently more than one graphics viewport is not considered!! */
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_LOW,"Graphics viewport zlist_position(before allocation)[%d] ViewportId[%d] allocated ZlistPosition(before)[%d]",
                                viewport->zlist_position, viewportID,g_SHIM_blenders[blender_idx].allocatedZlistPosition);

                    viewport->zlist_position = (zListDepth -1); /* MSB bit for Graphics viewport */
                             g_SHIM_blenders[blender_idx].allocatedZlistPosition |= (1 << viewport->zlist_position);

/* Ideally the below code shall be used for finding zlist position for graphics viewport
 * Since SHIM is not reading the graphics viewports capabilities, zlist position is always zero
 * therefore most bit position of zlist is assigned for graphics by (zlistdepth -1)*/
#ifdef NO_CODE
                     {
                        viewport->zlist_position = SHIM_FindLeastSetBitPosition(viewport->zlist_position & mostBitPosForVideoViewport); /* MSB bit for Graphics viewport */
                                 g_SHIM_blenders[blender_idx].allocatedZlistPosition |= (1 << viewport->zlist_position);
                     }
#endif
                    viewport->is_used = 0xFF;
                    viewport->blender[0] = blender_idx;
                    viewport->num_blender = 1;
                    viewport->is_primary = 0xFF; /* invalid for graphics */

                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Graphics viewport zlist_position(after allocation)[%d] ViewportId[%d] allocated ZlistPosition(after)[%d]",
                                viewport->zlist_position, viewportID,g_SHIM_blenders[blender_idx].allocatedZlistPosition);
                    break;
                }
            }
        }
    }

 /*Fixing the Blender and viewport for Transcoding connections*/
#ifdef SHIM_TRANSCODING_FEATURE
    if( NUM_OF_TRANSCODING_BLENDERS > 0 )
    {
        for (blender_idx=SHIM_VIDEO_BLENDER_MAX; blender_idx < MAX_NUM_BLENDERS;++blender_idx)
        {
            if(g_SHIM_blenders[blender_idx].caps.version == BLENDER_CAP_V1)
            {
                numViewports = ((BlenderCapsV1*)(g_SHIM_blenders[blender_idx].caps.capability))->numViewports;
                zListDepth = ((BlenderCapsV1*)(g_SHIM_blenders[blender_idx].caps.capability))->zListDepth;
            }
#ifdef BLENDER_CAP_V2
            else if(g_SHIM_blenders[blender_idx].caps.version == BLENDER_CAP_V2)
            {
                numViewports = ((BlenderCapsV2*)(g_SHIM_blenders[blender_idx].caps.capability))->numViewports;
                zListDepth       = ((BlenderCapsV2*)(g_SHIM_blenders[blender_idx].caps.capability))->zListDepth;
            }
#endif /*BLENDER_CAP_V2*/

            preferred_viewport = SHIM_VIEWPORT_LEVEL_INVALID;
            preferred_level = SHIM_VIEWPORT_LEVEL_INVALID;

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"blender_idx [%d] zListDepth[%d]",
                                  blender_idx, zListDepth);

            for (viewport_idx=0;viewport_idx<numViewports;++viewport_idx)
            {
               viewportID = g_SHIM_blenders[blender_idx].pzlistPos[viewport_idx].viewportId;
               viewport = &g_SHIM_viewports[viewportID];

               VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"viewportID [%d] is_used:%d blender_idx:%d", viewportID,viewport ->is_used,blender_idx);

                 VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"allocated zlistPosition(before)[%d] video ViewportId[%d]",
                              g_SHIM_blenders[blender_idx].allocatedZlistPosition, viewportID);

                 viewport->zlist_position &= ~(g_SHIM_blenders[blender_idx].allocatedZlistPosition);
                 if(viewport->zlist_position==0)
                 {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_FATAL,"cannot use the viewport %d",viewportID);
                 }

                 VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"available zlist_position[%d] allocated zlistPosition(before)[%d]",
                              viewport->zlist_position, g_SHIM_blenders[blender_idx].allocatedZlistPosition);

                 viewport->zlist_position = SHIM_FindLeastSetBitPosition(viewport->zlist_position);
                 g_SHIM_blenders[blender_idx].allocatedZlistPosition |= (1 << viewport->zlist_position);

                 VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"zlist_position[%d] allocated zlistPosition(after)[%d]",
                              viewport->zlist_position, g_SHIM_blenders[blender_idx].allocatedZlistPosition);

               if (viewport ->is_used == TRUE)
                {
                    viewport ->blender[0] = blender_idx;
                    viewport ->is_used = FALSE;
                    viewport->num_blender = 1;
                    viewport->is_primary = TRUE;
                    if (HD_BLENDER == g_SHIM_blenders[blender_idx].VideoStandardType)
                    {
                        viewport->VideoStandardType = HD_VIDEO_VIEWPORT;
                    }
                    else if (SD_BLENDER == g_SHIM_blenders[blender_idx].VideoStandardType)
                    {
                        viewport->VideoStandardType = SD_VIDEO_VIEWPORT;
                    }
                    else
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Invalid Blender video Standard:%d blender_idx:%d",g_SHIM_blenders[blender_idx].VideoStandardType,blender_idx);
                    }
                    break;
                }
            }
        }
    }
#endif/*SHIM_TRANSCODING_FEATURE*/

}
/* }}} SHIM_CONFIG_PIP_FEATURE */



/******************************************************************************
 * Function    :  SHIM_BLENDER_Device_Init
 * Description :  This routine will initialize the specified blender device data structure instance
 * Inputs      :  blender   -> Blender device Identifier
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_BLENDER_Device_Init(uint8_t blender)
{
   HDI_STATUS HdiStatus=OK;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"For blender=%d",blender);

   do
   {
        g_SHIM_blenders[blender].blender_sem=OSSemCreate(1);
        if(g_SHIM_surfaces[blender].surface_sem==NULL)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"***Failed to create semaphore for BlenderDevice %d***",blender);
            HdiStatus=NOT_OK;
            break;
        }
        g_SHIM_blenders[blender].fd=-1;
        g_SHIM_blenders[blender].blender_state=BLENDER_CLOSED;
        g_SHIM_blenders[blender].caps.capability=NULL;
        g_SHIM_blenders[blender].caps.capabilitySize=0;
        g_SHIM_blenders[blender].pzlist=NULL;
        g_SHIM_blenders[blender].pcur_zlist = NULL;
        g_SHIM_blenders[blender].allocatedZlistPosition = 0;
        g_SHIM_blenders[blender].pzlistPos=NULL;
        g_SHIM_blenders[blender].VideoStandardType = BLENDER_VIDEO_STANDARD_NONE;
        g_SHIM_blenders[blender].VideoBlender   = FALSE;
        g_SHIM_blenders[blender].IsLiveBlender = TRUE;

   }while(FALSE);

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_BLENDER_Init
 * Description :  This routine intialize all the available Blender device instances
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_BLENDER_Init(void)
{
   HDI_STATUS HdiStatus =OK;
   uint8_t ucDevCnt;
   PROC_REGISTRY p = {"Blender", SHIM_BLENDER_proc_read_handler,DEFAULT_PROC_BUFFER};
   int iRetVal;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"");

   /* Register with the proc interface an handler to the Blender device */
   iRetVal = proc_register_hndlr(&p);
   if(iRetVal !=0)
   {
       VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to Register Blender device Proc Handler ");
   }

   for (ucDevCnt = 0; ucDevCnt < MAX_NUM_BLENDERS; ucDevCnt++)
    {
      HdiStatus = SHIM_BLENDER_Device_Init(ucDevCnt);

        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to Initialize Blender Device :%u",ucDevCnt);
            break;
        }
        gSHIM_GraphicsViewport[ucDevCnt].viewportid = -1;
    }

   if(HdiStatus == OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Initialized Blender Device successfully");
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

HDI_STATUS  VoEnableBlenderConnections(uint8_t blender, BOOLEAN enable)
{
   HDI_STATUS HdiStatus = OK;
   uint8_t *pzlist = NULL;
   UBYTE err = OS_NO_ERR;
   int zListDepth = -1;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"For blender %d",blender);

   OSSemPend(g_SHIM_blenders[blender].blender_sem,OS_NO_TIMEOUT,&err);
    if(err!=OS_NO_ERR)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to acquire semaphore for blender %d",blender);
        HdiStatus=NOT_OK;
    }
    else
    {
#ifdef BLENDER_CAP_V2
            if (g_SHIM_blenders[blender].caps.version == BLENDER_CAP_V2)
            {
                zListDepth=((BlenderCapsV2*)(g_SHIM_blenders[blender].caps.capability))->zListDepth;
            }
            else
#endif
            {
                zListDepth=((BlenderCapsV1*)(g_SHIM_blenders[blender].caps.capability))->zListDepth;
            }
        if (enable == FALSE)
        {

            memcpy(g_SHIM_blenders[blender].pbackup_zlist,g_SHIM_blenders[blender].pzlist,zListDepth);
            pzlist = malloc(zListDepth * sizeof(uint8_t));
            memset( pzlist, BLENDER_ZLIST_ENTRY_NULL, zListDepth  *  sizeof(uint8_t));
            HdiStatus=setBlenderZLists(blender,pzlist);
			memcpy(g_SHIM_blenders[blender].pzlist,pzlist,zListDepth);

            free(pzlist);
        }
        else
        {
			memcpy(g_SHIM_blenders[blender].pzlist,g_SHIM_blenders[blender].pbackup_zlist,zListDepth);
            HdiStatus=setBlenderZLists(blender,g_SHIM_blenders[blender].pzlist);
        }

        OSSemPost(g_SHIM_blenders[blender].blender_sem);
    }
    return HdiStatus;
}


/******************************************************************************
 * Function    :  SHIM_BLENDER_Setup
 * Description :  This routine will setup all the blenderdevices (i.e open the device and retrieve respective capabilities and Zlist Positions)
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_BLENDER_Setup(void)
{
   HDI_STATUS HdiStatus = OK;
   uint8_t  BlenderId=0xFF;
   YUV_COLOUR hdi_colour;
   int ucDevCnt;
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
   int iRetVal;
   UBYTE err;
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"");

   for (ucDevCnt = 0; ucDevCnt < MAX_NUM_BLENDERS; ucDevCnt++)
   {
      sprintf(g_SHIM_blenders[ucDevCnt].name, "%s%d", BLENDER_DEVICE_X, ucDevCnt);
      HdiStatus = SHIM_BLENDER_Device_Open(ucDevCnt,g_SHIM_blenders[ucDevCnt].name);

      if(HdiStatus != OK)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to open Blender device %u",ucDevCnt);
         HdiStatus = NOT_OK;
         break;
      }

#if defined (SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) || defined (SHIM_OTT_APPS_DEVICE_SHARING_ENABLED)
      if ( NULL == g_SHIM_blenders[ucDevCnt].caps.capability )
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
      {
         HdiStatus = SHIM_BLENDER_GetCapablity(ucDevCnt);
         if(HdiStatus != OK)
         {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to get Blender capabilities %u",HdiStatus);
            HdiStatus = NOT_OK;
            break;
         }
      }

      HdiStatus = SHIM_BLENDER_GetViewPortZlistPostion(ucDevCnt);
      if(HdiStatus != OK)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to get Blender Viewport Zlist positions %u",HdiStatus);
         HdiStatus =NOT_OK;
         break;
      }
   }

   if(!IsBoxWakupFromPstandbySuspend )
   {
      SHIM_GetBlenderViewportConnections();
   }

   do
   {
   /* Set SD Blender default Canvas dimensions and background colour */
#ifdef SHIM_CONFIG_DENC_CONFIG_MODE
      HdiStatus = SHIM_BLENDER_GetSDBlenderID(&BlenderId);
      if(HdiStatus != OK)
      {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to get SD Blender Id  and status %u***", HdiStatus);
            break;
      }

      VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"SD BlenderID:%u",BlenderId);

      if((!IsBoxWakupFromPstandbySuspend ) && (!(gIsDeviceShared == TRUE)))
      {
         SHIM_DENC_GetSDResolution(&g_SHIM_blenders[BlenderId].dimension.height, &g_SHIM_blenders[BlenderId].dimension.width,
            &g_SHIM_blenders[BlenderId].scan_param.scan_rate,&g_SHIM_blenders[BlenderId].scan_param.scan_mode);
      }

      HdiStatus = VoBlenderSetCanvasDimensions(BlenderId,&g_SHIM_blenders[BlenderId].dimension,
                                                  &g_SHIM_blenders[BlenderId].scan_param);
      if(HdiStatus != OK)
      {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to set Canvas dimensions for SD Blender and status %u***", HdiStatus);
            break;
      }

      if((!IsBoxWakupFromPstandbySuspend ) && (!(gIsDeviceShared == TRUE)))
      {
            g_constrainResolution[BlenderId].vertical=g_SHIM_blenders[BlenderId].dimension.height;
            g_constrainResolution[BlenderId].horizontal=g_SHIM_blenders[BlenderId].dimension.width;

            /* Setting the Back ground clolour for blender */
            hdi_colour.y = 0;
            hdi_colour.u = 0x80;
            hdi_colour.v = 0x80;
            HdiStatus = SHIM_BLENDER_SetBackground(BlenderId,hdi_colour);
            if(HdiStatus != OK)
            {
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to set Back ground colour for SD Blender and status %u***", HdiStatus);
               break;
            }
      }
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
      else
      {
         OSSemPend(g_SHIM_blenders[BlenderId].blender_sem,OS_NO_TIMEOUT,&err);
         if(err!=OS_NO_ERR)
         {
             VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to acquire semaphore for blender %u",BlenderId);
             HdiStatus=NOT_OK;
             break;
         }

         iRetVal =VIDEOOUT_BLENDER_IOCTL (g_SHIM_blenders[BlenderId].fd, BLENDER_SET_BACKGROUND_COLOUR, &g_SHIM_blenders[BlenderId].bgColour);
         if(iRetVal < 0)
         {
             VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to set Blender Background Colour, blender = %d Error message :%s (error no = %d)",BlenderId,strerror(errno),errno);
             HdiStatus = NOT_OK;
         }
         else
         {
             VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Background colour set successfully");
         }
         OSSemPost(g_SHIM_blenders[BlenderId].blender_sem);
      }
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
#endif /* SHIM_CONFIG_DENC_CONFIG_MODE  */
#ifndef SHIM_HD_VIDEO_NOT_SUPPORTED
   /* Set HD Blender default Canvas dimensions and background colour */
      HdiStatus = SHIM_BLENDER_GetHDBlenderID(&BlenderId);
      if(HdiStatus != OK)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to get HD Blender Id  and status %u***", HdiStatus);
         break;
      }

      VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"HD BlenderID:%u",BlenderId);

      if((!IsBoxWakupFromPstandbySuspend ) && (!(gIsDeviceShared == TRUE)))
      {
#ifdef SHIM_CONFIG_DENC_CONFIG_MODE
         SHIM_DENC_GetHDResolution(&g_SHIM_blenders[BlenderId].dimension.height, &g_SHIM_blenders[BlenderId].dimension.width,
                     &g_SHIM_blenders[BlenderId].scan_param.scan_rate,&g_SHIM_blenders[BlenderId].scan_param.scan_mode);
#else
#if defined(SHIM_CONFIG_DEFAULT_HD_RESOLUTION_HEIGHT) && defined (SHIM_CONFIG_DEFAULT_HD_RESOLUTION_WIDTH)
         g_SHIM_blenders[BlenderId].dimension.height = SHIM_CONFIG_DEFAULT_HD_RESOLUTION_HEIGHT;
         g_SHIM_blenders[BlenderId].dimension.width = SHIM_CONFIG_DEFAULT_HD_RESOLUTION_WIDTH;
#else
         g_SHIM_blenders[BlenderId].dimension.height=DENC_RESOLUTION_HEIGHT;
         g_SHIM_blenders[BlenderId].dimension.width=DENC_RESOLUTION_WIDTH;
#endif /* SHIM_CONFIG_DEFAULT_HD_RESOLUTION_HEIGHT SHIM_CONFIG_DEFAULT_HD_RESOLUTION_WIDTH */
         g_SHIM_blenders[BlenderId].scan_param.scan_rate = DENC_RESOLUTION_SCAN_RATE;  /* needs to be defined in swconfig.cfg */
         g_SHIM_blenders[BlenderId].scan_param.scan_mode = DENC_RESOLUTION_SCAN_MODE; /* needs to be defined in swconfig.cfg */
#endif /* SHIM_CONFIG_DENC_CONFIG_MODE */
      }

      HdiStatus = VoBlenderSetCanvasDimensions(BlenderId,&g_SHIM_blenders[BlenderId].dimension,
                                 &g_SHIM_blenders[BlenderId].scan_param);
      if(HdiStatus != OK)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to set Canvas dimensions for SD Blender and status %u***", HdiStatus);
         break;
      }

      if((!IsBoxWakupFromPstandbySuspend ) && (!(gIsDeviceShared == TRUE)))
      {
         /* We are setting it to zero so that video is blanked by default and gets updated when HDISetHDConstrainedImageSize is called */
         g_constrainResolution[BlenderId].vertical=0;
         g_constrainResolution[BlenderId].horizontal=0;

         /* Setting the Back ground clolour for blender */
         hdi_colour.y = 0;
         hdi_colour.u = 0x80;
         hdi_colour.v = 0x80;
         HdiStatus = SHIM_BLENDER_SetBackground(BlenderId,hdi_colour);
         if(HdiStatus != OK)
         {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to set Back ground colour for SD Blender and status %u***", HdiStatus);
            break;
         }
      }
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
      else
      {
         OSSemPend(g_SHIM_blenders[BlenderId].blender_sem,OS_NO_TIMEOUT,&err);
         if(err!=OS_NO_ERR)
         {
             VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to acquire semaphore for blender %u",BlenderId);
             HdiStatus=NOT_OK;
             break;
         }
         iRetVal =VIDEOOUT_BLENDER_IOCTL (g_SHIM_blenders[BlenderId].fd, BLENDER_SET_BACKGROUND_COLOUR, &g_SHIM_blenders[BlenderId].bgColour);
         if(iRetVal < 0)
         {
             VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to set Blender Background Colour, blender = %d Error message :%s (error no = %d)",BlenderId,strerror(errno),errno);
             HdiStatus = NOT_OK;
         }
         else
         {
             VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Background colour set successfully");
         }
         OSSemPost(g_SHIM_blenders[BlenderId].blender_sem);
      }
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
#endif /* !SHIM_HD_VIDEO_NOT_SUPPORTED */

#if defined(SHIM_TRANSCODING_FEATURE) || defined(SHIM_PVR_WITH_DRM)
      {
         BlenderCapsV1 *blendcaps;
#ifdef BLENDER_CAP_V2
         BlenderCapsV2 *blendcapsV2;
#endif /*BLENDER_CAP_V2*/

         for(ucDevCnt=0;ucDevCnt<MAX_NUM_BLENDERS;++ucDevCnt)
         {
            BlenderId=0xFF;
#ifdef SHIM_CONFIG_DENC_CONFIG_MODE
            HdiStatus = SHIM_BLENDER_GetSDBlenderID(&BlenderId);
            if(HdiStatus != OK)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to get SD Blender Id  and status %u***", HdiStatus);
                break;
            }

            if(BlenderId==ucDevCnt)
            {
               continue;
            }
#endif

#ifndef SHIM_HD_VIDEO_NOT_SUPPORTED
            HdiStatus = SHIM_BLENDER_GetHDBlenderID(&BlenderId);
            if(HdiStatus != OK)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to get SD Blender Id  and status %u***", HdiStatus);
                break;
            }

            if(BlenderId == ucDevCnt)
            {
               continue;
            }
#endif


            if ( g_SHIM_blenders[ucDevCnt].caps.version == BLENDER_CAP_V1 )
            {
               blendcaps = g_SHIM_blenders[ucDevCnt].caps.capability;
               g_SHIM_blenders[ucDevCnt].dimension.height = blendcaps->canvasDimensionsMax.height;
               g_SHIM_blenders[ucDevCnt].dimension.width = blendcaps->canvasDimensionsMax.width;
            }
#ifdef BLENDER_CAP_V2
            if ( g_SHIM_blenders[ucDevCnt].caps.version == BLENDER_CAP_V2 )
            {
               blendcapsV2 = g_SHIM_blenders[ucDevCnt].caps.capability;
               g_SHIM_blenders[ucDevCnt].dimension.height = blendcapsV2->canvasDimensionsMax.height;
               g_SHIM_blenders[ucDevCnt].dimension.width = blendcapsV2->canvasDimensionsMax.width;
            }
#endif /*BLENDER_CAP_V2*/
            else
            {
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Invalid blender version:%d",g_SHIM_blenders[ucDevCnt].caps.version);
               break;
            }
#ifndef SHIM_CONFIG_DENC_CONFIG_MODE
            g_SHIM_blenders[ucDevCnt].scan_param.scan_rate = DENC_RESOLUTION_SCAN_RATE;  /* needs to be defined in swconfig.cfg */
            g_SHIM_blenders[ucDevCnt].scan_param.scan_mode = DENC_RESOLUTION_SCAN_MODE; /* needs to be defined in swconfig.cfg */
#endif
            HdiStatus = VoBlenderSetCanvasDimensions(ucDevCnt,&g_SHIM_blenders[ucDevCnt].dimension,
                                       &g_SHIM_blenders[ucDevCnt].scan_param);
            if(HdiStatus != OK)
            {
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to set Canvas dimensions for Blender:%d and status %u***",ucDevCnt, HdiStatus);
               break;
            }
            /* Setting the Back ground clolour for blender */
            hdi_colour.y = 0;
            hdi_colour.u = 0x80;
            hdi_colour.v = 0x80;
            HdiStatus = SHIM_BLENDER_SetBackground(ucDevCnt,hdi_colour);
            if(HdiStatus != OK)
            {
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to set Back ground colour for SD Blender and status %u***",ucDevCnt,HdiStatus);
               break;
            }
         }
      }
#endif /* SHIM_TRANSCODING_FEATURE */
   }while(0);

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

HDI_STATUS SHIM_SD_BLENDER_Reopen(void)
{
   HDI_STATUS HdiStatus = OK;
   uint8_t  BlenderId=0xFF;
   YUV_COLOUR hdi_colour;
   int ucDevCnt = 1;


   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"");

    sprintf(g_SHIM_blenders[ucDevCnt].name, "%s%d", BLENDER_DEVICE_X, ucDevCnt);
    HdiStatus = SHIM_BLENDER_Device_Open(ucDevCnt,g_SHIM_blenders[ucDevCnt].name);
    if(HdiStatus !=OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to open Blender device %u",ucDevCnt);
        HdiStatus = NOT_OK;

    }


       do{
     /* Set SD Blender default Canvas dimensions and background colour */
#ifdef SHIM_CONFIG_DENC_CONFIG_MODE
      HdiStatus = SHIM_BLENDER_GetSDBlenderID(&BlenderId);
        if(HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to get SD Blender Id  and status %u***", HdiStatus);
            break;
        }

        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"SD BlenderID:%u",BlenderId);

        SHIM_DENC_GetSDResolution(&g_SHIM_blenders[BlenderId].dimension.height, &g_SHIM_blenders[BlenderId].dimension.width,
            &g_SHIM_blenders[BlenderId].scan_param.scan_rate,&g_SHIM_blenders[BlenderId].scan_param.scan_mode);

        HdiStatus = VoBlenderSetCanvasDimensions(BlenderId,&g_SHIM_blenders[BlenderId].dimension,
                                                        &g_SHIM_blenders[BlenderId].scan_param);
        if(HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to set Canvas dimensions for SD Blender and status %u***", HdiStatus);
            break;
        }

        g_constrainResolution[BlenderId].vertical=g_SHIM_blenders[BlenderId].dimension.height;
        g_constrainResolution[BlenderId].horizontal=g_SHIM_blenders[BlenderId].dimension.width;

      /* Setting the Back ground clolour for blender */
        hdi_colour.y = 0;
        hdi_colour.u = 0x80;
        hdi_colour.v = 0x80;
        HdiStatus = SHIM_BLENDER_SetBackground(BlenderId,hdi_colour);
        if(HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to set Back ground colour for SD Blender and status %u***", HdiStatus);
            break;
        }
#endif /* SHIM_CONFIG_DENC_CONFIG_MODE  */

 }while(0);

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_BLENDER_Deinit
 * Description :  This routine release all the resources of the Blender device instances
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_BLENDER_Deinit(void)
{
    HDI_STATUS HdiStatus =OK;
    uint8_t ucDevCnt;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"");

   for (ucDevCnt = 0; ucDevCnt < MAX_NUM_BLENDERS; ucDevCnt++)
    {
        VIDEOOUT_BLENDER_CLOSE(g_SHIM_blenders[ucDevCnt].fd);
        g_SHIM_blenders[ucDevCnt].fd=-1;
        g_SHIM_blenders[ucDevCnt].blender_state=BLENDER_CLOSED;
        g_SHIM_blenders[ucDevCnt].allocatedZlistPosition = 0;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  HDI2CDIEnableOSD
 * Description :  This routine will set the blender zlist, which is capable of enable the specified OSD viewport
 *       Here caller has to ensure that view port device is in  the proper state
 * Inputs      :  decoder   -> Decoder identifier
 *                viewport  -> viewport identifier
 *                enable    -> Flag to set zlist with viewport ot NULL entry
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDI2CDIEnableOSD( int decoder,
      int viewport,
      BOOLEAN enable
      )
{
   HDI_STATUS HdiStatus=NOT_OK;
   int i,j;
   uint8_t zListDepth=-1;
   int blender=-1;
   UBYTE err;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY," decoder[%d] viewport[%u] enable[%u]", decoder, viewport, enable);

   /*Get the blender ID for this viewport*/
   /* Here we might face problem if all blender is capable of enabling this viewport*/

   /* REVISIT - why shouldn't we get blender id from viewport data structure */
   for(i=0;i<MAX_NUM_BLENDERS;++i)
   {
        if(g_SHIM_blenders[i].fd == -1)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"invalid fd: blender index %d", i);
            return NOT_OK;
        }

        if (g_SHIM_blenders[i].caps.capability)
        {

        if(g_SHIM_blenders[i].caps.version == BLENDER_CAP_V1)
        {
            zListDepth = ((BlenderCapsV1*)(g_SHIM_blenders[i].caps.capability))->zListDepth;
        }
#ifdef BLENDER_CAP_V2
    else if(g_SHIM_blenders[i].caps.version == BLENDER_CAP_V2)
    {
         zListDepth      = ((BlenderCapsV2*)(g_SHIM_blenders[i].caps.capability))->zListDepth;
    }
#endif /*BLENDER_CAP_V2*/

            for (j = 0; j <zListDepth; j++)
            {
                if( g_SHIM_blenders[i].pzlistPos[j].viewportId==viewport)
                {
                    blender=  i;
                    HdiStatus=OK;
                   break;
                }
            }
        }
        else
        {
            HdiStatus=NOT_OK;
        }
    }

   if(HdiStatus==OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH ,"Blender Id[%d] Graphics viewportId[%d] zlistPos[%d]" ,
                          blender, viewport, g_SHIM_viewports[viewport].zlist_position);

         OSSemPend(g_SHIM_blenders[blender].blender_sem,OS_NO_TIMEOUT,&err);
        if(enable)
        {
           g_SHIM_blenders[blender].pzlist[g_SHIM_viewports[viewport].zlist_position]=viewport;
#ifdef SHIM_TRANSCODING_FEATURE
            gSHIM_GraphicsViewport[blender].viewportid = viewport;
#endif /* SHIM_TRANSCODING_FEATURE */
        }
        else
        {
           g_SHIM_blenders[blender].pzlist[g_SHIM_viewports[viewport].zlist_position]=BLENDER_ZLIST_ENTRY_NULL;
#ifdef SHIM_TRANSCODING_FEATURE
            gSHIM_GraphicsViewport[blender].viewportid = -1;
#endif /* SHIM_TRANSCODING_FEATURE */
        }

#ifdef SHIM_TRANSCODING_FEATURE
        if ( (gTransCodeInfo[0].xconnection  ==XCONNECTION_INVALID)
            ||  HD_BLENDER == g_SHIM_blenders[blender].VideoStandardType )
#endif
            {
        HdiStatus=setBlenderZLists(blender,g_SHIM_blenders[blender].pzlist);
            }

        OSSemPost(g_SHIM_blenders[blender].blender_sem);
    }
    else
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"No Blender is capable of enabling this viewport :%d",viewport);
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

void SHIM_GetBlenderDimension(uint8_t blender, Dimension *pDimension,
      SHIM_SCAN_PARAM *scan_param)
{
    *scan_param = g_SHIM_blenders[blender].scan_param;
    *pDimension = g_SHIM_blenders[blender].dimension;
}

/******************************************************************************
 * Function    :  VoBlenderSetCanvasDimensions
 * Description :  This routine set the specified blender Canvas Dimensions
 * Inputs      :  blender      -> blender identifier
 *                pDimension   -> pointer to the structure, which contains canvas dimesions to be set
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS VoBlenderSetCanvasDimensions( uint8_t blender,
      Dimension *pDimension,
      SHIM_SCAN_PARAM *scan_param
      )
{
   HDI_STATUS HdiStatus = OK;
   int rv = -1;
   uint8_t *pzlist = NULL;
   UBYTE err = OS_NO_ERR;
   int zListDepth = -1;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"For blender %d",blender);

   OSSemPend(g_SHIM_blenders[blender].blender_sem,OS_NO_TIMEOUT,&err);
   if(err!=OS_NO_ERR)
   {
      VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to acquire semaphore for blender %d",blender);
      HdiStatus=NOT_OK;
   }
   else
   {
        switch(g_SHIM_blenders[blender].blender_state)
        {
            case BLENDER_CONFIGURED:
    if(g_SHIM_blenders[blender].caps.version == BLENDER_CAP_V1)
        {
            zListDepth = ((BlenderCapsV1*)(g_SHIM_blenders[blender].caps.capability))->zListDepth;
        }
#ifdef BLENDER_CAP_V2
        else if(g_SHIM_blenders[blender].caps.version == BLENDER_CAP_V2)
        {
             zListDepth      = ((BlenderCapsV2*)(g_SHIM_blenders[blender].caps.capability))->zListDepth;
        }
#endif /*BLENDER_CAP_V2*/

                pzlist = malloc(zListDepth * sizeof(uint8_t));
                memset( pzlist, BLENDER_ZLIST_ENTRY_NULL, zListDepth  *  sizeof(uint8_t));
                HdiStatus=setBlenderZLists(blender,pzlist);
                free(pzlist);
                /*No break voluntarily*/
            case BLENDER_OPENED:
                if(HdiStatus==OK)
                {
                      VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,
                        "ioctl BLENDER_SET_CANVAS_DIMENSIONS blender fd:%d  h[%d] w[%d]",g_SHIM_blenders[blender].fd, pDimension->height, pDimension->width);

                   if((rv=VIDEOOUT_BLENDER_IOCTL(g_SHIM_blenders[blender].fd,BLENDER_SET_CANVAS_DIMENSIONS,pDimension))==-1)
                    {
                      VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,
                        "ioctl BLENDER_SET_CANVAS_DIMENSIONS failed: Error MSG:%s (errno= %d)",strerror(errno),errno);
                      HdiStatus=NOT_OK;
                    }
                   else
                    {
                      g_SHIM_blenders[blender].dimension.height=pDimension->height;
                      g_SHIM_blenders[blender].dimension.width=pDimension->width;
                      g_SHIM_blenders[blender].scan_param = *scan_param;
                    }
                }
                else
                {
                   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"setBlenderZLists failed");
                   HdiStatus=NOT_OK;
                }
                break;
            default :
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"***Invalid state for blender %d",blender);
            HdiStatus=NOT_OK;
            break;
        }

        if((HdiStatus==OK)&&(g_SHIM_blenders[blender].blender_state==BLENDER_CONFIGURED))
        {
            HdiStatus=setBlenderZLists(blender,g_SHIM_blenders[blender].pzlist);
        }
        OSSemPost(g_SHIM_blenders[blender].blender_sem);
   }

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  VoBlenderSetBGColour
 * Description :  This routine sets the specified blender Back Ground clour
 * Inputs      :  pBackgroundColour   -> pointer to the structure, which contains Back Ground clour to be set
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoBlenderSetBGColour(BlenderBackgroundColour *pBackgroundColour)
{
   HDI_STATUS HdiStatus = OK;
   int rv;
   int i;
   UBYTE err;
   uint8_t backgroundColour=-1;


   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"");
    if(g_SHIM_blenders[0].caps.version==BLENDER_CAP_V1)
    {
        backgroundColour = ((BlenderCapsV1 *)(g_SHIM_blenders[0].caps.capability))->backgroundColour;
    }
#ifdef BLENDER_CAP_V2
    if(g_SHIM_blenders[0].caps.version==BLENDER_CAP_V2)
    {
        backgroundColour = ((BlenderCapsV2 *)(g_SHIM_blenders[0].caps.capability))->backgroundColour;
    }
#endif /*BLENDER_CAP_V2*/


   if(backgroundColour==0) /* VEDHA - todo: blender0 hard coded*/

    {
        HdiStatus =  FEATURE_NOT_SUPPORTED;
    }

   else
   {
      /* Set the background colour for all blenders */
        for(i = 0; i < MAX_NUM_BLENDERS; i++)
        {
            OSSemPend(g_SHIM_blenders[i].blender_sem,OS_NO_TIMEOUT,&err);
            if(err!=OS_NO_ERR)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to acquire semaphore for blender %d",i);
                HdiStatus=NOT_OK;
            }
            else
            {
                rv =VIDEOOUT_BLENDER_IOCTL (g_SHIM_blenders[i].fd, BLENDER_SET_BACKGROUND_COLOUR, pBackgroundColour);
                if(rv < 0)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to set Blender Background Colour, blender = %d Error message :%s (error no = %d)",i,strerror(errno),errno);
                    HdiStatus = NOT_OK;
                }
                else
                {
                    g_SHIM_blenders[i].bgColour = *pBackgroundColour;
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Background colour set successfully");
                }
                OSSemPost(g_SHIM_blenders[i].blender_sem);
            }
        }
    }
   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}


/******************************************************************************
 * Function    :  setBlenderZLists
 * Description :  This API is used to set the Zlist on the blender device
 * Inputs      :  blender -> blender identifier
 *                Zlist   -> pointer to the Zlist Array to be set
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS setBlenderZLists( int blender,
      uint8_t *zlist
      )
{
   HDI_STATUS HdiStatus = OK;
   int  rv;
   int i;
   BOOLEAN configure_state=FALSE;
   uint8_t zListDepth=-1;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"For blender%d",blender);
    if(g_SHIM_blenders[blender].caps.version==BLENDER_CAP_V1)
    {
        zListDepth = ((BlenderCapsV1 *)(g_SHIM_blenders[blender].caps.capability))->zListDepth;
    }
#ifdef     BLENDER_CAP_V2
    else if(g_SHIM_blenders[blender].caps.version==BLENDER_CAP_V2)
    {
        zListDepth = ((BlenderCapsV2 *)(g_SHIM_blenders[blender].caps.capability))->zListDepth    ;
    }
#endif /*BLENDER_CAP_V2*/

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH," Zlist Depth :%d ",zListDepth);
    for (i=0;i<zListDepth;i++)
    {
        if (g_SHIM_blenders[blender].pcur_zlist[i] != zlist[i])
        {
            break;
        }
    }

    if (i == zListDepth)
    {
        return OK;
    }



   for(i=0;i<zListDepth;++i)
   {
      VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH," zlist[%d] =%d",i,zlist[i]);
        if(zlist[i] !=BLENDER_ZLIST_ENTRY_NULL)
        {
            configure_state=TRUE;
        }
   }

#ifndef  FEATURE_ANDROID_PROFILE

   rv = VIDEOOUT_BLENDER_IOCTL (g_SHIM_blenders[blender].fd, BLENDER_SET_ZLIST_EX, zlist);
   if(rv == -1)
   {
       VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"BLENDER_SET_ZLIST_EX  failed for blender %d  :Error message :%s (error no = %d)",  blender,strerror(errno),errno);
       HdiStatus = NOT_OK;
   }
#else

   /*  REVISIT: This is a hack for Android profile. Without this change the box doesnt boot up. Hence this changes are provided */
   /*  With this change the RESOLUTION change scenario shouldnt be tried as the box behaviour is undefined */

   if( g_SHIM_blenders[blender].blender_state==BLENDER_CONFIGURED && configure_state ==FALSE)
   {
     /*Invalid Request */
   }
   else
   {
       rv = VIDEOOUT_BLENDER_IOCTL (g_SHIM_blenders[blender].fd, BLENDER_SET_ZLIST_EX, zlist);
       if(rv == -1)
       {
          VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"BLENDER_SET_ZLIST_EX failed for blender %d :Error message :%s (error no = %d)", blender,strerror(errno),errno);
          HdiStatus = NOT_OK;
       }
   }
#endif /* FEATURE_ANDROID_PROFILE */

    memcpy(g_SHIM_blenders[blender].pcur_zlist,zlist,zListDepth);

    if(configure_state)
    {
        g_SHIM_blenders[blender].blender_state=BLENDER_CONFIGURED;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}


#ifdef NOT_USED /* MSRAM */
/******************************************************************************
 * Function    :  VoBlenderOSDSetZlist
 * Description :  This API is used to set the Zlist on the blender device
 * Inputs      :  pZlist   -> pointer to the Zlist Array to be set
 *                zlistLen -> Length of Zlist Array
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS VoBlenderOSDSetZlist( uint8_t *pZlist,
      uint8_t zlistLen
      )
{
    HDI_STATUS HdiStatus = OK;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"");
#if 0
    int i;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"VoBlenderOSDSetZlist: Called");

    for(i = 0; i < g_SHIM_numBlenders; i++)
    {
      /* Update the OSD part of the pzlist */
        memcpy(&g_SHIM_blenders[i].pzlist[OSD_Z_POS], pZlist, zlistLen);
    }

    HdiStatus = setBlenderZLists();
#endif

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  VoBlenderGetBGColourFormats
 * Description :  This routine will open the surface device and Caller has to ensure that surface device is supported
 * Inputs      :  pPixelFormats   -> pointer to hold bit field of Blender background pixel formats supported
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoBlenderGetBGColourFormats(uint32_t *pPixelFormats)
{
    HDI_STATUS HdiStatus = OK;
    uint8_t backgroundColour;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"");
    if(g_SHIM_blenders[0].caps.version==BLENDER_CAP_V1)
    {
        backgroundColour = ((BlenderCapsV1 *)(g_SHIM_blenders[0].caps.capability))->backgroundColour;
    }
#ifdef BLENDER_CAP_V2
    if(g_SHIM_blenders[0].caps.version==BLENDER_CAP_V2)
    {
        backgroundColour = ((BlenderCapsV2 *)(g_SHIM_blenders[0].caps.capability))->backgroundColour;
    }
#endif /*BLENDER_CAP_V2*/

    if(backgroundColour==0)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Background colour not supported");
        return FEATURE_NOT_SUPPORTED;
    }
    if(g_SHIM_blenders[0].caps.version==BLENDER_CAP_V1)
    {
        *pPixelFormats = ((BlenderCapsV1 *)(g_SHIM_blenders[0].caps.capability))->backgroundColourPixelFormats;
    }
#ifdef BLENDER_CAP_V2
    if(g_SHIM_blenders[0].caps.version==BLENDER_CAP_V2)
    {
        *pPixelFormats = ((BlenderCapsV2 *)(g_SHIM_blenders[0].caps.capability))->backgroundColourPixelFormats;
    }
#endif /*BLENDER_CAP_V2*/

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}
#endif /* NOT_USED -MSRAM */

/******************************************************************************
 * Function    :  HDISetBackgroundXt
 * Description :  This allows the core to set the colour of the background plane.
 * Inputs      :  decoder   ->  decoder identifier
 *      colour_p  ->  Structure containing required background colour in 8 bit YUV Format
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISetBackgroundXt( DEVICE_NO decoder,
      YUV_COLOUR* colour_p
      )
{
    HDI_STATUS HdiStatus = OK;
    uint8_t  r,g,b;
    BlenderBackgroundColour bgColour ;
    uint32_t transp=0xff;

/* VEDHA - decoder mapping not required */
    do
    {
        if(colour_p == NULL)
        {
            HdiStatus = PARAMETER_ERROR;
            break;
        }

      /* insert CDI stuff here */
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERFACE_ENTRY,"For decoder(%d) YUV = %d,%d,%d",
            (int)decoder,
            colour_p->y,
            colour_p->u,
            colour_p->v);

        yuv_to_rgb(colour_p->y, colour_p->u, colour_p->v, &r,&g,&b);

#if defined SHIM_BLENDER_ST_418_RGB || defined SHIM_CONFIG_ST310_CHIPSET
        bgColour.format=PIXEL_FORMAT_RGB;
        bgColour.colour=(uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)b;
#else
        bgColour.format=PIXEL_FORMAT_ARGB32_PACKED;
        bgColour.colour= transp << 24 | (uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)b;
#endif

        HdiStatus=VoBlenderSetBGColour(&bgColour);

        if(HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to set Blender BackGround Colour");
        }
   }while(FALSE);

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_BLENDER_SetBackground
 * Description :  This used to set the colour of the background plane for the specified blender
 * Inputs      :  uiBlenderId_p   ->  Blenderidentifier
 *                Colour_p  ->  Structure containing required background colour to be set in 8 bit YUV Format
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_BLENDER_SetBackground(uint8_t uiBlenderId_p,
                                                                                      YUV_COLOUR Colour_p
                                                                    )
{
   HDI_STATUS HdiStatus = OK;
   uint8_t  r,g,b;
   BlenderBackgroundColour bgColour ;
   uint32_t transp=0xff;
       UBYTE err;
      int iRetVal;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"");
   do
    {
        /* insert CDI stuff here */
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"For Blender(%d) YUV = %d,%d,%d",
                                    (int)uiBlenderId_p,
                                    Colour_p.y,
                                    Colour_p.u,
                                    Colour_p.v);

                                     yuv_to_rgb(Colour_p.y , Colour_p.u, Colour_p.v , &r,&g,&b);

#if defined SHIM_BLENDER_ST_418_RGB || defined SHIM_CONFIG_ST310_CHIPSET

        bgColour.format=PIXEL_FORMAT_RGB;
        bgColour.colour=(uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)b;
#else
        bgColour.format=PIXEL_FORMAT_ARGB32_PACKED;
        bgColour.colour= transp << 24 | (uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)b;
#endif

        OSSemPend(g_SHIM_blenders[uiBlenderId_p].blender_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to acquire semaphore for blender %u",uiBlenderId_p);
            HdiStatus=NOT_OK;
            break;
        }

        iRetVal =VIDEOOUT_BLENDER_IOCTL (g_SHIM_blenders[uiBlenderId_p].fd, BLENDER_SET_BACKGROUND_COLOUR, &bgColour);
        if(iRetVal < 0)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR,"Failed to set Blender Background Colour, blender = %d Error message :%s (error no = %d)",uiBlenderId_p,strerror(errno),errno);
            HdiStatus = NOT_OK;
        }
        else
        {
            g_SHIM_blenders[uiBlenderId_p].bgColour = bgColour;
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Background colour set successfully");
        }

        OSSemPost(g_SHIM_blenders[uiBlenderId_p].blender_sem);
    }while(FALSE);

      VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_BLENDER_GetBlenderID
 * Description :  This routine used to query the SD Blender device identifier
 * Inputs      :  pSDBlenderId_p -> pointer to hold SD BlenderID
   Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_BLENDER_GetSDBlenderID(uint8_t *pSDBlenderId_p)
{
   HDI_STATUS HdiStatus =NOT_OK;
   uint8_t ucDevCnt;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"");

   for (ucDevCnt = 0; ucDevCnt < MAX_NUM_BLENDERS; ucDevCnt++)
   {
                if(g_SHIM_blenders[ucDevCnt].VideoStandardType == SD_BLENDER)
                {
                    *pSDBlenderId_p = ucDevCnt;
                    HdiStatus = OK;
                    break;
                }
   }
    if(HdiStatus == OK)
    {
      VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"SD BlenderID :%u",*pSDBlenderId_p);
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}
/******************************************************************************
 * Function    :  SHIM_BLENDER_GetBlenderID
 * Description :  This routine used to query the SD Blender device identifier
 * Inputs      :   pHDBlenderId_p -> pointer to hold HD BlenderID
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_BLENDER_GetHDBlenderID(uint8_t *pHDBlenderId_p)
{
   HDI_STATUS HdiStatus =NOT_OK;
   uint8_t ucDevCnt;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY,"");

    for (ucDevCnt = 0; ucDevCnt < SHIM_VIDEO_BLENDER_MAX; ucDevCnt++)
    {
        if(g_SHIM_blenders[ucDevCnt].VideoStandardType == HD_BLENDER)
        {
            *pHDBlenderId_p = ucDevCnt;
            HdiStatus = OK;
        break;
        }
    }

    if(HdiStatus == OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"HD BlenderId :%u",*pHDBlenderId_p);
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function:      SHIM_BLENDER_proc_read_handler
 * Inputs:         buffer into which the Blender device details have to be copied
 * Ouputs:        None
 * Returns:       None
 * Description:  This is the registered handler with the proc interface provided in SHIM for Blender device.
 *                    This would be invoked when the user is interested in the state of the Blender device.
 ******************************************************************************/
void SHIM_BLENDER_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist)
{
    int i,buf_len=0;

    for (i=0;i<MAX_NUM_BLENDERS;i++)
    {
        buf_len += sprintf(buf+buf_len,"Blender Device: %d \r\n",i);
        buf_len += sprintf(buf+buf_len,"\t State: %d \r\n",g_SHIM_blenders[i].blender_state);
        buf_len += sprintf(buf+buf_len,"\t VideoStandardType : %s \r\n", (g_SHIM_blenders[i].VideoStandardType == HD_BLENDER)?"HD":"SD");

         /* Revisit for Capabilities, Configuration and other */

    }
    return;
}

/******************************************************************************
 * Function:      HDI2CDIBlenderWaitForHDBlenderVSync
 * Inputs:        vSyncCount
 * Ouputs:        None
 * Returns:
 * Description:   This API is used to inform drivers to block until the number of specified VSYNC
 *                signals have occurred on the video output conneceted to the blender.
 * Caller:        Graphics module is the caller of this function.
 ******************************************************************************/
int HDI2CDIBlenderWaitForHDBlenderVSync(int vSyncCount)
{
    int blenderFD = -1;
    uint8_t ucDevCnt;
    HDI_STATUS HdiStatus = OK;
    int ret = -1;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERFACE_ENTRY," vSyncCount:%d", vSyncCount);

    /* Param check */

    if(vSyncCount <= 0)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_ERROR," vSyncCount should be greater than zero, vSyncCount = %d",vSyncCount);
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERFACE_EXIT," ret:%d", ret);
        return ret;
    }

    HdiStatus = SHIM_BLENDER_GetHDBlenderID(&ucDevCnt);

    if(HdiStatus == OK)
    {
        if(g_SHIM_blenders[ucDevCnt].blender_state == BLENDER_CONFIGURED)
        {
            blenderFD = g_SHIM_blenders[ucDevCnt].fd;
        }
    }

    if (blenderFD != -1)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH,"Blender fd -> %d  ",blenderFD);

        ret =  ioctl(blenderFD, BLENDER_WAIT_FOR_VSYNC, vSyncCount);
    }
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERFACE_EXIT," ret:%d", ret);
    return ret;
}

int  SHIM_AttachBlenderPathToSurface( int decoder,int blender)
{
   HDI_STATUS  result = NOT_OK;
   DEVICE_NO  device_no;
   PRODUCER_DEV_TYPE   x_prod_type;
   DEVICE_NO           x_prod_dev_no;
   CONSUMER_DEV_TYPE   x_cons_type;
   DEVICE_NO           x_cons_dev_no;
   int attachedViewportId = -1,viewportIndex,newViewportId;
   ViewportAttach viewportAttach;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY," decoder:%d blender:%d",decoder,blender);


    if (decoder != SHIM_DECODER_INVALID)
       {
            result = COREResolveXconnectionXt(gVideoDecoder[decoder].xconnection, &device_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);

            if (result == OK)
            {
                  VIDEOOUT_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"For blender_idx[%d] videoSurfaceNumber[%d]",blender,gVideoDecoder[decoder].videoSurfaceNumber);

                  result=VoGetAttachedViewportIdToSwap(decoder,
                                                          blender,
                                                          gVideoDecoder[decoder].videoSurfaceNumber,
                                                          &attachedViewportId,
                                                          &viewportIndex); /* reset */

                  if (result != OK
                      || attachedViewportId == SHIM_VIEWPORT_LEVEL_INVALID)
                  {
                         viewportIndex = -1;
                      VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoGetViewportIdToAttachSurface failed. viewportId = %d may be first time attachment",attachedViewportId);

                      VoGetViewportIdWithPrimaryStatus(decoder,blender, &newViewportId);

                      viewportAttach.flipFlag=VIEWPORT_FLIP_NONE;
                      viewportAttach.surfaceId=gVideoDecoder[decoder].videoSurfaceNumber;

                           attachedViewportId = newViewportId;

                       SHIM_VIEWPORT_Device_Close(newViewportId);
                       sprintf(g_SHIM_viewports[newViewportId].name, "%s%u", VIEWPORT_DEVICE_X, newViewportId);
                       SHIM_VIEWPORT_Device_Open(newViewportId,g_SHIM_viewports[newViewportId].name);

                      result=VoAttachViewportAndUpdateToSurface(viewportAttach,newViewportId,g_SHIM_surfaces[viewportAttach.surfaceId].num_attachedViewport); /* replace with new viewport id */
                      if (result != OK)
                        {
                              VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoAttachViewportAndUpdateToSurface failed. result = %d",result);
                              result = NOT_OK;
                        }
                        else
                        {
                            ++g_SHIM_surfaces[viewportAttach.surfaceId].num_attachedViewport;
                            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_LOW,"after reattach: surface id [%d] viewportid[%d] viewportIndex[%d] num_attachedViewport[%d]",
                            viewportAttach.surfaceId, attachedViewportId,viewportIndex, g_SHIM_surfaces[viewportAttach.surfaceId].num_attachedViewport);
                       }
                  }
            }
            else
            {
              VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"COREResolveXconnectionXt failed");
            }

       }
    else
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_WARNING,"xconnection is not updated for video, since it is invalid (may not be present)..");
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT," result:%d",result);

      return attachedViewportId;
}

/*{
   ViewportAttach viewport;
   int viewportId = -1;

    viewport.flipFlag = VIEWPORT_FLIP_NONE;
    viewport.surfaceId = gVideoDecoder[decoder].videoSurfaceNumber;

   if (OK == VoGetViewportIdToAttachSurface(decoder, blender, &viewportId) )
   {
         VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH," For blender_id:%d viewportId:%d is found",blender,viewportId);

          if (OK != VoAttachViewportToSurface(viewport,viewportId))
          {
               VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"viewport:%d to surface:%d attachment failed",viewportId,viewport .surfaceId);
               viewportId = -1;
          }
          else
          {
               if ( (-1 != viewportId) && (viewportId < MAX_NUM_VIEWPORT) )
               {
                  VoViewPortEnable(viewportId, TRUE);
               }
               else
               {
                  viewportId = -1;
               }
          }
   }

   return viewportId;
}

*/
HDI_STATUS SHIM_RemoveViewportsFromBlender(int blender,int surfaceid)
{
   int i;
   uint8_t zListDepth=-1;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY," surfaceid:%d blender:%d",surfaceid,blender);
    if(g_SHIM_blenders[blender].caps.version==BLENDER_CAP_V1)
    {
        zListDepth = ((BlenderCapsV1 *)(g_SHIM_blenders[blender].caps.capability))->zListDepth;
    }
#ifdef     BLENDER_CAP_V2
    else if(g_SHIM_blenders[blender].caps.version==BLENDER_CAP_V2)
    {
        zListDepth = ((BlenderCapsV2 *)(g_SHIM_blenders[blender].caps.capability))->zListDepth    ;
    }
#endif /*BLENDER_CAP_V2*/

   for(i=0; i<zListDepth; ++i)
   {
      VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_DEBUG_HIGH," zlist[%d] =%d",i,g_SHIM_blenders[blender].pzlist[i]);
        if((g_SHIM_blenders[blender].pzlist[i] != BLENDER_ZLIST_ENTRY_NULL) && (g_SHIM_viewports[g_SHIM_blenders[blender].pzlist[i]].type == VO_VIEWPORT_VIDEO))
        {
            /*Valid viewport is present remove it from the surface list and blender*/
            VoDeattachViewportToSurface(surfaceid, g_SHIM_blenders[blender].pzlist[i]);
            g_SHIM_blenders[blender].pzlist[i] = BLENDER_ZLIST_ENTRY_NULL;
        }
   }

   SHIM_enableBlenderZlist(blender,FALSE);

  VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT,"");

  return OK;

}

HDI_STATUS SHIM_RemoveGraphicsViewports(int blender)
{
   int viewportid;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY," blender:%d",blender);


   viewportid = gSHIM_GraphicsViewport[blender].viewportid;
   if ( -1 != viewportid )
   {
       g_SHIM_blenders[blender].pzlist[g_SHIM_viewports[viewportid].zlist_position]=BLENDER_ZLIST_ENTRY_NULL;
   }

  VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT,"");

  return OK;
}

HDI_STATUS SHIM_RestoreGraphicsViewports(int blender)
{
   int viewportid;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_ENTRY," blender:%d",blender);

   viewportid = gSHIM_GraphicsViewport[blender].viewportid;
   if ( -1 != viewportid )
   {
       g_SHIM_blenders[blender].pzlist[g_SHIM_viewports[viewportid].zlist_position]= viewportid;
   }

  VIDEOOUT_DBG(FEATURE_VIDEOOUT_BLENDER,SHIM_LOG_INTERNAL_EXIT,"");

  return OK;
}

#endif /* SHIM_BLENDER_SUPPORT */



