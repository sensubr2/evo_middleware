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
*  Description	       :  Base class for all kinds of geometry for effects
*  File Name           :  Geometry.hpp
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/

#ifndef _GEOMETRY_HPP
#define _GEOMETRY_HPP

#include "vecdatatypes.hpp"
#include "Effects.hpp"
#include "ShaderManager.hpp"
#include "mde/mde.h"

class Geometry : public MemBase
{
	public:
		Geometry(vec3 pos)
			: mPos(pos),
			  mVertexAttribArray(0),
			  mEffect(0),
			  mVBOId(0),
			  mDefShader(0),
			  mVertexAttribPackSize(3),
			  mVertexAttribXOffset(0)
		{
			mDefShader = ShaderManager::getInstance().getShader(SHADER_DEFAULT)->getHandle();
		}

		Geometry()
		:  mVertexAttribArray(0),
		   mEffect(0),
		   mVBOId(0),
		   mVertexAttribPackSize(3),
		   mVertexAttribXOffset(0)
		{
			mPos.x = 0.0f;
			mPos.y = 0.0f;
			mPos.z = 0.0f;

			mDefShader = ShaderManager::getInstance().getShader(SHADER_DEFAULT)->getHandle();
		}

		virtual void Build() = 0;
		virtual void Render(float fElapsedTime) = 0;
		virtual void ApplyEffect(Effects* effect)
		{
			mEffect = effect;
		}
		Effects* GetCurrentEffect(void)
		{
			return mEffect;
		}
		virtual void Destroy()
		{
			if(mVertexAttribArray)
			{
				delete []mVertexAttribArray;
				mVertexAttribArray = 0;
			}

			if(mVBOId)
			{
				glDeleteBuffers(1, &mVBOId);
				mVBOId = 0;
			}
		}
		virtual ~Geometry()
		{
			Destroy();
		}

	protected:
		vec3 mPos;
		float* mVertexAttribArray;
		GLuint mVBOId;
		Effects* mEffect;
		GLuint mDefShader;
		int mVertexAttribPackSize;
		int mVertexAttribXOffset;
};


class TexturedGeometry : public Geometry
{
	public:
		TexturedGeometry()
			:Geometry(vec3(0.0f, 0.0f, 0.0f)),
			mVertexAttribSOffset(3),
			mTexId(0),
			mTexScale(vec2(1.0f, 1.0f))
		{
			Geometry::mVertexAttribPackSize = 5;
			Geometry::mVertexAttribXOffset = 0;

		}
		TexturedGeometry(vec3 pos)
			: Geometry(pos),
			mVertexAttribSOffset(3),
			mTexScale(vec2(1.0f, 1.0f))
		{
			
			Geometry::mVertexAttribPackSize = 5;
			Geometry::mVertexAttribXOffset = 0;
			mTexId = 0;
		}
		TexturedGeometry(vec3 pos, GLuint texId, vec2 texScale)
			: Geometry(pos),
			mVertexAttribSOffset(3)
		{
			Geometry::mVertexAttribPackSize = 5;
			Geometry::mVertexAttribXOffset = 0;

			mTexScale.x = texScale.x;
			mTexScale.y = texScale.y;
			
			mTexId = texId;
		}

		virtual void Build()
		{
			return ;
		}
		virtual void Render(float fElapsedTime)
		{
			return;
		}
		void SetTexture(GLuint texId, vec2 texscale)
		{
			mTexId = texId;
			mTexScale = texscale;
		}

		void SetTexScale(vec2 texscale)
		{
			mTexScale = texscale;
		}
		
		virtual void Destroy()
		{
			//Texture should be destroyed from the caller..
		}
		
		~TexturedGeometry()
		{
			Destroy();
		}
		
	protected:
		GLuint mTexId;
		vec2 mTexScale;
		int mVertexAttribSOffset;
};


#endif // _GEOMETRY_HPP
