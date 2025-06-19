/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of Animation Module                     *
*  File Name           :  natscenemanager.c                                      *
*  Author              :  Bonnie M                                   *
*  Originated          :                                                      *
*                                                                             *
*  Description         :            *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

/*****************************************************Includes********************************************/
/* System common headers */
#include "stdio.h"
#include "stdlib.h"
#include "type.h"
#include "device.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"


/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "startup.h"
#endif
#include "jni.h"
#include "natutil.h"
#include "nds_comm.h"

#include "api_ieng.h"
#include "api_dvci.h"
#include "applog.h"
#include "apiinit.h"
#include "davinciapi.h"
#include "natdavinci.h"
#include "dv3ddefines.h"

extern DV3D_STATUS dv3d_destroySceneManagerInstance(DV3D_SCN_MGR scnMgr);
extern DV3D_STATUS dv3d_getSceneManagerInstance(unsigned int planeId, DV3D_SCN_MGR *scnMgr);
extern DV3D_STATUS dv3d_loadScene(DV3D_SCN_MGR scnMgr, char *pathName, char *resFileName, DV3D_SCN *scn);
extern DV3D_STATUS dv3d_lockRendering(DV3D_SCN_MGR scnMgr, bool flag);
extern DV3D_STATUS dv3d_unloadScene(DV3D_SCN_MGR scnMgr, DV3D_SCN scn);
//#include "dv3dapi.h"

//typedef void* DV3D_SCN_MGR;
//typedef void* DV3D_SCN;
// SceneManager Object
typedef struct _JNI_SCENEMANAGER
{
    jint            jScnMgrHandle;
} JNI_SCENEMANAGER;
typedef struct _JNI_SCENE
{
	jint   jScnHandle;
	jint   jScnMgrHandle;
} JNI_SCENE;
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
   JNI_PLANE_SUB_TYPE jsubType;
} JNI_PLANE;

