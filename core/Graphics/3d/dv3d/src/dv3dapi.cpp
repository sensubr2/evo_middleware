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
*  File Name           :  dv3dapi.cpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#include "SceneManagerFactory.hpp"
#include "SceneManager.hpp"
#include "MaliScene.hpp"
#include "dv3dapi.h"
#include "egladapter.h"
#include "dummylock.hpp"
#include "Effects.hpp"
#include "Grid.hpp"
#include "ShaderManager.hpp"
#include "vecdatatypes.hpp"
#include "davinci2d.h"
#include "WaveEffect.hpp"
#include "SwirlEffect.hpp"
#include "RippleEffect.hpp"
#include "ElasticEffect.hpp"
//#include "davincidebug.h"
//#include "Transitions.hpp"



/**** SceneManagerFactory APIs *********/

/********************************************************************************************************************************
 *                                                                                                                              *   
 *  Function Name : dv3d_getSceneManagerInstance                                                                                            *
 *                                                                                                                              *
 *  Description   : API to create a scenemanager instance.                                                                *
 *  Parameters    :                                                                                                             *
 *                  1>  planeId    :  Id of the plane for which the scenemanager has to be created.
 *			2 > scnMgr   :  OUT param. Returns the pointer to the scenemanager created.
 *                                                                                                                              *
 *  Returns       : Returns DV3D_STATUS                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/ 
DV3D_STATUS dv3d_getSceneManagerInstance(unsigned int planeId, DV3D_SCN_MGR *scnMgr)
{
	DV3D_STATUS rc = DV3D_ERROR;
	DBG((CVR_API, MOD_DV3D, "dv3d_getSceneManagerInstance() : Entry\n"));
	

	if (planeId >= 0)
	{
		*scnMgr = (DV3D_SCN_MGR)SceneManagerFactory::instance().getScnMgrInstance(planeId);
		rc = (scnMgr)? DV3D_OK : DV3D_ERROR;
	}
	DBG((CVR_API, MOD_DV3D, "dv3d_getSceneManagerInstance() : Exit, retVal = %d\n", rc));
	return rc;
}

/********************************************************************************************************************************
 *                                                                                                                              *   
 *  Function Name : dv3d_destroySceneManagerInstance                                                                                            *
 *                                                                                                                              *
 *  Description   : API to destroy a scenemanager instance.                                                                *
 *  Parameters    :                                                                                                             *
 *                   1>  scnMgr    : Handle of the scenemanager to be destroyed.
 *                                                                                                                              *
 *  Returns       : Returns DV3D_STATUS                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/ 
DV3D_STATUS dv3d_destroySceneManagerInstance(DV3D_SCN_MGR scnMgr)
{
	DV3D_STATUS rc = DV3D_ERROR;
	DBG((CVR_API, MOD_DV3D, "dv3d_destroySceneManagerInstance() : Entry\n"));

	rc = SceneManagerFactory::instance().destroyScnMgr((SceneManager*)scnMgr);

	DBG((CVR_API, MOD_DV3D, "dv3d_destroySceneManagerInstance() : Exit, retVal = %d\n", rc));
	return rc;
}

/********************************************************************************************************************************
 *                                                                                                                              *   
 *  Function Name : dv3d_renderPlane                                                                                            *
 *                                                                                                                              *
 *  Description   : API to render a plane.                                                              *
 *  Parameters    :                                                                                                             *
 *                   1>  planeId    : The plane to be rendered.
 *			2 > fElapsedTime : The time elapsed since the previous composition.
 *                                                                                                                              *
 *  Returns       : Returns DV3D_STATUS                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/ 
DV3D_STATUS dv3d_renderPlane(unsigned int planeId, float fElapsedTime)
{
	DV3D_STATUS rc = DV3D_ERROR;
	SceneManager *scnMgr = 0;
	DBG((CVR_API, MOD_DV3D, "dv3d_renderPlane() : Entry\n"));
	acquireSceneManagerLock();
	if (SceneManagerFactory::instance().isSceneMgrExist(planeId))
	{
		scnMgr = SceneManagerFactory::instance().getScnMgrInstance(planeId);
		scnMgr->renderScenes(fElapsedTime);
		rc = DV3D_OK;
	}
	releaseSceneManagerLock();

	DBG((CVR_API, MOD_DV3D, "dv3d_renderPlane() : Exit, retVal = %d\n", rc));
	return rc;
}

/**********SceneManager APIs********/

