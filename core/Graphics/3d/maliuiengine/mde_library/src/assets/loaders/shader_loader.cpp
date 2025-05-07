/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/loaders/shader_loader.h>
#include <mde/assets/text_asset.h>
#include <mde/assets/shader_asset.h>
#include <mde/assets/proxy.h>

namespace MDE
{
	ShaderLoader::ShaderLoader()
	{
		// Just to keep the constructor private
	}

	ShaderLoader* ShaderLoader::create()
	{
		return new ShaderLoader();
	}

	bool ShaderLoader::canLoad(Asset::Type type)
	{
		if (type == Asset::TYPE_VERTEX_SHADER) return true;
		if (type == Asset::TYPE_FRAGMENT_SHADER) return true;
		return false;
	}

	Asset* ShaderLoader::loadAsset(Asset::Type type, String assetDescriptor, Proxy* proxy)
	{
		if ((type != Asset::TYPE_VERTEX_SHADER)&&(type != Asset::TYPE_FRAGMENT_SHADER)) return NULL;

		// Getting the source code for the shader
		TextAsset* text = (TextAsset*)proxy->getAsset(Asset::TYPE_TEXT, assetDescriptor);

		// Determining the shader type
		GLenum target = GL_VERTEX_SHADER;
		if (type == Asset::TYPE_FRAGMENT_SHADER) target = GL_FRAGMENT_SHADER;

		// Creating a new shader object
		Managed<Shader> shader = proxy->getContext()->createShader(target, text->getString());

		// Encapsulating the shader object and the source code in a ShaderAsset
		ShaderAsset* asset = ShaderAsset::create(shader, text);
		asset->descriptor = assetDescriptor;
		return asset;
	}

	String ShaderLoader::getClassName()
	{
		return "ShaderLoader";
	}
}
