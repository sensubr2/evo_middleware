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
*  File Name       : plane.h
*  Description     : It contains DavinciPlane API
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

#ifndef PLANE_H_INCLUDED
#define PLANE_H_INCLUDED

#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#include "xegl.h"
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

typedef struct _DavinciPlaneBackupData
{
    int32_t   zOrder;
    UBYTE globalAlpha;
    int32_t  zOrderSecondary;
}DavinciPlaneBackupData;

typedef struct _DavinciSurfacePlaneBackupData
{
    CDISurface surface;   
}DavinciSurfacePlaneBackupData;
typedef struct _DavinciColorPlaneBackupData
{
    uint32_t color;
    BOOLEAN visible;
    DavinciRect outputWindow;   
}DavinciColorPlaneBackupData;

typedef struct _DavinciSurfacePlaneData
{
    CDISurface surface;
    DavinciDriver driver;  
    DavinciSurfacePlaneBackupData *backupData;
}DavinciSurfacePlaneData;

typedef struct _DavinciColorPlaneData
{
    uint32_t color;
    BOOLEAN visible;    /* TODO Move this to DavinciDynamicPlaneNode */
    uint32_t pixelFormat;
    DavinciRect outputWindow;
    DavinciColorPlaneBackupData *backupData;
}DavinciColorPlaneData;

#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
typedef struct _DavinciXEGLStreamPlaneData
{
    BOOLEAN visible;     
    XEGLStream xeglStream;
}DavinciXEGLStreamPlaneData;
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

#ifdef ENABLE_DV3_OPENGL_MODE
typedef struct _DavinciGLScenePlaneData
{
    BOOLEAN visible;    /* TODO Move this to DavinciDynamicPlaneNode */
    uint32_t pixelFormat;
    DavinciRect outputWindow;
}DavinciGLScenePlaneData;
#endif

typedef union _DavinciDynamicPlaneData
{
    DavinciSurfacePlaneData surfacePlane;
    DavinciColorPlaneData colorPlane;
#ifdef ENABLE_DV3_OPENGL_MODE
    DavinciGLScenePlaneData glScenePlane;
#endif
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
    DavinciXEGLStreamPlaneData xeglStreamPlane;
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
}DavinciDynamicPlaneData;
typedef struct _DavinciPlaneWindow
{
    DavinciRect input, output;
}DavinciPlaneWindow;

typedef struct _DavinciDynamicPlaneNode
{
    void *planeID;          
    void *appID;            /* To support stillplane/subtitle/covertFP/multiple applications */
    DAVINCI_PLANE_TYPE type;
    int32_t   zOrder;
    int32_t  zOrderSecondary;  
    UBYTE globalAlpha;
    uint32_t blitOperation;
    BOOLEAN isFrozen;
    DavinciDynamicPlaneData data;
    DavinciPlaneBackupData *backupData;
    struct _DavinciDynamicPlaneDriverProc *driverProc;
    DavinciPlaneWindow	planeWindow;
    void *backgroundData;
    void *next;
}DavinciDynamicPlaneNode;

typedef enum
{
    COMPOSITION_MODE_SHADE = 0,
    COMPOSITION_MODE_FILL = 1,
    COMPOSITION_MODE_NA
}CompositionMode;

typedef struct _DavinciApplicationPlaneGroup
{
    void *appID;
    int32_t zOrder;
    DavinciDynamicPlaneNode *first;
    DavinciDynamicPlaneNode *last;
    struct _DavinciApplicationPlaneGroup *next;
}DavinciApplicationPlaneGroup;

