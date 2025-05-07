/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/program_asset.h>

namespace MDE
{
	ProgramAsset::ProgramAsset(Program* program, ShaderAsset* vertexShader, ShaderAsset* fragmentShader)
	{
		this->program = program;
		program->addRef();
		this->vertexShader = vertexShader;
		if (vertexShader) vertexShader->addRef();
		this->fragmentShader = fragmentShader;
		if (fragmentShader) fragmentShader->addRef();
	}

	ProgramAsset::~ProgramAsset()
	{
		program->release();
		if (vertexShader) vertexShader->release();
		if (fragmentShader) fragmentShader->release();
	}

	ProgramAsset* ProgramAsset::create(Program* program, ShaderAsset* vertexShader, ShaderAsset* fragmentShader)
	{
		MDE_CHECK(program, "Program was NULL");
		return new ProgramAsset(program, vertexShader, fragmentShader);
	}

	Program* ProgramAsset::getProgram()
	{
		return program;
	}

	ShaderAsset* ProgramAsset::getVertexShaderAsset()
	{
		return vertexShader;
	}

	ShaderAsset* ProgramAsset::getFragmentShaderAsset()
	{
		return fragmentShader;
	}
	
	Asset::Type ProgramAsset::getType()
	{
		return Asset::TYPE_PROGRAM;
	}

	String ProgramAsset::getClassName()
	{
		return "ProgramAsset";
	}
}

