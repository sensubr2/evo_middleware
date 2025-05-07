/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_TEXTURECUBE_ASSET_H_
#define _MDE_TEXTURECUBE_ASSET_H_

#include <mde/assets/texture_asset.h>
#include <mde/graphics/texture_cube.h>
#include <mde/templates/array.h>

namespace MDE
{
	/**
		Encapsulates a TextureCube object and metadata.
		@ingroup Assets
	*/
	class TextureCubeAsset : public TextureAsset
	{
	private:
		/**
			Pointer to the cube texture contained within this asset.
		*/
		TextureCube* tex;

		/**
			Private constructor, instantiate this class using create() instead.
			@param tex The cube texture object to be encapsulated by this asset.
		*/
		TextureCubeAsset(TextureCube* tex);
		
	protected:
		/**
			Protected default constructor.
		*/
		virtual ~TextureCubeAsset();
	public:
		/**
			Creates an instance of this class.
			By passing an object to this function the ownership is transfered to the asset.
			@param tex The cube texture object to be encapsulated by this asset.
		*/
		static TextureCubeAsset* create(TextureCube* tex);

		/**
			Returns the texture cube encapsulated by the asset.
			@return the texture cube encapsulated by the asset.
		*/
		TextureCube* getTextureCube();
		
		/* Inherited from TextureAsset */
		Texture* getTexture();

		/* Inherited from Asset */
		virtual Type getType();

		/* Inherited from Object */
		virtual String getClassName();
	};

}

#endif //_MDE_TEXTURECUBE_ASSET_H_