NATEXPORT void NATCALL Java_com_nds_core_daVinci_threeD_internal_SceneManagerImpl_natLockRendering(NatEnv* env, jobject jthis, jint scnMgrHandle, jboolean flag)
{
	DV3D_STATUS dv3d_status = DV3D_ERROR;
	int32_t rc = ERR_DAVINCI_OK;
	DV3D_SCN_MGR scnMgr = (DV3D_SCN_MGR) scnMgrHandle;
	dv3d_status = dv3d_lockRendering(scnMgr, flag);
	if (dv3d_status != DV3D_OK)
	{
		EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_threeD_internal_SceneManagerImpl_natLockRendering  failed !"));
		rc = ERR_DAVINCI;
		raiseExceptionWithMsg(env, dv3d_status, (u8 *)"SceneManagerImpl_natLockRendering failed");
	}
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_threeD_internal_SceneManagerImpl_natsetAppTexture(NatEnv *env, jobject jthis, jint scnMgrHandle, jstring matName, jobject canvas)
{
	return ;
#if 0
	DV3D_SCN_MGR scnMgr = (DV3D_SCN_MGR) scnMgrHandle;
	dv3d_status = dv3d_setAppTexture(scnMgr, (char*)matName, canvas);
	if (dv3d_status != DV3D_OK)
	{
		EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_threeD_internal_SceneManagerImpl_natsetAppTexture  failed !"));
		rc = ERR_DAVINCI;
		raiseExceptionWithMsg(env, dv3d_status, (u8 *)"SceneManagerImpl_natsetAppTexture failed");
	}
#endif	
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_threeD_internal_SceneManagerImpl_natGetSceneManagerInstance(NatEnv *env, jobject jthis, jobject jplane)
{
	DV3D_STATUS dv3d_status = DV3D_ERROR;
	int32_t rc = ERR_DAVINCI_OK;

	DV3D_SCN_MGR scnMgr = NULL;
	JNI_SCENEMANAGER *jniScnMgrObj = (JNI_SCENEMANAGER*)GET_OBJPTR(env,jthis);
	JNI_PLANE *planeObjectReference = (JNI_PLANE *) GET_OBJPTR(env, jplane);

	dv3d_status = dv3d_getSceneManagerInstance((unsigned int)planeObjectReference->jid, &scnMgr);
	jniScnMgrObj->jScnMgrHandle = (jint)scnMgr;
	if (dv3d_status != DV3D_OK)
	{
		EPGE_ERROR_DBG(("Java_com_nds_core_daVinci__threeD_SceneManagerImpl_natGetSceneManagerInstance  failed !"));
		rc = ERR_DAVINCI;
		raiseExceptionWithMsg(env, dv3d_status, (u8 *)"GetSceneManagerInstance failed");
	}
}

NATEXPORT  void NATCALL Java_com_nds_core_daVinci_threeD_internal_SceneManagerImpl_natDestroySceneManagerInstance(NatEnv *env, jobject jthis, jint scnMgrHandle)
{
	DV3D_STATUS dv3d_status = DV3D_ERROR;
	int32_t rc = ERR_DAVINCI_OK;

	dv3d_status = dv3d_destroySceneManagerInstance((DV3D_SCN_MGR)scnMgrHandle);
	if (dv3d_status != DV3D_OK)
	{
		EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_threeD_SceneManagerFactory_natDestroySceneManagerInstance  failed !"));
		rc = ERR_DAVINCI;
		raiseExceptionWithMsg(env, dv3d_status, (u8 *)"DestroySceneManagerInstance failed");
	}

}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_threeD_internal_SceneManagerImpl_natLoadScene(NatEnv *env, jobject jthis,jobject jscene, jint scnMgrHandle,jstring resPath, jstring resName)
{
	DV3D_STATUS dv3d_status = DV3D_ERROR;
	int32_t rc = ERR_DAVINCI_OK;

	DV3D_SCN_MGR scnMgr = (DV3D_SCN_MGR) scnMgrHandle;
	DV3D_SCN scn = 0;
	JNI_SCENE *jniScnObj = (JNI_SCENE*)GET_OBJPTR(env,jscene);
	UBYTE fileName[50];
	UBYTE filePath[100];


	CollapseJavaStringToANSI(env, resPath);
    APIStrCpy(filePath, tempStringBuffer);
	CollapseJavaStringToANSI(env, resName);
    APIStrCpy(fileName, tempStringBuffer);

	dv3d_status = dv3d_loadScene(scnMgr, (char *)filePath, (char *)fileName, &scn);
	jniScnObj->jScnHandle = (jint)scn;
	jniScnObj->jScnMgrHandle = (jint)scnMgr;

	if (dv3d_status != DV3D_OK)
	{
		EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_threeD_SceneManagerFactory_natDestroySceneManagerInstance  failed !"));
		rc = ERR_DAVINCI;
		raiseExceptionWithMsg(env, dv3d_status, (u8 *)"DestroySceneManagerInstance failed");

	}


}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_threeD_internal_SceneManagerImpl_natUnloadScene(NatEnv *env, jobject jthis, jobject jscene)
{
	DV3D_STATUS dv3d_status = DV3D_ERROR;
	int32_t rc = ERR_DAVINCI_OK;

	JNI_SCENE *jniScnObj = (JNI_SCENE*)GET_OBJPTR(env,jscene);

	dv3d_status = dv3d_unloadScene((DV3D_SCN_MGR)jniScnObj->jScnMgrHandle, (DV3D_SCN)jniScnObj->jScnHandle);
	if (dv3d_status != DV3D_OK)
	{

		EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_threeD_SceneManagerFactory_natDestroySceneManagerInstance  failed !"));
		rc = ERR_DAVINCI;
		raiseExceptionWithMsg(env, dv3d_status, (u8 *)"DestroySceneManagerInstance failed");
	}
}
