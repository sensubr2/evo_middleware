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
*  Description	       :  Shader based wave effect
*  File Name           :  Effects.hpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#ifndef _WAVEEFFECTCONFIG_HPP
#define _WAVEEFFECTCONFIG_HPP

#include "Effects.hpp"
#include "ShaderManager.hpp"
#include "mde/mde.h"

class WaveEffect : public Effects
{
	public:
		WaveEffect(float amplitudeFac, float frequencyFactor)
		: Effects(),
		  mAmplitudeFactor(amplitudeFac),
		  mFrequencyFactor(frequencyFactor)
		{
			mShader = ShaderManager::getInstance().getShader(SHADER_WAVE)->getHandle();
			mState = EFFECT_STATE_CONFIGURED;
			mTimeIndex = -1;
		}

		void Start()
		{
			mState = EFFECT_STATE_RUNNING;
		}
		
		void Run(float fElapsedTime)
		{
			glUseProgram(mShader);
			mTimeIndex = glGetUniformLocation(mShader, "ELAPSEDTIME");
			if (mTimeIndex < 0) {
				DBG((CVR_ERR, MOD_DV3D, "Bon: Time Index is wrong \n"));
			}			

			glUniform1f(mTimeIndex, mTimer);
			mTimer += (40 * fElapsedTime);

			if(mTimer > 360.0f/*mDuration*/)
			{
				Terminate();
			}

		}
		
		void Terminate()
		{
			mState = EFFECT_STATE_TERMINATED;
			mTimer = 0.0f;
		}
		
		
		~WaveEffect()
		{
			
		}
		
	public:	
		float mAmplitudeFactor;
		float mFrequencyFactor;
		int	mTimeIndex;
};
#endif // _WAVEEFFECTCONFIG_HPP
