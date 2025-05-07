/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/material_asset.h>

namespace MDE
{

	MaterialAsset::MaterialAsset()
	{
		commonMaps.diffuse = NULL;
		commonMaps.bump = NULL;
		commonMaps.spec_level = NULL;
		program = NULL;
		isPreMultiplied = false;
	}

	MaterialAsset::~MaterialAsset()
	{
		for (unsigned int i = 0; i < maps.values.getSize(); i++)
		{
			maps.values[i]->release();
		}
		if (program) program->release();
	}

	MaterialAsset* MaterialAsset::create()
	{
		return new MaterialAsset();
	}

	unsigned int MaterialAsset::addMap(String name, TextureAsset* texture)
	{
		if (name == "diffuse") commonMaps.diffuse = texture;
		if (name == "bump") commonMaps.bump = texture;
		if (name == "spec_level") commonMaps.spec_level = texture;

		if(!texture)
		{
			if(maps.containsKey(name))
			{
				maps[name]->release();
				maps.remove(name);
			}
			return 0;
		}
		else
		{
			texture->addRef();
			return maps.add(name, texture);
		}
	}

	TextureAsset* MaterialAsset::getMap(String name)
	{
		if (maps.containsKey(name))
			return maps[name];
		else
			return NULL;
	}

	TextureAsset* MaterialAsset::getMap(unsigned int index)
	{
		MDE_CHECK(index < maps.values.getSize(), "Material map index out of bounds");
		return maps.values[index];
	}

	String MaterialAsset::getMapName(unsigned int index)
	{
		MDE_CHECK(index < maps.keys.getSize(), "Material map index out of bounds");
		return maps.keys[index];
	}

	unsigned int MaterialAsset::getMapCount()
	{
		return maps.values.getSize();
	}

	void MaterialAsset::setProgramAsset(ProgramAsset* program)
	{
		if (this->program) this->program->release();
		program->addRef();
		this->program = program;
	}
	ProgramAsset* MaterialAsset::getProgramAsset()
	{
		return program;
	}

	Asset::Type MaterialAsset::getType()
	{
		return Asset::TYPE_MATERIAL;
	}

	String  MaterialAsset::getClassName()
	{
		return "MaterialAsset";
	}
}
