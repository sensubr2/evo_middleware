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
*  File Name       : plane.c
*  Description     : It contains the entire functions specific to both CDI and HDI platform.
*  Assumption      : Planes are created and destroyed from one task only and hence, 
*                    no plane semaphore has been introduced.              
*  Author          : Toshibar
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
#include <stdio.h>
#include <string.h>
#include <limits.h>
#ifdef CDI_IMPLEMENTATION
#include <blitter.h>  /* Blit Modes */
#endif
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "dal_init.h"
#include "davinciapi_type.h"
#include "osd.h"
#include "davinciheap.h"
#include "plane.h"
#include "dal_plane.h"
#include "davinciplane.h"
#include "dynamicargb32common.h"
#include "surfaceplane.h"
#include "colorplane.h"
#include "davinci_profiling.h"
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#include "xeglplane.h"
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */


#ifdef GRAPHICS_DEBUG
#define PRINT_PLANE_PROPERTIES(param) printPlaneProperties param
#else
#define PRINT_PLANE_PROPERTIES(param)
#endif
typedef enum DAVINCI_PLANE_PROPERTY_TYPE   /* Format: TRAVERSE_InputToFunction_OutputOfFunction */
{
    PROPERTY_NONE_TOPVISIBLESURFACE = 0,
    PROPERTY_DRIVER_SURFACE = 1,
    PROPERTY_PLANEID_PLANE = 2,
    PROPERTY_NAME_DRIVER = 3,  
    PROPERTY_DRIVER_PLANE = 4,
    PROPERTY_NAME_PLANEID =5,
    PROPERTY_NULL_LOADINGPLANE
} DAVINCI_PLANE_PROPERTY_TYPE;
/********************************************************************/
extern STATUS FreeOSDArea(TAG area_tag);
extern void CDI_Update_DirtyRect(DavinciRect rect);
/****************************************************************/


static DavinciApplicationPlaneGroup *f_startAppPlaneGroupList = NULL;

static DavinciDynamicPlaneNode *getPlane(void *planeID);
static DavinciDynamicPlaneNode *detachPlane(void *planeID);
static int32_t planeDriverDataCreate(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t w, int32_t h);
static int32_t planeDriverDataDestroy(DavinciCanvas *canvas);
static int32_t applicationPlaneGroupListLock(void);
static int32_t applicationPlaneGroupListUnLock(void);

static int32_t planeDriverInit(DavinciDriver *drv, CDISurface *surface, int32_t width, int32_t height, int32_t sidx, const uint8_t *planeName);
static void surfaceSetDisplayParams(CDISurface *surface, DavinciPlaneParams *planeParams);
static void addToPlaneList(DavinciDynamicPlaneNode *planeNode);
static int32_t createSurfacePlane(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane);
static int32_t createColorPlane(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane);
static void updateSurfacePlaneDirtyRect(DavinciDynamicPlaneNode *plane);
static void updateColorPlaneDirtyRect(DavinciDynamicPlaneNode *plane);
static int32_t setSurfacePlanePosition(DavinciDynamicPlaneNode *plane, int16_t x, int16_t y);
static int32_t setColorPlanePosition(DavinciDynamicPlaneNode *plane, int16_t x, int16_t y);
static int32_t initPlaneDriverProc(DavinciDynamicPlaneNode *plane, DavinciPlaneParams *planeParam);
static void* getPlaneProperty(void *input, DAVINCI_PLANE_PROPERTY_TYPE property);
static DavinciApplicationPlaneGroup *getApplicationPlaneGroup(void *appID);
static void addToApplicationPlaneGroupList(DavinciApplicationPlaneGroup *appPlaneGroup);
static BOOLEAN isCoordinatesWithinScreenBounds(int16_t x, int16_t y, int16_t width, int16_t height);
#ifdef GRAPHICS_DEBUG
static void printPlaneProperties(char *msg, DavinciDynamicPlaneNode *plane);
#endif
static int32_t getSecondaryZorder(void);
static int32_t getMaxZorder(DavinciApplicationPlaneGroup *app);
static int32_t getMinZorder(DavinciApplicationPlaneGroup *app);
static int32_t getMinSecondaryZorder(DavinciApplicationPlaneGroup *app);

#define DBG_ENTER DBG((CVR_API, MOD_PLN, __FUNCTION__));
#define DBG_EXIT DBG((CVR_API, MOD_PLN, __FUNCTION__));


/* Plane Iterator - automatically reset to the first node after an iteration completes */
/* FIXME: This function will cause memory corruption, thus a crash, if the planes are deleted in between two calls.
    Currently corruption doesn't happen because of a refresh-lock 
*/
DavinciDynamicPlaneNode* DavinciPlane_getNextActivePlane(DavinciApplicationPlaneGroup *appPlaneGroup)      /*TODO:Semophore protection */ /* TODO: REWORK ON THIS */
{
    static BOOLEAN iteratorReset = TRUE;
    static DavinciDynamicPlaneNode *curPlaneNode = NULL;
    DavinciDynamicPlaneNode *nextActivePlaneNode = NULL;

    if (appPlaneGroup->first == NULL)
    {
        nextActivePlaneNode = NULL;
        iteratorReset = TRUE; /* No more nodes found */

        goto exit;
    }

    if(iteratorReset == TRUE)
    {
       curPlaneNode = appPlaneGroup->first;
       iteratorReset = FALSE;
    }

    while (curPlaneNode != NULL)
    {
        if (curPlaneNode->driverProc->pfCanRender(curPlaneNode) == TRUE)
        {     
            nextActivePlaneNode = curPlaneNode;
            curPlaneNode = curPlaneNode->next;
            goto exit;
        }
        curPlaneNode = curPlaneNode->next;
    }
    iteratorReset = TRUE; /* No more nodes found */
    
    exit:
    return nextActivePlaneNode;
}

DavinciApplicationPlaneGroup* DavinciPlane_getNextApplicationPlaneGroup()      /*TODO:Semophore protection.. Caller should take refresh lock */ 
{
    static BOOLEAN iteratorReset = TRUE;
    static DavinciApplicationPlaneGroup *curPlaneGroup = NULL;
    DavinciApplicationPlaneGroup *nextActivePlaneGroup = NULL;

    if (f_startAppPlaneGroupList == NULL)
    {
        nextActivePlaneGroup = NULL;
        iteratorReset = TRUE; /* No more nodes found */
        goto exit;
    }

    if(iteratorReset == TRUE)
    {
       curPlaneGroup = f_startAppPlaneGroupList;
       iteratorReset = FALSE;
    }

    while (curPlaneGroup != NULL)
    {
        nextActivePlaneGroup = curPlaneGroup;
        curPlaneGroup = curPlaneGroup->next;
        goto exit;
    }
    iteratorReset = TRUE; /* No more nodes found */
    
    exit:
    return nextActivePlaneGroup;
}

/* Should be called only from refresh task */
void DavinciPlane_unlockVisiblePlanes(void)
{
    DavinciDynamicPlaneNode *curPlaneNode = NULL;
    CDISurface *surface = NULL;
    DavinciApplicationPlaneGroup *curAppPlaneGroup = f_startAppPlaneGroupList;

    DBG_ENTER
    while (curAppPlaneGroup != NULL)
    {
        curPlaneNode = curAppPlaneGroup->first;
        while (curPlaneNode != NULL)
        {
            switch (curPlaneNode->type)
            {
            
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
                case PLANE_TYPE_XEGL_STREAM:
                {
                    /* Release the image frame latched into a bitmap back to the stream */
                    if(ERR_DAVINCI_OK != releaseBitmapBufferToStream(curPlaneNode))
                    {
                        DBG((CVR_ERR, MOD_PLN, "releaseBitmapBufferToStream: EGLAdapter_ReleaseBitmapToStream failed for XEGL Stream plane[%p]",curPlaneNode));
                    }
                }   
                break;   
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
                
                case PLANE_TYPE_SURFACE:
                {
                    surface = DavinciPlane_getRenderSurfaceFromPlane(curPlaneNode);
                    if ((surface != NULL ) && (curPlaneNode->driverProc->pfCanRender(curPlaneNode) == TRUE))
                    {
                        if (surface->permanentAlignedPointer == NULL)
                        {
                            daVinciHEAP_unlock(surface->bmhandle);
                            surface->mem[0] = NULL;
                        }
                    }
               }      
               break;

               default:
               break; 
            }    
            curPlaneNode = curPlaneNode->next;         
        }
        curAppPlaneGroup = curAppPlaneGroup->next;
    }
    DBG_EXIT
}

/* Works only with 1 active plane. For HDI only, called from refreshtask */
CDISurface* DavinciPlane_getTopMostVisibleSurface(void)
{
    CDISurface *retSurface = NULL;
    DBG_ENTER
    retSurface = (CDISurface *)getPlaneProperty(NULL, PROPERTY_NONE_TOPVISIBLESURFACE);
    DBG_EXIT
    return retSurface;
}

