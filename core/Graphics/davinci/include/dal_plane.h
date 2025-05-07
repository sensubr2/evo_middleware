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
*  File Name       : dal_plane.h
*  Description     : It contains DavinciPlane Platform Dependent Interfaces
*                    (Implemented in respective platform specific code, eg., cdi_hd.c, hdi.c)
*  Author          :  Toshibar
*  Module/Component: Graphics
*  Date            : 28-04-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */

#ifndef DAL_PLANE_H_INCLUDED
#define DAL_PLANE_H_INCLUDED

extern int32_t DAL_DestroySurface(CDISurface *surface);
extern int32_t DAL_CreateSurface(CDISurface *surface, uint32_t surfaceWidth, uint32_t surfaceHeight, uint8_t *name);
extern int32_t DAL_MirrorPrimaryToBackupSurface(CDISurface *primarySurface, CDISurface *backupSurface);
extern void DAL_UpdatePlaneDirtyRect(DavinciRect dirtyRect, CDISurface *surface);
#if !defined(DAVINCI_DYNAMIC_OSD_PLANES) && defined(CDI_IMPLEMENTATION)
extern int32_t DAL_createStaticOSDSurfaces(uint32_t width, uint32_t height);
#endif
extern void DAL_GetRectAsPerRenderingResolution(DavinciRect dirtyRect, CDISurface *surface, DavinciRect *renderingResolutionRect);
extern uint32_t DAL_toPlatformColor(uint32_t argbColor);

extern int32_t planeVisibleSurfaceLock(DavinciCanvas *canvas);
extern int32_t planeVisibleSurfaceUnLock(DavinciCanvas *canvas);
extern int32_t planeHiddenSurfaceLock(DavinciCanvas *canvas);
extern int32_t planeHiddenSurfaceUnLock(DavinciCanvas *canvas);
extern int32_t initializeLoadingPlane(DavinciDynamicPlaneNode *plane, DavinciPlaneParams *planeParams);
extern void shutdownLoadingPlane(DavinciDynamicPlaneNode *plane);
extern int32_t backupBackbufferToLoadingPlane(DavinciDynamicPlaneNode *plane);
#endif

