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
*  Description	       :  Handles all shader and effects.
*  File Name           :  ShaderManager.cpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#include "mde/mde.h"
#include "ShaderManager.hpp"
#include "egladapter.h"


ShaderManager :: ShaderManager()
{
	m_UIEngineContext = 0;
	initialize((char*)"/NDS/data");
}

DV3D_STATUS ShaderManager :: initialize(char *shaderPath)
{
	DV3D_STATUS status = DV3D_BADPARAM;
	
	if(!shaderPath)
		return status;

	status = DV3D_ERROR;
	m_UIEngineContext = new MDECore();

	if(!m_UIEngineContext)
		return status;

	status = DV3D_OK;
	m_UIEngineContext->init(shaderPath);



	strcpy(m_ShadrPgrmNames[SHADER_DEFAULT], "default.vert;default.frag");
	strcpy(m_ShadrPgrmNames[SHADER_RIPPLE], "ripple.vert;ripple.frag");
	strcpy(m_ShadrPgrmNames[SHADER_ARGB2RGBA_TEXTURING], "argb2rgba.vert;argb2rgba.frag");
	strcpy(m_ShadrPgrmNames[SHADER_WAVE], "wave.vert;wave.frag");
	strcpy(m_ShadrPgrmNames[SHADER_SWIRL],"swirl.vert;swirl.frag");
	strcpy(m_ShadrPgrmNames[SHADER_ELASTIC],"ripple.vert;elastic.frag");	
	strcpy(m_ShadrPgrmNames[SHADER_TRANSITION],"transition.vert;transition.frag");
	strcpy(m_ShadrPgrmNames[SHADER_UPC_DEFAULT], "upc_default.vert;upc_default.frag");
	strcpy(m_ShadrPgrmNames[SHADER_UPC_ALPHA], "upc_default.vert;upc_alpha.frag");
	strcpy(m_ShadrPgrmNames[SHADER_UPC_ALPHAPREMULT], "upc_default.vert;upc_alphaPremult.frag" );
	strcpy(m_ShadrPgrmNames[SHADER_UPC_VIDEO], "upc_default.vert;upc_Video.frag" );
	strcpy(m_ShadrPgrmNames[SHADER_UPC_VIDEOALPHA], "upc_default.vert;upc_AlphaVideo.frag" );
	


	Shader *defaultShader = new Shader();
	defaultShader->isLoaded = false;
	defaultShader->m_ShdrPgrm = NULL;

	Shader *rippleShader = new Shader();
	rippleShader->isLoaded = false;
	rippleShader->m_ShdrPgrm = NULL;

	Shader *argb2rgbaTexturingShader = new Shader();
	argb2rgbaTexturingShader->isLoaded = false;
	argb2rgbaTexturingShader->m_ShdrPgrm = NULL;

	Shader *waveShader = new Shader();
	waveShader->isLoaded = false;
	waveShader->m_ShdrPgrm = NULL;

	Shader *swirlShader = new Shader();
	swirlShader->isLoaded = false;
	swirlShader->m_ShdrPgrm = NULL;

	Shader *elasticShader = new Shader();
	elasticShader->isLoaded = false;
	elasticShader->m_ShdrPgrm = NULL;

	Shader *trnstnShader = new Shader();
	trnstnShader->isLoaded = false;
	trnstnShader->m_ShdrPgrm = NULL;

	Shader *upcDefShader = new Shader();
	upcDefShader->isLoaded = false;
	upcDefShader->m_ShdrPgrm = NULL;

	Shader *upcAlphaShader = new Shader();
	upcAlphaShader->isLoaded = false;
	upcAlphaShader->m_ShdrPgrm = NULL;

	Shader *upcAlphaPremultShader = new Shader();
	upcAlphaPremultShader->isLoaded = false;
	upcAlphaPremultShader->m_ShdrPgrm = NULL;

	Shader *upcVideoShader = new Shader();
	upcVideoShader->isLoaded = false;
	upcVideoShader->m_ShdrPgrm = NULL;

	Shader *upcVideoAlphaShader = new Shader();
	upcVideoAlphaShader->isLoaded = false;
	upcVideoAlphaShader->m_ShdrPgrm = NULL;

	m_ShaderMap.add(SHADER_DEFAULT, defaultShader);
	m_ShaderMap.add(SHADER_RIPPLE, rippleShader);
	m_ShaderMap.add(SHADER_ARGB2RGBA_TEXTURING, argb2rgbaTexturingShader);
	m_ShaderMap.add(SHADER_WAVE, waveShader);
	m_ShaderMap.add(SHADER_SWIRL, swirlShader);
	m_ShaderMap.add(SHADER_ELASTIC, elasticShader);
	m_ShaderMap.add(SHADER_TRANSITION, trnstnShader);
	m_ShaderMap.add(SHADER_UPC_DEFAULT, upcDefShader);
	m_ShaderMap.add(SHADER_UPC_ALPHA, upcAlphaShader);
	m_ShaderMap.add(SHADER_UPC_ALPHAPREMULT, upcAlphaPremultShader);
	m_ShaderMap.add(SHADER_UPC_VIDEO, upcVideoShader);
	m_ShaderMap.add(SHADER_UPC_VIDEOALPHA, upcVideoAlphaShader);


	return status;
}
ShaderManager :: ~ShaderManager()
{
	destroy();
}

void ShaderManager :: destroy()
{
	if(m_ShadrPgrmNames)
	 delete[] (char*)m_ShadrPgrmNames;

	for(unsigned int i = 0; i < SHADER_MAX;  i++)
	{
		ShaderEnum shdrEnum = (ShaderEnum)i;
		m_ShaderMap.getValueForKey(shdrEnum)->m_ShdrPgrm->release();
		delete m_ShaderMap.getValueForKey(shdrEnum);
	}
}

ShaderManager& ShaderManager :: getInstance()
{
	static ShaderManager fxMgrObj;
	return fxMgrObj;
}
MDE::Program* ShaderManager :: getShader(ShaderEnum shdrEnum, MDECore *mMaliCore)
{
	Shader *shader = m_ShaderMap.getValueForKey(shdrEnum);
	MDE::Program *shaderPgrmObj = NULL;

	if(shdrEnum < SHADER_DEFAULT || shdrEnum >= SHADER_MAX)
		return 0;

	shader = m_ShaderMap.getValueForKey(shdrEnum);

	if(shader)
	{
		if (shader->isLoaded == true)
		{
			shaderPgrmObj = shader->m_ShdrPgrm;
		}
		else
		{
			m_UIEngineContext->m_MaliContext->makeCurrent();
			shaderPgrmObj = m_UIEngineContext->m_Proxy->getProgram(m_ShadrPgrmNames[shdrEnum]);

			if(mMaliCore)
			{
				/*Make the loading context current after loading the shader resource */
				mMaliCore->m_MaliContext->makeCurrent();
			}
			
			shader->isLoaded = true;
			shader->m_ShdrPgrm = shaderPgrmObj;
		}
	}

	return shaderPgrmObj;

}


