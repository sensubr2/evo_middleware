/*
 * LLMCallback.cpp
 * $Header: /home/archive/Panorama/layout/LLManager/src/LLMCallback.cpp,v 1.9 2007/11/28 14:37:07 ljoshi Exp $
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
#include "pano_cfg.h"

#ifndef LLM_LLCONFIG_HEADER
#include "llconfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 
#include LLM_GLYPHITER_HEADER
#include LLM_GLYPHOBJ_HEADER
#include LLM_LLMANAGER_HEADER
#include LLM_LLMCALLBACK_HEADER


#ifdef ENABLE_LLE

void
LLMCallback::LLMCallbackCtor(const LLManager *  llManager)
{

#ifdef ENABLE_GLYPH_ITERATOR
	this->glyphIter = NULL;
#endif 

#ifdef ENABLE_GLYPH_OBJ
	this->glyphObj = NULL;
#endif 

	this->method = NULL;
	this->llManager = llManager;
	this->args = NULL;

}

#ifdef ENABLE_GLYPH_ITERATOR
GlyphIter *
LLMCallback::getGlyphIter()
{
	
	if(this->glyphIter == NULL)
	{
		this->glyphIter =
			(GlyphIter*)tsi_AllocMem(this->llManager->commonMemObject, sizeof(GlyphIter));
	}

	
	this->glyphIter->flag = this->flag;

	if(this->flag != 0)
	{
		this->glyphIter->width = this->width;
		this->glyphIter->height = this->thickness;
	}

	
	this->glyphIter->GlyphIterCtor(this->llManager, this->origX, this->origY);

	return this->glyphIter;

}
#endif 


#ifdef ENABLE_GLYPH_OBJ
GlyphObj *
LLMCallback :: getGlyphObj()
{
	
	if(this->glyphObj != NULL)
	{
		
		this->glyphObj->GlyphObjDtor();
	}
	else
	{
		this->glyphObj =
			(GlyphObj*)tsi_AllocMem(this->llManager->commonMemObject, sizeof(GlyphObj));

	}

	
	this->glyphObj->flag = this->flag;

	if(this->flag != 0)
	{
		
		this->glyphObj->width = this->width;
		this->glyphObj->height = this->thickness;
	}

	
	this->glyphObj->GlyphObjCtor(this->llManager, this->origX, this->origY);

	
	return this->glyphObj;

}
#endif 

void
LLMCallback::LLMCallbackDtor()
{
#ifdef ENABLE_GLYPH_ITERATOR
	if(this->glyphIter)
	{
		tsi_DeAllocMem(this->llManager->commonMemObject, glyphIter);
	}
#endif 

#ifdef ENABLE_GLYPH_OBJ
	if(this->glyphObj)
	{
		this->glyphObj->GlyphObjDtor();
		tsi_DeAllocMem(this->llManager->commonMemObject, glyphObj);
	}
#endif 

}

#endif 