CDISurface* getSurface(DavinciDriver *driver)
{
    CDISurface *retSurface = NULL;
    DBG_ENTER
    applicationPlaneGroupListLock();
    retSurface = (CDISurface*)getPlaneProperty((void *)driver, PROPERTY_DRIVER_SURFACE);
    applicationPlaneGroupListUnLock();
    DBG_EXIT
    return retSurface;
}

/* Critical section. Caller should take lock */
static void* getPlaneProperty(void *input, DAVINCI_PLANE_PROPERTY_TYPE property)
{
    DavinciDynamicPlaneNode *curPlaneNode = NULL;
    DavinciApplicationPlaneGroup *curAppPlaneGroup = f_startAppPlaneGroupList;
    DBG_ENTER
    while (curAppPlaneGroup != NULL)
    {
        curPlaneNode = curAppPlaneGroup->first;
        while (curPlaneNode != NULL)
        {
            switch (property)
            {
                case PROPERTY_NONE_TOPVISIBLESURFACE:       /* ToDo: works only with 1 active plane . For HDI 2 surface model wenzow */
                    if (curPlaneNode->driverProc->pfIsVisible(curPlaneNode) == TRUE)
                    {
                        return (void *)&curPlaneNode->data.surfacePlane.surface;
                    }

                break;
                case PROPERTY_DRIVER_SURFACE:
                    if (curPlaneNode->type == PLANE_TYPE_SURFACE  && (DavinciDriver *)input == &curPlaneNode->data.surfacePlane.driver)
                    {
                        DBG_EXIT
                        return (void *)&curPlaneNode->data.surfacePlane.surface;
                    }
                break;
                
                case PROPERTY_DRIVER_PLANE:
                    if (curPlaneNode->type == PLANE_TYPE_SURFACE  && (DavinciDriver *)input == &curPlaneNode->data.surfacePlane.driver)
                    {
                        DBG_EXIT
                        return (void *)curPlaneNode;
                    }
                break;
                
                case PROPERTY_PLANEID_PLANE:
                    if (curPlaneNode->planeID == input)
                    {
                        DBG_EXIT
                        return (void *)curPlaneNode;
                    }
                break;
                case PROPERTY_NAME_DRIVER:
                    if (curPlaneNode->type == PLANE_TYPE_SURFACE && (strcmp((char *)(curPlaneNode->data.surfacePlane.driver.ansiName), (char *)input) == 0))
                    {
                        DBG_EXIT
                        return (void *)&curPlaneNode->data.surfacePlane.driver;
                    }
                break;
                case PROPERTY_NAME_PLANEID:
                    if (curPlaneNode->type == PLANE_TYPE_SURFACE && (strcmp((char *)(curPlaneNode->data.surfacePlane.driver.ansiName), (char *)input) == 0))
                    {
                        DBG_EXIT
                        return curPlaneNode->planeID;
                    }
                
                case PROPERTY_NULL_LOADINGPLANE:
                    if ((int)curPlaneNode->appID == DAVINCI_APP_ID_UNFREEZABLE)
                    {
                        DBG_EXIT
                        return (void *)curPlaneNode;
                    }
                break;
                default:
                    DBG((CVR_ERR, MOD_PLN, "getPlaneProperty:Invalid traverse propertyt\n"));
                break;             
            }
            curPlaneNode = curPlaneNode->next;         
        }
        curAppPlaneGroup = curAppPlaneGroup->next;
    }
    DBG_EXIT
    return NULL;
}
/* ************************************************************************ */

/* Critical section. Caller should take lock */
static DavinciDynamicPlaneNode* detachPlane(void *planeID)
{
    DavinciDynamicPlaneNode *prevPlaneNode = NULL;
    DavinciDynamicPlaneNode *currPlaneNode = NULL;
    DavinciDynamicPlaneNode *plane = NULL;
    DavinciApplicationPlaneGroup *appPlaneGroup = NULL;
    DBG_ENTER

    DBG((CVR_FRQ, MOD_PLN, "detachPlane: planeID = %p", planeID));
    plane = getPlane(planeID);
    if (plane == NULL)
    {
         DBG((CVR_ERR, MOD_PLN, "Invalid : planeID = %p", planeID));
         goto exit;
    }
    appPlaneGroup = getApplicationPlaneGroup(plane->appID);

    if (appPlaneGroup == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "detachPlane: Invalid App ID"));
        goto exit;
    }
    currPlaneNode = appPlaneGroup->first;
    while (currPlaneNode != NULL)
    {
        if (currPlaneNode->planeID == planeID)
        {
            break;
        }
        prevPlaneNode = currPlaneNode;
        currPlaneNode = currPlaneNode->next;
    }
    if (currPlaneNode == NULL)   /* plane not found */
    {
        DBG((CVR_ERR, MOD_PLN, "detachPlane: Plane Not Found\n"));
        goto exit;
    }
    else if(prevPlaneNode == NULL)   /* first Node */
    {
        appPlaneGroup->first = currPlaneNode->next;
        if (appPlaneGroup->first == NULL)
        {
            appPlaneGroup->last = NULL;  /* Only one node */
        }
    }
    else if (currPlaneNode == appPlaneGroup->last) /* last node */
    {
        prevPlaneNode->next = NULL;
        appPlaneGroup->last = prevPlaneNode;
    }
    else    
    {
        prevPlaneNode->next = currPlaneNode->next;
    }
    currPlaneNode->next = NULL; /* No longer valid */
    exit:
    DBG_EXIT
    return currPlaneNode;
}

/* ************************************************************************ */

static int32_t planeDriverDataCreate(DavinciCanvas *canvas, int32_t x, int32_t y,
                                    int32_t w, int32_t h)
{
     DavinciDynamicPlaneNode *plane = NULL;
    CDISurface * cdi = getSurface(canvas->driver);
    applicationPlaneGroupListLock();
    plane = getPlaneProperty(canvas->driver, PROPERTY_DRIVER_PLANE);
    canvas->planeID = plane->planeID;
    applicationPlaneGroupListUnLock();
    return CreateCanvas(sizeof(*canvas->driverData), cdi, canvas, x, y, w, h);
}

static int32_t planeDriverDataDestroy(DavinciCanvas *canvas)
{
    DBG_ENTER
    daVinciHEAP_free(canvas->driverData);
    DBG_EXIT
    return ERR_DAVINCI_OK;
}


/* ToDo: introduce a new lock */
static int32_t applicationPlaneGroupListLock()
{
    return cdi_refreshLock(0);  
}

static int32_t applicationPlaneGroupListUnLock()
{
    return cdi_refreshUnLock();
}
static int32_t planeDriverInit(DavinciDriver *drv, CDISurface *surface,
                    int32_t width, int32_t height, int32_t sidx, 
                    const uint8_t *planeName)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    USHORT len = 0;

    DBG_ENTER
    if (DavinciPlane_findPlaneDynamicDriver(planeName) != NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "planeDriverInit FAILED:plane name must be unique\n"));
        DBG_EXIT
        return ERR_DAVINCI_PLANE_DRIVER_NOT_UNIQUE;
    }
    
    len = strlen((char *)planeName);
    len++;  /* for the termination character */
    drv->ansiName = daVinciHEAP_allocate((int)len, DAVINCI_HEAP_USER_PLANE);
    if (drv->ansiName == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "planeDriverInit FAILED:OUT OF C_HEAP MEMORY"));
        DBG_EXIT
        return ERR_DAVINCI_NOMEM;
    }

    rc = ConnectSurface(drv, surface, width, height, sidx);
    if (rc != ERR_DAVINCI_OK)
    {
        daVinciHEAP_free((uint8_t *)drv->ansiName);
        DBG((CVR_ERR, MOD_PLN, "planeDriverInit FAILED:ConnectSurface returned error status %d\n",rc));
        DBG_EXIT
        return rc;
    }
    drv->type = DRIVER_TYPE_DYNAMIC_SURFACE;
    memset((uint8_t *)drv->ansiName, 0, len);
    strcpy((char *)drv->ansiName, (const char *)planeName);
    drv->pfCreate = planeDriverDataCreate;
    drv->modeType = DRIVER_MODE_EXCLUSIVE;
    drv->pfBytesPerPixel = BytesPerPixel1;
    drv->pfGetPixelFormat = GetPixelFormat1;
    drv->pfScreenFlip = ScreenFlip;
    drv->pfDestroy = planeDriverDataDestroy;
    drv->pfLock = planeHiddenSurfaceLock; /* Plane is hidden until it is initialized */
    drv->pfUnLock = planeHiddenSurfaceUnLock;
    drv->pfEnable = 0;
    DBG_EXIT
    return rc;
}



