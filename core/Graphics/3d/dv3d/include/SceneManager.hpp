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

#ifndef _SCENEMANAGER_H
#define _SCENEMANAGER_H

#include "Scene.hpp"
#include "DynamicArray.hpp"

/**
* SceneManager class to manage the scenes.
* Provides various scene handling functions.
* Provides interfaces to load / unload / change visibility /render scenes.
*/
class SceneManager
{
	public:
		SceneManager(int32_t id);
		~SceneManager();

		/**
		* Initializes the membor variables of class.
		*/
		DV3D_STATUS initialize(void);

		/**
		* API to load a scene provided the pathName, and filename. If the scene is
		* successfully loaded a valid Scene pointer is returned. When a new scene is 
		* loaded it is added to the Scene array which scenemanager maintains. 
		*/
		Scene* loadScene (char *pathName, char *filename);

		/**
		* API to render all the scenes loaded through the scenemanager.
		* If a scene is visible, it will be rendered.
		*/
		DV3D_STATUS renderScenes(float fElapsedTime);

		/**
		* API to render all the scenes loaded through the scenemanager.
		* If a scene is visible, it will be rendered.
		*/
		DV3D_STATUS lockRendering(bool flag);

		/**
		* API to unload a scene. When a scene is unload the referenced textures, proxy, VBOs
		* and related resources will be unloaded.
		*/
		DV3D_STATUS unloadScene(Scene *scnObj);

		/**
		* API to set the visibility of the entire scenes loaded through the scenemanager.
		* TODO: When a plane or contained scenes is in invisible state, animations should not be rendered
		* but the timeline has to be advanced.
		*/
		DV3D_STATUS setSceneVisibility (unsigned int sceneIndex, bool flag);

		/**
		* API to check whether there are any active scenes in the scenemanager.
		*/	
		bool isSceneArrayEmpty(void);

		/**
		* API to get the id of the plane with which the scenemanager is attached.
		*/
		int32_t getAssociatedPlaneId(void);

	private:
		unsigned int m_NumScenes;
		int32_t m_AssociatedPlaneId;

		GraphicsTemplates::DynamicArray<Scene*> m_ScnArray;

};

#endif // _SCENEMANAGER_H