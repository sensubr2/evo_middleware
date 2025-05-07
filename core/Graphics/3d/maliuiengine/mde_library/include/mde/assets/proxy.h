/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_PROXY_H_
#define _MDE_PROXY_H_


#include <mde/templates/string.h>
#include <mde/templates/map.h>
#include <mde/templates/array.h>
#include <mde/system/managed.h>
#include <mde/system/object.h>
#include <mde/system/file_system.h>
#include <mde/system/input_stream.h>
#include <mde/graphics/context.h>
#include <mde/assets/loaders/loader.h>


namespace MDE
{
	/* Forward declarations of various asset types the proxy can contain */
	class Bitmap2DAsset;
	class Texture2DAsset;
	class TextAsset;
	class ShaderAsset;
	class Shader;
	class ProgramAsset;
	class Program;
	class CameraAsset;
	class LightAsset;
	class SceneAsset;
	class GeometryAsset;
	class TextureCubeAsset;
	class MaterialAsset;
	class NodeAsset;

	/**
		Resource proxy.
		This class contains a collection of assets, providing a way of managing resources
		and accessing them using a unified interface. The proxy is able to load external resources
		by the use of various loader classes.
		@see Loader
		@ingroup Assets
	*/
	class Proxy
	{
	private:
		/**
			Array of loaders, which the proxy utilizes.
		*/
		Array<Loader*> loaders;

		/**
			Array of old versions of assets.
		*/
		Array<Asset*> oldAssets;

		/**
			Array of asset records, containing assets with metadata.
		*/
		Array<Asset*> assets;

		/**
			Pointer to the file system the proxy utilizes, when loading data from files.
		*/
		FileSystem* fileSystem;

		/**
			Pointer to the context the proxy is associated with.
		*/
		Context* context;

	public:
		/**
			Constructs an asset proxy associated with a file system and a context.
			@param fileSystem A FileSystem interface the proxy should use to open files through. 
			@param context A Context interface the proxy should use to create graphics objects through. 
		*/
		Proxy(FileSystem* fileSystem, Context* context);
		
		/**
			Destructs the proxy object, releasing all loaders and assets allocated
			by this proxy.
		*/
		virtual ~Proxy();

		/**
			Adds a loader to the Proxy's collection of loaders.
			@param loader Pointer to a Loader interface.
		*/
		void addLoader(Loader* loader);

		/**
			Retrieves an asset of the given type and descriptor.
			The assetDescriptor parameter is usually interpreted as a file name. However, some assets are not uniquely
			identified by just a file name. For instance, the MDE::ProgramLoader expects two semicolon-separated file names,
			where the first file name is the vertex shader file name and the second is the fragment shader file name.
			See the documentation of the loader you are attempting to invoke to see how that particular loader interprets
			the assetDescriptor parameter.

			The function will load the the asset if it is not already loaded, and return a pointer to it.
			This function allows abstraction of asset types. The asset type is treated as a value and is used to identify
			loaders capable of loading the type. This is useful as it allows the proxy to work with user-defined asset types
			without being changed. If you want to load assets of a specific built-in type (enumerated in Asset), you can choose
			to use the conveniency functions (get*Asset()). This makes your code cleaner as you don't need to typecast the
			returned pointer. 

			@param type The asset type to be retrieved.
			@param assetDescriptor A string that unquiely identifies the asset, usually a file name or semicolon-separated 
			                       list of file names. See the documentation of the loader you are trying to invoke.
			@return A pointer to the asset requested
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
		*/
		Asset* getAsset(Asset::Type type, String assetDescriptor);

		/**
			Loads an asset of the given type from the given input stream.
			For top-level usage, the other overload if this function is reccomended. This function is primarily used by loader classes
			to load assets embedded in other files.
			
			This function will load an asset from the given InputStream interaface if it is not allready loaded. The assetDescriptor
			parameter must be a string handle which uniquely identifies the input stream source. If the asset is successfully loaded 
			from the input stream, it is registered as the asset belonging to the assetDescriptor handle.

			If the assetDescriptor is allready registered to an asset, the previously loaded asset is returned and the stream cursor is
			set to the end of the stream. Note that no matter what happens, the cursor is set to the end of the input stream.
			@param type The asset type to be retrieved.

			@param inputStream Pointer to an InputStream interface the asset data can be read from.
			@param assetDescriptor A string handle which uniquely identifies the asset
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
		*/
		Asset* getAsset(Asset::Type type, InputStream* inputStream, String assetDescriptor);

