/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/templates/array.h>
#include <mde/graphics/program.h>
#include <mde/assets/proxy.h>
#include <mde/assets/shader_asset.h>
#include <mde/assets/program_asset.h>
#include <mde/assets/loaders/program_loader.h>



namespace MDE
{
	ProgramLoader::ProgramLoader()
	{
		// Just to keep the loader private
	}

	ProgramLoader* ProgramLoader::create()
	{
		return new ProgramLoader();
	}

	bool ProgramLoader::canLoad(Asset::Type type)
	{
		return type == Asset::TYPE_PROGRAM;
	}

	Asset* ProgramLoader::loadAsset(Asset::Type type, String assetDescriptor, Proxy* proxy)
	{
		if (type != Asset::TYPE_PROGRAM) MDE_GENERAL_ERROR("Can't load this asset type");

		// Parse the asset descriptor
		Array<String> params;
		assetDescriptor.split(';', params);
		if (params.getSize() != 2) MDE_GENERAL_ERROR("Not a valid ProgramAsset descriptor");

		// Get the shaders
		ShaderAsset* vshader = (ShaderAsset*)proxy->getAsset(Asset::TYPE_VERTEX_SHADER, params[0]);
		ShaderAsset* fshader = (ShaderAsset*)proxy->getAsset(Asset::TYPE_FRAGMENT_SHADER, params[1]);

		// Create a program object linking the shaders together
		Managed<Program> p = proxy->getContext()->createProgram(vshader->getShader(), fshader->getShader());

		// Return an encapsulated program asset
		ProgramAsset* asset = ProgramAsset::create(p, vshader, fshader);
		asset->descriptor = assetDescriptor;
		return asset;
	}

	String ProgramLoader::getClassName()
	{
		return "ProgramLoader";
	}
}
