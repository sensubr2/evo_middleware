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
 *  Project Name        :  animagik
 *  Task/Module Name    :  animagik
 *  Description         :  Class represents the implementation for computing and rendering.
 *  File Name           :  axrender.cpp
 *  Author              :  Uvaraja Pandian
 *
 ******************************************************************************/

#include "axtype.h"
#include "ax3dtype.hpp"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axrect.hpp"
#include "nativeanimobject.hpp"
#include "axclient.hpp"
#include "aximage.hpp"
#include "axhostinterface.h"
#include "dynamicarray.hpp"
#include "axeffectcontroller.hpp"
#include "axtransitioncontroller.hpp"
#include "axeffectlist.hpp"
#include "axanimationconfiguration.hpp"
#include "axabstractanimation.hpp"
#include "ax3dabsanimcfg.hpp"
#include "ax3dbasicanim.hpp"
#include "ax3drender.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"
#include "dv3ddefines.h"
#include "dv3dapi.h"
#include "stdio.h"

AX_ANIM_STATE convertSceneAnimStateToAXState(SceneState animState)
{
	AX_ANIM_STATE axState = AX_ANIM_STATE_INVALID;
	
	switch(animState)
	{
		case SCENE_ANIM_STARTED:
			axState = AX_ANIM_STATE_STARTED;
		break;

		case SCENE_ANIM_END:
			axState = AX_ANIM_STATE_STOPPED;
		break;

		default:
			axState = AX_ANIM_STATE_INVALID;
		break;
	}

	return axState;
}


void AXHost_SceneAnimCallbackHandler(DV3D_SCN scnObj, AX_3D_BASIC_ANIMATION userData, AX_ANIM_STATE axState)
{
	AX_ANIM_STATE axState;
	//axState = convertSceneAnimStateToAXState(animState);
	if(userData)
	{
		((AX3DBasicAnimation*)userData)->callbackFromHost(axState);
	}
	else
	{
	     DBG((CVR_ERR, MOD_BSC, "Ax3drender.cpp: AXHost_SceneAnimCallbackHandler, userData is null"));
	}
}

AX_ERROR_CODE AXHost_Configure3DAnimation(AXAbstractAnimation *animObj, AX3DAbsAnimCfg *config)
{
	AX3DSceneAnimCfg *sceneConfig = (AX3DSceneAnimCfg *)config;
	SceneAnimConfig scnAnim = { 0 };

	scnAnim.m_StartMarker = sceneConfig->startTime;
	scnAnim.m_EndMarker = sceneConfig->endTime;
	scnAnim.m_LoopCount = sceneConfig->loopCount;

	if(sceneConfig->loopPlayMode != AX_NO_LOOP_PLAY)
	{
		scnAnim.m_IsLoopAnimation = true;
	}
	else
	{
		scnAnim.m_IsLoopAnimation = false;
	}	
	scnAnim.userData = (void*) animObj;
	scnAnim.pSceneAnimStatusCbk =  AXHost_SceneAnimCallbackHandler;
		
	dv3d_configureAnimation((void *)sceneConfig->sceneHandle, scnAnim);

	return AX_OK;
}

