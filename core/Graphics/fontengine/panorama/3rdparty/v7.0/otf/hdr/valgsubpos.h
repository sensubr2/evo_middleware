/*
 * valgsubpos.h
 * $Header: /home/archive/Panorama/layout/otf/hdr/valgsubpos.h,v 1.10 2011/12/30 12:42:27 manish Exp $
 * Font Fusion Copyright (c) 1989-2011 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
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

#ifndef __VALGSUBPOS_HEADER__
#define __VALGSUBPOS_HEADER__


#ifndef LLM_LLCONFIG_HEADER
#include "LLConfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 
#include FF_DTYPES_HEADER
#include FF_TSIMEM_HEADER
#include FF_T2KSTRM_HEADER
#include FF_TRUETYPE_HEADER
#include FF_GLYPH_HEADER
#include LLM_OTFSCRIPT_HEADER
#include LLM_OTF_HEADER
#include LLM_PLACER_HEADER


#ifdef ENABLE_LLE
#ifdef ENABLE_OTF_VALIDATION


#if defined(ENABLE_OTF_GSUB) || defined(ENABLE_OTF_GPOS)

#ifdef __cplusplus
extern "C" {
#endif

typedef int (* validateLookupTypeMethod) (InputStream *, PlaceHolder * ph, uint16 nestingLevel);





int
isScriptListValid ( gsubposClass *t, InputStream * in, PlaceHolder * ph);

int
isFeatureListValid ( gsubposClass *t, InputStream * in, PlaceHolder * ph);



int
validateLoadedGSUBPOS(ScriptList *scriptList, FeatureList *featureList, LookupList *lookupList INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph));


int validateGSUB(otfClass *t, PlaceHolder * ph);

int validateSequence(InputStream *in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph));
int validateSubRuleSet(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph));
int validateSubClassRuleSet(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph));
int validateChainSubRuleSet(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph));
int validateLig(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph));
int validateSubRule(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph));
int validateSubClassRule(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph));
int validateChainSubRule(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph));
int validateChainSubClassRuleSet(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph));
int validateChainSubClassRule(InputStream * in INCLUDE_ARG_GRACEFULLY(PlaceHolder * ph));
int validateCoverage (InputStream * in, PlaceHolder * ph);




int validateGPOS(otfClass *t, PlaceHolder * ph);

#ifdef __cplusplus
}
#endif 

#endif 
#endif 

#endif 

#endif 



