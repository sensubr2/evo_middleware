/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/text_asset.h>

namespace MDE
{
	TextAsset::TextAsset(String s)
	{
		this->data = s;
	}

	TextAsset::~TextAsset()
	{
		// Just to keep the destructor protected
	}

	TextAsset* TextAsset::create(String s)
	{
		return new TextAsset(s);
	}

	String TextAsset::getString()
	{
		return data;
	}

	Asset::Type TextAsset::getType()
	{
		return Asset::TYPE_TEXT;
	}

	String TextAsset::getClassName()
	{
		return "TextAsset";
	}
}

