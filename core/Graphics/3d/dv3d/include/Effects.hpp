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
*  Description	       :  Base class for all shader based effects
*  File Name           :  Effects.hpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/


#ifndef _EFFECTCONFIG_HPP
#define _EFFECTCONFIG_HPP

#include "vecdatatypes.hpp"
#include "GLES2/gl2.h"
#include "mde/mde.h"
#include "ShaderManager.hpp"

#if 1
#define CHECK_GL_ERROR() { GLenum err = glGetError(); if (err != GL_NO_ERROR){ DBG((CVR_ERR, MOD_DAL, "file[%s]:LINE[%d]: GL error = 0x%x \n",__FILE__, __LINE__, err)); }}
#else
#define CHECK_GL_ERROR()
#endif /* REVIEW */


typedef enum _EffectStates
{
	EFFECT_STATE_INITIALIZED=100,
	EFFECT_STATE_CONFIGURED,
	EFFECT_STATE_RUNNING,
	EFFECT_STATE_TERMINATED,
	EFFECT_STATE_MAX
}EffectStates;


class Effects
{
	public:
		Effects()
		: mTimer(0.0f),
		  mDuration(0.0f),
		  mShader(0)
		{
			mResolution = MDE::vec2(1280, 720);
			mState = EFFECT_STATE_INITIALIZED;

		}
		
		Effects(GLuint shader, float duration )
		: mShader(shader),
		mDuration(duration),
		mTimer(0.0f)
		{
			mResolution = MDE::vec2(1280, 720);
			mState = EFFECT_STATE_INITIALIZED;

		}
		
		Effects(GLuint shader, float duration, vec2 resolution)
		:	mShader(shader),
			mDuration(duration),
			mTimer(0.0f)
		{
			mResolution.x = resolution.x;
			mResolution.y = resolution.y;
			mState = EFFECT_STATE_INITIALIZED;
		
		}		
		
		virtual void Process(float fElapsedTime)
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
			

		virtual void Start() = 0;
		virtual void Run(float fElapsedTime) = 0;
		virtual void Terminate() = 0;
		
		virtual ~Effects()
		{
			mShader = 0;
		}

	public:
		GLuint mShader;
		float mDuration;
		float mTimer;
		MDE::vec2 mResolution;
		EffectStates mState;
};

class TransitionalEffects : public Effects
{
	public:
		TransitionalEffects(GLuint shader, MDE::vec3& startPos, MDE::vec3& endPos, MDE::vec4 startAxisAngle, MDE::vec4 endAxisAngle, float duration)
			:Effects(shader, duration)
		{
			mViewProjMat = MDE::mat4::identity();		
			
			mStartPos.x = startPos.x;
			mStartPos.y = startPos.y;
			mStartPos.z = startPos.z;
			mStartPos.w = 1.0f;

			mPosIncr = mStartPos;

				
			mEndPos.x = endPos.x;
			mEndPos.y = endPos.y;
			mEndPos.z = endPos.z;
			mEndPos.w = 1.0f;			

			mStartAxisAngle = startAxisAngle;
			mEndAxisAngle = endAxisAngle;

			mAngleIncr = startAxisAngle.w;

			mStartAxisAngleIndex = 0;
			mEndAxisAngleIndex = 0;
				
			mShader = (ShaderManager::getInstance().getShader(SHADER_TRANSITION))->getHandle();

			mState = EFFECT_STATE_CONFIGURED;
		}
		
		virtual void Start()
		{
			mState = EFFECT_STATE_RUNNING;	
			mTimer = 0.0f;
			mPosIncr = mStartPos;
			mAngleIncr = mStartAxisAngle.w;
		}
		
		virtual void Run(float fElapsedTime)
		{

			static float angle = 0.0f;
			angle += (fElapsedTime* 10.0f);

			mPosIncr += ((mEndPos - mPosIncr) * mTimer);
			mAngleIncr += (mEndAxisAngle.w - mAngleIncr);

			if(mAngleIncr <= mEndAxisAngle.w)
				mAngleIncr = mEndAxisAngle.w;

			mViewProjMat = MDE::mat4::identity();
		/*	mWorldViewProjMat = MDE::mat4::translation(0.0f, 0.0f, 0.0f);
			mWorldViewProjMat = MDE::mat4::rotation(mAngleIncr, MDE::vec3(mStartAxisAngle.x, mStartAxisAngle.y, mStartAxisAngle.z)) * mWorldViewProjMat;
			mWorldViewProjMat = MDE::mat4::translation(mPosIncr.x, mPosIncr.y, mPosIncr.z) * mWorldViewProjMat;*/
			mViewProjMat = MDE::mat4::lookAt(MDE::vec3(0.0f, 0.0f, 2.0f), MDE::vec3(0.0f, 0.0f, -10.0f), MDE::vec3(0.0f, 1.0f, 0.0f)) * mViewProjMat;
			mViewProjMat = MDE::mat4::perspective(45.0f, (float) (mResolution.x/mResolution.y), 0.1f, 1000.0f) * mViewProjMat;

			
			glUseProgram(mShader);
			CHECK_GL_ERROR();
			mTimeIndex = glGetUniformLocation(mShader, (char*)"ELAPSEDTIME");
			CHECK_GL_ERROR();
			mViewProjMatIndex = glGetUniformLocation(mShader, (char*)"VIEWPROJMAT");
			CHECK_GL_ERROR();
			mStartPosIndex = glGetUniformLocation(mShader, (char*)"STARTPOS");
			CHECK_GL_ERROR();
			mEndPosIndex = glGetUniformLocation(mShader, (char*)"ENDPOS");
			CHECK_GL_ERROR();
			mReslIndex= glGetUniformLocation(mShader, (char*)"RESOLUTION");
			CHECK_GL_ERROR();	
			mStartAxisAngleIndex = glGetUniformLocation(mShader, (char*)"STARTAXISANGLE");
			CHECK_GL_ERROR();
			mEndAxisAngleIndex = glGetUniformLocation(mShader, (char*)"ENDAXISANGLE");
			CHECK_GL_ERROR();

			if(mTimer <= 1.0)
			{
				mTimer += fElapsedTime;
			}
			else
			{
				mTimer = 1.0f;
				Terminate();
			}
				

			glUniform1f(mTimeIndex, mTimer);
			glUniform3fv(mStartPosIndex, 1, mStartPos);
			glUniform3fv(mEndPosIndex, 1, mEndPos);
			glUniform4fv(mStartAxisAngleIndex, 1, mStartAxisAngle);
			glUniform4fv(mEndAxisAngleIndex, 1, mEndAxisAngle);
			glUniformMatrix4fv(mViewProjMatIndex, 1, GL_FALSE,  mViewProjMat);

		}
		
		virtual void Terminate()
		{
			mState = EFFECT_STATE_TERMINATED;
		}
		
		virtual ~TransitionalEffects()
		{
			mShader = 0;
		}	
		
	public:
		int mViewProjMatIndex;
		int mTimeIndex;
		int mStartPosIndex;
		int mEndPosIndex;
		int mReslIndex;
		MDE::vec4 mStartPos;
		MDE::vec4 mEndPos;
		MDE::vec4 mPosIncr;
		MDE::mat4 mViewProjMat;		
		MDE::vec4 mStartAxisAngle;
		MDE::vec4 mEndAxisAngle;
		int mStartAxisAngleIndex;
		int mEndAxisAngleIndex;
		
		float mAngleIncr;
		
};

#endif //_EFFECTCONFIG_HPP

