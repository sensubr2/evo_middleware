/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_MBA_LOADER_H_
#define _MDE_MBA_LOADER_H_

#include <mde/assets/loaders/loader.h>

namespace MDE
{
	/**
		SceneAsset loader class for the Mali Binary Assets (*.MBA) format.
		This loader can load SceneAsset objects from *.MBA files. This loader also loads textures, shaders and other
		required resources for the scene. It is recomended to use this class indirectly through the Proxy class.
		@ingroup Assets
	*/
	class MBALoader: public Loader
	{
	protected:
		/**
			Protected virtual destructor.
		*/
		virtual ~MBALoader() {}

	public:
		/**
			Creates a new MBALoader instance.
		*/
		static MBALoader* create();
		
		/* Inherited from Loader */
		virtual bool canLoad(Asset::Type type);

		/* Inherited from Loader */
		virtual Asset* loadAsset(Asset::Type type, InputStream* stream, Proxy* proxy);

		/* Inherited from Loader */
		virtual Asset* loadAsset(Asset::Type type, String assetDescriptor, Proxy* proxy);

		/* Inherited from Object */
		String getClassName();
	};
}

#endif //_MDE_MBA_LOADER_H_