/********************************************************************************************************************************
 *                                                                                                                              *   
 *  Function Name : dv3d_loadScene                                                                                            *
 *                                                                                                                              *
 *  Description   : API to load a scene, given a pathname and resource fileName.                                                              *
 *  Parameters    :                                                                                                             *
 *                   1>  scnMgr    :  Handle of the SceneManager through which the scene can be loaded
 *			2 > pathName : The path where scene file exists
 *                   3 > resFileName : The scene name.
 *			4 > scn 			: OUT param. Holds the pointer to the scene loaded.
 *  Returns       : Returns DV3D_STATUS                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/ 
DV3D_STATUS dv3d_loadScene(DV3D_SCN_MGR scnMgr, char *pathName, char *resFileName, DV3D_SCN *scn)
{
	DV3D_STATUS rc = DV3D_ERROR;
	SceneManager *scnMgrPtr = (SceneManager*)scnMgr;
	DBG((CVR_API, MOD_DV3D, "dv3d_loadScene() : Entry\n"));
	acquireSceneManagerLock();
	if(scnMgrPtr)
	{
		*scn = (DV3D_SCN)scnMgrPtr->loadScene(pathName, resFileName);
		
		SceneProperties scnProp;
		scnProp.isReflected = false;
		scnProp.isStaticScene = false; // temp
		scnProp.useSceneCamera = true;
		scnProp.isCullingEnabled = true;
		scnProp.isDepthTestEnabled = true;
		((Scene*)*scn)->setSceneProperties(scnProp);
		((Scene*)*scn)->setSceneVisibility(1);

		rc = (scn)? DV3D_OK : DV3D_ERROR;
	}
	DBG((CVR_API, MOD_DV3D, "dv3d_loadScene() : Exit, retVal = %d\n", rc));
	releaseSceneManagerLock();
	return rc;
}

/********************************************************************************************************************************
 *                                                                                                                              *   
 *  Function Name : dv3d_lockRendering                                                                                            *
 *                                                                                                                              *
 *  Description     : Entire refresh will be locked                                                            *
 *  Parameters    :                                                                                                             *
 *                   1>  scnMgr     :  
 *			2 > flag		 : Flag saying true -lock / false - unlock.
 *  Returns       : Returns DV3D_STATUS                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/ 
DV3D_STATUS dv3d_lockRendering(DV3D_SCN_MGR scnMgr, bool flag)
{
	DV3D_STATUS rc = DV3D_ERROR;
	SceneManager *scnMgrPtr = (SceneManager*)scnMgr;
	DBG((CVR_API, MOD_DV3D, "dv3d_lockRendering() : Entry\n"));

	if (scnMgrPtr)
	{
		rc = scnMgrPtr->lockRendering(flag);
	}

	DBG((CVR_API, MOD_DV3D, "dv3d_lockRendering() : Exit, retVal = %d\n", rc));
	return rc;
}

/********************************************************************************************************************************
 *                                                                                                                              *   
 *  Function Name : dv3d_unloadScene                                                                                            *
 *                                                                                                                              *
 *  Description     :  API to unload a scene                                                           *
 *  Parameters    :                                                                                                             *
 *                   1 >  scnMgr    : Handle of the SceneManager through which the scene was loaded. 
 *			2 >  scn		 : Handle of the scene to be unloaded
 *  Returns       : Returns DV3D_STATUS                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/ 
DV3D_STATUS dv3d_unloadScene(DV3D_SCN_MGR scnMgr, DV3D_SCN scn)
{
	DV3D_STATUS rc = DV3D_ERROR;
	SceneManager* scnMgrPtr = (SceneManager*)scnMgr;
	Scene* scnPtr = (Scene*)scn;
	DBG((CVR_API, MOD_DV3D, "dv3d_unloadScene() : Entry\n"));

	if(scnMgrPtr && scnPtr)
	{
		rc = scnMgrPtr->unloadScene(scnPtr);
	}

	DBG((CVR_API, MOD_DV3D, "dv3d_unloadScene() : Exit, retVal = %d\n", rc));
	return rc;
}

/******** Scene ***********/

