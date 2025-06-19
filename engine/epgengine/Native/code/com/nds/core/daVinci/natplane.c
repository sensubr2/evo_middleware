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
*  File Name       :Plane.c
*  Description     :Implementation of com.nds.core.Plane native methods.
*  Module/Component: DV3
*  Author          : shailesh alva
*  Date            : 04-11-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */

/* VMEngine specific headers */
#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "natdata.h"
#include "nat.h"
#include "jni.h"
#include "davinciapi.h" /* Davinci error codes */
#include "davinciapi_type.h"
#include "api_dvci.h"

#include "applog.h" 
#include "com_nds.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_DAVINCI_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* Colorplane object */
typedef struct _JNI_PLANE_COLOR
{
    jobject jcolor;
}JNI_PLANE_COLOR;

/* Plane sub class object */
typedef union _JNI_PLANE_SUB_TYPE
{
    JNI_PLANE_COLOR jColorPlane;
}JNI_PLANE_SUB_TYPE;

/* Plane object  */
typedef struct _JNI_PLANE
{
   jobject jname;
   jobject jlocation;
   jobject jdimension; 
   jint jid;
   jint jzIndex;
   jint jglobalAlpha;
   jint jvisibility;
   jint jdisposed;
} JNI_PLANE;

extern void raiseExceptionWithMsg(void *env, STATUS status, u8 *const msg);
extern UBYTE  tempStringBuffer[];

static STATUS Natplane_createPlane(NatEnv *env, jint x, jint y, jint zIndex, jint width, jint height, jboolean visibility, jint globalAlpha, jint color, jint planeType, void **planeID, jstring name, jint compositionMode);
#ifndef FEATURE_STANDARD_JNI 
static void planeNativeFinalizer(void *env, jobject obj);
#endif

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natCreate(NatEnv *env, jobject obj,  jstring name, jint x, jint y, jint zIndex, jint width, jint height,  jint globalAlpha, jboolean visibility)
{
    STATUS status   = ERR_DAVINCI_FAILED;
    void *planeID = NULL;

    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natCreate"));

    status = Natplane_createPlane(env, x, y, zIndex, width, height, visibility, globalAlpha, 0, PLANE_TYPE_SURFACE, &planeID, name, NO_COMPOSITION_MODE);
#ifndef FEATURE_STANDARD_JNI 
    if (status == ERR_DAVINCI_OK)
    {
        uChaiSetFinalizeCallback(env, obj, planeNativeFinalizer);
    }
#endif    
    if (status != ERR_DAVINCI_OK)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natCreate -> APIDavinci_CreatePlane failed ! "));
        raiseExceptionWithMsg(env, status, (u8 *)"Surface Plane creation failed");
    }
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natCreate"));
#ifdef ENABLE_LP64_SUPPORT
    return (jint)((uintptr_t)planeID - (uintptr_t)APIGetMallocBufferBase());
#else
    return (jint)planeID;
#endif
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natCreate(NatEnv *env, jobject obj, jstring name, jint x, jint y, jint zIndex, jint width, jint height,  jint globalAlpha, jint color, jboolean visibility, jint compositionMode)
{
    STATUS status   = ERR_DAVINCI_FAILED;
    void *planeID = NULL;

    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natCreate"));

    status = Natplane_createPlane(env, x, y, zIndex, width, height, visibility, globalAlpha, color, PLANE_TYPE_COLOR, &planeID, name, compositionMode);
#ifndef FEATURE_STANDARD_JNI
    if (status == ERR_DAVINCI_OK)
    {
       uChaiSetFinalizeCallback(env, obj, planeNativeFinalizer);
    }
 #endif
    if (status != ERR_DAVINCI_OK)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natCreate -> Natplane_createPlane failed !"));
        raiseExceptionWithMsg(env, status, (u8 *)"Color Plane creation failed");
    }
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natCreate"));
#ifdef ENABLE_LP64_SUPPORT
    return (jint)((uintptr_t)planeID - (uintptr_t)APIGetMallocBufferBase());
#else
    return (jint)planeID;
#endif
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_planemanager_internal_GlScenePlaneImpl_natCreate(NatEnv *env, jobject obj,  jstring name, jint x, jint y, jint zIndex, jint width, jint height,  jint globalAlpha, jboolean visibility)
{
    STATUS status   = ERR_DAVINCI_FAILED;
    void *planeID = NULL;

    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_planemanager_internal_GlScenePlaneImpl_natCreate"));

    status = Natplane_createPlane(env, x, y, zIndex, width, height, visibility, globalAlpha, 0, PLANE_TYPE_GL_SCENE, &planeID, name, NO_COMPOSITION_MODE);
#ifndef FEATURE_STANDARD_JNI
    if (status == ERR_DAVINCI_OK)
    {
        uChaiSetFinalizeCallback(env, obj, planeNativeFinalizer);
    }
#endif
    if (status != ERR_DAVINCI_OK)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natCreate -> APIDavinci_CreatePlane failed ! "));
        raiseExceptionWithMsg(env, status, (u8 *)"Color Plane creation failed");
    }
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natCreate"));
#ifdef ENABLE_LP64_SUPPORT
    return (jint)((uintptr_t)planeID - (uintptr_t)APIGetMallocBufferBase());
