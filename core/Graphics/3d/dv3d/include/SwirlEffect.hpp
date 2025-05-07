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
*  Description	       :  Shader based swirl effect
*  File Name           :  Effects.hpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#ifndef _SWIRLEFFECT_HPP
#define _SWIRLEFFECT_HPP

#include "davincidebug.h"

class SwirlEffect : public TransitionalEffects {

	public:
		SwirlEffect(MDE::vec3 startPos, MDE::vec3 endPos, vec2 resolution)
			:TransitionalEffects(0, startPos, endPos, MDE::vec4(0.0f,0.0f,0.0f,0.0f), MDE::vec4(0.0f,0.0f,0.0f,0.0f), 5.0f)
		{
			mShader = ShaderManager::getInstance().getShader(SHADER_SWIRL)->getHandle();
			mState = EFFECT_STATE_CONFIGURED;

			mWorldViewProjMatIndex = 0;
			mWorldViewProjMat = MDE::mat4::identity();
			
		}

		void Run(float fElapsedTime)
		{

			glUseProgram(mShader);
			CHECK_GL_ERROR();
			mTimeIndex = glGetUniformLocation(mShader, (char*)"ELAPSEDTIME");
			CHECK_GL_ERROR();
			mWorldViewProjMatIndex = glGetUniformLocation(mShader, (char*)"WORLDVIEWPROJMAT");
			CHECK_GL_ERROR();
			mStartPosIndex = glGetUniformLocation(mShader, (char*)"STARTPOS");
			CHECK_GL_ERROR();
			mEndPosIndex = glGetUniformLocation(mShader, (char*)"ENDPOS");
			CHECK_GL_ERROR();
			mReslIndex= glGetUniformLocation(mShader, (char*)"RESOLUTION");
			CHECK_GL_ERROR();
			
			if (mTimeIndex < 0 || mWorldViewProjMatIndex < 0) {
				DBG((CVR_ERR, MOD_DV3D, "Bon: Time Index is wrong:mShader [%d] mTimeIndex[%d], mWorldMatIndex[%d] \n", mShader, mTimeIndex, mWorldViewProjMatIndex));
			}

			glUniform1f(mTimeIndex, mTimer);
			CHECK_GL_ERROR();
			glUniformMatrix4fv(mWorldViewProjMatIndex, 1, GL_FALSE, (float*)&mWorldViewProjMat.m[0]);
			CHECK_GL_ERROR();

			glUniform4fv(mStartPosIndex, 1, (float*)mStartPos);
			CHECK_GL_ERROR();
			glUniform4fv(mEndPosIndex, 1, (float*)mEndPos);
			CHECK_GL_ERROR();
			glUniform2fv(mReslIndex, 1, (float*)mResolution);
			CHECK_GL_ERROR();
			
			mTimer += (fElapsedTime);

			if(mTimer > mDuration)
			{
				mTimer = 0.0f;
				//Terminate();
			}
		}	

		~SwirlEffect()
		{
		
		}

		int mWorldViewProjMatIndex;
		MDE::mat4 mWorldViewProjMat;
	
};

#endif // _SWIRLEFFECT_HPP
