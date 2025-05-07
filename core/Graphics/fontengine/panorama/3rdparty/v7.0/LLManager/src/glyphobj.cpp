/*
 * glyphobj.cpp
 * $Header: /home/archive/Panorama/layout/LLManager/src/glyphobj.cpp,v 1.11 2011/07/26 09:23:01 himanshu Exp $
 * Font Fusion Copyright (c) 1989-2004 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Lokesh
 *
 * This software is the property of Bitstream Inc. and it is furnished
 * under a license and may be used and copied only in accordance with the
 * terms of such license and with the inclusion of the above copyright notice.
 * This software or any other copies thereof may not be provided or otherwise
 * made available to any other person or entity except as allowed under license.
 * No title to and no ownership of the software or intellectual property
 * contained herein is hereby transferred. This information in this software
 * is subject to change without notice
 */

#ifndef LLM_LLCONFIG_HEADER
#include "LLConfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 
#include LLM_GLYPHOBJ_HEADER
#include LLM_LLMANAGER_HEADER

#if defined ENABLE_LLE && defined (ENABLE_GLYPH_OBJ)

void GlyphObj::GlyphObjCtor(const LLManager *llManager, int32 penX, int32 penY)
{
	
	this->penX = penX;
	this->penY = penY;

	if(this->flag == 0)
	{
		
		this->llManager = llManager;
		
		
		register const T2K * scaler = llManager->fontInst.scaler;
	
		
		this->rowBytes = (uint16)scaler->rowBytes;

		
		this->width = (uint16)scaler->width;
		this->height = (uint16)scaler->height;
		this->advanceWidth = (uint16)((scaler->xAdvanceWidth16Dot16 + 0x8000) >> 16);
		this->fLeft = (int16)(scaler->fLeft26Dot6 >> 6);
		this->fTop = (uint16)(scaler->fTop26Dot6 >> 6);

		
		if(scaler->baseARGB != NULL)
		{
			this->buffer = (uint8*)scaler->baseARGB;
		}
		else
		{
			this->buffer = scaler->baseAddr;
		}
	}
	else
	{
		this->rowBytes = 0;
		this->buffer = 0;
	}

}

void GlyphObj :: GlyphObjDtor()
{
	
}

#endif 