static void surfaceSetDisplayParams(CDISurface *surface, DavinciPlaneParams *planeParams)
{   
    surface->visible = FALSE; /* mark it as invisible till plane is created and cleared */
    surface->input.x = planeParams->inputWindow.x;
    surface->input.y = planeParams->inputWindow.y;
    surface->input.w = planeParams->inputWindow.width;
    surface->input.h = planeParams->inputWindow.height;
    surface->output.x = planeParams->outputWindow.x;
    surface->output.y = planeParams->outputWindow.y;
    surface->output.w = planeParams->outputWindow.width;
    surface->output.h = planeParams->outputWindow.height;
} 

/* Maintain plane list in ascending sorted order w.r.t  z-order.  
    If the z-order is same, new plane is inserted in ascending order w.r.t secondary zorder within the planes having same zorder.
    Caller should take the semaphore  */
static void addToPlaneList(DavinciDynamicPlaneNode *plane)
{
    DavinciApplicationPlaneGroup *appPlaneGroup = NULL;
    DavinciDynamicPlaneNode *curPlaneNode = NULL;
    DavinciDynamicPlaneNode *prevPlaneNode = NULL;

    DBG_ENTER

    appPlaneGroup = getApplicationPlaneGroup(plane->appID);

    if (appPlaneGroup == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "addToPlaneList: Invalid App ID"));
        goto exit;
    }
    if (appPlaneGroup->first == NULL) /* Empty list */
    {
        appPlaneGroup->first = plane;
        appPlaneGroup->last = plane;
        goto exit;
    }
    curPlaneNode = appPlaneGroup->first;
    while (curPlaneNode != NULL)
    {
        if (plane->zOrder <= curPlaneNode->zOrder) 
        {
            if (plane->zOrder != curPlaneNode->zOrder || plane->zOrderSecondary < curPlaneNode->zOrderSecondary)
            {
                if (prevPlaneNode == NULL) /* Insert  at begining */
                {
                    plane->next = curPlaneNode;
                    appPlaneGroup->first = plane;
                    break;
                }
                else
                {
                    prevPlaneNode->next = plane;
                    plane->next = curPlaneNode;
                    break;
                }
            }   
        }
        if (curPlaneNode->next == NULL)  /* Insert at the end */
        {
            curPlaneNode->next = plane;
            appPlaneGroup->last =plane;
            break;
        }
        prevPlaneNode = curPlaneNode;
        curPlaneNode =  curPlaneNode->next;        
    }
    exit:
    DBG_EXIT
}

/* Critical section. Caller should take lock */
static DavinciDynamicPlaneNode* getPlane(void *planeID)
{
    DavinciDynamicPlaneNode *retPlane = NULL;
    DBG_ENTER

    retPlane = getPlaneProperty(planeID, PROPERTY_PLANEID_PLANE);
    if (retPlane == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "getPlane FAILED:Invalid PlaneID %d\n",planeID));
        DBG_EXIT
    }
    return retPlane;
}

void *DavinciPlane_getPlaneIDFromSurfacePlaneName(uint8_t *name)
{
    void *planeID = NULL;
    DBG_ENTER
    applicationPlaneGroupListLock();
    planeID = getPlaneProperty((void *)name, PROPERTY_NAME_PLANEID);
    applicationPlaneGroupListUnLock();
    DBG_EXIT
    return planeID;
}

DavinciDriver *DavinciPlane_findPlaneDynamicDriver(const uint8_t *ansiName) /* FIXME: Protection - use plane semaphore */
{
    DavinciDriver *retDriver = NULL;
    DBG_ENTER
    applicationPlaneGroupListLock();
    retDriver = (DavinciDriver *)getPlaneProperty((void *) ansiName, PROPERTY_NAME_DRIVER);
    applicationPlaneGroupListUnLock();
    DBG_EXIT
    return retDriver;
}
static int32_t createColorPlane(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane)
{
    int32_t rc = ERR_DAVINCI_NOT_SUPPORTED; /* Colorplane not supported in HDI. Limited support in CDI */

    DBG_ENTER
#ifdef CDI_IMPLEMENTATION
    daVinci2D_GetOSDFormat(&plane->data.colorPlane.pixelFormat);
    plane->data.colorPlane.color = DAL_toPlatformColor(planeParams->color);
    plane->globalAlpha = (UBYTE)planeParams->globalAlpha;
    plane->data.colorPlane.visible = FALSE; /* Plane is hidden until it is initialized */
    plane->zOrder = planeParams->zOrder;
    plane->type = PLANE_TYPE_COLOR;
    plane->data.colorPlane.outputWindow.x = planeParams->outputWindow.x;
    plane->data.colorPlane.outputWindow.y = planeParams->outputWindow.y;
    plane->data.colorPlane.outputWindow.width = planeParams->outputWindow.width;
    plane->data.colorPlane.outputWindow.height = planeParams->outputWindow.height;
    switch(planeParams->compositionMode)
    {
        case COMPOSITION_MODE_SHADE:
            plane->blitOperation = BLITTER_OPERATION_SHADE_AREA;
            break;
        case COMPOSITION_MODE_FILL:
            plane->blitOperation = BLITTER_OPERATION_FILL_AREA;     /* we can have an intelligence that planes behind fillmodeplane need not to be painted(composited). */
            break;
        default:
            DBG((CVR_ERR, MOD_PLN, "Invalid Composition Mode: %ld\n", planeParams->compositionMode)); 
            return ERR_DAVINCI_BADPARAM;
    }
    rc = ERR_DAVINCI_OK;
#endif    
    DBG_EXIT    
    return rc;
}

static int32_t createSurfacePlane(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane)
{
    int32_t rc = ERR_DAVINCI_OK;
    CDISurface *cdiSurface = NULL;

    DBG_ENTER
    cdiSurface = &plane->data.surfacePlane.surface;
    rc = DAL_CreateSurface(cdiSurface, planeParams->size.width, planeParams->size.height, planeParams->name);
    cdiSurface->type = plane->data.surfacePlane.driver.type; /* FIXME: How can a surface type be the driver type */

    plane->zOrder = planeParams->zOrder;
    plane->type = PLANE_TYPE_SURFACE;
    plane->globalAlpha = (UBYTE)planeParams->globalAlpha;
#ifdef CDI_IMPLEMENTATION
    plane->blitOperation = BLITTER_OPERATION_RESIZE_AND_BLEND_AREA;
#endif
    rc = planeDriverInit(&plane->data.surfacePlane.driver, cdiSurface, planeParams->size.width, planeParams->size.height, cdiSurface->surfaceId, planeParams->name);
    if (rc == ERR_DAVINCI_OK)
    {
        surfaceSetDisplayParams(cdiSurface, planeParams);
    }
    else 
    {
        int32_t destroyStatus = ERR_DAVINCI_FAILED;
        destroyStatus = plane->driverProc->pfDestroy(plane);
        if (destroyStatus != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_PLN, "Trying to destroy surface, since plane creation failed. DAL_DestroySurface:FAILED rc is %d\n",rc));
        }
        DBG((CVR_ERR, MOD_PLN, "createSurfacePlane FAILED: rc = %d", rc));
    }
    
    DBG_EXIT
    return rc;
}
static void shutDownDriverProc(DavinciDynamicPlaneNode *plane)
{
    if (plane->driverProc != NULL)
    {
         daVinciHEAP_free(plane->driverProc);
    }
}
int32_t DavinciPlane_Create(DavinciPlaneParams *planeParams, void **planeID)
{
    int32_t rc = 0;
    DavinciDynamicPlaneNode *plane = NULL;

    DBG_ENTER
    if (planeParams == NULL)
    {
        DBG_EXIT
        DBG((CVR_ERR, MOD_PLN, "planeParams is NULL"));
        return ERR_DAVINCI_BADPARAM;
    }
    
    DBG((CVR_MJR, MOD_PLN, "Plane Params : InputWindow [x ,y,w,h] = [%d, %d, %d, %d] OutPutWindow [x, y, w, h] = [%d, %d, %d, %d]\n",planeParams->inputWindow.x,planeParams->inputWindow.y,
            planeParams->inputWindow.width,planeParams->inputWindow.height, planeParams->outputWindow.x, planeParams->outputWindow.y, planeParams->outputWindow.width, planeParams->outputWindow.height));
    DBG((CVR_MJR, MOD_PLN, "Plane Params contd: name = [%s] size.width = %ld size.height =%ld globalAlpha = %ld  zOrder = %ld type = %u color = %u  appID = %p\n",planeParams->name, planeParams->size.width,
            planeParams->size.height, planeParams->globalAlpha, planeParams->zOrder, planeParams->type, planeParams->color, planeParams->appID));

  /* For subtitles  application/module can create a plain to hold Extended HD subtitle 
       Ex: 100,500,1400,100 (resolution of video could be 1980*1080) , from subtitle prespective this is a valid location 
       In case of subtitle rendering , the input subtitle is proportinated to input resolution of EPG both in terms of position and size 
       and rendered 
       Ex: 100,500,1400,100 is propertinated to 1280*720 ( assuming input resolution is 720p) and that falls within 1280*720 and rendered
       Hence if input window for subttile application/module is more than EPG input resolution it should not be treated as error condition
       output window carries the proportinated value and hence it should fall within the screen bounds
  */
       
    if(
          ( (isCoordinatesWithinScreenBounds(planeParams->inputWindow.x, planeParams->inputWindow.y, planeParams->inputWindow.width, planeParams->inputWindow.height) == FALSE) &&
	      (planeParams->appID != (void*)DAVINCI_APP_ID_SUBTITLE)) || 
          ( isCoordinatesWithinScreenBounds(planeParams->outputWindow.x, planeParams->outputWindow.y, planeParams->outputWindow.width, planeParams->outputWindow.height) == FALSE)
       )
    {
        DBG((CVR_ERR, MOD_PLN, "Plane out of screen bounds create failed"));
        DBG_EXIT
        return ERR_DAVINCI_BADPARAM;
    }
    plane = daVinciHEAP_allocate(sizeof(*plane), DAVINCI_HEAP_USER_PLANE);
    if (plane == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "Allocation Failed: Out of memory"));
        DBG_EXIT
        return ERR_DAVINCI_NOMEM;
    }

    memset(plane, 0, sizeof(*plane));
    plane->appID = planeParams->appID;
    rc = initPlaneDriverProc(plane, planeParams);
    if (rc == ERR_DAVINCI_OK) 
    {
        rc = plane->driverProc->pfCreate(planeParams, plane);
        rc |= initializeLoadingPlane(plane, planeParams);
    }
    if (rc == ERR_DAVINCI_OK) 
    {
        applicationPlaneGroupListLock();
        plane->planeID = plane;
        plane->zOrderSecondary = getSecondaryZorder();
        addToPlaneList(plane);
        plane->driverProc->pfSetVisibility(plane, planeParams->visible);
        *planeID = plane->planeID;
        PRINT_PLANE_PROPERTIES(("New Plane created", plane));
        applicationPlaneGroupListUnLock();
        PROFILING_CREATE_PLANE(planeParams);
    }
    else
    {  
        *planeID = NULL; 
        if (plane != NULL) 
        {
            shutDownDriverProc( plane);
            shutdownLoadingPlane(plane);
            daVinciHEAP_free(plane);
        }      
    }
    DBG((CVR_MJR, MOD_PLN, "DavinciPlane_Create planeID = 0x%p ,status =%d \n", *planeID, rc));
    DBG_EXIT
    return rc;
}

