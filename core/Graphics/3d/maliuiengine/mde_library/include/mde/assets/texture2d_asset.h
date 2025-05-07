/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_TEXTURE2D_ASSET_H_
#define _MDE_TEXTURE2D_ASSET_H_

#include <mde/assets/asset.h>
#include <mde/assets/texture_asset.h>
#include <mde/graphics/texture2d.h>
#include <mde/templates/array.h>

namespace MDE
{
	/**
		Encapsulates a Texture2D object and metadata.
		@ingroup Assets
	*/
	class Texture2DAsset : public TextureAsset
	{
	private:
		/**
			Pointer to the Texture2D contained within this asset.
		*/
		Texture2D* texture;

		/**
			Array containing IDs of mip-map levels
		*/
		Array<String> mipLevelIDS;

		/**
			Private constructor, instanciate this class with create().
		*/
		Texture2DAsset(Texture2D* texture);

	protected:
		/**
			Protected destructor.
			Use release() instead.
		*/
		virtual ~Texture2DAsset();

	public:
		/**
			Creates an instance of this class.
			By passing an object to this function the ownership is transfered to the asset.
			@param texture The texture object to be encapsulated by this asset.
		*/
		static Texture2DAsset* create(Texture2D* texture);

		/**
			Returns the texture contained in the asset.
		*/
		Texture2D* getTexture2D();

		/* Inherited from TextureAsset */
		Texture* getTexture();

		/* Inherited from Asset */
		virtual Type getType();

		/* Inherited from Object */
		virtual String getClassName();	
	};
}

#endif //_MDE_TEXTURE2D_ASSET_H_
