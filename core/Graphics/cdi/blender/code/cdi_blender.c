/* ******************************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*  
*  File Name       : cdi_blender.c
*  Description     : It contains blender functions
*  Author          : janakiramr@nds.com
*  Module/Component: Graphics
*  Date            : 20-01-2012
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author: janakiramr@nds.com    $$Date: 30-01-2012    $
*
********************************************************************************************** */
#include <sys/types.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <surface.h>
#include <common.h>	/*Required for real function*/
#include <errno.h>	/*Required for real function*/
#include <blitter.h>
#include <stdio.h>
#include <fcntl.h>
#include <blender.h>
#include <ucos.h> /* basic types, ULONG etc.. */

#include "davinciapi.h" /* Graphics Error codes */
#include "davincidebug.h"
#include "cdi_config.h"
#include "cdi.h"
#include "dal_init.h"
#include "dal_surface.h"
#include "cdi_surface.h"
#include "cdi_viewport.h"
#include "cdi_blender.h"

static BOOLEAN f_SDBlenderAvailable = FALSE;
static BOOLEAN f_HDBlenderAvailable = FALSE;

static int32_t cdiblender_GetInfo(int fd, BlenderInfo *blender);
static int32_t populateViewportConnections(int fd, BlenderInfo *blender);
static int32_t cdiblender_GetInfoVersionNotSupported(int fd, BlenderInfo *blender);

static int32_t populateViewportConnections(int fd, BlenderInfo *blender)
{
    BlenderViewportZlistPositions viewportZlist[MAX_NUM_VIEWPORTS] = {{0}}; 
    int i = 0;
    int32_t status = ERR_DAVINCI_OK;
    status = IOCTL(fd, BLENDER_GET_VIEWPORT_ZLIST_POSITIONS, &viewportZlist[0]);

    if (status != 0)
    {
        DBG((CVR_MJR, MOD_DAL, "Failed: status:%d", status));
        return ERR_DAVINCI_FAILED;
    }
    
    for (i = 0; i < blender->numViewportConnections && i < MAX_NUM_VIEWPORTS; i++)
    {
        DBG((CVR_MJR, MOD_DAL, "Blender Viewport List[%d]: viewport:%d, zlistPosition: 0x%x",i, viewportZlist[i].viewportId, viewportZlist[i].zlistPositions));
        blender->viewportConnectionID[i] = viewportZlist[i].viewportId;
    }
    return ERR_DAVINCI_OK;
}

#ifdef BLENDER_CAP_V1
static int32_t cdiblender_GetInfoV1(int32_t fd, BlenderInfo *blender);
static int32_t cdiblender_GetInfoV1(int32_t fd, BlenderInfo *blender)
{
    BlenderCapsV1 caps = {{0}};
    BlenderCapsEx blenderCapsEx = {0};
    int32_t cdiErr = 0;
    
    blenderCapsEx.version = BLENDER_CAP_V1;
    blenderCapsEx.capabilitySize = sizeof(caps);
    blenderCapsEx.capability = &caps;

    cdiErr = IOCTL(fd, BLENDER_GET_CAPS_EX, &blenderCapsEx);
    if(cdiErr == CDI_INVALID)
    {
        DBG((CVR_ERR, MOD_DAL, "ERROR: BLENDER_GET_CAPS_EX failed for  fd:%d",fd));
        return ERR_DAVINCI_FAILED;
    }
    
    blender->fd = fd; 
    blender->width = caps.canvasDimensionsMax.width;
    blender->height = caps.canvasDimensionsMax.height;
    blender->numViewportConnections = caps.numViewports;
    populateViewportConnections(fd, blender);
    DBG((CVR_MJR, MOD_DAL, "Blender fd:%d  (supports %d viewports) caps, w:%d, h:%d ",fd, caps.numViewports, blender->width, blender->height));

    return ERR_DAVINCI_OK;  
}
#endif

#ifdef BLENDER_CAP_V2
static int32_t cdiblender_GetInfoV2(int32_t fd, BlenderInfo *blender);
static int32_t cdiblender_GetInfoV2(int32_t fd, BlenderInfo *blender)
{
    BlenderViewportZlistPositions viewportZlist[MAX_NUM_VIEWPORTS] = {0}; 
    BlenderCapsV2 caps = {0};
    BlenderCapsEx blenderCapsEx = {0};
    int32_t cdiErr = 0;

    blenderCapsEx.version = BLENDER_CAP_V2;
    blenderCapsEx.capabilitySize = sizeof(caps);
    blenderCapsEx.capability = &caps;

    cdiErr = IOCTL(fd, BLENDER_GET_CAPS_EX, &blenderCapsEx);
    if(cdiErr == CDI_INVALID)
    {
        DBG((CVR_ERR, MOD_DAL, "ERROR: BLENDER_GET_CAPS_EX failed for  fd:%d",fd));
        return ERR_DAVINCI_FAILED;
    }

    blender->fd = fd; 
    blender->width  = caps.canvasDimensionsMax.width;
    blender->height = caps.canvasDimensionsMax.height;
    blender->numViewportConnections = caps.numViewports;
    populateViewportConnections(fd, blender);
    DBG((CVR_MJR, MOD_DAL, "Blender fd:%d  (supports %d viewports) caps, w:%d, h:%d ",fd, blender->numViewportConnections, blender->width, blender->height));

    return ERR_DAVINCI_OK;  
}
#endif