		/**
			Reloads an asset of the given type and descriptor.
			This function updates the cached asset of the given type and descriptor so that the next time this asset is requested from
			the proxy, the updated asset will be returned. Note that this does not affect assets that are allready returned from the proxy.
			
			In order to update these, you will need to re-request the asset from the proxy. The proxy will still manage the assets of the
			older type so they get properly released when the proxy is disposed. If the asset is not loaded allready, it will be loaded when
			callin this function. If the unloadOld flag is true, the old asset will be released as the new one is loaded. This can render
			the old pointers to the asset you might have invalid. See unloadAsset(). If the unloadOld flag is false, the old asset will be
			kept alive until the proxy is disposed, yet there will be no way to retrieve it through the proxy anymore.
			
			@note When reloading an asset, only the asset itself will be reloaded, and not neccessarily the assets that asset depends on.
			For instance, if you want to reload a ProgramAsset, you also need to reload the ShaderAssets and TextAssets that asset depends on.
			This is not done automatically, as this operation can't be uniquely defined.

			@param type The asset type to update
			@param assetDescriptor A string hadle which uniquely identifies the asset
			@param onloadOld Wether or not the old asset should be unloaded
			@throw Exception If the asset could not be retrieved by any loaders for some reason.
		*/
		void reloadAsset(Asset::Type type, String assetDescriptor, bool unloadOld);

		/**
			Unloads an asset of the given type and descriptor.
			This function releases the asset of the given type and descriptor. If no other references are added to the asset by a third party,
			the asset will be disposed and the pointers to it no longer valid. This is the correct way to release assets retrieved through a
			proxy. You should never release assets retrieved through a proxy unless you have added a reference to it yourself.
			@param type The asset type to unload
			@param assetDescriptor A string hadle which uniquely identifies the asset
		*/
		void unloadAsset(Asset::Type type, String assetDescriptor);

		/**
			Conveniency function for loading Bitmap2DAsset objects.
			This function is equivalent to calling (Bitmap2DAsset*)getAsset(Asset::TYPE_BITMAP2D, descriptor).
			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
		*/
		Bitmap2DAsset* getBitmap2DAsset(String assetDescriptor);


		/**
			Conveniency function for loading Texture2DAsset objects.
			This function is equivalent to calling (Texture2DAsset*)getAsset(Asset::TYPE_TEXTURE2D, descriptor).
			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
			@see getTexture2D
		*/
		Texture2DAsset* getTexture2DAsset(String assetDescriptor);

		/**
			Conveniency function for getting the Texture2D from a Texture2DAsset object.
			This function is equivalent to calling ((Texture2DAsset*)getAsset(Asset::TYPE_TEXTURE2D, descriptor))->getTexture2D().
			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
			@see getTexture2DAsset
		*/
		Texture2D* getTexture2D(String assetDescriptor);

		/**
			Conveniency function for loading TextAsset objects.
			This function is equivalent to calling (TextAsset*)getAsset(Asset::TYPE_TEXT, descriptor).
			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
			@see getString
		*/
		TextAsset* getTextAsset(String assetDescriptor);

		/**
			Conveniency function for getting the string data from a TextAsset object.
			This function is equivalent to calling ((TextAsset*)getAsset(Asset::TYPE_TEXT, descriptor))->getString().
			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
			@see getTextAsset
		*/
		String getString(String assetDescriptor);

		/**
			Conveniency function for loading vertex shader ShaderAsset objects.
			This function is equivalent to calling (ShaderAsset*)getAsset(Asset::TYPE_VERTEX_SHADER, descriptor).
			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
		*/
		ShaderAsset* getVertexShaderAsset(String assetDescriptor);

		/**
			Conveniency function for getting the vertex Shader object from a ShaderAsset object.
			This function is equivalent to calling ((ShaderAsset*)getAsset(Asset::TYPE_VERTEX_SHADER, descriptor))->getShader().
			@param descriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
			@see getVertexShaderAsset
		*/
		Shader* getVertexShader(String assetDescriptor);

