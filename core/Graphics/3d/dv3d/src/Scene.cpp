/* ****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  3D UI Engine
*  Task/Module Name    :  Dv3 3d Framework
*  Description	       :  Scene
*  File Name           :  Scene
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/
#include "Scene.hpp"
#include "dummylock.hpp"
#include "davincidebug.h"

using namespace MDE;

Scene :: Scene(vec3 pos)
{
	DBG((CVR_API, MOD_DV3D, "Scene :: Scene() : Entry \n"));	
	acquireSceneLock();
	
	m_Pos = pos;
	m_WorldMat = mat4::identity();
	m_WorldMat.translation(pos.x, pos.y, pos.z);
	m_IsVisible = true;
	
	releaseSceneLock();
	DBG((CVR_API, MOD_DV3D, "Scene :: Scene() : Exit \n"));	
}

Scene :: ~Scene()
{

}

void Scene :: setPosition(float x, float y, float z)
{
	acquireSceneLock();
	DBG((CVR_API, MOD_DV3D, "Scene :: setPosition() : Entry \n"));	
	m_Pos.x = x;
	m_Pos.y = y;
	m_Pos.z = z;
	m_WorldMat = mat4::identity();
	m_WorldMat = mat4::translation(x, y, z);
	DBG((CVR_API, MOD_DV3D, "Scene :: setPosition() : Exit \n"));	
	releaseSceneLock();
}

DV3D_STATUS Scene :: setSceneVisibility(bool flag)
{
	DV3D_STATUS status = DV3D_ERROR;
	DBG((CVR_API, MOD_DV3D, "Scene :: setSceneVisibility() : Entry \n"));
	acquireSceneLock();
	m_IsVisible = flag;
	status = DV3D_OK;
	releaseSceneLock();
	DBG((CVR_API, MOD_DV3D, "Scene :: setSceneVisibility() : Exit \n"));
	return status;
}
bool Scene :: isSceneVisible()
{
	bool isVisible = false;
	acquireSceneLock();
	isVisible =  m_IsVisible;
	releaseSceneLock();
	return isVisible;
}
DV3D_STATUS Scene :: setSceneProperties(SceneProperties scnProp)
{
	DV3D_STATUS status = DV3D_ERROR;
	DBG((CVR_API, MOD_DV3D, "Scene :: setSceneProperties() : Entry \n"));
	acquireSceneLock();
	m_ScnProp = scnProp;
	status = DV3D_OK;
	releaseSceneLock();
	DBG((CVR_API, MOD_DV3D, "Scene :: setSceneProperties() : Exit \n"));
	return status;
}

const SceneProperties* Scene :: getSceneProperties()
{
	SceneProperties *ptr = NULL;
	DBG((CVR_API, MOD_DV3D, "Scene :: getSceneProperties() : Entry \n"));
	acquireSceneLock();
	ptr = &m_ScnProp;
	releaseSceneLock();
	DBG((CVR_API, MOD_DV3D, "Scene :: getSceneProperties() : Exit \n"));
	return ptr;
}

DV3D_STATUS Scene :: initialize(bool visibilityflag, unsigned int scnId)
{
	DV3D_STATUS status = DV3D_ERROR;
	DBG((CVR_API, MOD_DV3D, "Scene :: initialize() : Entry \n"));
	acquireSceneLock();
	m_IsVisible = visibilityflag;
	m_ScnId = scnId;
	status = DV3D_OK;
	releaseSceneLock();
	DBG((CVR_API, MOD_DV3D, "Scene :: initialize() : Exit \n"));
	return status;
}

DV3D_STATUS Scene :: setAppTexture(char *matName, DV3_EGL_SURFACE* pixmapSurface)
{
	return DV3D_OK;
}

unsigned int Scene :: getMyId(void)
{
	unsigned int Id;
	DBG((CVR_API, MOD_DV3D, "Scene :: getMyId() : Entry \n"));
	acquireSceneLock();
	Id = m_ScnId;
	releaseSceneLock();
	DBG((CVR_API, MOD_DV3D, "Scene :: getMyId() : Exit \n"));
	return Id;
}

