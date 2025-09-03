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
 *  File Name           :  shim_surface.c
 *  Author              :
 *  Originated          :  17/08/2005
 *
 *  Description         :  Implementation of surface device component for Video Output Module
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   vinayv  $$Date:   Oct 11 2006 15:21:58  $
 *
 *  $Revision:   1.3  $$Author:   sitaramm  $$Date:   Nov 17 2008 11:00:00  $
 *
 ******************************************************************************/
/*
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive01123501-Surface and Viewport Capapility V2 has to be used v2.49
CQ=> ULive01269175 - Unable to see output on CVBS & flicker during channel change due to change of viewport configuration in Issue 18 drivers v2.86
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive01715865-[PIP] - Audio loss is seen on catch upto live when PIP is in progress CI_344
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive02224691 - CDI Issue21 changes for Demux and Surface CI_506
CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_509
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
#include <surface.h>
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
#include "shim_decoder.h"
#include "shim_videodecoder.h"
#include "shim_viewport.h"
#include "hdishim_transcoder.h"

extern SHIM_VIDEO_DECODER   gVideoDecoder[];
extern SHIM_VIEWPORT_t g_SHIM_viewports[];
SHIM_SURFACE_t g_SHIM_surfaces[MAX_NUM_SURFACES];

/* Proc Interface  Registered Handler */
void SHIM_SURFACE_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist);

/* Surface device  private Functions prototypes */

static HDI_STATUS SHIM_SURFACE_Device_Open( int surface_no,
      char *path
      );

static HDI_STATUS SHIM_SURFACE_GetCapability( int surface_no,
      uint8_t *SurfaceIndex
      );

static HDI_STATUS SHIM_SURFACE_Device_Init(uint8_t surface_no);