int32_t DavinciPlane_Destroy(void *planeID)
{
    DavinciDynamicPlaneNode *plane = NULL;
    int32_t rc = ERR_DAVINCI_OK;
    DBG_ENTER
    if (planeID == NULL)
    {
        DBG_EXIT
        return ERR_DAVINCI_BADPARAM;
    }
    DBG((CVR_MJR, MOD_PLN, "DavinciPlane_Destroy:plane = %p \n",planeID));

    applicationPlaneGroupListLock();
    plane = detachPlane(planeID);

    
    if (plane == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "DavinciPlane_Destroy, FAILED Plane NULL"));
        applicationPlaneGroupListUnLock();
        return ERR_DAVINCI_FAILED;
    }
    plane->isFrozen = FALSE;    /* Visibility change will not reflect if plane is frozen */
    plane->driverProc->pfSetVisibility(plane, FALSE);
    applicationPlaneGroupListUnLock();
    PRINT_PLANE_PROPERTIES(("Destroying the plane", plane));
    PROFILING_DESTROY_PLANE(plane);
    rc = plane->driverProc->pfDestroy(plane);
    if (plane->backupData != NULL)
    {

        daVinciHEAP_free(plane->backupData);
    }
    markCanvasesOnPlaneDisposed(planeID);
    shutDownDriverProc( plane);
    shutdownLoadingPlane(plane);
    daVinciHEAP_free(plane);
    DBG_EXIT
    return rc;
}

int32_t DavinciPlane_SetVisibility(void *planeID, BOOLEAN visibility)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciDynamicPlaneNode *plane = NULL;

    DBG_ENTER
    applicationPlaneGroupListLock();
    plane = getPlane(planeID);
    if (plane == NULL)
    {  
        DBG((CVR_ERR, MOD_PLN, "DavinciPlane_SetVisibility:FAILED ,Plane Not Found\n")); 
        rc = ERR_DAVINCI_FAILED;  
        goto exit;
    }
    rc = plane->driverProc->pfSetVisibility(plane, visibility);
    PRINT_PLANE_PROPERTIES(("Plane Visibility change", plane));

    exit:
    applicationPlaneGroupListUnLock();
    DBG_EXIT
    return rc;
}

int32_t DavinciPlane_SetZOrder(void *planeID, int32_t zOrder)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciDynamicPlaneNode *plane = NULL;

    DBG_ENTER
    applicationPlaneGroupListLock();
    plane = getPlane(planeID);
    if (plane == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "DavinciPlane_SetZOrder->  Plane NULL"));
        rc = ERR_DAVINCI_BADPARAM;
        goto exit;
    }
    PRINT_PLANE_PROPERTIES(("Plane Zorder change", plane));
    if (plane->isFrozen == FALSE)
    {
        plane->zOrderSecondary = getSecondaryZorder();
        plane->zOrder = zOrder;
        addToPlaneList(detachPlane(planeID));
        plane->driverProc->pfupdateDirtyRect(plane);
    }
    else
    {
        plane->backupData->zOrderSecondary = getSecondaryZorder();
        plane->backupData->zOrder = zOrder;
    }

    exit:
    applicationPlaneGroupListUnLock();
    DBG_EXIT
    return rc;
}

int32_t DavinciPlane_SetPosition(void *planeID, int16_t x, int16_t y)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciDynamicPlaneNode *plane = NULL;

    DBG_ENTER
    applicationPlaneGroupListLock();
    plane = getPlane(planeID);
    if (plane == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "DavinciPlane_SetPosition->  Plane NULL"));
        rc = ERR_DAVINCI_BADPARAM;
        goto exit;
    }
    plane->driverProc->pfupdateDirtyRect(plane);
    rc = plane->driverProc->pfSetposition(plane, x, y);  
    plane->driverProc->pfupdateDirtyRect(plane);
    PRINT_PLANE_PROPERTIES(("Plane position change", plane));

    exit:
    applicationPlaneGroupListUnLock();
    DBG_EXIT
    return rc;
}

int32_t DavinciPlane_BringToFront(void *planeID, int32_t *newZOrder)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciDynamicPlaneNode *plane = NULL;
    DavinciApplicationPlaneGroup *appPlaneGroup =NULL;
    
    DBG_ENTER
    applicationPlaneGroupListLock();
    plane = getPlane(planeID);
    if (plane == NULL ||newZOrder == NULL )
    {
        DBG((CVR_ERR, MOD_PLN, "Bad input parameters planeID =[%p] , newZorder = [%p] ", planeID, newZOrder));
        rc = ERR_DAVINCI_BADPARAM;
        goto exit;
    }
    appPlaneGroup = getApplicationPlaneGroup(plane->appID);
    if (appPlaneGroup == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "DavinciPlane_BringToFront->  Application List NULL"));
        rc = ERR_DAVINCI_BADPARAM;
        goto exit;
    }
    if (plane->isFrozen == TRUE)    /* Plane in freeze state, return the new zorder  but dont change the list*/
    {
        *newZOrder = plane->backupData->zOrder = getMaxZorder(appPlaneGroup);
        plane->backupData->zOrderSecondary = getSecondaryZorder();
        goto exit;
    }
    *newZOrder = plane->zOrder = getMaxZorder(appPlaneGroup);
    plane->zOrderSecondary = getSecondaryZorder();
    plane = detachPlane(planeID);
    if (plane != NULL)
    {
        addToPlaneList(plane);
        plane->driverProc->pfupdateDirtyRect(plane);
    }
    else
    {
        DBG((CVR_ERR, MOD_PLN, "DavinciPlane_BringToFront  detachPlane failed %x ",planeID ));
        rc = ERR_DAVINCI_FAILED; 
    }
    
    PRINT_PLANE_PROPERTIES(("BringToFront", plane));

    exit:
    applicationPlaneGroupListUnLock();
    DBG_EXIT
    return rc;
}

