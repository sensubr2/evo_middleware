/*
	$Header: /home/archive/FontFusion/FontFusion/core/woff.h,v 1.6 2012/01/19 21:11:59 sflynn Exp $

 * woff.h
 * Font Fusion Copyright (c) 2010-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author: Himanshu Joshi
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

#ifndef __WOFF_HEADER__
#define __WOFF_HEADER__

#ifndef FF_FFCONFIG_HEADER
#include "config.h"
#else
#include FF_FFCONFIG_HEADER
#endif 

#include FF_DTYPES_HEADER
#include FF_TSIMEM_HEADER
#include FF_T2KSTRM_HEADER
#include FF_TRUETYPE_HEADER

#ifdef ENABLE_WOFF

#ifdef __cplusplus
extern "C" {            
#endif  


typedef struct
{
	uint32 tag; 			
	uint32 offset; 			
	uint32 compLength; 		
	uint32 origLength; 		
	uint32 origChecksum; 	
}woffTableDirectory;

typedef struct woffClass_t
{
	tsiMemObject *mem;					 
	InputStream	*inCompress;			
	InputStream	*inUncompress;			
	uint16 numTables;
	uint32 totalSfntSize;
	woffTableDirectory * woffTable;

	T2K_UnCompress unCompress;
	uint32 maxOriTableLength;
	uint32 maxCompTableLength;
	uint8 * uncompressedData;
	uint32 minOffset;
}woffClass;

woffClass * tsi_NewWoffClass( tsiMemObject *mem, InputStream *in , sfntClass *sfnt);
void Delete_woffClass(woffClass * woff);

#ifdef __cplusplus
}
#endif  

#endif 

#endif 

