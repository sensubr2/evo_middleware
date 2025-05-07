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
*  File Name       : davinciplane.h
*  Description     : It contains INTERNAL/SUPPORTING API for DavinciPlane API
*  Author          : Toshibar
*  Module/Component: Graphics
*  Date            : 20-06-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#ifndef DAVINCIPLANE_H_INCLUDED
#define DAVINCIPLANE_H_INCLUDED

extern DavinciDynamicPlaneNode* DavinciPlane_getNextActivePlane(DavinciApplicationPlaneGroup *appPlaneGroup);
extern DavinciApplicationPlaneGroup* DavinciPlane_getNextApplicationPlaneGroup(void); 
extern CDISurface *getSurface(DavinciDriver *driver);

/* FIXME: these interfaces are written with an assumption that there is one active plane */
extern CDISurface* DavinciPlane_getTopMostVisibleSurface(void);

extern DavinciDriver* DavinciPlane_findPlaneDynamicDriver(const uint8_t *ansiName);
extern CDISurface * DavinciPlane_getSurfaceFromPlane(DavinciDynamicPlaneNode *plane);
extern void DavinciPlane_unlockVisiblePlanes(void);
extern CDISurface *DavinciPlane_getRenderSurfaceFromPlane(DavinciDynamicPlaneNode *plane);
#ifdef ENABLE_DV3_OPENGL_MODE
extern uint32_t DavinciPlane_getGLTexIdFromCanvas(DavinciCanvas *canvas);
#endif
#endif
