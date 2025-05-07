/* ****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Evolution3D
*  Task/Module Name    :  3D UI Engine
*  Description	       :  Contains UIEngine module native APIs exposed
*  File Name           :  dv3dapi.h
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#ifndef _DV3DAPI_H
#define _DV3DAPI_H

#include "dv3ddefines.h"
#include "davinci2d.h"
#include "egladapter.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum _SceneState
{
	SCENE_LOADED = 0,
	SCENE_IDLE,
	SCENE_ANIM_CONFIGURED,
	SCENE_ANIM_STARTED,
	SCENE_ANIM_RUNNING,
	SCENE_ANIM_END
}SceneState;


typedef void (*SCENEANIM3D_STATUS_CALLBACK)(DV3D_SCN scnHandle, void *userData, SceneState sceneAnimState);

typedef struct _SCENEANIMCONFIG
{
	float m_StartMarker;
    float m_EndMarker;
	bool m_IsReverseAnimation;
	bool m_IsLoopAnimation;
	int m_LoopCount;
	void * userData;//Contains the animation object
	SCENEANIM3D_STATUS_CALLBACK pSceneAnimStatusCbk;
}SceneAnimConfig;



/**** SceneManagerFactory *********/
DV3D_STATUS dv3d_getSceneManagerInstance(unsigned int planeId, DV3D_SCN_MGR *scnMgr);
DV3D_STATUS dv3d_destroySceneManagerInstance(DV3D_SCN_MGR scnMgr);
DV3D_STATUS dv3d_renderPlane(unsigned int planeId, float fElapsedTime);

/**********SceneManager********/
DV3D_STATUS dv3d_loadScene(DV3D_SCN_MGR scnMgr, char *pathName, char *resFileName, DV3D_SCN *scn);
DV3D_STATUS dv3d_lockRendering(DV3D_SCN_MGR scnMgr, bool flag);
DV3D_STATUS dv3d_unloadScene(DV3D_SCN_MGR scnMgr, DV3D_SCN scn);


/******* Scene **************/
DV3D_STATUS dv3d_setVisible(DV3D_SCN scn, bool flag);
DV3D_STATUS dv3d_configureAnimation(DV3D_SCN scn, SceneAnimConfig scnAnim);
DV3D_STATUS dv3d_setAppTexture(DV3D_SCN scn, char *matName, DavinciCanvas* canvas);


/********* Utilities**********/
void dv3d_updateVideoTextureMat(void);
uint32_t getGLPlaneTexId(DavinciCanvas *canvas);
DV3_EGL_SURFACE* getPixmapSurface(DavinciCanvas *canvas);
void dv3d_drawQuad(int x1, int y1, int x2, int y2, unsigned int texId, float texScaleX, float texScaleY, float elapsedTime, int isStillPlane);


void dv3d_frameworkLoadSceneTest(unsigned int width, unsigned int height);
void dv3d_natRenderAll(void);
void dv3d_testEnableScn(int scnCnt, int flag);
void dv3d_testLoadScene(int id);
void dv3d_testUnloadScene(int id);
void dv3d_testSetUPCAnimations(DV3D_SCN scnFloor);

void dv3d_loadTransitions(void);

void dv3d_createEffectForCompGrid(void);
void dv3d_destroyEffectForCompGrid(void);
DV3D_STATUS dv3d_stopAnimation(DV3D_SCN scn);



#ifdef __cplusplus
}
#endif


#endif //_DV3DAPI_H
