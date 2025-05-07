/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/loaders/texture2d_loader.h>
#include <mde/assets/proxy.h>
#include <mde/assets/texture2d_asset.h>
#include <mde/assets/bitmap2d_asset.h>

namespace MDE
{
	Texture2DLoader::Texture2DLoader()
	{
	}

	Texture2DLoader::~Texture2DLoader()
	{
	}

	bool Texture2DLoader::canLoad(Asset::Type type)
	{
		return type == Asset::TYPE_TEXTURE2D;
	}

	Asset* Texture2DLoader::loadAsset(Asset::Type type, String assetDescriptor, Proxy* proxy)
	{
		// If something else than TYPE_TEXTURE2D was requested, return NULL
		if (type != Asset::TYPE_TEXTURE2D) return NULL;

		// Split the asset descriptor into individual mipmap file names
		Array<String> mipMaps;
		assetDescriptor.split(';', mipMaps);

		// Create a new Texture2D object
		Context* context = proxy->getContext();
		Managed<Texture2D> tex = context->createTexture2D();

		// Load each available miplevels
		for (unsigned int i = 0; i < mipMaps.getSize(); i++)
		{
			Bitmap2DAsset* bmp = (Bitmap2DAsset*)proxy->getAsset(Asset::TYPE_BITMAP2D, mipMaps[i]);
			if (NULL == bmp) MDE_GENERAL_ERROR(String("Unable to load texture: ") + mipMaps[i]);
			bmp->flipY();

			if (i < mipMaps.getSize()-1)
			{
				// Upload all except the last supplied miplevel in the normal way
				tex->setData(i, bmp->getWidth(), bmp->getHeight(), bmp->getPixelFormat(), bmp->getPixels());
			}
			else
			{
				// Generate the remainding miplevels from the last supplied miplevel
				tex->buildMipmaps(i, bmp->getWidth(), bmp->getHeight(), bmp->getPixelFormat(), bmp->getPixels());
			}
		}

		// Return an asset encapsulating the object.
		Texture2DAsset* asset = Texture2DAsset::create(tex);
		return asset;
	}

	Texture2DLoader* Texture2DLoader::create()
	{
		return new Texture2DLoader();
	}

	String Texture2DLoader::getClassName()
	{
		return "Texture2DLoader";
	}
}