/********************************************************************************************************************************
 *                                                                                                                              *   
 *  Function Name : dv3d_setVisible                                                                                            *
 *                                                                                                                              *
 *  Description     :  API to set the visibility of the scene                                                         *
 *  Parameters    :                                                                                                             *
 *                   1 >  scn    	 : Handle of the scene for which the visibility has to be changed.
 *			2 >  flag 		 :  true - visible / false - invisible.
 *  Returns       : Returns DV3D_STATUS                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/ 
DV3D_STATUS dv3d_setVisible(DV3D_SCN scn, bool flag)
{
	DV3D_STATUS rc = DV3D_ERROR;
	Scene *scnPtr = (MaliScene*)scn;
	DBG((CVR_API, MOD_DV3D, "dv3d_setVisible() : Entry\n"));

	if(scn)
	{
		rc = scnPtr->setSceneVisibility(flag);
	}

	DBG((CVR_API, MOD_DV3D, "dv3d_setVisible() : Exit, retVal = %d \n", rc));
	return rc;
}
/********************************************************************************************************************************
 *                                                                                                                              *   
 *  Function Name : dv3d_configureAnimation                                                                                            *
 *                                                                                                                              *
 *  Description     :  API to configure a scene animation.                                                      *
 *  Parameters    :                                                                                                             *
 *                   1 >  scn    	 :  Handle of the scene for which the animation has to be configured.
 *			2 >  scnAnim 	 :  Scene Animation Configuration.
 *  Returns       : Returns DV3D_STATUS                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/ 
DV3D_STATUS dv3d_configureAnimation(DV3D_SCN scn, SceneAnimConfig scnAnim)
{
	DV3D_STATUS rc = DV3D_ERROR;
	Scene* scnPtr = (MaliScene*) scn;
	DBG((CVR_API, MOD_DV3D, "dv3d_configureAnimation() : Entry\n"));

	if(scnPtr)
	{
		rc = scnPtr->setSceneAnimConfig(&scnAnim);
	}
	DBG((CVR_API, MOD_DV3D, "dv3d_configureAnimation() : Exit, retVal = %d\n", rc));
	return rc;
}
/********************************************************************************************************************************
 *                                                                                                                              *   
 *  Function Name : dv3d_setAppTexture                                                                                            *
 *                                                                                                                              *
 *  Description     :  API to set App Texture                                                       *
 *  Parameters    :                                                                                                             *
 *                   1 >  scn    		 :  Handle of the scene for material texture has to be replaced.
 *			2 >  matName 	 :  Name of the material for which the texture has to be changed.
 *			3 > canvas		 :  The canvas from which new texture has to be created.
 *  Returns       : Returns DV3D_STATUS                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/ 
DV3D_STATUS dv3d_setAppTexture(DV3D_SCN scn, char *matName, DavinciCanvas* canvas)
{
	Scene *scnPtr = (MaliScene*)scn;
	DavinciCanvas *canvasPtr = 0;
	DBG((CVR_API, MOD_DV3D, "dv3d_setAppTexture() : Entry,\n" ));

	canvasPtr = canvas;

	acquireSceneLock();
	if( matName && canvasPtr && scnPtr)
	{
		scnPtr->setAppTexture(matName, getPixmapSurface(canvas));
	}
	else
	{
		DBG((CVR_ERR, MOD_DV3D, "dv3d_setAppTexture() : Error !! Invalid Texture Parameters \n" ));
	}
	releaseSceneLock();

	DBG((CVR_ERR, MOD_DV3D, "dv3d_setAppTexture() : Exit, \n"));
	return DV3D_OK;
}

/********************************************************************************************************************************
 *                                                                                                                              *   
 *  Function Name : dv3d_drawQuad                                                                                            *
 *                                                                                                                              *
 *  Description     :  API to draw a quad.   Draws in clip space  (-1, -1) to (1, 1)                                                       *
 *  Parameters    :                                                                                      *
 *                   1 >  x1    		 :  left most x cordinate
 *			 2 > y1			 :  bottom Y cordinate
 *			2 >  width	 	 :  To calculate right most x cordinate  ( x1 + width)
 *			3 > height		 :  To calculate top y cordinate (y1 + height).
 *  Returns       : Returns DV3D_STATUS                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/ 
void dv3d_drawQuad(int x1, int y1, int width, int height, unsigned int texId, float texScaleX, float texScaleY, float elapsedTime, int isStillPlane)
{
	static TexturedGeometry *cmpstnGrid = 0;	
	DBG((CVR_API, MOD_DV3D, "dv3d_drawQuad : Entry \n"));
	EGLAdapter_MakeCurrent(EGLAdapter_GetDefaultDisplay(), EGLAdapter_GetPrimaryEGLSurface(), EGLAdapter_GetPrimaryEGLSurface(), EGLAdapter_GetDefaultEGLContext());
	if(cmpstnGrid)
	{
		cmpstnGrid->SetTexture(texId, vec2(texScaleX, texScaleY));
		cmpstnGrid->Build();
		cmpstnGrid->Render(elapsedTime);
	}
	else
	{
		cmpstnGrid = new Grid(vec3(-x1, -y1, 0.0f), width, height, 1, 1, texId, vec2(texScaleX, texScaleY));
	}
	EGLAdapter_DetachContext();
	DBG((CVR_API, MOD_DV3D, "dv3d_drawQuad : Exit \n"));
}



/* For test purposes */
void dv3d_natRenderAll(void)
{
	SceneManagerFactory::instance().natRenderAllScnMgrs(1280, 1080);
}


DV3D_STATUS dv3d_stopAnimation(DV3D_SCN scn)
{
	DV3D_STATUS rc = DV3D_ERROR;
	Scene* scnPtr = (MaliScene*)scn;
	
	DBG((CVR_API, MOD_DV3D, "dv3d_configureAnimation() : Entry\n"));

	if(scnPtr)
	{
		rc = scnPtr->stopSceneAnim();
	}
	DBG((CVR_API, MOD_DV3D, "dv3d_configureAnimation() : Exit, retVal = %d\n", rc));
	return rc;
}

