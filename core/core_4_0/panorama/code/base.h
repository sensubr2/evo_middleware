/*
 * base.h
 * $Header: /home/archive/Panorama/layout/otf/hdr/base.h,v 1.6 2007/09/13 09:18:14 ljoshi Exp $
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

#ifndef __BASE_HEADER__
#define __BASE_HEADER__

#ifndef LLM_LLCONFIG_HEADER
#include "llconfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 
#include LLM_OTF_HEADER
#include LLM_OTFBASETAG_HEADER

#ifdef ENABLE_OTF_BASE

#ifdef __cplusplus
extern "C" {
#endif 

const OTFBaseTag *
getBaseTag(uint32 tag);


int
loadBASE (otfClass *otf);


void
deleteBASE(otfClass *otf);

#ifdef __cplusplus
}
#endif 

#endif 
#endif 



