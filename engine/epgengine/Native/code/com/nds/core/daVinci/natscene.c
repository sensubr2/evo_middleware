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
*  File Name           :  Natscene.c                                     *
*  Author              :  Bonnie M                                     *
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
#include "applog.h"
#include "api_dvci.h"
#include "apiinit.h"
#include "davinciapi.h"
#include "natdavinci.h"
#include "dv3ddefines.h"


//#include "dv3dapi.h"

/******* Scene **************/
extern DV3D_STATUS dv3d_setVisible(DV3D_SCN scn, bool flag);
extern DV3D_STATUS dv3d_setAppTexture(DV3D_SCN scn, char *matName, DavinciCanvas* canvas);

// Scene Object
typedef struct _JNI_SCENE
{
	jint   jScnHandle;
	jint   jScnMgrHandle;
} JNI_SCENE;

NATEXPORT void NATCALL Java_com_nds_core_daVinci_threeD_internal_SceneImpl_natSetAppTexture(NatEnv *env, jobject jthis, jstring matName, jobject canvas, jint sceneHandle)
{
	DV3D_STATUS dv3d_status = DV3D_ERROR;
	int32_t rc = ERR_DAVINCI_OK;
	DavinciCanvas *davinciCanvasReference = NULL;
	UBYTE *materialName = 0;
	int matNameStrlen = 0;
    GET_JNI_CANVAS_OBJPTR(canvas, jniCanvasRef);
    EPGE_ENTRY_DBG(("Java_com_nds_core_daVinci_threeD_internal_SceneImpl_natSetAppTexture"));


	IF_JNI_CANVAS_INVALID(jniCanvasRef)
    {
        raiseExceptionWithMsg(env, ERR_DAVINCI_BADPARAM , NULL);
        return;
    }

	matNameStrlen = CollapseJavaStringToANSI(env, matName);
	materialName = (UBYTE*)malloc(matNameStrlen);
    APIStrCpy(materialName, tempStringBuffer);
    davinciCanvasReference = GET_DAVINCI_CANVAS_REF(jniCanvasRef);
	
	dv3d_status = dv3d_setAppTexture((DV3D_SCN)sceneHandle, (char*)materialName, davinciCanvasReference);
		
	if (dv3d_status != DV3D_OK)
	{
		EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_threeD_internal_SceneImpl_natSetAppTexture  failed !"));
		rc = ERR_DAVINCI;
		raiseExceptionWithMsg(env, dv3d_status, (u8 *)"Scene::setAppTexture failed");
	}
}

NATEXPORT void NATCALL Java_com_nds_core_daVinci_threeD_internal_SceneImpl_natSetVisible(NatEnv *env, jobject jthis, jboolean flag, jint sceneHandle)
{
	DV3D_STATUS dv3d_status = DV3D_ERROR;
	int32_t rc = ERR_DAVINCI_OK;

	dv3d_status = dv3d_setVisible((DV3D_SCN)sceneHandle, flag);
		
	if (dv3d_status != DV3D_OK)
	{
		EPGE_ERROR_DBG(("Java_com_nds_core_daVinci_threeD_internal_SceneImpl_natSetVisible  failed !"));
		rc = ERR_DAVINCI;
		raiseExceptionWithMsg(env, dv3d_status, (u8 *)"Scene::setVisible failed");
	}

}



