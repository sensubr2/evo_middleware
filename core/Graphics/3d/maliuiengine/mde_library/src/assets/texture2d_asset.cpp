/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/texture2d_asset.h>

namespace MDE
{
	Texture2DAsset::Texture2DAsset(Texture2D* texture)
	{
		this->texture = texture;
		this->texture->addRef();
	}

	Texture2DAsset::~Texture2DAsset()
	{
		texture->release();
	}

	Texture2DAsset* Texture2DAsset::create(Texture2D* texture)
	{
		MDE_CHECK(texture, "Texture2DAsset::create(): texture was NULL");
		return new Texture2DAsset(texture);
	}


	Texture2D* Texture2DAsset::getTexture2D() 
	{ 
		return texture; 
	}

	Texture* Texture2DAsset::getTexture()
	{
		return (Texture*)texture;
	}

	Asset::Type Texture2DAsset::getType() 
	{ 
		return TYPE_TEXTURE2D; 
	}

	String Texture2DAsset::getClassName()
	{
		return "Texture2DAsset";
	}	
}