#ifdef SHIM_SURFACE_SUPPORT
/******************************************************************************
 * Function    :  SHIM_SURFACE_Device_Open
 * Description :  This routine will open the surface device and Caller has to ensure that surface device is supported
 * Inputs      :  surface_no   -> Surface Device number to be opened
 *                path         -> Surface Device name to be opened
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIM_SURFACE_Device_Open( int surface_no,char *path)
{
    HDI_STATUS HdiStatus=OK;
    int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"\n surface_no=%d and path=%s",surface_no,path);

    if(g_SHIM_surfaces[surface_no].surface_state >=SURFACE_OPENED)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"*** Device is already opened ***");
        HdiStatus=NOT_OK;
    }
    else
    {
        if((g_SHIM_surfaces[surface_no].fd = VIDEOOUT_SURFACE_OPEN(path, flags)) == -1)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,SHIM_LOG_WARNING,"***Can't open %s Device,  :Error message :%s (error no = %d)", path,strerror(errno),errno);
            HdiStatus=NOT_OK;
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Opened surface %d successfully",surface_no);
            g_SHIM_surfaces[surface_no].surface_state=SURFACE_OPENED;
        }
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT,"HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_SURFACE_Device_close
 * Description :  This routine will close the surface device and Caller has to ensure that surface device is supported
 * Inputs      :  surface_no   -> Surface Device number to be closed

 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
 HDI_STATUS SHIM_SURFACE_Device_Close(int surface_no)
{
    HDI_STATUS HdiStatus=OK;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"For surface_no=%d ",surface_no);

    if(g_SHIM_surfaces[surface_no].surface_state >=SURFACE_OPENED)
    {
        if(VIDEOOUT_SURFACE_CLOSE(g_SHIM_surfaces[surface_no].fd) == -1)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"***Can't close %d Device,  :Error message :%s (error no = %d)", surface_no,strerror(errno),errno);
            HdiStatus=NOT_OK;
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Closed surface %d successfully",surface_no);
            g_SHIM_surfaces[surface_no].fd = -1;
            g_SHIM_surfaces[surface_no].surface_state=SURFACE_CLOSED;
        }
    }
    else
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"*** Device is not opened ***");
        HdiStatus=NOT_OK;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT,"HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_SURFACE_GetCapability
 * Description :  This routine will get  the surface device capability. Caller has to ensure that surface device is supported.
 *         Always latest version capabilities will be quiried.
 * Inputs      :  surface_no      -> surface device number for which capabilities have to be retreived
 *                SurfaceIndex    -> pointer to hold Index of the opened Surace device
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIM_SURFACE_GetCapability( int surface_no,uint8_t *SurfaceIndex)
{
    HDI_STATUS HdiStatus=OK;
    uint32_t version;
    uint32_t    pixelFormats = 0;
    uint32_t    clutFormats = 0;
    uint32_t    functionalityMask = 0;
    uint8_t count ;
    ConnectionName connname;
    

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"For surface %d",surface_no);

    do
    {
        if(g_SHIM_surfaces[surface_no].surface_state !=SURFACE_OPENED)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"***SurfaceDevice is not opened and current state= %d required state=%d***",g_SHIM_surfaces[surface_no].surface_state,SURFACE_OPENED);
            HdiStatus=NOT_OK;
            break;
        }
        if(VIDEOOUT_SURFACE_IOCTL(g_SHIM_surfaces[surface_no].fd,SURFACE_GET_CAPS_EX_VERSIONS,&version)==-1)
        {

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"***SURFACE_GET_CAPS_EX_VERSIONS failed for surface_no %d",surface_no);
            HdiStatus=NOT_OK;
            break;
        }

        if(version==SURFACE_CAP_V1 )
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG," Surface_No %d supports capablity version=%d",surface_no,version);

            /* Allocate the memory for the surface capablity*/
            g_SHIM_surfaces[surface_no].caps.version=SURFACE_CAP_V1;
            g_SHIM_surfaces[surface_no].caps.capabilitySize=sizeof(SurfaceCapsV1);

        }
        /* TODO - Revisit the order of checking once most of the project supports V2 Caps */
        else if (version==SURFACE_CAP_V2)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG," Surface_No %d supports capablity version=%d",surface_no,version);

            /* Allocate the memory for the surface capablity*/
            g_SHIM_surfaces[surface_no].caps.version=SURFACE_CAP_V2;
            g_SHIM_surfaces[surface_no].caps.capabilitySize=sizeof(SurfaceCapsV2);

        }
        else if(version==SURFACE_CAP_V0)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"***Older version Is not supported surface no=%d ",surface_no);
            HdiStatus=NOT_OK;
            break;
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"***Invalid surface capablity version for surface number =%d ",surface_no);
            HdiStatus=NOT_OK;
            break;
        }

        g_SHIM_surfaces[surface_no].caps.capability=malloc(g_SHIM_surfaces[surface_no].caps.capabilitySize);
        if(!g_SHIM_surfaces[surface_no].caps.capability)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"***Failed to allocate memory for surface %d to extract capabilities",surface_no);
            HdiStatus=NOT_OK;
            break;
        }
        
        if(VIDEOOUT_SURFACE_IOCTL(g_SHIM_surfaces[surface_no].fd,SURFACE_GET_CAPS_EX,&g_SHIM_surfaces[surface_no].caps)==-1)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"***SURFACE_GET_CAPS_EX failed for surface_no %d",surface_no);
            HdiStatus=NOT_OK;
            break;
        }
        
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Surface Device %d capabilities successfully",surface_no);
        /* TODO - Revisit the Order of checking caps once most project supports V2 */
        if(version==SURFACE_CAP_V1 )
        {
            /* SurfaceCapsV1 and SurfaceCapsV2 has similar structures for the first 3 members */
            pixelFormats=((SurfaceCapsV1 *)(g_SHIM_surfaces[surface_no].caps.capability))->pixelFormats;
            clutFormats=((SurfaceCapsV1 *)(g_SHIM_surfaces[surface_no].caps.capability))->clutFormats;
            functionalityMask=((SurfaceCapsV1 *)(g_SHIM_surfaces[surface_no].caps.capability))->functionalityMask;
        }
        else if (version==SURFACE_CAP_V2)
        {
            /* SurfaceCapsV1 and SurfaceCapsV2 has similar structures for the first 3 members */
            pixelFormats=((SurfaceCapsV2 *)(g_SHIM_surfaces[surface_no].caps.capability))->pixelFormats;
            clutFormats=((SurfaceCapsV2 *)(g_SHIM_surfaces[surface_no].caps.capability))->clutFormats;
            functionalityMask=((SurfaceCapsV2 *)(g_SHIM_surfaces[surface_no].caps.capability))->functionalityMask;
        }
        
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"pixelFormat= 0x%x \n clutFormat=%x\nfunctionalitymask=%x",
               pixelFormats,clutFormats,functionalityMask);

        if(functionalityMask & SURFACE_FEATURE_VIDEO)
        {
            g_SHIM_surfaces[surface_no].index=*SurfaceIndex;
            g_SHIM_surfaces[surface_no].type=VO_SURFACE_VIDEO;
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Surface no %d  VIDEO SURFACE! index :%d",surface_no,*SurfaceIndex);
            (*SurfaceIndex)++;
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"not a VIDEO SURFACE! surface no:%d",surface_no);
            if ( NULL != g_SHIM_surfaces[surface_no].caps.capability )
            {
            free( g_SHIM_surfaces[surface_no].caps.capability);
            g_SHIM_surfaces[surface_no].caps.capability = NULL;         
            }
            /* Close the Surface */
            if(SHIM_SURFACE_Device_Close(surface_no) ==OK)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Closed surface %d successfully",surface_no);
            }
            else
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Failed to Close surface %d ",surface_no);
            }
            //HdiStatus=NOT_OK;
        }

         g_SHIM_surfaces[surface_no].functionalityMask = functionalityMask;

       if (  g_SHIM_surfaces[surface_no].functionalityMask & SURFACE_FEATURE_RESTRICTED_SOURCE_CONNECTIONS )
       {
	        if(VIDEOOUT_SURFACE_IOCTL(g_SHIM_surfaces[surface_no].fd,SURFACE_GET_NUM_SOURCE_CONNECTIONS,&g_SHIM_surfaces[surface_no].numofsourceconnections)==-1)
	        {
	            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"***SURFACE_GET_NUM_SOURCE_CONNECTIONS failed for surface_no %d",surface_no);
	            HdiStatus=NOT_OK;
	            break;
	        }

	        g_SHIM_surfaces[surface_no].sourcenames = malloc(g_SHIM_surfaces[surface_no].numofsourceconnections * sizeof(char *));

	        for(count = 0;count < g_SHIM_surfaces[surface_no].numofsourceconnections; ++count)
	        {
	           connname.connectionIndex  = count;
	           connname.device.name       = malloc(NDS_MAX_DEV_LENGTH);
	           connname.device.length      = NDS_MAX_DEV_LENGTH;
	           
	           g_SHIM_surfaces[surface_no].sourcenames[count]  = connname.device.name;
	           if(VIDEOOUT_SURFACE_IOCTL(g_SHIM_surfaces[surface_no].fd,SURFACE_GET_SOURCE_CONNECTION_NAME,&connname)==-1)
	           {
	               VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"***SURFACE_GET_SOURCE_CONNECTION_NAME failed for surface_no %d",surface_no);
	               HdiStatus=NOT_OK;
	               break;
	           }
	        }
       }

    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT,"HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_SURFACE_Device_Init
 * Description :  This routine will initialise the specified surface device data structure instance
 * Inputs      :  surface_no   -> surface device Identifier
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIM_SURFACE_Device_Init(uint8_t surface_no)
{
    HDI_STATUS HdiStatus=OK;
    uint8_t ucViewPortCnt;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"For surface no=%d",surface_no);

    do
    {
        g_SHIM_surfaces[surface_no].surface_sem=OSSemCreate(1);
        if(g_SHIM_surfaces[surface_no].surface_sem==NULL)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"***Failed to create semaphore for SurfaceDevice %d***",surface_no);
            HdiStatus=NOT_OK;
            break;
        }
        g_SHIM_surfaces[surface_no].fd=-1;
        g_SHIM_surfaces[surface_no].surface_state=SURFACE_CLOSED;
        g_SHIM_surfaces[surface_no].index=-1;
        g_SHIM_surfaces[surface_no].type=VO_SURFACE_ILLEGAL;
        g_SHIM_surfaces[surface_no].caps.capability=NULL;
        g_SHIM_surfaces[surface_no].caps.capabilitySize=0;
        g_SHIM_surfaces[surface_no].num_viewport=0;
        g_SHIM_surfaces[surface_no].num_attachedViewport =0;
        g_SHIM_surfaces[surface_no].num_swapAttachedViewport=0;
        g_SHIM_surfaces[surface_no].currentsource  = -1;

        g_SHIM_surfaces[surface_no].sourcenames = NULL;
        g_SHIM_surfaces[surface_no].numofsourceconnections = 0;

        for(ucViewPortCnt = 0; ucViewPortCnt < MAX_NUM_VIEWPORT; ++ucViewPortCnt)
        {
            g_SHIM_surfaces[surface_no].viewport[ucViewPortCnt]=VO_VIEWPORT_ILLEGAL;
            g_SHIM_surfaces[surface_no].attachedViewport[ucViewPortCnt]=VO_VIEWPORT_ILLEGAL;
            g_SHIM_surfaces[surface_no].swapAttachedViewport[ucViewPortCnt]=VO_VIEWPORT_ILLEGAL;
        }
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_SURFACE_Init
 * Description :  This routine intialize all the available Surface device instances
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_SURFACE_Init(void)
{
    HDI_STATUS HdiStatus =OK;
    uint8_t ucDevCnt;
    PROC_REGISTRY p = {"Surface", SHIM_SURFACE_proc_read_handler,DEFAULT_PROC_BUFFER};
    int iRetVal;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"");

    /* Register with the proc interface an handler to the Surface device */
    iRetVal = proc_register_hndlr(&p);
    if(iRetVal !=0)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Failed to Register Surface device Proc Handler ");
    }

    for (ucDevCnt = 0; ucDevCnt < MAX_NUM_SURFACES; ucDevCnt++)
    {
        HdiStatus = SHIM_SURFACE_Device_Init(ucDevCnt);

        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Failed to Initialize Surface Device :%u",ucDevCnt);
            break;
        }
    }
    if(HdiStatus == OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Initialized Surface Device successfully");
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_SURFACE_Setup
 * Description :  This routine will setup all the supported surface devices (i.e open the device and retrieve its capabilities)
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_SURFACE_Setup(void)
{
    HDI_STATUS HdiStatus = OK;
    uint8_t ucDevCnt;
    uint8_t SurfaceIndex = 0;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"");

    /* REVISIT  the following hack Dependency on Graphics */
    for (ucDevCnt= 0; ucDevCnt < MAX_NUM_SURFACES && SurfaceIndex < SHIM_MAX_NUM_OF_SURFACE; ucDevCnt++)
    {
#if defined (SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) || defined (SHIM_OTT_APPS_DEVICE_SHARING_ENABLED)
            if( NULL != g_SHIM_surfaces[ucDevCnt].caps.capability )
            {
                  if( VO_SURFACE_VIDEO == g_SHIM_surfaces[ucDevCnt].type )
                  {
                    sprintf(g_SHIM_surfaces[ucDevCnt].name, "%s%u", SURFACE_DEVICE_X, ucDevCnt);
                    HdiStatus = SHIM_SURFACE_Device_Open(ucDevCnt,g_SHIM_surfaces[ucDevCnt].name);
                    if(HdiStatus !=OK)
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Failed to open Surface device %u",ucDevCnt);
                        continue;
                    }
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Surface no %d  VIDEO SURFACE! index :%d",SurfaceIndex ,ucDevCnt);
                    ++SurfaceIndex;
                  }
            }
            else
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/         
            {    
        sprintf(g_SHIM_surfaces[ucDevCnt].name, "%s%u", SURFACE_DEVICE_X, ucDevCnt);

        HdiStatus = SHIM_SURFACE_Device_Open(ucDevCnt,g_SHIM_surfaces[ucDevCnt].name);
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Failed to open Surface device %u",ucDevCnt);
            continue;
        }

        HdiStatus = SHIM_SURFACE_GetCapability(ucDevCnt,&SurfaceIndex);
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Failed to get Surface capabilities for surface no:%u",ucDevCnt);
            
            HdiStatus=NOT_OK;
            break;
                }
        }
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"[%d] video surfaces found, MAX[%d]",SurfaceIndex, SHIM_MAX_NUM_OF_SURFACE);

    if(HdiStatus == NOT_OK
      && SurfaceIndex < SHIM_MAX_NUM_OF_SURFACE)
    {   
    	VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,SHIM_LOG_WARNING,"[%d] video surfaces found instead MAX[%d]",SurfaceIndex, SHIM_MAX_NUM_OF_SURFACE);   
    }
    else
    {
    	VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"MAX[%d] video surfaces found",SHIM_MAX_NUM_OF_SURFACE);
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT,"Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_SURFACE_DeInit
 * Description :  This routine release all the resources of Surface device instances
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_SURFACE_DeInit(void)
{
    HDI_STATUS HdiStatus =OK;
    uint8_t ucDevCnt;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"");

    /*Surface should be unmapped if it is in mapped state
     which will be done in the osd and decoder module*/
    for (ucDevCnt = 0; ucDevCnt < MAX_NUM_SURFACES; ucDevCnt++)
    {
        HdiStatus = SHIM_SURFACE_Device_Close(ucDevCnt);

        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Failed to close Surface Device :%u",ucDevCnt);
            continue;
        }
    }
    if(HdiStatus == OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Released Surface Device successfully");
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT,"Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  VoSurfaceGetSurfaceNumber
 * Description :  This routine will open the surface device and Caller has to ensure that surface device is supported
 * Inputs      :  surfaceType    -> Type of surface (Video, IFarame or Graphics)
 *                Index          -> Surface user Identifier
 *                pSurfaceNumber -> pointer to hold the Surface device number which matches the input parameters
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoSurfaceGetSurfaceNumber( VoSurfaceType surfaceType,uint8_t Index,uint8_t *pSurfaceNumber)
{
    HDI_STATUS HdiStatus = NOT_OK;
    int i,count;


    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"surfaceType=%d, index=%u", surfaceType, Index);

    /*Each video surface will ve associated with the one decoder */
    for(i = 0; i < MAX_NUM_SURFACES; i++)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"g_SHIM_surfaces[%d].type=%u, g_SHIM_surfaces[%d].index=%u", i, g_SHIM_surfaces[i].type, i, g_SHIM_surfaces[i].index);


        if((g_SHIM_surfaces[i].type == surfaceType) && (g_SHIM_surfaces[i].index == Index))
        {
            *pSurfaceNumber = i;
            HdiStatus = OK;
            break;
        }
           /*Need to test the below code with CDI Issue21 before using this*/        
