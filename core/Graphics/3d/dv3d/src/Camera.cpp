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
*  Description	       :  Camera related functionalities
*  File Name           :  Camera.cpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/


#include "Camera.hpp"
#include "davincidebug.h"

using namespace MDE;

Camera :: Camera()
{
	setDefaultCam();
	m_CamNode = 0;
	m_CamTargetNode = 0;
}

Camera :: ~Camera()
{

	/*No need of releasing these cam nodes cos it might have already released during the SceneAsset Release..*/
	m_CamNode = 0;
	m_CamTargetNode = 0;

}

DV3D_STATUS Camera :: setViewAttributes( MDE::vec3 pos, MDE::vec3 lookAt, MDE::vec3 upVec)
{
	DV3D_STATUS status = DV3D_OK;
	m_CamViewAttr.m_CamPos = pos;
	m_CamViewAttr.m_CamLookAt = lookAt;
	m_CamViewAttr.m_CamUpVec = upVec;
	m_CamViewAttr.m_ViewMat = mat4::lookAt( m_CamViewAttr.m_CamPos,
											m_CamViewAttr.m_CamLookAt,
											m_CamViewAttr.m_CamUpVec );

	m_ViewProjMat = m_CamProjAttr.m_ProjMat * m_CamViewAttr.m_ViewMat;
	return status;
}

DV3D_STATUS Camera :: setProjAttributes( float camFov, float camAspect, float camZNear, float camZFar)
{
	DV3D_STATUS status = DV3D_BADPARAM;
	if(camFov <= 0.0f)
    {
    	camFov = 30.0f;
        DBG((CVR_ERR, MOD_DV3D, "CAMERA FOV is less than or equal to 0.0, ideally it should be greater than 30.0 "));
    }
	m_CamProjAttr.m_CamFOV = camFov;
	m_CamProjAttr.m_CamAspectRatio = camAspect;
	if (camZNear <= 0.0f)
    {
    	camZNear = 0.10f;
        DBG((CVR_ERR, MOD_DV3D, "CAMERA Znear is less than or equal to 0.0, ideally it should be greater than 0.0  and less than 1.0"));
    }
	m_CamProjAttr.m_CamZNear = camZNear;
	m_CamProjAttr.m_CamZFar = camZFar;
	m_CamProjAttr.m_ProjMat = mat4::perspective( m_CamProjAttr.m_CamFOV,
												 m_CamProjAttr.m_CamAspectRatio,
												 m_CamProjAttr.m_CamZNear,
												 m_CamProjAttr.m_CamZFar);

	m_ViewProjMat = m_CamProjAttr.m_ProjMat * m_CamViewAttr.m_ViewMat;
	status = DV3D_OK;
	return status;
}

MDE::mat4 Camera :: getViewProjMatrix()
{
	return m_ViewProjMat;
}

bool Camera :: fetchSceneCamera(MDE::SceneAsset* scn, char *camUID)
{
	CameraAsset* camAsset = NULL;
	Array<Tree<NodeAsset*>*> nodes;

	if(!scn)
		return false;

	if(camUID)
	{
		camAsset = (CameraAsset*)scn->getAsset(Asset::TYPE_CAMERA, camUID);
		DBG((CVR_API, MOD_DV3D, "Camera::fetchSceneCamera() :Found camera with the %s \n", camUID));
	}
	else
	{
		camAsset = (CameraAsset*)scn->getAsset(Asset::TYPE_CAMERA, 0);
		DBG((CVR_API, MOD_DV3D, "Camera::fetchSceneCamera() :Fetching the default Cam  \n"));
	}

	scn->findAssetNodes(camAsset, scn->getTree(0), nodes);
	m_CamNode = nodes[0]->data;

	if (m_CamNode)
	{
		m_CamTargetNode = camAsset->getTargetNode();
		return true;
	}
	DBG((CVR_API, MOD_DV3D, "Camera::fetchSceneCamera() : Didnt find a scene camera \n"));
	return false;
}

MDE::vec3 Camera :: getCamPos(void)
{
	return m_CamViewAttr.m_CamPos;
}

MDE::vec3 Camera :: getCamUpVec(void)
{
	return m_CamViewAttr.m_CamUpVec;
}

MDE::vec3 Camera :: getCamLookAt(void)
{
	return m_CamViewAttr.m_CamLookAt;
}


