/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : cdi_surface.h
*  Description     : It contains prototypes for cdi_surface functions
*  Author          : MHC-Graphics@nds.com
*  Module/Component: Graphics
*  Date            : 04-07-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#ifndef CDI_SURFACE_H_INCLUDED
#define CDI_SURFACE_H_INCLUDED

typedef struct
{
    uint32_t surface_fd;
    uint32_t surface_num;
    void* pBaseAddr;
    int32_t size;
    int32_t viewport_fd;
    int32_t viewport_num;
}OSDSURFACE;

extern void removeFDFromSetClutList(int fd);
extern int32_t cdi_triggerRefresh(void);
extern uint32_t surface_getSDOSDPrimary0SurfaceIndex(void);
extern void surface_getOSDSurfaceParameters(OSDSURFACE *outOSDsurface, uint32_t OSDSurfaceIndex);
extern BOOLEAN surface_isStillplaneEnabled(void);
extern osd_surface* surface_getPointerToOnscreenParameters(void);
extern void surface_setOnscreenDirtyStatus(BOOLEAN dirty);

#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
extern BlitterBufferEx* surface_getPointerToPrimaryHDBuffEx1(void);
extern void surface_setPrimaryHDBuffEx1(BlitterBufferEx *tempBuffEx);
#endif

extern BlitterBufferEx* surface_getPointerToPrimarySDBuffEx(void);
extern BlitterBufferEx* surface_getPointerToPrimaryHDBuffEx0(void);
extern void surface_setPrimaryHDBuffEx0(BlitterBufferEx *tempSDBuffEx);
extern BlitterBufferEx* surface_getPointerToOnscreenBuffEx(void);
extern BlitterBufferEx* surface_getPointerToOffscreenBuffEx(void);
extern int32_t surface_getInfo(int32_t fd, uint32_t *pPixelFormats,uint32_t *pClutFormats,
                Dimension *pMaxDimension,uint32_t *functionalityMask,BOOLEAN *pReadWrite);
extern int32_t open_and_configure_surface(uint8_t surfaceindex, int8_t* surfacenum);

extern int32_t cdisurface_identify(SurfaceList *surfaceList, int surfaceFeature, int32_t width, int32_t height, ViewportInfo *viewport);
extern int32_t cdisurface_getAllSurfacesCapabilities(SurfaceList *surfaceList);
extern OSDSURFACE *cdisurface_getOSDSurface(int i);
extern void cdisurface_closeDiscardedSurfaces(SurfaceList *surfaceList);
extern int32_t cdisurface_publishAll(SurfaceList *surfaceList, ViewportList *viewportList);
extern void cdisurface_closeAllGfxSurfaces(void);
uint32_t surface_GetCDIPixelFormat(BlitterBufferEx * blitterBufferEx);

void surface_EnableStillPlane(void);
#ifdef GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT
extern uint32_t openGfxAndIFrameSurface();
#endif

#endif