#if 0        
       if (!(g_SHIM_surfaces[i].functionalityMask &  SURFACE_FEATURE_RESTRICTED_SOURCE_CONNECTIONS))
       {
        if((g_SHIM_surfaces[i].type == surfaceType) && (g_SHIM_surfaces[i].index == Index))
        {
            *pSurfaceNumber = i;
            HdiStatus = OK;
            break;
        }
    }
        else
        {
              VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"SURFACE_FEATURE_RESTRICTED_SOURCE_CONNECTIONS is enabled looking in surface[%d]",i);
              if((g_SHIM_surfaces[i].type == surfaceType) && (g_SHIM_surfaces[i].currentsource == Index))
              {
                  *pSurfaceNumber = i;
                  HdiStatus = OK;
                  break;
              }
              else if ((g_SHIM_surfaces[i].type == surfaceType) && (g_SHIM_surfaces[i].currentsource == -1 ))
              {
                     for(count = 0;count <g_SHIM_surfaces[i].numofsourceconnections; ++count)    
                     {
                        /*Capability matches*/
                        if ( (strcmp(g_SHIM_surfaces[i].sourcenames[count],gVideoDecoder[Index].devName) == 0))
                        {
                           g_SHIM_surfaces[i].currentsource = Index;
                           *pSurfaceNumber = i;
                            HdiStatus = OK;                           
                            break;
                        }
                     }
              }              
              else
              {
                  VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"This video surface [%d] is already used try for next surface",i);                  
              }
        } 