bool Camera :: updateCamParametersFromScene(SceneAsset* scn, float playHeadPosition)
{
	bool isSceneCameraPresent = true;
	vec3 camPos = vec3(0.0f, 0.0f, 0.0f);
	vec3 camLookAt = vec3(0.0f, 0.0f, 0.0f);
	vec3 camUpVec = vec3(0.0f, 1.0f, 0.0f);
	float xfov = 40.0f;
	float aspect = 16.0f/ 9.0f;
	float zNear = 0.10f;
	float zFar = 5000.0f;

	if(!scn)
		return false;

	if (!m_CamNode)
	{
		isSceneCameraPresent = fetchSceneCamera(scn, 0);
		DBG((CVR_API, MOD_DV3D, "Camera::updateCamParametersFromScene() : No camNode found !! fetch 0th scene camera \n"));
	}

	if (isSceneCameraPresent)
	{
		m_CamNode->setAbsoluteTransform(m_CamNode->sampleLocalTransform(playHeadPosition));
		camPos = m_CamNode->getAbsolutePosition();

		if (m_CamTargetNode)
		{
			DBG((CVR_API, MOD_DV3D, "Camera::updateCamParametersFromScene() : Found TargetCamera Node \n"));
			camLookAt = m_CamTargetNode->getAbsolutePosition();
		}
		else
		{
			DBG((CVR_API, MOD_DV3D, "Camera::updateCamParametersFromScene() : Didnt find TargetCamera Node \n"));
			camLookAt = vec3(camPos.x, camPos.y, -camPos.z);
		}

		m_CamNode->getCamera(0)->getAttribute("xfov")->getValue(playHeadPosition, &xfov);
		//m_CamNode->getCamera(0)->getAttribute("aspect_ratio")->getValue(playHeadPosition, &aspect);
		m_CamNode->getCamera(0)->getAttribute("znear")->getValue(playHeadPosition, &zNear);
		if(zNear <= 0.0f)
			zNear = 0.50f;
		m_CamNode->getCamera(0)->getAttribute("zfar")->getValue(playHeadPosition, &zFar);

		float yfov = xfov / aspect;

		/*Bonnie : Add this API to mali UI Engine to create a view matrix from the orientation of camera, 
		since we are not exporting the camera look at from C4D. */
		m_CamViewAttr.m_ViewMat = m_CamNode->getCameraViewMatrix(playHeadPosition);
		//setViewAttributes(camPos, camLookAt, camUpVec);
		setProjAttributes(yfov, aspect, zNear, zFar);

		DBG((CVR_API, MOD_DV3D, "BRB::> updateCamParametersFromScene START \n"));
		DBG((CVR_API, MOD_DV3D, "BRB::> Camera Pos = (%f, %f, %f)\n", camPos.x, camPos.y, camPos.z));
		DBG((CVR_API, MOD_DV3D, "BRB::> Camera LookAt = (%f, %f, %f)\n", camLookAt.x, camLookAt.y, camLookAt.z));
		DBG((CVR_API, MOD_DV3D, "BRB::> Camera UpVec = (%f, %f, %f)\n", camUpVec.x, camUpVec.y, camUpVec.z));
		DBG((CVR_API, MOD_DV3D, "BRB::> Camera FOV[%f] aspRatio[%f] zNear[%f] zFar[%f] \n", yfov, aspect, zNear, zFar));
		DBG((CVR_API, MOD_DV3D, "BRB::> updateCamParametersFromScene END \n"));

		return true;
	}
	return false;
}

void Camera :: setDefaultCam(void)
{

	m_CamViewAttr.m_CamPos = vec3(0.0f, 300.0f, 1300.0f);
	m_CamViewAttr.m_CamLookAt = vec3(0.0f, 350.0f, 0.0f);
	m_CamViewAttr.m_CamUpVec = vec3(0.0f, 1.0f, 0.0f);
	m_CamViewAttr.m_ViewMat = mat4::lookAt( m_CamViewAttr.m_CamPos,
											m_CamViewAttr.m_CamLookAt,
											m_CamViewAttr.m_CamUpVec );

	m_CamProjAttr.m_CamFOV = 60.0f;
	m_CamProjAttr.m_CamAspectRatio = 16.0f/9.0f;
	m_CamProjAttr.m_CamZNear = 0.1f;
	m_CamProjAttr.m_CamZFar = 4000.0f;
	m_CamProjAttr.m_ProjMat = mat4::perspective( m_CamProjAttr.m_CamFOV,
												 m_CamProjAttr.m_CamAspectRatio,
												 m_CamProjAttr.m_CamZNear,
												 m_CamProjAttr.m_CamZFar);

	m_ViewProjMat = m_CamProjAttr.m_ProjMat * m_CamViewAttr.m_ViewMat;
}
