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
*  File Name           :  ShaderManager.hpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/


#ifndef _ShaderManager_H
#define _ShaderManager_H

#include "Map.hpp"
#include "MDECore.hpp"


enum ShaderEnum
{
	SHADER_DEFAULT,
	SHADER_RIPPLE,
	SHADER_ARGB2RGBA_TEXTURING,
	SHADER_WAVE,
	SHADER_SWIRL,
	SHADER_ELASTIC,
	SHADER_TRANSITION,
	SHADER_UPC_DEFAULT, // for rendering upc assets
	SHADER_UPC_ALPHA,
	SHADER_UPC_ALPHAPREMULT,
	SHADER_UPC_VIDEO,
	SHADER_UPC_VIDEOALPHA,
	SHADER_MAX
};

struct Shader
{
	MDE::Program *m_ShdrPgrm;
	bool isLoaded;
};


class ShaderManager
{
	public:
		~ShaderManager();
		static ShaderManager& getInstance();
		MDE::Program* getShader(ShaderEnum effect,  MDECore *mMaliCore = 0);
		void destroy();
	private:
		ShaderManager();
		DV3D_STATUS initialize(char *shaderPath);

		char m_ShadrPgrmNames[SHADER_MAX][50];
		GraphicsTemplates::Map<ShaderEnum, Shader*> m_ShaderMap;
		MDECore *m_UIEngineContext;

};



#endif // ShaderManager_H