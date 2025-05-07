/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_PNG_LOADER_H_
#define _MDE_PNG_LOADER_H_

#include <mde/assets/loaders/loader.h>
#include <mde/system/file_system.h>
#include <mde/system/input_stream.h>

namespace MDE
{
	/**
		A Bitmap2D loader capable of loading PNG files.
		This loader interprets asset descriptors as literal file names.
		@ingroup Assets
	*/
	class PNGBitmap2DLoader : public Loader
	{
	private:
		/**
			This class can not be instantiated directly, use create() instead.
		*/
		PNGBitmap2DLoader();

	protected:
		/**
			Protected virtual destructor.
		*/
		virtual ~PNGBitmap2DLoader() {}

	public:
		/**
			Returns an instance of the loader.
			Call release() on the returned instance when done with it.
		*/
		static PNGBitmap2DLoader* create();

		/* Inherited from Loader */
		virtual bool canLoad(Asset::Type type);

		/* Inherited from Loader */
		virtual Asset* loadAsset(Asset::Type type, InputStream* stream, Proxy* proxy);

		/* Inherited from Object */
		String getClassName();
	};
}

#endif // _MDE_PNG_LOADER_H_
