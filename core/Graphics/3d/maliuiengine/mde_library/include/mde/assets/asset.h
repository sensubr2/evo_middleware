/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_ASSET_H_
#define _MDE_ASSET_H_

#include <mde/templates/string.h>
#include <mde/system/object.h>

namespace MDE
{
	/**
		@defgroup Assets Assets Unit
		Contains high level classes for resource loading and management.
	*/

	/**
		Ancestor class for all assets.
		Note: Objects encapsulated by an asset are considered owned by the asset. When you
		construct an asset, the asset will assume that it owns the objects passed to its
		create function.
		@see Bitmap2DAsset
		@see CameraAsset
		@see LightAsset
		@see NodeAsset
		@see ShaderAsset
		@see TextAsset
		@see Texture2DAsset
		@see ProgramAsset
		@see AttributeContainerAsset 
		@ingroup Assets
	*/
	class Asset: public Object
	{
	public:
		/**
			Enumerates the different types of assets the library recognizes.
			If you introduce your own asset types, choose type enums which doesn't
			collide with these or other types.
		*/
		typedef int Type;

		/**
			Assets of unkown types or types not defined in asset.h
		*/
		static const Type TYPE_UNKNOWN = 0;
		
		/**
			Assets of type Bitmap2DAsset
		*/
		static const Type TYPE_BITMAP2D = 1;
		
		/**
			Assets of type Texture2DAsset
		*/
		static const Type TYPE_TEXTURE2D = 2;
		
		/**
			Assets of type TextAsset
		*/
		static const Type TYPE_TEXT = 3;
		
		/**
			Assets of type ShaderAsset containing a vertex shader
		*/
		static const Type TYPE_VERTEX_SHADER = 4;
		
		/**
			Assets of type ShaderAsset containing a fragment shader
		*/
		static const Type TYPE_FRAGMENT_SHADER = 5;
		
		/**
			Assets of type ProgramAsset
		*/
		static const Type TYPE_PROGRAM = 6;
		
		/**
			Assets of type CameraAsset
		*/
		static const Type TYPE_CAMERA = 7;
		
		/**
			Assets of type LightAsset
		*/
		static const Type TYPE_LIGHT = 8;
		
		/**
			Assets of type SceneAsset
		*/
		static const Type TYPE_SCENE = 9;
		
		/**
			Assets of type GeometryAsset
		*/
		static const Type TYPE_GEOMETRY = 10;
		
		/**
			Assets of type TextureCubeAsset
		*/
		static const Type TYPE_TEXTURE_CUBE = 11;
		
		/**
			Assets of type MaterialAsset
		*/
		static const Type TYPE_MATERIAL = 12;
		
		/**
			Assets of type NodeAsset
		*/
		static const Type TYPE_NODE = 13;

			/** Returns a string representing the Type
			*/
		static String textOfType(Type type);

		/**
			Name of the asset (optional metadata).
			This value is usually set by the artist (i.e. names of objects and materials
			from the 3d editor software).
		*/
		String name;

		/**
			Id of the asset (optional metadata).
			This value is unique for all assets within each MBA file or other context.
		*/
		String id;

		/**
			Descriptor the asset was loaded with (optional metadata).
			Proxy objects fills in this field if an asset was successfully loaded from an
			asset descriptor string. Use getDescriptor() to retrieve this field.
		*/
		String descriptor;

		/**
			Returns the asset type.
			@return The asset type.
		*/
		virtual Type getType() = 0;

		/* Inherited from Object */
		virtual String getClassName();

	protected:

		/**
			Protected destructor.
			Use release() to release this class
		*/
		virtual ~Asset();
	};
}

#endif //_MDE_ASSET_H_
