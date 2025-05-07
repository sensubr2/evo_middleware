/*****************************************************************************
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
*  Description	       :  Mali scene specific details
*  File Name           :  MaliScene.cpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/


#include "mde/mde.h"
#include "MaliScene.hpp"
#include "ShaderManager.hpp"
#include "dummylock.hpp"
#include "MDECore.hpp"
#include "egladapter.h"
#include "davincidebug.h"

using namespace MDE;

MaliScene :: MaliScene(vec3 pos, char *pathName)
: Scene(pos)
{
	DBG((CVR_API, MOD_DV3D, "MaliScene :: MaliScene() : Entry \n"));

	m_ScnAsset = NULL;
	m_ActiveCamera = NULL;
	m_PlayHeadPosition = 0.0f;
	mAppTexSurface = 0;

	m_MaliCore = new MDECore();
	if (m_MaliCore)
		m_MaliCore->init(pathName);

	m_ScnShader = 0;
	
#ifdef _UPC_SCENE
	m_ScnShader = ShaderManager::getInstance().getShader(SHADER_UPC_DEFAULT, m_MaliCore);
#else
	m_ScnShader = ShaderManager::getInstance().getShader(SHADER_ARGB2RGBA_TEXTURING, m_MaliCore);
#endif

	DBG((CVR_API, MOD_DV3D, "MaliScene :: MaliScene() : Exit \n"));

}

MaliScene :: ~MaliScene()
{
	DBG((CVR_API, MOD_DV3D, "MaliScene :: ~MaliScene() : Entry \n"));
	destroy();
	DBG((CVR_API, MOD_DV3D, "MaliScene :: ~MaliScene() : Exit \n"));	
}

/**
*  To initialize the member variables of scene class. 
*  Creates a new camera, sets the scene state ot SCENE_IDLE, sets teh visibility flag.
*/
DV3D_STATUS MaliScene :: initialize(bool visib_flag, unsigned int scnId)
{
	DV3D_STATUS status = DV3D_ERROR;
	DBG((CVR_API, MOD_DV3D, "MaliScene :: initialize() : Entry \n"));
	acquireSceneLock();
	m_ActiveCamera = new Camera();
	if(m_ActiveCamera)
	{
		m_ScnState = SCENE_IDLE;
		m_ScnId = scnId;
		m_IsVisible = visib_flag;
		status = DV3D_OK;
	}
	releaseSceneLock();
	DBG((CVR_API, MOD_DV3D, "MaliScene :: initialize() : Exit \n"));
	return status;
}

DV3D_STATUS MaliScene :: setSceneAnimConfig(SceneAnimConfig *scnAnim)
{
	DV3D_STATUS status = DV3D_ERROR;
	DBG((CVR_API, MOD_DV3D, "MaliScene :: setSceneAnimConfig() : Entry \n"));

	if(!scnAnim)
		return status;
	
	acquireSceneLock();
	if (m_ScnState == SCENE_IDLE)
	{
		m_ScnAnimConfig.m_StartMarker = scnAnim->m_StartMarker/1000.0f;
		m_ScnAnimConfig.m_EndMarker = scnAnim->m_EndMarker/1000.0f;
		m_ScnAnimConfig.m_LoopCount = scnAnim->m_LoopCount;
		m_ScnAnimConfig.m_IsLoopAnimation= scnAnim->m_IsLoopAnimation;
		m_ScnAnimConfig.m_IsReverseAnimation = scnAnim->m_IsReverseAnimation;
		m_ScnAnimConfig.pSceneAnimStatusCbk = scnAnim->pSceneAnimStatusCbk;
		m_ScnAnimConfig.userData = scnAnim->userData;
		m_ScnState = SCENE_ANIM_CONFIGURED;
		status = DV3D_OK;
		DBG((CVR_API, MOD_DV3D, "MaliScene :: setSceneAnimConfig(): Setting new animation  \n"));
	}
	else
	{
		DBG((CVR_ERR, MOD_DV3D, "MaliScene :: setSceneAnimConfig() : Didnt set new animation as scene is not idle. \n"));
	}
	releaseSceneLock();
	DBG((CVR_API, MOD_DV3D, "MaliScene :: setSceneAnimConfig() : Exit \n"));
	return status;
}

