/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_PROGRAM_ASSET_H_
#define _MDE_PROGRAM_ASSET_H_

#include <mde/graphics/program.h>
#include <mde/assets/asset.h>
#include <mde/assets/shader_asset.h>


namespace MDE
{
	/**
		Encapsulates a Program object and metadata.
		@ingroup Assets
	*/
	class ProgramAsset : public Asset
	{
	private:
		/**
			Pointer to the assets associated program
		*/
		Program* program;

		/**
			Pointer to the assets associated vertex shader asset
		*/
		ShaderAsset* vertexShader;
		
		/**
			Pointer to the assets associated fragment shader asset
		*/
		ShaderAsset* fragmentShader;
		
		/**
			Private constructor, use create() to instantiate this class
			@param program The program to be encapsulated by this asset. Must be valid
			@param vertexShader The vertex shader asset associated with the program (can be NULL).
			@param fragmentShader the fragment shader asset associated with the program (can be NULL).
		*/
		ProgramAsset(Program* program, ShaderAsset* vertexShader = NULL, ShaderAsset* fragmentShader = NULL);

	protected:
		/**
			Protected destructor, use release() instead
		*/
		virtual ~ProgramAsset();

	public:
		/**
			Constructs a new program asset from a program and optional shader assets.
			By passing objects to this function the ownership is transfered to the asset.
			@param program The program to be encapsulated by this asset. Must be valid
			@param vertexShader The vertex shader asset associated with the program (can be NULL).
			@param fragmentShader the fragment shader asset associated with the program (can be NULL).
		*/
		static ProgramAsset* create(Program* program, ShaderAsset* vertexShader = NULL, ShaderAsset* fragmentShader = NULL);

		/**
			Returns the program encapsulated with this asset.
			@return the program encapsulated with this asset.
		*/
		Program* getProgram();

		/**
			Returns the vertex shader asset associated with this asset (can be NULL).
			@return the vertex shader asset associated with this asset (can be NULL).
		*/
		ShaderAsset* getVertexShaderAsset();

		/**
			Returns the fragment shader asset associated with this asset (can be NULL).
			@return the fragment shader asset associated with this asset (can be NULL).
		*/
		ShaderAsset* getFragmentShaderAsset();
		
		/* Inherited from Asset */
		Asset::Type getType();
		
		/* Inherited from Object */
		virtual String getClassName();

	};
}


#endif //_MDE_PROGRAM_ASSET_H_
