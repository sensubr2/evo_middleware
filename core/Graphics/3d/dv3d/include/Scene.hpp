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

#ifndef _SCENE_H
#define _SCENE_H

#include "mde/mde.h"
#include "dv3ddefines.h"
#include "dv3dapi.h"

/**
* Scene Property structure
* Holds various scene rendering related informations.
*/
struct SceneProperties
{
	bool isReflected; /* To enable /disable reflection of scene. */
	bool isStaticScene; /* Currently unsed. */
	bool useSceneCamera; /* Flag to use the camera inbuilt with the scene or use different camera */
	bool isCullingEnabled; /* Flag to enable / disable culling. */
	bool isDepthTestEnabled; /* Flag to enable / disable depth test  */
};

/**
* Abstract Base class for all the scenes.
* All the scene class has to inherit from the scene class. eg MaliScene, ColladaScene  or CustomScene. 
* Provides various scene related functionalities. 
*/

class Scene
{
	public:
		Scene(MDE::vec3 pos);
		virtual ~Scene();
		
		/**
		*  To set the position of a scene in world space.
		*/
		void setPosition(float x, float y, float z);

		/**
		*  To initialize the member variables of scene class. 
		*  Virtual function, the derived class has to override.
		*/
		virtual DV3D_STATUS initialize(bool visibilityFlag, unsigned int id);

		/**
		*  To load a scene from the file system.
		*  Virtual function, the derived class has to provide a load() for loading a scene.
		*/
		virtual DV3D_STATUS load(char *fileName) = 0 ;

		/**
		*  To render a scene frame at the given time.
		*/
		virtual DV3D_STATUS render(float fElpasedTime) = 0;
		
		/**
		*  To destroy the scene and unload the resources referred by the scene.
		*/
		virtual DV3D_STATUS destroy() = 0;

		/**
		*  To replace a material's texture with a App texture. 
		* App Texture is a texture updated at run time by the EPG.
		*/
		virtual DV3D_STATUS replaceTexIDOfMaterial(char *matName, GLuint newTexID) = 0;

		/**
		* To change the visibility of the scene. 
		* If the scene visibility is set to false, the scene will not be rendered.
		*/
		DV3D_STATUS setSceneVisibility(bool flag);
		
		/**
		* Getter functions to get the visibility status of the scene.
		*/
		bool isSceneVisible();

		
		/**
		* API to set the scene rendering properties.
		* Scene properties includes scene specific property like reflection, scene camera
		* and opengl specific rendering states like culling, depth test etc.
		*/
		DV3D_STATUS setSceneProperties(SceneProperties scnProp);

		/**
		* API to get the scene rendering properties.
		*/
		const SceneProperties* getSceneProperties();

		/**
		* API to set the scene animation configuration.
		* Once the scene is configured with an animation, the scene will start animating from the next refresh.
		*/
		virtual DV3D_STATUS setSceneAnimConfig(SceneAnimConfig *scnAnim)= 0;

		/**
		* API to set an APP texture. 
		* From the pixmap surface the gl Texture id will be created. 
		* Using the material name, it finds the texture associated with the particular material and replaces 
		* with new texture created out of pixmap surface.
		*/
		virtual DV3D_STATUS setAppTexture(char *matName, DV3_EGL_SURFACE* pixmapSurface);

		/**
		* API to stop  the animation. 
		*/
		virtual DV3D_STATUS  stopSceneAnim(void) =0 ;
		
		/**
		* API to get the scene Id. 
		*/
		unsigned int getMyId(void);

	protected:
		bool m_IsVisible;
		MDE::vec3 m_Pos;
		MDE::mat4 m_WorldMat;

		bool m_IsReflected;
		unsigned int m_ScnId;
		SceneProperties m_ScnProp;
		SceneState m_ScnState;

	private:

};

#endif //_SCENE_H
