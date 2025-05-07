/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : cdi_viewport.c
*  Description     : It contains the implemention of viewport functions of CDI
*  Author          : Janakiram Raghumandala
*  Module/Component: Graphics
*  Date            : 12-12-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision: 1    $$Author: janakiramr     $$Date: 27-01-2012   $
*
********************************************************************************************** */

#include <stdio.h>
#include <sys/types.h>
#include <fcntl.h>
#include<unistd.h>
#include<string.h>
#include <common.h>    /*Required for real function*/
#include <errno.h>    /*Required for real function*/
#include <ucos.h> /* basic types, ULONG etc.. */
#include <viewport.h>
#include <surface.h>
#include <blitter.h>

#include "davinciapi.h" /* Graphics Error codes */
#include "cdi_config.h"
#include "cdi.h"

#include "cdi_surface.h"
#include "cdi_viewport.h"
#include "cdi_blender.h"
#include "genutil.h"


static int32_t populateViewportCapsVersionNotSupported(uint32_t fd, uint32_t *functionalityMask, uint8_t *globalAlphaMax, uint8_t *numSurfaceConnections);
static int32_t publishGFXViewport(ViewportList *viewportList, int reservedSlot, OSDSURFACE *correspondingSurface, int resolution, int viewportFeature);
static int isInBlenderList(uint8_t *list, uint8_t listSize, uint8_t item);
static BOOLEAN cdiviewport_isCapable(int resolution, int viewportID, BlenderList *blenderList);
#ifdef GRAPHICS_ENABLE_VIEWPORT_ANTI_FLICKER_FILTER
static void setSDViewportCaps(uint32_t viewportCaps);
static uint32_t sdViewPortCaps = 0 ;
#endif


#ifdef VIEWPORT_CAP_V0
static int32_t populateViewportCapsV0(uint32_t fd, uint32_t *functionalityMask, uint8_t *globalAlphaMax, uint8_t *numSurfaceConnections)
{
    int cdiErr = 0;
    ViewportCapsEx viewportCapsEx = {0};
    ViewportCapsV0 capsV0 = {0};
    DBG((CVR_MJR, MOD_DAL, ">>Using SURFACE_CAP_V1 fd %d",fd));

    viewportCapsEx.version = VIEWPORT_CAP_V0;
    viewportCapsEx.capabilitySize = sizeof(capsV0);
    viewportCapsEx.capability = &capsV0;

    cdi_viewportLock(0);
    cdiErr = IOCTL(fd,VIEWPORT_GET_CAPS_EX,&viewportCapsEx);
    cdi_viewportUnLock();

    if(cdiErr == CDI_INVALID)
    {
        DBG((CVR_ERR, MOD_DAL, "VIEWPORT_GET_CAPS_EX FAILED"));
        return ERR_DAVINCI_FAILED;
    }

    *functionalityMask      = capsV0.functionalityMask;
    *globalAlphaMax         = capsV0.globalAlphaMax;
    *numSurfaceConnections  = capsV0.numSurfaceConnections;
    return ERR_DAVINCI_OK;
}
#endif

#ifdef VIEWPORT_CAP_V1
static int32_t populateViewportCapsV1(uint32_t fd, uint32_t *functionalityMask, uint8_t *globalAlphaMax, uint8_t *numSurfaceConnections)
{
    int cdiErr = 0;
    ViewportCapsEx viewportCapsEx = {0};
    ViewportCapsV1 capsV1 = {0};
    DBG((CVR_MJR, MOD_DAL, ">>Using SURFACE_CAP_V1 fd %d",fd));

    viewportCapsEx.version = VIEWPORT_CAP_V1;
    viewportCapsEx.capabilitySize = sizeof(capsV1);
    viewportCapsEx.capability = &capsV1;

    cdi_viewportLock(0);
    cdiErr = IOCTL(fd,VIEWPORT_GET_CAPS_EX,&viewportCapsEx);
    cdi_viewportUnLock();

    if(cdiErr == CDI_INVALID)
    {
        DBG((CVR_ERR, MOD_DAL, "VIEWPORT_GET_CAPS_EX FAILED"));
        return ERR_DAVINCI_FAILED;
    }

    *functionalityMask      = capsV1.functionalityMask;
    *globalAlphaMax         = capsV1.globalAlphaMax;
    *numSurfaceConnections  = capsV1.numSurfaceConnections;

    return ERR_DAVINCI_OK;

}
#endif

