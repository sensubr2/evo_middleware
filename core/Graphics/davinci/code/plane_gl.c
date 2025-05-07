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
#include "egladapter.h"


extern DV3D_STATUS dv3d_renderPlane(unsigned int planeId, float fElapsedTime);
#define GRAPHICS_DEBUG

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
    PROPERTY_DRIVER_PLANE = 4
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
extern  uint32_t getGLPlaneTexId(DavinciCanvas *canvas);
extern DV3_EGL_SURFACE* getPixmapSurface(DavinciCanvas *canvas);



static int32_t applicationPlaneGroupListLock(void);
static int32_t applicationPlaneGroupListUnLock(void);

static int32_t planeDriverInit(DavinciDriver *drv, CDISurface *surface, int32_t width, int32_t height, int32_t sidx, const uint8_t *planeName);
static void planeDriverDeinit(DavinciDriver *driver);
static void surfaceSetDisplayParams(CDISurface *surface, DavinciPlaneParams *planeParams);
static void addToPlaneList(DavinciDynamicPlaneNode *planeNode);
static void changeVisibilityDriverFunctions(DavinciDynamicPlaneNode *plane, BOOLEAN visibility);
static int32_t createSurfacePlane(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane);
static int32_t createColorPlane(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane);
static int32_t setColorPlaneVisibility(DavinciDynamicPlaneNode *plane, BOOLEAN visibility);
static int32_t setSurfacePlaneVisibility(DavinciDynamicPlaneNode *plane, BOOLEAN visibility);
static void updateSurfacePlaneDirtyRect(DavinciDynamicPlaneNode *plane);
static void updateColorPlaneDirtyRect(DavinciDynamicPlaneNode *plane);
static int32_t setSurfacePlanePosition(DavinciDynamicPlaneNode *plane, int16_t x, int16_t y);
static int32_t setColorPlanePosition(DavinciDynamicPlaneNode *plane, int16_t x, int16_t y);
static int32_t initPlaneDriverProc(DavinciDynamicPlaneNode *plane, DavinciPlaneParams *planeParam);
static void* getPlaneProperty(void *input, DAVINCI_PLANE_PROPERTY_TYPE property);
static DavinciApplicationPlaneGroup *getApplicationPlaneGroup(void *appID);
static void addToApplicationPlaneGroupList(DavinciApplicationPlaneGroup *appPlaneGroup);
static BOOLEAN isCoordinatesWithinScreenBounds(int16_t x, int16_t y, int16_t width, int16_t height);

static int32_t setGLScenePlanePosition(DavinciDynamicPlaneNode *plane, int16_t x, int16_t y);
static void updateGLScenePlaneDirtyRect(DavinciDynamicPlaneNode *plane);