static int32_t cdiblender_GetInfoVersionNotSupported(int fd, BlenderInfo *blender)
{
    DBG((CVR_ERR, MOD_DAL, ">> Unsupported blender version. Returning ERR_DAVINCI_NOT_SUPPORTED"));
    return ERR_DAVINCI_NOT_SUPPORTED;
}

static int32_t cdiblender_GetInfo(int fd, BlenderInfo *blender)
{
    int32_t retval = ERR_DAVINCI_OK;
    int cdiErr = 0;
    uint32_t version = 0;
    int32_t (* cdiblender_GetInfoVx)(int fd_, BlenderInfo *blender_);
    
    DBG((CVR_MJR, MOD_DAL, ">>fd:%d",fd));
    
    cdiErr = IOCTL(fd,BLENDER_GET_CAPS_EX_VERSIONS,&version);
    DBG((CVR_MJR, MOD_DAL, " Blender fd:%d supports capablity version=%d",fd,version));
    if(cdiErr != 0)
    {
        DBG((CVR_ERR, MOD_DAL, "ERROR: BLENDER_GET_CAPS_EX_VERSIONS failed for fd %d",fd));
        return ERR_DAVINCI_FAILED;
    }

    switch (version)
    {
#ifdef BLENDER_CAP_V1
        case BLENDER_CAP_V1:
            cdiblender_GetInfoVx = cdiblender_GetInfoV1;
            break;
#endif

#ifdef BLENDER_CAP_V2
        case BLENDER_CAP_V2:
            cdiblender_GetInfoVx = cdiblender_GetInfoV2;
            break;
#endif            
        default:
            cdiblender_GetInfoVx = cdiblender_GetInfoVersionNotSupported;
    }
    
    cdiblender_GetInfoVx(fd, blender);
    DBG((CVR_MJR, MOD_DAL, "<<fd: ret:%d",retval));
    return retval;
}

int32_t cdiblender_setPlatformResolutionCapabilities(BlenderList *blenderList)
{
    f_SDBlenderAvailable = FALSE;
    f_HDBlenderAvailable = FALSE;

    if (blenderList->size == 0)
    {
        DBG((CVR_FTL, MOD_DAL, "FATAL ERROR: This platform has NOT even a single BLENDER. You won't see any output on the TV"));
        return ERR_DAVINCI_FAILED;
    }
    
    if (blenderList->size == MAX_NUM_BLENDERS && blenderList->size == 2) /* Both the blenders available - assume one is HD and one is SD */
    {
        f_SDBlenderAvailable = TRUE;
        f_HDBlenderAvailable = TRUE;
    }
    else if (blenderList->blender[0].width >= BLENDER_HD_WIDTH && blenderList->blender[0].height >= BLENDER_HD_HEIGHT)
    {
        f_HDBlenderAvailable = TRUE;
    }
    else
    {
       f_SDBlenderAvailable = TRUE;
    }
    
    DBG((CVR_MJR, MOD_DAL, "f_SDBlenderAvailable:%d, f_HDBlenderAvailable:%d", f_SDBlenderAvailable, f_HDBlenderAvailable));
    return ERR_DAVINCI_OK;
}

/* Availability of SDBlender means the platform has SD Outputs such as CVBS, SCART along with or with out HD Outputs */
BOOLEAN cdiblender_isSDBlenderAvailable()
{
    return f_SDBlenderAvailable; 
}

/* The function return "true" if the platform  has HD Outputs available and supports 1080i or higher */
BOOLEAN cdiblender_isHDBlenderAvailable()
{
    return f_HDBlenderAvailable; 
}

int32_t cdiblender_getAllBlendersCapabilities(BlenderList *blenderList)
{
    int32_t retval = ERR_DAVINCI_OK;
    char blenderName[NDS_MAX_DEV_LENGTH] = {0};
    uint32_t i = 0;
    int flags = O_RDWR;
#if defined(GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

    DBG((CVR_MJR, MOD_DAL, "Reading Blenders"));

    if (blenderList == NULL)
    {
        DBG((CVR_ERR, MOD_DAL, "blenderList is NULL  ERR_DAVINCI_BADPARAM"));
        return ERR_DAVINCI_BADPARAM;
    }
    blenderList->size = 0;

    for (i = 0; i < MAX_NUM_BLENDERS; i++)
    {
        uint32_t fd = 0;
        sprintf(blenderName, "%s%u", BLENDER_PATH_X, i);
        DBG((CVR_MJR, MOD_DAL, "Opening blender %s ", blenderName));

        fd = open(blenderName, flags);

        if(fd == CDI_INVALID)
        {
            DBG((CVR_ERR, MOD_DAL, "Failed to open(%s) - breaking", blenderName));
            break; /* Stop. We probably have opened all the blenders. */
        }
        retval = cdiblender_GetInfo(fd, &blenderList->blender[i]);
        blenderList->blender[i].id = i;
        close(fd);
        
        if(retval != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_DAL, "Could not get blender Caps for blender:%s retval = %d, Closing the blender", blenderName, retval));
            continue; /* continue opening other blenders */
        }
        DBG((CVR_MJR, MOD_DAL, "ret:%d",retval));
        blenderList->size ++;
    }
    

    if (blenderList->size == 0)
    {
        DBG((CVR_FTL, MOD_DAL, "No valid blenders found. ie., None of the blenders could be opened"));
        return ERR_DAVINCI_FAILED; /* No valid blenders present */
    }
    else
    {
        DBG((CVR_MJR, MOD_DAL, "%d blenders were populated (opened, collected inforamtion, then closed\n", blenderList->size));
        return ERR_DAVINCI_OK;
    }
}