int32_t DavinciPlane_SendToBack(void *planeID,  int32_t *newZOrder)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciDynamicPlaneNode *plane = NULL;
    DavinciApplicationPlaneGroup *appPlaneGroup =NULL;
     
    DBG_ENTER
    applicationPlaneGroupListLock();
    plane = getPlane(planeID);
    if (plane == NULL || newZOrder == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "Bad input parameters planeID =[%p] , newZorder = [%p] ", planeID, newZOrder));
        rc = ERR_DAVINCI_BADPARAM;
        goto exit;
    }
    appPlaneGroup = getApplicationPlaneGroup(plane->appID);
    if (appPlaneGroup == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "DavinciPlane_SendToBack->  Application List NULL"));
        rc = ERR_DAVINCI_BADPARAM;
        goto exit;
    }
    if (plane->isFrozen == TRUE)
    {
        *newZOrder = plane->backupData->zOrder = getMinZorder(appPlaneGroup);
        plane->backupData->zOrderSecondary = getMinSecondaryZorder(appPlaneGroup) -1; /* Since its the first plane its should be having least time*/
        goto exit;
    }
    *newZOrder = plane->zOrder = getMinZorder(appPlaneGroup);
    plane->zOrderSecondary = getMinSecondaryZorder(appPlaneGroup) -1;
    plane = detachPlane(planeID);
    if (plane != NULL)
    {
        plane->next = appPlaneGroup->first;  /* Add at the begining of list */
        appPlaneGroup->first = plane;
        plane->driverProc->pfupdateDirtyRect(plane);
    }
    else
    {
        DBG((CVR_ERR, MOD_PLN, "DavinciPlane_SendToBack  detachPlane failed %x ",planeID ));
        rc = ERR_DAVINCI_FAILED; 
    }
    PRINT_PLANE_PROPERTIES(("SendToBack", plane));

    exit:
    applicationPlaneGroupListUnLock();
    DBG_EXIT
    return rc;
}

int32_t DavinciPlane_SetColor(void *planeID, uint32_t color)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciDynamicPlaneNode *plane = NULL;

    DBG_ENTER
    applicationPlaneGroupListLock();
    plane = getPlane(planeID);
    if (plane == NULL || plane->type != PLANE_TYPE_COLOR)
    {
        DBG((CVR_ERR, MOD_PLN, "DavinciPlane_SetColor->Invalid arguments"));
        rc= ERR_DAVINCI_BADPARAM;
    }
    else
    { 
        plane->data.colorPlane.color = DAL_toPlatformColor(color);
        plane->driverProc->pfupdateDirtyRect(plane);
    }
    PRINT_PLANE_PROPERTIES(("SetColor", plane));
    applicationPlaneGroupListUnLock();
    DBG_EXIT
    return rc;
}

int32_t DavinciPlane_SetGlobalAlpha(void *planeID, UBYTE globalAlpha)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciDynamicPlaneNode *plane = NULL;

    DBG_ENTER
    applicationPlaneGroupListLock();
    plane = getPlane(planeID);
    if (plane == NULL )
    {
        DBG((CVR_ERR, MOD_PLN, "DavinciPlane_SetGlobalAlpha->Invalid arguments"));
        rc = ERR_DAVINCI_BADPARAM;
    }
    else
    {
        plane->globalAlpha = globalAlpha;
        plane->driverProc->pfupdateDirtyRect(plane);
        PRINT_PLANE_PROPERTIES(("SetGlobalAlpha", plane));
    }
    applicationPlaneGroupListUnLock();
    DBG_EXIT
    return rc;
}
int32_t DavinciPlane_MakePlaneFreezable(void *planeID, BOOLEAN enable)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciDynamicPlaneNode *plane = NULL;
    DBG_ENTER
    applicationPlaneGroupListLock();
    plane = getPlane(planeID);
    if (plane == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "Invalid argument planeID = %x",planeID));
        rc = ERR_DAVINCI_BADPARAM;  
        goto exit;
    }
    if (plane->backupData == NULL && enable == TRUE)
    {
        plane->backupData = daVinciHEAP_allocate(sizeof(DavinciPlaneBackupData), DAVINCI_HEAP_USER_PLANE);
        memset((void *)plane->backupData, 0, sizeof(DavinciPlaneBackupData));
        if (plane->backupData != NULL)
        {
           rc = plane->driverProc->pfMakeFreezable(plane, enable); 
        }
        if (plane->backupData == NULL || rc != ERR_DAVINCI_OK)
        {
            DBG((CVR_FTL, MOD_PLN, "Plane backbupData Allocation failed."));
            daVinciHEAP_free(plane->backupData);
            plane->backupData = NULL;
            rc = ERR_DAVINCI_NOMEM;
        }
    }
    else if (plane->backupData != NULL && enable == FALSE)
    {
        if (plane->isFrozen == TRUE)
        {
            rc = DavinciPlane_UnFreezePlane(plane->planeID);
        }
        rc = plane->driverProc->pfMakeFreezable(plane, enable); 
        daVinciHEAP_free(plane->backupData);
        plane->backupData = NULL;
        plane->isFrozen = FALSE;
    }
    else
    {
        DBG((CVR_FRQ, MOD_PLN, "Nothing to do: plane already in the requested state"));
    }
    PRINT_PLANE_PROPERTIES(("DavinciPlane_makePlaneFreezable", plane));
    exit:
    applicationPlaneGroupListUnLock();
    DBG_EXIT
    return rc;
}
int32_t DavinciPlane_UnFreezePlane(void *planeID)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciDynamicPlaneNode *plane = NULL;
    DBG_ENTER
    applicationPlaneGroupListLock();
    plane = getPlane(planeID);
    if (plane == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "Invalid argument planeID = %x",planeID));
        rc = ERR_DAVINCI_BADPARAM;   
        goto exit;
    }
    if (plane->isFrozen == TRUE && plane->backupData != NULL)
    {
        if (plane->zOrderSecondary != plane->backupData->zOrderSecondary) /* This condition indicates a there was a zorder related operation after freeze */
        {
            plane->zOrder = plane->backupData->zOrder;
            plane->zOrderSecondary = plane->backupData->zOrderSecondary;
            addToPlaneList(detachPlane(planeID));
        }
        rc = plane->driverProc->pfUnFreeze(plane);
        plane->isFrozen = FALSE;
    }
    else
    {
        DBG((CVR_FRQ, MOD_PLN, "Nothing to do: plane already in the requested state"));
    }
    PRINT_PLANE_PROPERTIES(("DavinciPlane_UnFreezePlane", plane));
    exit:
    applicationPlaneGroupListUnLock();
    DBG_EXIT
    return rc;
}
int32_t DavinciPlane_FreezePlane(void *planeID)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciDynamicPlaneNode *plane = NULL;
    DBG_ENTER
    applicationPlaneGroupListLock();
    plane = getPlane(planeID);
    if (plane == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "Invalid argument planeID = %x",planeID));
        rc = ERR_DAVINCI_BADPARAM;   
        goto exit;
    }
    if (plane->isFrozen == FALSE )
    {
        if (plane->backupData != NULL)
        {
            rc = plane->driverProc->pfFreeze(plane);
            plane->backupData->zOrder = plane->zOrder;
            plane->backupData->zOrderSecondary = plane->zOrderSecondary;
            plane->backupData->globalAlpha = plane->globalAlpha;
            plane->isFrozen = TRUE;
        }
        else
        {
            rc = ERR_DAVINCI_ILLEGAL_STATE;
            DBG((CVR_ERR, MOD_PLN, "Illegal state: Freeze failed since freeze functionality not enabled"));
        }
    }
    else
    {
        DBG((CVR_FRQ, MOD_PLN, "Nothing to do: plane already in the requested state"));
    }
    PRINT_PLANE_PROPERTIES(("DavinciPlane_FreezePlane", plane));   
    exit:
    applicationPlaneGroupListUnLock();
    DBG_EXIT
    return rc;
}
static BOOLEAN isSurfacePlaneVisible(DavinciDynamicPlaneNode *plane)
{
    BOOLEAN retValue = FALSE;
    DBG_ENTER
    if (plane != NULL)
    {
        if ( plane->data.surfacePlane.surface.visible == TRUE)
        {
            retValue = TRUE;
        }
    }
    DBG_EXIT
    return retValue;
}

static BOOLEAN isColorPlaneVisible(DavinciDynamicPlaneNode *plane)
{
    BOOLEAN retValue = FALSE;
    DBG_ENTER
    if (plane != NULL)
    {
        if (plane->data.colorPlane.visible == TRUE)
        {
            retValue = TRUE;
        }
    }
    DBG_EXIT
    return retValue;
}


