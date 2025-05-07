/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_LOADER_H_
#define _MDE_LOADER_H_

#include <mde/system/object.h>
#include <mde/assets/asset.h>

namespace MDE
{
	class Proxy;
	class InputStream;

	/**
		Base class for all asset loaders.
		Extend this class to allow loading of resources, and making these data available
		through a proxy. Refer to the project "Creating a custom loader" in the MDE example
		library for an example of how this is done.
		@See proxy
		@ingroup Assets
	*/
	class Loader : public Object
	{
	protected:
		/**
			Protected virtual destructor.
		*/
		virtual ~Loader() {}

	public:
		/**
			Returns whether or not the loader can load assets of the given type.
			Being able to load a certain asset type does not necessarily imply that this loader can load
			all assets of this type. (i.e. not all bitmap loaders need to be able to load JPG files).
		*/
		virtual bool canLoad(Asset::Type type) = 0;

		/**
			Attempts to load an asset from the given input stream.

			This method reads data from the given input stream to determine if it is a supported format.
			If the format is supported, this method reads to the end of the asset and returns the loaded			
			Asset object. If the format is unsupported, this method sets the read cursor back to the point
			it was at before it attempted to load the asset, and returns NULL.
			The default implementation of this function returns NULL in all cases.
			
			@param type The asset type to be loaded from the stream.
			@param stream The input stream to read data from
			@param proxy The proxy object the loader can use to load dependencies through.
			@return The loaded asset, or NULL if unsupported.
		*/
		virtual Asset* loadAsset(Asset::Type type, InputStream* stream, Proxy* proxy);

		/**
			Attempts to load an asset from the given asset descriptor.
			The loader accepts an asset descriptor, which is usually a file name. See the documentation of
			the particular loader you are trying to invoke to see how the asset descriptor is interpreted. 
			For instance, most bitmap loaders assume the asset descriptor is a regular file name relative to 
			the given proxy. The ProgramLoader class expects two file names separated by semicolon, one for 
			the vertex shader and one for the fragment shader. 

			This method should open the file name(s) derived from the asset descriptor through the given proxy,
			and read data from the file to determine if it contains a supported format. 
			If the format is supported, the loader should load the asset and return an asset object. If the 
			format is unsupported, the loader should close the file through the proxy and return NULL.
			The loader should never attempt to literaly open the file given by assetDescriptor. Files should
			always be opened through the file system of the proxy object.

			The default implementation of this function interprets the assetDecriptor as a file name and attempts
			to open it through the file system of the proxy object. If the opening was successful, the input stream
			is passed to the other overload of loadAsset(). If the opening was unsuccessful, NULL is returned.

			@param type The asset type to load
			@param assetDescriptor A string that uniquely identifies the asset, relative to the proxy (usually a file name).
			@param proxy A Proxy object the loader can utilize to open files and load asset dependencies.
			@return The loaded asset, or NULL if unsuccessful
		*/
		virtual Asset* loadAsset(Asset::Type type, String assetDescriptor, Proxy* proxy);
	};
}

#endif //_MDE_LOADER_H_
