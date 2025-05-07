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
*  Description	       :  Collada scene specific details
*  File Name           :  ColladaScene.hpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#ifndef _MALISCENE_H
#define _MALISCENE_H

#include "mde/mde.h"
#include "Camera.hpp"
#include "Scene.hpp"
#include "MDECore.hpp"


class MaliScene : public Scene
{
	public:
		MaliScene(MDE::vec3 pos, char *pathName);
		~MaliScene();

		/**
		*  To initialize the member variables of scene class. 
		*  Creates a new camera, sets the scene state ot SCENE_IDLE, sets teh visibility flag.
		*/
		DV3D_STATUS initialize(bool visib_flag, unsigned int scnId);

		/**
		*  Renders the MaliScene loaded. 
		*  Maliscene rendering happens by traversing through the scene graph and rendering the 
		* geometries using the appropriate materials. 
		* Uses the traverse() to render. 
		*/		
		DV3D_STATUS render(float fElapsedTime);

		/**
		*  Renders the MaliScene loaded. 
		*  Maliscene rendering happens by traversing through the scene graph and rendering the 
		* geometries using the appropriate materials. 
		* Uses the traverse() to render. 
		*/	
		DV3D_STATUS destroy();

		/**
		*  Renders the MaliScene loaded. 
		*  Maliscene rendering happens by traversing through the scene graph and rendering the 
		* geometries using the appropriate materials. 
		* Uses the traverse() to render. 
		*/	
		DV3D_STATUS load(char *fileName);

		/**
		* API to set an APP texture. 
		* From the pixmap surface the gl Texture id will be created. 
		* Using the material name, it finds the texture associated with the particular material and replaces 
		* with new texture created out of pixmap surface.
		*/		
		DV3D_STATUS setAppTexture(char *matName, DV3_EGL_SURFACE* pixmapSurface);

		/**
		* API to set the scene animation configuration.
		* Once the scene is configured with an animation, the scene will start animating from the next refresh.
		*/		
		DV3D_STATUS setSceneAnimConfig(SceneAnimConfig *scnAnim);

		/**
		* API to stop the animation .
		*/		
		DV3D_STATUS stopSceneAnim(void);

		/**
		*  To replace a material's texture with a App texture. 
		* App Texture is a texture updated at run time by the EPG.
		*/		
		DV3D_STATUS replaceTexIDOfMaterial(char *matName, GLuint newTexID);

	private:

		/**
		* Private API which is used to calculate the next keyframe time(m_PlayHeadPosition) to be rendered.
		* The key frame time calculation depends upon the scene state. If the scene state is 
		* SCENE_IDLE then the key frame time remains constant. If the scene is animating then 
		* the m_PlayHeadPosition is added with the elapsed time. And it remains in the end marker of the animation
		* when the animation is over. 
		*/
		void updateNextPosition(float elapsedTime);

		/**
		* API to set the scene rendering properties.
		* Scene properties includes scene specific property like reflection, scene camera
		* and opengl specific rendering states like culling, depth test etc.
		*/		
		void setGLRenderingStates();

		/**
		* Traverse() traverse through the Mali scene graph created during the loadscene().
		* It traverse through each node and renders if its a geometry after setting the neccessary
		* materials and shaders.
		*/
		void traverse(MDE::Tree<MDE::NodeAsset*>* node, MDE::Context* context, MDE::mat4 ProjViewMat, MDE::mat4 WorldMat, float currTime);

		/**
		* setNodeMaterialProperties() sets the necessary materials and sets the shader inputs before 
		* rendering any node geometry.
		*/
		void setNodeMaterialProperties(MDE::MaterialAsset* nodeMaterial, MDE::Context* context, float currTime);

		/**
		* renderNodeGeometry() renders the node geometry during the traverse(). If a node is a renderable geometry.
		* glDrawElements () will be called with node's vertices.
		*/
		void renderNodeGeometry (MDE::NodeAsset* node, MDE::Context* context, float currtime);

		MDE::SceneAsset* m_ScnAsset;
		Camera* m_ActiveCamera;
		float m_PlayHeadPosition;


		MDECore* m_MaliCore;
		SceneAnimConfig m_ScnAnimConfig;

		MDE::Program* m_ScnShader;
		DV3_EGL_SURFACE *mAppTexSurface;

};

#endif //_MALISCENE_H
