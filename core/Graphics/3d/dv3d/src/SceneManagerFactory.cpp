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
*  Description	       :  SceneManager Factory Implementation
*  File Name           :  SceneManagerFactory
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#include "SceneManagerFactory.hpp"
#include "davincidebug.h"
#include "dummylock.hpp"
#include "egladapter.h"
#include "dv3dapi.h"

using namespace GraphicsTemplates;

SceneManagerFactory :: SceneManagerFactory()
{

}

SceneManagerFactory& SceneManagerFactory :: instance()
{
	DBG((CVR_API, MOD_DV3D, "SceneManagerFactory :: instance() : Entry \n"));
	static SceneManagerFactory ScnMgrFctryInstance;
	DBG((CVR_API, MOD_DV3D, "SceneManagerFactory :: instance() : Exit \n"));
	return ScnMgrFctryInstance;
}

DV3D_STATUS SceneManagerFactory :: destroy()
{
	SceneManager *scnMgrToDlte = NULL;
	DV3D_STATUS status = DV3D_ERROR;
	DBG((CVR_API, MOD_DV3D, "SceneManagerFactory :: destroy(): Entry \n"));
	acquireSceneManagerLock();

	for( unsigned int i = 0; i < m_PlaneIdArray.getSize(); i++)
	{
		scnMgrToDlte = m_PlnScnMgrMap.getValueForKey(m_PlaneIdArray.getData(i));

		if(scnMgrToDlte)
			delete scnMgrToDlte;

		status = DV3D_OK;
		DBG((CVR_API, MOD_DV3D, "SceneManagerFactory :: destroy(): Deleting planeId[%d] \n",m_PlaneIdArray.getData(i) ));
	}

	releaseSceneManagerLock();
	DBG((CVR_API, MOD_DV3D, "SceneManagerFactory :: destroy(): Exit \n"));
	return status;
}

unsigned char SceneManagerFactory :: isSceneMgrExist (int32_t planeId)
{
	unsigned char isScnMgrExisting = 0;
	DBG((CVR_API, MOD_DV3D, "SceneManagerFactory :: isSceneMgrExist(): Entry \n"));
	acquireSceneManagerLock();
	if (m_PlnScnMgrMap.containsKey(planeId))
	{
		isScnMgrExisting = 1;
	}

	releaseSceneManagerLock();
	DBG((CVR_API, MOD_DV3D, "SceneManagerFactory :: isSceneMgrExist(): Exit \n"));
	return isScnMgrExisting;
}
SceneManager* SceneManagerFactory :: getScnMgrInstance (int32_t planeId)
{
	SceneManager *scnMgr = 0;

	DBG((CVR_API, MOD_DV3D, "SceneManagerFactory::getScnMgrInstance() : Entry\n"));
	if(planeId <= 0)
	{
		DBG((CVR_ERR, MOD_DV3D, "SceneManagerFactory :: getScnMgrInstance : Error- Invalid Plane Id[%d] \n", planeId));
		return 0;
	}

	acquireSceneManagerLock();
	if (m_PlnScnMgrMap.containsKey(planeId))
	{
		scnMgr = m_PlnScnMgrMap.getValueForKey(planeId);
		DBG((CVR_API, MOD_DV3D, "SceneManagerFactory::getScnMgrInstance(): SceneManager is already associated \n"));
	}
	else
	{
		scnMgr = new SceneManager(planeId);
		scnMgr->initialize();
		m_PlnScnMgrMap.add(planeId, scnMgr);
		m_PlaneIdArray.add(planeId);
		DBG((CVR_API, MOD_DV3D, "SceneManagerFactory::getScnMgrInstance(): Created new SceneManager for Plane = %d\n", planeId));
	}
	releaseSceneManagerLock();
	return scnMgr;

}

DV3D_STATUS SceneManagerFactory :: destroyScnMgr (SceneManager *scnMgr)
{
	int32_t associatedPlaneId = 0;
	DV3D_STATUS status = DV3D_BADPARAM;

	DBG((CVR_API, MOD_DV3D, "SceneManagerFactory::destroyScnMgr() : Entry\n"));
	acquireSceneManagerLock();
	if(scnMgr)
	{
		associatedPlaneId	= scnMgr->getAssociatedPlaneId();
		if (m_PlnScnMgrMap.containsKey(associatedPlaneId))
		{
			if(scnMgr->isSceneArrayEmpty())
			{
				DBG((CVR_API, MOD_DV3D, "SceneManagerFactory::destroyScnMgr() : Destroyed SceneManager %x\n", scnMgr));
				delete scnMgr;
				m_PlnScnMgrMap.remove(associatedPlaneId);
				int plnIndex = m_PlaneIdArray.indexOf(associatedPlaneId);
				m_PlaneIdArray.removeAt(plnIndex);
				status = DV3D_OK;
			}
			else
			{
				status = DV3D_ERROR;
				DBG((CVR_ERR, MOD_DV3D, "SceneManagerFactory::destroyScnMgr() : SceneArray not empty, so not deleting the scenemanager. Unload all the scenes first. \n"));
			}
		}
		else
		{
			DBG((CVR_ERR, MOD_DV3D, "SceneManagerFactory::destroyScnMgr() : ScnMgr[%x] not found!!\n", scnMgr));
		}
	}
	releaseSceneManagerLock();
	DBG((CVR_API, MOD_DV3D, "SceneManagerFactory::destroyScnMgr() : Exit\n"));
	return status;
}

/***** For testing ******/
void SceneManagerFactory :: natRenderAllScnMgrs(unsigned int width, unsigned int height)
{
	//static float lastTime = 0.0f;
	//float currTime = system_get_time();
	float elapsedTime = 0.019f;

	acquireSceneManagerLock();

	for (unsigned int i = 0; i < m_PlaneIdArray.getSize(); i++)
	{
		m_PlnScnMgrMap.getValueForKey(m_PlaneIdArray.getData(i))->renderScenes(elapsedTime);
	}


	releaseSceneManagerLock();
}
/************************/
