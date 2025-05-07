/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_TEXT_LOADER_H_
#define _MDE_TEXT_LOADER_H_

#include "loader.h"

namespace MDE
{

	/**
		Loads an ASCII text asset.
		This loader interprets asset descriptors as literal file names.
		@ingroup Assets
	*/
	class TextLoader : public Loader
	{
	private:
		/**
			This class can not be instantiated directly, use create() instead.
		*/
		TextLoader();

	protected:
		/**
			Protected virtual destructor.
		*/
		~TextLoader() {};

	public:
		/**
			Creates a new TextLoader instance
			@return a new TextLoader instance
		*/
		static TextLoader* create();

		/* Inherited from Loader */
		virtual bool canLoad(Asset::Type type);

		/* Inherited from Loader */
		virtual Asset* loadAsset(Asset::Type type, InputStream* stream, Proxy* proxy);

		/* Inherited from Object */
		String getClassName();
	};
}

#endif // _MDE_TEXT_LOADER_H_
