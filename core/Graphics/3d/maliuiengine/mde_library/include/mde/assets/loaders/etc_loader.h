/*
* This confidential and proprietary software may be used only as
* authorised by a licensing agreement from ARM Limited
* (C) COPYRIGHT 2007 - 2009 ARM Limited
* ALL RIGHTS RESERVED
* The entire notice above must be reproduced on all authorised
* copies and copies may only be made to the extent permitted
* by a licensing agreement from ARM Limited.
*/

#include <mde/assets/loaders/loader.h>

#ifndef _MDE_ETCLOADER_H_
#define _MDE_ETCLOADER_H_


namespace MDE
{
	/**
		A Bitmap2d loader capable of loading pkm files compressed with ETC.

		@note The decompression code used in this class comes from Ericssons etcpack 
		      commandline utility:
		      http://www.ericsson.com/mobilityworld/sub/open/technologies/texture_compression/tools/etcpack

		@ingroup Assets
	*/
	class ETCBitmap2DLoader : public Loader
	{
	private:
		/**
			This class can not be instantiated directly, use create() instead.
		*/
		ETCBitmap2DLoader();
	
	protected:
		/**
			Default destructor
		*/
		virtual ~ETCBitmap2DLoader() {}

	public:
		/**
			Returns an instance of the loader.
			Call release() on the returned instance when your are done with it.
		*/
		static ETCBitmap2DLoader* create();

		/* Inherited from Loader */
		virtual bool canLoad(Asset::Type type);

		/* Inherited from Loader */
		virtual Asset* loadAsset(Asset::Type type, InputStream* stream, Proxy* proxy);

		/* Inherited from Object */
		String getClassName();

	
	};
}

#endif //_MDE_ETCLOADER_H_
