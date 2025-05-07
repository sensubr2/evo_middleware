/*
 * shaping.h
 * $Header: /home/archive/Panorama/layout/LLManager/hdr/shaping.h,v 1.14 2010/03/25 12:02:15 himanshu Exp $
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


#ifndef __SHAPING_HEADER__
#define __SHAPING_HEADER__

#ifdef __cplusplus
extern "C" {
#endif

#ifndef LLM_LLCONFIG_HEADER
#include "LLConfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 
#include LLM_PLACER_HEADER

#ifdef ENABLE_SHAPING




void 
getShapingTags (int scriptID
#if (defined ENABLE_ARABIC_SHAPING) || (defined ENABLE_INDIC_SHAPING)					
				, LLMFeatureTag ** defGsubTags, LLMFeatureTag ** gposTags
#endif 						
				);

#ifdef ENABLE_ARABIC_SHAPING
void
shapeArabic( PlaceHolder * placer);
#endif 

#ifdef ENABLE_MANUAL_POSITIONING
typedef enum LLM_LpType_t
{
	
	LpBase				,
	LpPlaceAboveLeft	,
	LpPlaceAboveRight	,
	LpPlaceAboveMid     ,
	LpPlaceTopLeft		,
	LpPlaceTopMid       ,
	LpPlaceTopRight		,
	LpPlaceBelowLeft	,
	LpPlaceBelowRight	,
	LpPlaceBelowMid
	
}LLM_LpType;
#endif 

#ifdef ENABLE_HEBREW_SHAPING
void 
shapeHebrew( PlaceHolder * ph);
#endif 

#ifdef ENABLE_INDIC_SHAPING
void
shapeIndic( int scriptID, PlaceHolder * placer);
#endif 

#endif 

#ifdef ENABLE_THAI_SHAPING
void 
shapeThai (PlaceHolder * ph);
#endif 

#ifdef __cplusplus
}
#endif

#endif 




