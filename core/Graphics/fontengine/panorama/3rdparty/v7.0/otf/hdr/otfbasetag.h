/*
 * otfbasetag.h
 * $Header: /home/archive/Panorama/layout/otf/hdr/otfbasetag.h,v 1.6 2007/09/13 09:18:14 ljoshi Exp $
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

#ifndef __OTFBASETAG_HEADER__
#define __OTFBASETAG_HEADER__

#ifndef LLM_LLCONFIG_HEADER
#include "LLConfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 

#ifdef ENABLE_OTF_BASE


typedef enum
{
	
	BASE_HANG = 0,

	
	BASE_ICFB,

	
	BASE_ICFT,

	
	 BASE_IDEO,

	 
	 BASE_IDTP,

	 
	 BASE_MATH,

	 
	 BASE_ROMN,

	 
	  NUM_BASE_TAGS

}BaseName;



typedef struct {

	uint32 tag;
#ifdef ENABLE_OTFTAGS_STRINGS
	char * name;
#endif 
	BaseName id;

} OTFBaseTag;

#endif 
#endif 



