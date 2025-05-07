/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_TEXTURE_ASSET_H_
#define _MDE_TEXTURE_ASSET_H_

#include <mde/assets/asset.h>
#include <mde/graphics/texture.h>
#include <mde/templates/array.h>

namespace MDE
{
	/**
		Abstract ancestor class for Texture-type assets.
		@ingroup Assets
	*/
	class TextureAsset : public Asset
	{
	public:
		/**
			Retrieves a pointer to the encapsulated texture object.
			@return The texture encapsulated by this asset.
		*/
		virtual Texture* getTexture() = 0;
	};
}

#endif //_MDE_TEXTURE_ASSET_H_