int32_t DavinciPlane_GetParameters(void *planeID, DavinciPlaneParams *outPlaneParams)
{
    DavinciDynamicPlaneNode *plane = NULL;
    int32_t rc = ERR_DAVINCI_OK;
    DBG_ENTER
    applicationPlaneGroupListLock(); /* TODO: Use plane semaphore */
    
    DBG((CVR_MJR, MOD_PLN, "DavinciPlane_GetParameters: (%p)\n", planeID));
    plane = getPlane(planeID);
    if (plane == NULL)
    {
       rc = ERR_DAVINCI_BADPARAM;
       goto exit;
    }
    memset(outPlaneParams, 0, sizeof(*outPlaneParams)); 

    outPlaneParams->zOrder = plane->zOrder;
    outPlaneParams->globalAlpha = plane->globalAlpha;
    outPlaneParams->appID = plane->appID;
    if (plane->type == PLANE_TYPE_SURFACE)
    {
        outPlaneParams->type = PLANE_TYPE_SURFACE;
        outPlaneParams->name = (uint8_t *)plane->data.surfacePlane.driver.ansiName;
        outPlaneParams->inputWindow.x = (SHORT)plane->data.surfacePlane.surface.input.x;
        outPlaneParams->inputWindow.y =  (SHORT)plane->data.surfacePlane.surface.input.y;
        outPlaneParams->inputWindow.width =  (SHORT)plane->data.surfacePlane.surface.input.w;
        outPlaneParams->inputWindow.height =  (SHORT)plane->data.surfacePlane.surface.input.h;
        outPlaneParams->outputWindow.x =  (SHORT)plane->data.surfacePlane.surface.output.x;
        outPlaneParams->outputWindow.y =  (SHORT)plane->data.surfacePlane.surface.output.y;
        outPlaneParams->outputWindow.width =  (SHORT)plane->data.surfacePlane.surface.output.w;
        outPlaneParams->outputWindow.height=  (SHORT)plane->data.surfacePlane.surface.output.h;
        outPlaneParams->size.width = plane->data.surfacePlane.surface.pixWidth;
        outPlaneParams->size.height = plane->data.surfacePlane.surface.pixHeight;
        outPlaneParams->visible = plane->data.surfacePlane.surface.visible;
    }
    else if (plane->type == PLANE_TYPE_COLOR)
    {
        outPlaneParams->type = PLANE_TYPE_COLOR;
        outPlaneParams->inputWindow.width = plane->data.colorPlane.outputWindow.width;
        outPlaneParams->inputWindow.height = plane->data.colorPlane.outputWindow.height;
        outPlaneParams->outputWindow = plane->data.colorPlane.outputWindow;
        outPlaneParams->size.width = plane->data.colorPlane.outputWindow.width;
        outPlaneParams->size.height = plane->data.colorPlane.outputWindow.height;
        outPlaneParams->visible = plane->data.colorPlane.visible;
        outPlaneParams->color = plane->data.colorPlane.color;
    }
    else
    {
        rc = ERR_DAVINCI_BADPARAM;
        DBG((CVR_ERR, MOD_PLN, "DavinciPlane_GetParameters"));
    }

    exit:
    DBG_EXIT
    applicationPlaneGroupListUnLock();
    return rc;
}

/* Caller should take lock */
CDISurface * DavinciPlane_getSurfaceFromPlane(DavinciDynamicPlaneNode *plane)
{
    CDISurface *surface = NULL;

    DBG_ENTER
    if (plane != NULL && plane->type == PLANE_TYPE_SURFACE)
    {
        surface = &(plane->data.surfacePlane.surface);
    }
    DBG_EXIT
    return surface;
}

static int32_t initPlaneDriverProc(DavinciDynamicPlaneNode *plane, DavinciPlaneParams *planeParam)
{
     int32_t rc = ERR_DAVINCI_OK;
     DBG_ENTER

    plane->driverProc = daVinciHEAP_allocate(sizeof(DavinciDynamicPlaneDriverProc), DAVINCI_HEAP_USER_PLANE);
    if (plane->driverProc  == NULL)
    {

        rc =  ERR_DAVINCI_NOMEM;
    } 

    memset(plane->driverProc , 0, sizeof(DavinciDynamicPlaneDriverProc)); 
    
    switch (planeParam->type)
    {
        case PLANE_TYPE_SURFACE:
            plane->driverProc->pfCreate = createSurfacePlane;
            plane->driverProc->pfSetVisibility = setSurfacePlaneVisibility;
            plane->driverProc->pfIsVisible = isSurfacePlaneVisible;
            plane->driverProc->pfSetposition = setSurfacePlanePosition;
            plane->driverProc->pfupdateDirtyRect = updateSurfacePlaneDirtyRect;
            plane->driverProc->pfMakeFreezable = makeSurfacePlaneFreezable;
            plane->driverProc->pfFreeze = freezeSurfacePlane;
            plane->driverProc->pfUnFreeze = unFreezeSurfacePlane;
            plane->driverProc->pfCanRender = canRenderSurfacePlane;
            plane->driverProc->pfDestroy = destroySurfacePlane;
            plane->driverProc->pfGetOutputWindow = getSurfacePlaneOutputWindow;
            plane->driverProc->pfSetPlaneParams = setSurfacePlaneParams;
            break;
        case PLANE_TYPE_COLOR: 
            plane->driverProc->pfCreate = createColorPlane;
            plane->driverProc->pfSetVisibility = setColorPlaneVisibility;
            plane->driverProc->pfIsVisible = isColorPlaneVisible;
            plane->driverProc->pfSetposition = setColorPlanePosition;
            plane->driverProc->pfupdateDirtyRect = updateColorPlaneDirtyRect;
            plane->driverProc->pfMakeFreezable = makeColorPlaneFreezable;
            plane->driverProc->pfFreeze = freezeColorPlane;
            plane->driverProc->pfUnFreeze = unFreezeColorPlane;
            plane->driverProc->pfCanRender = canRenderColorPlane;
            plane->driverProc->pfDestroy = destroyColorPlane;
            plane->driverProc->pfGetOutputWindow = getColorPlaneOutputWindow;
            plane->driverProc->pfSetPlaneParams = setColorPlaneParams;
            break;
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
        case PLANE_TYPE_XEGL_STREAM:
            plane->driverProc->pfCreate = createXEGLStreamPlane;
            plane->driverProc->pfSetVisibility = setXEGLStreamPlaneVisibility;
            plane->driverProc->pfIsVisible = isXEGLStreamPlaneVisible;
            plane->driverProc->pfDestroy = destroyXEGLStreamPlane;
            plane->driverProc->pfCanRender = canRenderXEGLPlane;
            plane->driverProc->pfSetPlaneParams = setXEGLPlaneParams;
            break;
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

        default:
            rc =  ERR_DAVINCI_BADPARAM;
            DBG((CVR_ERR, MOD_PLN, "initPlaneDriverProc unknown plane type \n"));
            break;
    }
    DBG_EXIT
    return rc;
}

/* Sets the complete surface plane as dirty */
static void updateSurfacePlaneDirtyRect(DavinciDynamicPlaneNode *plane)
{
    CDISurface *surface = NULL;
    DavinciRect dirtyRect = {0};
    if (plane->driverProc->pfIsVisible(plane) == TRUE && plane->isFrozen == FALSE) /* Update only if unfreezed visible plane */
    {
        surface = DavinciPlane_getSurfaceFromPlane(plane);
        if (surface == NULL)    /* KW removal */
        {
            return ;
        }
        dirtyRect.width = (SHORT)surface->input.w;
        dirtyRect.height = (SHORT)surface->input.h;
        DAL_UpdatePlaneDirtyRect(dirtyRect, surface);
        surface->dirty = TRUE;
        SetOsdDirtyBit();
    }
}