#ifdef VIEWPORT_CAP_V2
static int32_t populateViewportCapsV2(uint32_t fd, uint32_t *functionalityMask, uint8_t *globalAlphaMax, uint8_t *numSurfaceConnections)
{
    int cdiErr = 0;
    ViewportCapsEx viewportCapsEx = {0};
    ViewportCapsV2 capsV2 = {0};

    DBG((CVR_MJR, MOD_DAL, ">>Using SURFACE_CAP_V2 fd %d",fd));

    viewportCapsEx.version = VIEWPORT_CAP_V2;
    viewportCapsEx.capabilitySize = sizeof(capsV2);
    viewportCapsEx.capability = &capsV2;

    cdi_viewportLock(0);
    cdiErr = IOCTL(fd,VIEWPORT_GET_CAPS_EX,&viewportCapsEx);
    cdi_viewportUnLock();
    if(cdiErr == CDI_INVALID)
    {
        DBG((CVR_ERR, MOD_DAL, "VIEWPORT_GET_CAPS_EX FAILED"));
        return ERR_DAVINCI_FAILED;
    }

    *functionalityMask      = capsV2.functionalityMask;
    *globalAlphaMax         = capsV2.globalAlphaMax;
    *numSurfaceConnections  = capsV2.numSurfaceConnections;

    return ERR_DAVINCI_OK;
}
#endif

#ifdef VIEWPORT_CAP_V3
static int32_t populateViewportCapsV3(uint32_t fd, uint32_t *functionalityMask, uint8_t *globalAlphaMax, uint8_t *numSurfaceConnections)
{
    int cdiErr = 0;
    ViewportCapsEx viewportCapsEx = {0};
    ViewportCapsV3 capsV3 = {0};

    DBG((CVR_MJR, MOD_DAL, ">>Using SURFACE_CAP_V3 fd %d",fd));

    viewportCapsEx.version = VIEWPORT_CAP_V3;
    viewportCapsEx.capabilitySize = sizeof(capsV3);
    viewportCapsEx.capability = &capsV3;

    cdi_viewportLock(0);
    cdiErr = IOCTL(fd,VIEWPORT_GET_CAPS_EX,&viewportCapsEx);
    cdi_viewportUnLock();
    if(cdiErr == CDI_INVALID)
    {
        DBG((CVR_ERR, MOD_DAL, "VIEWPORT_GET_CAPS_EX FAILED"));
        return ERR_DAVINCI_FAILED;
    }

    *functionalityMask      = capsV3.functionalityMask;
    *globalAlphaMax         = capsV3.globalAlphaMax;
    *numSurfaceConnections  = capsV3.numSurfaceConnections;

    return ERR_DAVINCI_OK;
}
#endif
#ifdef VIEWPORT_CAP_V4
static int32_t populateViewportCapsV4(uint32_t fd, uint32_t *functionalityMask, uint8_t *globalAlphaMax, uint8_t *numSurfaceConnections)
{
    int cdiErr = 0;
    ViewportCapsEx viewportCapsEx = {0};
    ViewportCapsV4 capsV4 = {0};

    DBG((CVR_MJR, MOD_DAL, ">>Using SURFACE_CAP_V4 fd %d",fd));

    viewportCapsEx.version = VIEWPORT_CAP_V4;
    viewportCapsEx.capabilitySize = sizeof(capsV4);
    viewportCapsEx.capability = &capsV4;

    cdi_viewportLock(0);
    cdiErr = IOCTL(fd,VIEWPORT_GET_CAPS_EX,&viewportCapsEx);
    cdi_viewportUnLock();
    if(cdiErr == CDI_INVALID)
    {
        DBG((CVR_ERR, MOD_DAL, "VIEWPORT_GET_CAPS_EX FAILED"));
        return ERR_DAVINCI_FAILED;
    }

    *functionalityMask      = capsV4.functionalityMask;
    *globalAlphaMax         = capsV4.globalAlphaMax;
    *numSurfaceConnections  = capsV4.numSurfaceConnections;

    return ERR_DAVINCI_OK;
}
#endif