typedef int32_t (*PLANE_DRIVER_PROC_CREATE)(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane);
typedef int32_t (*PLANE_DRIVER_PROC_SETVISIBLE)(DavinciDynamicPlaneNode *plane, BOOLEAN visibility);
typedef BOOLEAN (*PLANE_DRIVER_PROC_ISVISIBLE)( DavinciDynamicPlaneNode *plane);
typedef BOOLEAN (*PLANE_DRIVER_PROC_CanRender)( DavinciDynamicPlaneNode *plane);
typedef int32_t (*PLANE_DRIVER_PROC_SETPOSITION)(DavinciDynamicPlaneNode *plane, int16_t x, int16_t y);
typedef void (*PLANE_DRIVER_PROC_UPDATEDIRTYRECT)( DavinciDynamicPlaneNode *plane);
#ifdef ENABLE_DV3_OPENGL_MODE
typedef int32_t (*PLANE_DRIVER_PROC_RENDERER)(unsigned int planeId, float fElapsedTime);
#endif
typedef int32_t (*PLANE_DRIVER_PROC_MAKEFREEZABLE)(DavinciDynamicPlaneNode *plane, BOOLEAN enable);
typedef int32_t (*PLANE_DRIVER_PROC_FREEZE)(DavinciDynamicPlaneNode *plane);
typedef int32_t (*PLANE_DRIVER_PROC_UNFREEZE)(DavinciDynamicPlaneNode *plane);
typedef int32_t (*PLANE_DRIVER_PROC_DESTROY)(DavinciDynamicPlaneNode *plane);
typedef DavinciRect (*PLANE_DRIVER_PROC_GETOUTPUTWINDOW)(DavinciDynamicPlaneNode *plane);
typedef int32_t (*PLANE_DRIVER_PROC_SETPLANEPARAMS)(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane, DAVINCI_PLANEPARAMS_PROP_ID *planeParamId);

typedef struct _DavinciDynamicPlaneDriverProc
{
    PLANE_DRIVER_PROC_CREATE pfCreate;
    PLANE_DRIVER_PROC_SETVISIBLE pfSetVisibility;
    PLANE_DRIVER_PROC_ISVISIBLE pfIsVisible;
    PLANE_DRIVER_PROC_CanRender pfCanRender;
    PLANE_DRIVER_PROC_SETPOSITION pfSetposition;
    PLANE_DRIVER_PROC_UPDATEDIRTYRECT pfupdateDirtyRect;
#ifdef ENABLE_DV3_OPENGL_MODE
    PLANE_DRIVER_PROC_RENDERER pfrenderer;
#endif
    PLANE_DRIVER_PROC_MAKEFREEZABLE pfMakeFreezable;
    PLANE_DRIVER_PROC_FREEZE pfFreeze;
    PLANE_DRIVER_PROC_UNFREEZE pfUnFreeze;
    PLANE_DRIVER_PROC_DESTROY pfDestroy;
    PLANE_DRIVER_PROC_GETOUTPUTWINDOW pfGetOutputWindow;
    PLANE_DRIVER_PROC_SETPLANEPARAMS pfSetPlaneParams;
}DavinciDynamicPlaneDriverProc;

extern int32_t DavinciPlane_Create(DavinciPlaneParams *planeParams, void **planeID);      
extern int32_t DavinciPlane_Destroy(void *planeID);
extern int32_t DavinciPlane_SetVisibility(void *planeID, BOOLEAN visibility);
extern int32_t DavinciPlane_GetParameters(void *planeID, DavinciPlaneParams *outPlaneParams);
extern int32_t DavinciPlane_SetZOrder(void *planeID, int32_t zOrder);
extern int32_t DavinciPlane_SetColor(void *planeID, uint32_t color);
extern int32_t DavinciPlane_SetGlobalAlpha(void *planeID, UBYTE globalAlpha);
extern int32_t DavinciPlane_BringToFront(void *planeID, int32_t *newZOrder);
extern int32_t DavinciPlane_SendToBack(void *planeID, int32_t *newZOrder);
extern int32_t DavinciPlane_SetPosition(void *planeID, int16_t x, int16_t y);
extern int32_t DavinciPlane_createApplicationPlaneGroup( void *appID, int32_t zOrder);
extern DavinciDriver *DavinciPlane_findPlaneDynamicDriver(const uint8_t *ansiName) ;
extern int32_t DavinciPlane_setBlitOperation(void *planeID,  uint32_t blitOperation);
extern void *DavinciPlane_getPlaneIDFromSurfacePlaneName(uint8_t *name);
extern int32_t DavinciPlane_MakePlaneFreezable(void *planeID, BOOLEAN enable);
extern int32_t DavinciPlane_UnFreezePlane(void *planeID);
extern int32_t DavinciPlane_FreezePlane(void *planeID);
extern DavinciDynamicPlaneNode* DavinciPlane_getLoadingPlane(void);
extern int32_t DavinciPlane_AlignAndGetPermanentPointer(void *planeID, void **pointer);
extern int32_t DavinciPlane_ReleasePointer(void *planeID);
extern int32_t DavinciPlane_SetPlaneParams(DavinciPlaneParams *planeParams, void *planeID , DAVINCI_PLANEPARAMS_PROP_ID *planeParamId);
#ifdef GRAPHICS_DEBUG
void printPlaneList(void);
#endif /* GRAPHICS_DEBUG */

#endif