#else
    return (jint)planeID;
#endif
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetGlobalAlpha(NatEnv * env , jobject obj, jint globalAlpha, jint planeID)
{
    STATUS status   = ERR_DAVINCI_FAILED;

    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetGlobalAlpha"));

#ifdef ENABLE_LP64_SUPPORT
    status = APIDavinci_SetGlobalAlpha((void *)((uintptr_t)planeID + (uintptr_t)APIGetMallocBufferBase()), (UBYTE)globalAlpha);
#else
    status = APIDavinci_SetGlobalAlpha((void *)planeID, (UBYTE)globalAlpha);
#endif
    if (status != ERR_DAVINCI_OK)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetGlobalAlpha  failed !"));
        raiseExceptionWithMsg(env, status, (u8 *)"Plane GlobalAlpha not changed");
    }
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetGlobalAlpha"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetVisibility(NatEnv * env, jobject obj, jint planeID, jboolean visibility)
{
    STATUS status   = ERR_DAVINCI_FAILED;

    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetVisibility"));

#ifdef ENABLE_LP64_SUPPORT
    status = APIDavinci_SetVisibility((void *)((uintptr_t)planeID + (uintptr_t)APIGetMallocBufferBase()), (BOOLEAN)visibility);
#else
    status = APIDavinci_SetVisibility((void *)planeID, (BOOLEAN)visibility);
#endif
    if (status != ERR_DAVINCI_OK)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetVisibility  failed !"));
        raiseExceptionWithMsg(env, status, (u8 *)"Plane visibility not set");
    }
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetVisibility"));
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natBringToFront(NatEnv * env, jobject obj, jint planeID)
{
    STATUS status   = ERR_DAVINCI_FAILED;
    LONG newZOrder = 0;

    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natBringToFront"));

#ifdef ENABLE_LP64_SUPPORT
    status = APIDavinci_BringToFront((void *)((uintptr_t)planeID + (uintptr_t)APIGetMallocBufferBase()), &newZOrder);
#else
    status = APIDavinci_BringToFront((void *)planeID, &newZOrder);
#endif
    if (status != ERR_DAVINCI_OK)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natBringToFront  failed !"));
        raiseExceptionWithMsg(env, status, (u8 *)"Plane BringToFront failed");
    }
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natBringToFront"));
    return (jint)newZOrder;
}

NATEXPORT jint NATCALL Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSendToBack(NatEnv * env, jobject obj, jint planeID)
{
    STATUS status   = ERR_DAVINCI_FAILED;
    LONG newZOrder = 0;

    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSendToBack"));

#ifdef ENABLE_LP64_SUPPORT
    status = APIDavinci_SendToBack((void *)((uintptr_t)planeID + (uintptr_t)APIGetMallocBufferBase()), &newZOrder);
#else
    status = APIDavinci_SendToBack((void *)planeID, &newZOrder);
#endif
    if (status != ERR_DAVINCI_OK)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSendToBack  failed !"));
        raiseExceptionWithMsg(env, status, (u8 *)"Plane sendToBack failed");
    }
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSendToBack "));
    return (jint)newZOrder;
}
NATEXPORT void NATCALL Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetZIndex(NatEnv * env, jobject obj, jint zIndex, jint planeID)
{
    STATUS status   = ERR_DAVINCI_FAILED;

    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetZIndex"));

#ifdef ENABLE_LP64_SUPPORT
    status = APIDavinci_SetZOrder((void *)((uintptr_t)planeID + (uintptr_t)APIGetMallocBufferBase()), &zIndex);
#else
    status = APIDavinci_SetZOrder((void *)planeID, zIndex);
#endif

    if (status != ERR_DAVINCI_OK)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetZIndex  failed !"));
        raiseExceptionWithMsg(env, status, (u8 *)"Plane Zorder not changed");
    }
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetZIndex"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetPosition(NatEnv * env, jobject obj, jint x, jint y, jint planeID)
{
    STATUS status   = ERR_DAVINCI_FAILED;

    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetPosition"));

#ifdef ENABLE_LP64_SUPPORT
    status = APIDavinci_SetPosition((void *)((uintptr_t)planeID + (uintptr_t)APIGetMallocBufferBase()), (i16)x, (i16)y);
#else
    status = APIDavinci_SetPosition((void *)planeID, (i16)x, (i16)y);
#endif

    if (status != ERR_DAVINCI_OK)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetPosition  failed !"));
        raiseExceptionWithMsg(env, status, (u8 *)"Plane position not changed");
    }
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natSetPosition"));
}


