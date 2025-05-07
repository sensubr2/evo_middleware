/*
	$Header: /home/archive/FontFusion/FontFusion/core/t1.c,v 1.32 2012/01/19 21:11:59 sflynn Exp $

 * t1.c
 * Font Fusion Copyright (c) 1989-2012 all rights reserved by Bitstream Inc.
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


#ifndef FF_FFCONFIG_HEADER
#include "config.h"
#else
#include FF_FFCONFIG_HEADER
#endif 

#include FF_SYSHEAD_HEADER
#include FF_DTYPES_HEADER
#include FF_TSIMEM_HEADER
#include FF_T2KSTRM_HEADER
#include FF_GLYPH_HEADER
#include FF_TRUETYPE_HEADER
#include FF_T1_HEADER
#include FF_T1ORDER_HEADER
#include FF_UTIL_HEADER

#ifdef ENABLE_MULTIMASTER_FONTS
#include FF_MM_HEADER
#endif 


#ifdef T1_OR_T2_IS_ENABLED


#ifndef FF_DEBUG
#define FF_DEBUG  0
#endif

#if FF_DEBUG
static const int debugOn = 1;
#else
static const int debugOn = 0;
#endif



#define LOG_CMD( s, d )


#if defined(ENABLE_T1) || defined(ENABLE_CFF)
static int16 GetGlyphYMax( GlyphClass *glyph )
{
	register int i;
	register int32 limit	= glyph->pointCount;
	register int16 *ooy		= glyph->ooy;
	register int16 ymax		= ooy[0];

	for ( i = 1; i < limit; i++ ) {
		if ( ooy[i] > ymax ) {
			ymax = ooy[i];
		}
	}
	return ymax; 
}
#endif

#if defined(ENABLE_T1) || defined(ENABLE_CFF)
static int16 GetGlyphYMin( GlyphClass *glyph )
{
	register int i;
	register int32 limit	= glyph->pointCount;
	register int16 *ooy		= glyph->ooy;
	register int16 ymin		= ooy[0];

	for ( i = 1; i < limit; i++ ) {
		if ( ooy[i] < ymin ) {
			ymin = ooy[i];
		}
	}
	return ymin; 
}
#endif

#ifdef ENABLE_CFF
static int16 GetGlyphXMin( GlyphClass *glyph )
{
	register int i;
	register int32 limit	= glyph->pointCount;
	register int16 *oox		= glyph->oox;
	register int16 xmin		= oox[0];

	for ( i = 1; i < limit; i++ ) {
		if ( oox[i] < xmin ) {
			xmin = oox[i];
		}
	}
	return xmin; 
}
#endif

#if defined(ENABLE_T1) || defined(ENABLE_CFF)
static void FlipContourDirection(GlyphClass *glyph)
{
	int		ctr, j;
	int16	*oox		= glyph->oox;
	int16	*ooy		= glyph->ooy;
	uint8	*onCurve	= glyph->onCurve;

	for ( ctr = 0; ctr < glyph->contourCount; ctr++ ) {
		int16 flips, start, end;

		start	= glyph->sp[ctr];
		end		= glyph->ep[ctr];

		flips = (int16)((end - start)/2);
		start++;
		for ( j = 0; j < flips; j++ ) {
			int16	tempX, tempY;
			uint8	pointType;
			int16   indexA = (int16)(start + j);
			int16   indexB = (int16)(end   - j);

			tempX				= oox[indexA];
			tempY				= ooy[indexA];
			pointType			= onCurve[indexA];

			oox[indexA]			= oox[indexB];
			ooy[indexA]			= ooy[indexB];
			onCurve[indexA]		= onCurve[indexB];

			oox[indexB]			= tempX;
			ooy[indexB]			= tempY;
			onCurve[indexB]		= pointType;
		}
	}
}
#endif

#if defined(ENABLE_T1) || defined(ENABLE_CFF)
static int16 ATOI( register const uint8 *aData )
{
	register int16 num = 0;
	register uint8 c;

	for (;;) {
		c = *aData;
		if ( !( (c >= '0' && c <= '9') || c == '-' ) ) {
			aData++;
			continue; 
		}
		if ( c == '-' ) aData++;
		break;
	}
	while ((*aData >= '0') && (*aData <= '9')) {
		num *= 10;
		num = (int16)(num + *aData - '0');
		aData++;
	}
	return (int16)(c == '-' ? -num: num); 
}
#endif



#if defined(ENABLE_T1) || defined(ENABLE_CFF)
static F16Dot16 ATOFixed( register uint8 *aData, int32 expAdd )
{
	register int32 inum = 0;
	register int32 num, denom, exponent;
	register uint8 c;
	F16Dot16 result;

	for (;;) {
		c = *aData;
		if ( !( (c >= '0' && c <= '9') || c == '-' || c == '.' ) ) {
			aData++;
			continue; 
		}
		if ( c == '-' ) aData++;
		break;
	}

	while ((*aData >= '0') && (*aData <= '9')) {
		inum *= 10;
		inum = inum + (*aData - '0');
		aData++;
	}

	result = inum << 16;
	if ( *aData == '.' ) {
		aData++;
		for ( num = 0, denom = 1; (*aData >= '0') && (*aData <= '9'); ) {
			if ( denom < 100000000L ) {
				num *= 10; denom *= 10;
				num = num + (*aData - '0');
			}
			aData++;
		}
		exponent = ( *aData == 'E' || *aData == 'e' ) ? ATOI( ++aData ) : 0;
		
		
		exponent += expAdd; 
		for ( ; exponent > 0; exponent-- ) num   *= 10;
		for ( ; exponent < 0; exponent++ ) denom *= 10;
		result += util_FixDiv( (F16Dot16)num, (F16Dot16)denom );
	}
	return (c == '-' ? -result: result); 
}
#endif


#endif 

#ifdef ENABLE_T1

#ifdef ENABLE_MAC_T1

#include "AvailabilityMacros.h"
#ifndef MAC_OS_X_VERSION_10_0
#include <resources.h>
#else
#include "CoreServices/CoreServices.h"
#endif 
#endif 



static int    T1stringsAreEqual( void *privptr, uint8 *str, uint16 n);
static uint8 *GetNthNameFromEncodingVector( T1Class *t, int n );
static void BuildCMAP( T1Class *t );



static const uint16 c1 = 52845;
static const uint16 c2 = 22719;
#endif 

#if defined (ENABLE_T1) || defined(ENABLE_BDF)
typedef struct {
	uint16	appleCode;		
	uint16	adobeCode;		
	uint16	ISOCode;		
	uint16	appleIndex;
	uint16	adobeIndex;		
	uint8	*name;
} sfnt_CharToName;

#define MISSING_APPLE_CODE		((uint16)0xffff)
#define MISSING_APPLE_INDEX		((uint16)0x0)
#define MISSING_ADOBE_CODE		((uint16)0xffff)
#define MISSING_ADOBE_INDEX		((uint16)0xffff)
#define MISSING_ISO_CODE		((uint16)0xffff)

#define MISSING_11				((uint16)-11)




static const sfnt_CharToName sfnt_CharToNameTable[] = {
{	0x00,
	0x00,
	0x00,
	0x00,
	MISSING_ADOBE_INDEX,
	(uint8*)".notdef" },
{	0x01,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".SOH" },
{	0x02,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".STX" },
{	0x03,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".ETX" },
{	0x04,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".EOT" },
{	0x05,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".ENQ" },
{	0x06,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".ACK" },
{	0x07,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".BEL" },
{	0x08,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".BS" },
{	0x09,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".HT" },
{	0x0a,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".LF" },
{	0x0b,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".VT" },
{	0x0c,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".FF" },
{	0x0d,
	0x0d,
	MISSING_ISO_CODE,
	0x02,
	MISSING_ADOBE_INDEX,
	(uint8*)"CR" },					
{	0x0e,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".SO" },
{	0x0f,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".SI" },
{	0x10,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".DLE" },
{	0x11,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".DC1" },
{	0x12,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".DC2" },
{	0x13,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".DC3" },
{	0x14,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".DC4" },
{	0x15,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".NAK" },
{	0x16,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".SYN" },
{	0x17,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".ETB" },
{	0x18,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".CAN" },
{	0x19,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".EM" },
{	0x1a,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".SUB" },
{	0x1b,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".ESC" },
{	0x1c,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".FS" },
{	0x1d,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0x01,
	MISSING_ADOBE_INDEX,
	(uint8*)".ULL" },				
{	0x1e,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".RS" },
{	0x1f,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".US" },
{	0x20,
	0x20,
	0x20,
	0x03,
	kspace,
	(uint8*)"space" },
{	0x21,
	0x21,
	0x21,
	0x04,
	kexclam,
	(uint8*)"exclam" },
{	0x22,
	0x22,
	0x22,
	0x05,
	kquotedbl,
	(uint8*)"quotedbl" },
{	0x23,
	0x23,
	0x23,
	0x06,
	knumbersign,
	(uint8*)"numbersign" },
{	0x24,
	0x24,
	0x24,
	0x07,
	kdollar,
	(uint8*)"dollar" },
{	0x25,
	0x25,
	0x25,
	0x08,
	kpercent,
	(uint8*)"percent" },
{	0x26,
	0x26,
	0x26,
	0x09,
	kampersand,
	(uint8*)"ampersand" },
{	0x27,
	0xa9,
	MISSING_ISO_CODE,
	0x0a,
	kquotesingle,
	(uint8*)"quotesingle" },
{	0x28,
	0x28,
	0x28,
	0x0b,
	kparenleft,
	(uint8*)"parenleft" },
{	0x29,
	0x29,
	0x29,
	0x0c,
	kparenright,
	(uint8*)"parenright" },
{	0x2a,
	0x2a,
	0x2a,
	0x0d,
	kasterisk,
	(uint8*)"asterisk" },
{	0x2b,
	0x2b,
	0x2b,
	0x0e,
	kplus,
	(uint8*)"plus" },
{	0x2c,
	0x2c,
	0x2c,
	0x0f,
	kcomma,
	(uint8*)"comma" },
{	0x2d,
	0x2d,
	0xad,
	0x10,
	khyphen,
	(uint8*)"hyphen" },
{	0x2e,
	0x2e,
	0x2e,
	0x11,
	kperiod,
	(uint8*)"period" },
{	0x2f,
	0x2f,
	0x2f,
	0x12,
	kslash,
	(uint8*)"slash" },
{	0x30,
	0x30,
	0x30,
	0x13,
	kzero,
	(uint8*)"zero" },
{	0x31,
	0x31,
	0x31,
	0x14,
	kone,
	(uint8*)"one" },
{	0x32,
	0x32,
	0x32,
	0x15,
	ktwo,
	(uint8*)"two" },
{	0x33,
	0x33,
	0x33,
	0x16,
	kthree,
	(uint8*)"three" },
{	0x34,
	0x34,
	0x34,
	0x17,
	kfour,
	(uint8*)"four" },
{	0x35,
	0x35,
	0x35,
	0x18,
	kfive,
	(uint8*)"five" },
{	0x36,
	0x36,
	0x36,
	0x19,
	ksix,
	(uint8*)"six" },
{	0x37,
	0x37,
	0x37,
	0x1a,
	kseven,
	(uint8*)"seven" },
{	0x38,
	0x38,
	0x38,
	0x1b,
	keight,
	(uint8*)"eight" },
{	0x39,
	0x39,
	0x39,
	0x1c,
	knine,
	(uint8*)"nine" },
{	0x3a,
	0x3a,
	0x3a,
	0x1d,
	kcolon,
	(uint8*)"colon" },
{	0x3b,
	0x3b,
	0x3b,
	0x1e,
	ksemicolon,
	(uint8*)"semicolon" },
{	0x3c,
	0x3c,
	0x3c,
	0x1f,
	kless,
	(uint8*)"less" },
{	0x3d,
	0x3d,
	0x3d,
	0x20,
	kequal,
	(uint8*)"equal" },
{	0x3e,
	0x3e,
	0x3e,
	0x21,
	kgreater,
	(uint8*)"greater" },
{	0x3f,
	0x3f,
	0x3f,
	0x22,
	kquestion,
	(uint8*)"question" },
{	0x40,
	0x40,
	0x40,
	0x23,
	kat,
	(uint8*)"at" },
{	0x41,
	0x41,
	0x41,
	0x24,
	kA,
	(uint8*)"A" },
{	0x42,
	0x42,
	0x42,
	0x25,
	kB,
	(uint8*)"B" },
{	0x43,
	0x43,
	0x43,
	0x26,
	kC,
	(uint8*)"C" },
{	0x44,
	0x44,
	0x44,
	0x27,
	kD,
	(uint8*)"D" },
{	0x45,
	0x45,
	0x45,
	0x28,
	kE,
	(uint8*)"E" },
{	0x46,
	0x46,
	0x46,
	0x29,
	kF,
	(uint8*)"F" },
{	0x47,
	0x47,
	0x47,
	0x2a,
	kG,
	(uint8*)"G" },
{	0x48,
	0x48,
	0x48,
	0x2b,
	kH,
	(uint8*)"H" },
{	0x49,
	0x49,
	0x49,
	0x2c,
	kI,
	(uint8*)"I" },
{	0x4a,
	0x4a,
	0x4a,
	0x2d,
	kJ,
	(uint8*)"J" },
{	0x4b,
	0x4b,
	0x4b,
	0x2e,
	kK,
	(uint8*)"K" },
{	0x4c,
	0x4c,
	0x4c,
	0x2f,
	kL,
	(uint8*)"L" },
{	0x4d,
	0x4d,
	0x4d,
	0x30,
	kM,
	(uint8*)"M" },
{	0x4e,
	0x4e,
	0x4e,
	0x31,
	kN,
	(uint8*)"N" },
{	0x4f,
	0x4f,
	0x4f,
	0x32,
	kO,
	(uint8*)"O" },
{	0x50,
	0x50,
	0x50,
	0x33,
	kP,
	(uint8*)"P" },
{	0x51,
	0x51,
	0x51,
	0x34,
	kQ,
	(uint8*)"Q" },
{	0x52,
	0x52,
	0x52,
	0x35,
	kR,
	(uint8*)"R" },
{	0x53,
	0x53,
	0x53,
	0x36,
	kS,
	(uint8*)"S" },
{	0x54,
	0x54,
	0x54,
	0x37,
	kT,
	(uint8*)"T" },
{	0x55,
	0x55,
	0x55,
	0x38,
	kU,
	(uint8*)"U" },
{	0x56,
	0x56,
	0x56,
	0x39,
	kV,
	(uint8*)"V" },
{	0x57,
	0x57,
	0x57,
	0x3a,
	kW,
	(uint8*)"W" },
{	0x58,
	0x58,
	0x58,
	0x3b,
	kX,
	(uint8*)"X" },
{	0x59,
	0x59,
	0x59,
	0x3c,
	kY,
	(uint8*)"Y" },
{	0x5a,
	0x5a,
	0x5a,
	0x3d,
	kZ,
	(uint8*)"Z" },
{	0x5b,
	0x5b,
	0x5b,
	0x3e,
	kbracketleft,
	(uint8*)"bracketleft" },
{	0x5c,
	0x5c,
	0x5c,
	0x3f,
	kbackslash,
	(uint8*)"backslash" },
{	0x5d,
	0x5d,
	0x5d,
	0x40,
	kbracketright,
	(uint8*)"bracketright" },
{	0x5e,
	0x5e,
	0x5e,
	0x41,
	kasciicircum,
	(uint8*)"asciicircum" },
{	0x5f,
	0x5f,
	0x5f,
	0x42,
	kunderscore,
	(uint8*)"underscore" },
{	0x60,
	0xc1,
	0x91,
	0x43,
	kgrave,
	(uint8*)"grave" },
{	0x61,
	0x61,
	0x61,
	0x44,
	ka,
	(uint8*)"a" },
{	0x62,
	0x62,
	0x62,
	0x45,
	kb,
	(uint8*)"b" },
{	0x63,
	0x63,
	0x63,
	0x46,
	kc,
	(uint8*)"c" },
{	0x64,
	0x64,
	0x64,
	0x47,
	kd,
	(uint8*)"d" },
{	0x65,
	0x65,
	0x65,
	0x48,
	ke,
	(uint8*)"e" },
{	0x66,
	0x66,
	0x66,
	0x49,
	kf,
	(uint8*)"f" },
{	0x67,
	0x67,
	0x67,
	0x4a,
	kg,
	(uint8*)"g" },
{	0x68,
	0x68,
	0x68,
	0x4b,
	kh,
	(uint8*)"h" },
{	0x69,
	0x69,
	0x69,
	0x4c,
	ki,
	(uint8*)"i" },
{	0x6a,
	0x6a,
	0x6a,
	0x4d,
	kj,
	(uint8*)"j" },
{	0x6b,
	0x6b,
	0x6b,
	0x4e,
	kk,
	(uint8*)"k" },
{	0x6c,
	0x6c,
	0x6c,
	0x4f,
	kl,
	(uint8*)"l" },
{	0x6d,
	0x6d,
	0x6d,
	0x50,
	km,
	(uint8*)"m" },
{	0x6e,
	0x6e,
	0x6e,
	0x51,
	kn,
	(uint8*)"n" },
{	0x6f,
	0x6f,
	0x6f,
	0x52,
	ko,
	(uint8*)"o" },
{	0x70,
	0x70,
	0x70,
	0x53,
	kp,
	(uint8*)"p" },
{	0x71,
	0x71,
	0x71,
	0x54,
	kq,
	(uint8*)"q" },
{	0x72,
	0x72,
	0x72,
	0x55,
	kr,
	(uint8*)"r" },
{	0x73,
	0x73,
	0x73,
	0x56,
	ks,
	(uint8*)"s" },
{	0x74,
	0x74,
	0x74,
	0x57,
	kt,
	(uint8*)"t" },
{	0x75,
	0x75,
	0x75,
	0x58,
	ku,
	(uint8*)"u" },
{	0x76,
	0x76,
	0x76,
	0x59,
	kv,
	(uint8*)"v" },
{	0x77,
	0x77,
	0x77,
	0x5a,
	kw,
	(uint8*)"w" },
{	0x78,
	0x78,
	0x78,
	0x5b,
	kx,
	(uint8*)"x" },
{	0x79,
	0x79,
	0x79,
	0x5c,
	ky,
	(uint8*)"y" },
{	0x7a,
	0x7a,
	0x7a,
	0x5d,
	kz,
	(uint8*)"z" },
{	0x7b,
	0x7b,
	0x7b,
	0x5e,
	kbraceleft,
	(uint8*)"braceleft" },
{	0x7c,
	0x7c,
	0x7c,
	0x5f,
	kbar,
	(uint8*)"bar" },
{	0x7d,
	0x7d,
	0x7d,
	0x60,
	kbraceright,
	(uint8*)"braceright" },
{	0x7e,
	0x7e,
	0x7e,
	0x61,
	kasciitilde,
	(uint8*)"asciitilde" },			
{	0x7f,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	MISSING_APPLE_INDEX,
	MISSING_ADOBE_INDEX,
	(uint8*)".DEL" },
{	0x80,
	MISSING_ADOBE_CODE,
	0xc4,
	0x62,
	kAdieresis,
	(uint8*)"Adieresis" },
{	0x81,
	MISSING_ADOBE_CODE,
	0xc5,
	0x63,
	kAring,
	(uint8*)"Aring" },
{	0x82,
	MISSING_ADOBE_CODE,
	0xc7,
	0x64,
	kCcedilla,
	(uint8*)"Ccedilla" },
{	0x83,
	MISSING_ADOBE_CODE,
	0xc9,
	0x65,
	kEacute,
	(uint8*)"Eacute" },
{	0x84,
	MISSING_ADOBE_CODE,
	0xd1,
	0x66,
	kNtilde,
	(uint8*)"Ntilde" },
{	0x85,
	MISSING_ADOBE_CODE,
	0xd6,
	0x67,
	kOdieresis,
	(uint8*)"Odieresis" },
{	0x86,
	MISSING_ADOBE_CODE,
	0xdc,
	0x68,
	kUdieresis,
	(uint8*)"Udieresis" },
{	0x87,
	MISSING_ADOBE_CODE,
	0xe1,
	0x69,
	kaacute,
	(uint8*)"aacute" },
{	0x88,
	MISSING_ADOBE_CODE,
	0xe0,
	0x6a,
	kagrave,
	(uint8*)"agrave" },
{	0x89,
	MISSING_ADOBE_CODE,
	0xe2,
	0x6b,
	kacircumflex,
	(uint8*)"acircumflex" },
{	0x8a,
	MISSING_ADOBE_CODE,
	0xe4,
	0x6c,
	kadieresis,
	(uint8*)"adieresis" },
{	0x8b,
	MISSING_ADOBE_CODE,
	0xe3,
	0x6d,
	katilde,
	(uint8*)"atilde" },
{	0x8c,
	MISSING_ADOBE_CODE,
	0xe5,
	0x6e,
	karing,
	(uint8*)"aring" },
{	0x8d,
	MISSING_ADOBE_CODE,
	0xe7,
	0x6f,
	kccedilla,
	(uint8*)"ccedilla" },
{	0x8e,
	MISSING_ADOBE_CODE,
	0xe9,
	0x70,
	keacute,
	(uint8*)"eacute" },
{	0x8f,
	MISSING_ADOBE_CODE,
	0xe8,
	0x71,
	kegrave,
	(uint8*)"egrave" },
{	0x90,
	MISSING_ADOBE_CODE,
	0xea,
	0x72,
	kecircumflex,
	(uint8*)"ecircumflex" },
{	0x91,
	MISSING_ADOBE_CODE,
	0xeb,
	0x73,
	kedieresis,
	(uint8*)"edieresis" },
{	0x92,
	MISSING_ADOBE_CODE,
	0xed,
	0x74,
	kiacute,
	(uint8*)"iacute" },
{	0x93,
	MISSING_ADOBE_CODE,
	0xec,
	0x75,
	kigrave,
	(uint8*)"igrave" },
{	0x94,
	MISSING_ADOBE_CODE,
	0xee,
	0x76,
	kicircumflex,
	(uint8*)"icircumflex" },
{	0x95,
	MISSING_ADOBE_CODE,
	0xef,
	0x77,
	kidieresis,
	(uint8*)"idieresis" },
{	0x96,
	MISSING_ADOBE_CODE,
	0xf1,
	0x78,
	kntilde,
	(uint8*)"ntilde" },
{	0x97,
	MISSING_ADOBE_CODE,
	0xf3,
	0x79,
	koacute,
	(uint8*)"oacute" },
{	0x98,
	MISSING_ADOBE_CODE,
	0xf2,
	0x7a,
	kograve,
	(uint8*)"ograve" },
{	0x99,
	MISSING_ADOBE_CODE,
	0xf4,
	0x7b,
	kocircumflex,
	(uint8*)"ocircumflex" },
{	0x9a,
	MISSING_ADOBE_CODE,
	0xf6,
	0x7c,
	kodieresis,
	(uint8*)"odieresis" },
{	0x9b,
	MISSING_ADOBE_CODE,
	0xf5,
	0x7d,
	kotilde,
	(uint8*)"otilde" },
{	0x9c,
	MISSING_ADOBE_CODE,
	0xfa,
	0x7e,
	kuacute,
	(uint8*)"uacute" },
{	0x9d,
	MISSING_ADOBE_CODE,
	0xf9,
	0x7f,
	kugrave,
	(uint8*)"ugrave" },
{	0x9e,
	MISSING_ADOBE_CODE,
	0xfb,
	0x80,
	kucircumflex,
	(uint8*)"ucircumflex" },
{	0x9f,
	MISSING_ADOBE_CODE,
	0xfc,
	0x81,
	kudieresis,
	(uint8*)"udieresis" },
{	0xa0,
	0xb2,
	MISSING_ISO_CODE,
	0x82,
	kdagger,
	(uint8*)"dagger" },
{	0xa1,
	MISSING_ADOBE_CODE,
	0xb0,
	0x83,
	kdegree,
	(uint8*)"degree" },
{	0xa2,
	0xa2,
	0xa2,
	0x84,
	kcent,
	(uint8*)"cent" },
{	0xa3,
	0xa3,
	0xa3,
	0x85,
	ksterling,
	(uint8*)"sterling" },
{	0xa4,
	0xa7,
	0xa7,
	0x86,
	ksection,
	(uint8*)"section" },
{	0xa5,
	0xb7,
	MISSING_ISO_CODE,
	0x87,
	kbullet,
	(uint8*)"bullet" },
{	0xa6,
	0xb6,
	0xb6,
	0x88,
	kparagraph,
	(uint8*)"paragraph" },
{	0xa7,
	0xfb,
	0xdf,
	0x89,
	kgermandbls,
	(uint8*)"germandbls" },
{	0xa8,
	MISSING_ADOBE_CODE,
	0xae,
	0x8a,
	kregistered,
	(uint8*)"registered" },
{	0xa9,
	MISSING_ADOBE_CODE,
	0xa9,
	0x8b,
	kcopyright,
	(uint8*)"copyright" },
{	0xaa,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0x8c,
	ktrademark,
	(uint8*)"trademark" },
{	0xab,
	0xc2,
	0xb4,
	0x8d,
	kacute,
	(uint8*)"acute" },
{	0xac,
	0xc8,
	0xa8,
	0x8e,
	kdieresis,
	(uint8*)"dieresis" },
{	0xad,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0x8f,
	MISSING_ADOBE_INDEX,
	(uint8*)"notequal" },
{	0xae,
	0xe1,
	0xc6,
	0x90,
	kAE,
	(uint8*)"AE" },
{	0xaf,
	0xe9,
	0xd8,
	0x91,
	kOslash,
	(uint8*)"Oslash" },
{	0xb0,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0x92,
	MISSING_ADOBE_INDEX,
	(uint8*)"infinity" },
{	0xb1,
	MISSING_ADOBE_CODE,
	0xb1,
	0x93,
	kplusminus,
	(uint8*)"plusminus" },
{	0xb2,
	MISSING_11,
	MISSING_ISO_CODE,
	0x94,
	klessequal,
	(uint8*)"lessequal" },
{	0xb3,
	MISSING_11,
	MISSING_ISO_CODE,
	0x95,
	kgreaterequal,
	(uint8*)"greaterequal" },
{	0xb4,
	0xa5,
	0xa5,
	0x96,
	kyen,
	(uint8*)"yen" },
{	0xb5,
	MISSING_11,
	0xb5,
	0x97,
	kmu,
	(uint8*)"mu" },
{	0xb6,
	MISSING_11,
	MISSING_ISO_CODE,
	0x98,
	MISSING_ADOBE_INDEX,
	(uint8*)"partialdiff" },	
{	0xb7,
	MISSING_11,
	MISSING_ISO_CODE,
	0x99,
	MISSING_ADOBE_INDEX,
	(uint8*)"summation" },
{	0xb8,
	MISSING_11,
	MISSING_ISO_CODE,
	0x9a,
	MISSING_ADOBE_INDEX,
	(uint8*)"product" },
{	0xb9,
	MISSING_11,
	MISSING_ISO_CODE,
	0x9b,
	MISSING_ADOBE_INDEX,
	(uint8*)"pi" },
{	0xba,
	MISSING_11,
	MISSING_ISO_CODE,
	0x9c,
	MISSING_ADOBE_INDEX,
	(uint8*)"integral" },
{	0xbb,
	0xe3,
	0xaa,
	0x9d,
	kordfeminine,
	(uint8*)"ordfeminine" },
{	0xbc,
	0xeb,
	0xba,
	0x9e,
	kordmasculine,
	(uint8*)"ordmasculine" },
{	0xbd,
	MISSING_11,
	MISSING_ISO_CODE,
	0x9f,
	MISSING_ADOBE_INDEX,
	(uint8*)"Omega" },				
{	0xbe,
	0xf1,
	0xe6,
	0xa0,
	kae,
	(uint8*)"ae" },
{	0xbf,
	0xf9,
	0xf8,
	0xa1,
	koslash,
	(uint8*)"oslash" },
{	0xc0,
	0xbf,
	0xbf,
	0xa2,
	kquestiondown,
	(uint8*)"questiondown" },
{	0xc1,
	0xa1,
	0xa1,
	0xa3,
	kexclamdown,
	(uint8*)"exclamdown" },
{	0xc2,
	MISSING_ADOBE_CODE,
	0xac,
	0xa4,
	klogicalnot,
	(uint8*)"logicalnot" },
{	0xc3,
	MISSING_11,
	MISSING_ISO_CODE,
	0xa5,
	MISSING_ADOBE_INDEX,
	(uint8*)"radical" },
{	0xc4,
	0xa6,
	MISSING_ISO_CODE,
	0xa6,
	kflorin,
	(uint8*)"florin" },
{	0xc5,
	MISSING_11,
	MISSING_ISO_CODE,
	0xa7,
	MISSING_ADOBE_INDEX,
	(uint8*)"approxequal" },
{	0xc6,
	MISSING_11,
	MISSING_ISO_CODE,
	0xa8,
	kdelta,
	(uint8*)"Delta" },			
{	0xc7,
	0xab,
	0xab,
	0xa9,
	kguillemotleft,
	(uint8*)"guillemotleft" },
{	0xc8,
	0xbb,
	0xbb,
	0xaa,
	kguillemotright,
	(uint8*)"guillemotright" },
{	0xc9,
	0xbc,
	MISSING_ISO_CODE,
	0xab,
	kellipsis,
	(uint8*)"ellipsis" },
{	0xca,
	MISSING_11,
	0xa0,
	0xac,
	MISSING_ADOBE_INDEX,
	(uint8*)"nbspace" }, 
{	0xcb,
	MISSING_ADOBE_CODE,
	0xc0,
	0xad,
	kAgrave,
	(uint8*)"Agrave" },
{	0xcc,
	MISSING_ADOBE_CODE,
	0xc3,
	0xae,
	kAtilde,
	(uint8*)"Atilde" },
{	0xcd,
	MISSING_ADOBE_CODE,
	0xd5,
	0xaf,
	kOtilde,
	(uint8*)"Otilde" },
{	0xce,
	0xea,
	MISSING_ISO_CODE,
	0xb0,
	kOE,
	(uint8*)"OE" },
{	0xcf,
	0xfa,
	MISSING_ISO_CODE,
	0xb1,
	koe,
	(uint8*)"oe" },
{	0xd0,
	0xb1,
	MISSING_ISO_CODE,
	0xb2,
	kendash,
	(uint8*)"endash" },
{	0xd1,
	0xd0,
	MISSING_ISO_CODE,
	0xb3,
	kemdash,
	(uint8*)"emdash" },
{	0xd2,
	0xaa,
	MISSING_ISO_CODE,
	0xb4,
	kquotedblleft,
	(uint8*)"quotedblleft" },
{	0xd3,
	0xba,
	MISSING_ISO_CODE,
	0xb5,
	kquotedblright,
	(uint8*)"quotedblright" },
{	0xd4,
	0x60,
	0x60,
	0xb6,
	kquoteleft,
	(uint8*)"quoteleft" },
{	0xd5,
	0x27,
	0x27,
	0xb7,
	kquoteright,
	(uint8*)"quoteright" },
{	0xd6,
	MISSING_ADOBE_CODE,
	0xf7,
	0xb8,
	kdivide,
	(uint8*)"divide" },
{	0xd7,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0xb9,
	MISSING_ADOBE_INDEX,
	(uint8*)"lozenge" },
{	0xd8,
	MISSING_ADOBE_CODE,
	0xff,
	0xba,
	kydieresis,
	(uint8*)"ydieresis" },
{	0xd9,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0xbb,
	kYdieresis,
	(uint8*)"Ydieresis" },
{	0xda,
	0xa4,
	MISSING_ISO_CODE,
	0xbc,
	kfraction,
	(uint8*)"fraction" },
{	0xdb,
	0xa8,
	0xa4,
	0xbd,
	kcurrency,
	(uint8*)"currency" },
{	0xdc,
	0xac,
	MISSING_ISO_CODE,
	0xbe,
	kguilsinglleft,
	(uint8*)"guilsinglleft" },
{	0xdd,
	0xad,
	MISSING_ISO_CODE,
	0xbf,
	kguilsinglright,
	(uint8*)"guilsinglright" },
{	0xde,
	0xae,
	MISSING_ISO_CODE,
	0xc0,
	kfi,
	(uint8*)"fi" },
{	0xdf,
	0xaf,
	MISSING_ISO_CODE,
	0xc1,
	kfl,
	(uint8*)"fl" },
{	0xe0,
	0xb3,
	MISSING_ISO_CODE,
	0xc2,
	kdaggerdbl,
	(uint8*)"daggerdbl" },
{	0xe1,
	0xb4,
	0xb7,
	0xc3,
	kperiodcentered,
	(uint8*)"periodcentered" },
{	0xe2,
	0xb8,
	MISSING_ISO_CODE,
	0xc4,
	kquotesinglbase,
	(uint8*)"quotesinglbase" },
{	0xe3,
	0xb9,
	MISSING_ISO_CODE,
	0xc5,
	kquotedblbase,
	(uint8*)"quotedblbase" },
{	0xe4,
	0xbd,
	MISSING_ISO_CODE,
	0xc6,
	kperthousand,
	(uint8*)"perthousand" },
{	0xe5,
	MISSING_ADOBE_CODE,
	0xc2,
	0xc7,
	kAcircumflex,
	(uint8*)"Acircumflex" },
{	0xe6,
	MISSING_ADOBE_CODE,
	0xca,
	0xc8,
	kEcircumflex,
	(uint8*)"Ecircumflex" },
{	0xe7,
	MISSING_ADOBE_CODE,
	0xc1,
	0xc9,
	kAacute,
	(uint8*)"Aacute" },
{	0xe8,
	MISSING_ADOBE_CODE,
	0xcb,
	0xca,
	kEdieresis,
	(uint8*)"Edieresis" },
{	0xe9,
	MISSING_ADOBE_CODE,
	0xc8,
	0xcb,
	kEgrave,
	(uint8*)"Egrave" },
{	0xea,
	MISSING_ADOBE_CODE,
	0xcd,
	0xcc,
	kIacute,
	(uint8*)"Iacute" },
{	0xeb,
	MISSING_ADOBE_CODE,
	0xce,
	0xcd,
	kIcircumflex,
	(uint8*)"Icircumflex" },
{	0xec,
	MISSING_ADOBE_CODE,
	0xcf,
	0xce,
	kIdieresis,
	(uint8*)"Idieresis" },
{	0xed,
	MISSING_ADOBE_CODE,
	0xcc,
	0xcf,
	kIgrave,
	(uint8*)"Igrave" },
{	0xee,
	MISSING_ADOBE_CODE,
	0xd3,
	0xd0,
	kOacute,
	(uint8*)"Oacute" },
{	0xef,
	MISSING_ADOBE_CODE,
	0xd4,
	0xd1,
	kOcircumflex,
	(uint8*)"Ocircumflex" },
{	0xf0,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0xd2,
	MISSING_ADOBE_INDEX,
	(uint8*)"apple" },
{	0xf1,
	MISSING_ADOBE_CODE,
	0xd2,
	0xd3,
	kOgrave,
	(uint8*)"Ograve" },
{	0xf2,
	MISSING_ADOBE_CODE,
	0xda,
	0xd4,
	kUacute,
	(uint8*)"Uacute" },
{	0xf3,
	MISSING_ADOBE_CODE,
	0xdb,
	0xd5,
	kUcircumflex,
	(uint8*)"Ucircumflex" },
{	0xf4,
	MISSING_ADOBE_CODE,
	0xd9,
	0xd6,
	kUgrave,
	(uint8*)"Ugrave" },
{	0xf5,
	0xf5,
	0x90,
	0xd7,
	kdotlessi,
	(uint8*)"dotlessi" },				
{	0xf6,
	0xc3,
	0x93,
	0xd8,
	kcircumflex,
	(uint8*)"circumflex" },				
{	0xf7,
	0xc4,
	0x94,
	0xd9,
	ktilde,
	(uint8*)"tilde" },					
{	0xf8,
	0xc5,
	0xaf,
	0xda,
	kmacron,
	(uint8*)"macron" },
{	0xf9,
	0xc6,
	0x96,
	0xdb,
	kbreve,
	(uint8*)"breve" },
{	0xfa,
	0xc7,
	0x97,
	0xdc,
	kdotaccent,
	(uint8*)"dotaccent" },
{	0xfb,
	0xca,
	0x9a,
	0xdd,
	kring,
	(uint8*)"ring" },
{	0xfc,
	0xcb,
	0xb8,
	0xde,
	kcedilla,
	(uint8*)"cedilla" },			
{	0xfd,
	0xcd,
	0x9d,
	0xdf,
	khungarumlaut,
	(uint8*)"hungarumlaut" },
{	0xfe,
	0xce,
	0x9e,
	0xe0,
	kogonek,
	(uint8*)"ogonek" },
{	0xff,
	0xcf,
	0x9f,
	0xe1,
	kcaron,
	(uint8*)"caron" },
{	MISSING_APPLE_CODE,
	0xe8,
	MISSING_ISO_CODE,
	0xe2,
	kLslash,
	(uint8*)"Lslash" },
{	MISSING_APPLE_CODE,
	0xf8,
	MISSING_ISO_CODE,
	0xe3,
	klslash,
	(uint8*)"lslash" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0xe4,
	kScaron,
	(uint8*)"Scaron" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0xe5,
	kscaron,
	(uint8*)"scaron" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0xe6,
	kZcaron,
	(uint8*)"Zcaron" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0xe7,
	kzcaron,
	(uint8*)"zcaron" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	0xa6,
	0xe8,
	kbrokenbar,
	(uint8*)"brokenbar" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	0xd0,
	0xe9,
	kEth,
	(uint8*)"Eth" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	0xf0,
	0xea,
	keth,
	(uint8*)"eth" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	0xdd,
	0xeb,
	kYacute,
	(uint8*)"Yacute" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	0xfd,
	0xec,
	kyacute,
	(uint8*)"yacute" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	0xde,
	0xed,
	kThorn,
	(uint8*)"Thorn" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	0xfe,
	0xee,
	kthorn,
	(uint8*)"thorn" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	0x2d,
	0xef,
	kminus,
	(uint8*)"minus" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	0xd7,
	0xf0,
	kmultiply,
	(uint8*)"multiply" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	0xb9,
	0xf1,
	konesuperior,
	(uint8*)"onesuperior" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	0xb2,
	0xf2,
	ktwosuperior,
	(uint8*)"twosuperior" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	0xb3,
	0xf3,
	kthreesuperior,
	(uint8*)"threesuperior" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	0xbd,
	0xf4,
	konehalf,
	(uint8*)"onehalf" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	0xbc,
	0xf5,
	konequarter,
	(uint8*)"onequarter" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	0xbe,
	0xf6,
	kthreequarters,
	(uint8*)"threequarters" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0xf7,
	kfranc,
	(uint8*)"franc" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0xf8,
	kGbreve,
	(uint8*)"Gbreve" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0xf9,
	kgbreve,
	(uint8*)"gbreve" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0xfa,
	kIdot,
	(uint8*)"Idot" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0xfb,
	kScedilla,
	(uint8*)"Scedilla" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0xfc,
	kscedilla,
	(uint8*)"scedilla" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0xfd,
	kCacute,
	(uint8*)"Cacute" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0xfe,
	kcacute,
	(uint8*)"cacute" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0xff,
	kCcaron,
	(uint8*)"Ccaron" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0x100,
	kccaron,
	(uint8*)"ccaron" },
{	MISSING_APPLE_CODE,
	MISSING_ADOBE_CODE,
	MISSING_ISO_CODE,
	0x101,
	kdmacron,
	(uint8*)"dmacron" }
};

#define NumAppleCodes	((sizeof(sfnt_CharToNameTable))/(sizeof(sfnt_CharToName)))

#endif 

#ifdef ENABLE_T1
#ifdef ENABLE_MAC_T1
typedef void (*DoFuncPtr)( uint32 *length, Handle hPOST, int8 *pCumulative );

static void ComputeLength( uint32 *length, Handle hPOST, int8 *pCumulative )
{
	UNUSED(pCumulative);
	CLIENT_ASSERT( hPOST != 0L );
	CLIENT_ASSERT( *hPOST != 0L );

	*length += GetHandleSize( hPOST ) - 2;		
}

static void AppendData(uint32 *length, Handle hPOST, int8 *pCumulative)
{
	uint32 start;

	CLIENT_ASSERT( pCumulative != 0L );
	CLIENT_ASSERT( hPOST != 0L );
	CLIENT_ASSERT( *hPOST != 0L );

	start = *length;
	ComputeLength( length, hPOST, 0L );			

	CLIENT_ASSERT((*length - start + 2L) == (uint32)GetHandleSize( hPOST ));

	BlockMove( (*hPOST) + 2L, pCumulative + start, (int32)(*length - start) );
}

static void ForAllEncodedPOSTDo( DoFuncPtr fPtr, uint32 *length, int8 *pCumulative, int16 refNum )
{
	int16	rID;
	Handle	hRsrc;
	int16	curRefNum;

	curRefNum = CurResFile(  ); 
	for (rID = 501; rID < 32767; rID++ ) {
		UseResFile( refNum );
		hRsrc = Get1Resource( 'POST', rID );
		if ( hRsrc != NULL ) {
			int16 postType;

			postType = *((int16*)*hRsrc);
			if ( postType != 0x0300 ) { 
				(*fPtr)( length, hRsrc, pCumulative );
			}
			ReleaseResource( hRsrc );
			if ( postType == 0x0300 )
				break;  
		} else {
			break; 
		}
	}
	UseResFile( curRefNum ); 
}



int8 *ExtractPureT1FromMacPOSTResources( tsiMemObject *mem, int16 refNum, uint32 *length )
{
	int8 *returnData = 0L;

	*length = 0;
	ForAllEncodedPOSTDo( ComputeLength, length, returnData, refNum );
	if ( *length != 0 ) {
		returnData = (int8*)tsi_AllocMem( mem, *length );
		*length = 0L;
		ForAllEncodedPOSTDo( AppendData, length, returnData, refNum );
	}
	return returnData; 
}



#endif 




uint8 *ExtractPureT1FromPCType1( uint8 *src, uint32 *length, int *errCode  )
{
	uint8 *dest, *base;
	uint8  b1, b2;
	uint32 i, segmentLength;

#ifdef USE_SEAT_BELTS
	uint32 totalLength = 0;
#endif

	CLIENT_ASSERT( length != NULL );

	*errCode = T2K_BAD_FONT;
	dest = base = src;

	while ( (uint32)(src-base) < *length ) {
		b1 = src[0];
		b2 = src[1];

		if ( b1 != 128 )
			return NULL; 

		if ( b2 == 3 )
			break;  

		segmentLength   = src[5];
		segmentLength <<= 8;
		segmentLength  |= src[4];
		segmentLength <<= 8;
		segmentLength  |= src[3];
		segmentLength <<= 8;
		segmentLength  |= src[2];
		src += 6;

#ifdef USE_SEAT_BELTS
		totalLength = totalLength + segmentLength;

		if ((segmentLength > *length) ||
			(totalLength > *length) )
		{
			return NULL;
		}
#endif

		for ( i = 0; i < segmentLength; i++ ) {
			*dest++ = *src++;
		}
	}

	*errCode = 0;
	*length = (uint32)(dest - base);
	return base;
}


#ifdef ENABLE_DECRYPT
static uint8 Decrypt( uint8 cipher, uint16 *r )
{
	uint8 plain;

	plain	= (uint8)(cipher ^ (*r>>8));
	*r		= (uint16)((cipher + *r) * c1 + c2);
	return	plain; 
}
#endif

#ifdef ENABLE_ENCRYPT
static uint8 Encrypt( uint8 plain, uint16 *r )
{
	uint8 cipher;

	cipher	= (uint8)(plain ^ (*r>>8));
	*r		= (uint16)((cipher + *r) * c1 + c2);
	return	cipher; 
}
#endif


#ifdef ENABLE_EITHER_CRYPT

static int16 backwardsATOI( register const uint8 *aData )
{
	register int16 num = 0;

	aData++;

	while (*aData == ' ') {
		aData--;					
	}

	while ((*aData >= '0') && (*aData <= '9'))
		aData--;

	aData++;

	while ((*aData >= '0') && (*aData <= '9')) {
		num *= 10;
		num = (int16)(num + *aData - '0');
		aData++;
	}

	return num; 
}
#endif



#ifdef ENABLE_DECRYPT
static int IsHex( register uint8 c )
{
	return ( (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f') );
}

static uint8 MapHex( register uint8 c )
{
	if ( c <= '9' ) {
		return (uint8)(c - '0');
	} else if ( c <= 'F' ) {
		return (uint8)(c - 'A' + 10);
	} else {
		return (uint8)(c - 'a' + 10);
	}
}

static int32 DecryptData( uint8 *aData, int32 dataLen )
{
	int		i;
	uint16	r1, r2, byteCount;
	uint8	c_0, c_1, c_2, c_3;

	CLIENT_ASSERT( dataLen >= 4 );

	r1			= 55665;	
	r2			=  4330;	

	byteCount	= 0;

	c_2 = c_1 = c_0 = 0;

	if (IsHex( aData[0] ) &&
		IsHex( aData[1] ) &&
		IsHex( aData[2] ) &&
		IsHex( aData[3] ) ) {
		int j = 0;
		uint8 binData, h1, h2;

		
		for ( i = 0; i < dataLen; ) {
			do { 
				h1 = aData[i++];
			} while ( h1 == ' ' || h1 == '\n' || h1 == '\r' || h1 == '\t' );
			do { 
				h2 = aData[i++];
			} while ( h2 == ' ' || h2 == '\n' || h2 == '\r' || h2 == '\t' );
			binData = MapHex( h1 );
			binData <<= 4;
			binData |= MapHex( h2 );

			c_3 = c_2; c_2 = c_1; c_1 = c_0;
			if ( byteCount ) {			
				aData[j] = c_0 = Decrypt(Decrypt(binData, &r1), &r2);
				byteCount--;
			} else {
				aData[j] = c_0 = Decrypt(binData, &r1);
				if ( c_3 == ' ' && c_0 == ' ' && ((c_2 == 'R' && c_1 == 'D') || (c_2 == '-' && c_1 == '|')) ) {
					byteCount	= (uint16)backwardsATOI( &aData[j-4] );
					r2			= 4330;	
				}
			}
			j++;
		}
		dataLen = i;
	} else {
		
		for ( i = 0; i < dataLen; i++ ) {
			c_3 = c_2; c_2 = c_1; c_1 = c_0;
			if ( byteCount ) {			
				aData[i] = c_0 = Decrypt(Decrypt(aData[i], &r1), &r2);
				byteCount--;
			} else {
				aData[i] = c_0 = Decrypt(aData[i], &r1);
				if ( c_3 == ' ' && c_0 == ' ' && ((c_2 == 'R' && c_1 == 'D') || (c_2 == '-' && c_1 == '|')) ) {
					byteCount	= (uint16)backwardsATOI( &aData[i-4] );
					r2			= 4330;	
				}
			}
		}
		CLIENT_ASSERT( byteCount == 0);
		CLIENT_ASSERT( i == dataLen );
	}
	return dataLen; 
}
#endif

#ifdef ENABLE_ENCRYPT

static uint8 *EncryptData( register T1Class *t, uint8 *decryptedData, int32 dataLen )
{
	int		i;
	uint8	*aData;
	uint16	r1, r2, byteCount;

	CLIENT_ASSERT( dataLen >= 4 );
	aData = (uint8 *)tsi_AllocMem(t->mem, dataLen);

	r1			= 55665;	
	byteCount	= 0;

	for ( i = 0; i < dataLen; i++ ) {
		if ( byteCount )
		{	
			aData[i] = Encrypt(Encrypt(decryptedData[i], &r2), &r1);
			byteCount--;
		}
		else
		{
			aData[i] = Encrypt(decryptedData[i], &r1);
			if ( i >= 4 && (decryptedData[i-3] == ' ') && (decryptedData[i] == ' ') ) {
				uint8 c_2 = decryptedData[i-2];
				uint8 c_1 = decryptedData[i-1];
				if ( ((c_2 == 'R') && (c_1 == 'D')) || ((c_2 == '-') && (c_1 == '|')) ) {
					byteCount	= backwardsATOI( &decryptedData[i-4] );
					r2			= 4330;	
				}
			}
		}
	}
	CLIENT_ASSERT( byteCount == 0);
	CLIENT_ASSERT( i == dataLen );
	return aData; 
}
#endif



uint8 *tsi_T1Find( T1Class *t, const uint8 *param, int32 start, int32 limit )
{
	register size_t j, length;
	register int i;
	register uint8 c0, *result, *p = t->decryptedData;
	CLIENT_ASSERT( t->decryptedData != NULL );

	result = NULL;
	CLIENT_ASSERT( p != NULL );
	CLIENT_ASSERT( param != NULL );
	length = (size_t)CLIENT_STRLEN( (const char *)param );
	c0 = param[0];
	for ( i = start; i < limit; i++ ) {
		if ( c0 == p[i] ) {
			int match = true;
			for ( j = 1; j < length; j++ ) {
				if ( p[i+j] != param[j] ) {
					match = false;
					break; 
				}
			}
			if ( match ) {
				result = &p[i+j];
				break;
			}
		}
	}
	return result; 
}


#define transform_decrypt 20
#define transform_encrypt 21

static int TransformData( register T1Class *t, int32 tranform, uint8 *aData, int32 dataLen )
{
	uint8 *p;

	t->dataInPtr		= aData;
	t->decryptedData	= aData;
	t->dataLen			= dataLen;

#ifdef ROM_BASED_T1
	
	if ( tranform == transform_decrypt )
	{
		CLIENT_ASSERT( t->decryptedData != NULL );
		t->decryptedData	= (uint8*)tsi_AllocMem(t->mem, (size_t)dataLen);
		t->dataLen			= dataLen;
		CLIENT_MEMCPY( t->decryptedData, aData, (size_t)dataLen );
	}
#endif

	t->eexecGO = dataLen;
	
	p = tsi_T1Find( t, (const uint8*)"ntfile eexec", 0, t->eexecGO );

	if (p == NULL) {
		if (t->decryptedData != NULL) {
			tsi_DeAllocMem(t->mem, t->decryptedData);
			t->decryptedData = NULL;
		}

		return 0xFFFF;
	}

	t->eexecGO = 0;
	if ( p != NULL ) {
		while ( *p == '\r' || *p == '\n' ) {
			p++;
		}
		t->eexecGO = (int32)(p - t->decryptedData);
	}
	if ( tranform == transform_decrypt ) {
		if ( t->eexecGO > 0 ) {
			
#ifdef OLD
			t->eexecGO += 6; 
#endif
			t->dataLen = DecryptData( &t->decryptedData[t->eexecGO], dataLen - t->eexecGO ) + t->eexecGO;
		}
	}

	return 0;
}

#ifdef ENABLE_T1_FORCE_ENCODING
FF_T1_Encoding tsi_GetT1Encoding(register T1Class *t)
{
	FF_T1_Encoding encType = FF_T1_DEFAULT_ENCODING; 

	if(t != NULL)
	{
		register uint8 encoding = *(t->encoding);
		
		encType = FF_T1_ADOBE_STANDARD_ENCODING;

		if(t->forceEncoding == FF_T1_DEFAULT_ENCODING)
		{
			if ((encoding >= '0') && (encoding <= '9'))
			{
				encType = FF_T1_CUSTOM_ENCODING;
			}
			else
			{
#ifdef ENABLE_MAC_TYPE1
				encType = FF_T1_MAC_ENCODING;
#else
				if (encoding == 'S')
				{
					encType = FF_T1_ADOBE_STANDARD_ENCODING;
				}
				else if(encoding == 'I')
				{
					encType = FF_T1_ISO_LATIN1_ENCODING;
				} 
#endif 
			} 
		}
		else
		{
			encType =  t->forceEncoding;
		} 
	} 

	return encType;
}


int tsi_ForceT1Encoding(T1Class *t, FF_T1_Encoding encType)
{
	int retType = 0;

	if((t != NULL))
	{
		if(encType != t->forceEncoding)
		{
			
			
			if((encType == FF_T1_CUSTOM_ENCODING))
			{
				if((*(t->encoding) >= '0') && (*(t->encoding) <= '9'))
				{
					retType = 1;
				} 
			}
			else
			{
				retType = 1;				
			} 

			if(retType == 1)
			{
				t->forceEncoding = encType;
				BuildCMAP(t);
			} 
		}
		else
		{
			
			retType = 1;
		} 
	} 

	return retType;
}

#endif 

#endif 


#if defined(ENABLE_T1) || defined (ENABLE_BDF)

uint16 tsi_PSNameToAppleCode( register uint8 *PSName, uint16 *adobeCode, uint16 *ISOCode, uint16 *tableIdx )
{
	register unsigned int i;
	register const sfnt_CharToName *CharToNameTableP;

	*adobeCode = 0xffff;
	CharToNameTableP = sfnt_CharToNameTable;
	for ( i = 0; i < NumAppleCodes; i++ ) {
		if ( !CLIENT_STRCMP((const char *)CharToNameTableP[i].name, (const char *)PSName) ) {
			*adobeCode	= CharToNameTableP[i].adobeCode;
			*ISOCode	= CharToNameTableP[i].ISOCode;
			*tableIdx	= (uint16)i;

			return( CharToNameTableP[i].appleCode ); 
		}
	}
	return 0xffff; 
}
#endif

#ifdef ENABLE_T1

static uint16 PSNameToCodeFromEncodingVector( T1Class *t, register uint8 *PSName, uint16 *encodingIdx )
{
	register uint8 *p, *end;
	register int ii, jj, count, length;
	uint16 aCode;
	uint32 encoding_length;

	p		= t->encoding;
	count	= ATOI( p );

	
	end = (uint8*)tsi_T1Find( t, (const uint8 *)"readonly", (int32)(p - t->decryptedData), t->dataLen );

	
	encoding_length = (uint32)(end - t->decryptedData);

	length   = (int)CLIENT_STRLEN( (const char *)PSName );

	for ( ii = 0; ii < count; ii++ )
	{
		
		
		
		p = (uint8*)tsi_T1Find( t, (const uint8 *)"dup ", (int32)(p - t->decryptedData), encoding_length );
		if ( (p == NULL) ||
			 (p >= end) ) {
			return 0xFFFF; 
		}
		CLIENT_ASSERT( p != NULL );
		aCode = (uint16)ATOI( p );

		
		for ( jj = 0; *p != '/' && jj < 32;  ) p++;
		p++; 

		
		for (jj=0; p[jj] >= 0x21; jj++) ;

		
		if ( jj == length &&
			 !CLIENT_STRNCMP((const char *)p, (const char *)PSName, (unsigned int)length) )
		{
			*encodingIdx = (uint16)ii;
			return aCode;
		}
	}

	return 0xFFFF; 
}

static uint8 *GetNthNameFromEncodingVector( T1Class *t, int n )
{
	register uint8 *p;
	register int ii, jj, count;
	uint16 aCode;

	p		= t->encoding;
	count	= ATOI( p );

	for ( ii = 0; ii < count; ii++ ) {
		
		
		
		p = (uint8*)tsi_T1Find( t, (const uint8 *)"dup ", (int32)(p - t->decryptedData), t->dataLen );
		if ( p == NULL ) {
			return NULL; 
		}
		CLIENT_ASSERT( p != NULL );
		aCode = (uint16)ATOI( p );

		
		for ( jj = 0; *p != '/' && jj < 32;  ) p++;
		p++; 

		
		if ( ii == n )
			return p;
	}

	return NULL; 
}



static void SetMetrics( T1Class *t, int32 lsbx, int32 lsby, int32 awx, int32 awy )
{
	t->lsbx = lsbx;
	t->lsby = lsby;
	t->awx  = awx;
	t->awy  = awy;
}



static uint16 tsi_T1GetGlyphIndexFromAdobeCode( T1Class *t, uint16 charCode )
{
	int i, limit = t->NumCharStrings;
	uint16 *adobeCode = t->adobeCode;

	for ( i = 0; i < limit; i++ ) {
		if ( adobeCode[i] == charCode ) break; 
	}
	return (uint16)i; 
}

#define STACK_BOTTOM 0





static void Type1BuildChar( T1Class *t, uint8 *p, int byteCount, int nestingLevel, FFT1HintClass *ffhint, int32 gppm)
{
	register int i, v1, v2;
	register int32 num;
	int32 x = t->x; 
	int32 y = t->y;

#ifdef ENABLE_NATIVE_T1_HINTS
	int32 flexppm;
	int32 temp_x, temp_y;
	int16 temp;
	int iii;
	int bcount;
#endif

	for ( i = 0; i < byteCount; ) {
		v1 = p[i++];
		
		
		if ( v1 < 32 ) {
			
			

			switch( v1 ) {
			case  0:
				break;
			case  1:	
				LOG_CMD( "hstem", t->gNumStackValues );
				CLIENT_ASSERT( t->gNumStackValues >= 2 );

#ifdef ENABLE_NATIVE_T1_HINTS
				if (ffhint != NULL)
				{
					if ((ffhint->numyOrus + 2) >= ffhint->yOrus_num_ml)
					{
						ffhint->yOrus_num_ml = (int16)(ffhint->yOrus_num_ml + WIDTH_CHUNK);
						ffhint->yOrus_ptr = (int16*)tsi_ReAllocMem( ffhint->mem, ffhint->yOrus_ptr , (ffhint->yOrus_num_ml) * sizeof(int16) );
						ffhint->ygcount_ml = (int16)(ffhint->ygcount_ml + WIDTH_CHUNK);
						ffhint->ygcount_ptr = (int16*)tsi_ReAllocMem( ffhint->mem, ffhint->ygcount_ptr , (ffhint->ygcount_ml) * sizeof(int16) );
					}

					ffhint->yOrus_ptr[ffhint->numyOrus] = (int16)t->gStackValues[ STACK_BOTTOM + 0 ];
					ffhint->yOrus_ptr[ffhint->numyOrus] = (int16)(ffhint->yOrus_ptr[ffhint->numyOrus] + t->lsby);
					ffhint->ygcount_ptr[ffhint->numyOrus] = t->glyph->pointCount;
					ffhint->numyOrus = (int16)(ffhint->numyOrus + 1);

					ffhint->yOrus_ptr[ffhint->numyOrus] = (int16)(ffhint->yOrus_ptr[ffhint->numyOrus - 1] + (int16)t->gStackValues[ STACK_BOTTOM + 1 ]);
					ffhint->ygcount_ptr[ffhint->numyOrus] = t->glyph->pointCount;
					if (ffhint->yOrus_ptr[ffhint->numyOrus] < ffhint->yOrus_ptr[ffhint->numyOrus - 1])
					{
						temp = ffhint->yOrus_ptr[ffhint->numyOrus - 1];
						ffhint->yOrus_ptr[ffhint->numyOrus - 1] = ffhint->yOrus_ptr[ffhint->numyOrus];
						ffhint->yOrus_ptr[ffhint->numyOrus] = temp;
					}
					ffhint->numyOrus = (int16)(ffhint->numyOrus + 1);
				}
#endif
				t->gNumStackValues = 0; 
				break;
			case  2:
				break;
			case  3:	
				LOG_CMD( "vstem", t->gNumStackValues );
				CLIENT_ASSERT( t->gNumStackValues >= 2 );
#ifdef ENABLE_NATIVE_T1_HINTS
				if (ffhint != NULL)
				{
					if ((ffhint->numxOrus + 2) >= ffhint->xOrus_num_ml)
					{
						ffhint->xOrus_num_ml = (int16)(ffhint->xOrus_num_ml + WIDTH_CHUNK);
						ffhint->xOrus_ptr = (int16*)tsi_ReAllocMem( ffhint->mem, ffhint->xOrus_ptr , (ffhint->xOrus_num_ml) * sizeof(int16) );
						ffhint->xgcount_ml = (int16)(ffhint->xgcount_ml + WIDTH_CHUNK);
						ffhint->xgcount_ptr = (int16*)tsi_ReAllocMem( ffhint->mem, ffhint->xgcount_ptr , (ffhint->xgcount_ml) * sizeof(int16) );
					}

					ffhint->xOrus_ptr[ffhint->numxOrus]  = (int16)t->gStackValues[ STACK_BOTTOM + 0 ];
					ffhint->xOrus_ptr[ffhint->numxOrus] = (int16)(ffhint->xOrus_ptr[ffhint->numxOrus] + t->lsbx);
					ffhint->xgcount_ptr[ffhint->numxOrus]  = t->glyph->pointCount;
					ffhint->numxOrus = (int16)(ffhint->numxOrus + 1);
					ffhint->xOrus_ptr[ffhint->numxOrus] = (int16)(ffhint->xOrus_ptr[ffhint->numxOrus - 1] + (int16)t->gStackValues[ STACK_BOTTOM + 1 ]);
					ffhint->xgcount_ptr[ffhint->numxOrus] = t->glyph->pointCount;
					if (ffhint->xOrus_ptr[ffhint->numxOrus] < ffhint->xOrus_ptr[ffhint->numxOrus - 1])
					{
						temp = ffhint->xOrus_ptr[ffhint->numxOrus - 1];
						ffhint->xOrus_ptr[ffhint->numxOrus - 1] = ffhint->xOrus_ptr[ffhint->numxOrus];
						ffhint->xOrus_ptr[ffhint->numxOrus] = temp;
					}
					ffhint->numxOrus = (int16)(ffhint->numxOrus + 1);
				}
#endif
				t->gNumStackValues = 0; 
				break;
			case  4:		
				LOG_CMD( "vmoveto", t->gNumStackValues );
				CLIENT_ASSERT( t->gNumStackValues >= 1 );
				y += t->gStackValues[ STACK_BOTTOM + 0 ];
				t->gNumStackValues = 0; 
				if ( !t->flexOn ) glyph_CloseContour(t->glyph );
				
#if FF_DEBUG
				if (debugOn)
				{
					printf("VMOVE	%d, %d\n", x, y);
				}
#endif
				break;
			case  5:	
				LOG_CMD( "rlineto", t->gNumStackValues );
				CLIENT_ASSERT( t->gNumStackValues >= 2 );
				glyph_StartLine( t->glyph, x, y );
				x += t->gStackValues[ STACK_BOTTOM + 0 ];
				y += t->gStackValues[ STACK_BOTTOM + 1 ];
				glyph_AddPoint( t->glyph, x, y, 1 );
				t->gNumStackValues = 0; 
#if FF_DEBUG
				if (debugOn)
				{
					printf("RLINE	%d, %d\n", x, y);
				}
#endif
				break;
			case  6:	
				LOG_CMD( "hlineto", t->gNumStackValues );
				CLIENT_ASSERT( t->gNumStackValues >= 1 );
				glyph_StartLine( t->glyph, x, y );
				x += t->gStackValues[ STACK_BOTTOM + 0 ];
				glyph_AddPoint( t->glyph, x, y, 1 );
				t->gNumStackValues = 0; 
#if FF_DEBUG
				if (debugOn)
				{
					printf("HLINE	%d, %d\n", x, y);
				}
#endif
				break;
			case  7:	
				LOG_CMD( "vlineto", t->gNumStackValues );
				CLIENT_ASSERT( t->gNumStackValues >= 1 );
				glyph_StartLine( t->glyph, x, y );
				y += t->gStackValues[ STACK_BOTTOM + 0 ];
				glyph_AddPoint( t->glyph, x, y, 1 );
				t->gNumStackValues = 0; 
#if FF_DEBUG
				if (debugOn)
				{
					printf("VLINE	%d, %d\n", x, y);
				}
#endif
				break;
			case  8:	
				LOG_CMD( "rrcurveto", t->gNumStackValues );
				CLIENT_ASSERT( t->gNumStackValues >= 6 );
				glyph_StartLine( t->glyph, x, y );
				x += t->gStackValues[ STACK_BOTTOM + 0 ];
				y += t->gStackValues[ STACK_BOTTOM + 1 ];
#if FF_DEBUG
				if (debugOn)
				{
					printf("RRCURVE	%d, %d, ", x, y);
				}
#endif
				glyph_AddPoint( t->glyph, x, y, 0 );
				x += t->gStackValues[ STACK_BOTTOM + 2 ];
				y += t->gStackValues[ STACK_BOTTOM + 3 ];
#if FF_DEBUG
				if (debugOn)
				{
					printf("%d, %d, ", x, y);
				}
#endif
				glyph_AddPoint( t->glyph, x, y, 0 );
				x += t->gStackValues[ STACK_BOTTOM + 4 ];
				y += t->gStackValues[ STACK_BOTTOM + 5 ];
#if FF_DEBUG
				if (debugOn)
				{
					printf("%d, %d\n", x, y);
				}
#endif
				glyph_AddPoint( t->glyph, x, y, 1 );
				t->gNumStackValues = 0; 
				break;
			case  9:	
				LOG_CMD( "closepath", t->gNumStackValues );
				glyph_CloseContour( t->glyph );
				t->gNumStackValues = 0; 
#if FF_DEBUG
				if (debugOn)
				{
					printf("CLOSEPATH\n");
				}
#endif
				break;
			case 10:	
				LOG_CMD( "callsubr", t->gNumStackValues );
				CLIENT_ASSERT( t->gNumStackValues >= 1 );
				t->gNumStackValues--;
				{
					int fnum = t->gStackValues[ t->gNumStackValues + 0 ]; 
					int fByteCount;

					if ( fnum >= 0 && fnum < t->numSubrs ) {
						fByteCount	= backwardsATOI( (const uint8*)(t->subrsData[fnum]-5) );

						LOG_CMD("***callsubr number =  ", fnum);
						LOG_CMD("***callsubr fByteCount = ", fByteCount);
						LOG_CMD("***BEGIN CALL = ", fnum );

						
						fByteCount -= t->lenIV;
						if ( fByteCount > 0 && nestingLevel < 10 ) {
							t->x = x;
							t->y = y;
							Type1BuildChar( t, t->subrsData[fnum] + t->lenIV, fByteCount, nestingLevel+1, ffhint, gppm);
							x = t->x;
							y = t->y;
						}
						LOG_CMD("***END CALL = ", fnum );
					}
					CLIENT_ASSERT( t->gNumStackValues >= 0 );
					CLIENT_ASSERT( t->gNumStackValues <= kMaxStackValues );
				}
				
				
				break;
			case 11:	
				LOG_CMD( "return", t->gNumStackValues );
				t->x = x;
				t->y = y;
				return; 
				
				
			case 12:	
				v2 = p[i++];
				switch( v2 ) {
					case 0:		 
						LOG_CMD( "dotsections", t->gNumStackValues );
						t->gNumStackValues = 0; 
						break;
					case 1:	 
						LOG_CMD( "vstem3", t->gNumStackValues );
						CLIENT_ASSERT( t->gNumStackValues >= 6 );
#ifdef ENABLE_NATIVE_T1_HINTS
						if (ffhint != NULL)
						{
							if ((ffhint->numxOrus + 6) >= ffhint->xOrus_num_ml)
							{
								ffhint->xOrus_num_ml = (int16)(ffhint->xOrus_num_ml + WIDTH_CHUNK);
								ffhint->xOrus_ptr = (int16*)tsi_ReAllocMem( ffhint->mem, ffhint->xOrus_ptr , (ffhint->xOrus_num_ml) * sizeof(int16) );
								ffhint->xgcount_ml = (int16)(ffhint->xgcount_ml + WIDTH_CHUNK);
								ffhint->xgcount_ptr = (int16*)tsi_ReAllocMem( ffhint->mem, ffhint->xgcount_ptr , (ffhint->xgcount_ml) * sizeof(int16) );
							}


							for (iii = 0; iii < 3; iii++)
							{
								ffhint->xOrus_ptr[ffhint->numxOrus]  = (int16)t->gStackValues[ STACK_BOTTOM + (iii * 2) ];
								ffhint->xOrus_ptr[ffhint->numxOrus] = (int16)(ffhint->xOrus_ptr[ffhint->numxOrus] + t->lsbx);
								ffhint->xgcount_ptr[ffhint->numxOrus] = t->glyph->pointCount;
								ffhint->numxOrus = (int16)(ffhint->numxOrus + 1);
								ffhint->xOrus_ptr[ffhint->numxOrus] = (int16)(ffhint->xOrus_ptr[ffhint->numxOrus - 1] + (int16)t->gStackValues[ STACK_BOTTOM + 1 + (iii * 2) ]);
								ffhint->xgcount_ptr[ffhint->numxOrus] = t->glyph->pointCount;
								if (ffhint->xOrus_ptr[ffhint->numxOrus] < ffhint->xOrus_ptr[ffhint->numxOrus - 1])
								{
									temp = ffhint->xOrus_ptr[ffhint->numxOrus - 1];
									ffhint->xOrus_ptr[ffhint->numxOrus - 1] = ffhint->xOrus_ptr[ffhint->numxOrus];
									ffhint->xOrus_ptr[ffhint->numxOrus] = temp;
								}
								ffhint->numxOrus = (int16)(ffhint->numxOrus + 1);
							}
						}
#endif
						t->gNumStackValues = 0; 
						break;
					case 2:	 
						LOG_CMD( "hstem3", t->gNumStackValues );
						CLIENT_ASSERT( t->gNumStackValues >= 6 );

#ifdef ENABLE_NATIVE_T1_HINTS
						if (ffhint != NULL)
						{
							if ((ffhint->numyOrus + 6) >= ffhint->yOrus_num_ml)
							{
								ffhint->yOrus_num_ml = (int16)(ffhint->yOrus_num_ml + WIDTH_CHUNK);
								ffhint->yOrus_ptr = (int16*)tsi_ReAllocMem( ffhint->mem, ffhint->yOrus_ptr , (ffhint->yOrus_num_ml) * sizeof(int16) );
								ffhint->ygcount_ml = (int16)(ffhint->ygcount_ml + WIDTH_CHUNK);
								ffhint->ygcount_ptr = (int16*)tsi_ReAllocMem( ffhint->mem, ffhint->ygcount_ptr , (ffhint->ygcount_ml) * sizeof(int16) );
							}

							for (iii = 0; iii < 3; iii++)
							{
								ffhint->yOrus_ptr[ffhint->numyOrus]  = (int16)t->gStackValues[ STACK_BOTTOM + (iii * 2) ];
								ffhint->yOrus_ptr[ffhint->numyOrus] = (int16)(ffhint->yOrus_ptr[ffhint->numyOrus] + t->lsby);
								ffhint->ygcount_ptr[ffhint->numyOrus] = t->glyph->pointCount;
								ffhint->numyOrus = (int16)(ffhint->numyOrus + 1);
								ffhint->yOrus_ptr[ffhint->numyOrus] = (int16)(ffhint->yOrus_ptr[ffhint->numyOrus - 1] + (int16)t->gStackValues[ STACK_BOTTOM + 1  + (iii * 2)]);
								ffhint->ygcount_ptr[ffhint->numyOrus] = t->glyph->pointCount;
								if (ffhint->yOrus_ptr[ffhint->numyOrus] < ffhint->yOrus_ptr[ffhint->numyOrus - 1])
								{
									temp = ffhint->yOrus_ptr[ffhint->numyOrus - 1];
									ffhint->yOrus_ptr[ffhint->numyOrus - 1]= ffhint->yOrus_ptr[ffhint->numyOrus];
									ffhint->yOrus_ptr[ffhint->numyOrus] = temp;
								}
								ffhint->numyOrus = (int16)(ffhint->numyOrus + 1);
							}
						}
#endif
						t->gNumStackValues = 0; 
						break;
					case 6:	 
						{
							int32  adx, ady, leftSideBearing;
							uint16 bchar, achar;
							uint16 flags;
							GlyphClass *glyph = t->glyph, *glyph2;
							uint16 aw, ah;

							LOG_CMD( "seac", t->gNumStackValues );
							CLIENT_ASSERT( t->gNumStackValues >= 5 );
							
							adx = t->gStackValues[ STACK_BOTTOM + 1 ]; 
							ady = t->gStackValues[ STACK_BOTTOM + 2 ];
							bchar = (uint16)t->gStackValues[ STACK_BOTTOM + 3 ];
							achar = (uint16)t->gStackValues[ STACK_BOTTOM + 4 ];

							LOG_CMD( "achar code: ", (int32)achar );
							LOG_CMD( "bchar code: ", (int32)bchar );
							
							achar = tsi_T1GetGlyphIndexFromAdobeCode( t, achar );
							bchar = tsi_T1GetGlyphIndexFromAdobeCode( t, bchar );
							LOG_CMD( "achar index: ", (int32)achar );
							LOG_CMD( "bchar index: ", (int32)bchar );

							leftSideBearing = 0;
							if (achar < t->NumCharStrings)
							{
								glyph2 = tsi_T1GetGlyphByIndex( t, achar, &aw, &ah, NULL, -1);
								if (glyph2)
								{
									leftSideBearing = t->lsbx;
									Delete_GlyphClass( glyph2 );
								}
							}
							if (bchar < t->NumCharStrings)
							{
								glyph2 = tsi_T1GetGlyphByIndex( t, bchar, &aw, &ah, NULL, -1);
								if (glyph2)
								{

									leftSideBearing -= x;		
									Delete_GlyphClass( glyph2 );
								}
							
							}
						
							t->glyph = glyph;

							glyph->componentSizeMax	= 64;
							glyph->componentData	= (int16*)tsi_AllocMem( t->mem, glyph->componentSizeMax * sizeof(int16) );
							glyph->componentSize	= 0;
							flags = 0;
							flags |= ARG_1_AND_2_ARE_WORDS;
							flags |= MORE_COMPONENTS;
							flags |= (ARGS_ARE_XY_VALUES | ROUND_XY_TO_GRID);
							glyph->componentData[ glyph->componentSize++] = (int16)flags;
							glyph->componentData[ glyph->componentSize++] = (int16)bchar;
							glyph->componentData[ glyph->componentSize++] = 0;
							glyph->componentData[ glyph->componentSize++] = 0;
							flags = 0;
							flags |= ARG_1_AND_2_ARE_WORDS;
							flags |= (ARGS_ARE_XY_VALUES | ROUND_XY_TO_GRID);
							glyph->componentData[ glyph->componentSize++] = (int16)flags;
							glyph->componentData[ glyph->componentSize++] = (int16)achar;
							glyph->componentData[ glyph->componentSize++] = (int16)(adx - leftSideBearing);
							glyph->componentData[ glyph->componentSize++] = (int16)ady;

							glyph->contourCount = -1;
						}
						t->gNumStackValues = 0; 
						break;
					case 7:	 
						{
							int32 lsbx, lsby, awx, awy;
							LOG_CMD( "sbw", t->gNumStackValues );
							CLIENT_ASSERT( t->gNumStackValues >= 4 );
							lsbx = t->gStackValues[ STACK_BOTTOM + 0 ];
							lsby = t->gStackValues[ STACK_BOTTOM + 1 ];
							awx  = t->gStackValues[ STACK_BOTTOM + 2 ];
							awy  = t->gStackValues[ STACK_BOTTOM + 3 ];
							x = lsbx;
							y = lsby;
							SetMetrics( t, lsbx, lsby, awx, awy );
						}
						t->gNumStackValues = 0; 
						break;
					case 12:	 
						LOG_CMD( "div", t->gNumStackValues );
						
						
						CLIENT_ASSERT( t->gNumStackValues >= 2 );
						t->gStackValues[t->gNumStackValues-2] /= t->gStackValues[t->gNumStackValues-1];
						t->gNumStackValues--;
						
						break;
					case 16:	 
						{
							int32 otherNumber, PS_StackArgCount;
							int ii;

							LOG_CMD( "callothersubr", t->gNumStackValues );
							for (ii = 0; ii < t->gNumStackValues; ii++)
								LOG_CMD("stack = ", t->gStackValues[ t->gNumStackValues - ii - 1 ] );

							t->gNumStackValues--;
							otherNumber = t->gStackValues[ t->gNumStackValues ]; 
							t->gNumStackValues--;
							PS_StackArgCount = t->gStackValues[ t->gNumStackValues ];
							switch ( otherNumber ) {

							case 0:
								
								t->flexOn = false;

								t->gNumStackValues = (int16)(t->gNumStackValues - 2); 
#ifdef ENABLE_NATIVE_T1_HINTS
								flexppm = t->gStackValues[ STACK_BOTTOM + 0 ];

								if (ffhint != NULL)
								{
									if (t->glyph->oox[t->glyph->pointCount-1] == t->glyph->oox[t->glyph->pointCount-6-1])
									{
											gppm = (t->glyph->oox[t->glyph->pointCount-1] -
													t->glyph->oox[t->glyph->pointCount-3-1]) * gppm;
									}
									else
									{
										if (t->glyph->ooy[t->glyph->pointCount-1] == t->glyph->ooy[t->glyph->pointCount-6-1])
										{
											gppm = (t->glyph->ooy[t->glyph->pointCount-1] -
													t->glyph->ooy[t->glyph->pointCount-3-1]) * gppm;
										}
										else
											break;
									}

									flexppm *= 10;

									if (gppm < 0)
										gppm = -gppm;

									if (gppm < flexppm)
									{
										temp_x = t->glyph->oox[t->glyph->pointCount - 1];
										temp_y = t->glyph->ooy[t->glyph->pointCount - 1];
										t->glyph->pointCount = (int16)(t->glyph->pointCount - 6);
										glyph_AddPoint( t->glyph, temp_x, temp_y, 1 );
									}
								}
#endif	
								break;
							case 1:
								
								t->flexOn = true;
								t->flexCount = 0;
								glyph_StartLine( t->glyph, x, y );
								break;
							case 2:
								if ( t->flexOn ) {
									switch( t->flexCount ) {
									case 0:
										
										break; 
									case 1:
										glyph_AddPoint( t->glyph, x, y, 0 );
										break; 
									case 2:
										glyph_AddPoint( t->glyph, x, y, 0 );
										break; 
									case 3:
										glyph_AddPoint( t->glyph, x, y, 1 );
										break; 
									case 4:
										glyph_AddPoint( t->glyph, x, y, 0 );
										break; 
									case 5:
										glyph_AddPoint( t->glyph, x, y, 0 );
										break; 
									case 6:
										glyph_AddPoint( t->glyph, x, y, 1 );
										break; 
									default:
										CLIENT_ASSERT( false );
										break; 
									}
									t->flexCount++;
								}
								break;
							case 3:
								
								

								
								

#ifdef ENABLE_NATIVE_T1_HINTS
								if (ffhint != NULL)
								{
									if ((t->glyph->pointCount == ffhint->ygcount_ptr[ffhint->numyOrus - 1]) ||
										(t->glyph->pointCount == ffhint->xgcount_ptr[ffhint->numxOrus - 1]))
									{
										bcount = ffhint->numxOrus - 1;
										while ((ffhint->xgcount_ptr[bcount] == t->glyph->pointCount) && (bcount > 0))
											bcount--;
										if (bcount > 0)
											ffhint->numxOrus = (int16)(bcount+1);
										else
											ffhint->numxOrus = 0;

										bcount = ffhint->numyOrus - 1;
										while ((ffhint->ygcount_ptr[bcount] == t->glyph->pointCount) && (bcount > 0))
											bcount--;
										if (bcount > 0)
											ffhint->numyOrus = (int16)(bcount+1);
										else
											ffhint->numyOrus = 0;
									}

								}
#endif
								t->gNumStackValues = (int16)(t->gNumStackValues - PS_StackArgCount);
								
								break;
							
							
							case 12:
							case 13:
								t->gNumStackValues = 0;
								break;
							
							case 14: 
							case 15: 
							case 16: 
							case 17: 
							case 18: 
								{
									int32 dNum, *aData, N, loop;
									F16Dot16 result;

									N = otherNumber == 18 ? 6 : otherNumber - 13; 

									CLIENT_ASSERT( PS_StackArgCount == t->numMasters * N );
									t->gNumStackValues = (int16)(t->gNumStackValues - t->numMasters * N);
									CLIENT_ASSERT( t->gNumStackValues >= 0 );

									aData = &t->gStackValues[ t->gNumStackValues + N ];
									for ( loop = 0; loop < N; loop++ ) {
										result = t->gStackValues[ t->gNumStackValues ];
										for ( dNum = 1; dNum < t->numMasters; dNum++ ) {
											result += util_FixMul(*aData++, t->WeightVector[dNum] );
										}
										t->gStackValues[ t->gNumStackValues++ ] = result;
									}
									t->gNumStackValues = (int16)(t->gNumStackValues - N);
								}
								break;
							default:
								
								t->gNumStackValues = (int16)(t->gNumStackValues - PS_StackArgCount);
								LOG_CMD("* * * * * UnKnown callothersubr number = ", otherNumber );
								CLIENT_ASSERT( false );
								break;
							}
							CLIENT_ASSERT( t->gNumStackValues >= 0 );
							if ( t->gNumStackValues < 0 )
								t->gNumStackValues = 0;
							LOG_CMD("* * * * * callothersubr number = ", otherNumber );
							LOG_CMD("* * * * * x = ", x );
							LOG_CMD("* * * * * y = ", y );
						
						}
						
						
						break;
					case 17:	 
						LOG_CMD( "pop", t->gNumStackValues );
						
#ifdef OLD
						t->gStackValues[ t->gNumStackValues ] = 3;
#endif
						t->gNumStackValues++; 
						
						break;
					case 33:	 
						LOG_CMD( "setcurrentpoint", t->gNumStackValues );
						CLIENT_ASSERT( t->gNumStackValues >= 2 );
						
						glyph_StartLine( t->glyph, x, y );
						t->gNumStackValues = 0; 
#if FF_DEBUG
						if (debugOn)
						{
							printf("SETCURRENT	%d, %d\n", x, y);
						}
#endif
						break;
					default:
						break;
				}
				break;
			case 13:	
				{
					int32 lsbx, lsby, awx, awy;
					LOG_CMD( "hsbw", t->gNumStackValues );
					CLIENT_ASSERT( t->gNumStackValues >= 2 );
					lsbx = t->gStackValues[ STACK_BOTTOM + 0 ];
					lsby = 0;
					awx  = t->gStackValues[ STACK_BOTTOM + 1 ];
					awy  = 0;
					x = lsbx;
					y = lsby;
					SetMetrics( t, lsbx, lsby, awx, awy );
					t->gNumStackValues = 0; 
				}
				break;
			case 14:	
				
				LOG_CMD( "endchar", t->gNumStackValues );
				t->gNumStackValues = 0; 
#if FF_DEBUG
				if (debugOn)
				{
					printf("ENDCHAR\n");
				}
#endif
				break;
			case 15:
				break;
			case 16:
				break;
			case 17:
				break;
			case 18:
				break;
			case 19:
				break;
			case 20:
				break;
			case 21:		
				LOG_CMD( "rmoveto", t->gNumStackValues );
				CLIENT_ASSERT( t->gNumStackValues >= 2 );
				x += t->gStackValues[ STACK_BOTTOM + 0 ];
				y += t->gStackValues[ STACK_BOTTOM + 1 ];
				t->gNumStackValues = 0; 
				if ( !t->flexOn ) glyph_CloseContour(t->glyph );
#if FF_DEBUG
				if (debugOn)
				{
					printf("RMOVE	%d, %d\n", x, y);
				}
#endif
				break;
			case 22:		
				LOG_CMD( "hmoveto", t->gNumStackValues );
				CLIENT_ASSERT( t->gNumStackValues >= 1 );
				x += t->gStackValues[ STACK_BOTTOM + 0 ];
				t->gNumStackValues = 0; 
				if ( !t->flexOn ) glyph_CloseContour(t->glyph );
				
#if FF_DEBUG
				if (debugOn)
				{
					printf("HMOVE	%d, %d\n", x, y);
				}
#endif
				break;
			case 23:
				break;
			case 24:
				break;
			case 25:
				break;
			case 26:
				break;
			case 27:
				break;
			case 28:
				break;
			case 29:
				break;
			case 30:	
				LOG_CMD( "vhcurveto", t->gNumStackValues );
				CLIENT_ASSERT( t->gNumStackValues >= 4 );
				glyph_StartLine( t->glyph, x, y );
				x += 0;
				y += t->gStackValues[ STACK_BOTTOM + 0 ];
#if FF_DEBUG
				if (debugOn)
				{
					printf("VHCURVE	%d, %d, ", x, y);
				}
#endif
				glyph_AddPoint( t->glyph, x, y, 0 );
				x += t->gStackValues[ STACK_BOTTOM + 1 ];
				y += t->gStackValues[ STACK_BOTTOM + 2 ];
#if FF_DEBUG
				if (debugOn)
				{
					printf("%d, %d, ", x, y);
				}
#endif
				glyph_AddPoint( t->glyph, x, y, 0 );
				x += t->gStackValues[ STACK_BOTTOM + 3 ];
				y += 0;
#if FF_DEBUG
				if (debugOn)
				{
					printf("%d, %d\n", x, y);
				}
#endif
				glyph_AddPoint( t->glyph, x, y, 1 );
				t->gNumStackValues = 0; 
				break;
			case 31:	
				LOG_CMD( "hvcurveto", t->gNumStackValues );
				CLIENT_ASSERT( t->gNumStackValues >= 4 );
				glyph_StartLine( t->glyph, x, y );
				x += t->gStackValues[ STACK_BOTTOM + 0 ];
				y += 0;
#if FF_DEBUG
				if (debugOn)
				{
					printf("HVCURVE	%d, %d, ", x, y);
				}
#endif
				glyph_AddPoint( t->glyph, x, y, 0 );
				x += t->gStackValues[ STACK_BOTTOM + 1 ];
				y += t->gStackValues[ STACK_BOTTOM + 2 ];
#if FF_DEBUG
				if (debugOn)
				{
					printf("%d, %d, ", x, y);
				}
#endif
				glyph_AddPoint( t->glyph, x, y, 0 );
				x += 0;
				y += t->gStackValues[ STACK_BOTTOM + 3 ];
#if FF_DEBUG
				if (debugOn)
				{
					printf("%d, %d\n", x, y);
				}
#endif
				glyph_AddPoint( t->glyph, x, y, 1 );
				t->gNumStackValues = 0; 
				break;
			}
		} else {
			
			if ( v1 <= 246 ) {
				num = v1 - 139;					 
			} else if ( v1 <= 250 ) {
				v2 = p[i++];
				num = ((v1-247)*256) + v2 + 108;	
			} else if ( v1 <= 254 ) {
				v2 = p[i++];
				num = -((v1-251)*256) - v2 - 108;	
			} else {
										 
				num = p[i++];
				num <<= 8;
				num |= p[i++];
				num <<= 8;
				num |= p[i++];
				num <<= 8;
				num |= p[i++];
			}
#ifdef OLDDBUG
if ( debugOn ) {
	printf("stack: ");
}
#endif
			if ( t->gNumStackValues < kMaxStackValues ) {
				t->gStackValues[t->gNumStackValues++] = num;
			}
#ifdef OLDDBUG
if ( debugOn ) {
	int k;
	for ( k = 0; k < t->gNumStackValues; k++ ) {
		printf(" %d ", t->gStackValues[k] );
	}
	printf("\n");
}
#endif

		}
	}
	LOG_CMD( "RETURNING FROM Type1BuildChar", t->gNumStackValues );
	t->x = x;
	t->y = y;

}



uint16 tsi_T1GetGlyphIndex( T1Class *t, register uint32 charCode )
{
	int ii, limit = t->NumCharStrings;
	register uint16 *charCodePtr = t->charCode;

	
	for ( ii = 0; ii < limit; ii++ ) {
		if ( charCodePtr[ii] == charCode )
			break; 
	}

	t->glyphExists = (ii < limit);

	if (t->glyphExists)
		return (uint16)ii;

	if (t->T1_StringsHash->num_UE_codes == 0)
		return (uint16)0;

	
	for ( ii = 0; ii < t->T1_StringsHash->num_UE_codes; ii++ )
	{
		if (t->T1_StringsHash->UE_hash[ii].charCode == charCode)
			break;
	}

	t->glyphExists = (ii < t->T1_StringsHash->num_UE_codes);

	if (t->glyphExists)
		return (uint16)t->T1_StringsHash->UE_hash[ii].glyphIndex;
	else
		return (uint16)0;
}




GlyphClass *tsi_T1GetGlyphByIndex( T1Class *t, uint16 index, uint16 *aWidth, uint16 *aHeight, FFT1HintClass *ffhint, int32 PPEm)
{
	int32 byteCount, limit = t->NumCharStrings;
	uint8 *p;
	GlyphClass *glyph;

	t->glyph = New_EmptyGlyph( t->mem, 0, 0, 0, 0 );
	t->glyph->curveType = 3;
	t->gNumStackValues = 0;

	if ( index < (uint16)limit ) {
		p = t->charData[index];
		if ( p != NULL ) {
			byteCount = backwardsATOI( (const uint8*)( p-5 ) );
			t->x = 0;
			t->y = 0;
			t->flexOn = false;
			LOG_CMD( "tsi_T1GetGlyphByIndex:", index );

			if (ffhint != NULL)
			{
				Type1BuildChar( t, p + t->lenIV, byteCount - t->lenIV, 0, ffhint, PPEm);
			}
			else
				Type1BuildChar( t, p + t->lenIV, byteCount - t->lenIV, 0, 0, 0);

			glyph_CloseContour( t->glyph );
		}
	}
	glyph = t->glyph;

	glyph->ooy[glyph->pointCount + 0] = 0;
	glyph->oox[glyph->pointCount + 0] = 0;

	glyph->ooy[glyph->pointCount + 1] = (int16)t->awy;
	glyph->oox[glyph->pointCount + 1] = (int16)t->awx;

	*aWidth = (uint16)t->awx;

	{
		uint16 ah;

#if SbPtCount >= 4
		{
			int32 xMid = (glyph->oox[glyph->pointCount + 0] + glyph->oox[glyph->pointCount + 1]) >> 1;
			int16 tsb, ymax, *ooy = glyph->ooy;
			int32 limit = glyph->pointCount;
			int i;

			ymax = ooy[0];
			for ( i = 1; i < limit; i++ ) {
				if ( ooy[i] > ymax ) ymax = ooy[i];
			}
			
			ah	= (uint16)t->upem;
			tsb	= (int16)(ah/10);

			ooy[glyph->pointCount + 2]			= (int16)(ymax + tsb);
			glyph->oox[glyph->pointCount + 2]	= (int16)xMid;

			ooy[glyph->pointCount + 3]			= (int16)(ooy[glyph->pointCount + 2] - ah);
			glyph->oox[glyph->pointCount + 3]	= (int16)xMid;
		}
#else
		ah = 0;
#endif
		*aHeight = ah;
	}

	t->glyph = NULL;
	FlipContourDirection( glyph );

	return glyph; 
}




int32 tsi_T1GetParam( T1Class *t, const uint8 *param, int32 defaultValue )
{
	register uint8 *start;
	int32 result = defaultValue;

	start = tsi_T1Find( t, param, t->newPtrPos, t->charstringsGO );

	if ( start != 0 ) {
		result = ATOI( start );
	}
	return result; 
}



static int32 tsi_T1GetArray( T1Class *t, const uint8 *param, int maxDim, int32 *arr )
{
	register uint8 *start, *p;
	int32 count, limit, numDimension = 0;

	start = tsi_T1Find( t, param, t->newPtrPos, t->charstringsGO );

	

	if ( (p = start) != NULL ) {
		count = 0; limit = 32;
		for ( ; *p != '[' && count < limit; p++ ) count++;	 p++;	 
		limit = 512;
		for ( numDimension = 0; numDimension < maxDim; ) {
			for ( ; *p == ' ' && count < limit; p++ )
				count++;	 
			if ( *p == ']' )
				break; 
			arr[numDimension++] = ATOI( p );
			for ( ; *p != ' ' && count < limit; p++ )
			{
				count++;	 
				if (*p == ']')
					break;
			}
		}
	}
	return numDimension; 
}



static int32 tsi_T1GetArray_2( T1Class *t, const uint8 *param, int maxDim, int32 *arr , int flag)
{
	register uint8 *start, *p;
	int32 count, limit, numDimension = 0;

	start = tsi_T1Find( t, param, 0, t->charstringsGO );

	if ( (p = start) != NULL ) {
		count = 0; limit = 32;
		for ( ; (*p != '{' && *p != '[')  && count < limit; p++ ) count++;	 p++;	 
		limit = 512;
		for ( numDimension = 0; numDimension < maxDim; ) {
			for ( ; *p == ' ' && count < limit; p++ )
				count++;	 
			if ( *p == '}' || *p == ']' )
				break; 

			if(flag == 0)
			{
				arr[numDimension++] = ATOI( p );
			}
			else
			{
				arr[numDimension++] = ATOFixed( p, 1 );
			}

			for ( ; *p != ' ' && count < limit; p++ )
			{
				count++;	 
				if ( *p == ']' || *p == '}')
					break;
			}
		}
	}
	return numDimension; 
}

#ifdef ENABLE_MULTIMASTER_FONTS

static int32 tsi_T1GetArray_3( T1Class *t, const uint8 *param, int maxDim, FF_MultipleMaster_Axis *arr )
{
	static const char *constString[] = 
	{
		"/Weight",
		"/Width",
		"/OpticalSize"
	};
	char testString[15];
	int strID = 0;
	register uint8 *start, *p;
	int32 count, limit, numDimension = 0;

	start = tsi_T1Find( t, param, 0, t->charstringsGO );

	if ( (p = start) != NULL )
	{
		count = 0; limit = 32;
		p = start;

		for ( ; ((*p != '{') && (*p != '['))  && (count < limit); p++ ) count++;	 p++;	 

		for(; (*p != 0); p++)
		{
			if((*p) != ' ')
			{
				testString[strID++] = *p;
			}
			else
			{
				testString[strID] = 0;
				strID = 0;
				if(maxDim < numDimension)
				{
					return numDimension;
				}

				if(CLIENT_STRCMP(testString, constString[0]) == 0)
				{
					arr[numDimension++] = FF_WeightAxis;
				}
				else if(CLIENT_STRCMP(testString, constString[1]) == 0)
				{
					t->widthIndex = (uint8)numDimension;
					arr[numDimension++] = FF_WidthAxis;
				}
				else if(CLIENT_STRCMP(testString, constString[2]) == 0)
				{
					arr[numDimension++] = FF_OpticalAxis;
				}
			}

			if ( (*p == '}') || (*p == ']') )
			{
				break; 
			}
		}
	}
	return numDimension; 
}


 
static int32 tsi_T1GetBlendDesignMap( T1Class *t, const uint8 *param, int maxDim )
{
	register uint8 stackID = 0;
	uint8 firstIndex = 0xFF;
	register uint8 *start, *p;
	int32 numDimension = 0;
	int countID = 0;

	UNUSED(maxDim);

	start = tsi_T1Find( t, param, 0, t->charstringsGO );

	if ( (p = start) != NULL )
	{
		p = start;
		
		
		

		for(; (*p != 0); p++)
		{
			if(*p == '[')
			{
				stackID++;
			}
			else if(*p == ']')
			{
				stackID--;
				if(stackID > 1)
				{
					countID++;
					numDimension = 0;
				}
				else if(stackID == 1)
				{
					t->blendDesignMap[firstIndex].numCount = (uint16)countID;
					firstIndex++;
					countID = 0;
					numDimension = 0;
				}
				else
				{
					return 0;
				}
				numDimension = 0;
			}
			else
			{
				if(firstIndex == 0xFF)
				{
					firstIndex = 0;
				}

				for ( ; *p == ' ' ; p++ ); 

				if ( (*p == '}') || (*p == ']') )
					break; 

				switch(numDimension)
				{
				case 0:
					t->blendDesignMap[firstIndex].designMap[countID] = ATOI(p);
					break;

				case 1:
					t->blendDesignMap[firstIndex].blendMap[countID] = ATOFixed(p, 1);
					break;
				}
				numDimension++;
				
				for ( ; *p != ' '; p++ );	 
					if ( (*p == ']') || (*p == '}'))
						break;
			}
		}
	}
	return numDimension; 
}




static int32 tsi_T1GetMultiMassterArray( T1Class *t, const uint8 *param, int maxDim, _t1AxisStruct * arr)
{
	register uint8 stackID = 0;
	uint8 firstIndex = 0xFF;
	register uint8 *start, *p;
	int32 count, limit, numDimension = 0;

	UNUSED(maxDim);

	start = tsi_T1Find( t, param, 0, t->charstringsGO );

	if ( (p = start) != NULL )
	{
		count = 0; limit = 32;
		p = start;
		
		
		for ( ; ( (*p != '{') && (*p != '['))  && (count < limit); p++ ) count++;	 p++;

		for(; (*p != 0); p++)
		{
			if(*p == '[')
			{
				stackID++;
			}
			else if(*p == ']')
			{
				stackID--;
				firstIndex++;
				numDimension = 0;
			}
			else
			{
				if(firstIndex == 0xFF)
				{
					firstIndex = 0;
				}

				for ( ; *p == ' ' && count < limit; p++ )
					count++;	 

				if ( (*p == '}') || (*p == ']') )
					break; 

				switch(numDimension)
				{
				case 0:
					arr[firstIndex].num1 = ATOI(p);
					break;

				case 1:
					arr[firstIndex].num2 = ATOI(p);
					break;

				case 2:
					arr[firstIndex].num3 = ATOI(p);
					break;

				case 3:
					arr[firstIndex].num4 = ATOI(p);
					break;
				}
				numDimension++;
				
				for ( ; *p != ' ' && count < limit; p++ )
					count++;	 
					if ( (*p == ']') || (*p == '}'))
						break;
			}
		}
	}
	return numDimension; 
}
#endif 


int32 tsi_T1GetBoolParam( T1Class *t, const uint8 *param, int32 defaultValue )
{
	register uint8 *start;
	int32 result = defaultValue;

	start = tsi_T1Find( t, param, 0, t->charstringsGO );

	if ( start != 0 ) {
		result = ( start[0] == 't' );
	}
	return result; 
}


F16Dot16 tsi_T1GetFixedParam( T1Class *t, const uint8 *param, F16Dot16 defaultValue )
{
	register uint8 *start;
	F16Dot16 result = defaultValue;

	start = tsi_T1Find( t, param, t->newPtrPos, t->charstringsGO );

	if ( start != 0 ) {
		result = ATOFixed( start, 0 );
	}
	return result; 
}


static F16Dot16 tsi_T1GetFixedArray( T1Class *t, const uint8 *param, int maxDim, F16Dot16 *arr )
{
	register uint8 *start, *p;
	int32 count, limit, numDimension = 0;

	start = tsi_T1Find( t, param, 0, t->charstringsGO );

	

	if ( (p = start) != NULL ) {
		count = 0; limit = 32;
		for ( ; *p != '[' && count < limit; p++ ) count++;	 p++;	 
		limit = 512;
		for ( numDimension = 0; numDimension < maxDim; ) {
			for ( ; *p == ' ' && count < limit; p++ ) count++;	 
			if ( *p == ']' ) break; 
			arr[numDimension++] = ATOFixed( p, 0 );
			for ( ; *p != ' ' && count < limit; p++ ) count++;	 
		}
	}
	return numDimension; 
}



static void GetT1FontMatrix( T1Class *t )
{
	register uint8 *start, *p;
	int32 count, limit;

	t->m00 = ONE16Dot16;
	t->m01 = 0;
	t->m10 = 0;
	t->m11 = ONE16Dot16;

	

	
	
	start = tsi_T1Find( t, (const uint8*)"/FontMatrix ", 0, t->charstringsGO );
	if ( (p = start) != NULL ) {
		count = 0; limit = 256;

		for ( ; *p != '[' && count < limit; p++ ) count++;	  p++; 
		for ( ; *p == ' ' && count < limit; p++ ) count++;	  
		
		if ( count < limit ) {
			t->m00 = ATOFixed( p, 3 ); 
		}

		for ( ; *p != ' ' && count < limit; p++ ) count++;	  
		for ( ; *p == ' ' && count < limit; p++ ) count++;	  
		
		if ( count < limit ) {
			t->m10 = ATOFixed( p, 3 ); 
		}

		for ( ; *p != ' ' && count < limit; p++ ) count++;	  
		for ( ; *p == ' ' && count < limit; p++ ) count++;	  
		
		if ( count < limit ) {
			t->m01 = ATOFixed( p, 3 ); 
		}

		for ( ; *p != ' ' && count < limit; p++ ) count++;	  
		for ( ; *p == ' ' && count < limit; p++ ) count++;	  
		
		if ( count < limit ) {
			t->m11 = ATOFixed( p, 3 ); 
		}
	}
}


uint8 *GetT1NameProperty( T1Class *t, uint16 languageID, uint16 nameID )
{
	register uint8 *start;
	int i, length;
	uint8 *key = NULL, *result = NULL;

	
	
	
	
	
	UNUSED(languageID);
	if ( nameID == 3 ) {
		key = (uint8*)"/FamilyName";
	}
	if ( nameID == 4 ) {
		key = (uint8*)"/FullName";
	}
	if ( key != NULL ) {
		start = tsi_T1Find( t, key, 0, t->charstringsGO );
		if ( start != 0 ) {
			for ( i = 0; i < 3; i++ ) {
				if ( *start != '(' ) start++;
			}
			if ( *start == '(' ) {
				start++;
				for ( length = i = 0; start[i] != ')' && i < 80; i++ ) {
					length++;
				}
				result = (uint8*)tsi_AllocMem( t->mem, (size_t)(length + 1) );
				for ( i = 0; i < length; i++ ) {
					result[i] = start[i];
				}
				result[i] = 0; 
			}
		}
	}
	return result; 
}

static void BuildMetricsEtc( T1Class *t )
{
	uint16 gIndex;
	GlyphClass *glyph;
	uint16 aw, ah;

	t->newPtrPos = 0;

	t->numAxes			= 0;
	t->numMasters		= tsi_T1GetFixedArray( t, (const uint8*)"/WeightVector", T1_MAX_MASTERS, t->WeightVector );
	t->numBlueValues	= (int16)tsi_T1GetArray( t, (const uint8*)"/BlueValues", T1_MAX_BLUEVALUES, (int32*)t->BlueValues);
	t->BlueFuzz			= (int16)tsi_T1GetParam( t, (const uint8 *)"/BlueFuzz ", 1 );
	t->BlueScale		= tsi_T1GetFixedParam( t, (const uint8 *)"/BlueScale ", 0xb35 );
	t->BlueShift		= (int16)tsi_T1GetParam( t, (const uint8 *)"/BlueShift ", 7 );

	t->numStemSnapH = (int16)tsi_T1GetArray( t, (const uint8*)"/StemSnapH", T1_MAX_SNAPS, (int32*)t->StemSnapH);
	t->numStemSnapV = (int16)tsi_T1GetArray( t, (const uint8*)"/StemSnapV", T1_MAX_SNAPS, (int32*)t->StemSnapV);

	t->StdHW = (int16)tsi_T1GetParam( t, (const uint8 *)"/StdHW ", 0 );
	t->StdVW = (int16)tsi_T1GetParam( t, (const uint8 *)"/StdVW ", 0 );

#ifdef ENABLE_MULTIMASTER_FONTS
	if(t->numMasters > 0)
	{
		
		
		
		
		
		t->newPtrPos = tsi_T1PutStringAfterParam(t, (const uint8 *)"/Private get begin");

		tsi_T1GetMMDoubleObjects( t, (const uint8*)"/BlueValues", t->newPtrPos, 0x00);
		tsi_T1GetArray( t, (const uint8 *)"/BlueFuzz ", T1_MAX_MASTERS, (int32 *)t->MM_BlueFuzz );
		tsi_T1GetArray( t, (const uint8 *)"/BlueScale ", T1_MAX_MASTERS, (int32 *)t->MM_BlueScale);
		tsi_T1GetArray( t, (const uint8 *)"/BlueShift ", T1_MAX_MASTERS, (int32 *)t->MM_BlueShift );

		tsi_T1GetMMDoubleObjects( t, (const uint8*)"/StemSnapH", t->newPtrPos, 0x01);
		tsi_T1GetMMDoubleObjects( t, (const uint8*)"/StemSnapV", t->newPtrPos, 0x02);

		tsi_T1GetArray( t, (const uint8 *)"/StdHW ", T1_MAX_MASTERS, (int32 *)t->MM_StdHW);
		tsi_T1GetArray( t, (const uint8 *)"/StdVW ", T1_MAX_MASTERS, (int32 *)t->MM_StdVW);
	}

	t->newPtrPos = 0;
	t->numAxes = tsi_T1GetArray_3(t, (const uint8 *)"/BlendAxisTypes ", 4, &t->blendAxisTypes[0]);
	tsi_T1GetBlendDesignMap(t, (const uint8 *)"/BlendDesignMap ", 16);
	tsi_T1GetMultiMassterArray(t, (const uint8 *)"/BlendDesignPositions ", 16, t->blendDesignPositions);
#endif 

#ifdef OLD
	if ( t->numMasters != 0 ) {
		int i;
		for ( i = 0; i < t->numMasters; i++ ) {
			printf("WeightVector[%d] = %f\n", i, (double)t->WeightVector[i]/65536.0 );
		}
	}
#endif

	t->upem = tsi_T1GetParam( t, (const uint8*)"/em ", 1000 );
	t->maxPointCount = 0;
	t->ascent = tsi_T1GetParam( t, (const uint8*)"/ascent ", 0x7fff );
	t->descent = -tsi_T1GetParam( t, (const uint8*)"/descent ", -0x7fff );
	t->UnderlinePosition = tsi_T1GetParam( t, (const uint8*)"/UnderlinePosition ", 0 );
	t->UnderlineThickness = tsi_T1GetParam( t, (const uint8*)"/UnderlineThickness ", 0 );

	GetT1FontMatrix( t );
	t->italicAngle = tsi_T1GetFixedParam( t, (const uint8*)"/ItalicAngle ", 0 );
	t->isFixedPitch = (uint32)tsi_T1GetBoolParam( t, (const uint8*)"/isFixedPitch ", 0x0000 );

	
	if ( t->ascent == 0x7fff || t->descent == 0x7fff )
	  { 

	    int32 fontBbox[4];
	    int32 numberRead = 0;
	    numberRead = tsi_T1GetArray_2( t, (const uint8*)"/FontBBox", 4, (int32*)fontBbox, 0);
	    if (numberRead == 4)
	      {
		if ( t->ascent == 0x7fff ) t->ascent = fontBbox[3];
		if ( t->descent == 0x7fff ) t->descent = fontBbox[1];
	      }
	  }

	if ( t->ascent == 0x7fff )
	{
		gIndex = tsi_T1GetGlyphIndex( t, (uint16)('f') );
		if (gIndex)
		{
			glyph = tsi_T1GetGlyphByIndex( t, gIndex, &aw, &ah, NULL, -1);
			if (glyph)
			{
				t->ascent = GetGlyphYMax( glyph );
				Delete_GlyphClass( glyph );
			}
		}
	}
	if ( t->descent == 0x7fff )
	{
		gIndex = tsi_T1GetGlyphIndex( t, (uint16)('g') );
		if (gIndex)
		{
			glyph = tsi_T1GetGlyphByIndex( t, gIndex, &aw, &ah, NULL, -1);
			if (glyph)
			{
				t->descent = GetGlyphYMin( glyph );
				Delete_GlyphClass( glyph );
			}
		}
	}
	t->advanceWidthMax = t->upem;	
	t->maxPointCount = 32;			

	if ( t->ascent == 0x7fff )
		t->ascent  =  750;
	if ( t->descent == 0x7fff )
		t->descent = -250;
	t->lineGap = t->upem - (t->ascent - t->descent);
	if ( t->lineGap < 0 )
		t->lineGap = 0;

}


uint16 FF_GetAW_T1Class( void *param1, register uint16 index )
{
	register T1Class *t = (T1Class *)param1;
	register uint16 value = 0;
	uint16 aw, ah;
	GlyphClass *glyph;

	glyph = tsi_T1GetGlyphByIndex( t, index, &aw, &ah, NULL, -1);
	if (glyph)
	{
		value = aw;
		Delete_GlyphClass( glyph );
	}
	return value; 
}

static void BuildSubrs( T1Class *t )
{
	register uint8 *start, *p, *pStartSub;
	int i, fnum, byteCount;
	int32 limit = t->dataLen;

	t->numSubrs		= 0;
	t->subrsData	= NULL;

	start = tsi_T1Find( t, (const uint8*)"/Subrs ", t->eexecGO, t->dataLen );
	if ( start == NULL )
		return; 

	t->numSubrs = ATOI( start );

	t->subrsData = (uint8**)tsi_AllocMem( t->mem, sizeof(uint8*) * t->numSubrs );
	for ( i = 0; i < t->numSubrs; i++ ) {
		t->subrsData[i] = NULL;
	}
	for ( p = start, i = 0; i < t->numSubrs; i++ ) {
		
		
		
		
		p = (uint8*)tsi_T1Find( t, (const uint8*)"dup ", (int32)(p - t->decryptedData), limit );
		fnum = ATOI( p );
		pStartSub = (uint8*)tsi_T1Find( t, (const uint8*)"RD ", (int32)(p - t->decryptedData), (int32)(p - t->decryptedData + 16) );
		if ( pStartSub == NULL ) {
			pStartSub = (uint8*)tsi_T1Find( t, (const uint8*)"-| ", (int32)(p - t->decryptedData), (int32)(p - t->decryptedData + 16) );
		}
		CLIENT_ASSERT( pStartSub != NULL );
		p = pStartSub;

		byteCount = backwardsATOI((const uint8*)(p - 5));
		CLIENT_ASSERT( fnum >= 0 && fnum < t->numSubrs );
		t->subrsData[fnum] = p; 
		p += byteCount;
	}

}

static int T1stringsAreEqual( void *privptr, uint8 *str, uint16 n)
{
T1Class *t = (T1Class *)privptr;
register const sfnt_CharToName *CharToNameTableP;
uint8 *pString;
uint8 strLen = 0;

	
	if ( n == 0xFFFE )
		return false;

	
	pString = NULL;

	
	if ( *t->encoding >= '0' && *t->encoding <= '9')
	{	

		
		if (n < ATOI(t->encoding))
		{
			pString = GetNthNameFromEncodingVector( t, (int)n );

			
			if (pString != NULL)
				for (strLen = 0; pString[strLen] >= 0x21; strLen++) ;
		}
	}
	else
	{	

		
		if (n < NumAppleCodes)
		{
			CharToNameTableP = sfnt_CharToNameTable;
			pString = (uint8*)CharToNameTableP[n].name;

			
			if (pString != NULL)
				strLen = (uint8)CLIENT_STRLEN((const char *)pString);
		}
	}

	
	if (pString == NULL &&
		t->T1_StringsHash->UE_hash != NULL )
	{
		uint16 value = 0;
		return get_using_uint16_hashClass( t->T1_StringsHash, n, &value );
	}

	
	if ( CLIENT_STRLEN( (const char *)str) == strLen &&
		 CLIENT_STRNCMP((const char *)str, (const char *)pString, strLen) == 0 )
		return true;

	return false;
}



static void BuildCMAP( T1Class *t )
{
	register uint8 *start, *name,  *p = t->decryptedData;
	register int index, j, byteCount;
	register int32 i, limit = t->dataLen;
	
	uint8 c_0, c_1, c_2, c_3, customEnc;
	uint16 tableIdx, encodingIdx, unencodedIdx;
	uint16 isoCode;
	uint8 encType = 0;
	register uint8 encoding;
#ifdef ENABLE_T1_FORCE_ENCODING
	uint16 macCode;
#endif 
	
	
	
	t->encoding = tsi_T1Find( t, (const uint8*)"/Encoding ", 0, t->dataLen );
	encoding = *t->encoding;
	
	if ((encoding >= '0') && (encoding <= '9'))
	{
		customEnc = true;
	}
	else
	{
		customEnc = false;
		if ((encoding == 'S')
#ifdef ENABLE_T1_FORCE_ENCODING
			&& ((t->forceEncoding == FF_T1_DEFAULT_ENCODING) || (t->forceEncoding == FF_T1_ADOBE_STANDARD_ENCODING))
#endif 
			)	
		{
			
			encType = 0;
		}
		else if ((encoding == 'I')
#ifdef ENABLE_T1_FORCE_ENCODING
			&& ((t->forceEncoding == FF_T1_DEFAULT_ENCODING) || (t->forceEncoding == FF_T1_ISO_LATIN1_ENCODING))
#endif 
			)	
		{
			
			encType = 1;
		}
	}

	
	start = tsi_T1Find( t, (const uint8*)"/CharStrings ", t->eexecGO, t->dataLen );
	tsi_Assert( t->mem, start != NULL, T2K_BAD_FONT );

	t->charstringsGO = (int32)(start - t->decryptedData);

	t->NumCharStrings = ATOI( start );
	

	
	if ( customEnc 
#ifdef ENABLE_T1_FORCE_ENCODING
		&& ((t->forceEncoding == FF_T1_DEFAULT_ENCODING) || (t->forceEncoding == FF_T1_CUSTOM_ENCODING))
#endif 
		)
	{
		unencodedIdx = (uint16)ATOI( t->encoding );
	}
	else
	{
		
		unencodedIdx = (uint16)0x100;
	}

#ifdef ENABLE_T1_FORCE_ENCODING
	if(t->charCode == NULL)
#endif 
	{
		t->charCode  = (uint16 *)tsi_AllocMem( t->mem, sizeof(uint16) * t->NumCharStrings );
	}

#ifdef ENABLE_T1_FORCE_ENCODING
	if(t->adobeCode == NULL)
#endif 
	{
		t->adobeCode = (uint16 *)tsi_AllocMem( t->mem, sizeof(uint16) * t->NumCharStrings );
	}

#ifdef ENABLE_T1_FORCE_ENCODING
	if(t->charData == NULL)
#endif 
	{
		t->charData  = (uint8 **)tsi_AllocMem( t->mem, sizeof(uint8*) * t->NumCharStrings );
	}

#ifdef ENABLE_T1_FORCE_ENCODING
	if(t->T1_StringsHash == NULL)
#endif 
	{
		t->T1_StringsHash = New_hashClass( t->mem,
										   t->NumCharStrings,
										   (FF_STRS_ARE_EQUAL_FUNC_PTR) T1stringsAreEqual,
										   t );
	}
#ifdef ENABLE_T1_FORCE_ENCODING
	else
	{
		
		t->T1_StringsHash->numItems			= 0;
		t->T1_StringsHash->enum_x			= 0;
		t->T1_StringsHash->num_UE_codes		= 0;

		for ( i = 0; i < t->T1_StringsHash->m; i++ ) 
		{
			t->T1_StringsHash->hash[i].key   = 0xffff;
			t->T1_StringsHash->hash[i].value = 0xffff;
		}

		if(t->T1_StringsHash->UE_hash != NULL)
		{
			tsi_DeAllocMem(t->mem, t->T1_StringsHash->UE_hash);
			t->T1_StringsHash->UE_hash = NULL;
		}
	}
#endif 

	
	for ( i = 0; i < t->NumCharStrings; i++ ) {
		t->charCode[i]  = 0xffff;
		t->adobeCode[i] = 0xffff;
		t->charData[i]  = NULL;
	}

	
	t->firstCharCode = 0x00;
	t->lastCharCode  = 0xff;
	t->isFixedPitch  = 0;

	
	t->T1_StringsHash->first_UE_code = unencodedIdx;

	
	c_2 = c_1 = c_0 = 0;
	index = byteCount = 0;
	name = NULL;

	
	for ( i = (int32)(start - t->decryptedData); i < limit; i++ )
	{
		c_3 = c_2; c_2 = c_1; c_1 = c_0;
		c_0 = p[i];

		if ( byteCount ) {
			byteCount--;
			continue; 
		}

		if ( c_0 == '/' ) {
			name = &p[i] + 1;
		} else if ( c_3 == ' ' &&
					c_0 == ' ' &&
					((c_2 == 'R' && c_1 == 'D') ||
					(c_2 == '-' && c_1 == '|')) )
		{
			uint8 *name_end = name;
			int unencoded = false;

			byteCount	= backwardsATOI( (const uint8*)&p[i-4] );
			CLIENT_ASSERT( index < t->NumCharStrings );

			
			for ( j = 0; *name_end >= 0x21 && j < 63; j++ ) {
				name_end++;
			}

			
			*name_end = '\0';

			
			t->charData[index] = &p[i] + 1;
			
			isoCode = 0xFFFF;

			
			if ( customEnc )
			{
				

				
				tableIdx = 0xFFFE;

#ifdef ENABLE_T1_FORCE_ENCODING
				macCode =
#endif 
				tsi_PSNameToAppleCode( name, &t->adobeCode[index], &isoCode, &tableIdx ); 

				
				encodingIdx = 0xFFFE;

#ifdef ENABLE_T1_FORCE_ENCODING
				if((t->forceEncoding == FF_T1_DEFAULT_ENCODING) || (t->forceEncoding == FF_T1_CUSTOM_ENCODING))
#endif 
				{
					t->charCode[index] = PSNameToCodeFromEncodingVector( t, name, &encodingIdx );
				}
#ifdef ENABLE_T1_FORCE_ENCODING
				else
				{
					if(t->forceEncoding == FF_T1_ADOBE_STANDARD_ENCODING)
					{
						t->charCode[index] = t->adobeCode[index];
					}
					else if(t->forceEncoding == FF_T1_ISO_LATIN1_ENCODING)
					{
						t->charCode[index] = isoCode;
					}
					else if(t->forceEncoding == FF_T1_MAC_ENCODING)
					{
						t->charCode[index] = macCode;
					}

					
					encodingIdx = tableIdx;
				}
#endif 

				
				if ((t->charCode[index] == 0xffff) || (t->charCode[index] == (uint16)-11))
				{
					
					unencoded = true;
					encodingIdx = unencodedIdx;
					t->charCode[index] = unencodedIdx++;
				}
			}
			else
			{
				

				
				tableIdx = 0xFFFE;
				t->charCode[index] = tsi_PSNameToAppleCode( name, &t->adobeCode[index], &isoCode, &tableIdx );

#ifndef ENABLE_MAC_TYPE1
#ifdef ENABLE_T1_FORCE_ENCODING
				if(t->forceEncoding == FF_T1_DEFAULT_ENCODING)
#endif 
				{
					
					if ( encType == 0 )
					{
						t->charCode[index] = t->adobeCode[index];
					}
					else if ( encType == 1 )
					{
						
						t->charCode[index] = isoCode;
					}
				}
#endif 

#ifdef ENABLE_T1_FORCE_ENCODING
				if((t->forceEncoding != FF_T1_DEFAULT_ENCODING) && (t->forceEncoding != FF_T1_MAC_ENCODING))
				{
					if(t->forceEncoding == FF_T1_ADOBE_STANDARD_ENCODING)
					{
						t->charCode[index] = t->adobeCode[index];
					}
					else if(t->forceEncoding == FF_T1_ISO_LATIN1_ENCODING)
					{
						t->charCode[index] = isoCode;
					}
					
				}
#endif 

				if ( (t->charCode[index] == 0xffff) || (t->charCode[index] == (uint16)-11) )
				{
					
					unencoded = true;
					tableIdx = unencodedIdx;
					t->charCode[index] = unencodedIdx++;
				}

				
				t->adobeCode[index] = t->charCode[index];

				
				encodingIdx = tableIdx;

			}

			
			if (unencoded)
			{
				
				if (t->T1_StringsHash->UE_hash == NULL)
					t->T1_StringsHash->UE_hash = (UE_hashEntry *)tsi_AllocMem( t->mem, sizeof(UE_hashEntry) * t->NumCharStrings );

				t->T1_StringsHash->UE_hash[t->T1_StringsHash->num_UE_codes].name  = name;
				t->T1_StringsHash->UE_hash[t->T1_StringsHash->num_UE_codes].charCode = encodingIdx;
				t->T1_StringsHash->UE_hash[t->T1_StringsHash->num_UE_codes].glyphIndex = (uint16)index;
				t->T1_StringsHash->num_UE_codes++;
			}
			else
			{
				
				put_hashClass( t->T1_StringsHash, encodingIdx, t->charCode[index], (int8*)name );
			}



			
			index++;

			
			if ( index >= t->NumCharStrings )
				break; 
		}
	}

	
	if (t->T1_StringsHash->UE_hash != NULL)
		t->T1_StringsHash->UE_hash = (UE_hashEntry *)tsi_ReAllocMem( t->mem,
													(void*)t->T1_StringsHash->UE_hash,
													sizeof(UE_hashEntry) * t->T1_StringsHash->num_UE_codes );

	
	if (unencodedIdx > t->lastCharCode+1)
		t->lastCharCode = (uint16)(unencodedIdx - 1);

}




static uint8 *tsi_T1Findtag( uint8 *p, const uint8 *param, int start, int limit )
{
	register size_t j, length;
	register int i;
	register uint8 c0, *result;

	result = NULL;
	CLIENT_ASSERT( p != NULL );
	CLIENT_ASSERT( param != NULL );
	length = CLIENT_STRLEN((const char *)param);
	c0 = param[0];
	for ( i = start; i < limit; i++ ) {
		if ( c0 == p[i] ) {
			int8 match = true;
			for ( j = 1; j < length; j++ ) {
				if ( p[i+j] != param[j] ) {
					match = false;
					break; 
				}
			}
			if ( match ) {
				result = &p[i+j];
				break;
			}
		}
	}
	return result; 
}



kernSubTable0Data *New_T1kernSubTable0Data(T1Class *tp, tsiMemObject *mem, uint8 *aData, int32 dataLen )
{
	uint8 *current, *start, *end;
	uint16 dontcare, ISOCode;
	int8 first_name[63];
	int8 second_name[63];
	int numx ;
	int num_pairs = 0;
	int jj, jjj, limit;

	uint8  found = 0;
	uint16 count = 0;
	uint16 aCode = 0;
	uint16 bCode = 0;
	uint16 first_code  = 0;
	uint16 second_code = 0;

	kernSubTable0Data *t = (kernSubTable0Data *) tsi_AllocMem( mem, sizeof( kernSubTable0Data ) );

	end			= (uint8*)(aData + dataLen);
	start		= aData;
	t->mem		= mem;
	t->nPairs	= 0;
	t->pairs	= NULL;

	current = tsi_T1Findtag( start, (const uint8*)"StartKernPairs", 0, dataLen);
	if (current != NULL)
	{
		num_pairs = ATOI( current );
		start = current;

		t->nPairs			= (uint16)num_pairs;
		t->searchRange		= (uint16)0;
		t->entrySelector	= (uint16)0;
		t->rangeShift		= (uint16)0;
		t->pairs			= (kernPair0Struct*) tsi_AllocMem( mem, t->nPairs * sizeof(kernPair0Struct) );

		for (count = 0; count < num_pairs; count++)
		{
			
			if ( (start + 80) > end)
			{
				limit = (int)(end - start);
				if (limit <= 10)
					break;
			}
			else
			{
				limit = 80;
			}
			found = 0;

			
			jj = 0;
			current = tsi_T1Findtag( start, (const uint8*)"KP ", 0, limit-2);
			if (current != NULL)
			{
				found = 1;

				for ( ; *current == ' ' && jj < limit; current++ ) jj++;	 
				for ( jjj = 0; *current != ' ' && jjj < 63; jjj++ ) {
					first_name[jjj] = (int8)(*current++);
				}
				first_name[jjj] = 0;

				tsi_PSNameToAppleCode( (uint8 *)first_name, &aCode, &ISOCode, &dontcare);
				first_code = tsi_T1GetGlyphIndexFromAdobeCode( tp, aCode );

				for ( ; *current == ' ' && jj < limit; current++ ) jj++;	 
				for ( jjj = 0; *current != ' ' && jjj < 63; jjj++ ) {
					second_name[jjj] = (int8)(*current++);
				}
				second_name[jjj] = 0;

				tsi_PSNameToAppleCode( (uint8 *)second_name, &aCode, &ISOCode, &dontcare);
				second_code = tsi_T1GetGlyphIndexFromAdobeCode( tp, aCode );


				for ( ; *current == ' ' && jj < limit; current++ ) jj++;	 
				numx = ATOI(current);

				for ( ; *current != ' ' && count < limit; current++ ) count++;	 
				
				start = current;

				t->pairs[count].leftRightIndex	= (uint32)((first_code << 16) | (second_code));
				t->pairs[count].value			= (int16)numx;

				
				if ( (start + 80) > end)
				{
					limit = (int)(end - start);
					if (limit <= 10)
						break;
				}
				else
				{
					limit = 80;
				}
			}

			
			jj = 0;
			current = tsi_T1Findtag( start, (const uint8*)"KPH", 0, limit-3);
			if (current != NULL)
			{
				found = 1;

				for ( ; *current == ' ' && jj < limit; current++ ) jj++;	 
				for ( ; *current == '<' && jj < limit; current++ ) jj++;	 

				for ( jjj = 0; *current != '>'  && jjj < 63; jjj++ ) {
					first_name[jjj] = (int8)(*current++);
				}
				first_name[jjj] = 0;

				if ( first_name[0] <= '9' && first_name[0] >= '0' )
					aCode = (uint16)(0 + first_name[0] - '0');
				else if ( first_name[0] <= 'F' && first_name[0] >= 'A' )
					aCode = (uint16)(10 + second_name[0] - 'A');
				else if ( first_name[0] <= 'f' && first_name[0] >= 'a' )
					aCode = (uint16)(10 + second_name[0] - 'a');

				if ( first_name[1] <= '9' && first_name[1] >= '0' )
					bCode = (uint16)(0 + first_name[1] - '0');
				else if ( first_name[1] <= 'F' && first_name[1] >= 'A' )
					bCode = (uint16)(10 + first_name[1] - 'A');
				else if ( first_name[1] <= 'f' && first_name[1] >= 'a' )
					bCode = (uint16)(10 + first_name[1] - 'a');

				aCode = (uint16)((aCode << 4) | (bCode & 0x0F));
				first_code = tsi_T1GetGlyphIndexFromAdobeCode( tp, aCode );

				for ( ; *current == '>' && jj < limit; current++ ) jj++;	 
				for ( ; *current == ' ' && jj < limit; current++ ) jj++;	 
				for ( ; *current == '<' && jj < limit; current++ ) jj++;	 

				for ( jjj = 0; *current != '>'  && jjj < 63; jjj++ ) {
					second_name[jjj] = (int8)(*current++);
				}
				second_name[jjj] = 0;

				if ( second_name[0] <= '9' && second_name[0] >= '0' )
					aCode = (uint16)(0 + second_name[0] - '0');
				else if ( second_name[0] <= 'F' && second_name[0] >= 'A' )
					aCode = (uint16)(10 + second_name[0] - 'A');
				else if ( second_name[0] <= 'f' && second_name[0] >= 'a' )
					aCode = (uint16)(10 + second_name[0] - 'a');

				if ( second_name[1] <= '9' && second_name[1] >= '0' )
					bCode = (uint16)(0 + second_name[1] - '0');
				else if ( second_name[1] <= 'F' && second_name[1] >= 'A' )
					bCode = (uint16)(10 + second_name[1] - 'A');
				else if ( second_name[1] <= 'f' && second_name[1] >= 'a' )
					bCode = (uint16)(10 + second_name[1] - 'a');

				aCode = (uint16)((aCode << 4) | (bCode & 0x0F));
				second_code = tsi_T1GetGlyphIndexFromAdobeCode( tp, aCode );

				for ( ; *current == '>' && jj < limit; current++ ) jj++;	 
				for ( ; *current == ' ' && count < limit; current++ ) count++;	 

				numx = ATOI(current);

				for ( ; *current != ' ' && count < limit; current++ ) count++;	 

				
				start = current;

				t->pairs[count].leftRightIndex	= (uint32)((first_code << 16) | (second_code));
				t->pairs[count].value			= (int16)numx;

				
				if ( (start + 80) > end)
				{
					limit = (int)(end - start);
					if (limit <= 10)
						break;
				}
				else
				{
					limit = 80;
				}
			}

			
			jj = 0;
			current = tsi_T1Findtag( start, (const uint8*)"KPX", 0, limit-3);
			if (current != NULL)
			{
				found = 1;

				for ( ; *current == ' ' && jj < limit; current++ ) jj++;	 
				for ( jjj = 0; *current != ' ' && jjj < 63; jjj++ ) {
					first_name[jjj] = (int8)(*current++);
				}
				first_name[jjj] = 0;

				tsi_PSNameToAppleCode( (uint8 *)first_name, &aCode, &ISOCode, &dontcare);
				first_code = tsi_T1GetGlyphIndexFromAdobeCode( tp, aCode );

				for ( ; *current == ' ' && jj < limit; current++ ) jj++;	 
				for ( jjj = 0; *current != ' ' && jjj < 63; jjj++ ) {
					second_name[jjj] = (int8)(*current++);
				}
				second_name[jjj] = 0;

				tsi_PSNameToAppleCode( (uint8 *)second_name, &aCode, &ISOCode, &dontcare);
				second_code = tsi_T1GetGlyphIndexFromAdobeCode( tp, aCode );

				for ( ; *current == ' ' && jj < limit; current++ ) jj++;	 
				numx = ATOI(current);
				start = current;

				t->pairs[count].leftRightIndex	= (uint32)((first_code << 16) | (second_code));
				t->pairs[count].value			= (int16)numx;

				
				if ( (start + 80) > end)
				{
					limit = (int)(end - start);
					if (limit <= 10)
						break;
				}
				else
				{
					limit = 80;
				}
			}

			
			jj = 0;
			current = tsi_T1Findtag( start, (const uint8*)"KPY", 0, limit-3);
			if (current != NULL)
			{
				found = 1;

				for ( ; *current == ' ' && jj < limit; current++ ) jj++;	 
				for ( jjj = 0; *current != ' ' && jjj < 63; jjj++ ) {
					first_name[jjj] = (int8)(*current++);
				}
				first_name[jjj] = 0;

				for ( ; *current == ' ' && jj < limit; current++ ) jj++;	 
				for ( jjj = 0; *current != ' ' && jjj < 63; jjj++ ) {
					second_name[jjj] = (int8)(*current++);
				}
				second_name[jjj] = 0;

				for ( ; *current == ' ' && jj < limit; current++ ) jj++;	 
				
				start = current;

				t->pairs[count].leftRightIndex	= (uint32)((first_code << 16) | (second_code));
				t->pairs[count].value			= 0;

				
				if ( (start + 80) > end)
				{
					limit = (int)(end - start);
					if (limit <= 10)
						break;
				}
				else
				{
					limit = 80;
				}
			}

			
			if (found == 0)
			{
				break;
			}
		}
	}


	
	if (count != 0)
	{
		t->nPairs = count;
		ff_KernShellSort(t->pairs, count);
	}

	return t; 
}



kernSubTable *New_T1kernSubTable(T1Class *tp, tsiMemObject *mem, uint8 *in , int32 extraItemSize)
{
	kernSubTable *t	= (kernSubTable *) tsi_AllocMem( mem, sizeof( kernSubTable ) );
	t->mem			= mem;

	t->version	= (uint16)0;
	t->length	= (uint16)sizeof(kernSubTable);
	t->coverage	= (uint16)1;

	t->kernData	 = NULL;
	if ( t->version == 0 && t->length > 0 ) {
		t->kernData = New_T1kernSubTable0Data(tp, mem, in , extraItemSize);
	}

	return t; 
}

kernClass *New_T1kernClass(T1Class *tp, tsiMemObject *mem, uint8 *in, int32 extraItemSize )
{

	kernClass *t = (kernClass *) tsi_AllocMem( mem, sizeof( kernClass ) );
	t->mem			= mem;
	t->version		= 0;
	t->nTables		= 1;

	t->table		= (kernSubTable **) tsi_AllocMem( mem, sizeof( kernSubTable * ) );

	*(t->table) = New_T1kernSubTable(tp, mem, in , extraItemSize);

	return t; 
}



T1Class *tsi_NewT1Class( tsiMemObject *mem, InputStream *in, int32 dataLen )
{
	uint8 *aData;
	register T1Class *t = (T1Class *)tsi_AllocMem( mem, sizeof( T1Class ) );
	t->mem = mem;

	t->glyph = NULL;
	t->decryptedData = NULL;
	t->dataLen = 0;
	t->newPtrPos = 0;

	aData = GetEntireStreamIntoMemory(in);

	if (in->decrypted == false)
	{
		if (TransformData( t, transform_decrypt, aData, dataLen ) != 0) {
			tsi_DeAllocMem( mem, t );
			return NULL;
		}
#ifndef ROM_BASED_T1
#ifdef  ENABLE_NON_RAM_STREAM
		if ((in->privateBase   == NULL &&
			 in->ReadToRamFunc != NULL) ||
			(in->privateBase   != NULL &&
			 in->ReadToRamFunc == NULL) )
#endif
		{
			
			in->decrypted = true;
		}
#endif
	}
	else
	{
	uint8 *p;
		t->dataInPtr		= aData;
		t->decryptedData	= aData;
		t->dataLen			= dataLen;
		p = tsi_T1Find( t, (const uint8*)"ntfile eexec", 0, dataLen);
		t->eexecGO			= (int32)(p - t->decryptedData);
	}

	t->charCode			= NULL;
	t->adobeCode		= NULL;
	t->charData			= NULL;
	t->subrsData		= NULL;
	t->charstringsGO	= t->dataLen;
	t->eexecGO			= 0;

	t->T1_StringsHash	= NULL;
#if defined (ENABLE_T1) && defined (ENABLE_T1_FORCE_ENCODING)
	t->forceEncoding	= (uint16)FF_T1_DEFAULT_ENCODING;
#endif 

	BuildCMAP( t );
	BuildSubrs( t );

	t->lenIV = (int16)tsi_T1GetParam( t, (const uint8*)"/lenIV ", 4 );

	BuildMetricsEtc( t );

	return t; 
}


void tsi_DeleteT1Class( T1Class *t )
{
	if ( t != NULL ) {
		
		Delete_GlyphClass( t->glyph );

		if ( t->decryptedData != t->dataInPtr )
		{
			tsi_DeAllocMem( t->mem, (void*)t->decryptedData );
		}

		tsi_DeAllocMem( t->mem, (void*)t->charCode );
		tsi_DeAllocMem( t->mem, (void*)t->adobeCode );
		tsi_DeAllocMem( t->mem, (void*)t->charData );
		tsi_DeAllocMem( t->mem, (void*)t->subrsData );
		Delete_hashClass( t->T1_StringsHash );
		tsi_DeAllocMem( t->mem, (void*)t );
	}
}

void tsi_T1ListChars(void *userArg, T1Class *t, void *ctxPtr, int ListCharsFn(void *userArg, void *p, uint16 code))
{
int ii;
int checkStop = 0;

	for (ii = 0; !checkStop && (ii < t->NumCharStrings); ii++)
	{
		if (t->charCode[ii] != 0xffff)
			checkStop = ListCharsFn(userArg, ctxPtr, t->charCode[ii]);
	}
}


uint16 tsi_T1PSName2CharCode( T1Class *t, int8 *PSName)
{
int found;
uint16 ccode;

	found = get_using_str_hashClass( t->T1_StringsHash, PSName, &ccode );
	if (!found)
		ccode = 0;

	return ccode;
}

#endif 


#ifdef ENABLE_CFF

typedef struct
{
	SIDCode sid;
	int8 *StdStringName;
} SIDKeyPair;


static const uint8* const StdSIDStrings[nStdStrings] =
{
	(uint8*)".notdef",
	(uint8*)"space",
	(uint8*)"exclam",
	(uint8*)"quotedbl",
	(uint8*)"numbersign",
	(uint8*)"dollar",
	(uint8*)"percent",
	(uint8*)"ampersand",
	(uint8*)"quoteright",
	(uint8*)"parenleft",
	(uint8*)"parenright",
	(uint8*)"asterisk",
	(uint8*)"plus",
	(uint8*)"comma",
	(uint8*)"hyphen",
	(uint8*)"period",
	(uint8*)"slash",
	(uint8*)"zero",
	(uint8*)"one",
	(uint8*)"two",
	(uint8*)"three",
	(uint8*)"four",
	(uint8*)"five",
	(uint8*)"six",
	(uint8*)"seven",
	(uint8*)"eight",
	(uint8*)"nine",
	(uint8*)"colon",
	(uint8*)"semicolon",
	(uint8*)"less",
	(uint8*)"equal",
	(uint8*)"greater",
	(uint8*)"question",
	(uint8*)"at",
	(uint8*)"A",
	(uint8*)"B",
	(uint8*)"C",
	(uint8*)"D",
	(uint8*)"E",
	(uint8*)"F",
	(uint8*)"G",
	(uint8*)"H",
	(uint8*)"I",
	(uint8*)"J",
	(uint8*)"K",
	(uint8*)"L",
	(uint8*)"M",
	(uint8*)"N",
	(uint8*)"O",
	(uint8*)"P",
	(uint8*)"Q",
	(uint8*)"R",
	(uint8*)"S",
	(uint8*)"T",
	(uint8*)"U",
	(uint8*)"V",
	(uint8*)"W",
	(uint8*)"X",
	(uint8*)"Y",
	(uint8*)"Z",
	(uint8*)"bracketleft",
	(uint8*)"backslash",
	(uint8*)"bracketright",
	(uint8*)"asciicircum",
	(uint8*)"underscore",
	(uint8*)"quoteleft",
	(uint8*)"a",
	(uint8*)"b",
	(uint8*)"c",
	(uint8*)"d",
	(uint8*)"e",
	(uint8*)"f",
	(uint8*)"g",
	(uint8*)"h",
	(uint8*)"i",
	(uint8*)"j",
	(uint8*)"k",
	(uint8*)"l",
	(uint8*)"m",
	(uint8*)"n",
	(uint8*)"o",
	(uint8*)"p",
	(uint8*)"q",
	(uint8*)"r",
	(uint8*)"s",
	(uint8*)"t",
	(uint8*)"u",
	(uint8*)"v",
	(uint8*)"w",
	(uint8*)"x",
	(uint8*)"y",
	(uint8*)"z",
	(uint8*)"braceleft",
	(uint8*)"bar",
	(uint8*)"braceright",
	(uint8*)"asciitilde",
	(uint8*)"exclamdown",
	(uint8*)"cent",
	(uint8*)"sterling",
	(uint8*)"fraction",
	(uint8*)"yen",
	(uint8*)"florin",
	(uint8*)"section",
	(uint8*)"currency",
	(uint8*)"quotesingle",
	(uint8*)"quotedblleft",
	(uint8*)"guillemotleft",
	(uint8*)"guilsinglleft",
	(uint8*)"guilsinglright",
	(uint8*)"fi",
	(uint8*)"fl",
	(uint8*)"endash",
	(uint8*)"dagger",
	(uint8*)"daggerdbl",
	(uint8*)"periodcentered",
	(uint8*)"paragraph",
	(uint8*)"bullet",
	(uint8*)"quotesinglbase",
	(uint8*)"quotedblbase",
	(uint8*)"quotedblright",
	(uint8*)"guillemotright",
	(uint8*)"ellipsis",
	(uint8*)"perthousand",
	(uint8*)"questiondown",
	(uint8*)"grave",
	(uint8*)"acute",
	(uint8*)"circumflex",
	(uint8*)"tilde",
	(uint8*)"macron",
	(uint8*)"breve",
	(uint8*)"dotaccent",
	(uint8*)"dieresis",
	(uint8*)"ring",
	(uint8*)"cedilla",
	(uint8*)"hungarumlaut",
	(uint8*)"ogonek",
	(uint8*)"caron",
	(uint8*)"emdash",
	(uint8*)"AE",
	(uint8*)"ordfeminine",
	(uint8*)"Lslash",
	(uint8*)"Oslash",
	(uint8*)"OE",
	(uint8*)"ordmasculine",
	(uint8*)"ae",
	(uint8*)"dotlessi",
	(uint8*)"lslash",
	(uint8*)"oslash",
	(uint8*)"oe",
	(uint8*)"germandbls",
	(uint8*)"onesuperior",
	(uint8*)"logicalnot",
	(uint8*)"mu",
	(uint8*)"trademark",
	(uint8*)"Eth",
	(uint8*)"onehalf",
	(uint8*)"plusminus",
	(uint8*)"Thorn",
	(uint8*)"onequarter",
	(uint8*)"divide",
	(uint8*)"brokenbar",
	(uint8*)"degree",
	(uint8*)"thorn",
	(uint8*)"threequarters",
	(uint8*)"twosuperior",
	(uint8*)"registered",
	(uint8*)"minus",
	(uint8*)"eth",
	(uint8*)"multiply",
	(uint8*)"threesuperior",
	(uint8*)"copyright",
	(uint8*)"Aacute",
	(uint8*)"Acircumflex",
	(uint8*)"Adieresis",
	(uint8*)"Agrave",
	(uint8*)"Aring",
	(uint8*)"Atilde",
	(uint8*)"Ccedilla",
	(uint8*)"Eacute",
	(uint8*)"Ecircumflex",
	(uint8*)"Edieresis",
	(uint8*)"Egrave",
	(uint8*)"Iacute",
	(uint8*)"Icircumflex",
	(uint8*)"Idieresis",
	(uint8*)"Igrave",
	(uint8*)"Ntilde",
	(uint8*)"Oacute",
	(uint8*)"Ocircumflex",
	(uint8*)"Odieresis",
	(uint8*)"Ograve",
	(uint8*)"Otilde",
	(uint8*)"Scaron",
	(uint8*)"Uacute",
	(uint8*)"Ucircumflex",
	(uint8*)"Udieresis",
	(uint8*)"Ugrave",
	(uint8*)"Yacute",
	(uint8*)"Ydieresis",
	(uint8*)"Zcaron",
	(uint8*)"aacute",
	(uint8*)"acircumflex",
	(uint8*)"adieresis",
	(uint8*)"agrave",
	(uint8*)"aring",
	(uint8*)"atilde",
	(uint8*)"ccedilla",
	(uint8*)"eacute",
	(uint8*)"ecircumflex",
	(uint8*)"edieresis",
	(uint8*)"egrave",
	(uint8*)"iacute",
	(uint8*)"icircumflex",
	(uint8*)"idieresis",
	(uint8*)"igrave",
	(uint8*)"ntilde",
	(uint8*)"oacute",
	(uint8*)"ocircumflex",
	(uint8*)"odieresis",
	(uint8*)"ograve",
	(uint8*)"otilde",
	(uint8*)"scaron",
	(uint8*)"uacute",
	(uint8*)"ucircumflex",
	(uint8*)"udieresis",
	(uint8*)"ugrave",
	(uint8*)"yacute",
	(uint8*)"ydieresis",
	(uint8*)"zcaron",
	(uint8*)"exclamsmall",
	(uint8*)"Hungarumlautsmall",
	(uint8*)"dollaroldstyle",
	(uint8*)"dollarsuperior",
	(uint8*)"ampersandsmall",
	(uint8*)"Acutesmall",
	(uint8*)"parenleftsuperior",
	(uint8*)"parenrightsuperior",
	(uint8*)"twodotenleader",
	(uint8*)"onedotenleader",
	(uint8*)"zerooldstyle",
	(uint8*)"oneoldstyle",
	(uint8*)"twooldstyle",
	(uint8*)"threeoldstyle",
	(uint8*)"fouroldstyle",
	(uint8*)"fiveoldstyle",
	(uint8*)"sixoldstyle",
	(uint8*)"sevenoldstyle",
	(uint8*)"eightoldstyle",
	(uint8*)"nineoldstyle",
	(uint8*)"commasuperior",
	(uint8*)"threequartersemdash",
	(uint8*)"periodsuperior",
	(uint8*)"questionsmall",
	(uint8*)"asuperior",
	(uint8*)"bsuperior",
	(uint8*)"centsuperior",
	(uint8*)"dsuperior",
	(uint8*)"esuperior",
	(uint8*)"isuperior",
	(uint8*)"lsuperior",
	(uint8*)"msuperior",
	(uint8*)"nsuperior",
	(uint8*)"osuperior",
	(uint8*)"rsuperior",
	(uint8*)"ssuperior",
	(uint8*)"tsuperior",
	(uint8*)"ff",
	(uint8*)"ffi",
	(uint8*)"ffl",
	(uint8*)"parenleftinferior",
	(uint8*)"parenrightinferior",
	(uint8*)"Circumflexsmall",
	(uint8*)"hyphensuperior",
	(uint8*)"Gravesmall",
	(uint8*)"Asmall",
	(uint8*)"Bsmall",
	(uint8*)"Csmall",
	(uint8*)"Dsmall",
	(uint8*)"Esmall",
	(uint8*)"Fsmall",
	(uint8*)"Gsmall",
	(uint8*)"Hsmall",
	(uint8*)"Ismall",
	(uint8*)"Jsmall",
	(uint8*)"Ksmall",
	(uint8*)"Lsmall",
	(uint8*)"Msmall",
	(uint8*)"Nsmall",
	(uint8*)"Osmall",
	(uint8*)"Psmall",
	(uint8*)"Qsmall",
	(uint8*)"Rsmall",
	(uint8*)"Ssmall",
	(uint8*)"Tsmall",
	(uint8*)"Usmall",
	(uint8*)"Vsmall",
	(uint8*)"Wsmall",
	(uint8*)"Xsmall",
	(uint8*)"Ysmall",
	(uint8*)"Zsmall",
	(uint8*)"colonmonetary",
	(uint8*)"onefitted",
	(uint8*)"rupiah",
	(uint8*)"Tildesmall",
	(uint8*)"exclamdownsmall",
	(uint8*)"centoldstyle",
	(uint8*)"Lslashsmall",
	(uint8*)"Scaronsmall",
	(uint8*)"Zcaronsmall",
	(uint8*)"Dieresissmall",
	(uint8*)"Brevesmall",
	(uint8*)"Caronsmall",
	(uint8*)"Dotaccentsmall",
	(uint8*)"Macronsmall",
	(uint8*)"figuredash",
	(uint8*)"hypheninferior",
	(uint8*)"Ogoneksmall",
	(uint8*)"Ringsmall",
	(uint8*)"Cedillasmall",
	(uint8*)"questiondownsmall",
	(uint8*)"oneeighth",
	(uint8*)"threeeighths",
	(uint8*)"fiveeighths",
	(uint8*)"seveneighths",
	(uint8*)"onethird",
	(uint8*)"twothirds",
	(uint8*)"zerosuperior",
	(uint8*)"foursuperior",
	(uint8*)"fivesuperior",
	(uint8*)"sixsuperior",
	(uint8*)"sevensuperior",
	(uint8*)"eightsuperior",
	(uint8*)"ninesuperior",
	(uint8*)"zeroinferior",
	(uint8*)"oneinferior",
	(uint8*)"twoinferior",
	(uint8*)"threeinferior",
	(uint8*)"fourinferior",
	(uint8*)"fiveinferior",
	(uint8*)"sixinferior",
	(uint8*)"seveninferior",
	(uint8*)"eightinferior",
	(uint8*)"nineinferior",
	(uint8*)"centinferior",
	(uint8*)"dollarinferior",
	(uint8*)"periodinferior",
	(uint8*)"commainferior",
	(uint8*)"Agravesmall",
	(uint8*)"Aacutesmall",
	(uint8*)"Acircumflexsmall",
	(uint8*)"Atildesmall",
	(uint8*)"Adieresissmall",
	(uint8*)"Aringsmall",
	(uint8*)"AEsmall",
	(uint8*)"Ccedillasmall",
	(uint8*)"Egravesmall",
	(uint8*)"Eacutesmall",
	(uint8*)"Ecircumflexsmall",
	(uint8*)"Edieresissmall",
	(uint8*)"Igravesmall",
	(uint8*)"Iacutesmall",
	(uint8*)"Icircumflexsmall",
	(uint8*)"Idieresissmall",
	(uint8*)"Ethsmall",
	(uint8*)"Ntildesmall",
	(uint8*)"Ogravesmall",
	(uint8*)"Oacutesmall",
	(uint8*)"Ocircumflexsmall",
	(uint8*)"Otildesmall",
	(uint8*)"Odieresissmall",
	(uint8*)"OEsmall",
	(uint8*)"Oslashsmall",
	(uint8*)"Ugravesmall",
	(uint8*)"Uacutesmall",
	(uint8*)"Ucircumflexsmall",
	(uint8*)"Udieresissmall",
	(uint8*)"Yacutesmall",
	(uint8*)"Thornsmall",
	(uint8*)"Ydieresissmall",
	(uint8*)"001.000",
	(uint8*)"001.001",
	(uint8*)"001.002",
	(uint8*)"001.003",
	(uint8*)"Black",
	(uint8*)"Bold",
	(uint8*)"Book",
	(uint8*)"Light",
	(uint8*)"Medium",
	(uint8*)"Regular",
	(uint8*)"Roman",
	(uint8*)"Semibold"
};


static void ShellSortT2Cmap(cmap_t *pairs, int32 num_pair);
static uint8 BSearchCTbl ( CFFClass *t, uint16 *indexPtr, uint16 theValue);
static CFFClass *_tsi_NewCFFClass( tsiMemObject *mem, InputStream *in, int32 fontNum, uint8 isOpenType, uint32 cffOffset);

static int T2stringsAreEqual( void *privptr, uint8 *str, uint16 n);


static uint32 ReadOfffset1( InputStream *in )
{
	return ReadUnsignedByteMacro( in ); 
}

static uint32 ReadOfffset2( InputStream *in )
{
	uint32 offset = ReadUnsignedByteMacro( in );
	offset <<= 8;
	offset  |= ReadUnsignedByteMacro( in );
	return offset; 
}

static uint32 ReadOfffset3( InputStream *in )
{
	uint32 offset = ReadUnsignedByteMacro( in );
	offset <<= 8;
	offset  |= ReadUnsignedByteMacro( in );
	offset <<= 8;
	offset  |= ReadUnsignedByteMacro( in );
	return offset; 
}

static uint32 ReadOfffset4( InputStream *in )
{
	uint32 offset = ReadUnsignedByteMacro( in );
	offset <<= 8;
	offset  |= ReadUnsignedByteMacro( in );
	offset <<= 8;
	offset  |= ReadUnsignedByteMacro( in );
	offset <<= 8;
	offset  |= ReadUnsignedByteMacro( in );
	return offset; 
}

typedef uint32 (*PF_READ_OFFSET) ( InputStream *in );

static PF_READ_OFFSET GetOffsetFunction( OffSize offSize )
{
	PF_READ_OFFSET f;

	CLIENT_ASSERT( offSize >= 1 && offSize <= 4 );
	if ( offSize == 1 ) {
		f = ReadOfffset1;
	} else if ( offSize == 2 ) {
		f = ReadOfffset2;
	} else if ( offSize == 3 ) {
		f = ReadOfffset3;
	} else {
		f = ReadOfffset4;
	}

	return f;
}

#define READ_SID(in) ((SIDCode)ReadInt16( in ))
#define MAX_REAL_STRING_LEN 64

#define IS_OPERATOR( v1 )	(v1 <= 27 || v1 == 31 )
#define IS_NUMBER( v1 )		(v1 >  27 && v1 != 31 )

static F16Dot16 READ_REAL(  InputStream *in )
{
	uint8 nibble[2];
	int i;
	int32 len;

	int8 pRealString[MAX_REAL_STRING_LEN + 1];

	for (len = 0;;)
	{
		nibble[0] = ReadUnsignedByteMacro( in );
		nibble[1] = (uint8)(nibble[0] & 0x0f);
		nibble[0] = (uint8)((nibble[0] & 0xf0) >> 4);
		for (i = 0; i < 2; i++)
		{
			switch (nibble[i])
			{
			case 0xa: 
				CLIENT_ASSERT( len < MAX_REAL_STRING_LEN );
				pRealString[len++] = '.';
				break;

			case 0xb: 
				CLIENT_ASSERT( len < MAX_REAL_STRING_LEN );
				pRealString[len++] = 'E';
				break;

			case 0xc: 
				CLIENT_ASSERT( len < MAX_REAL_STRING_LEN - 1 );
				pRealString[len++] = 'E';
				pRealString[len++] = '-';
				break;

			case 0xd: 
				break;

			case 0xe: 
				CLIENT_ASSERT( len < MAX_REAL_STRING_LEN );
				pRealString[len++] = '-';
				break;

			case 0xf: 
				pRealString[len] = '\0';
				return ATOFixed( (uint8*)pRealString, 0 );

			default: 
				CLIENT_ASSERT( len < MAX_REAL_STRING_LEN );
				pRealString[len++] = (int8)('0' + (int8)nibble[i]);
			}
		}
	}
}


static int32 READ_INTEGER( int32 v1, InputStream *in )
{
	int32 num = 0;
	int32 v2;

	if ( v1 == 28 ) {
		num   = ReadUnsignedByteMacro( in );
		num <<= 8;
		num  |= ReadUnsignedByteMacro( in );
	} else if ( v1 == 29 ) {
		num   = ReadUnsignedByteMacro( in );
		num <<= 8;
		num  |= ReadUnsignedByteMacro( in );
		num <<= 8;
		num  |= ReadUnsignedByteMacro( in );
		num <<= 8;
		num  |= ReadUnsignedByteMacro( in );
	} else {
		CLIENT_ASSERT( v1 >= 32 );

		if ( v1 <= 246 ) {
			num = v1 - 139;					 
		} else if ( v1 <= 250 ) {
			v2 = ReadUnsignedByteMacro( in );
			num = ((v1-247)*256) + v2 + 108;	
		} else if ( v1 <= 254 ) {
			v2 = ReadUnsignedByteMacro( in );
			num = -((v1-251)*256) - v2 - 108;	
		} else {
			CLIENT_ASSERT( false );
		}
	}
	return num; 
}


static CFFIndexClass *tsi_NewCFFIndexClass( tsiMemObject *mem, InputStream *in )
{
	register CFFIndexClass *t = (CFFIndexClass *)tsi_AllocMem( mem, sizeof( CFFIndexClass ) );
	PF_READ_OFFSET ReadOfffset;
	int i, max;

	t->mem			= mem;
	t->offsetArray	= NULL;

	t->count		= (Card16)ReadInt16( in );
	if ( t->count != 0 ) {
		t->offSize		= ReadUnsignedByteMacro( in );
		t->offsetArray	= (uint32 *)tsi_AllocMem( mem, sizeof( uint32 ) * (t->count + 1) );
		ReadOfffset		= GetOffsetFunction( t->offSize );

		max = t->count; 
		for ( i = 0; i <= max; i++ ) {
			t->offsetArray[i] = ReadOfffset( in );
		}
		
		t->baseDataOffset = Tell_InputStream( in ) - 1;
		

		
		Seek_InputStream( in, t->baseDataOffset + t->offsetArray[t->count] );
	}
	return t; 
}

static uint8 *tsi_GetCFFData( CFFIndexClass *t, InputStream *in, int32 n )
{
	uint8 *p = NULL;
	if ( n >= 0 && n < t->count ) {
		uint32 length;
		uint32 oldPos = Tell_InputStream( in );
		Seek_InputStream(in, t->baseDataOffset + t->offsetArray[n] );
		length =  t->offsetArray[n+1] -  t->offsetArray[n];
		p = (uint8 *)tsi_AllocMem( t->mem, length + 2 );
		ReadSegment( in, p, (int32)length);
		p[length+0] = 0;	
		p[length+1] = 0;
		Seek_InputStream(in, oldPos );
	}
	return p; 
}

static void tsi_DeleteCFFIndexClass( CFFIndexClass *t )
{
	if ( t != NULL ) {
		tsi_DeAllocMem( t->mem, (void*)t->offsetArray );
		tsi_DeAllocMem( t->mem, (void*)t );
	}
}

uint8 *GetT2NameProperty( CFFClass *t, uint16 languageID, uint16 nameID )
{
	UNUSED(languageID);
	if ( nameID == 4 && t->name != NULL ) {
		return  tsi_GetCFFData( t->name, t->in, t->fontNum );
	}
	return NULL; 
}

#if 0

static void tsi_ParsePrivateDictData( CFFClass *t )
{
	InputStream *in = t->in;
	uint32  limit, savepos;
	int32 stack[ CFF_MAX_STACK ];
	int32 number, stackCount = 0;

	savepos = Tell_InputStream( in );

	
	t->privateDictData.Subr = 0;
	t->privateDictData.SubrOffset = 0;
	t->privateDictData.defaultWidthX = 0;
	t->privateDictData.nominalWidthX = 0;

	Seek_InputStream( in, t->cffOffset + (uint32)t->topDictData.PrivateDictOffset );
	limit = (uint32)(t->cffOffset + t->topDictData.PrivateDictOffset + t->topDictData.PrivateDictSize);
	while ( (Tell_InputStream( in )) < limit ) {
		uint8 v1 ;

		v1 = ReadUnsignedByteMacro( in );
		if ( IS_NUMBER( v1 ) ) {
			if ( v1 == 30 ) {
				number = READ_REAL( in );
			} else {
				number = READ_INTEGER( v1, in );
			}
			CLIENT_ASSERT( stackCount < CFF_MAX_STACK );
			stack[ stackCount++ ] = number;
		} else {
			if ( v1 == 12 ) {
				
			} else {
				
				switch ( v1 ) {
					case 19:	t->privateDictData.Subr = stack[0];
						break; 
					case 20:	t->privateDictData.defaultWidthX = stack[0];
						break; 
					case 21:	t->privateDictData.nominalWidthX = stack[0];
						break; 
					default:
						break; 
				}
			}
			stackCount = 0;
		}
	}
	if ( t->privateDictData.Subr != 0 ) {
		t->privateDictData.SubrOffset = (int32)t->cffOffset + t->topDictData.PrivateDictOffset + t->privateDictData.Subr;
	}
	Seek_InputStream( in, savepos );
}
#endif

static void tsi_ParsePrivateDictData( CFFClass *t, TopDictInfo *topDictData, PrivateDictInfo *privateDictData )
{
	InputStream *in = t->in;
	uint32  limit, savepos;
	int32 stack[ CFF_MAX_STACK ];
	int32 number, stackCount = 0;

	savepos = Tell_InputStream( in );

	
	privateDictData->Subr = 0;
	privateDictData->SubrOffset = 0;
	privateDictData->defaultWidthX = 0;
	privateDictData->nominalWidthX = 0;

	Seek_InputStream( in, t->cffOffset + (uint32)topDictData->PrivateDictOffset );
	limit = (uint32)(t->cffOffset + topDictData->PrivateDictOffset + topDictData->PrivateDictSize);
	while ( (Tell_InputStream( in )) < limit ) {
		uint8 v1 ;

		v1 = ReadUnsignedByteMacro( in );
		if ( IS_NUMBER( v1 ) ) {
			if ( v1 == 30 ) {
				number = READ_REAL( in );
			} else {
				number = READ_INTEGER( v1, in );
			}
			CLIENT_ASSERT( stackCount < CFF_MAX_STACK );
			stack[ stackCount++ ] = number;
		} else {
			if ( v1 == 12 ) {
				
			} else {
				
				switch ( v1 ) {
					case 19:	privateDictData->Subr = stack[0];
						break; 
					case 20:	privateDictData->defaultWidthX = stack[0];
						break; 
					case 21:	privateDictData->nominalWidthX = stack[0];
						break; 
					default:
						break; 
				}
			}
			stackCount = 0;
		}
	}
	if ( privateDictData->Subr != 0 ) {
		privateDictData->SubrOffset = (int32)t->cffOffset + topDictData->PrivateDictOffset + privateDictData->Subr;
	}
	Seek_InputStream( in, savepos );
}

static void tsi_ParseCFFTopDict( CFFIndexClass *t, InputStream *in, TopDictInfo *topDictData, int32 n )
{
	uint32 limit, savepos;
	int32 stack[ CFF_MAX_STACK ];
	int32 number, stackCount = 0;

	savepos = Tell_InputStream( in );

	
	topDictData->bbox_xmax = 0;
	topDictData->bbox_xmin = 0;
	topDictData->bbox_ymax = 0;
	topDictData->bbox_ymin = 0;

	topDictData->italicAngle = 0;
	topDictData->UnderlinePosition  = -100;
	topDictData->UnderlineThickness =   50;
	topDictData->PaintType			=    0;

	topDictData->m00 = ONE16Dot16;
	topDictData->m01 = 0;
	topDictData->m10 = 0;
	topDictData->m11 = ONE16Dot16;

	topDictData->charset			= 0;
	topDictData->Encoding			= 0;
	topDictData->Charstrings		= 0;
	topDictData->CharstringType		= 2;
	topDictData->PrivateDictSize	= 0;
	topDictData->PrivateDictOffset	= 0;

	topDictData->numAxes			= 0;
	topDictData->numMasters			= 1;
	topDictData->lenBuildCharArray	= 0;
	topDictData->buildCharArray		= NULL;
	topDictData->isFixedPitch		= 0;
	topDictData->isCIDKeyed			= false;
	topDictData->StrokeWidth		= 0;
	topDictData->XUID				= NULL;

	topDictData->ROSRegistry		= 0;
	topDictData->ROSOrdering		= 0;
	topDictData->ROSSupplement		= 0;
	topDictData->CIDFontVersion		= 0;
	topDictData->CIDFontRevision	= 0;
	topDictData->CIDFontType		= 0;
	topDictData->CIDCount			= 8720;
	topDictData->UIDBase			= 0;
	topDictData->FDArray			= 0;
	topDictData->FDSelect			= 0;
	topDictData->FontName			= 0;

	Seek_InputStream( in, t->baseDataOffset + t->offsetArray[n] );

	limit = t->baseDataOffset + t->offsetArray[n+1];
	while ( (Tell_InputStream( in )) < limit ) {
		uint8 v1, v2;

		v1 = ReadUnsignedByteMacro( in );
		if ( IS_NUMBER( v1 ) ) {
			if ( v1 == 30 ) {
				number = READ_REAL( in );
			} else {
				number = READ_INTEGER( v1, in );
			}
			CLIENT_ASSERT( stackCount < CFF_MAX_STACK );
			stack[ stackCount++ ] = number;
		} else {
			int loop;
			if ( v1 == 12 ) {
				v2 = ReadUnsignedByteMacro( in );
				switch ( v2 ) {
					case 0:
						topDictData->Copyright = (uint16)stack[0];
						break; 
					case 1:
						topDictData->isFixedPitch = (uint32)stack[0];
						break; 
					case 2:
						topDictData->italicAngle = stack[0];
						break; 
					case 3:
						topDictData->UnderlinePosition = stack[0];
						break; 
					case 4:
						topDictData->UnderlineThickness = stack[0];
						break; 
					case 5:
						topDictData->PaintType = stack[0];
						break; 
					case 6:
						topDictData->CharstringType = (uint8)stack[0];
						break; 
					case 24: 
						topDictData->numAxes = stackCount - 4;
						CLIENT_ASSERT( topDictData->numAxes <= 16 );
						topDictData->numMasters = (int)stack[0];
						
						for ( loop = 0; loop < topDictData->numAxes; loop ++ ) {
							topDictData->defaultWeight[loop] = stack[1+loop];
						}
						topDictData->lenBuildCharArray = (int)stack[1 + topDictData->numAxes + 0];
						topDictData->buildCharArray    = (F16Dot16 *)tsi_AllocMem( t->mem, topDictData->lenBuildCharArray * sizeof(F16Dot16) );
						topDictData->NDV = (uint16)stack[1 + topDictData->numAxes + 1];
						topDictData->CDV = (uint16)stack[1 + topDictData->numAxes + 2];
					case 7: 
						topDictData->m00 = util_FixMul( stack[0], 1000L  << 16  );
						topDictData->m10 = util_FixMul( stack[1], 1000L  << 16  );
						topDictData->m01 = util_FixMul( stack[2], 1000L  << 16  );
						topDictData->m11 = util_FixMul( stack[3], 1000L  << 16  );
						break; 
					case 8:
						topDictData->StrokeWidth = stack[0];
						break; 
					case 30: 
						topDictData->isCIDKeyed    = true;
						topDictData->ROSRegistry   = (uint16)stack[0];
						topDictData->ROSOrdering   = (uint16)stack[1];
						topDictData->ROSSupplement = stack[2];
						break;
					case 31: 
						topDictData->CIDFontVersion = stack[0];
						break;
					case 32: 
						topDictData->CIDFontRevision = stack[0];
						break;
					case 33: 
						topDictData->CIDFontType = stack[0];
						break;
					case 34: 
						topDictData->CIDCount = stack[0];
						break;
					case 35: 
						topDictData->UIDBase = stack[0];
						break;
					case 36: 
						topDictData->FDArray = stack[0];
						break;
					case 37: 
						topDictData->FDSelect = stack[0];
						break;
					case 38: 
						topDictData->FontName = (uint16)stack[0];
						break;
					default:
						break; 
				}
			} else {
				
				switch ( v1 ) {
					case 0:
						topDictData->version = (uint16)stack[0];
						break; 
					case 1:
						topDictData->Notice = (uint16)stack[0];
						break; 
					case 2:
						topDictData->FullName = (uint16)stack[0];
						break; 
					case 3:
						topDictData->FamilyName = (uint16)stack[0];
						break; 
					case 4:
						topDictData->Weight = (uint16)stack[0];
						break; 
					case 5:
						topDictData->bbox_xmin = stack[0];
						topDictData->bbox_ymin = stack[1];
						topDictData->bbox_xmax = stack[2];
						topDictData->bbox_ymax = stack[3];
						break; 
					case 13:
						topDictData->UniqueId = stack[0];
						break; 
					case 14: 
						topDictData->XUID = (int32*)tsi_AllocMem( t->mem, stackCount * sizeof(int32));
						for (loop = 0; loop < stackCount; loop++) {
							topDictData->XUID[loop] = stack[loop];
						}
						break; 
					case 15:
						topDictData->charset = stack[0];
						break; 
					case 16:
						topDictData->Encoding = stack[0];
						break; 
					case 17:
						topDictData->Charstrings = stack[0];
						break; 
					case 18:
						topDictData->PrivateDictSize	= stack[0];
						topDictData->PrivateDictOffset	= stack[1];
						break; 
					default:
						break; 
				}
			}
			stackCount = 0;
		}
	}

	Seek_InputStream( in, savepos );
}

static void Type2BuildChar( CFFClass *t, InputStream *in, int byteCount, int nestingLevel )
{
	register int  pos, v1, v2;
	uint32 endpos = (Tell_InputStream( in ) + byteCount);

	register F16Dot16	 x = t->x; 
	register F16Dot16	 y = t->y;
	register F16Dot16	 *gStackValues	 = t->gStackValues; 
	register int32		 gNumStackValues = t->gNumStackValues; 

	

	while ( (Tell_InputStream( in )) < endpos  ) {
		v1 = ReadUnsignedByteMacro( in );
		if ( v1 < 32 ) {
			LOG_CMD( "cmd", v1 );
			LOG_CMD( "#stack", gNumStackValues );
			
			switch( v1 ) {

			

			case  1:	
			case  3:	
				LOG_CMD( (v1 == 1 ? "hstem" : "vstem"), gNumStackValues );
				CLIENT_ASSERT( gNumStackValues >= 2 );
				
				pos = 0;
				if ( !t->widthDone && (gNumStackValues & 1) ) {
					t->widthDone	= true;
					t->awx		= t->privateDictData->nominalWidthX + (gStackValues[ pos++ ]>>16);
				}
				t->numStemHints += (gNumStackValues-pos)/2;
				t->stkClrOpCalled = true;
				gNumStackValues  = 0; 
				break;

			

			case  4:	
				LOG_CMD( "vmoveto", gNumStackValues );
				pos = 0;
				if ( !t->widthDone && gNumStackValues > 1 ) {
					t->widthDone	= true;
					t->awx		= t->privateDictData->nominalWidthX + (gStackValues[ pos++ ]>>16);
				}
				CLIENT_ASSERT( gNumStackValues > pos );
				y += gStackValues[ pos ];
				t->stkClrOpCalled = true;
				gNumStackValues = 0; 
				if ( t->pointAdded ) {
					glyph_CloseContour( t->glyph );
				}
				break;

			case  5:	
				LOG_CMD( "rlineto", gNumStackValues );
				CLIENT_ASSERT( gNumStackValues >= 2 );
				glyph_StartLine( t->glyph, x>>16, y>>16 );
				for ( pos = 0; pos < gNumStackValues; ) {
					x += gStackValues[ pos++ ];
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
				}
				t->pointAdded   = 1;
				gNumStackValues = 0; 
				break;

			case  6:	
				LOG_CMD( "hlineto", gNumStackValues );
				CLIENT_ASSERT( gNumStackValues >= 1 );
				glyph_StartLine( t->glyph, x>>16, y>>16 );
				for ( pos = 0; pos < gNumStackValues; ) {
					x += gStackValues[ pos++ + 0 ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
					if ( pos >= gNumStackValues )
						break; 
					y += gStackValues[ pos++ + 0 ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
				}
				t->pointAdded   = 1;
				gNumStackValues = 0; 
				break;

			case  7:	
				LOG_CMD( "vlineto", gNumStackValues );
				CLIENT_ASSERT( gNumStackValues >= 1 );
				glyph_StartLine( t->glyph, x>>16, y>>16 );
				for ( pos = 0; pos < gNumStackValues; ) {
					y += gStackValues[ pos++ + 0 ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
					if ( pos >= gNumStackValues )
						break; 
					x += gStackValues[ pos++ + 0 ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
				}
				t->pointAdded   = 1;
				gNumStackValues = 0; 
				break;

			case  8:	
				LOG_CMD( "rrcurveto", gNumStackValues );
				CLIENT_ASSERT( gNumStackValues >= 6 );
				gNumStackValues = (gNumStackValues / 6) * 6;
				glyph_StartLine( t->glyph, x>>16, y>>16 );
				for ( pos = 0; pos < gNumStackValues; ) {
					x += gStackValues[ pos++ ];
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
					x += gStackValues[ pos++ ];
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
					x += gStackValues[ pos++ ];
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
				}
				t->pointAdded   = 1;
				gNumStackValues = 0; 
				break;

			

			case 29:	
			case 10:	
				CLIENT_ASSERT( gNumStackValues >= 1 );
				gNumStackValues -= 1;
				{
					int32 fnum = gStackValues[ gNumStackValues + 0 ] >> 16; 
					int32 savepos;
					int32 fByteCount;
					CFFIndexClass *subr;

					if ( v1 == 10 ) {
						LOG_CMD( "callsubr", gNumStackValues );
						fnum = fnum + t->lSubrBias;
						subr = t->lSubr;
					} else {
						LOG_CMD( "callgsubr", gNumStackValues );
						fnum = fnum + t->gSubrBias;
						subr = t->gSubr;
					}

					if ( subr != NULL && fnum >= 0 && fnum < subr->count ) {

						savepos = (int32)Tell_InputStream( in );
						Seek_InputStream( t->in, subr->baseDataOffset + subr->offsetArray[ fnum ] );
						fByteCount = (int32)(subr->offsetArray[ fnum + 1 ] - subr->offsetArray[ fnum ]);
						LOG_CMD("***callsubr number =  ", fnum);
						LOG_CMD("***callsubr fByteCount = ", fByteCount);
						LOG_CMD("***BEGIN CALL = ", fnum );
						if ( fByteCount > 0 && nestingLevel < 15 ) {
							
							t->x = x;
							t->y = y;
							t->gNumStackValues = gNumStackValues;
							Type2BuildChar( t, in, fByteCount, nestingLevel+1 );
							
							x = t->x;
							y = t->y;
							gNumStackValues = t->gNumStackValues;
						}
						LOG_CMD("***END CALL = ", fnum );
						Seek_InputStream( t->in, (uint32)savepos );
					}
					CLIENT_ASSERT( gNumStackValues >= 0 );
					CLIENT_ASSERT( gNumStackValues <= CFF_MAX_STACK );
				}
				break;

			case 11:	
				LOG_CMD( "return", gNumStackValues );
				
				t->x = x;
				t->y = y;
				t->gNumStackValues = gNumStackValues;
				return; 

			case 12:	
				v2 = ReadUnsignedByteMacro( in );
				LOG_CMD( "v2", v2 );
				switch( v2 ) {
					F16Dot16 dx1, dy1, dx2, dy2, dx3, dy3, dx4, dy4, dx5, dy5, dx6, dy6;
					case 0: 
						gNumStackValues = 0; 
						break;

					
					case 3:	 
						LOG_CMD( "and", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 2 );
						gNumStackValues -= 2;

						gStackValues[ gNumStackValues + 0 ] = gStackValues[ gNumStackValues + 0 ] &&
															  gStackValues[ gNumStackValues + 1 ] ? ONE16Dot16 : 0;
						gNumStackValues++;
						break;
					case 4:	 
						LOG_CMD( "or", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 2 );
						gNumStackValues -= 2;

						gStackValues[ gNumStackValues + 0 ] = gStackValues[ gNumStackValues + 0 ] ||
															  gStackValues[ gNumStackValues + 1 ] ? ONE16Dot16 : 0;
						gNumStackValues++;
						break;
					case 5:	 
						LOG_CMD( "not", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 1 );
						gNumStackValues--;
						gStackValues[ gNumStackValues + 0 ] = gStackValues[ gNumStackValues + 0 ] == 0 ? ONE16Dot16 : 0;
						gNumStackValues++;
						break;
					
					case 8:	 
						LOG_CMD( "store", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 4 );
						gNumStackValues -= 4;
						CLIENT_ASSERT( t->topDictData.buildCharArray != NULL );
						{
							int index, j, regItem, count, i1;

							regItem	= gStackValues[ gNumStackValues + 0 ] >> 16;
							j		= gStackValues[ gNumStackValues + 1 ] >> 16;
							index	= gStackValues[ gNumStackValues + 2 ] >> 16;
							count	= gStackValues[ gNumStackValues + 3 ] >> 16;

							CLIENT_ASSERT( index >= 0 && index < t->topDictData.lenBuildCharArray );
							switch ( regItem ) {
							case 0:
								for ( i1 = 0; i1 < count; i1++ ) {
									t->topDictData.reg_WeightVector[j + i1] = t->topDictData.buildCharArray[index + i1];
								}
								break;
							case 1:
								for ( i1 = 0; i1 < count; i1++ ) {
									t->topDictData.reg_NormalizedDesignVector[j + i1] = t->topDictData.buildCharArray[index + i1];
								}
								break;
							case 2:
								for ( i1 = 0; i1 < count; i1++ ) {
									t->topDictData.reg_UserDesignVector[j + i1] = t->topDictData.buildCharArray[index + i1];
								}
								break;

							default:
								break;

							}
						}
						break;
					case 9:	 
						LOG_CMD( "abs", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 1 );
						{
							F16Dot16 value;
							gNumStackValues--;

							value = gStackValues[ gNumStackValues + 0 ];
							if ( value < 0 ) {
								gStackValues[ gNumStackValues + 0 ] = -value;
							}
							gNumStackValues++;
						}
						break;
					case 10:	 
						LOG_CMD( "add", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 2 );
						gNumStackValues -= 2;

						gStackValues[ gNumStackValues + 0 ] = gStackValues[ gNumStackValues + 0 ] +
															  gStackValues[ gNumStackValues + 1 ];
						gNumStackValues++;
						break;
					case 11:	 
						LOG_CMD( "sub", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 2 );
						gNumStackValues -= 2;

						gStackValues[ gNumStackValues + 0 ] = gStackValues[ gNumStackValues + 0 ] -
															  gStackValues[ gNumStackValues + 1 ];
						gNumStackValues++;
						break;
					case 12:	 
						LOG_CMD( "div", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 2 );
						gNumStackValues -= 2;

						gStackValues[ gNumStackValues + 0 ] = util_FixDiv(gStackValues[ gNumStackValues + 0 ],
																		  gStackValues[ gNumStackValues + 1 ] );
						gNumStackValues++;
						break;
					case 13:	 
						LOG_CMD( "load", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 3 );
						gNumStackValues -= 3;
						CLIENT_ASSERT( t->topDictData.buildCharArray != NULL );
						{
							int index, regItem, count, i1;

							regItem	= gStackValues[ gNumStackValues + 0 ] >> 16;
							index	= gStackValues[ gNumStackValues + 1 ] >> 16;
							count	= gStackValues[ gNumStackValues + 2 ] >> 16;

							CLIENT_ASSERT( index >= 0 && index < t->topDictData.lenBuildCharArray );
							switch ( regItem ) {
							case 0:
								for ( i1 = 0; i1 < count; i1++ ) {
									t->topDictData.buildCharArray[index + i1] = t->topDictData.reg_WeightVector[i1];
								}
								break;
							case 1:
								for ( i1 = 0; i1 < count; i1++ ) {
									t->topDictData.buildCharArray[index + i1] = t->topDictData.reg_NormalizedDesignVector[i1];
								}
								break;
							case 2:
								for ( i1 = 0; i1 < count; i1++ ) {
									t->topDictData.buildCharArray[index + i1] = t->topDictData.reg_UserDesignVector[i1];
								}
								break;

							default:
								break;

							}
						}
						break;
					case 14:	 
						LOG_CMD( "neg", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 1 );
						gNumStackValues--;
						gStackValues[ gNumStackValues + 0 ] = -gStackValues[ gNumStackValues + 0 ];
						gNumStackValues++;
						break;
					case 15:	 
						LOG_CMD( "eq", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 2 );
						gNumStackValues -= 2;
						gStackValues[ gNumStackValues + 0 ] = gStackValues[ gNumStackValues + 0 ] ==
															  gStackValues[ gNumStackValues + 1 ] ? ONE16Dot16 : 0;
						gNumStackValues++;
						break;
					
					
					case 18:	 
						LOG_CMD( "drop", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 1 );
						gNumStackValues--;
						break;
					
					
					case 20:	 
						LOG_CMD( "put", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 2 );
						gNumStackValues -= 2;
						CLIENT_ASSERT( t->topDictData.buildCharArray != NULL );
						{
							F16Dot16 value;
							int32 index;
							value = gStackValues[ gNumStackValues + 0 ];
							index = gStackValues[ gNumStackValues + 1 ] >> 16;
							CLIENT_ASSERT( index >= 0 && index < t->topDictData.lenBuildCharArray );
							t->topDictData.buildCharArray[index] = value;
						}
						break;
					case 21:	 
						LOG_CMD( "get", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 1 );
						gNumStackValues--;
						CLIENT_ASSERT( t->topDictData.buildCharArray != NULL );
						{
							F16Dot16 value;
							int32 index;
							index = gStackValues[ gNumStackValues + 0 ] >> 16;
							CLIENT_ASSERT( index >= 0 && index < t->topDictData.lenBuildCharArray );
							value = t->topDictData.buildCharArray[index];
							gStackValues[ gNumStackValues + 0 ] = value;
						}
						gNumStackValues++;
						break;
					case 22:	 
						LOG_CMD( "ifelse", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 4 );
						gNumStackValues -= 4;
						gStackValues[ gNumStackValues + 0 ] = gStackValues[ gNumStackValues + 2 ] <=
															  gStackValues[ gNumStackValues + 3 ] ?
															  gStackValues[ gNumStackValues + 0 ] :
															  gStackValues[ gNumStackValues + 1 ];
						gNumStackValues++;
						break;
					case 23:	 
						LOG_CMD( "random", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 0 );
						{
							F16Dot16 value;
							value	=	util_FixMul( gStackValues[ 0 ], gStackValues[ 1 ] ) ^
										util_FixMul( gStackValues[ 2 ], gStackValues[ 3 ] );
							value  ^= (~(gNumStackValues<<10) ^ gStackValues[ 4 ] );
							t->seed = (uint16)(58653 * t->seed + 13849);
							value  ^= t->seed;
							value  &= 0x0000ffff;
							value++; 
							gStackValues[ gNumStackValues + 0 ] = value;
							gNumStackValues++;
						}
						break;
					case 24:	 
						LOG_CMD( "mul", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 2 );
						gNumStackValues -= 2;
						gStackValues[ gNumStackValues + 0 ] = util_FixMul(gStackValues[ gNumStackValues + 0 ],
																		  gStackValues[ gNumStackValues + 1 ] );
						gNumStackValues++;
						break;
					
					case 26:	 
						LOG_CMD( "sqrt", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 1 );
						gNumStackValues--;
						{
							int loop = 0;
							F16Dot16 square, root, old_root;
							square	= gStackValues[ gNumStackValues + 0 ];
							root	= square;
							
							do {
								root = ((old_root = root) + util_FixDiv( square, root ) + 1 ) >> 1;
							} while (old_root != root && loop++ < 10 );
							gStackValues[ gNumStackValues + 0 ] = root;
						}
						gNumStackValues++;
						break;
					case 27:	 
						LOG_CMD( "dup", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 1 );
						gNumStackValues--;
						gStackValues[ gNumStackValues + 1 ] = gStackValues[ gNumStackValues + 0 ];
						gNumStackValues += 2;
						break;
					case 28:	 
						LOG_CMD( "exch", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 2 );
						gNumStackValues -= 2;
						{
							F16Dot16 val0, val1;
							val0 = gStackValues[ gNumStackValues + 0 ];
							val1 = gStackValues[ gNumStackValues + 1 ];
							gStackValues[ gNumStackValues + 0 ] = val1;
							gStackValues[ gNumStackValues + 1 ] = val0;
						}
						gNumStackValues += 2;
						break;
					case 29:	 
						LOG_CMD( "index", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 2 );
						{
							int32 index;
							index = gStackValues[ gNumStackValues - 1 ] >> 16; 
							if ( index < 0 ) {
								index = 0;
							} else if ( index > gNumStackValues - 2 ) {
								index = gNumStackValues - 2; 
							}
							gStackValues[ gNumStackValues - 1 ] = gStackValues[ gNumStackValues - 2 - index ];
						}
						break;
					case 30:	 
						LOG_CMD( "roll", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 2 );
						gNumStackValues -= 2;
						{
							int32 N, J, i1, i2, tmp;
							N = gStackValues[ gNumStackValues + 0 ] >> 16;
							if ( N < 0 ) N = 0;
							J = gStackValues[ gNumStackValues + 1 ] >> 16;
							if ( J >= 0 ) {
								for ( i1 = 0; i1 < J; i1++ ) {
									tmp = gStackValues[ gNumStackValues - 1 - 0];
									for ( i2 = 1; i2 < N; i2++ ) {
										gStackValues[ gNumStackValues - 1 - (i2 - 1)] = gStackValues[ gNumStackValues - 1 - i2];
									}
									gStackValues[ gNumStackValues - 1 - (N-1)] = tmp;
								}
							} else {
								J = -J;
								for ( i1 = 0; i1 < J; i1++ ) {
									tmp = gStackValues[ gNumStackValues - 1 - (N-1)];
									for ( i2 = N-1; i2 > 0; i2-- ) {
										gStackValues[ gNumStackValues - 1 - i2] = gStackValues[ gNumStackValues - 1 - (i2 - 1)];
									}
									gStackValues[ gNumStackValues - 1 - 0] = tmp;
								}
							}
						}
						break;
					
					
					
					case 34:	 
						LOG_CMD( "hflex", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 7 );
						gNumStackValues -= 7;
						glyph_StartLine( t->glyph, x>>16, y>>16 );
						{
							dx1 = gStackValues[ gNumStackValues + 0 ];
							dy1 = 0;
							dx2 = gStackValues[ gNumStackValues + 1 ];
							dy2 = gStackValues[ gNumStackValues + 2 ];
							dx3 = gStackValues[ gNumStackValues + 3 ];
							dy3 = 0;
							dx4 = gStackValues[ gNumStackValues + 4 ];
							dy4 = 0;
							dx5 = gStackValues[ gNumStackValues + 5 ];
							dy5 = -dy2;
							dx6 = gStackValues[ gNumStackValues + 6 ];
							dy6 = 0;
							x += dx1; y += dy1;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
							x += dx2; y += dy2;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
							x += dx3; y += dy3;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
							x += dx4; y += dy4;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
							x += dx5; y += dy5;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
							x += dx6; y += dy6;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
							t->pointAdded = 1;
						}
						break;
					case 35:	 
						LOG_CMD( "flex", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 13 );
						gNumStackValues -= 13;
						glyph_StartLine( t->glyph, x>>16, y>>16 );
						{
							dx1 = gStackValues[ gNumStackValues + 0 ];
							dy1 = gStackValues[ gNumStackValues + 1 ];
							dx2 = gStackValues[ gNumStackValues + 2 ];
							dy2 = gStackValues[ gNumStackValues + 3 ];
							dx3 = gStackValues[ gNumStackValues + 4 ];
							dy3 = gStackValues[ gNumStackValues + 5 ];
							dx4 = gStackValues[ gNumStackValues + 6 ];
							dy4 = gStackValues[ gNumStackValues + 7 ];
							dx5 = gStackValues[ gNumStackValues + 8 ];
							dy5 = gStackValues[ gNumStackValues + 9 ];
							dx6 = gStackValues[ gNumStackValues + 10 ];
							dy6 = gStackValues[ gNumStackValues + 11 ];
							x += dx1; y += dy1;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
							x += dx2; y += dy2;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
							x += dx3; y += dy3;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
							x += dx4; y += dy4;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
							x += dx5; y += dy5;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
							x += dx6; y += dy6;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
							t->pointAdded = 1;
						}
						break;
					case 36:	 
						LOG_CMD( "hflex1", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 9 );
						gNumStackValues -= 9;
						glyph_StartLine( t->glyph, x>>16, y>>16 );
						{
							dx1 = gStackValues[ gNumStackValues + 0 ];
							dy1 = gStackValues[ gNumStackValues + 1 ];
							dx2 = gStackValues[ gNumStackValues + 2 ];
							dy2 = gStackValues[ gNumStackValues + 3 ];
							dx3 = gStackValues[ gNumStackValues + 4 ];
							dy3 = 0;
							dx4 = gStackValues[ gNumStackValues + 5 ];
							dy4 = 0;
							dx5 = gStackValues[ gNumStackValues + 6 ];
							dy5 = gStackValues[ gNumStackValues + 7 ];
							dx6 = gStackValues[ gNumStackValues + 8 ];
							dy6 = -(dy1+dy2+dy5);
							x += dx1; y += dy1;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
							x += dx2; y += dy2;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
							x += dx3; y += dy3;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
							x += dx4; y += dy4;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
							x += dx5; y += dy5;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
							x += dx6; y += dy6;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
							t->pointAdded = 1;
						}
						break;
					case 37:	 
						LOG_CMD( "flex1", gNumStackValues );
						CLIENT_ASSERT( gNumStackValues >= 11 );
						gNumStackValues -= 11;
						glyph_StartLine( t->glyph, x>>16, y>>16 );
						{
							F16Dot16 sumDx, sumDy;
							F16Dot16 sumDxAbs, sumDyAbs;
							dx1 = gStackValues[ gNumStackValues + 0 ];
							dy1 = gStackValues[ gNumStackValues + 1 ];
							dx2 = gStackValues[ gNumStackValues + 2 ];
							dy2 = gStackValues[ gNumStackValues + 3 ];
							dx3 = gStackValues[ gNumStackValues + 4 ];
							dy3 = gStackValues[ gNumStackValues + 5 ];
							dx4 = gStackValues[ gNumStackValues + 6 ];
							dy4 = gStackValues[ gNumStackValues + 7 ];
							dx5 = gStackValues[ gNumStackValues + 8 ];
							dy5 = gStackValues[ gNumStackValues + 9 ];
							sumDx = dx1 + dx2 + dx3 + dx4 + dx5;
							sumDy = dy1 + dy2 + dy3 + dy4 + dy5;
							sumDxAbs = sumDx;
							sumDyAbs = sumDy;
							if ( sumDxAbs < 0 ) sumDxAbs = -sumDxAbs;
							if ( sumDyAbs < 0 ) sumDyAbs = -sumDyAbs;
							if ( sumDxAbs > sumDyAbs ) {
								
								dx6 = gStackValues[ gNumStackValues + 10 ];
								dy6 = -sumDy;
							} else {
								
								dx6 = -sumDx;
								dy6 = gStackValues[ gNumStackValues + 10 ];
							}
							x += dx1; y += dy1;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
							x += dx2; y += dy2;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
							x += dx3; y += dy3;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
							x += dx4; y += dy4;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
							x += dx5; y += dy5;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
							x += dx6; y += dy6;
							glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
							t->pointAdded = 1;
						}
						break;
					
					default:
						LOG_CMD( "12 - reserved", (int32)v2);
						CLIENT_ASSERT( false );
						break;
				}
				break;

			

			case 14:	
				
				LOG_CMD( "endchar", gNumStackValues );
				
				t->x = x; 
				t->y = y;
				t->gNumStackValues = gNumStackValues;
				pos = 0;
				if ( !t->widthDone && ((gNumStackValues == 1) || (gNumStackValues > 4)) ) {
					t->widthDone	= true;
					t->awx			= t->privateDictData->nominalWidthX + (gStackValues[ pos++ ]>>16);
				}

#ifdef ENABLE_T2_SEAC
				if (gNumStackValues > 1) {
					int32 adx, ady;
					uint16 bValue, aValue;
					uint16 flags;
					GlyphClass *glyph = t->glyph;


					
					adx   = gStackValues[ pos++ ]>>16;
					ady   = gStackValues[ pos++ ]>>16;

					
					bValue = (uint16)(gStackValues[ pos++ ]>>16);
					aValue = (uint16)(gStackValues[ pos++ ]>>16);

					
					bValue = tsi_T2GetGlyphIndex( t, bValue );
					aValue = tsi_T2GetGlyphIndex( t, aValue );

					
					t->glyph = glyph;

					
					glyph->componentSizeMax	= 64;
					glyph->componentData	= (int16*)tsi_AllocMem( t->mem, glyph->componentSizeMax * sizeof(int16) );
					glyph->componentSize	= 0;
					flags = 0;
					flags |= ARG_1_AND_2_ARE_WORDS;
					flags |= MORE_COMPONENTS;
					flags |= (ARGS_ARE_XY_VALUES | ROUND_XY_TO_GRID);
					glyph->componentData[ glyph->componentSize++] = (int16)flags;
					glyph->componentData[ glyph->componentSize++] = (int16)bValue;
					glyph->componentData[ glyph->componentSize++] = 0;
					glyph->componentData[ glyph->componentSize++] = 0;
					flags = 0;
					flags |= ARG_1_AND_2_ARE_WORDS;
					flags |= (ARGS_ARE_XY_VALUES | ROUND_XY_TO_GRID);
					glyph->componentData[ glyph->componentSize++] = (int16)flags;
					glyph->componentData[ glyph->componentSize++] = (int16)aValue;
					glyph->componentData[ glyph->componentSize++] = (int16)(adx );
					glyph->componentData[ glyph->componentSize++] = (int16)ady;

					glyph->contourCount = -1;

					
					endpos = 0;
				}
#endif	

				t->stkClrOpCalled = true;
				gNumStackValues = 0; 
				break;

			

			case 16:	 
				
				
				
				LOG_CMD( "blend", gNumStackValues );
				CLIENT_ASSERT( gNumStackValues >= 2 );
				{
					int k, n, i1, i2;

					k = t->topDictData.numMasters;

					gNumStackValues--;
					n = gStackValues[ gNumStackValues + 0 ] >> 16;
					gNumStackValues -= k * n;
					CLIENT_ASSERT( gNumStackValues >= 0 );

					for ( i1 = 0; i1 < n; i1++ ) {
						F16Dot16 value = gStackValues[ gNumStackValues + i1 + 0 ];
						F16Dot16 weight;
						for ( i2 = 1; i2 < k; i2++ ) {
							weight = t->topDictData.defaultWeight[i2];
							value += util_FixMul( weight, gStackValues[ gNumStackValues + i1 + i2*k ]  );
						}
						gStackValues[ gNumStackValues + i1 + 0 ] = value;
					}
					gNumStackValues += n;
				}
				break;

			

			case 18: 
			case 23: 
				LOG_CMD( (v1 == 18 ? "hstemhm" : "vstemhm"), gNumStackValues );
				
				pos = 0;
				if ( !t->widthDone && (gNumStackValues & 1) ) {
					t->widthDone	= true;
					t->awx		= t->privateDictData->nominalWidthX + (gStackValues[ pos++ ]>>16);
				}
				t->numStemHints += (gNumStackValues-pos)/2;
				t->stkClrOpCalled = true;
				gNumStackValues = 0;
				break;

			case 19: 
			case 20: 
				LOG_CMD( "hintmask/cntrmask", gNumStackValues );
				pos = 0;
				
				if ( !t->stkClrOpCalled ) {
					
					if ( !t->widthDone && (gNumStackValues & 1) ) {
						t->widthDone	= true;
						t->awx		= t->privateDictData->nominalWidthX + (gStackValues[ pos++ ]>>16);
					}
				}
				
				while ( pos < gNumStackValues ) {
					pos += 2;
					t->numStemHints++;
				}
				
				{
					int count = (t->numStemHints + 7) >> 3;
					LOG_CMD( "t->numStemHints", t->numStemHints );
					while ( count-- > 0 ) {
#if FF_DEBUG
						v2 = ReadUnsignedByteMacro( in );
						LOG_CMD( "CONSUMED", (int32)v2 );
#else
						Seek_InputStream(in, in->pos + 1L);
#endif
					}
				}
				t->stkClrOpCalled = true;
				gNumStackValues = 0;
				break;

			case 21:	
				LOG_CMD( "rmoveto", gNumStackValues );
				pos = 0;
				if ( !t->widthDone && gNumStackValues > 2 ) {
					t->widthDone	= true;
					t->awx		= t->privateDictData->nominalWidthX + (gStackValues[ pos++ ]>>16);
				}
				CLIENT_ASSERT( gNumStackValues - pos >= 2 );
				x += gStackValues[ pos++ ];
				y += gStackValues[ pos ];
				t->stkClrOpCalled = true;
				gNumStackValues = 0; 
				if ( t->pointAdded ) {
					glyph_CloseContour( t->glyph );
				}
				break;

			case 22:	
				LOG_CMD( "hmoveto", gNumStackValues );
				pos = 0;
				if ( !t->widthDone && gNumStackValues > 1 ) {
					t->widthDone	= true;
					t->awx		= t->privateDictData->nominalWidthX + (gStackValues[ pos++ ]>>16);
				}
				CLIENT_ASSERT( gNumStackValues - pos >= 1 );
				x += gStackValues[ pos ];
				t->stkClrOpCalled = true;
				gNumStackValues = 0; 
				if ( t->pointAdded ) {
					glyph_CloseContour( t->glyph );
				}
				break;

			case 24: 
				LOG_CMD( "rcurveline", gNumStackValues );
				CLIENT_ASSERT( gNumStackValues >= 8 );
				glyph_StartLine( t->glyph, x>>16, y>>16 );
				for ( pos = 0; pos+6 <= gNumStackValues; ) {
					x += gStackValues[ pos++ ];
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
					x += gStackValues[ pos++ ];
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
					x += gStackValues[ pos++ ];
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
				}
				x += gStackValues[ pos++ ];
				y += gStackValues[ pos ];
				glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
				gNumStackValues = 0; 
				t->pointAdded = 1;
				break;

			case 25: 
				LOG_CMD( "rlinecurve", gNumStackValues );
				CLIENT_ASSERT( gNumStackValues >= 8 );
				glyph_StartLine( t->glyph, x>>16, y>>16 );

				for ( pos = 0; pos+6 < gNumStackValues; ) {
					x += gStackValues[ pos++ ];
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
				}

				x += gStackValues[ pos++ ];
				y += gStackValues[ pos++ ];
				glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
				x += gStackValues[ pos++ ];
				y += gStackValues[ pos++ ];
				glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
				x += gStackValues[ pos++ ];
				y += gStackValues[ pos ];
				glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );

				t->pointAdded   = 1;
				gNumStackValues = 0; 
				break;

			case 26: 
				LOG_CMD( "vvcurveto", gNumStackValues );
				glyph_StartLine( t->glyph, x>>16, y>>16 );
				pos = 0;
				if ( gNumStackValues & 1 ) {
					x += gStackValues[ pos++ ];
				}
				while ( pos+4 <= gNumStackValues ) {
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
					x += gStackValues[ pos++ ];
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
				}
				t->pointAdded   = 1;
				gNumStackValues = 0; 
				break;

			case 27: 
				LOG_CMD( "hhcurveto", gNumStackValues );
				glyph_StartLine( t->glyph, x>>16, y>>16 );
				pos = 0;
				if ( gNumStackValues & 1 ) {
					y += gStackValues[ pos++ ];
				}
				while ( pos+4 <= gNumStackValues ) {
					x += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
					x += gStackValues[ pos++ ];
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
					x += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );
				}
				t->pointAdded   = 1;
				gNumStackValues = 0; 
				break;

			case 28: 
				{
					register F16Dot16 num;

					num = ReadUnsignedByteMacro( in );	
					num <<= 8;
					num |= ReadUnsignedByteMacro( in );
					num <<= 16;
					if ( gNumStackValues < CFF_MAX_STACK ) {
						gStackValues[gNumStackValues++] = num;
					}
				}
				break;

			

			case 30:	
				LOG_CMD( "vhcurveto", gNumStackValues );
				CLIENT_ASSERT( gNumStackValues >= 4 );
				glyph_StartLine( t->glyph, x>>16, y>>16 );
				for ( pos = 0; pos+4 <= gNumStackValues; ) {
					x += 0;
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
					x += gStackValues[ pos++ ];
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
					x += gStackValues[ pos++ ];
					y += 0;
					if ( pos + 1 == gNumStackValues ) {
						y += gStackValues[ pos++ ];
					}
					glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );

					if ( pos+4 > gNumStackValues )
						break; 

					x += gStackValues[ pos++ ];
					y += 0;
					glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
					x += gStackValues[ pos++ ];
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
					x += 0;
					y += gStackValues[ pos++ ];
					if ( pos + 1 == gNumStackValues ) {
						x += gStackValues[ pos++ ];
					}
					glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );

				}
				t->pointAdded   = 1;
				gNumStackValues = 0; 
				break;

			case 31:	
				LOG_CMD( "hvcurveto", gNumStackValues );
				CLIENT_ASSERT( gNumStackValues >= 4 );
				glyph_StartLine( t->glyph, x>>16, y>>16 );
				for ( pos = 0; pos+4 <= gNumStackValues; ) {
					x += gStackValues[ pos++ ];
					y += 0;
					glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
					x += gStackValues[ pos++ ];
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
					x += 0;
					y += gStackValues[ pos++ ];
					if ( pos + 1 == gNumStackValues ) {
						x += gStackValues[ pos++ ];;
					}
					glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );

					if ( pos+4 > gNumStackValues )
						break; 

					x += 0;
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
					x += gStackValues[ pos++ ];
					y += gStackValues[ pos++ ];
					glyph_AddPoint( t->glyph, x>>16, y>>16, 0 );
					x += gStackValues[ pos++ ];
					y += 0;
					if ( pos + 1 == gNumStackValues ) {
						y += gStackValues[ pos++ ];
					}
					glyph_AddPoint( t->glyph, x>>16, y>>16, 1 );

				}
				t->pointAdded   = 1;
				gNumStackValues = 0; 
				break;

			default:
				LOG_CMD( "reserved cmd", (int32)v1);

			}
		} else {
			register F16Dot16 num;

			
			if ( v1 <= 246 ) {
				
				num = v1 - 139;					 
				num <<= 16;
			} else if ( v1 <= 250 ) {
				v2 = ReadUnsignedByteMacro( in );
				num = ((v1-247)*256) + v2 + 108;	
				num <<= 16;
			} else if ( v1 <= 254 ) {
				v2 = ReadUnsignedByteMacro( in );
				num = -((v1-251)*256) - v2 - 108;	
				num <<= 16;
			} else {
										 
				num = ReadUnsignedByteMacro( in );
				num <<= 8;
				num |= ReadUnsignedByteMacro( in );
				num <<= 8;
				num |= ReadUnsignedByteMacro( in );
				num <<= 8;
				num |= ReadUnsignedByteMacro( in );
			}

#ifdef OLDDBUG
if ( debugOn ) {
	printf("stack: ");
}
#endif

			if ( gNumStackValues < CFF_MAX_STACK ) {
				gStackValues[gNumStackValues++] = num;
			}
		}
	}

	
	t->x = x;
	t->y = y;
	t->gNumStackValues = gNumStackValues;
}




uint16 tsi_T2GetGlyphIndex( CFFClass *t, uint32 charCode )
{
	SIDCode stringID;
	uint16 gIndex = 0;

	
	t->glyphExists = true;

	
	if (!t->topDictData.isCIDKeyed)
	{
		if (charCode < 256)
			stringID = t->charCodeToSID[charCode];
		else
		{
			t->glyphExists = false;
			stringID = 0;   
		}

		
		if ( (stringID == 0) ||
			 (!BSearchCTbl( t, &gIndex, stringID )) )
		{
			t->glyphExists = false;
			gIndex = 0; 
		}
	}
	else
	{
		stringID = (uint16)charCode;
		if ( (stringID == 0 ) ||
			 (!BSearchCTbl ( t, &gIndex, stringID)) )
		{
			t->glyphExists = false;
			gIndex = 0;	
		}
	}

	return gIndex; 
}

static void BuildT2MetricsEtc( CFFClass *t )
{
	GlyphClass *glyph;
	uint16 aw, ah;
	uint16 fGIndex, gGIndex;
	F16Dot16 m00;

	t->NumCharStrings	= t->CharStrings->count;
	t->upem				= util_FixDiv(1000L << 16, t->topDictData.m00) >> 16;

	m00 = t->topDictData.m00;

	t->topDictData.m00 = util_FixDiv(t->topDictData.m00, m00);
	t->topDictData.m01 = util_FixDiv(t->topDictData.m01, m00);
	t->topDictData.m10 = util_FixDiv(t->topDictData.m10, m00);
	t->topDictData.m11 = util_FixDiv(t->topDictData.m11, m00);

	t->maxPointCount	= 0;
	t->ascent			= 0x7fff;
	t->descent			= 0x7fff;
	t->italicAngle		= t->topDictData.italicAngle;

	fGIndex = tsi_T2GetGlyphIndex( t, (uint16)'f' );
	gGIndex = tsi_T2GetGlyphIndex( t, (uint16)'g' );
	if ( t->ascent == 0x7fff )
	{
		if (fGIndex)
		{
			glyph = tsi_T2GetGlyphByIndex( t, fGIndex, &aw, &ah);
			if (glyph)
			{
				t->ascent = GetGlyphYMax( glyph );
				Delete_GlyphClass( glyph );
			}
		}
	}
	if ( t->descent == 0x7fff )
	{
		if (gGIndex)
		{
			glyph = tsi_T2GetGlyphByIndex( t, gGIndex, &aw, &ah);
			if (glyph)
			{
				t->descent = GetGlyphYMin( glyph );
				Delete_GlyphClass( glyph );
			}
		}
	}
	t->advanceWidthMax = t->upem;
	t->maxPointCount = 32;

	if ( t->ascent == 0x7fff )
		t->ascent  =  750;
	if ( t->descent == 0x7fff )
		t->descent = -250;
	t->lineGap = t->upem - (t->ascent - t->descent);
	if ( t->lineGap < 0 )
		t->lineGap = 0;
}

uint16 FF_GetAW_CFFClass( void *param1, register uint16 index )
{
	register CFFClass *t = (CFFClass *)param1;
	register uint16 value = 0;
	uint16 aw, ah;
	GlyphClass *glyph;
	glyph = tsi_T2GetGlyphByIndex( t, index, &aw, &ah);
	if (glyph)
	{
		value = aw;
		Delete_GlyphClass( glyph );
	}
	return value; 
}




static const SIDCode ISOAdobeSID[] = {
							1,		228,
							0,		0};

static const SIDCode ExpertSID[] = {
							1,		1,
							229,	238,
							13,		15,
							99,		99,
							239,	248,
							27,		28,
							249,	266,
							109,	110,
							267,	318,
							158,	158,
							155,	155,
							163,	163,
							319,	326,
							150,	150,
							164,	164,
							169,	169,
							327,	378,
							0,		0};

static const SIDCode ExpertSubsetSID[] = {
							1,		1,
							231,	232,
							235,	238,
							13,		15,
							99,		99,
							239,	248,
							27,		28,
							249,	251,
							253,	266,
							109,	110,
							267,	270,
							272,	272,
							300,	302,
							305,	305,
							314,	315,
							158,	158,
							155,	155,
							163,	163,
							320,	326,
							150,	150,
							164,	164,
							169,	169,
							327,	346,
							0,		0};






static const uint16 standarEncodingData[] = {
							  0, 31,	  0,  0,	
							 32,126,	  1, 95,	
							127,160,	  0,  0,	
							161,175,	 96,110,	
							176,176,	  0,  0,
							177,180,	111,114,
							181,181,	  0,  0,
							182,189,	115,122,
							190,190,	  0,  0,
							191,191,	123,123,
							192,192,	  0,  0,
							193,200,	124,131,
							201,201,	  0,  0,
							202,203,	132,133,
							204,204,	  0,  0,
							205,208,	134,137,
							209,224,	  0,  0,
							225,225,	138,138,
							226,226,	  0,  0,
							227,227,	139,139,
							228,231,	  0,  0,
							232,235,	140,143,
							236,240,	  0,  0,
							241,241,	144,144,
							242,244,	  0,  0,
							245,245,	145,145,
							245,245,	145,145,
							246,247,	  0,  0,
							248,251,	146,149,
							252,255,	  0,  0 };

static const uint16 expertEncodingData[] = {
							  0, 31,	  0,  0,	
							 32, 32,	  1,  1,	
							 33, 34,	229,230,	
							 36, 43,	231,238,
							 44, 46,	 13, 15,
							 47, 47,	 99, 99,
							 48, 57,	239,248,
							 58, 59,	 27, 28,
							 60, 63,	249,252,
							 64, 64,	  0,  0,
							 65, 69,	253,257,
							 70, 72,	  0,  0,
							 73, 73,	258,258,
							 74, 75,	  0,  0,
							 76, 79,	259,262,
							 80, 81,	  0,  0,
							 82, 84,	263,265,
							 85, 85,	  0,  0,
							 86, 86,	266,266,
							 87, 88,	109,110,
							 89, 91,	267,269,
							 92, 92,	  0,  0,
							 93,126,	270,303,
							127,160,	  0,  0,
							161,163,	304,306,
							164,165,	  0,  0,
							166,170,	307,311,
							171,171,	  0,  0,
							172,172,	312,312,
							173,174,	  0,  0,
							175,175,	313,313,
							176,177,	  0,  0,
							178,179,	314,315,
							180,181,	  0,  0,
							182,184,	316,318,
							185,187,	  0,  0,
							188,188,	158,158,
							189,189,	155,155,
							190,190,	163,163,
							191,197,	319,325,
							198,199,	  0,  0,
							200,200,	326,326,
							201,201,	150,150,
							202,202,	164,164,
							203,203,	169,169,
							204,255,	327,378 };




static int T2stringsAreEqual( void *privptr, uint8 *str, uint16 n)
{
CFFClass *t = (CFFClass *)privptr;
int   isEqual = false;
uint8 *pString;

	
	if (n < nStdStrings)
	{
		isEqual = (CLIENT_STRCMP((const char *)str, (const char *)StdSIDStrings[n]) == 0);
	}
	else
	{
		pString = tsi_GetCFFData( t->string, t->in, (int32)(n - nStdStrings) );
		if (pString)
		{
			isEqual = (CLIENT_STRCMP((const char *)pString, (const char *)str) == 0);
			tsi_DeAllocMem( t->mem, (void*)pString );
		}
	}
	return isEqual;
}

static void BuildT2CMAP( CFFClass *t )
{
	int i, j, k;
	uint8 format, format7F;
	SIDCode aSID;

	t->NumCharStrings	= t->CharStrings->count;

	t->T2_CMAPTable		= (cmap_t *)tsi_AllocMem( t->mem, sizeof(cmap_t) * t->NumCharStrings );

	for ( i = 0; i < 256; i++ ) {
		t->charCodeToSID[i] = 0xffff; 
	}

	
	if ( t->topDictData.charset < 3 ) {
		const SIDCode *range = NULL;
		SIDCode first, last;

		
		switch ( t->topDictData.charset ) {
		case 0:
			range = ISOAdobeSID;		
			break;
		case 1:
			range = ExpertSID;			
			break;
		case 2:
			range = ExpertSubsetSID;	
			break;
		}
		i = 0;
		t->T2_CMAPTable[i].glyphIndex = (uint16)i;
		t->T2_CMAPTable[i++].IDCode = 0;	

		for ( k = 0; i < t->NumCharStrings; k += 2 ) {
			first = range[k];
			last  = range[k+1];
			CLIENT_ASSERT( last >= first );
			if ( first == 0 && last == 0 )
				break; 
			for ( j = first; j <= last && i < t->NumCharStrings; j++ ) {
				t->T2_CMAPTable[i].glyphIndex = (uint16)i;
				t->T2_CMAPTable[i++].IDCode = (uint16)j;
			}
		}
	} else {
		Seek_InputStream( t->in, t->cffOffset + (uint32)t->topDictData.charset );
		format = ReadUnsignedByteMacro( t->in );

		i = 0;
		t->T2_CMAPTable[i].glyphIndex = (uint16)i;
		t->T2_CMAPTable[i++].IDCode = 0;	
		if ( format == 0 ) {
			while ( i < t->NumCharStrings ) {
				aSID = (uint16)ReadInt16( t->in );
				t->T2_CMAPTable[i].glyphIndex = (uint16)i;
				t->T2_CMAPTable[i++].IDCode = aSID;
			}
		} else if ( format == 1 || format == 2 ) {
			SIDCode first;
			uint16  nLeft; 

			while ( i < t->NumCharStrings ) {
				first = READ_SID( t->in );
				nLeft = (uint16)(format == 1 ? (uint16)ReadUnsignedByteMacro( t->in ) : (uint16)ReadInt16( t->in ));

				for ( j = 0; j <= nLeft && i < t->NumCharStrings ; j++ ) {
					t->T2_CMAPTable[i].glyphIndex = (uint16)i;
					t->T2_CMAPTable[i++].IDCode = (uint16)(first + j);
				}
			}
		} else {
			CLIENT_ASSERT( false );
		}
	}

	
	if ( !t->topDictData.isCIDKeyed && t->topDictData.Encoding < 2 ) {
		uint16 firstCode, lastCode;
		SIDCode firstSID, lastSID;

		const uint16 *encodingData = t->topDictData.Encoding == 0 ? standarEncodingData : expertEncodingData;

		i = 0;
		do {
			firstCode = encodingData[i+0];
			lastCode  = encodingData[i+1];
			firstSID  = encodingData[i+2];
			lastSID   = encodingData[i+3]; i += 4;

			if ( firstSID == lastSID ) {
				for ( j = firstCode; j <= lastCode; j++ ) {
					
					t->charCodeToSID[j] = firstSID;
				}
			} else {
				CLIENT_ASSERT( (lastCode-firstCode) == (lastSID-firstSID) );
				for ( k = 0, j = firstCode; j <= lastCode; j++, k++ ) {
					
					t->charCodeToSID[j] = (uint16)(firstSID + k);
				}
			}

		} while ( lastCode < 255 );

	} else if (!t->topDictData.isCIDKeyed) {
		Seek_InputStream( t->in, t->cffOffset + (uint32)t->topDictData.Encoding );
		format = ReadUnsignedByteMacro( t->in );

		format7F = (uint8)(format & 0x7f);

		if ( format7F == 0 ) {
			uint8 nCodes, ccode;

			nCodes = ReadUnsignedByteMacro( t->in );
			for ( i = 0; i < nCodes; i++ ) {
				ccode = ReadUnsignedByteMacro( t->in );
				t->charCodeToSID[ccode] = t->T2_CMAPTable[i+1].IDCode;
			}
		} else if ( format7F == 1 ) {
			uint8 nRanges, first, nLeft,ccode;

			i = 0;
			nRanges = ReadUnsignedByteMacro( t->in );
			
			for ( j = 0; j < nRanges && i < 255; j++ ) {
				first = ReadUnsignedByteMacro( t->in );
				nLeft = ReadUnsignedByteMacro( t->in );
				for ( k = 0; k <= nLeft && i < 255; k++ ) {
					ccode =  (uint8)(first + k);
					i++;
					t->charCodeToSID[ccode] = t->T2_CMAPTable[i].IDCode;
				}
			}
		} else {
			CLIENT_ASSERT( false );;
		}
		if ( format & 0x80 ) {
			
			uint8 nSups, ccode;

			nSups = ReadUnsignedByteMacro( t->in );
			for ( i = 0; i < nSups; i++ ) {
				ccode = ReadUnsignedByteMacro( t->in );
				t->charCodeToSID[ccode] = READ_SID(t->in);
			}
		}
	}


	
	ShellSortT2Cmap((cmap_t *)&t->T2_CMAPTable[0], (int32)t->NumCharStrings);

	if (t->topDictData.isCIDKeyed)
	{
		t->firstCharCode = t->T2_CMAPTable[0].IDCode;
		t->lastCharCode = t->T2_CMAPTable[t->NumCharStrings - 1].IDCode;
	}
}



CFFClass *tsi_NewCFFClassOTF( tsiMemObject *mem, InputStream *in, int32 fontNum , uint32 cffOffest)
{
	return _tsi_NewCFFClass( mem, in, fontNum, true , cffOffest);
}

CFFClass *tsi_NewCFFClass( tsiMemObject *mem, InputStream *in, int32 fontNum )
{
	return _tsi_NewCFFClass( mem, in, fontNum, false , (uint32)0);
}

static CFFClass *_tsi_NewCFFClass( tsiMemObject *mem, InputStream *in, int32 fontNum, uint8 isOpenType, uint32 cffOffset)
{
	register CFFClass *t;
	Card8	tmpCard8;
	int ii;
	uint8 *pString;

	UNUSED( isOpenType );

	
	Seek_InputStream( in, cffOffset);
	tmpCard8 = ReadUnsignedByteMacro( in );

	
	tsi_Assert( mem, tmpCard8 == 1, T2K_UNKNOWN_CFF_VERSION );

	t = (CFFClass *)tsi_AllocMem( mem, sizeof( CFFClass ) );
	t->mem			= mem;
	t->major		= tmpCard8;
	t->minor		= ReadUnsignedByteMacro( in );
	t->hdrSize		= ReadUnsignedByteMacro( in );
	t->offSize		= ReadUnsignedByteMacro( in );
	t->fontNum		= fontNum;
	t->cffOffset	= (uint32)cffOffset;

	
	Seek_InputStream( in, t->cffOffset + t->hdrSize );
	

	t->in = in;

	t->name		= tsi_NewCFFIndexClass( mem, in );	
	t->topDict	= tsi_NewCFFIndexClass( mem, in );	
	t->string	= tsi_NewCFFIndexClass( mem, in );	

	t->gSubr	= tsi_NewCFFIndexClass( mem, in );	

	if ( t->gSubr->count < 1240 ) {
		t->gSubrBias = 107;
	} else if ( t->gSubr->count < 33900 ) {
		t->gSubrBias = 1131;
	} else {
		t->gSubrBias = 32768;
	}

	t->firstCharCode = 0x00;
	t->lastCharCode  = 0xFFFF;
	t->isFixedPitch  = 0;

	tsi_ParseCFFTopDict( t->topDict, in, &t->topDictData, fontNum );

	
	Seek_InputStream( in, t->cffOffset + (uint32)t->topDictData.Charstrings );
	t->CharStrings = tsi_NewCFFIndexClass( mem, in );

#if 0
	
	if (t->topDictData.isCIDKeyed)
	{
		int ii;
		int32 size;
		uint8 *p;
		for (ii = 0; ii < t->CharStrings->count; ii++)
		{
			p = (uint8*)&in->privateBase[t->CharStrings->baseDataOffset + t->CharStrings->offsetArray[ii]];
			size = t->CharStrings->offsetArray[ii + 1] - t->CharStrings->offsetArray[ii];
			if (size >= 4)
			{
				DecryptData( p, size);
				DecryptData( p, size);
			}
			p += size;
		}
	}
#endif

	
	t->lSubr = NULL;
	t->lSubrBias = 0;

	
	t->privateDictData = NULL;
	t->topDictData.privateDictData = NULL;

	t->FDDictData = NULL;
	t->FDArrayIndex = NULL;

	
	if (t->topDictData.isCIDKeyed) {

		
		Seek_InputStream( in, t->cffOffset + (uint32)t->topDictData.FDArray);
		t->FDArrayIndex = tsi_NewCFFIndexClass( mem, in );

		
		t->FDDictData = (TopDictInfo *)tsi_AllocMem( mem, t->FDArrayIndex->count * sizeof( TopDictInfo ) );

		
		for (ii = 0; ii < t->FDArrayIndex->count; ii++) {

			
			tsi_ParseCFFTopDict( t->FDArrayIndex, in, &(t->FDDictData[ii]), ii );

			t->FDDictData[ii].isCIDKeyed = true;

			t->FDDictData[ii].privateDictData = (PrivateDictInfo *)tsi_AllocMem( mem, sizeof( PrivateDictInfo ) );

			
			tsi_ParsePrivateDictData( t, &(t->FDDictData[ii]), t->FDDictData[ii].privateDictData );

			
			t->FDDictData[ii].privateDictData->lSubr = NULL;
			t->FDDictData[ii].privateDictData->lSubrBias = 0;

			if ( t->FDDictData[ii].privateDictData->Subr != 0) {

				
				Seek_InputStream( in, (uint32)t->FDDictData[ii].privateDictData->SubrOffset );
				t->FDDictData[ii].privateDictData->lSubr = tsi_NewCFFIndexClass( mem, in );

				
				if ( t->FDDictData[ii].privateDictData->lSubr->count < 1240 ) {
					t->FDDictData[ii].privateDictData->lSubrBias = 107;
				} else if ( t->FDDictData[ii].privateDictData->lSubr->count < 33900 ) {
					t->FDDictData[ii].privateDictData->lSubrBias = 1131;
				} else {
					t->FDDictData[ii].privateDictData->lSubrBias = 32768;
				}
			}
		}

	} else {
		
		t->topDictData.privateDictData = (PrivateDictInfo *)tsi_AllocMem( mem, sizeof( PrivateDictInfo ) );

		tsi_ParsePrivateDictData( t, &t->topDictData, t->topDictData.privateDictData );

		
		if ( t->topDictData.privateDictData->Subr != 0 ) {
			Seek_InputStream( in, (uint32)t->topDictData.privateDictData->SubrOffset );
			t->topDictData.privateDictData->lSubr = tsi_NewCFFIndexClass( mem, in );
			if ( t->topDictData.privateDictData->lSubr->count < 1240 ) {
				t->topDictData.privateDictData->lSubrBias = 107;
			} else if ( t->topDictData.privateDictData->lSubr->count < 33900 ) {
				t->topDictData.privateDictData->lSubrBias = 1131;
			} else {
				t->topDictData.privateDictData->lSubrBias = 32768;
			}
		} else {
			t->topDictData.privateDictData->lSubr = NULL;
			t->topDictData.privateDictData->lSubrBias = 0;
		}
	}


	
	if (t->topDictData.isCIDKeyed) {
		t->privateDictData = t->FDDictData[0].privateDictData;
		t->lSubr = t->FDDictData[0].privateDictData->lSubr;
		t->lSubrBias = t->FDDictData[0].privateDictData->lSubrBias;
	} else {
		t->privateDictData = t->topDictData.privateDictData;
		t->lSubr = t->topDictData.privateDictData->lSubr;
		t->lSubrBias = t->topDictData.privateDictData->lSubrBias;
	}


	
	BuildT2CMAP( t );
	BuildT2MetricsEtc( t );

	
	t->T2_StringsHash = NULL;
	t->T2_SIDToCharCodeHash = NULL;

	if (!isOpenType) {

		
		t->T2_StringsHash = New_hashClass(t->mem,
										  nStdStrings + t->CharStrings->count,
										  (FF_STRS_ARE_EQUAL_FUNC_PTR) T2stringsAreEqual,
										  t );
		
		for (ii = 0; ii < nStdStrings; ii++)
		{
			pString = (uint8 *)StdSIDStrings[ii];
			put_hashClass( t->T2_StringsHash, (uint16)ii, (uint16)ii, (int8*)pString  );
		}

		
		Seek_InputStream( t->in, (uint32)t->topDictData.charset );

		
		for (ii = 0; ii < t->CharStrings->count; ii++)
		{
			pString = tsi_GetCFFData( t->string, t->in, ii );
			if (pString)
			{
				put_hashClass( t->T2_StringsHash, (uint16)(ii + nStdStrings), (uint16)(ii + nStdStrings), (int8*)pString  );
				tsi_DeAllocMem( t->mem, (void*)pString );
			}
		}
		
		t->T2_SIDToCharCodeHash = New_hashClass(t->mem,
												256,
												(FF_STRS_ARE_EQUAL_FUNC_PTR) NULL,
												t );
		
		for (ii = 0; ii < 256; ii++)
		{
			put_hashClass(t->T2_SIDToCharCodeHash, (uint16)t->charCodeToSID[ii], (uint16)ii, NULL);
		}

		
		t->upem = util_FixDiv(1000L << 16, t->topDictData.m00) >> 16;

		
		t->maxPointCount = 32;

		
		t->NumCharStrings = t->CharStrings->count;
	}

	return t; 
}



void tsi_DeleteCFFClass( CFFClass *t )
{
	if ( t != NULL ) {

		if (t->topDictData.buildCharArray != NULL)
			tsi_DeAllocMem( t->mem, (void*)t->topDictData.buildCharArray );
		if (t->topDictData.XUID != NULL)
			tsi_DeAllocMem( t->mem, (void*)t->topDictData.XUID );

		
		if (t->FDDictData) {
		int ii;

			for (ii = 0; ii < t->FDArrayIndex->count; ii++) {
				if (t->FDDictData[ii].privateDictData) {
					tsi_DeleteCFFIndexClass( t->FDDictData[ii].privateDictData->lSubr );
					tsi_DeAllocMem( t->mem, (void*)t->FDDictData[ii].privateDictData);
				}
			}
			tsi_DeAllocMem( t->mem, (void*)t->FDDictData);
		}

		if (t->topDictData.privateDictData) {
			tsi_DeleteCFFIndexClass( t->topDictData.privateDictData->lSubr );
			tsi_DeAllocMem( t->mem, (void*)t->topDictData.privateDictData);
		}

		tsi_DeleteCFFIndexClass( t->name );
		tsi_DeleteCFFIndexClass( t->topDict );
		tsi_DeleteCFFIndexClass( t->string );
		tsi_DeleteCFFIndexClass( t->gSubr );
		tsi_DeleteCFFIndexClass( t->CharStrings );
		tsi_DeleteCFFIndexClass( t->FDArrayIndex );

		Delete_hashClass( t->T2_StringsHash );
		Delete_hashClass( t->T2_SIDToCharCodeHash );

		tsi_DeAllocMem( t->mem, (void*)t->T2_CMAPTable );
		tsi_DeAllocMem( t->mem, (void*)t );
	}
}



GlyphClass *tsi_T2GetGlyphByIndex( CFFClass *t, uint16 index, uint16 *aWidth, uint16 *aHeight )
{
	int32 byteCount, limit = t->CharStrings->count;
	GlyphClass *glyph;

	t->glyph = New_EmptyGlyph( t->mem, 0, 0, 0, 0 );
	t->glyph->curveType = 3;
	t->gNumStackValues = 0;

	if (  index < limit ) {

		{	
			if (t->topDictData.isCIDKeyed) {
				uint8  format;
				uint16 numRanges;
				uint16 firstRange;
				uint8  FDIndex, priorFDIndex;
				uint16 ii;

				priorFDIndex = 0;

				Seek_InputStream( t->in, t->cffOffset + (uint32)t->topDictData.FDSelect);
				format = ReadUnsignedByteMacro( t->in );

				if (format == 3) {
					numRanges = (uint16)(ReadInt16(t->in));
					for (ii = 0; ii<= numRanges; ii++) {
						firstRange = (uint16)(ReadInt16(t->in));
						FDIndex = (uint8)ReadUnsignedByteMacro( t->in );
						if (index < firstRange)
							break;
						else
							priorFDIndex = FDIndex;
					}	
				}	
				else if (format == 0) {
					
					Seek_InputStream( t->in, (t->cffOffset + (uint32)t->topDictData.FDSelect + 1) + index);
					priorFDIndex = (uint8)ReadUnsignedByteMacro( t->in );
				}

				t->privateDictData = t->FDDictData[priorFDIndex].privateDictData;
				t->lSubr = t->FDDictData[priorFDIndex].privateDictData->lSubr;
				t->lSubrBias = t->FDDictData[priorFDIndex].privateDictData->lSubrBias;

			}	
		}


		
		t->awx				= t->privateDictData->defaultWidthX;
		t->awy				= 0;
		t->lsbx				= 0;
		t->lsby				= 0;
		t->x				= 0;
		t->y				= 0;
		t->numStemHints		= 0;
		t->pointAdded		= 0;
		t->widthDone		= false;
		t->stkClrOpCalled	= false;

		
		byteCount = (int32)(t->CharStrings->offsetArray[index+1] - t->CharStrings->offsetArray[index]);
		Seek_InputStream( t->in, t->CharStrings->baseDataOffset + t->CharStrings->offsetArray[index] );

		
		Type2BuildChar( t, t->in, byteCount, 0 );

		
		glyph_CloseContour( t->glyph );
		LOG_CMD("ep[contourCount-1] = ", t->glyph->ep[t->glyph->contourCount-1] );
		LOG_CMD("t->glyph->contourCount", t->glyph->contourCount );
		t->lsbx = GetGlyphXMin( t->glyph );
	}
	glyph = t->glyph;

	glyph->ooy[glyph->pointCount + 0] = 0;
	glyph->oox[glyph->pointCount + 0] = 0;

	glyph->ooy[glyph->pointCount + 1] = (int16)t->awy;
	glyph->oox[glyph->pointCount + 1] = (int16)t->awx;

	*aWidth = (uint16)t->awx;
	{
		uint16 ah;

#if SbPtCount >= 4
		{
			int32 xMid = (glyph->oox[glyph->pointCount + 0] + glyph->oox[glyph->pointCount + 1]) >> 1;
			int16 tsb, ymax, *ooy = glyph->ooy;
			int32 limit = glyph->pointCount;
			int i;

			ymax = ooy[0];
			for ( i = 1; i < limit; i++ ) {
				if ( ooy[i] > ymax ) ymax = ooy[i];
			}
			
			ah	= (uint16)t->upem;
			tsb	= (int16)(ah/10);

			ooy[glyph->pointCount + 2]			= (int16)(ymax + tsb);
			glyph->oox[glyph->pointCount + 2]	= (int16)xMid;

			ooy[glyph->pointCount + 3]			= (int16)(ooy[glyph->pointCount + 2] - ah);
			glyph->oox[glyph->pointCount + 3]	= (int16)xMid;
		}
#else
		ah = 0;
#endif
		*aHeight = ah;
	}
	t->glyph = NULL;
	FlipContourDirection( glyph );
	
	return glyph; 
}

static void ShellSortT2Cmap(cmap_t *pairs, int32 num_pair)
{
	int i, j;
	int32  incr = num_pair/2;
	uint32 tempindex;
	uint16  tempvalue;

	while (incr > 0)
	{
		for (i = incr; i < num_pair; i++)
		{
			j = i - incr;
			while (j >= 0)
			{
				if (pairs[j].IDCode > pairs[j+incr].IDCode)
				{
					
					tempindex = pairs[j].IDCode;
					tempvalue = pairs[j].glyphIndex;

					pairs[j].IDCode = pairs[j+incr].IDCode;
					pairs[j].glyphIndex = pairs[j+incr].glyphIndex;

					pairs[j+incr].IDCode = (uint16)tempindex;
					pairs[j+incr].glyphIndex = tempvalue;

					j -= incr;
				}
				else
				{
					j = -1;
				}
			}
		}
		incr = incr/2;
	}
}


static uint8 BSearchCTbl ( CFFClass *t, uint16 *indexPtr, uint16 theValue)
{
	int32 left, right, middle;
	int16 result;
	int32 nElements = t->NumCharStrings;

	left  = 0;
	right = nElements - 1;

	while ( right >= left )
	{
		middle = (left + right)/2;

		if (theValue == t->T2_CMAPTable[middle].IDCode)
			result = 0;
		else
			if (theValue < t->T2_CMAPTable[middle].IDCode)
				result = -1;
			else
				result = 1;

		if ( result == -1 )
			right = middle - 1;
		else
			left = middle + 1;

		if ( result == 0 )
		{
			*indexPtr = (uint16)t->T2_CMAPTable[middle].glyphIndex;
			return ( true );
		}
	}

if (debugOn)
	{
	int32 idx, offset = -5;
		
		while (offset < 6)
		{
			idx = left + offset;
			
			offset++;
		}
	}
	return ( false );
}

void tsi_T2ListChars(void *userArg, CFFClass *t, void *ctxPtr, int ListCharsFn(void *userArg, void *p, uint16 code))
{
int ii;
int8 checkStop = 0;

	for (ii = 0; !checkStop && (ii < 256); ii++)
	{
		if (t->charCodeToSID[ii] != 0xffff)
		{
			checkStop = (int8)ListCharsFn(userArg, ctxPtr, (uint16)ii);
		}
	}
}



uint16 tsi_T2PSName2CharCode( CFFClass *t, int8 *PSName)
{
uint16 aSid = 0;
uint16 ccode = 0;
int found;

	found = get_using_str_hashClass( t->T2_StringsHash, PSName, &aSid );
	if (found)
		found = get_using_uint16_hashClass( t->T2_SIDToCharCodeHash, aSid, (uint16*)&ccode );
	return ccode;
}



#endif 