void MaliScene :: updateNextPosition(float elapsedTime)
{
	DBG((CVR_API, MOD_DV3D, "MaliScene :: updateNextPosition() : Entry \n"));
	switch(m_ScnState)
	{
		case SCENE_ANIM_CONFIGURED:
			if (m_ScnAnimConfig.m_IsReverseAnimation)
				m_PlayHeadPosition = m_ScnAnimConfig.m_EndMarker;
			else
				m_PlayHeadPosition = m_ScnAnimConfig.m_StartMarker;

			if (m_ScnAnimConfig.pSceneAnimStatusCbk)
			{
				(m_ScnAnimConfig.pSceneAnimStatusCbk)((DV3D_SCN)this, (void*)m_ScnAnimConfig.userData, SCENE_ANIM_CONFIGURED);
			}

			m_ScnState = SCENE_ANIM_STARTED;
		break;

		case SCENE_ANIM_STARTED: 
			m_ScnState = SCENE_ANIM_RUNNING;

			if (m_ScnAnimConfig.pSceneAnimStatusCbk)
				(m_ScnAnimConfig.pSceneAnimStatusCbk)(this, (void*)m_ScnAnimConfig.userData, SCENE_ANIM_STARTED);
		break;

		case SCENE_ANIM_RUNNING:
			if (m_ScnAnimConfig.m_IsReverseAnimation)
			{
				m_PlayHeadPosition -= (elapsedTime);

				if(m_PlayHeadPosition <= m_ScnAnimConfig.m_StartMarker)
				{
					m_PlayHeadPosition = m_ScnAnimConfig.m_StartMarker;
					m_ScnState = SCENE_ANIM_END;
				}

			}
			else
			{
				m_PlayHeadPosition += (elapsedTime);
				if(m_PlayHeadPosition >= m_ScnAnimConfig.m_EndMarker)
				{
					m_PlayHeadPosition = m_ScnAnimConfig.m_EndMarker;
					m_ScnState = SCENE_ANIM_END;
				}
			}

		break;

		case SCENE_ANIM_END:
			if(m_ScnAnimConfig.m_IsLoopAnimation && ((--m_ScnAnimConfig.m_LoopCount) > 0 ))
			{
				m_ScnState = SCENE_ANIM_CONFIGURED;
			}
			else // Not loop animation or loop is over
			{
				if (m_ScnAnimConfig.pSceneAnimStatusCbk)
	 				(m_ScnAnimConfig.pSceneAnimStatusCbk)(this, (void*)m_ScnAnimConfig.userData, SCENE_ANIM_END);			
				m_ScnState = SCENE_IDLE;
			}
		
		break;

		case SCENE_LOADED:
			m_ScnState = SCENE_IDLE;
		break;

		case SCENE_IDLE:
		break;
	}
	DBG((CVR_API, MOD_DV3D, "MaliScene :: updateNextPosition() : Exit \n"));

}

extern unsigned int enableGLLogs;

void MaliScene :: setGLRenderingStates()
{
	DBG((CVR_API, MOD_DV3D, "MaliScene :: setGLRenderingStates() : Entry \n"));
	if(m_ScnProp.isCullingEnabled)
	{
		glFrontFace(GL_CCW);
		glEnable(GL_CULL_FACE);
		glCullFace(GL_BACK);
	}
	else
	{
		glDisable(GL_CULL_FACE);
		
	}

	if(m_ScnProp.isDepthTestEnabled)
	{
		glEnable(GL_DEPTH_TEST);
		// glDepthFunc()
	}
	else
	{
		glDisable(GL_DEPTH_TEST);
		// glDepthFunc()
	}


	/*
	* Bonnie: - This blend equation has been added to achieve invisibility by passing textures with alpha channel 0 
	* final color = source_color x source_alpha (0 for invisible texture) + dest_color x dest_one_minus_src_alpha ( 1 for alpha 0 textures)
	* or discard fragments with alpha = 0 in the fragment shader. 
	*/
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	//glBlendFuncSeperate()

	DBG((CVR_API, MOD_DV3D, "MaliScene :: setGLRenderingStates() : Exit \n"));
}
DV3D_STATUS MaliScene :: render(float fElapsedTime)
{
	static float lastTime = 0.0f;
	float currTime = 0.0f;//m_MaliCore->m_Timer->getTime();
	float elapsedTime =  fElapsedTime; //m_MaliCore->m_Timer->getInterval(); //currTime - lastTime;
    DV3D_STATUS retVal = DV3D_OK;
	
	DBG((CVR_API, MOD_DV3D, "MaliScene :: render() : Entry, fElapsedTime[%f] \n", fElapsedTime));

	acquireSceneLock();	
	EGLAdapter_MakeCurrent(EGLAdapter_GetDefaultDisplay(), EGLAdapter_GetPrimaryEGLSurface(), EGLAdapter_GetPrimaryEGLSurface(), EGLAdapter_GetDefaultEGLContext());
	
	setGLRenderingStates();
	updateNextPosition(elapsedTime);

	m_MaliCore->m_MaliContext->setProgram(m_ScnShader);
	if(m_ScnProp.useSceneCamera)
	{
		m_ActiveCamera->updateCamParametersFromScene(m_ScnAsset, m_PlayHeadPosition);
	}
	traverse(m_ScnAsset->getTree(0), m_MaliCore->m_MaliContext, m_ActiveCamera->getViewProjMatrix(), m_WorldMat, m_PlayHeadPosition);
		
	lastTime = currTime;
	releaseSceneLock();

	DBG((CVR_API, MOD_DV3D, "MaliScene :: render() : Exit \n"));
	return retVal;
}

