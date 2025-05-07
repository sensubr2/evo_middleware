/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_PROGRAM_LOADER_H_
#define _MDE_PROGRAM_LOADER_H_

#include <mde/assets/loaders/loader.h>


namespace MDE
{
	/**
		Loads and links programs from a vertex shader asset and a fragment shader asset.
		This loader interprets the assetDescriptor as a semicolon-separated list of asset descriptors.
		Example:
		@code
			proxy.getAsset(Asset::TYPE_PROGRAM, "vertexshader.glsl;fragmentshader.glsl");
		@endcode
		@ingroup Assets
	*/
	class ProgramLoader: public Loader
	{
	private:
		/**
			Private constructor, use create() to instantiate this class.
		*/
		ProgramLoader();

	protected:
		/**
			Protected virtual destructor.
		*/
		~ProgramLoader() {}
	
	public:
		/**
			Creates an instance of the program loader.
			@return An instance of the program loader.
		*/
		static ProgramLoader* create();

		/* Inherited from Loader */
		virtual bool canLoad(Asset::Type type);

		/* Inherited from Loader */
		virtual Asset* loadAsset(Asset::Type type, String assetDescriptor, Proxy* proxy);

		/* Inherited from Object */
		String getClassName();
	};
}

#endif //_MDE_PROGRAM_LOADER_H_
