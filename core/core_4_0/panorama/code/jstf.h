/*
 * jstf.h
 * $Header: /home/archive/Panorama/layout/otf/hdr/jstf.h,v 1.9 2007/11/12 04:47:57 himanshu Exp $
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

#ifndef __JSTF_HEADER__
#define __JSTF_HEADER__

#ifdef ENABLE_OTF_JSTF


#ifndef LLM_LLCONFIG_HEADER
#include "llconfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 
#include FF_DTYPES_HEADER
#include FF_TSIMEM_HEADER
#include FF_T2KSTRm_HEADER
#include FF_TRUETYPE_HEADER
#include FF_GLYPH_HEADER
#include LLM_OTF_HEADER
#include LLM_OTFSCRIPT_HEADER

#ifdef __cplusplus
extern "C" {
#endif 


int
loadJSTF (otfClass *otf);



void
deleteJSTF (otfClass *otf);


int
getJstfLookupCount(InputStream * in);

int
getJstfLookupList(uint16 * lookupIndex, InputStream * in);

int
setJstfScriptLang(otfClass *t, LLMScriptName script, LLMLangName lang);

#ifdef __cplusplus
}
#endif 

#endif 

#endif 



