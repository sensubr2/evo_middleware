/* PANORAMAFONT_USED */
/*
 * SHAPET.c
 * Font Fusion Copyright (c) 1989-1999 all rights reserved by Bitstream Inc.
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

#include "syshead.h"

/* KBR - panorama engine configuration */
#include "pano_cfg.h"

#include "config.h"
#include "dtypes.h"
#include "tsimem.h"
#include "t2kstrm.h"
#include "glyph.h"
#include "autogrid.h"
#include "shapet.h"
#include "util.h"

#ifdef ALGORITHMIC_STYLES


#include "truetype.h"



void FF_SetAlgorithmicStyle(sfntClass *sfnt, T2K_AlgStyleDescriptor *StylePtr, int *errCode)
{

	assert( errCode != NULL );
	assert( sfnt != NULL );


	if (errCode == NULL)
		return;


	if (sfnt == NULL)
	{
		*errCode = T2K_ERR_NULL_MEM;
		return;
	}


	FF_SetStyling(sfnt, StylePtr);
}




void tsi_SHAPET_BOLD_METRICS( register hmtxClass *hmtx, tsiMemObject *mem, int16 UPEM, F16Dot16 params[] )
{
register int	i, limit;
int16			moveX, delta;
F16Dot16		multiplier = params[0];

	UNUSED(mem);


	if (hmtx == NULL)
		return;

	moveX = (int16)(UPEM/12);
	moveX = (int16)(util_FixMul( multiplier, moveX ) - moveX);
	delta = (int16)(moveX + moveX);
	limit = (int)hmtx->numGlyphs;

	for ( i = 0; i < limit; i++ )
	{
		hmtx->aw[i] = (uint16)(hmtx->aw[i] + delta);
	}
}



