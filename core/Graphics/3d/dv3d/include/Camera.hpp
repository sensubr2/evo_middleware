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
*  File Name           :  Camera
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#ifndef _CAMERA_H
#define _CAMERA_H

#include "mde/mde.h"
#include "dv3ddefines.h"

struct CamViewAttribute
{
	MDE::vec3 m_CamPos;
	MDE::vec3 m_CamLookAt;
	MDE::vec3 m_CamUpVec;
	MDE::mat4 m_ViewMat;
};

struct CamProjAttribute
{
	float m_CamFOV;
	float m_CamAspectRatio;
	float m_CamZNear;
	float m_CamZFar;
	MDE::mat4 m_ProjMat;
};

class Camera
{
	public:
		Camera();
		~Camera();
		DV3D_STATUS setViewAttributes( MDE::vec3 pos, MDE::vec3 lookAt, MDE::vec3 upVec);
		DV3D_STATUS setProjAttributes( float camFov, float camAspect, float camZNear, float camZFar);
		MDE::mat4 getViewProjMatrix();
		bool updateCamParametersFromScene(MDE::SceneAsset* scn, float playHeadPos);
		void setDefaultCam(void);
		bool fetchSceneCamera(MDE::SceneAsset* scn, char* camUID);
		MDE::vec3 getCamPos(void);
		MDE::vec3 getCamUpVec(void);
		MDE::vec3 getCamLookAt(void);


	private:
		MDE::String m_CamName;
		MDE::String m_CamUID;
		MDE::NodeAsset* m_CamNode;
		MDE::NodeAsset* m_CamTargetNode;
		MDE::mat4 m_ViewProjMat;
		MDE::vec3 m_CamPos;

		CamViewAttribute m_CamViewAttr;
		CamProjAttribute m_CamProjAttr;
};

#endif // _CAMERA_H
