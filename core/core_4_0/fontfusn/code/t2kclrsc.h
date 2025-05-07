/*
 * T2KCLRSC.H
 * Copyright (C) 1989-1998 all rights reserved by Type Solutions, Inc. Plaistow, NH, USA.
 * Author: Sampo Kaasila
 *
 * This software is the property of Type Solutions, Inc. and it is furnished
 * under a license and may be used and copied only in accordance with the
 * terms of such license and with the inclusion of the above copyright notice.
 * This software or any other copies thereof may not be provided or otherwise
 * made available to any other person or entity except as allowed under license.
 * No title to and ownership of the software or intellectual property
 * therewithin is hereby transferred.
 *
 * This information in this software is subject to change without notice
 */
#ifndef __T2K_CLRSC__
#define __T2K_CLRSC__
#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

#ifdef ENABLE_T2KE

typedef void (*PF_GetARGB) ( F16Dot16 data[], uint32 fnum );

#define T2K_SCALE_BY_CONTOUR 	0
#define T2K_SCALE_BY_EM			1

typedef struct {
	short	numContoursInThisPlane;	/* valid values are [1...n] 			*/
	short	scaleType;
	int32	curveType;				/* valid values are 2 or 3 				*/
	uint32	paintType;				/* if set to == 0, then use ARGB, else it is == to func#		*/
	uint32	ARGB;					/* 1 byte each for alpha, R, G, and B if paintType == 0	*/
	
	
	int32	axis0OrigX,		axis0OrigY;
	int32	axis0DeltaX,	axis0DeltaY;
	int32	axis0Length;
	
	int32	axis1OrigX,		axis1OrigY;
	int32	axis1DeltaX,	axis1DeltaY;
	int32	axis1Length;
} tsiColorDescriptor;

typedef struct {
	/* public */
	long left, right, top, bottom;
	F26Dot6 fTop26Dot6, fLeft26Dot6;
	long rowBytes;
	uint32 *baseARGB;
	int internal_baseARGB;
		
	/* private */
	long numColorPlanes;
	tsiScanConv **scArr;					/* tsiScanConv *scArr[numColorPlanes] */
	tsiColorDescriptor *colorDescriptor;	/* colorDescriptor[numColorPlanes] */
	F16Dot16 em0Dx, em0Dy, em0Len;
	F16Dot16 em1Dx, em1Dy, em1Len;
	
	tsiMemObject *mem;
	void	*T2KE;
} tsiColorScanConv;


tsiColorScanConv *tsi_NewColorScanConv(	tsiMemObject *mem, void	*T2KE, void *t2kHandle, short numberOfContours, short *startPtr, short *endPtr,
										tsiColorDescriptor *colorDescriptor, long numColorPlanes,
				              			long *xPtr, long *yPtr, char *onCurvePtr, uint8 greyScaleLevel, short *oox, short *ooy, uint16 UPEM, F26Dot6 oneHalfFUnit );

void MakeColorBits( tsiColorScanConv *t, uint8 greyScaleLevel, char xWeightIsOne, char omitBitMap, FF_GetCacheMemoryPtr funcptr, void *theCache );

void tsi_DeleteColorScanConv( tsiColorScanConv *t );
#endif /* ENABLE_T2KE */


#ifdef __cplusplus
}
#endif  /* __cplusplus */
#endif /* __T2K_CLRSC__ */