void tsi_SHAPET_BOLD_GLYPH( GlyphClass *glyph, tsiMemObject *mem, int16 UPEM, F16Dot16 params[] )
{
register int32	ctr, A, B, C, n;

int16	xA, xB, xC, yA, yB, yC, orig_xB, orig_yB;
int16	line1_pt1_x, line1_pt1_y;
int16	line1_pt2_x, line1_pt2_y;
int16	line2_pt1_x, line2_pt1_y;
int16	line2_pt2_x, line2_pt2_y;
int16	rot1Dx, rot1Dy;
int16	rot2Dx;
int16	*x, *y;

#ifdef SOMEDAY
int16	rot2Dy;
int16	clockWiseWinding = 1;
#endif

int16	maxMove, moveX = 20;

	F16Dot16 multiplier = params[0];

	moveX	= (int16)(UPEM/12);
	moveX	= (int16)(util_FixMul( multiplier, moveX ) - moveX);
	maxMove	= (int16)(moveX * 2);

	if ( maxMove < 0 )
		maxMove = (int16)-maxMove;

	if ( glyph->contourCount > 0 && moveX != 0 ) {
		n = glyph->ep[glyph->contourCount-1] + 1;

		x = (int16*)tsi_AllocMem( mem, (n+n) * sizeof(int16) );
		y = &x[n];
		for ( A = 0; A < n; A++ ) {
			x[A] = glyph->oox[A];
			y[A] = glyph->ooy[A];
		}

		for ( ctr = 0; ctr < glyph->contourCount; ctr++ ) {
			n = glyph->ep[ctr];
			A = n;
			xB = glyph->oox[A]; yB = glyph->ooy[A];
			B = glyph->sp[ctr];
			orig_xB = glyph->oox[B]; orig_yB = glyph->ooy[B];
			xC = orig_xB; yC = orig_yB;
			for ( ; B <= n; B++ ) {
				xA = xB; yA = yB;
				xB = xC; yB = yC;

				C = B + 1;
				if ( C > n ) {

					xC = orig_xB; yC = orig_yB;
				} else {
					xC = glyph->oox[C]; yC = glyph->ooy[C];
				}

				line1_pt1_x = xA;	line1_pt1_y = yA;
				line1_pt2_x = xB;	line1_pt2_y = yB;

				line2_pt1_x = xB;	line2_pt1_y = yB;
				line2_pt2_x = xC;	line2_pt2_y = yC;


				rot1Dx = (int16)-(line1_pt2_y - line1_pt1_y);
				rot1Dy = (int16)(line1_pt2_x - line1_pt1_x);

				rot2Dx = (int16)-(line2_pt2_y - line2_pt1_y);

#ifdef SOMEDAY
				rot2Dy = (int16)(line2_pt2_x - line2_pt1_x);
				if ( !clockWiseWinding ) {
					rot1Dx = (int16)-rot1Dx;
					rot1Dy = (int16)-rot1Dy;
					rot2Dx = (int16)-rot2Dx;
					rot2Dy = (int16)-rot2Dy;
				}
#endif

				if ( rot1Dx > 0 ) {
					line1_pt1_x = (int16)(line1_pt1_x + moveX);
					line1_pt2_x = (int16)(line1_pt2_x + moveX);
				} else if ( rot1Dx < 0 ) {
					line1_pt1_x = (int16)(line1_pt1_x - moveX);
					line1_pt2_x = (int16)(line1_pt2_x - moveX);
				}

				if ( rot2Dx > 0 ) {
					line2_pt1_x = (int16)(line2_pt1_x + moveX);
					line2_pt2_x = (int16)(line2_pt2_x + moveX);
				} else if ( rot2Dx < 0 ) {
					line2_pt1_x = (int16)(line2_pt1_x - moveX);
					line2_pt2_x = (int16)(line2_pt2_x - moveX);
				}

				if ( line1_pt2_x == line2_pt1_x ) {
					glyph->oox[B] = line1_pt2_x;
				} else {

					util_ComputeIntersection(line1_pt1_x, line1_pt1_y, line1_pt2_x, line1_pt2_y,
											 line2_pt1_x, line2_pt1_y, line2_pt2_x, line2_pt2_y,
											 &glyph->oox[B], &glyph->ooy[B] );
					{
						int32 dx, dy, abx, aby, dist;

						dx = glyph->oox[B] - xB;
						dy = glyph->ooy[B] - yB;

						abx = dx > 0 ? dx : -dx;
						aby = dy > 0 ? dy : -dy;
						dist = abx > aby ? abx + (aby>>1) : aby + (abx>>1);
						if ( dist > maxMove ) {
							dx = dx * maxMove / dist;
							dy = dy * maxMove / dist;
							glyph->oox[B] = (int16)(xB + dx);
							glyph->ooy[B] = (int16)(yB + dy);
						}
					}
				}
				A = B;
			}
		}

		for ( ctr = 0; ctr < glyph->contourCount; ctr++ ) {
			n = glyph->ep[ctr];
			A = n;
			for ( B = glyph->sp[ctr]; B <= n; B++ ) {
				if ( (x[B] - x[A]) * (glyph->oox[B] - glyph->oox[A])  < 0 ) {

					glyph->oox[B] = glyph->oox[A];
				}
				if ( (y[B] - y[A]) * (glyph->ooy[B] - glyph->ooy[A])  < 0 ) {

					glyph->ooy[B] = glyph->ooy[A];
				}
				A = B;
			}
		}
		for ( ctr = 0; ctr < glyph->contourCount; ctr++ ) {
			int32 sum, count;
			n = glyph->ep[ctr];
			A = n;
			sum = glyph->oox[A]; count = 1;
			for ( B = glyph->sp[ctr]; B <= n; B++ ) {
				if ( x[B] == x[A] ) {
					sum += glyph->oox[B]; count++;
					continue;
				}
				if ( count > 1 ) {
					sum /= count;
					glyph->oox[A] 	= (int16)sum;
					glyph->oox[--B] = (int16)sum;
					while( count-- > 2 ) {
						glyph->oox[--B] = (int16)sum;
					}
				}
				A = B;
				sum = glyph->oox[A]; count = 1;
			}
		}

		tsi_DeAllocMem( mem, (void*)x );
	}
}

#endif


#ifdef SOMEDAY

SHAPETClass *tsi_NewSHAPETClass( tsiMemObject *mem )
{

register SHAPETClass *t = (SHAPETClass *)tsi_AllocMem( mem, sizeof( SHAPETClass ) );

	t->mem = mem;
	return t;
}


void tsi_DeleteSHAPETClass( SHAPETClass *t )
{
	if ( t != NULL ) {

		tsi_DeAllocMem( t->mem, (void*)t );
	}
}

#endif