#ifdef GRAPHICS_DEBUG
static void printPlaneProperties(char *msg, DavinciDynamicPlaneNode *plane);
#endif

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
        if (curPlaneNode->driverProc->pfIsVisible(curPlaneNode) == TRUE)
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
            surface = DavinciPlane_getSurfaceFromPlane(curPlaneNode);
            if ((surface != NULL ) && (curPlaneNode->driverProc->pfIsVisible(curPlaneNode) == TRUE))
            {

            
#ifdef ENABLE_DV3_OPENGL_MODE
        daVinciPixmapMgr_Unlock(surface->bmhandle);
#else
        daVinciHEAP_unlock(surface->bmhandle); /* Lock the surface memory.. Released at the end of refresh */
#endif            

                surface->mem[0] = NULL;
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

//createCanvas API of Surface Plane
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

uint32_t getGLPlaneTexId(DavinciCanvas *canvas)
{
	DV3_EGL_SURFACE *egl_pixmap_surface = 0;
	egl_pixmap_surface = getPixmapSurface(canvas);
	if (egl_pixmap_surface)
	{
		EGLAdapter_NewTargetTexture2DOES(0/*dummy*/, egl_pixmap_surface);
		return egl_pixmap_surface->textureId;
	}
	return 0;
}

DV3_EGL_SURFACE* getPixmapSurface(DavinciCanvas *canvas)
{
	DV3_EGL_SURFACE *egl_pixmap_surface = 0;
	CDISurface *surface = 0;
	surface = (CDISurface*)canvas->driverData->implementationData;
	
	if(surface)
	{
		egl_pixmap_surface = daVinciPixmapMgr_GetDv3EGLSurface(surface->bmhandle);
	}
	
	return egl_pixmap_surface;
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
    len++;    /* for the termination character */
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
    memset((uint8_t*)drv->ansiName, 0, len);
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

static void planeDriverDeinit(DavinciDriver *driver)
{
    if(driver != NULL && driver->ansiName != NULL)
    {
        daVinciHEAP_free((uint8_t*)driver->ansiName);
    }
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
    If the z-order is same, new plane is inserted after all the existing planes having same z-order 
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
        if (plane->zOrder < curPlaneNode->zOrder) 
        {
            if (prevPlaneNode == NULL) /* Insert  at begining */
            {
                plane->next = curPlaneNode;
                appPlaneGroup->first = plane;
            }
            else
            {
                prevPlaneNode->next = plane;
                plane->next = curPlaneNode;
            }
            break;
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
    plane->blitOperation = BLITTER_OPERATION_SHADE_AREA;
    rc = ERR_DAVINCI_OK;
#endif    
    DBG_EXIT    
    return rc;
}

static int32_t createGLScenePlane(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane)
{
    int32_t rc = ERR_DAVINCI_OK;

    DBG_ENTER
#ifdef HDI_IMPLEMENTATION
    return ERR_DAVINCI_NOT_SUPPORTED;
#endif
    daVinci2D_GetOSDFormat(&plane->data.glScenePlane.pixelFormat);
    plane->globalAlpha = (UBYTE)planeParams->globalAlpha;
    plane->data.glScenePlane.visible = FALSE; /* Plane is hidden until it is initialized */
    plane->zOrder = planeParams->zOrder;
    plane->type = PLANE_TYPE_GL_SCENE;
    plane->data.glScenePlane.outputWindow.x = planeParams->outputWindow.x;
    plane->data.glScenePlane.outputWindow.y = planeParams->outputWindow.y;
    plane->data.glScenePlane.outputWindow.width = planeParams->outputWindow.width;
    plane->data.glScenePlane.outputWindow.height = planeParams->outputWindow.height;
    plane->blitOperation = BLITTER_OPERATION_RESIZE_AND_BLEND_AREA;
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
#ifdef ENABLE_DV3_OPENGL_MODE
        //Get the corrected width
        planeParams->size.width = daVinciPixmapMgr_GetWidth(cdiSurface->bmhandle); 
        planeParams->size.height = daVinciPixmapMgr_GetHeight(cdiSurface->bmhandle);
#endif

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
        planeDriverDeinit(&plane->data.surfacePlane.driver);
        destroyStatus = DAL_DestroySurface(cdiSurface);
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
  
    if (isCoordinatesWithinScreenBounds(planeParams->inputWindow.x, planeParams->inputWindow.y, planeParams->inputWindow.width, planeParams->inputWindow.height) == FALSE ||
        isCoordinatesWithinScreenBounds(planeParams->outputWindow.x, planeParams->outputWindow.y, planeParams->outputWindow.width, planeParams->outputWindow.height) == FALSE)
    {
    
        DBG((CVR_ERR, MOD_PLN, "Plane out of screen bounds create failed\n"));
        DBG_EXIT
        return ERR_DAVINCI_BADPARAM;
    }
    plane = daVinciHEAP_allocate(sizeof(*plane), DAVINCI_HEAP_USER_PLANE);
    if (plane == NULL)
    {
    
        DBG((CVR_ERR, MOD_PLN, "Allocation Failed: Out of memory\n"));
        DBG_EXIT
        return ERR_DAVINCI_NOMEM;
    }

    memset(plane, 0, sizeof(*plane));
    plane->appID = planeParams->appID;
    rc = initPlaneDriverProc(plane, planeParams);
    if (rc == ERR_DAVINCI_OK) 
    {
        rc = plane->driverProc->pfCreate(planeParams, plane);
    }
    if (rc == ERR_DAVINCI_OK) 
    {
        applicationPlaneGroupListLock();
        plane->planeID = plane;
        addToPlaneList(plane);
        plane->driverProc->pfSetVisibility(plane, planeParams->visible);
        *planeID = plane->planeID;
        PRINT_PLANE_PROPERTIES(("New Plane created", plane));
        applicationPlaneGroupListUnLock();
    }
    else
    {  
        *planeID = NULL; 
        if (plane != NULL) 
        {
            shutDownDriverProc( plane);
            daVinciHEAP_free(plane);
        }      
    }
    DBG((CVR_MJR, MOD_PLN, "DavinciPlane_Create planeID = 0x%x ,status =%d \n", *planeID, rc));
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
    DavinciPlane_SetVisibility(planeID, FALSE);

    applicationPlaneGroupListLock();
    plane = detachPlane(planeID);
    applicationPlaneGroupListUnLock();

    DBG((CVR_MJR, MOD_PLN, "DavinciPlane_Destroy:plane = %u\n",planeID));
    
    if (plane == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "DavinciPlane_Destroy, FAILED Plane NULL"));
        return ERR_DAVINCI_FAILED;
    }
    PRINT_PLANE_PROPERTIES(("Destroying the plane", plane));
    if (plane->type == PLANE_TYPE_SURFACE)
    {
        DBG((CVR_MJR, MOD_PLN, "DavinciPlane_Destroy: Surface: Id = %d ",plane->data.surfacePlane.surface.surfaceId));

        rc = DAL_DestroySurface(&plane->data.surfacePlane.surface);        /* free surface (or buffer in CDI) */
        planeDriverDeinit(&plane->data.surfacePlane.driver);
    }
    markCanvasesOnPlaneDisposed(planeID);
    shutDownDriverProc( plane);
    daVinciHEAP_free(plane);
    DBG_EXIT
    return rc;
}


static void changeVisibilityDriverFunctions(DavinciDynamicPlaneNode *plane, BOOLEAN visibility)
{
    if (visibility == TRUE)
    {
        plane->data.surfacePlane.driver.pfLock = planeVisibleSurfaceLock;
        plane->data.surfacePlane.driver.pfUnLock = planeVisibleSurfaceUnLock;
    }
    else
    {
        plane->data.surfacePlane.driver.pfLock = planeHiddenSurfaceLock;
        plane->data.surfacePlane.driver.pfUnLock = planeHiddenSurfaceUnLock;
    }
}

static int32_t setColorPlaneVisibility(DavinciDynamicPlaneNode *plane, BOOLEAN visibility)
{
    int32_t rc = ERR_DAVINCI_OK;
    
    if (visibility == plane->data.colorPlane.visible)
    {
        DBG((CVR_FRQ, MOD_PLN, "setColorPlaneVisibility(%d) -  visibility status of color plane not changed\n",plane->planeID));
        return rc;  /* visibility status not changed */
    }
    plane->data.colorPlane.visible = visibility;
    CDI_Update_DirtyRect(plane->data.colorPlane.outputWindow);
    SetOsdDirtyBit();
    return rc;
}
static int32_t setGLScenePlaneVisibility(DavinciDynamicPlaneNode *plane, BOOLEAN visibility)
{
    int32_t rc = ERR_DAVINCI_OK;
    
    if (visibility == plane->data.glScenePlane.visible)
    {
        DBG((CVR_FRQ, MOD_PLN, "setglScenePlaneVisibility(%d) -  visibility status of %x glScene plane not changed\n",visibility,plane->planeID));
        return rc;  /* visibility status not changed */
    }
    plane->data.glScenePlane.visible = visibility;
   // CDI_Update_DirtyRect(plane->data.glScenePlane.outputWindow);
   // SetOsdDirtyBit();
    return rc;
}

static int32_t setSurfacePlaneVisibility(DavinciDynamicPlaneNode *plane, BOOLEAN visibility)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciRect dirtyRect = {0};
    
    if (visibility == plane->data.surfacePlane.surface.visible)
    {
        DBG((CVR_FRQ, MOD_PLN, "setSurfacePlaneVisibility(%d) -  visibility status of surface plane not changed\n",plane->planeID));
        return rc;  /* visibility status not changed */
    }
    changeVisibilityDriverFunctions(plane, visibility);
    plane->data.surfacePlane.surface.visible = visibility;
    
    dirtyRect.width = (SHORT)plane->data.surfacePlane.surface.input.w;
    dirtyRect.height = (SHORT)plane->data.surfacePlane.surface.input.h;
    DAL_UpdatePlaneDirtyRect(dirtyRect, &(plane->data.surfacePlane.surface));
    plane->data.surfacePlane.surface.dirty = TRUE;
    SetOsdDirtyBit();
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
    plane = detachPlane(planeID);
    if (plane == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "DavinciPlane_SetZOrder->  Plane NULL"));
        rc = ERR_DAVINCI_BADPARAM;
        goto exit;
    }
    PRINT_PLANE_PROPERTIES(("Plane Zorder change", plane));
    plane->zOrder = zOrder;
    addToPlaneList(plane);
    plane->driverProc->pfupdateDirtyRect(plane);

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
    if (appPlaneGroup->last != NULL)
    {
        *newZOrder = plane->zOrder = appPlaneGroup->last->zOrder;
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
    }
    PRINT_PLANE_PROPERTIES(("BringToFront", plane));

    exit:
    applicationPlaneGroupListUnLock();
    DBG_EXIT
    return rc;
}