#ifdef VIEWPORT_CAP_V5
static int32_t populateViewportCapsV5(uint32_t fd, uint32_t *functionalityMask, uint8_t *globalAlphaMax, uint8_t *numSurfaceConnections)
{
    int cdiErr = 0;
    ViewportCapsEx viewportCapsEx = {0};
    ViewportCapsV5 capsV5 = {0};

    DBG((CVR_MJR, MOD_DAL, ">>Using SURFACE_CAP_V5 fd %d",fd));

    viewportCapsEx.version = VIEWPORT_CAP_V5;
    viewportCapsEx.capabilitySize = sizeof(capsV5);
    viewportCapsEx.capability = &capsV5;

    cdi_viewportLock(0);
    cdiErr = IOCTL(fd,VIEWPORT_GET_CAPS_EX,&viewportCapsEx);
    cdi_viewportUnLock();
    if(cdiErr == CDI_INVALID)
    {
        DBG((CVR_ERR, MOD_DAL, "VIEWPORT_GET_CAPS_EX FAILED"));
        return ERR_DAVINCI_FAILED;
    }

    *functionalityMask      = capsV5.functionalityMask;
    *globalAlphaMax         = capsV5.globalAlphaMax;
    *numSurfaceConnections  = capsV5.numSurfaceConnections;

    return ERR_DAVINCI_OK;
}
#endif

static int32_t populateViewportCapsVersionNotSupported(uint32_t fd, uint32_t *functionalityMask, uint8_t *globalAlphaMax, uint8_t *numSurfaceConnections)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

int32_t cdiviewport_getCapabilities(uint32_t fd, uint32_t *functionalityMask,
                                         uint8_t *globalAlphaMax, uint8_t *numSurfaceConnections)
{
    int cdiErr = 0;
    uint32_t version = 0;
    int32_t (*populateViewportCapsVx)(uint32_t fd_, uint32_t *functionalityMask_, uint8_t *globalAlphaMax_, uint8_t *numSurfaceConnections_);

    DBG((CVR_MJR, MOD_DAL, "fd %d", fd));

    cdi_viewportLock(0);
    cdiErr = IOCTL(fd,VIEWPORT_GET_CAPS_EX_VERSIONS,&version);
    cdi_viewportUnLock();

    if(cdiErr == CDI_INVALID)
    {
        DBG((CVR_ERR, MOD_DAL, "<<VIEWPORT_GET_CAPS_EX_VERSIONS failed for fd %d",fd));
        return ERR_DAVINCI_FAILED;
    }

    switch (version)
    {
#ifdef VIEWPORT_CAP_V0
        case VIEWPORT_CAP_V0:
            populateViewportCapsVx = populateViewportCapsV0;
            break;
#endif

#ifdef VIEWPORT_CAP_V1
        case VIEWPORT_CAP_V1:
            populateViewportCapsVx = populateViewportCapsV1;
            break;
#endif

#ifdef VIEWPORT_CAP_V2
        case VIEWPORT_CAP_V2:
            populateViewportCapsVx = populateViewportCapsV2;
            break;
#endif
#ifdef VIEWPORT_CAP_V3
        case VIEWPORT_CAP_V3:
            populateViewportCapsVx = populateViewportCapsV3;
            break;
#endif
#ifdef VIEWPORT_CAP_V4
        case VIEWPORT_CAP_V4:
            populateViewportCapsVx = populateViewportCapsV4;
            break;
#endif
#ifdef VIEWPORT_CAP_V5
        case VIEWPORT_CAP_V5:
            populateViewportCapsVx = populateViewportCapsV5;
            break;
#endif
        default:
            DBG((CVR_ERR, MOD_DAL, "ERROR: Unsupported Version:0x%x !!", version));
            populateViewportCapsVx = populateViewportCapsVersionNotSupported;
    }

    cdiErr = populateViewportCapsVx(fd, functionalityMask, globalAlphaMax, numSurfaceConnections);

    DBG((CVR_MJR, MOD_DAL, "<<functionalityMask=0x%x, globalAlphaMax= 0x%x numSurfaceConnections=%d, status:%d ",
        *functionalityMask, *globalAlphaMax,*numSurfaceConnections, cdiErr));

    return cdiErr;
}

int32_t cdiviewport_getCapabilitiesVersion(uint32_t fd, uint32_t *version)
{
    int cdiErr = 0;

    DBG((CVR_MJR, MOD_DAL, "fd %d", fd));

    cdi_viewportLock(0);
    cdiErr = IOCTL(fd,VIEWPORT_GET_CAPS_EX_VERSIONS,version);
    cdi_viewportUnLock();
    if(cdiErr == CDI_INVALID)
    {
        DBG((CVR_ERR, MOD_DAL, "<<VIEWPORT_GET_CAPS_EX_VERSIONS failed for fd %d",fd));
        return ERR_DAVINCI_FAILED;
    }

    return ERR_DAVINCI_OK;
}