void MaliScene :: setNodeMaterialProperties(MDE::MaterialAsset *nodeMaterial, MDE::Context *context, float currTime)
{
		DBG((CVR_API, MOD_DV3D, "MaliScene :: setNodeMaterialProperties : Entry \n"));
	

		/* This is tried as a POC, actual implemention requires proper design and analysis */
#ifdef ENABLE_VIDEO_TEXTURE
	
		/* Dv3 custom convention "Video" - Collada user tag for identifying video material */
		if((strstr(nodeMaterial->name.getCharString(),"Video") != NULL))
		{
			glBindTexture(GL_TEXTURE_2D, EGLAdapter_GetVideoTextureID());
			EGLAdapter_SetImageTargetTexture2DOES((EGLImageKHR) EGLAdapter_GetImageKHRVideoFrame((getVideoSurfaceID())));
		//Invoke  video capture, yet to decide live video or secondary video.
		}
#endif/* ENABLE_VIDEO_TEXTURE */

		// Check for diffuse texture
		TextureAsset* diffuse = nodeMaterial->getMap("diffuse");
		if (diffuse)
		{
			if(mAppTexSurface)
			{
				EGLAdapter_NewTargetTexture2DOES(0, mAppTexSurface);
			}
			context->setUniformSampler("DIFFUSE_MAP", diffuse->getTexture());
		}

		// Check for spec level texture
		TextureAsset* spec_level = nodeMaterial->getMap("spec_level");
		if(spec_level)
		{
			context->setUniformSampler("TEXTURE_SPEC_LEVEL", spec_level->getTexture());
		}

		// Check for ambient attribute
		Attribute* diffuseMat = nodeMaterial->getAttribute("diffuse");
		if(diffuseMat)
		{
			float values[4];
			diffuseMat->getValue(currTime, values);
			context->setUniform("MATERIAL_DIFFUSE", 4, 1, values);
		}
		// Check for ambient attribute
		Attribute* ambient = nodeMaterial->getAttribute("ambient");
		if(ambient)
		{
			float values[4];
			ambient->getValue(currTime, values);
			context->setUniform("MATERIAL_AMBIENT", 4, 1, values);
		}

		// Check for specular attribute
		Attribute* specular = nodeMaterial->getAttribute("specular");
		if(specular)
		{
			float values[4];
			specular->getValue(currTime, values);
			context->setUniform("MATERIAL_SPECULAR", 4, 1, values);
		}

		// Check for shininess attribute
		Attribute* shininess = nodeMaterial->getAttribute("shininess");
		if(shininess)
		{
			float value;
			shininess->getValue(currTime, &value);
			context->setUniform("MATERIAL_SHININESS", value);
		}

		DBG((CVR_API, MOD_DV3D, "MaliScene :: setNodeMaterialProperties : Exit \n"));

}

void MaliScene :: renderNodeGeometry (NodeAsset* nodeAsset, Context* context, float currTime)
{
	DBG((CVR_API, MOD_DV3D, "MaliScene :: renderNodeGeometry : Entry \n"));

	for (unsigned int i = 0; i < nodeAsset->getBatchCount(); i++)
	{
		Batch b = nodeAsset->getBatch(i);
		if (b.material)
		{
			setNodeMaterialProperties(b.material, context, currTime);
		}
		if (b.geometry)
		{
			b.geometry->draw();
		}
	}
	DBG((CVR_API, MOD_DV3D, "MaliScene :: renderNodeGeometry : Exit \n"));
}