int32_t DavinciPlane_SendToBack(void *planeID, int32_t *newZOrder)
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
    if (appPlaneGroup->first != NULL)
    {
        *newZOrder = plane->zOrder = appPlaneGroup->first->zOrder;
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
static BOOLEAN isGLScenePlaneVisible(DavinciDynamicPlaneNode *plane)
{
    BOOLEAN retValue = FALSE;
    DBG_ENTER
    if (plane != NULL)
    {
        if (plane->data.glScenePlane.visible == TRUE)
        {
            retValue = TRUE;
        }
    }
    DBG_EXIT
    return retValue;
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
       	case PLANE_TYPE_GL_SCENE:
			DBG((CVR_FRQ, MOD_PLN, "Scene Plane : output window: [x, y, w, h] = [%d %d %d %d]    visibility = %d *** END", plane->data.glScenePlane.outputWindow.x, plane->data.glScenePlane.outputWindow.y,
			plane->data.glScenePlane.outputWindow.width, plane->data.glScenePlane.outputWindow.height, plane->data.glScenePlane.visible));
			break;

        default:
             DBG((CVR_FRQ, MOD_PLN, " Invalid plane type"));
             break;
    } 
}
#endif

int32_t DavinciPlane_GetParameters(void *planeID, DavinciPlaneParams *outPlaneParams)
{
    DavinciDynamicPlaneNode *plane = NULL;
    int32_t rc = ERR_DAVINCI_OK;
    DBG_ENTER
    applicationPlaneGroupListLock(); /* TODO: Use plane semaphore */
    
    DBG((CVR_MJR, MOD_PLN, "DavinciPlane_GetParameters: (%d)\n", planeID));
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
	else if (plane->type == PLANE_TYPE_GL_SCENE)
    {
        outPlaneParams->type = PLANE_TYPE_GL_SCENE;
        outPlaneParams->inputWindow.width = plane->data.glScenePlane.outputWindow.width;
        outPlaneParams->inputWindow.height = plane->data.glScenePlane.outputWindow.height;
        outPlaneParams->outputWindow = plane->data.glScenePlane.outputWindow;
        outPlaneParams->size.width = plane->data.glScenePlane.outputWindow.width;
        outPlaneParams->size.height = plane->data.glScenePlane.outputWindow.height;
        outPlaneParams->visible = plane->data.glScenePlane.visible;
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
    switch (planeParam->type)
    {
        case PLANE_TYPE_SURFACE:
            plane->driverProc->pfCreate = createSurfacePlane;
            plane->driverProc->pfSetVisibility = setSurfacePlaneVisibility;
            plane->driverProc->pfIsVisible = isSurfacePlaneVisible;
            plane->driverProc->pfSetposition = setSurfacePlanePosition;
            plane->driverProc->pfupdateDirtyRect = updateSurfacePlaneDirtyRect;
			plane->driverProc->pfrenderer = NULL;
            break;
        case PLANE_TYPE_COLOR: 
            plane->driverProc->pfCreate = createColorPlane;
            plane->driverProc->pfSetVisibility = setColorPlaneVisibility;
            plane->driverProc->pfIsVisible = isColorPlaneVisible;
            plane->driverProc->pfSetposition = setColorPlanePosition;
            plane->driverProc->pfupdateDirtyRect = updateColorPlaneDirtyRect;
			plane->driverProc->pfrenderer = NULL;
            break;
		case PLANE_TYPE_GL_SCENE: 
			plane->driverProc->pfCreate = createGLScenePlane;
			plane->driverProc->pfSetVisibility = setGLScenePlaneVisibility;
			plane->driverProc->pfIsVisible = isGLScenePlaneVisible;
			plane->driverProc->pfSetposition = setGLScenePlanePosition;
			plane->driverProc->pfupdateDirtyRect = updateGLScenePlaneDirtyRect;
			plane->driverProc->pfrenderer = dv3d_renderPlane;
            break;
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
    if (plane->driverProc->pfIsVisible(plane) == TRUE) /* Update only if visible */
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
    if (plane->driverProc->pfIsVisible(plane) == TRUE) /* Update only if visible */
    {
        CDI_Update_DirtyRect(plane->data.colorPlane.outputWindow);
        SetOsdDirtyBit();
    }
}
/* GlScene plane does not have input window and hence no resize complications */
static void updateGLScenePlaneDirtyRect(DavinciDynamicPlaneNode *plane)
{
    if (plane->driverProc->pfIsVisible(plane) == TRUE) /* Update only if visible */
    {
       // CDI_Update_DirtyRect(plane->data.glScenePlane.outputWindow);
      //  SetOsdDirtyBit();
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
static int32_t setGLScenePlanePosition(DavinciDynamicPlaneNode *plane, int16_t x, int16_t y)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    
    if (plane == NULL || plane->type != PLANE_TYPE_GL_SCENE)
    {
        DBG((CVR_ERR, MOD_PLN, "setGLScenePlanePosition invalid arguments plane = %p type = %d", plane, plane->type));
        return rc;
    }
    if (isCoordinatesWithinScreenBounds(x, y, plane->data.glScenePlane.outputWindow.width, plane->data.glScenePlane.outputWindow.height) == TRUE)
    {
        plane->data.glScenePlane.outputWindow.x = x;
        plane->data.glScenePlane.outputWindow.y = y;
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
#ifndef ENABLE_DV3_OPENGL_MODE
    if ((x + width) >  osdresolution_getInputScreenWidth() ||
        (y + height) > osdresolution_getInputScreenHeight())
    {
        DBG((CVR_ERR, MOD_PLN, "DavinciPlane: isCoordinatesWithinScreenBounds failed  x = %d, y = %d , width = %d height = %d \n", x, y,  width, height));
        return FALSE;
    }
#endif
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

int32_t DavinciPlane_SetPlaneParams(DavinciPlaneParams *planeParams, void *planeID , DAVINCI_PLANEPARAMS_PROP_ID *planeParamId)
{
    DBG((CVR_ERR, MOD_PLN," DavinciPlane_SetPlaneParams not supported\n"));
    return ERR_DAVINCI_NOT_SUPPORTED;
}