#endif        
    }

    /*Below code is for monitoring caps only till we test CDI Issue 21 drivers*/
    if (g_SHIM_surfaces[i].functionalityMask &  SURFACE_FEATURE_RESTRICTED_SOURCE_CONNECTIONS)	
    {
	for(count = 0;count <g_SHIM_surfaces[i].numofsourceconnections; ++count)    
	{
		 /*Capability matches*/
		 if ( (strcmp(g_SHIM_surfaces[i].sourcenames[count],gVideoDecoder[Index].devName) == 0))
		 {	 
		     break;
		 }
	}

	/*If there is no capability match for the surface and corresponding video decoder assigned*/	
	if (count == g_SHIM_surfaces[i].numofsourceconnections)
	{
          VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"The surface[%d] does not have this video decoder[%d] matching",i,Index);
	}
    }
       

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u surface no:%d",HdiStatus, *pSurfaceNumber);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  VoSurfaceGetInfo
 * Description :  This routine gets the surface capabilities information from the respective surface data structure
 * Inputs      :  surfaceNumber -> Surface device identifier
 *                pPixelFormats -> pointer to hold surface supported pixel Formats
 *                pClutFormats  -> pointer to hold surface supported CLUT Formats
 *                pMaxDimension -> pointer to hold surface supported Max. Dimensions
 *      pReadWrite    -> pointer to hold Read/Write Access Capabilities Information
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoSurfaceGetInfo( uint8_t surfaceNumber,
      uint32_t *pPixelFormats,
      uint32_t *pClutFormats,
      Dimension *pMaxDimension,
      bool *pReadWrite
      )
{
    HDI_STATUS HdiStatus = OK;
    uint32_t    functionalityMask = 0;
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"For surface num=%d",surfaceNumber);

    if(surfaceNumber < MAX_NUM_SURFACES)
    {

        if (g_SHIM_surfaces[surfaceNumber].caps.version == SURFACE_CAP_V1)
        {
            *pPixelFormats = ((SurfaceCapsV1*)(g_SHIM_surfaces[surfaceNumber].caps.capability))->pixelFormats;
            *pClutFormats = ((SurfaceCapsV1*)(g_SHIM_surfaces[surfaceNumber].caps.capability))->clutFormats;
            functionalityMask = ((SurfaceCapsV1*)(g_SHIM_surfaces[surfaceNumber].caps.capability))->functionalityMask;
        }
        else if (g_SHIM_surfaces[surfaceNumber].caps.version == SURFACE_CAP_V2)
        {
            *pPixelFormats = ((SurfaceCapsV2*)(g_SHIM_surfaces[surfaceNumber].caps.capability))->pixelFormats;
            *pClutFormats = ((SurfaceCapsV2*)(g_SHIM_surfaces[surfaceNumber].caps.capability))->clutFormats;
            functionalityMask = ((SurfaceCapsV2*)(g_SHIM_surfaces[surfaceNumber].caps.capability))->functionalityMask;
        }
        /*surface diamension is actually blender diamension that will be aquired by separate
        routine*/
        if(functionalityMask & (SURFACE_FEATURE_READ_ACCESS | SURFACE_FEATURE_WRITE_ACCESS))
        {
            /* Need to revisit to pass Read and write Access */
            *pReadWrite = true;
        }
        else
        {
            *pReadWrite = false;
        }
    }
    else
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Surface %u is not valid", surfaceNumber);
        HdiStatus = NOT_OK;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  VoSurfaceSetConfig
 * Description :  This routine configure the specified surface with the configuration provided
 * Inputs      :  surface_no       -> Surface device Identifier
 *                pSurfaceConfig   -> pointer the Surface configuration to be applied
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoSurfaceSetConfig( uint8_t surfaceNumber,
      SurfaceConfiguration *pSurfaceConfig
      )
{
    HDI_STATUS HdiStatus = OK;
    int rv;
    UBYTE os_err;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY," For surface no=%d",surfaceNumber);

    do
    {
        if(surfaceNumber < MAX_NUM_SURFACES)
        {
            OSSemPend(g_SHIM_surfaces[surfaceNumber].surface_sem,OS_NO_TIMEOUT,&os_err);
            if(os_err!=OS_NO_ERR)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Failed to acquire semaphore for surface no %d",surfaceNumber);
                HdiStatus=NOT_OK;
                break;
            }

            memcpy(&g_SHIM_surfaces[surfaceNumber].config ,pSurfaceConfig,sizeof(SurfaceConfiguration));
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Surface pixelFormat      = %u",g_SHIM_surfaces[surfaceNumber].config.pixelFormat);
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Surface clutFormat       = %u", g_SHIM_surfaces[surfaceNumber].config.clutFormat);
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Surface dimension width  = %u",g_SHIM_surfaces[surfaceNumber].config.dimension.width);
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Surface dimension height = %u", g_SHIM_surfaces[surfaceNumber].config.dimension.height);

            rv = VIDEOOUT_SURFACE_IOCTL (g_SHIM_surfaces[surfaceNumber].fd, SURFACE_CONFIGURE, &g_SHIM_surfaces[surfaceNumber].config);
            if(rv < 0)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"SURFACE_CONFIGURE ioctl failed, Error message :%s (error no = %d)", strerror(errno),errno);
                HdiStatus = NOT_OK;
            }
            else
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Set the surface config successfully");
                g_SHIM_surfaces[surfaceNumber].surface_state=SURFACE_CONFIGURED;
            }
            OSSemPost(g_SHIM_surfaces[surfaceNumber].surface_sem);
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Surface %u is not valid", surfaceNumber);
            HdiStatus = NOT_OK;
        }
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  VoGetViewPortIds
 * Description :  This routine retrieve supported viewport information for the specified surface device
 * Inputs      :  viewport     -> pointer to hold the viewports
 *                surface      -> surface identifier
 *                numviewports -> pointer to hold the max. no. of viewports supported by the specified surface
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoGetViewPortIds( int *viewport,
      int surface,
      int *numviewports
      )
{
    HDI_STATUS HdiStatus=OK;
    int i;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"For surface %d",surface);
    if(surface>=MAX_NUM_SURFACES)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"parameter error");
        HdiStatus=NOT_OK;
    }
    else
    {
        for(i=0;i<g_SHIM_surfaces[surface].num_viewport;++i)
        {
            viewport[i]=g_SHIM_surfaces[surface].viewport[i];
        }
        *numviewports=g_SHIM_surfaces[surface].num_viewport;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  VoSurfaceAttachDecoder
 * Description :  This routine Attach surface to the specified decoder to present the decoder output on surface
 * Inputs      :  surfaceNumber   -> Surface Identifier
 *                pDecoderDevice  -> pointer to the structure, which has the decoder information
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoSurfaceAttachDecoder( uint8_t surfaceNumber,
      DeviceName *pDecoderDevice
      )
{
    HDI_STATUS HdiStatus = OK;
    int rv;
    UBYTE os_err;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"");

    if(surfaceNumber <MAX_NUM_SURFACES)
    {

        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"SURFACE_ATTACH_DECODER surface num %d, decoder %s", surfaceNumber, pDecoderDevice->name);
        OSSemPend(g_SHIM_surfaces[surfaceNumber].surface_sem,OS_NO_TIMEOUT,&os_err);
        if(os_err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Failed to acquire semaphore for surface no %d****",surfaceNumber);
            HdiStatus=NOT_OK;
        }
        else
        {
            rv = VIDEOOUT_SURFACE_IOCTL (g_SHIM_surfaces[surfaceNumber].fd, SURFACE_ATTACH_DECODER, pDecoderDevice);
            if(rv < 0)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"SURFACE_ATTACH_DECODER ioctl failed, rv = %d, :Error message :%s (error no = %d)", rv,strerror(errno),errno);
                HdiStatus = NOT_OK;
            }
            else
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Attached the decoder successfully");
            }
            OSSemPost(g_SHIM_surfaces[surfaceNumber].surface_sem);
        }
    }
    else
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Surface %u is not valid", surfaceNumber);
        HdiStatus = NOT_OK;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  VoSurfaceGetWindowAlignment
 * Description :  This routine will retrieve the input and output window alignment requirements
 *           for specified pixel format of surface device
 * Inputs      :  surfaceNum   -> Surface identifier
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoSurfaceGetWindowAlignment(int surfaceNum)
{
    HDI_STATUS HdiStatus = 0;
    int rv;
    UBYTE os_err;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"For surface_no %d",surfaceNum);

    if(surfaceNum >=MAX_NUM_SURFACES)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Invalid surface number");
        HdiStatus=PARAMETER_ERROR;
    }
    else
    {
        OSSemPend(g_SHIM_surfaces[surfaceNum].surface_sem,OS_NO_TIMEOUT,&os_err);
        if(os_err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Failed to acquire sema4 for surface no %d",surfaceNum);
            HdiStatus=NOT_OK;
        }
        else
        {
            g_SHIM_surfaces[surfaceNum].alignment.pixelFormat = g_SHIM_surfaces[surfaceNum].config.pixelFormat;
            rv = VIDEOOUT_SURFACE_IOCTL (g_SHIM_surfaces[surfaceNum].fd, SURFACE_GET_WINDOW_ALIGNMENT, &g_SHIM_surfaces[surfaceNum].alignment);
            if(rv < 0)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"SURFACE_GET_WINDOW_ALIGNMENT ioctl failed, rv = %d,  :Error message :%s (error no = %d)", rv,strerror(errno),errno);
                HdiStatus = NOT_OK;
            }
            else
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Surface Alignment = {  pixelFormats=%#x,  inputHorizontal=%u,  "
                      "inputVertical=%u,  outputHorizontal=%u\n, outputVertical=%u\n  }",
                      g_SHIM_surfaces[surfaceNum].alignment.pixelFormat,
                      g_SHIM_surfaces[surfaceNum].alignment.inputHorizontal,
                      g_SHIM_surfaces[surfaceNum].alignment.inputVertical,
                      g_SHIM_surfaces[surfaceNum].alignment.outputHorizontal,
                      g_SHIM_surfaces[surfaceNum].alignment.outputVertical);
            }
            OSSemPost(g_SHIM_surfaces[surfaceNum].surface_sem);
        }
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  VoGetViewportIdToAttachSurface
 * Description :  This routine retrieve supported viewport information for the specified surface device
 * Inputs      :  decoder      -> [in] decoder number, to identify MAIN or PIP
 *                  blender     -> [in] blender identifier HD/SD
 *                viewportId -> [out] viewport Id as output based on given parameters
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoGetViewportIdToAttachSurface(int decoder, int blender, int *viewportId)
{
	HDI_STATUS HdiStatus=OK;
	int viewport_idx, tmp_viewport_idx, surface;

	*viewportId = SHIM_VIEWPORT_LEVEL_INVALID;
	surface = gVideoDecoder[decoder].videoSurfaceNumber;

	VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"For dec[%u] blender[%u] surface[%u] num_viewport[%d]",
        				decoder, blender, surface, g_SHIM_surfaces[surface].num_viewport);
    
	for (viewport_idx=0; viewport_idx<g_SHIM_surfaces[surface].num_viewport;++viewport_idx)
	{
		tmp_viewport_idx = g_SHIM_surfaces[surface].viewport[viewport_idx];
        
		VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"[%d]: viewport[%d] blender[%u] is_used[%u] isPrimary[%u] isPrimary-video[%u]",
        		viewport_idx, tmp_viewport_idx, g_SHIM_viewports[tmp_viewport_idx].blender[0],  
        		g_SHIM_viewports[tmp_viewport_idx].is_used,g_SHIM_viewports[tmp_viewport_idx].is_primary,
        		gVideoDecoder[decoder].isPrimaryVideo);
    
		if ( g_SHIM_viewports[tmp_viewport_idx].is_used == FALSE
			&& g_SHIM_viewports[tmp_viewport_idx].blender[0] == blender)
		{
			*viewportId = tmp_viewport_idx; 
			break;
		}
	}    

	VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT,"viewportId=%u",*viewportId);
	return HdiStatus;
}


