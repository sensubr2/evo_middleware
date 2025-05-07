/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/loaders/loader.h>
#include <mde/assets/proxy.h>
#include <mde/system/file_system.h>
#include <mde/system/input_stream.h>

#define MALI_ENGINE_DBG(__XXX__) 
//printf __XXX__

namespace MDE
{
	Asset* Loader::loadAsset(Asset::Type type, InputStream* stream, Proxy* proxy)
	{
		return NULL;
	}

	Asset* Loader::loadAsset(Asset::Type type, String assetDescriptor, Proxy* proxy)
	{
		MALI_ENGINE_DBG(("BRB: <loader.cpp> loadAsset  <%s> \n", assetDescriptor.getCharString()));
		Managed<InputStream> s = proxy->getFileSystem()->createInputStream(assetDescriptor);
		return loadAsset(type, s, proxy);
	}
}
