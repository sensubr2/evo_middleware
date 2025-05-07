/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_SHADER_ASSET_H_
#define _MDE_SHADER_ASSET_H_

#include <mde/graphics/program.h>
#include <mde/graphics/shader.h>
#include <mde/assets/asset.h>


namespace MDE
{
	class TextAsset;

	/**
		Encapsulates a shader object and metadata.
		@ingroup Assets
	*/
	class ShaderAsset : public Asset
	{
	private:
		/**
			Private pointer to the encapsulated shader
		*/
		Shader* shader;
		
		/**
			Private pointer to the encapsulated shader source
		*/
		TextAsset* source;
		
		/**
			Private constructor, use create() to instantiate this class.
			@param shader A shader object to be encapsulated by the asset. Must be valid.
			@param source A TextAsset object to be encapsulated by the asset (can be NULL)
		*/
		ShaderAsset(Shader* shader, TextAsset* source = NULL);
	
	protected:
		/**
			Protected destructor, use release() instead.
		*/
		virtual ~ShaderAsset();
	
	public:
		/**
			Creates a shader asset from a shader and an optional source code asset.
			By passing objects to this function the ownership is transfered to the asset.
			@param shader A shader object to be encapsulated by the asset. Must be valid.
			@param source A TextAsset object to be encapsulated by the asset (can be NULL)
		*/
		static ShaderAsset* create(Shader* shader, TextAsset* source = NULL);
		/**
			Returns the shader encapsulated by this asset.
			@return The Shader interface encapsulated by this asset.
		*/
		Shader* getShader();
		/**
			Returns the source code asset encapsulated by this asset (can be NULL).
			@return The source code asset encapsulated by this asset (can be NULL).
		*/
		TextAsset* getSource();
		
		/* Inherited from Asset */
		Asset::Type getType();

		/* Inherited from Object */
		virtual String getClassName();
	};
}


#endif // _MDE_SHADER_ASSET_H_