		/**
			Conveniency function for loading fragment shader ShaderAsset objects.
			This function is equivalent to calling (ShaderAsset*)getAsset(Asset::TYPE_FRAGMENT_SHADER, descriptor).
			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
		*/
		ShaderAsset* getFragmentShaderAsset(String assetDescriptor);

		/**
			Conveniency function for getting the fragment Shader object from a ShaderAsset object.
			This function is equivalent to calling ((ShaderAsset*)getAsset(Asset::TYPE_FRAGMENT_SHADER, descriptor))->getShader().
			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
			@see getFragmentShaderAsset
		*/
		Shader* getFragmentShader(String assetDescriptor);

		/**
			Conveniency function for loading ProgramAsset objects.
			This function is equivalent to calling (ProgramAsset*)getAsset(Asset::TYPE_PROGRAM, descriptor).
			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
		*/
		ProgramAsset* getProgramAsset(String assetDescriptor);

		/**
			Conveniency function for getting the Program object from a ProgramAsset object.
			This function is equivalent to calling ((ProgramAsset*)getAsset(Asset::TYPE_PROGRAM, descriptor))->getProgram().
			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
			@see getProgramAsset
		*/
		Program* getProgram(String assetDescriptor);

		/**
			Conveniency function for loading CameraAsset objects.
			This function is equivalent to calling (CameraAsset*)getAsset(Asset::TYPE_CAMERA, descriptor).
			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
		*/
		CameraAsset* getCameraAsset(String assetDescriptor);

		/**
			Conveniency function for loading LightAsset objects.
			This function is equivalent to calling (LightAsset*)getAsset(Asset::TYPE_LIGHT, descriptor).
			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
		*/
		LightAsset* getLightAsset(String assetDescriptor);

		/**
			Convenience function for loading SceneAsset objects.
			This function is equivalent to calling (SceneAsset*)getAsset(Asset::TYPE_SCENE, descriptor).

			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return A scene asset described by the assetDescriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
		*/
		SceneAsset* getSceneAsset(String assetDescriptor);

		/**
			Conveniency function for loading GeometryAsset objects.
			This function is equivalent to calling (GeometryAsset*)getAsset(Asset::TYPE_GEOMETRY, descriptor).
			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
		*/
		GeometryAsset* getGeometryAsset(String assetDescriptor);

		/**
			Conveniency function for loading TextureCubeAsset objects.
			This function is equivalent to calling (TextureCubeAsset*)getAsset(Asset::TYPE_TEXTURE_CUBE, descriptor).
			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
		*/
		TextureCubeAsset* getTextureCubeAsset(String assetDescriptor);

		/**
			Conveniency function for getting the TextureCube object from a TextureCubeAsset object.
			This function is equivalent to calling ((TextureCubeAsset*)getAsset(Asset::TYPE_TEXTURE_CUBE, descriptor))->getTextureCube().
			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
			@see getProgramAsset
		*/
		TextureCube* getTextureCube(String assetDescriptor);

		/**
			Conveniency function for loading MaterialAsset objects.
			This function is equivalent to calling (MaterialAsset*)getAsset(Asset::TYPE_MATERIAL, descriptor).
			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
		*/
		MaterialAsset* getMaterialAsset(String assetDescriptor);

		/**
			Conveniency function for loading NodeAsset objects.
			This function is equivalent to calling (NodeAsset*)getAsset(Asset::TYPE_NODE, descriptor).
			@param assetDescriptor A string which uniquely identifies the asset to load.
			@return The asset identified by the descriptor.
			@throws Exception If the asset could not be retrieved by any loaders for some reason. The exception message will contain a detailed description.
			@see getAsset
		*/
		NodeAsset* getNodeAsset(String assetDescriptor);

		/**
			Returns the file system associated with the proxy.
			@return the file system associated with the proxy.
		*/
		FileSystem* getFileSystem();

		/**
			Sets the file system associated with the proxy.
			@param fs The file system associated with the proxy.
		*/
		void setFileSystem(FileSystem* fs);

		/**
			Returns the context associated with the proxy
			@return Returns a pointer to the Context interface the proxy is associated with
		*/
		Context* getContext();

		/* Inherited from Object */
		virtual String getClassName();
	};
}


#endif //_MDE_PROXY_H_

