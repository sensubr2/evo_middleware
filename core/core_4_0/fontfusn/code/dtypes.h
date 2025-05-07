/*
 * Dtypes.h
 * Font Fusion Copyright (c) 1989-2002 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Sampo Kaasila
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

#ifndef __T2K_DTYPES__
#define __T2K_DTYPES__

typedef long int32;
typedef unsigned long uint32;
typedef short int16;
typedef unsigned short uint16;
typedef unsigned char uint8;
typedef signed char int8;

typedef long F26Dot6;
typedef long F16Dot16;

typedef long Fract;
typedef long Fixed;


#define ONE16Dot16 0x10000


#ifndef false
#define false 0
#endif



#ifndef true
#define true 1
#endif

typedef void *(*FF_GetCacheMemoryPtr)( void *theCache, uint32 length );


#endif /* _T2K_DTYPES__ */


/*********************** R E V I S I O N   H I S T O R Y **********************
 *  
 *     $Header:   P:/core_3_0/FontFusn/Code/DTYPES.H_v   1.3   Aug 06 2002 11:54:56   POWERC  $
 *                                                                           *
 *     $Log:   P:/core_3_0/FontFusn/Code/DTYPES.H_v  $
 * 
 *    Rev 1.3   Aug 06 2002 11:54:56   POWERC
 * CQ11100
 * FontFusion version 2.3 update.
 *     Revision 1.5  2002/03/06 21:29:38  Reggers
 *     Updated copyright header
 *     Revision 1.4  2002/03/06 17:56:20  Reggers
 *     Made all atomic data types typedefs instead of #defines
 *     Revision 1.3  1999/09/30 15:11:09  jfatal
 *     Added correct Copyright notice.
 *     Revision 1.2  1999/05/17 15:56:38  reggers
 *     Inital Revision
 *                                                                           *
******************************************************************************/