void cdiviewport_setHlgGain (int fd, uint32_t functionalityMask, uint32_t version)
{
    int cdiErr = 0;
    ViewportGFXHDRClientAdjust HDR_props;

    /* IOCTL VIEWPORT_GFX_HDR_CLIENT_ADJUST is supported from CI issue 23 Ammendment 4 onwards */
    if(version >= VIEWPORT_CAP_V4 && (functionalityMask & VIEWPORT_FEATURE_GFX_HDR_CLIENT_ADJUST))
    {
        HDR_props.hdrTypeGFXClientAdjust = VIEWPORT_HDR_TYPE_HLG;
        HDR_props.u.hlgGain= GRAPHICS_VIEWPORT_GFX_HDR_CLIENT_ADJUST_GAIN;
        cdi_viewportLock(0);
        cdiErr=IOCTL(fd,VIEWPORT_GFX_HDR_CLIENT_ADJUST,&HDR_props);
        cdi_viewportUnLock();
        if(cdiErr ==CDI_INVALID)
        {
            DBG((CVR_ERR, MOD_DAL, "<<VIEWPORT_GFX_HDR_CLIENT_ADJUST failed for fd %d",fd));
        }
    }
}

/*  VERY IMPORTANT: Select Viewports with DECREASING resolutions, becasue you might not get an exact resolution match.
 *  i.e., it can happen that HD viewport might be selected for SD purpose - which is technically correct that HD Viewport can handle SD outputs
 */
int32_t cdiviewport_identifyViewport(ViewportList *viewportList, BlenderList *blenderList, int viewportFeature, int resolution)
{
    int i = 0;

    DBG((CVR_API, MOD_DAL, ">>resolution:%x", resolution));
    for (i = 0; i < viewportList->size; i++)
    {
        if ((viewportList->viewport[i].state == DEVICE_STATE_NONE) &&
            (viewportList->viewport[i].functionalityMask & viewportFeature) &&
            (cdiviewport_isCapable(resolution, viewportList->viewport[i].id, blenderList))
           )
        {
            viewportList->viewport[i].state = DEVICE_STATE_SELECTED;
            viewportList->viewport[i].deviceType = viewportFeature; /* GFX or VIDEO */
            viewportList->viewport[i].resolution = resolution;
            DBG((CVR_MJR, MOD_DAL, "<< OK id:%d, fd:%d, numSurfConnections:%d", i, viewportList->viewport[i].fd, viewportList->viewport[i].numSurfaceConnections));

            return ERR_DAVINCI_OK;
        }
    }
    DBG((CVR_MJR, MOD_DAL, "<<FAILED: viewportFeature:%x", viewportFeature));
    return ERR_DAVINCI_FAILED;
}

void cdiviewport_closeDiscardedViewports(ViewportList *viewportList)
{
    int i = 0;
    int status = 0;

    cdi_viewportLock(0);
    for (i = 0; i < viewportList->size; i++)
    {
        if (viewportList->viewport[i].state == DEVICE_STATE_NONE && viewportList->viewport[i].fd != 0)
        {
            DBG((CVR_MJR, MOD_DAL, "%s (fd:%d) is being closed", viewportList->viewport[i].path, viewportList->viewport[i].fd));
            status = close(viewportList->viewport[i].fd);
            if (status != 0)
            {
                DBG((CVR_MJR, MOD_DAL, "ERROR: %s (fd:%d) COULD NOT BE CLOSED", viewportList->viewport[i].path, viewportList->viewport[i].fd));
            }
            viewportList->viewport[i].fd = 0;
            viewportList->viewport[i].state = DEVICE_STATE_CLOSED;
        }
    }
    cdi_viewportUnLock();
}