NATEXPORT void NATCALL Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natFinalize(NatEnv * env, jobject obj, jint planeID)
{
    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natFinalize"));
#ifdef ENABLE_LP64_SUPPORT
    if (((void *)((uintptr_t)planeID + (uintptr_t)APIGetMallocBufferBase())) != NULL)
    {
        APIDavinci_DestroyPlane((void *)((uintptr_t)planeID + (uintptr_t)APIGetMallocBufferBase()));
#else
    if ((void *)planeID != NULL)
    {
        APIDavinci_DestroyPlane((void *)planeID);
#endif
    }
    else
    {
        EPGE_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natFinalize : Invalid planeID"));
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , (u8 *)" Plane id NULL");
    }
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_planemanager_internal_PlaneImpl_natFinalize"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natSetColor(NatEnv * env, jobject obj, jint color, jint planeID)
{
    STATUS status   = ERR_DAVINCI_FAILED;

    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natSetColor"));

#ifdef ENABLE_LP64_SUPPORT
    status = APIDavinci_SetPlaneColor((void *)((uintptr_t)planeID + (uintptr_t)APIGetMallocBufferBase()), color);
#else
    status = APIDavinci_SetPlaneColor((void *)planeID, color);
#endif

    if (status != ERR_DAVINCI_OK)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natSetColor  failed !"));
        raiseExceptionWithMsg(env, status, (u8 *)"Plane color not changed");
    }
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natSetColor"));
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natFreeze(NatEnv *env, jobject obj, jint planeID)
{
    STATUS status   = ERR_DAVINCI_FAILED;
    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natFreeze"));
#ifdef ENABLE_LP64_SUPPORT
    status = APIDavinci_FreezePlane((void *)((uintptr_t)planeID + (uintptr_t)APIGetMallocBufferBase()));
#else
    status = APIDavinci_FreezePlane((void *)planeID);
#endif
    if (status != ERR_DAVINCI_OK)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natFreeze !"));
        raiseExceptionWithMsg(env, status, (u8 *)"Plane freeze failed");
    }
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natFreeze"));
}
NATEXPORT void NATCALL Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natUnFreeze(NatEnv *env, jobject obj, jint planeID)
{
    STATUS status   = ERR_DAVINCI_FAILED;
    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natUnFreeze"));
#ifdef ENABLE_LP64_SUPPORT
        status = APIDavinci_UnFreezePlane((void *)((uintptr_t)planeID + (uintptr_t)APIGetMallocBufferBase()));
#else
        status = APIDavinci_UnFreezePlane((void *)planeID);
#endif
    if (status != ERR_DAVINCI_OK)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natUnFreeze !"));
        raiseExceptionWithMsg(env, status, (u8 *)"Plane unfreeze failed");
    }
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natUnFreeze"));
}
NATEXPORT void NATCALL Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natMakeFreezable(NatEnv *env, jobject obj, jint planeID, jboolean enable)
{
    STATUS status   = ERR_DAVINCI_FAILED;
    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natMakeFreezable"));
#ifdef ENABLE_LP64_SUPPORT
    status = APIDavinci_MakePlaneFreezable((void *)((uintptr_t)planeID + (uintptr_t)APIGetMallocBufferBase()), enable);
#else
    status = APIDavinci_MakePlaneFreezable((void *)planeID, enable);
#endif
    if (status != ERR_DAVINCI_OK)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natMakeFreezable !"));
        raiseExceptionWithMsg(env, status, (u8 *)"Plane make freezable failed");
    }
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_planemanager_internal_SurfacePlaneImpl_natMakeFreezable"));
}
NATEXPORT void NATCALL Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natFreeze(NatEnv *env, jobject obj, jint planeID)
{
    STATUS status   = ERR_DAVINCI_FAILED;
    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natFreeze"));
#ifdef ENABLE_LP64_SUPPORT
    status = APIDavinci_FreezePlane((void *)((uintptr_t)planeID + (uintptr_t)APIGetMallocBufferBase()));
#else
    status = APIDavinci_FreezePlane((void *)planeID);
#endif
    if (status != ERR_DAVINCI_OK)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natFreeze !"));
        raiseExceptionWithMsg(env, status, (u8 *)"Plane freeze failed");
    }
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natFreeze"));
}
NATEXPORT void NATCALL Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natUnFreeze(NatEnv *env, jobject obj, jint planeID)
{
    STATUS status   = ERR_DAVINCI_FAILED;
    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natUnFreeze"));
#ifdef ENABLE_LP64_SUPPORT
    status = APIDavinci_UnFreezePlane((void *)((uintptr_t)planeID + (uintptr_t)APIGetMallocBufferBase()));
#else
    status = APIDavinci_UnFreezePlane((void *)planeID);
#endif
    if (status != ERR_DAVINCI_OK)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natUnFreeze !"));
        raiseExceptionWithMsg(env, status, (u8 *)"Plane unfreeze failed");
    }
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natUnFreeze"));
}
NATEXPORT void NATCALL Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natMakeFreezable(NatEnv *env, jobject obj, jint planeID, jboolean enable)
{
    STATUS status   = ERR_DAVINCI_FAILED;
    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natMakeFreezable"));
#ifdef ENABLE_LP64_SUPPORT
    status = APIDavinci_MakePlaneFreezable((void *)((uintptr_t)planeID + (uintptr_t)APIGetMallocBufferBase()), enable);
#else
    status = APIDavinci_MakePlaneFreezable((void *)planeID, enable);
#endif
    if (status != ERR_DAVINCI_OK)
    {
        EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natMakeFreezable !"));
        raiseExceptionWithMsg(env, status, (u8 *)"Plane make freezable failed");
    }
    EPGE_EXIT_DBG(("Java_com_nds_core_daVinci_planemanager_internal_ColorPlaneImpl_natMakeFreezable"));
}
static STATUS Natplane_createPlane(NatEnv *env, jint x, jint y, jint zIndex, jint width, jint height, jboolean visibility, jint globalAlpha, jint color, jint planeType, void **planeID, jstring name, jint compositionMode)
{
    STATUS status   = ERR_DAVINCI_FAILED;
    DavinciPlaneParams planeParams = {NULL};
    DavinciPlaneDimension size = {0};
    DavinciRect inputWindow = {0};
    DavinciRect outputWindow = {0};

    EPGE_ENTRY_DBG(("Natplane_createPlane"));

    if (name == 0)
    {
        EPGE_ERROR_DBG(("Natplane_createPlane -> Plane Name is NULL !"));
        raiseExceptionWithMsg(env, ERR_DAVINCI_NULLPTR, (u8 *)" Plane name NULL");
        return status;
    }
    CollapseJavaStringToANSI(env, name);
    planeParams.name = (UBYTE *)tempStringBuffer;

    size.width = width;
    size.height = height;
    inputWindow.x = 0;
    inputWindow.y = 0;
    inputWindow.width = (SHORT)width;
    inputWindow.height = (SHORT)height;
    outputWindow.x = (SHORT)x;
    outputWindow.y = (SHORT)y;
    outputWindow.width = (SHORT)width;
    outputWindow.height = (SHORT)height;
    planeParams.inputWindow = inputWindow;
    planeParams.outputWindow = outputWindow;     /*input/output window not exposed */
    planeParams.size = size;
    planeParams.zOrder = (LONG)zIndex;
    planeParams.visible = (BOOLEAN)visibility;
    planeParams.globalAlpha = globalAlpha;
    planeParams.type = (ULONG)planeType;
    planeParams.color = (ULONG)color;
    planeParams.appID = (void *)DAVINCI_APP_ID_EPG;
    planeParams.compositionMode = (LONG)compositionMode;
    status = APIDavinci_CreatePlane(&planeParams, planeID);

    EPGE_EXIT_DBG(("Natplane_createPlane"));
    return status;

}

#ifndef FEATURE_STANDARD_JNI
static void planeNativeFinalizer(void *env, jobject jniPlaneObj)
{
    JNI_PLANE *planeObjectReference = NULL;

    EPGE_ENTRY_DBG(("surfacePlaneNativeFinalizer"));
    if (jniPlaneObj == 0)
    {
        return;
    }
    planeObjectReference = (JNI_PLANE *) GET_OBJPTR(env, jniPlaneObj);
    if (planeObjectReference != NULL && planeObjectReference->jdisposed == 0) /* Plane is not disposed by the application */
    {
#ifdef ENABLE_LP64_SUPPORT
        APIDavinci_DestroyPlane((void *)((uintptr_t)planeObjectReference->jid + (uintptr_t)APIGetMallocBufferBase()));
#else
        APIDavinci_DestroyPlane((void *)planeObjectReference->jid);
#endif
    }
    EPGE_EXIT_DBG(("surfacePlaneNativeFinalizer"));
}
#endif