HDI_STATUS VoGetViewportIdWithPrimaryStatus(int decoder, int blender, int *viewportId)
{
	HDI_STATUS HdiStatus=OK;
	int viewport_idx, tmp_viewport_idx, surface;
	uint8_t isViewportFound = FALSE; 

	*viewportId = SHIM_VIEWPORT_LEVEL_INVALID;
	surface = gVideoDecoder[decoder].videoSurfaceNumber;

	VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"For dec[%u] blender[%u] surface[%u] num_viewport[%d]",
        				decoder, blender, surface, g_SHIM_surfaces[surface].num_viewport);
    
	for (viewport_idx=0; viewport_idx<g_SHIM_surfaces[surface].num_viewport;++viewport_idx)
	{
		tmp_viewport_idx = g_SHIM_surfaces[surface].viewport[viewport_idx];
        
		VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"[%d]: viewport[%d] blender[%u] is_used[%u] isPrimary[%u] is_degraded[%d] isPrimary-video[%u]",
        		viewport_idx, tmp_viewport_idx, g_SHIM_viewports[tmp_viewport_idx].blender[0],  
        		g_SHIM_viewports[tmp_viewport_idx].is_used,g_SHIM_viewports[tmp_viewport_idx].is_primary,
        		g_SHIM_viewports[tmp_viewport_idx].is_degraded,
        		gVideoDecoder[decoder].isPrimaryVideo);
    
		if ( g_SHIM_viewports[tmp_viewport_idx].is_primary == gVideoDecoder[decoder].isPrimaryVideo /* requested primary status */
			&& g_SHIM_viewports[tmp_viewport_idx].blender[0] == blender)
		{
			if (	(g_SHIM_viewports[tmp_viewport_idx].is_primary == TRUE 
					&& g_SHIM_viewports[tmp_viewport_idx].is_degraded == FALSE) /* for primary */
				|| (g_SHIM_viewports[tmp_viewport_idx].is_primary == FALSE) /* for secondary */
				)
			{
				*viewportId = tmp_viewport_idx; 
				isViewportFound = TRUE;	
				break;
			}
			else
			{
				VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"[%d]: viewport[%d] isPrimary[%u] is_degraded[%d] isPrimary-video[%u]",
		        		viewport_idx, tmp_viewport_idx, 
		        		g_SHIM_viewports[tmp_viewport_idx].is_primary,
		        		g_SHIM_viewports[tmp_viewport_idx].is_degraded,
		        		gVideoDecoder[decoder].isPrimaryVideo);
			}
		}
	}   

	if(isViewportFound == FALSE)
	{
		HdiStatus = NOT_OK;
		VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,SHIM_LOG_WARNING,"viewport not found!");
	}

	VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT,"viewportId=%u",*viewportId);
	return HdiStatus;
}