int32_t cdiviewport_getAllViewportsCapabilities(ViewportList *viewportList)
{
    int32_t retval = ERR_DAVINCI_OK;
    char viewportName[NDS_MAX_DEV_LENGTH] = {0};
    uint32_t functionalityMask = 0;
    uint8_t globalAlphaMax = 0;
    uint8_t numSurfaceConnections = 0;
    uint32_t i = 0;
    int ret = 0;
    int flags = O_RDWR;
#if defined(GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

    DBG((CVR_MJR, MOD_DAL, ">>Reading Viewports"));

    if (viewportList == NULL)
    {
        DBG((CVR_ERR, MOD_DAL, "viewportList is NULL  ERR_DAVINCI_BADPARAM"));
        return ERR_DAVINCI_BADPARAM;
    }
    viewportList->size = 0;

    cdi_viewportLock(0);
    for (i = 0; i < MAX_NUM_VIEWPORTS; i++)
    {
        uint32_t fd = CDI_INVALID_SURFACE;
        sprintf(viewportName, "%s%u", VIEWPORT_PATH_X, i);
        DBG((CVR_MJR, MOD_DAL, "Opening viewport %s ", viewportName));

        fd = open(viewportName, flags);

        if(fd == CDI_INVALID)
        {
            DBG((CVR_ERR, MOD_DAL, "Failed - breaking"));
            break; /* Stop. We probably have opened all the viewports. */
        }

        if((retval = cdiviewport_getCapabilities(fd, &functionalityMask, &globalAlphaMax, &numSurfaceConnections)) != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_DAL, "Coudl not get viewport Caps for viewport:%s retval = %d\n Closing the viewport", viewportName, retval));
            close(fd);
            continue; /* continue opening other viewports */
        }

        viewportList->viewport[viewportList->size].id = i;
        strcpy(viewportList->viewport[viewportList->size].path, viewportName);
        viewportList->viewport[viewportList->size].fd = fd;
        viewportList->viewport[viewportList->size].functionalityMask = functionalityMask;
        viewportList->viewport[viewportList->size].numSurfaceConnections = numSurfaceConnections;
        ret = IOCTL(fd, VIEWPORT_GET_SURFACE_CONNECTION_IDS, &viewportList->viewport[viewportList->size].surfaceConnectionID[0]);
#ifdef GRAPHICS_DEBUG
        {
            int j = 0;

            DBG((CVR_MJR, MOD_DAL,"Number of connections: %d", numSurfaceConnections));
            for (j = 0; j < numSurfaceConnections; j++)
            {
                DBG((CVR_MJR, MOD_DAL, "SurfaceList: %d", viewportList->viewport[viewportList->size].surfaceConnectionID[j]));
            }
        }
#endif
        DBG((CVR_MJR, MOD_DAL, "VIEWPORT_GET_SURFACE_CONNECTION_IDS - ret:%d",ret));
        viewportList->size ++;
    }

    cdi_viewportUnLock();

    if (viewportList->size == 0)
    {
        DBG((CVR_FTL, MOD_DAL, "No valid viewports present. None of the viewports could be opened"));
        return ERR_DAVINCI_FAILED; /* No valid viewports present */
    }
    else
    {
        DBG((CVR_MJR, MOD_DAL, "%d viewports were opened\n", viewportList->size));
        return ERR_DAVINCI_OK;
    }
}

BOOLEAN doesSurfaceExist(int item, int listSize, int surfaceConnetionID[])
{
    int i = 0;
    DBG((CVR_FRQ, MOD_DAL, "listsize:%d ",  listSize));
    for ( i = 0; i < listSize; i++)
    {
        DBG((CVR_FRQ, MOD_DAL, "surfaceConnetionID[%d] ",  surfaceConnetionID[i]));
        if (surfaceConnetionID[i] == item)
        {
            DBG((CVR_FRQ, MOD_DAL, "YES (surfaceID:%d): .  ",  item));
            return TRUE;
        }
    }

    DBG((CVR_FRQ, MOD_DAL, " NO (surfaceID: %d)", item));
    return FALSE;
}

/* Assumption: The combination of  resoulution and viewport feature is unique */
ViewportInfo* cdiviewport_getSelectedViewport(ViewportList *viewportList, int viewportFeature, int resolution)
{
    int i = 0;

    DBG((CVR_API, MOD_DAL, ">> viewportFeature:0x%x, resolution:%x ", viewportFeature, resolution));
    for (i = 0; i < viewportList->size; i++)
    {
        if ((viewportList->viewport[i].state == DEVICE_STATE_SELECTED) &&
            (viewportList->viewport[i].functionalityMask & viewportFeature) &&
            (viewportList->viewport[i].resolution == resolution)
           )
        {
            return &(viewportList->viewport[i]);
        }
    }
    DBG((CVR_MJR, MOD_DAL, "<<FAILED: viewportFeature:%x", viewportFeature));
    return NULL;
}

