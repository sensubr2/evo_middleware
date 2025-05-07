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
#ifndef _SCNMGRFACTORY_H
#define _SCNMGRFACTORY_H

#include "Map.hpp"
#include "SceneManager.hpp"

/**
* SceneManagerFactory is a singleton class to create various scene manager instances. 
* Factory class internally maintains a map of planeId and SceneManager instances. 
*/
class SceneManagerFactory
{
	public:
		/**
		* To create a singleton instance of the factory class.
		*/
		static SceneManagerFactory& instance();

		/**
		* To create a scenemanager instance for a plane.
		* PlaneId has to be provided while creating a scenemanager. Factory internally search in the map 
		* whether a scenemanager has been already created for the planeId. If yes, it returns the already created scenemanager
		* else it creates new scene manager for the given plane. 
		*/
		SceneManager* getScnMgrInstance(int32_t planeId);
		
		/**
		* To destory a scenemanager instance.
		* Scenemanager can be destroyed only if all the scene loaded through the scenemanager 
		* has been unloaded.
		*/
		DV3D_STATUS destroyScnMgr(SceneManager *scnMgr);

		/**
		* To destory the scene manager factory.
		*/
		DV3D_STATUS destroy();

		/**
		* To check whether a scenemanager is already exists or not. 
		*/
		unsigned char isSceneMgrExist (int32_t planeId);

		/**
		* For testing purpose
		* To forcefully render all the scenes loaded without having the need of a plane call back.
		*/
		void natRenderAllScnMgrs(unsigned int width, unsigned int height);

	private:
	
		SceneManagerFactory();

		/**
		* Map of <planeId, scenemanagers>. Every new scenemanager created is added to this map.
		*/
		GraphicsTemplates::Map<unsigned int, SceneManager*> m_PlnScnMgrMap;
		GraphicsTemplates::DynamicArray<unsigned int> m_PlaneIdArray; /* Required for Deleting the entire scenemanagers created */

};


#endif // _SCNMGRFACTORY_H