/******************************************************************************
 * Function    :  VoGetAttachedViewportIdToSwap
 * Description :  This routine retrieve supported viewport information for the specified surface device
 * Inputs      :  decoder      -> [in] decoder number, to identify MAIN or PIP
 *                  blender     -> [in] blender identifier HD/SD
 *					surface -> [in] surface number which is not connected to the  	
 *                viewportId -> [out] viewport Id as output based on given parameters
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoGetAttachedViewportIdToSwap(int decoder, int blender, int surface, int *viewportId, int *viewportIndex)
{
	HDI_STATUS HdiStatus=OK;
	int viewport_idx, tmp_viewport_idx;

	*viewportId = SHIM_VIEWPORT_LEVEL_INVALID;

	VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,SHIM_LOG_INTERNAL_ENTRY,
		"For decoder[%u] surface[%u] blender[%u] num_attachedViewport[%d]",
        				decoder, surface, blender, g_SHIM_surfaces[surface].num_attachedViewport);
    
	for (viewport_idx=0; viewport_idx<g_SHIM_surfaces[surface].num_attachedViewport;++viewport_idx)
	{
		if (g_SHIM_surfaces[surface].attachedViewport[viewport_idx] == VO_VIEWPORT_ILLEGAL)
              {
			VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,SHIM_LOG_ERROR,"[%d]: viewport[%d] surface[%d] is_used[%u] isPrimary[%u]",
	        		viewport_idx, surface, g_SHIM_viewports[viewport_idx].is_used, 
	        		g_SHIM_viewports[viewport_idx].is_primary);

              	continue;
              }
        
		tmp_viewport_idx = g_SHIM_surfaces[surface].attachedViewport[viewport_idx];
        
		VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,SHIM_LOG_DEBUG_HIGH,"[%d]: blender[%d] viewport[%d] is_used[%u] isPrimary[%u] isPrimary-video[%d]",
        		viewport_idx, g_SHIM_viewports[tmp_viewport_idx].blender[0], tmp_viewport_idx, 
        		g_SHIM_viewports[tmp_viewport_idx].is_used, 
        		g_SHIM_viewports[tmp_viewport_idx].is_primary,
        		gVideoDecoder[decoder].isPrimaryVideo);
    
		if ( g_SHIM_viewports[tmp_viewport_idx].is_used == TRUE
			&& g_SHIM_viewports[tmp_viewport_idx].blender[0] == blender
			&& g_SHIM_viewports[tmp_viewport_idx].connected_surface_id == surface)
		{
			*viewportId = tmp_viewport_idx; 
			*viewportIndex = viewport_idx;
			break;
		}
	}    

	VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,SHIM_LOG_INTERNAL_EXIT,"For decoder[%d] surface[%d]=>  viewportId=%d",decoder, surface,*viewportId);
	return HdiStatus;
}


/******************************************************************************
 * Function    :  VoGetAttachedViewportIdFromSurface
 * Description :  This routine retrieve supported viewport information for the specified surface device
 * Inputs      :  decoder      -> [in] decoder number, to identify MAIN or PIP
 *                  blender     -> [in] blender identifier HD/SD
 *                viewportId -> [out] viewport Id as output based on given parameters
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoGetAttachedViewportIdFromSurface(int decoder, int blender, int *viewportId)
{
	HDI_STATUS HdiStatus=OK;
	int viewport_idx, tmp_viewport_idx, surface;

	*viewportId = SHIM_VIEWPORT_LEVEL_INVALID;
	surface = gVideoDecoder[decoder].videoSurfaceNumber;

	VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,SHIM_LOG_INTERNAL_ENTRY,"For decoder[%u] blender[%u] surface[%u], num_attachedViewport[%d]",
        				decoder, blender, surface, g_SHIM_surfaces[surface].num_attachedViewport);
    
	for (viewport_idx=0; viewport_idx<g_SHIM_surfaces[surface].num_attachedViewport;++viewport_idx)
	{
		tmp_viewport_idx = g_SHIM_surfaces[surface].attachedViewport[viewport_idx];
        
		VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,SHIM_LOG_DEBUG_HIGH,"[%d]: viewport[%d] blender[%d] is_used[%u] isPrimary[%u] isPrimary-video[%d]",
        		viewport_idx, tmp_viewport_idx, g_SHIM_viewports[tmp_viewport_idx].blender[0], 
        		g_SHIM_viewports[tmp_viewport_idx].is_used, 
        		g_SHIM_viewports[tmp_viewport_idx].is_primary,
        		gVideoDecoder[decoder].isPrimaryVideo);
    
		if ( g_SHIM_viewports[tmp_viewport_idx].is_used == TRUE
			&& g_SHIM_viewports[tmp_viewport_idx].blender[0] == blender)
		{
			*viewportId = tmp_viewport_idx; 
			break;
		}
	}    

	VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,SHIM_LOG_INTERNAL_EXIT,"viewportId=%u",*viewportId);
	return HdiStatus;
}

#ifdef SURFACE_NOT_USED /* MSRAM */
/******************************************************************************
 * Function    :  VoSurfaceGetfd
 * Description :  This routine used to get file descriptor of the surface device
 * Inputs      :  surface_no  -> surface identifier
 *                fd          -> ponter to hold surface device file descriptor
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoSurfaceGetfd( uint8_t surface_no,
      uint8_t *fd
      )
{
    HDI_STATUS HdiStatus = NOT_OK;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"");

    if(g_SHIM_surfaces[surface_no].fd != -1)
    {
        *fd = g_SHIM_surfaces[surface_no].fd;
        HdiStatus = OK;
    }
    else
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Invalid Surfacefile descriptor");
        *fd = g_SHIM_surfaces[surface_no].fd;
        HdiStatus = NOT_OK;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;

}

/******************************************************************************
 * Function    :  VoSurfaceMmap
 * Description :  This routine will create memory mapping area for surface memory
 *                pSurfaceBaseAddr    -> pointer to hold the base address memory maapped area of surface
 *                pSurfaceMmappedSize -> size of the memory maapped area of surface
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoSurfaceMmap( uint8_t surfaceNumber,
      void **pSurfaceBaseAddr,
      uint32_t *pSurfaceMmappedSize
      )
{
    HDI_STATUS HdiStatus = OK;
    int surfaceSize = 0;
    UBYTE os_err;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY," For surface no=%d",surfaceNumber);

    if(surfaceNumber <MAX_NUM_SURFACES)
    {
        /* TODO: Work ths out based on the scanline info */
        OSSemPend(g_SHIM_surfaces[surfaceNumber].surface_sem,OS_NO_TIMEOUT,&os_err);
        if(os_err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Failed to acquire semaphore for surface no %d",surfaceNumber);
            HdiStatus=NOT_OK;
        }
        else
        {
            surfaceSize = (g_SHIM_surfaces[surfaceNumber].config.dimension.width *
            g_SHIM_surfaces[surfaceNumber].config.dimension.height);
            switch(g_SHIM_surfaces[surfaceNumber].config.pixelFormat)
            {
                case PIXEL_FORMAT_CLUT8:
                   surfaceSize *= sizeof(uint8_t);
                   break;
                case PIXEL_FORMAT_ARGB32_PACKED:
                   surfaceSize *= (sizeof(uint32_t));
                   break;
                default:
                   VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Unsupported pixel format %u", g_SHIM_surfaces[surfaceNumber].config.pixelFormat);
                   HdiStatus = NOT_OK;
                   break;
            }

            if((surfaceSize != 0) && (HdiStatus == OK))
            {
                /* We need to mmap() enough to cover the OSD ON-SCREEN Area */
                *pSurfaceBaseAddr = mmap(NULL, surfaceSize,
                      PROT_READ | PROT_WRITE,
                      MAP_SHARED,
                      g_SHIM_surfaces[surfaceNumber].fd, 0);

                if((*pSurfaceBaseAddr == MAP_FAILED) || (*pSurfaceBaseAddr == NULL))
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"mmap() failed :Error message :%s (error no = %d)",strerror(errno),errno);
                    HdiStatus = NOT_OK;
                }
                else
                {
                    *pSurfaceMmappedSize = surfaceSize;
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Surface Mapped for *pSurfaceBaseAddr=%p, surfaceSize=%#x",
                        *pSurfaceBaseAddr, surfaceSize);
                }
            }
            OSSemPost(g_SHIM_surfaces[surfaceNumber].surface_sem);
        }
    }
    else
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Surface %u is not valid", surfaceNumber);
        HdiStatus = NOT_OK;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  VoSurfaceGetScanlineInfo
 * Description :  This routine will retrieve scanline information of the configured surface device
 * Inputs      :  surfaceNumber   -> surface identifier
 *                pScanlineInfo   -> pointer to the structure, which contains surface scanline information
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoSurfaceGetScanlineInfo( uint8_t surfaceNumber,
      SurfaceScanlineInformation *pScanlineInfo
      )
{
    HDI_STATUS HdiStatus = OK;
    int rv;
    UBYTE os_err;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"");

    if(surfaceNumber < MAX_NUM_SURFACES)
    {
        OSSemPend(g_SHIM_surfaces[surfaceNumber].surface_sem,OS_NO_TIMEOUT,&os_err);
        if(os_err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"**** Failed to acquire semaphore for surface no %d****",surfaceNumber);
            HdiStatus=NOT_OK;
        }
        else
        {
            rv = VIDEOOUT_SURFACE_IOCTL(g_SHIM_surfaces[surfaceNumber].fd, SURFACE_GET_SCANLINE_INFO, pScanlineInfo);
            if(rv < 0)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR," SURFACE_GET_SCANLINE_INFO failed :Error message :%s (error no = %d)", strerror(errno),errno);
                HdiStatus = NOT_OK;
            }
            OSSemPost(g_SHIM_surfaces[surfaceNumber].surface_sem);
        }
    }
    else
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Surface %u is not valid", surfaceNumber);
        HdiStatus = NOT_OK;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  VoSurfaceWriteData
 * Description :  This routine will write the Data buffer to the surface
 * Inputs      :  surfaceNumber   -> surface identifier
 *                pData           -> pointer to Data buffer to be written
 *                dataLen         -> Length of Data buffer to be written
 *                offset          -> identifier to specify the start location of the Data buffer
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoSurfaceWriteData( uint8_t surfaceNumber,
      const void *pData,
      uint32_t dataLen,
      uint32_t offset
      )
{
    HDI_STATUS HdiStatus = OK;
    int rv=-1;
    UBYTE os_err;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"");

    if(surfaceNumber < MAX_NUM_SURFACES)
    {
        OSSemPend(g_SHIM_surfaces[surfaceNumber].surface_sem,OS_NO_TIMEOUT,&os_err);
        if(os_err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Failed to acquire semaphore for surface no %d",surfaceNumber);
            HdiStatus=NOT_OK;
        }
        else
        {
            rv = lseek(g_SHIM_surfaces[surfaceNumber].fd, (off_t)offset, SEEK_SET);
            if(rv == -1)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR," lseek failed :Error message :%s (error no = %d)",strerror(errno),errno);
                HdiStatus = NOT_OK;
            }
            else
            {
                rv = write(g_SHIM_surfaces[surfaceNumber].fd, pData, dataLen);
                if(rv !=dataLen)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"write failed :Error message :%s (error no = %d)",strerror(errno),errno);
                    HdiStatus = NOT_OK;
                }
            }
            OSSemPost(g_SHIM_surfaces[surfaceNumber].surface_sem);
        }
    }
    else
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Surface %u is not valid", surfaceNumber);
        HdiStatus = NOT_OK;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}
