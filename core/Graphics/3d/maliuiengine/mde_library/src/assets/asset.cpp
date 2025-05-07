/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#include <mde/assets/asset.h>

namespace MDE
{
	Asset::~Asset()
	{
		
	}

	String Asset::textOfType(Asset::Type type)
	{
		switch (type)
		{
		case 0:
			return "UNKNOWN";
		case 1:
			return "BITMAP2D";
		case 2:
			return "TEXTURE2D";
		case 3:
			return "TEXT";
		case 4:
			return "VERTEX_SHADER";
		case 5:
			return "FRAGMENT_SHADER";
		case 6:
			return "PROGRAM";
		case 7:
			return "CAMERA";
		case 8:
			return "LIGHT";
		case 9:
			return "SCENE";
		case 10:
			return "GEOMETRY";
		case 11:
			return "TEXTURE_CUBE";
		case 12:
			return "MATERIAL";
		case 13:
			return "NODE";
		default:
			return "@¤%*! Bad Type value";
		}
	}

	String Asset::getClassName()
	{
		return "Asset";
	}
}