/* Color plane does not have input window and hence no resize complications */
static void updateColorPlaneDirtyRect(DavinciDynamicPlaneNode *plane)
{
    if (plane->driverProc->pfIsVisible(plane) == TRUE && plane->isFrozen == FALSE) /* Update only if unfreezed visible plane */
    {
        CDI_Update_DirtyRect(plane->data.colorPlane.outputWindow);
        SetOsdDirtyBit();
    }
}
static int32_t setSurfacePlanePosition(DavinciDynamicPlaneNode *plane, int16_t x, int16_t y)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    
    if (plane == NULL || plane->type != PLANE_TYPE_SURFACE)
    {
        DBG((CVR_ERR, MOD_PLN, "setSurfacePlanePosition invalid arguments plane = %p type = %d", plane, plane->type));
        return rc;
    }
    if (isCoordinatesWithinScreenBounds( x, y, plane->data.surfacePlane.surface.output.w, plane->data.surfacePlane.surface.output.h) == TRUE)
    {
        plane->data.surfacePlane.surface.output.x = x;
        plane->data.surfacePlane.surface.output.y = y;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

static int32_t setColorPlanePosition(DavinciDynamicPlaneNode *plane, int16_t x, int16_t y)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    
    if (plane == NULL || plane->type != PLANE_TYPE_COLOR)
    {
        DBG((CVR_ERR, MOD_PLN, "setColorPlanePosition invalid arguments plane = %p type = %d", plane, plane->type));
        return rc;
    }
    if (isCoordinatesWithinScreenBounds(x, y, plane->data.colorPlane.outputWindow.width, plane->data.colorPlane.outputWindow.height) == TRUE)
    {
        plane->data.colorPlane.outputWindow.x = x;
        plane->data.colorPlane.outputWindow.y = y;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

static void addToApplicationPlaneGroupList(DavinciApplicationPlaneGroup *appPlaneGroup)
{
    DavinciApplicationPlaneGroup *curAppPlaneGroup = NULL;
    DavinciApplicationPlaneGroup *prevAppPlaneGroup = NULL;
    DBG_ENTER
    applicationPlaneGroupListLock();
    if (f_startAppPlaneGroupList == NULL)     /*empty List */
    {
        f_startAppPlaneGroupList = appPlaneGroup;
        DBG_EXIT
        goto exit;
    }
    curAppPlaneGroup = f_startAppPlaneGroupList;
    while (curAppPlaneGroup != NULL)
    {
        if (appPlaneGroup->zOrder < curAppPlaneGroup->zOrder) 
        {
            if (prevAppPlaneGroup == NULL) /* Insert  at begining */
            {
                appPlaneGroup->next = curAppPlaneGroup;
                f_startAppPlaneGroupList = appPlaneGroup;
            }
            else
            {
                prevAppPlaneGroup->next = appPlaneGroup;
                appPlaneGroup->next = curAppPlaneGroup;
            }
            break;
        }
        if (curAppPlaneGroup->next == NULL)  /* Insert at the end */
        {
            curAppPlaneGroup->next = appPlaneGroup;
            appPlaneGroup->next = NULL;
            break;
        }
        prevAppPlaneGroup = curAppPlaneGroup;
        curAppPlaneGroup =  curAppPlaneGroup->next; 
    }  

    exit:
    DBG((CVR_MJR, MOD_PLN, "New application plane group added  z-order = %d  appid = %d ", appPlaneGroup->zOrder, appPlaneGroup->appID));
    applicationPlaneGroupListUnLock();
}

/* Critical section: caller should have lock */
static DavinciApplicationPlaneGroup *getApplicationPlaneGroup(void *appID)
{
    DavinciApplicationPlaneGroup *curAppPlaneGroup = f_startAppPlaneGroupList;
    DBG_ENTER
    while (curAppPlaneGroup != NULL)
    {
        if (curAppPlaneGroup->appID == appID)
        {
            DBG_EXIT
            return curAppPlaneGroup;
        }
        curAppPlaneGroup =  curAppPlaneGroup->next;
    }
    DBG((CVR_ERR, MOD_PLN, "getApplicationPlaneGroup FAILED:Invalid appID %d\n",appID));
    DBG_EXIT
    return NULL;
}

int32_t DavinciPlane_createApplicationPlaneGroup(void *appID, int32_t zOrder)
{
     int32_t rc = ERR_DAVINCI_OK;
     DavinciApplicationPlaneGroup *appPlaneGroup = NULL;
     DBG_ENTER

    DBG((CVR_FRQ, MOD_PLN, "DavinciPlane_createApplicationPlaneGroup zOrder =  %d\n",zOrder));
    appPlaneGroup = daVinciHEAP_allocate(sizeof(*appPlaneGroup), DAVINCI_HEAP_USER_PLANE);
    if (appPlaneGroup == NULL)
    {
        DBG_EXIT
        return ERR_DAVINCI_NOMEM;
    }
    memset(appPlaneGroup , 0, sizeof(*appPlaneGroup));
    appPlaneGroup->appID = appID;
    appPlaneGroup->zOrder = zOrder;
    addToApplicationPlaneGroupList(appPlaneGroup);
    DBG_EXIT
    return rc;
}

static BOOLEAN isCoordinatesWithinScreenBounds(int16_t x, int16_t y, int16_t width, int16_t height)
{
    if ((x + width) >  osdresolution_getInputScreenWidth() ||
        (y + height) > osdresolution_getInputScreenHeight())
    {
        DBG((CVR_ERR, MOD_PLN, "DavinciPlane: isCoordinatesWithinScreenBounds failed  x = %d, y = %d , width = %d height = %d \n", x, y,  width, height));
        return FALSE;
    }
    return TRUE;
}

/* Function to override default blit operation of planes */
int32_t DavinciPlane_setBlitOperation(void *planeID,  uint32_t blitOperation)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciDynamicPlaneNode *plane = NULL;
    DBG_ENTER
    /* ToDo: illegal argument check for blitOperation. Currently not required since used  internally */ 
    plane = getPlane(planeID);
    if (plane != NULL)
    {
        plane->blitOperation = blitOperation;
    }
    else
    {
        DBG((CVR_ERR, MOD_DV3, "DavinciPlane_setBlitOperation: illegal arguments planeID = %p \n", planeID));
        rc = ERR_DAVINCI_BADPARAM;
    }
    return rc;
}
DavinciDynamicPlaneNode* DavinciPlane_getLoadingPlane()
{
    DavinciDynamicPlaneNode *plane = NULL;
    applicationPlaneGroupListLock();
    plane = (DavinciDynamicPlaneNode *)getPlaneProperty(NULL, PROPERTY_NULL_LOADINGPLANE);
    applicationPlaneGroupListUnLock();
    return plane;
}
static int32_t getSecondaryZorder()
{
    static int32_t counter = 0;
    if (counter == INT_MAX)
    {
        DBG((CVR_FTL, MOD_DV3, "getSecondaryZorder: A rare counter rollover"));
    }
    counter++;
    return counter;
}
static int32_t getMaxZorder(DavinciApplicationPlaneGroup *app)
{
    DavinciDynamicPlaneNode *plane = NULL;
    int32_t maxZorder = 0, tempZorder = 0;
    plane = app->first;
    while(plane != NULL)
    {
        tempZorder = plane->isFrozen ? plane->backupData->zOrder : plane->zOrder;
        if (tempZorder > maxZorder)
        {
            maxZorder = tempZorder;
        }
        plane = plane->next;
    }
    return maxZorder;
}
static int32_t getMinZorder(DavinciApplicationPlaneGroup *app)
{
    DavinciDynamicPlaneNode *plane = NULL;
    int32_t minZorder = INT_MAX, tempZorder = 0;    /*ToDo: get the max value from standard header file */
    plane = app->first;
    while(plane != NULL)
    {
        tempZorder = plane->isFrozen ? plane->backupData->zOrder : plane->zOrder;
        if (tempZorder < minZorder)
        {
            minZorder = tempZorder;
        }
        plane = plane->next;
    }
    return minZorder;
}
static int32_t getMinSecondaryZorder(DavinciApplicationPlaneGroup *app)
{
    DavinciDynamicPlaneNode *plane = NULL;
    uint32_t minTime = INT_MAX, tempTime = 0;    /*ToDo: get the max value from standard header file */
    plane = app->first;
    while(plane != NULL)
    {
        tempTime = plane->isFrozen ? plane->backupData->zOrderSecondary : plane->zOrderSecondary;
        if (tempTime < minTime)
        {
            minTime = tempTime;
        }
        plane = plane->next;
    }
    return minTime;
}

#ifdef GRAPHICS_MULTIPROCESS_FRAMEWORK
int32_t DavinciPlane_AlignAndGetPermanentPointer(void *planeID, void **pointer)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciDynamicPlaneNode *plane = NULL;
    uint32_t temp = 0;
    uint8_t *alignedPointer = NULL;

    if (planeID == NULL || pointer == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "Invalid argument planeID = %x, pointer:%p",planeID, pointer));
        return ERR_DAVINCI_BADPARAM;
    }
    
    applicationPlaneGroupListLock();
    plane = getPlane(planeID);

    if (plane->type != PLANE_TYPE_SURFACE)
    {
        rc = ERR_DAVINCI_NOT_SUPPORTED;
        goto exit;
    }

    *pointer = daVinciHEAP_lock(plane->data.surfacePlane.surface.bmhandle);

#ifdef GRAPHICS_ALIGNMENT_PAGESIZE  
	temp  = (uint32_t)*pointer;
    alignedPointer = (uint8_t *)(temp + (GRAPHICS_ALIGNMENT_PAGESIZE - (temp % GRAPHICS_ALIGNMENT_PAGESIZE)));
    *pointer = (void*) alignedPointer;
    plane->data.surfacePlane.surface.permanentAlignedPointer = alignedPointer;
    /* TODO: TIP: If last few lines are dirty (junk/corrupted), memset this memory here to solve the problem */
#endif


    DBG((CVR_MJR, MOD_PLN, "DavinciPlane_AlignAndGetPermanentPointer planeID = %x, pointer:0x%08X", planeID, *pointer));

	exit:
    applicationPlaneGroupListUnLock();
    return rc;
}
#endif

int32_t DavinciPlane_ReleasePointer(void *planeID)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciDynamicPlaneNode *plane = NULL;
    applicationPlaneGroupListLock();
    plane = getPlane(planeID);
    if (plane != NULL)
    {
        if (plane->type == PLANE_TYPE_SURFACE)
        {
            daVinciHEAP_unlock(plane->data.surfacePlane.surface.bmhandle);
        }
        else
        {
            rc = ERR_DAVINCI_NOT_SUPPORTED;
        }
    }
    else
    {
        DBG((CVR_ERR, MOD_PLN, "Invalid argument planeID = %x",planeID));
        rc = ERR_DAVINCI_BADPARAM;   
    }
    DBG((CVR_MJR, MOD_PLN, "DavinciPlane_ReleasePointer planeID = %x", planeID));
    applicationPlaneGroupListUnLock();
    return rc;
}