void MaliScene :: traverse(MDE::Tree<MDE::NodeAsset*>* node, Context* context, MDE::mat4 ProjViewMat, mat4 WorldMat, float currTime)
{
	vec3 mDefaultCamPos;
	vec3 curCam;
	if (!node)
	{
		return;
	}
	DBG((CVR_API, MOD_DV3D, "MaliScene :: traverse() : Entry \n"));
	traverse(node->getNextSibling(), context, ProjViewMat, WorldMat, currTime);

	if (node->data)
	{
		WorldMat *= node->data->sampleLocalTransform(currTime);
		node->data->setAbsoluteTransform(WorldMat);
		curCam = m_ActiveCamera->getCamPos();
	/*	printf("World Matrix =  %f\t%f\t%f\t%f\n%f\t%f\t%f\t%f\n%f\t%f\t%f\t%f\n%f\t%f\t%f\t%f\n\n\n", WorldMat.m[0],WorldMat.m[1],WorldMat.m[2],WorldMat.m[3],
													WorldMat.m[4],WorldMat.m[5],WorldMat.m[6],WorldMat.m[7],
													WorldMat.m[8],WorldMat.m[9],WorldMat.m[10],WorldMat.m[11],
													WorldMat.m[12],WorldMat.m[13],WorldMat.m[14],WorldMat.m[15]);*/

		context->setUniformMatrix("WORLD", WorldMat);
		context->setUniformMatrix("PROJ_VIEW", ProjViewMat);
		context->setUniform("CAM_POS", curCam);
		
		renderNodeGeometry(node->data, context, currTime);
		
		if(m_ScnProp.isReflected)
		{	
			mat4 reflMat = mat4::reflect(WorldMat);
			node->data->setAbsoluteTransform(reflMat);
			curCam = m_ActiveCamera->getCamPos();	

			glEnable(GL_BLEND);
			glBlendColor(0.0f, 0.0f, 0.0f, 0.3f);
			glBlendFunc(GL_CONSTANT_ALPHA, GL_ZERO);
			glDisable(GL_CULL_FACE);
			glEnable(GL_DEPTH_TEST);
			
			context->setUniformMatrix("WORLD", reflMat);
			context->setUniformMatrix("PROJ_VIEW", ProjViewMat);
			context->setUniform("CAM_POS", curCam);
		
			renderNodeGeometry(node->data, context, currTime);
			setGLRenderingStates();
	
		
		}
	}
	traverse(node->getFirstChild(), context, ProjViewMat, WorldMat, currTime);
	DBG((CVR_API, MOD_DV3D, "MaliScene :: traverse () : Exit \n"));
}

DV3D_STATUS MaliScene :: destroy()
{
	DV3D_STATUS status = DV3D_ERROR;
	DBG((CVR_API, MOD_DV3D, "MaliScene::destroy() : Entry \n"));
		
	acquireSceneLock();
	m_ScnShader = 0;

	if(m_ActiveCamera)
	{
		delete m_ActiveCamera;
		m_ActiveCamera = 0;
	}

	m_MaliCore->m_MaliContext->makeCurrent();

	
	if(mAppTexSurface)
	{
		// Deletion of gl Texture associated with mAppTexSurface when EPG disposes the surface plane 
		mAppTexSurface = 0;
	}

	if(m_ScnAsset)
	{
		m_ScnAsset = 0;
	}

	if (m_MaliCore)
		delete m_MaliCore;

	EGLAdapter_DetachContext();

	status = DV3D_OK; 
	releaseSceneLock(); 
	
	DBG((CVR_API, MOD_DV3D, "MaliScene::destroy() :Exit  \n"));
	return status;
}

DV3D_STATUS MaliScene :: setAppTexture(char *matName, DV3_EGL_SURFACE* pixmapSurface)
{
	DV3D_STATUS status = DV3D_BADPARAM;

	DBG((CVR_API, MOD_DV3D,  "MaliScene::setAppTexture() : Entry \n"));

	if(!(unsigned int)matName || !(unsigned int)pixmapSurface)
	{
		DBG((CVR_ERR, MOD_DV3D, "Maliscene::setAppTexture() : Error, matName or pixmapSurface is NULL"));
		return status;
	}
	status = DV3D_ERROR;
	acquireSceneLock();

	mAppTexSurface = pixmapSurface;
	replaceTexIDOfMaterial(matName, mAppTexSurface->textureId);
	EGLAdapter_NewTargetTexture2DOES(0/*dummy*/, mAppTexSurface);
	status = DV3D_OK;	
	
	releaseSceneLock();
	DBG((CVR_API, MOD_DV3D,  "MaliScene::setAppTexture() : Exit \n"));
	return status;
}


/*TODO: Keeping an mAppTexSurface is wrong. Instead add new map (like diffuse) to the materialAsset.
 While traversing first check for an AppMap if its not there use diffuse else use AppMap for texture. */
