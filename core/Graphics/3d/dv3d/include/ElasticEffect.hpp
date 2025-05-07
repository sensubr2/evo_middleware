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
*  Description	       :  Shader based Effect
*  File Name           :  ElasticEffect.hpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#ifndef _ELASTICEFFECTCONFIG_HPP
#define _ELASTICEFFECTCONFIG_HPP

#include "Effects.hpp"
#include "ShaderManager.hpp"
#include "mde/mde.h"

#define VIBRATION_INITIAL_VALUE 0.0f
#define VIBRATION_DURATION 1.0f

class ElasticEffect : public Effects
{
	public:
		ElasticEffect(float amplitudeFac, float frequencyFactor)
			: Effects(),
			  mAmplitudeFactor(amplitudeFac),
			  mFrequencyFactor(frequencyFactor)
		{
			mShader = ShaderManager::getInstance().getShader(SHADER_ELASTIC)->getHandle();
			mState = EFFECT_STATE_CONFIGURED;
			mTimeIndex = -1;

			mTimer = VIBRATION_INITIAL_VALUE;
			mDuration = VIBRATION_DURATION;
			mSign = 1;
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
				DBG((CVR_ERR, MOD_DAL, "Bon: Time Index is wrong \n"));
			}			

			if(mSign == 1)
			{
				if (mTimer >= mDuration)
				{
					mSign = 2;
					mTimer = VIBRATION_DURATION;
					mDuration = VIBRATION_INITIAL_VALUE;
				}
			}
			else if(mSign == -1)
			{
				if (mTimer <= mDuration)
				{
					mTimer = VIBRATION_DURATION;
					Terminate();
				}
			}

			mTimer += (2 * mSign * fElapsedTime);				
			glUniform1f(mTimeIndex, mTimer);
		}
		
		
		void Terminate()
		{
			mState = EFFECT_STATE_TERMINATED;
		}
		
		
		~ElasticEffect()
		{
			
		}
		
	public:	
		float mAmplitudeFactor;
		float mFrequencyFactor;
		int	mTimeIndex;
		int mSign;
};
#endif // _ElasticEffectCONFIG_HPP


