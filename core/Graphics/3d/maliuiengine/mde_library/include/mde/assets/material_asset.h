/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */


#ifndef _MDE_MATERIAL_ASSET_H_
#define _MDE_MATERIAL_ASSET_H_

#include <mde/assets/asset.h>
#include <mde/templates/array.h>
#include <mde/templates/map.h>
#include <mde/assets/attribute_container_asset.h>
#include <mde/assets/program_asset.h>
#include <mde/assets/texture_asset.h>
//#include <GFX_SCENE_VideoCapture.h>

namespace MDE
{
	/**
		Represents the assets of a material in an MBA scene graph.
		@ingroup Assets
	*/
	class MaterialAsset : public AttributeContainerAsset
	{
	private:
		/**
			The ProgramAsset associated with this material.
		*/
		ProgramAsset* program;

		/**
			Maps the textures from semantic string to TextureAsset objects
		*/
		Map<String, TextureAsset*> maps;

		/**
			Private constructor.
			Use create() to instantiate this class.
		*/
		MaterialAsset();

	protected:
		/**
			Protected destructor.
			Use release() to release this class.
		*/
		virtual ~MaterialAsset();

		/**
			Contains fields for common texture maps.
			All MaterialAssets has a commonMaps field which is automatically updated when textures are inserted
			or replaced on the material. This allows faster retrieval of the most used maps.
		*/
		class CommonMaps
		{
		public:
			/**
				Diffuse texture map.
				NULL if not present
			*/
			TextureAsset* diffuse;

			/**
				Bump/Normal texture map.
				NULL if not present
			*/
			TextureAsset* bump;

			/**
				Specular level texture map.
				NULL if not present
			*/
			TextureAsset* spec_level;
		};

	public:
		/**
			Creates a new MaterialAsset instance.
			@return a new MaterialAsset instance.
		*/
		static MaterialAsset* create();

		/**
			Adds a texture asset to the material asset.
			@param name The name that will be used to reference the texture asset.
			@param texture Pointer to the texture asset that will be added.
		*/
		unsigned int addMap(String name, TextureAsset* texture);

		/**
			Returns a texture asset with the given name, if any.
			@param name Name of the desired texture asset
			@return The texture asset associated with the given parameter name, NULL if no texture asset is found
		*/
		TextureAsset* getMap(String name);

		/**
			Returns a texture asset that is located on the given index, if any.
			@param index Index of the texture asset
			@return The texture asset found at the requested location, NULL if no texture asset is found
		*/
		TextureAsset* getMap(unsigned int index);

		/**
			Returns the name of the texture asset that is located on the given index, if any.
			@param index Index of the texture asset which name will be retrieved
			@return the name of the texture asset found on the requested location, NULL if no texture asset is found
		*/
		String getMapName(unsigned int index);

		/**
			Returns the number of texture assets contained in this MaterialAsset.
			@return The number of texture assets contained in this MaterialAsset
		*/
		unsigned int getMapCount();

		/**
			Sets the program that this  material will utilize.
			@param program Pointer to the program to associate with this material.
		*/
		void setProgramAsset(ProgramAsset* program);

		/**
			Returns a pointer to the program currently associated with this material asset.
			@return Pointer to the program currently associated with this material asset
		*/
		ProgramAsset* getProgramAsset();

		/**
			A structure containing pointers to some common texture maps, for easier access
		*/
		CommonMaps commonMaps;

		/* Inherited from Asset	*/
		Type getType();

		/* Inherited from Object */
		virtual String getClassName();

		bool                   isPreMultiplied;
		//GFX_SCENE_VideoCapture            *videoCapture;
		TextureAsset           *diffuse;
		Attribute              *ambient;
		Attribute              *transparency;
	};
}

#endif //_MDE_MATERIAL_ASSET_H_