ViewportInfo* cdiviewport_getGFXViewport(ViewportList *viewportList, int resolution, int viewportFeature)
{
    int i = 0;
    DBG((CVR_MJR, MOD_DAL, ">>resolution:%x ", resolution));
    for (i = 0; i < viewportList->size; i++)
    {
        if ((viewportList->viewport[i].functionalityMask & viewportFeature) && (viewportList->viewport[i].resolution == resolution))
        {
            return &viewportList->viewport[i];
        }
    }

    DBG((CVR_MJR, MOD_DAL, "<< ERROR"));
    return (ViewportInfo*)NULL;
}

static int32_t publishGFXViewport(ViewportList *viewportList, int reservedSlot, OSDSURFACE *correspondingSurface, int resolution, int viewportFeature)
{
    int i = 0;
    DBG((CVR_MJR, MOD_DAL, ">>f_OSDViewports[reservedSlot:%d], resolution:%x ", reservedSlot, resolution));
    for (i = 0; i < viewportList->size; i++)
    {
        if (viewportList->viewport[i].state == DEVICE_STATE_SELECTED &&
            (viewportList->viewport[i].functionalityMask & viewportFeature) &&
            viewportList->viewport[i].resolution == resolution &&
            doesSurfaceExist(correspondingSurface->surface_num, (int)(viewportList->viewport[i].numSurfaceConnections), &(viewportList->viewport[i].surfaceConnectionID[0]))
            )
        {
            viewportList->viewport[i].state = DEVICE_STATE_RESERVED;

            correspondingSurface->viewport_fd = viewportList->viewport[i].fd;
            correspondingSurface->viewport_num = viewportList->viewport[i].id;
#ifdef GRAPHICS_ENABLE_VIEWPORT_ANTI_FLICKER_FILTER
            if(reservedSlot == OSD_VIEWPORT_SD)
            {
                setSDViewportCaps(viewportList->viewport[i].functionalityMask);
                DBG((CVR_MJR, MOD_DAL, "<< OK :SD viewport caps set %d ", viewportList->viewport[i].functionalityMask));
            }
#endif
            OSDViewports_set(reservedSlot, viewportList->viewport[i].fd, viewportList->viewport[i].id);
            DBG((CVR_MJR, MOD_DAL, "<< OK :f_OSDViewports[%d] fd:%d id:%d ", reservedSlot, viewportList->viewport[i].fd, viewportList->viewport[i].id));
            return ERR_DAVINCI_OK;
        }
    }

    DBG((CVR_MJR, MOD_DAL, "<< ERROR"));
    return ERR_DAVINCI_FAILED;
}

int32_t cdiviewport_publishAll(ViewportList *viewportList)
{

    if (cdiblender_isHDBlenderAvailable())
    {
            publishGFXViewport(
                                viewportList,
                                OSD_VIEWPORT_HD,
                                cdisurface_getOSDSurface(OSD_SURFACE_PRIMARY_HD_0),
                                RESOLUTION_HD_1080P,
                                DV3_HD_VIEWPORT_FEATURE_TYPE); /* HD Primary for Flip to resolve Tearing Artefact */
    }

    publishGFXViewport(viewportList,
                       OSD_VIEWPORT_SD,
                       cdisurface_getOSDSurface(OSD_SURFACE_PRIMARY_SD_0),
                       RESOLUTION_SD,
                       DV3_SD_VIEWPORT_FEATURE_TYPE);

    return ERR_DAVINCI_OK;
}

static int isInBlenderList(uint8_t *list, uint8_t listSize, uint8_t item)
{
    int i = 0;
    for (i = 0; i <= listSize; i++)
    {
        if (list[i] == item)
        {
            return 1;
        }
    }
    return 0;
}