/******************************************************************************
 * Function    :  VoSurfaceSetCLUT
 * Description :  This routine used to set one or more surface CLUT entires
 * Inputs      :  surfaceNumber   -> surface identifier
 *                pSurfaceClut    -> pointer to surface CLUT entries
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoSurfaceSetCLUT( uint8_t surfaceNumber,
      SurfaceCLUT *pSurfaceClut
      )
{
    HDI_STATUS HdiStatus = OK;
    int rv;
    UBYTE os_err;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_ENTRY,"");

    if(surfaceNumber < MAX_NUM_SURFACES)
    {
        OSSemPend(g_SHIM_surfaces[surfaceNumber].surface_sem,OS_NO_TIMEOUT,&os_err);
        if(os_err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Failed to acquire semaphore for surface no %d",surfaceNumber);
            HdiStatus=NOT_OK;
        }
        else
        {
            rv = VIDEOOUT_SURFACE_IOCTL (g_SHIM_surfaces[surfaceNumber].fd, SURFACE_SET_CLUT, pSurfaceClut);
            if(rv < 0)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"SURFACE_SET_CLUT ioctl failed, Error message :%s (error no = %d)", strerror(errno),errno);
                HdiStatus = NOT_OK;
            }
            else
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_DEBUG_MSG,"Set the surface clut successfully");
            }
            OSSemPost(g_SHIM_surfaces[surfaceNumber].surface_sem);
        }
    }
   else
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_ERROR,"Surface %u is not valid", surfaceNumber);
        HdiStatus = NOT_OK;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}
#endif /* SURFACE_NOT_USED */

/******************************************************************************
 * Function:      SHIM_SURFACE_proc_read_handler
 * Inputs:         buffer into which the Surface device details have to be copied
 * Ouputs:        None
 * Returns:       None
 * Description:  This is the registered handler with the proc interface provided in SHIM for Surface device.
 *                    This would be invoked when the user is interested in the state of the Surface device.
 ******************************************************************************/
void SHIM_SURFACE_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist)
{
    int i,buf_len=0;

    for (i=0;i<MAX_NUM_SURFACES;i++)
    {

        buf_len += sprintf(buf+buf_len,"Surface Device: %d \r\n",i);
        buf_len += sprintf(buf+buf_len,"\t State: %d \r\n",g_SHIM_surfaces[i].surface_state);
        buf_len += sprintf(buf+buf_len,"\t Type: %d \r\n",g_SHIM_surfaces[i].type);

        /* Revisit for Capabilities, Configuration and other */

    }
    return;
}

#endif /* SHIM_SURFACE_SUPPORT */
