/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/loaders/text_loader.h>
#include <mde/assets/proxy.h>
#include <mde/assets/text_asset.h>

namespace MDE
{
	TextLoader::TextLoader()
	{
		// Just to keep the constructor private
	}
	
	TextLoader* TextLoader::create()
	{
		return new TextLoader();
	}

	bool TextLoader::canLoad(Asset::Type type)
	{
		return type == Asset::TYPE_TEXT;
	}

	Asset* TextLoader::loadAsset(Asset::Type type, InputStream* s, Proxy* proxy)
	{
		if (type != Asset::TYPE_TEXT) return NULL;
		unsigned int length = s->getLength();
		char* buf = new char[length+1];
		MDE_CHECK(NULL != buf, "Out of memory while allocating space for text asset");
		s->read_libc(buf, 1, length);
		buf[length] = 0;
		String str(buf);
		delete[] buf;
		return TextAsset::create(str);
	}

	String TextLoader::getClassName()
	{
		return "TextLoader";
	}
}
