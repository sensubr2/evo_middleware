/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include "libc_file_system.h"
#include "libc_input_stream.h"
#include "libc_output_stream.h"

#include <mde/platform.h>

#define MALI_ENGINE_DBG(__XXX__) 
//printf __XXX__


namespace MDEImpl
{
	LIBCFileSystem::LIBCFileSystem(MDE::String root)
	{
		MALI_ENGINE_DBG(("BRB: LIBCFileSystem::LIBCFileSystem(MDE::String root) set root   \n"));
		this->root = root;
	}

	MDE::InputStream* LIBCFileSystem::createInputStream(MDE::String fileName)
	{
		
		MALI_ENGINE_DBG(("BRB: createInputStream fopen <%s> \n", fileName.getCharString()));
		if (root.getLength() > 0)
		{
			
			MALI_ENGINE_DBG(("BRB: createInputStream fopen root + <%s> \n", fileName.getCharString()));
			return new LIBCInputStream(root + "/" + fileName);
		}
		else
		{
			MALI_ENGINE_DBG(("BRB: createInputStream fopen <noRoot> <%s> \n", fileName.getCharString()));
			return new LIBCInputStream(fileName);
		}
	}

	MDE::OutputStream* LIBCFileSystem::createOutputStream(MDE::String fileName)
	{
		return new LIBCOutputStream(root + "/" + fileName);
	}

	MDE::String LIBCFileSystem::getClassName()
	{
		return "FileSystem (LIBCFileSystem)";
	}

}