int32_t DavinciPlane_SetPlaneParams(DavinciPlaneParams *planeParams, void *planeID , DAVINCI_PLANEPARAMS_PROP_ID *planeParamId)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciDynamicPlaneNode *plane = NULL;

    DBG_ENTER
    applicationPlaneGroupListLock();
    plane = getPlane(planeID);
    if (plane == NULL)
    {  
        DBG((CVR_ERR, MOD_PLN, "DavinciPlane_SetPlaneParams:FAILED ,Plane Not Found\n")); 
        rc = ERR_DAVINCI_FAILED;  
        goto exit;
    }
    rc = plane->driverProc->pfSetPlaneParams(planeParams, plane, planeParamId);
	DBG((CVR_FRQ, MOD_PLN, "DavinciPlane_SetPlaneParams:rc = %x \n",rc)); 
    exit:
    applicationPlaneGroupListUnLock();
    DBG_EXIT
    return rc;
}

#ifdef GRAPHICS_DEBUG
static void printPlaneProperties(char *msg, DavinciDynamicPlaneNode *plane)
{
    if (plane == NULL)
    {
        return;
    }
    DBG((CVR_FRQ, MOD_PLN, " **** %s **** " , msg));
    DBG((CVR_FRQ, MOD_PLN, "  planeID = %p " ,  plane->planeID));
    DBG((CVR_FRQ, MOD_PLN, " GlobalAlpha = %ld  zOrder = %ld type = %u   appID = %p \n",plane->globalAlpha, plane->zOrder, plane->type, plane->appID));
    switch (plane->type)
    {
        case PLANE_TYPE_SURFACE:
            DBG((CVR_FRQ, MOD_PLN, "name = %s ,Surface Plane : InputWindow [x ,y,w,h] = [%d, %d, %d, %d] OutPutWindow [x, y, w, h] = [%d, %d, %d, %d] size = [%d  %d]  visibility = %d *** END",plane->data.surfacePlane.driver.ansiName,
            plane->data.surfacePlane.surface.input.x, plane->data.surfacePlane.surface.input.y, plane->data.surfacePlane.surface.input.w,plane->data.surfacePlane.surface.input.h, plane->data.surfacePlane.surface.output.x, 
            plane->data.surfacePlane.surface.output.y, plane->data.surfacePlane.surface.output.w, plane->data.surfacePlane.surface.output.h, plane->data.surfacePlane.surface.pixWidth,  plane->data.surfacePlane.surface.pixHeight, plane->data.surfacePlane.surface.visible));
            break;
            
        case PLANE_TYPE_COLOR:
            DBG((CVR_FRQ, MOD_PLN, "Color Plane : output window: [x, y, w, h] = [%d %d %d %d]  color = %u  visibility = %d *** END", plane->data.colorPlane.outputWindow.x, plane->data.colorPlane.outputWindow.y,
            plane->data.colorPlane.outputWindow.width, plane->data.colorPlane.outputWindow.height, plane->data.colorPlane.color, plane->data.colorPlane.visible));
            break;

#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
        case PLANE_TYPE_XEGL_STREAM:
            DBG((CVR_FRQ, MOD_PLN, "XEGL Plane : InputWindow [x ,y,w,h] = [%d, %d, %d, %d] OutPutWindow [x, y, w, h] = [%d, %d, %d, %d] visibility = %d *** END",
                              plane->planeWindow.input.x, plane->planeWindow.input.y, plane->planeWindow.input.width,plane->planeWindow.input.height, 
                              plane->planeWindow.output.x,plane->planeWindow.output.y, plane->planeWindow.output.width, plane->planeWindow.output.height, 
                              plane->data.xeglStreamPlane.visible));
            break;
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
        default:
             DBG((CVR_FRQ, MOD_PLN, " Invalid plane type"));
             break;
    } 
}

static DavinciDynamicPlaneNode* DavinciPlane_getNextPlane(DavinciApplicationPlaneGroup *appPlaneGroup)
{
    static BOOLEAN iteratorReset = TRUE;
    static DavinciDynamicPlaneNode *curPlaneNode = NULL;
    DavinciDynamicPlaneNode *nextActivePlaneNode = NULL;

    if (appPlaneGroup->first == NULL)
    {
        nextActivePlaneNode = NULL;
        iteratorReset = TRUE; /* No more nodes found */
        goto exit;
    }

    if(iteratorReset == TRUE)
    {
       curPlaneNode = appPlaneGroup->first;
       iteratorReset = FALSE;
    }

    while (curPlaneNode != NULL)
    {
        {     
            nextActivePlaneNode = curPlaneNode;
            curPlaneNode = curPlaneNode->next;
            goto exit;
        }
    }
    iteratorReset = TRUE; /* No more nodes found */
    
    exit:
    return nextActivePlaneNode;
}

void printPlaneList(void)
{
    DavinciDynamicPlaneNode *plane = NULL;
    DavinciApplicationPlaneGroup *appPlaneGroup = NULL;
   
    DBG((CVR_FRQ, MOD_PLN,"\n\n\n***************printPlaneList Start ***************\n\n"));
    
    appPlaneGroup = DavinciPlane_getNextApplicationPlaneGroup();
    while (appPlaneGroup != NULL)
    {
        DBG((CVR_FRQ, MOD_PLN,"appPlaneGroup = %p APPID  %d GROUP Z-ORDER %d \n",appPlaneGroup,appPlaneGroup->appID, appPlaneGroup->zOrder));
        plane = DavinciPlane_getNextPlane(appPlaneGroup);   
        while (plane != NULL)
        {           
            DBG((CVR_FRQ, MOD_PLN, "planeID = %p " ,  plane->planeID));
            DBG((CVR_FRQ, MOD_PLN, "GlobalAlpha = %ld  zOrder = %ld type = %u  appID = %p FreezeStatus = %d",plane->globalAlpha, plane->zOrder, plane->type, plane->appID, plane->isFrozen));
            switch (plane->type)
            {
                case PLANE_TYPE_SURFACE:
                    DBG((CVR_FRQ, MOD_PLN, "name = %s ,Surface Plane : InputWindow [x ,y,w,h] = [%d, %d, %d, %d] OutPutWindow [x, y, w, h] = [%d, %d, %d, %d] size = [%d  %d]  visibility = %d  *** END\n\n",plane->data.surfacePlane.driver.ansiName,
                    plane->data.surfacePlane.surface.input.x, plane->data.surfacePlane.surface.input.y, plane->data.surfacePlane.surface.input.w,plane->data.surfacePlane.surface.input.h, plane->data.surfacePlane.surface.output.x, 
                    plane->data.surfacePlane.surface.output.y, plane->data.surfacePlane.surface.output.w, plane->data.surfacePlane.surface.output.h, plane->data.surfacePlane.surface.pixWidth,  plane->data.surfacePlane.surface.pixHeight, plane->data.surfacePlane.surface.visible));
                    break;
                    
                case PLANE_TYPE_COLOR:
                    DBG((CVR_FRQ, MOD_PLN, "Color Plane : output window: [x, y, w, h] = [%d %d %d %d]  color = %u  visibility = %d *** END\n\n", plane->data.colorPlane.outputWindow.x, plane->data.colorPlane.outputWindow.y,
                    plane->data.colorPlane.outputWindow.width, plane->data.colorPlane.outputWindow.height, plane->data.colorPlane.color, plane->data.colorPlane.visible));
                    break;

#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
                case PLANE_TYPE_XEGL_STREAM:
                    DBG((CVR_FRQ, MOD_PLN, "XEGL Plane : InputWindow [x ,y,w,h] = [%d, %d, %d, %d] OutPutWindow [x, y, w, h] = [%d, %d, %d, %d] visibility = %d *** END\n\n",
                                      plane->planeWindow.input.x, plane->planeWindow.input.y, plane->planeWindow.input.width,plane->planeWindow.input.height, 
                                      plane->planeWindow.output.x,plane->planeWindow.output.y, plane->planeWindow.output.width, plane->planeWindow.output.height, 
                                      plane->data.xeglStreamPlane.visible));
                    break;
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
                default:
                     DBG((CVR_FRQ, MOD_PLN, " Invalid plane type"));
                     break;
            }
            plane = DavinciPlane_getNextPlane(appPlaneGroup);
        }
        appPlaneGroup = DavinciPlane_getNextApplicationPlaneGroup();
    }
    
    DBG((CVR_FRQ, MOD_PLN,"\n\n***************printPlaneList END ***************\n\n\n "));
}

#endif

