/*
	$Header: /home/archive/FontFusion/FontFusion/core/ff_demo.h,v 1.7 2012/01/30 22:00:38 sflynn Exp $

 * ff_demo.h
 * Font Fusion Copyright (c) 1999-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Shawn Flynn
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

/***********************************************/
#ifndef __T2K_DEMO
#define __T2K_DEMO

#if 0
#define ENABLE_T1
#define ENABLE_SPD
#define ENABLE_CFF
#define ENABLE_PFR
#define ENABLE_T2KS
#define ENABLE_OTF
#define ENABLE_BDF
#define ENABLE_MAC_RFORK
#define ENABLE_WINFNT

#define COMPRESSED_INPUT_STREAM

#define ENABLE_NATIVE_T1_HINTS
#define ENABLE_AUTO_GRIDDING

#define ENABLE_SBIT
#define ENABLE_SBITS_TRANSFORM
#define ENABLE_SBITS_COMPRESSION

#define ENABLE_STRKCONV 32
#define ENABLE_UNICODE_32_SUPPORT

#ifdef FM_USE_CACHE
#define ALGORITHMIC_STYLES
#define ENABLE_POSTHINT_ALGORITHMIC_STYLES
#define ENABLE_CHECK_CONTOUR_DIRECTION
#define ENABLE_OUTLINEFILTER
#define ENABLE_BOLDFILTER
#endif


#define USE_SEAT_BELTS

#endif /* 0 */

#endif /* __T2K_DEMO_ */

/*********************** R E V I S I O N   H I S T O R Y **********************
 *                                                                            *
 *     $Header: /home/archive/FontFusion/FontFusion/core/ff_demo.h,v 1.7 2012/01/30 22:00:38 sflynn Exp $
 *                                                                            *
 *     $Log: ff_demo.h,v $
 *     Revision 1.7  2012/01/30 22:00:38  sflynn
 *     Added FM_USE_CACHE compile conditionals for the FontMgrGuiDemo.
 *
 *     Revision 1.6  2012/01/19 21:11:59  sflynn
 *     Changed a Header macro in a Log comment
 *
 *     Revision 1.5  2012/01/17 22:27:20  sflynn
 *     Updated files to correct the initial Header, exact filename and/or correct Copyright year.
 *
 *     Revision 1.4  2011/03/07 14:24:17  gaurav
 *     Modify to remove ENABLE_MULTIMASTER_FONTS macro definition so not have default support of MM font.
 *
 *     Revision 1.3  2010/08/31 16:08:05  sflynn
 *     Modified to support Type 1 Multiple Master fonts
 *
 *     Revision 1.2  2008/03/21 19:41:49  sflynn
 *     Added compile conditional USE_SEAT_BELTS.
 *
 *     Revision 1.1  2008/03/03 15:23:46  sflynn
 *     New include file for released demo programs.
 *
 *     Revision 1.1  2006/05/24 18:14:18  sflynn
 *     New include file for user specific compile conditionals
 *
 *                                                                            *
 ******************************************************************************/