static BOOLEAN cdiviewport_isCapable(int resolution, int viewportID, BlenderList *blenderList)
{
    int i = 0;
    int requiredWidth = 0, requiredHeight = 0;

    switch (resolution)
    {
        case RESOLUTION_SD:
            requiredWidth = VIEWPORT_GFX_PRIMARY_SD_WIDTH;
            requiredHeight = VIEWPORT_GFX_PRIMARY_SD_HEIGHT;
            break;
        case RESOLUTION_HD_1080P:
            requiredWidth = VIEWPORT_GFX_PRIMARY_HD_WIDTH;
            requiredHeight = VIEWPORT_GFX_PRIMARY_HD_HEIGHT;
            break;
        default:
            DBG((CVR_ERR, MOD_DAL, "<<ERROR: viewportID:%d UNSUPPORTED RESOLUTION_XXX: %d", resolution));
            return FALSE;
    }

    DBG((CVR_MJR, MOD_DAL, "viewportID:%d Required width:%d, height:%d, blenderList size: %d   ", viewportID, requiredWidth, requiredHeight, blenderList->size));
    for (i = 0; i < blenderList->size; i++)
    {
        if ((blenderList->blender[i].width >= requiredWidth && blenderList->blender[i].height >= requiredHeight) &&
            (isInBlenderList(&blenderList->blender[i].viewportConnectionID[0], blenderList->blender[i].numViewportConnections, (uint8_t)viewportID))
           )
        {
            DBG((CVR_MJR, MOD_DAL, "<<Yes, Capable"));
            return TRUE;
        }
    }

    DBG((CVR_MJR, MOD_DAL, "<<NO, not capable"));
    return FALSE;
}

#ifdef GRAPHICS_ENABLE_VIEWPORT_ANTI_FLICKER_FILTER
void setSDViewportCaps(uint32_t viewportCaps)
{
    DBG((CVR_MJR, MOD_DAL, "<<setSDViewportCaps viewportCaps = %x",viewportCaps));

    sdViewPortCaps = viewportCaps;
}
uint32_t getSDViewportCaps(void)
{
    DBG((CVR_MJR, MOD_DAL, "<<getSDViewportCaps viewportCaps = %x",sdViewPortCaps));

    return sdViewPortCaps;
}
#endif

#if defined (GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT) || defined (GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED)
/****************************************************************
 *                                                                                                        *
 *  Function Name : openGfxViewports                                                      *
 *                                                                                                        *
 *  Description   : API to open all GFX (HD and SD) Viewports                      *
 *                      in Resume Mode for Power Management                           *
 *                                                                                                        *
 *  Returns       : Does not Return anything                                               *
 *                                                                                                        *
 ****************************************************************/
int32_t openGfxViewports(void)
{
    char viewportName[NDS_MAX_DEV_LENGTH] = {0};
    uint32_t fd = CDI_INVALID_SURFACE;
    OSDVIEWPORT OSDViewport = {0};
    int32_t retval = ERR_DAVINCI_OK;
    int flags = O_RDWR;
#if defined(GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

    if(cdiblender_isHDBlenderAvailable() == TRUE)
    {
        /* Getting the Viewport Number for HD */
        OSDViewports_get(&OSDViewport, OSD_VIEWPORT_HD);
        sprintf(viewportName, "%s%u", VIEWPORT_PATH_X, OSDViewport.viewport_num);
        cdi_viewportLock(0);
        /* Opening the HD Viewport */
        fd = open(viewportName, flags);
        cdi_viewportUnLock();
        if(fd == CDI_INVALID)
        {
            DBG((CVR_ERR, MOD_DAL, "openGfxViewports() : Opening of Viewport Number = %d Failed",
                    OSDViewport.viewport_num));
            retval = ERR_DAVINCI_FAILED;
        }
        else
        {
            /* Updating the File Descriptor for HD Viewport in global variable */
            OSDViewports_set(OSD_VIEWPORT_HD, fd, OSDViewport.viewport_num);
        }
    }

    if(cdiblender_isSDBlenderAvailable() == TRUE)
    {
        /* Getting the Viewport Number for SD */
        OSDViewports_get(&OSDViewport, OSD_VIEWPORT_SD);
        sprintf(viewportName, "%s%u", VIEWPORT_PATH_X, OSDViewport.viewport_num);
        cdi_viewportLock(0);
        /* Opening the SD Viewport */
        fd = open(viewportName, flags);
        cdi_viewportUnLock();
        if(fd == CDI_INVALID)
        {
            DBG((CVR_ERR, MOD_DAL, "openGfxViewports() : Opening of Viewport Number = %d Failed",
                    OSDViewport.viewport_num));
            retval = ERR_DAVINCI_FAILED;
        }
        else
        {
            /* Updating the File Descriptor for SD Viewport in global variable */
            OSDViewports_set(OSD_VIEWPORT_SD, fd, OSDViewport.viewport_num);
        }
    }
    return retval;
}
#endif  /* #if defined (GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT) || defined (GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED) */

