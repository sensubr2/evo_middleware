/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/texturecube_asset.h>

namespace MDE
{
	TextureCubeAsset::TextureCubeAsset(TextureCube* tex)
	{
		this->tex = tex;
		tex->addRef();
	}
	
	TextureCubeAsset::~TextureCubeAsset()
	{
		tex->release();
	}

	TextureCubeAsset* TextureCubeAsset::create(TextureCube* tex)
	{
		MDE_CHECK(tex, "TextureCubeAsset::create(): texture was NULL");
		return new TextureCubeAsset(tex);
	}

	TextureCube* TextureCubeAsset::getTextureCube()
	{
		return tex;
	}

	Texture* TextureCubeAsset::getTexture()
	{
		return (Texture*)tex;
	}

	Asset::Type TextureCubeAsset::getType()
	{
		return TYPE_TEXTURE_CUBE;
	}

	String TextureCubeAsset::getClassName()
	{
		return "TextureCubeAsset";
	}
}
