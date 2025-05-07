/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/shader_asset.h>
#include <mde/assets/text_asset.h>

namespace MDE
{
	ShaderAsset::ShaderAsset(Shader* shader, TextAsset* source)
	{
		this->shader = shader;
		shader->addRef();
		this->source = source;
		if (source) source->addRef();
	}

	ShaderAsset::~ShaderAsset()
	{
		shader->release();
		if (source) source->release();
	}

	ShaderAsset* ShaderAsset::create(Shader* shader, TextAsset* source)
	{
		MDE_CHECK(shader, "ShaderAsset::create(): shader was NULL");
		return new ShaderAsset(shader, source);
	}

	Shader* ShaderAsset::getShader()
	{
		return shader;
	}

	TextAsset* ShaderAsset::getSource()
	{
		return source;
	}

	Asset::Type ShaderAsset::getType()
	{
		if (shader->getType() == GL_VERTEX_SHADER) 
		{
			return Asset::TYPE_VERTEX_SHADER;
		}
		if (shader->getType() == GL_FRAGMENT_SHADER) 
		{
			return Asset::TYPE_FRAGMENT_SHADER;
		}
		MDE_GENERAL_ERROR("ShaderAsset in invalid state (should not happen)");
	}

	String ShaderAsset::getClassName()
	{
		return "ShaderAsset";
	}
}

