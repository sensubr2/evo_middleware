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
*  Description	       :  SceneManager Implementation
*  File Name           :  SceneManager
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#include "SceneManager.hpp"
#include "dummylock.hpp"
#include "MaliScene.hpp"
#include "Scene.hpp"
#include "davincidebug.h"

using namespace MDE;


SceneManager :: SceneManager(int32_t Id)
{
	m_AssociatedPlaneId = Id;
}
SceneManager :: ~SceneManager()
{
	Scene *sceneToDelete  = NULL;
	DBG((CVR_API, MOD_DV3D,  "SceneManager::~SceneManager() : Entry \n"));
	for(unsigned int i =0; i < m_ScnArray.getSize(); i++)
	{
		sceneToDelete = m_ScnArray.getData(i);
		if(sceneToDelete)
		{
			delete sceneToDelete;
			sceneToDelete = 0;
		}
	}
	DBG((CVR_API, MOD_DV3D,  "SceneManager::~SceneManager() : Exit \n"));
}
DV3D_STATUS SceneManager :: initialize()
{
	DV3D_STATUS status = DV3D_ERROR;
	DBG((CVR_API, MOD_DV3D,  "SceneManager::initialize() : Entry \n"));
	m_NumScenes = 0;
	status = DV3D_OK;
	DBG((CVR_API, MOD_DV3D,  "SceneManager::initialize() : Exit \n"));
	return status;
}
Scene* SceneManager :: loadScene (char *pathName, char *filename)
{
	unsigned int sceneHandle;
	Scene *newScene = 0;
	DV3D_STATUS status = DV3D_BADPARAM;
	DBG((CVR_API, MOD_DV3D, "SceneManager::loadScene() :Entry \n"));
	acquireSceneManagerLock();

	if(filename && pathName)
	{
		newScene = new MaliScene(vec3(0.0f, 0.0f, 0.0f), pathName);
		if(newScene)
		{
			status = newScene->load(filename);
			if(status == DV3D_OK)
			{
				sceneHandle = m_ScnArray.add(newScene);
				newScene->initialize(1, sceneHandle);
				DBG((CVR_API, MOD_DV3D, "SceneManager::loadScene() : SUCCESS !! \n"));
			}
		}
	}
	else
	{
		DBG((CVR_ERR, MOD_DV3D, "SceneManager::loadScene() : Error invalid filename[%s] or pathname[%s] \n", filename, pathName));
	}

	releaseSceneManagerLock();
	DBG((CVR_API, MOD_DV3D, "SceneManager::loadScene() :Exit \n"));
	return newScene;
}

DV3D_STATUS SceneManager :: renderScenes(float fElapsedTime)
{
	DBG((CVR_API, MOD_DV3D, "SceneManager::renderScenes() : Entry \n"));
	Scene* scn = 0;
	DV3D_STATUS status = DV3D_OK;
	acquireSceneManagerLock();

	for(unsigned int i = 0; i < m_ScnArray.getSize(); i++)
	{
		scn = (MaliScene*)m_ScnArray.getData(i);
		
		if (!scn)
		{
			status = DV3D_ERROR;
		}
		if (status == DV3D_OK && scn->isSceneVisible())
		{

			scn->render(fElapsedTime);
		}
	}
	releaseSceneManagerLock();
	return status;
}
DV3D_STATUS SceneManager :: lockRendering(bool flag)
{
	DV3D_STATUS status = DV3D_ERROR;
	DBG((CVR_API, MOD_DV3D, "SceneManager::lockRendering() : Entry \n"));
	if (flag)
	{
		status = DV3D_OK;
		acquireSceneManagerLock();
	}
	else
	{
		status = DV3D_OK;
		releaseSceneManagerLock();
	}
	DBG((CVR_API, MOD_DV3D, "SceneManager::lockRendering() : Exit \n"));
	return status;
}

bool SceneManager :: isSceneArrayEmpty(void)
{
	bool status = false;
	DBG((CVR_API, MOD_DV3D, "SceneManager::isSceneArrayEmpty() : Entry  \n"));
	acquireSceneManagerLock();

	if(m_ScnArray.getSize() == 0)
		status = true;
	else
		status = false;

	releaseSceneManagerLock();
	DBG((CVR_API, MOD_DV3D, "SceneManager::isSceneArrayEmpty() : Exit  \n"));
	return status;
}

DV3D_STATUS SceneManager :: setSceneVisibility (unsigned int sceneIndex, bool flag)
{
	DV3D_STATUS status = DV3D_BADPARAM;
	Scene *scnPtr = 0;
	DBG((CVR_API, MOD_DV3D, "SceneManager::setSceneVisibility()  : Entry \n"));
	acquireSceneManagerLock();
	if (sceneIndex < m_ScnArray.getSize())
	{
		status = DV3D_ERROR;
		scnPtr = (MaliScene*)m_ScnArray.getData(sceneIndex);
        if(scnPtr)
        {
            scnPtr->setSceneVisibility(flag);
           	status = DV3D_OK;
			DBG((CVR_API, MOD_DV3D, "SceneManager::setSceneVisibility()  :  SUCCESS !! \n"));
    	}
		else
		{
			DBG((CVR_ERR, MOD_DV3D, "SceneManager::setSceneVisibility()  :  FAILURE !! \n"));
		}
	}
	else
	{
		DBG((CVR_ERR, MOD_DV3D, "SceneManager::setSceneVisibility()  :  FAILURE !!  Wrong SceneIndedx[%d]\n", sceneIndex));
	}
	releaseSceneManagerLock();
	DBG((CVR_API, MOD_DV3D, "SceneManager::setSceneVisibility()  : Exit \n"));
	return status;
}

/*TODO : unloadScene() should get a scn object as input instead of sceneIndex  (scnobject->getMyId()). */
DV3D_STATUS SceneManager :: unloadScene(Scene *sceneToRemove)
{
	DV3D_STATUS status = DV3D_ERROR;
	DBG((CVR_API, MOD_DV3D, "SceneManager::unloadScene()  : Entry \n"));
	acquireSceneManagerLock();

	if(m_ScnArray.getSize() == 0)
		return DV3D_ERROR;


	if (sceneToRemove)
	{
		status = DV3D_OK;		
		m_ScnArray.removeAt(sceneToRemove->getMyId());
		delete sceneToRemove;
	}
	else
	{
		status = DV3D_BADPARAM;
		DBG((CVR_ERR, MOD_DV3D, " Error !! Invalid sceneHandle[%d]  \n", sceneToRemove));
	}
	releaseSceneManagerLock();
	DBG((CVR_API, MOD_DV3D, "SceneManager::unloadScene()  : Exit \n"));
	return status;
}

int32_t SceneManager :: getAssociatedPlaneId(void)
{
	int32_t Id;
	DBG((CVR_API, MOD_DV3D, " SceneManager :: getAssociatedPlaneId()  : Entry \n"));
	acquireSceneManagerLock();
	Id = m_AssociatedPlaneId;
	releaseSceneManagerLock();
	DBG((CVR_API, MOD_DV3D, " SceneManager :: getAssociatedPlaneId() : Exit  \n"));
	return Id;
}
