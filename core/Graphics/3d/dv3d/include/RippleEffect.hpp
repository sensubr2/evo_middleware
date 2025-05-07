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
*  Description	       :  Shader base water ripple effect
*  File Name           :  RippleEffect.hpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#ifndef _RIPPLEEFFECTCONFIG_HPP
#define _RIPPLEEFFECTCONFIG_HPP

#include "Effects.hpp"
#include "ShaderManager.hpp"
#include "mde/mde.h"

#define RIPPLE_INITIAL_VALUE 0.0f
#define RIPPLE_DURATION 5.0f

class RippleEffect : public Effects
{
	public:
		RippleEffect(float amplitudeFac, float frequencyFactor)
			: Effects(),
			  mAmplitudeFactor(amplitudeFac),
			  mFrequencyFactor(frequencyFactor)
		{
			mShader = ShaderManager::getInstance().getShader(SHADER_RIPPLE)->getHandle();
			mState = EFFECT_STATE_CONFIGURED;
			mTimeIndex = -1;

			mTimer = RIPPLE_INITIAL_VALUE;
			mDuration = RIPPLE_DURATION;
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
				 DBG((CVR_ERR, MOD_PLN, "Bon: Time Index is wrong \n"));
			}			

			if(mSign == 1)
			{
				if (mTimer >= mDuration)
				{
					mSign = -1;
					mTimer = RIPPLE_DURATION;
					mDuration = RIPPLE_INITIAL_VALUE;
				}
			}
			else if(mSign == -1)
			{
				if (mTimer <= mDuration)
				{
					mTimer = RIPPLE_INITIAL_VALUE;
					mDuration = RIPPLE_DURATION;
					mSign = 1;
				}
			}

			mTimer += (mSign * fElapsedTime * 1.0);				
			glUniform1f(mTimeIndex, mTimer);
		}
		
		
		void Terminate()
		{
			mState = EFFECT_STATE_TERMINATED;
		}
		
		void Process(float fElapsedTime)
		{
			switch(mState)
			{
				case EFFECT_STATE_CONFIGURED:
					Start();
					break;
					
				case EFFECT_STATE_RUNNING:
					Run(fElapsedTime);
					break;

				default:
					return;
			}
		
		}
		
		~RippleEffect()
		{
			
		}
		
	public:	
		float mAmplitudeFactor;
		float mFrequencyFactor;
		int	mTimeIndex;
		int mSign;
};
#endif // _RippleEffectCONFIG_HPP