DV3D_STATUS MaliScene :: replaceTexIDOfMaterial(char *matName, GLuint newTexID)
{
	unsigned int assetCount;
	DV3D_STATUS status = DV3D_BADPARAM;
	GLuint texId;
	DBG((CVR_API, MOD_DV3D, "MaliScene::setAppTexture() : Entry \n"));

	if(!matName || newTexID <= 0)
	{
			DBG((CVR_ERR, MOD_DV3D, "BRB:: MaliScene::replaceTexIDOfMaterial() : Error ! Invalid texture OR material name \n"));
			return status;
	}

	if (m_ScnAsset == 0)
	{
		status = DV3D_ERROR;
		DBG((CVR_ERR, MOD_DV3D, "BRB:: MaliScene::replaceTexIDOfMaterial() : Error! Scene not loaded or scene load failed \n"));
		return status;
	}
	acquireSceneLock();

	assetCount = m_ScnAsset->getAssetCount(Asset::TYPE_MATERIAL);

	for(unsigned int i = 0; i < assetCount; i++)
	{
		MDE::MaterialAsset* assetMat = (MDE::MaterialAsset*) m_ScnAsset->getAsset(Asset::TYPE_MATERIAL, i);

		if (assetMat && matName)
		{
			if(strstr(assetMat->name.getCharString(), matName) != NULL)
			{

				TextureAsset* assetTex = assetMat->getMap("diffuse");
				if (assetTex)
				{
					if(assetTex->getType()  == Asset::TYPE_TEXTURE2D)
					{
						MDE::Texture2D* texture = ((MDE::Texture2DAsset*)assetTex)->getTexture2D();
						if(texture)
						{
							texId = texture->getHandle();
							texture->replaceHandle(newTexID);
							glDeleteTextures(1, &texId);
							status = DV3D_OK;
							DBG((CVR_API, MOD_DV3D, "BRB:: MaliScene::replaceTexIDOfMaterial() : Setting MatName[%s] newTexID[%d] oldTexId[%d]\n",
								matName,
								newTexID,
								texId));

						}
					}
				}
			}
		}
		else
		{
			status = DV3D_BADPARAM;
		}
	}

	if(status == DV3D_OK)
	{
		DBG((CVR_API, MOD_DV3D,"BRB:: MaliScene::replaceTexIDOfMaterial() : SUCCESS!!"));
	}
	else
	{
		DBG((CVR_ERR, MOD_DV3D,"BRB:: MaliScene::replaceTexIDOfMaterial() : failed!!"));
	}

	releaseSceneLock();
	DBG((CVR_API, MOD_DV3D, "MaliScene::setAppTexture() : Exit \n"));
	return status;
}


DV3D_STATUS MaliScene :: load(char *fileName)
{
	DV3D_STATUS status = DV3D_BADPARAM;
	DBG((CVR_API, MOD_DV3D, "MaliScene::load() : Entry \n"));

	if(!fileName)
	{
		DBG((CVR_ERR, MOD_DV3D, "MaliScene::load() : fileName is null \n"));
		return status;
	}

	acquireSceneLock();

	m_MaliCore->m_MaliContext->makeCurrent();
	
	status = DV3D_OK;
	m_ScnAsset = m_MaliCore->m_Proxy->getSceneAsset(fileName);

	if(!m_ScnAsset)
	{
		DBG((CVR_ERR, MOD_DV3D, "MaliScene::load() : FAILED !!  Scene load Error. \n"));
		status = DV3D_ERROR;
	}

	EGLAdapter_DetachContext();
	releaseSceneLock();

	DBG((CVR_API, MOD_DV3D, "MaliScene::load() :Exit \n"));
	return status;
}


DV3D_STATUS MaliScene :: stopSceneAnim(void)
{
	DV3D_STATUS status = DV3D_ERROR;
	
	DBG((CVR_API, MOD_DV3D, "MaliScene :: setSceneAnimConfig() : Entry \n"));
	
	acquireSceneLock();
	if (m_ScnState == SCENE_ANIM_RUNNING)
	{
		m_PlayHeadPosition = m_ScnAnimConfig.m_EndMarker;;
		m_ScnState = SCENE_ANIM_END;
		status = DV3D_OK;
		DBG((CVR_API, MOD_DV3D, "MaliScene :: stopSceneAnim()  \n"));
	}
	else
	{
		DBG((CVR_ERR, MOD_DV3D, "MaliScene :: stopSceneAnim() : Didnt stop animation as scene is not SCENE_ANIM_RUNNING. \n"));
	}
	releaseSceneLock();
	DBG((CVR_API, MOD_DV3D, "MaliScene :: setSceneAnimConfig() : Exit \n"));
	return status;
}

