/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_SHADER_LOADER_H_
#define _MDE_SHADER_LOADER_H_

#include "loader.h"

namespace MDE
{
	/**
		Loads a shader asset.
		This loader interprets asset descriptors as asset descriptors used on the proxy
		to load the text source code.
		@ingroup Assets
	*/
	class ShaderLoader : public Loader
	{
	private:
		/**
			This class can not be instantiated directly, use create() instead.
		*/
		ShaderLoader();
	public:
		/**
			Creates a new ShaderLoader instance 
		*/
		static ShaderLoader* create();

		/* Inherited from Loader */
		virtual bool canLoad(Asset::Type type);

		/* Inherited from Loader */
		virtual Asset* loadAsset(Asset::Type type, String assetDescriptor, Proxy* proxy);

		/* Inherited from Object */
		String getClassName();
	};
}

#endif // _MDE_SHADER_LOADER_H_
