/*
	$Header: /home/archive/FontFusion/FontFusion/core/t2kextra.c,v 1.43 2012/01/19 21:11:59 sflynn Exp $

 * t2kextra.c
 * Font Fusion Copyright (c) 1989-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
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
#include FF_T2K_HEADER
#include FF_T2KEXTRA_HEADER




#ifdef T2K_SCALER

#ifdef ENABLE_T2K_TV_EFFECTS


static void T2K_CastRaysOfLightAndDarkness( T2K_TVFilterParams *myParams, uint32 *baseARGB, int32 widthB, int32 heightB, int32 rowBytesB, int32 N )
{
	register int32 x, y, x_start, y_start, max, n, i, n_start, n_end, n_mid;
	register uint32 p1;
	int dist, state, start_level, end_level, raised = 0, depressed = 0;
	uint32 RGB_A = 0, RGB_B = 0, RGB1 = 0, RGB2 = 0;
	int32 loop, index, indexStart, indexEnd;

	{
		uint32 sunnyRGB, darkRGB;

		darkRGB  = myParams->borderR; darkRGB <<= 8;
		darkRGB |= myParams->borderG; darkRGB <<= 8;
		darkRGB |= myParams->borderB;

		sunnyRGB  = myParams->sunnyBorderR; sunnyRGB <<= 8;
		sunnyRGB |= myParams->sunnyBorderG; sunnyRGB <<= 8;
		sunnyRGB |= myParams->sunnyBorderB;

		if ( myParams->selector == 1 ) { 
			RGB_A = sunnyRGB;
			RGB_B = darkRGB;
			depressed = 0;
			raised    = 1;
		} else if ( myParams->selector == 2 ) {    
			RGB_A = darkRGB;
			RGB_B = sunnyRGB;
			depressed = 1;
			raised    = 0;
		} else {
			CLIENT_ASSERT( false );
		}
	}

	
	
	
	for ( x = 0; x < N; x++ ) {
		p1 = baseARGB[x];
		if ( p1 > 0 ) {
			CLIENT_ASSERT( p1 <= 126+1 );
			p1 <<= 24;
			if ( p1 <  (127<<24) ) {
				p1 += 0x80000000;
			}
			baseARGB[x] = p1;
		}
	}

	max = heightB;
	if ( max < widthB) max = widthB;

	
	
	for ( loop = 0; loop < 2; loop++ ) {
		indexStart	= loop;
		indexEnd	= loop == 0 ? heightB : widthB;
		p1			= 0;
		for ( index = indexStart; index < indexEnd; index++ ) {
			if ( loop == 0 ) {
				x_start = 0;
				y_start = index;
			} else {
				x_start = index;
				y_start = 0;
			}
			state = 0; n_start = n_end = 0;
			start_level = end_level = 0;

			dist = 0;
			for ( n = 0; n < max; n++ ) {
				x = x_start + n;
				if ( x >= widthB  )
					break; 
				y = y_start + n;
				if ( y >= heightB )
					break; 
				dist++;
			}
			for ( n = 0; n < dist; n++ ) {
				x = x_start + n;
				y = y_start + n;
				p1 = baseARGB[ y * rowBytesB + x];
				CLIENT_ASSERT( x < widthB );
				CLIENT_ASSERT( y < heightB );

				if ( state == 0 ) {
					if ( p1 < 0x80000000 ) {
						start_level = p1 == 0 ? 0 : 1;
					} else {
						state = 1;
						n_start = n;
						n_end   = n;
						if ( n >= dist-1) {
							end_level = 0;
							goto draw_ray; 
						}
					}
				} else {
					if ( p1 >= 0x80000000 ) {
						n_end = n;
						if ( n >= dist-1) {
							end_level   = 0;
							goto draw_ray; 
						}
					} else {
						end_level = p1 == 0 ? 0 : 1;
draw_ray:
						
						n_mid = n_end;

						if ( start_level < end_level ) {
							
							RGB1 = RGB_A;
						} else if ( start_level > end_level ) {
							
							RGB1 = RGB_B;
						} else if ( start_level == 0 && end_level == 0 ) {
							
							RGB1 = RGB_A;
							RGB2 = RGB_B;
							n_mid = (n_start + n_end + 0)/2 - raised;
						} else {
							
							RGB1 = RGB_B;
							RGB2 = RGB_A;
							n_mid = (n_start + n_end + 0)/2  - depressed;
						}
						for ( i = n_start; i <= n_mid; i++ ) {
							x = x_start + i;
							y = y_start + i;
							p1 = baseARGB[ y * rowBytesB + x];
							CLIENT_ASSERT( p1 >= 0x80000000 );
							p1 -= 0x80000000;
							CLIENT_ASSERT( p1 <  ( 127 << 24 ) );
							baseARGB[ y * rowBytesB + x] = p1 | RGB1;
						}
						for ( i = n_mid+1; i <= n_end; i++ ) {
							x = x_start + i;
							y = y_start + i;
							p1 = baseARGB[ y * rowBytesB + x];
							CLIENT_ASSERT( p1 >= 0x80000000 );
							p1 -= 0x80000000;
							CLIENT_ASSERT( p1 <  ( 127 << 24 ) );
							baseARGB[ y * rowBytesB + x] = p1 | RGB2;
						}
						state	= 0;
						n_start	= n;
						start_level = end_level;
					}
				}
			}
		}
	} 


	
	for ( x = 0; x < N; x++ ) {
		p1 = baseARGB[x];
		if ( p1 > 0 ) {
			register uint32 RGB;
			CLIENT_ASSERT( p1 < 0x80000000 );
			RGB = p1 & 0x00FFFFFF;
			p1 >>= 24;
			if ( p1 > T2K_BLACK_VALUE ) p1 = T2K_BLACK_VALUE;
			p1 = p1 + p1 + (p1>>5); 
			p1 <<= 24;
			baseARGB[x] = p1 | RGB;
		}
	}
}




void T2K_TV_Effects( T2K *t, void *params )
{
	T2K_TVFilterParams *myParams = (T2K_TVFilterParams *)params;
	uint8 greyScaleLevel = myParams->greyScaleLevel;
	uint8 selector = myParams->selector;
	int32 dX = myParams->dX;
	int32 dY = myParams->dY;
	uint32 R = myParams->Red;
	uint32 G = myParams->Green;
	uint32 B = myParams->Blue;
	uint32 borderR = myParams->borderR;
	uint32 borderG = myParams->borderG;
	uint32 borderB = myParams->borderB;

	register int32 i, N, j, yDist, xDist;
	register int32 x, y, widthA, widthB, heightA, heightB, rowBytesA, rowBytesB;
	register uint32 *baseARGB, *ptr32 = NULL;
	register uint8 *baseGrey = (uint8 *)t->baseAddr;
	register uint32 result, alpha;
	register int gray = greyScaleLevel != BLACK_AND_WHITE_BITMAP;

	CLIENT_ASSERT( R < 256 );
	CLIENT_ASSERT( G < 256 );
	CLIENT_ASSERT( B < 256 );
	CLIENT_ASSERT( borderR < 256 );
	CLIENT_ASSERT( borderG < 256 );
	CLIENT_ASSERT( borderB < 256 );
	if(selector < 4)
	{
		CLIENT_ASSERT( dX > 0 && dX < 3 );
		CLIENT_ASSERT( dY > 0 && dY < 3 );
	}

	heightA			= t->height;
	widthA			= t->width;
	rowBytesA		= t->rowBytes;

	yDist			= dY + dY;
	xDist			= dX + dX;
	heightB			= heightA;
	widthB			= widthA;

	if ( selector == 0) {
		if(widthB == 0)
		{
			widthB  += dX;
		}
	} else if ( selector == 4 || selector == 5 ) {
		heightB += dY;
		widthB  += dX;
	} else { 
		heightB += yDist;
		widthB  += xDist;
		t->fTop26Dot6		+= dY << 6;
		t->vert_fTop26Dot6	+= dY << 6;
	}

	
	if ( heightA == 0 )	{
		heightB = 0;
	}

	rowBytesB	= widthB;
	t->rowBytes	= rowBytesB;
	t->height	= heightB;
	t->width	= widthB;

	if ( (baseGrey == NULL ) ) {
		N = 0;
	} else {
		N = rowBytesB * heightB;
	}

	
	baseARGB = NULL;
	t->internal_baseARGB = false;
	if ( t->GetCacheMemory != NULL ) {
		baseARGB  = (uint32 *) t->GetCacheMemory( t->theCache,  N * sizeof( uint32 ) ); 
	}
	if ( baseARGB == NULL ) {
		baseARGB = (uint32 *) tsi_AllocMem( t->mem, N * sizeof( uint32 ) ); CLIENT_ASSERT( baseARGB != NULL );
		t->internal_baseARGB = true;
	}
	t->baseARGB		= baseARGB;

	CLIENT_ASSERT( T2K_BLACK_VALUE == 126 );

	if ( N != 0 ) {
	
	for ( i = 0; i < N; i++ ) {
		baseARGB[i] = 0;
	}
	
	if ( selector == 0 ) {
		register uint32 RGB, tmp32;

		RGB  = R; RGB <<= 8;
		RGB |= G; RGB <<= 8;
		RGB |= B;
		ptr32 = baseARGB;
		if ( gray ) {
			for ( i = 0; i < N; i++ ) {
				alpha    = baseGrey[i];
				alpha	 = alpha + alpha + (alpha>>5); 
				tmp32    = alpha;
				tmp32  <<= 24;
				tmp32   |= RGB;
				ptr32[i] = tmp32;
			}
		} else {
			for (i = 0, y = 0; y < heightA; y++) {
				for (x = 0; x < widthA; x++) {
					tmp32 = (uint32)(baseGrey[(y*rowBytesA*8 + x)>>3] & (0x80 >> (x&7)) ? 255 : 0);
					tmp32  <<= 24;
					tmp32   |= RGB;
					ptr32[i++] = tmp32;
				}
			}
		}
	} else {
		if ( selector == 4 || selector == 5 ) {
			register uint32 RGB;
			RGB  = borderR; RGB <<= 8;
			RGB |= borderG; RGB <<= 8;
			RGB |= borderB;
			ptr32 = &baseARGB[dY * widthB ]; 
			if ( selector == 5 ) {	
				ptr32 += dX;
			} else {				
				;
			}
			for ( y =  0; y < heightA; y++ ) {
				for ( x = 0; x < widthA; x++ ) {
					if ( gray ) {
						alpha = baseGrey[x];
					} else {
						alpha = (uint32)(baseGrey[x>>3] & (0x80 >> (x&7)) ? T2K_BLACK_VALUE : 0);
					}
					alpha	= alpha + alpha + (alpha>>5);
					*ptr32++ = ((alpha << 24) | RGB);
				}
				baseGrey += rowBytesA;
				ptr32 += widthB - widthA;
			}
		} else if ( selector == 1 || selector == 2 || selector == 3 ) {
			
			ptr32 = &baseARGB[(dY+dY) * widthB ]; 
			for ( y =  0; y < heightA; y++ ) {
				for ( x = 0; x < widthA; x++ ) {
					if ( gray ) {
						alpha = baseGrey[x];
					} else {
						alpha = (uint32)(baseGrey[x>>3] & (0x80 >> (x&7)) ? T2K_BLACK_VALUE : 0);
					}
					if ( alpha != 0  ) {
						for ( j = yDist; j > 0; j-- ) { 
							if ( alpha > *ptr32 ) *ptr32 = alpha;
							ptr32 -= widthB;
						}
						for ( j = xDist; j > 0; j-- ) { 
							if ( alpha > *ptr32 ) *ptr32 = alpha;
							ptr32++;
						}
						for ( j = yDist; j > 0; j-- ) {	
							if ( alpha > *ptr32 ) *ptr32 = alpha;
							ptr32 += widthB;
						}
						for ( j = xDist; j > 0; j-- ) { 
							if ( alpha > *ptr32 ) *ptr32 = alpha;
							ptr32--;
						}
					}
					ptr32++;
				}
				baseGrey += rowBytesA;
				ptr32 += widthB - widthA;
			}

			if ( selector == 1 || selector == 2 ) {
				ptr32   = &baseARGB[(0 + dY) * widthB + 0 + dX ];
				
				baseGrey = (uint8 *)t->baseAddr;
				for ( y =  0; y < heightA; y++ ) {
					for ( x = 0; x < widthA; x++ ) {
						if ( gray ) {
							alpha = baseGrey[x];
						} else {
							alpha = (uint32)(baseGrey[x>>3] & (0x80 >> (x&7)) ? T2K_BLACK_VALUE : 0);
						}
						if ( alpha == T2K_BLACK_VALUE ) *ptr32 = T2K_BLACK_VALUE+1; 
						ptr32++;
					}
					baseGrey += rowBytesA;
					ptr32 += widthB - widthA;
				}
			}
		}
		
		if ( selector == 3  ) {
			register uint32 RGB;
			RGB  = borderR; RGB <<= 8;
			RGB |= borderG; RGB <<= 8;
			RGB |= borderB;
			for ( i = 0; i < N; i++ ) {
				result = baseARGB[i];
				if ( result > 0 ) {
					CLIENT_ASSERT( result <= 126 );
					result	= result + result + (result>>5); 
					result <<= 24;
					result |= RGB;
					baseARGB[i] = result;
				}
			}
		} else if ( selector == 1 || selector == 2 ) {
			T2K_CastRaysOfLightAndDarkness( myParams, baseARGB, widthB, heightB, rowBytesB, N );
		}
	}
	if ( (selector == 1 || selector == 2 || selector == 3 || selector == 4 || selector == 5) ) {
		
		baseGrey = (uint8 *)t->baseAddr;
		if ( selector == 1 || selector == 2 || selector == 3  ) {
			ptr32   = &baseARGB[(0 + dY) * widthB + 0 + dX ];
		} else if ( selector == 4 ) {
			ptr32   = &baseARGB[0 * widthB + dX  ];	
		} else if ( selector == 5 ) {
			ptr32   = &baseARGB[0 * widthB + 0  ];	
		}

		for ( y =  0; y < heightA; y++ ) {
			for ( x = 0; x < widthA; x++ ) {
				if ( gray ) {
					alpha = baseGrey[x];
				} else {
					alpha = (uint32)(baseGrey[x>>3] & (0x80 >> (x&7)) ? T2K_BLACK_VALUE : 0);
				}
				if ( alpha != 0 ) {
					uint32 old_alpha, oldR,oldG,oldB;

					alpha		= alpha + alpha + (alpha>>5); 		
					result		= *ptr32;
					old_alpha	= (uint32)( result >> 24);

					if(old_alpha != 0)
					{
						oldR		= (uint32)((result >> 16) & 0xff);	
						oldG		= (uint32)((result >>  8) & 0xff);	
						oldB		= (uint32)( result & 0xff);			
						old_alpha	= old_alpha + (old_alpha>>7);		

						alpha++;										
						oldR		= oldR + (alpha*( R - oldR ) >> 8);
						oldG		= oldG + (alpha*( G - oldG ) >> 8);
						oldB		= oldB + (alpha*( B - oldB ) >> 8);
						alpha 		= old_alpha + (alpha*(256-old_alpha) >> 8) - 1; 
					}
					else
					{
						oldR = R; oldG = G; oldB = B;
					}

					result  = (uint32)alpha;	result <<= 8;
					result |= oldR; 			result <<= 8;
					result |= oldG; 			result <<= 8;
					result |= oldB;

					*ptr32 = result;
				}
				ptr32++;
			}
			baseGrey += rowBytesA;
			ptr32 += widthB - widthA;
		}
	}
	}

	if ( t->baseAddr != NULL && t->internal_baseAddr ) {
		tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP ); t->baseAddr = NULL;
		t->internal_baseAddr = 0;
	}

	
	if (t->baseARGB)
		t->rowBytes = t->width * 4;

}
#endif 



#ifdef ENABLE_COLORBORDERS



void T2K_CreateBorderedCharacter( T2K *t, void *params )
{
	T2K_BorderFilerParams *myParams = (T2K_BorderFilerParams *)params;
	uint8 greyScaleLevel = myParams->greyScaleLevel;
	int32 dX = myParams->dX;
	int32 dY = myParams->dY;
	uint32 R = myParams->Red;
	uint32 G = myParams->Green;
	uint32 B = myParams->Blue;
	uint32 borderR = myParams->borderR;
	uint32 borderG = myParams->borderG;
	uint32 borderB = myParams->borderB;
	register int32 i, N, j, yDist, xDist;
	register int32 x, y, widthA, widthB, heightA, heightB, rowBytesA, rowBytesB;
	register uint32 *baseARGB, *ptr32, *p, *pUp, *pDown;
	register uint8 *baseGrey = (uint8 *)t->baseAddr;
	register uint32 result, alpha;
	register int gray = greyScaleLevel != BLACK_AND_WHITE_BITMAP;

	CLIENT_ASSERT( R < 256 );
	CLIENT_ASSERT( G < 256 );
	CLIENT_ASSERT( B < 256 );
	CLIENT_ASSERT( borderR < 256 );
	CLIENT_ASSERT( borderG < 256 );
	CLIENT_ASSERT( borderB < 256 );

	heightA		= t->height;
	widthA		= t->width;
	rowBytesA	= t->rowBytes;

	yDist		= dY + dY;
	xDist		= dX + dX;
	heightB		= heightA 	+ yDist;
	widthB		= widthA 	+ xDist;
	rowBytesB	= widthB;

	if ( heightA == 0 )	{
		heightB = 0;
	}

	if ( t->xAdvanceWidth16Dot16 != 0 ) {
		if ( t->is_Identity ) {
			t->xAdvanceWidth16Dot16			+= (xDist<<16);
			t->xLinearAdvanceWidth16Dot16	+= (xDist<<16);
		} else {
			F16Dot16 multiplier, awDist1;
			int32 maxDist = xDist;

			if ( maxDist < yDist )
				maxDist = yDist;

			awDist1 = util_EuclidianDistance(t->xLinearAdvanceWidth16Dot16,
				t->yLinearAdvanceWidth16Dot16);

			multiplier = util_FixDiv( awDist1 + (maxDist<<16), awDist1 );

			t->xAdvanceWidth16Dot16 = util_FixMul( multiplier, t->xAdvanceWidth16Dot16);
			t->yAdvanceWidth16Dot16 = util_FixMul( multiplier, t->yAdvanceWidth16Dot16);

			t->xLinearAdvanceWidth16Dot16 = util_FixMul( multiplier, t->xLinearAdvanceWidth16Dot16);
			t->yLinearAdvanceWidth16Dot16 = util_FixMul( multiplier, t->yLinearAdvanceWidth16Dot16);
		}
	}

	t->fTop26Dot6		+= dY << 6; 
	t->vert_fTop26Dot6	+= dY << 6;

	
	t->rowBytes			 = rowBytesB << 2;
	t->height			 = heightB;
	t->width			 = widthB;

	if ( baseGrey == NULL ) {
		N = 0;
	} else {
		N = rowBytesB * heightB;
	}

	
	baseARGB = NULL;
	t->internal_baseARGB = false;
	if ( t->GetCacheMemory != NULL ) {
		baseARGB = (uint32*)t->GetCacheMemory( t->theCache,  N * sizeof( uint32 ) ); 
	}
	if ( baseARGB == NULL ) {
		baseARGB = (uint32*)tsi_AllocMem( t->mem, N * sizeof( uint32 ) ); CLIENT_ASSERT( baseARGB != NULL );
		t->internal_baseARGB = true;
	}
	t->baseARGB = baseARGB;

	CLIENT_ASSERT( T2K_BLACK_VALUE == 126 );

	if ( N != 0 ) {
	
	for ( i = 0; i < N; i++ ) {
		baseARGB[i] = 0;
	}
	
		ptr32 = &baseARGB[dY * widthB + dX ]; 	
	for ( y =  0; y < heightA; y++ ) {
		for ( x = 0; x < widthA; x++ ) {
			if ( gray ) {
				alpha = baseGrey[x];
			} else {
				alpha = (uint32)(baseGrey[x>>3] & (0x80 >> (x&7)) ? T2K_BLACK_VALUE : 0);
			}
			if ( alpha != 0  ) {
				alpha	= alpha + alpha + (alpha>>5); 

					
					for ( p = ptr32 - dX; p <ptr32; p++ )
					{
						if ( alpha > *p )
							*p = alpha;
				}

					p += dX;

					
					for( ; p> ptr32; p--)
					{
						if ( alpha > *p )
							*p = alpha;
				}
					pUp = ptr32 + dX + 1;
					pDown = ptr32 + dX + 1;

					
					for(j = 0; j < dY; j++)
					{
						pUp -= (rowBytesB + xDist +1);
						pDown += (rowBytesB - xDist-1);

						for(i=0; i <= xDist; i++)
						{
							if(alpha > *pUp)
								*pUp = alpha;

							if(alpha > *pDown)
								*pDown = alpha;

							pUp++;
							pDown++;
				}
				}
			}
			ptr32++;
		}
		baseGrey += rowBytesA;
			ptr32 += dX << 1;
	}
	{
		register uint32 RGB;
		RGB  = borderR; RGB <<= 8;
		RGB |= borderG; RGB <<= 8;
		RGB |= borderB;

		for ( i = 0; i < N; i++ ) {
			result = baseARGB[i];
			result <<= 24;
			result |= RGB;
			baseARGB[i] = result;
		}
	}
	
	baseGrey = (uint8 *)t->baseAddr;
	ptr32   = &baseARGB[(0 + dY) * widthB + 0 + dX ];
	for ( y =  0; y < heightA; y++ ) {
		for ( x = 0; x < widthA; x++ ) {
			if ( gray ) {
				alpha = baseGrey[x];
			} else {
				alpha = (uint32)(baseGrey[x>>3] & (0x80 >> (x&7)) ? T2K_BLACK_VALUE : 0);
			}
			if ( alpha != 0 ) {
				uint32 old_alpha, oldR,oldG,oldB;

				alpha	= alpha + alpha + (alpha>>5); 
				
				result	= *ptr32;
				old_alpha	= (uint32)( result >> 24);
				oldR		= borderR; 
				oldG		= borderG; 
				oldB		= borderB; 
				alpha++;	
				old_alpha	= old_alpha + (old_alpha>>7); 

				oldR		= oldR + (alpha*( R - oldR ) >> 8); 
				oldG		= oldG + (alpha*( G - oldG ) >> 8);
				oldB		= oldB + (alpha*( B - oldB ) >> 8);
				alpha		= old_alpha + (alpha*(256-old_alpha) >> 8) - 1; 
				

				result  = (uint32)alpha;	result <<= 8;
				result |= oldR; 			result <<= 8;
				result |= oldG; 			result <<= 8;
				result |= oldB;

				*ptr32 = result;
			}
			ptr32++;
		}
		baseGrey += rowBytesA;
		ptr32 += widthB - widthA;
	}
	}

	if ( t->baseAddr != NULL && t->internal_baseAddr ) {
		tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP );
		t->baseAddr = NULL;
	}

}
#endif 


#ifdef ENABLE_BOLDFILTER

void T2K_CreateBoldCharacter( T2K *t, void *params )
{
	T2K_BoldFilterParams *myParams = (T2K_BoldFilterParams *)params;
	register int32 dX = myParams->dX;
	register int32 N, j;
	register int32 x, y, widthA, height, rowBytesA, rowBytesB;
	register uint8 *ptr8, alpha, *baseAddrA = (uint8 *)t->baseAddr;
	register uint16 alpha1;
	int32	widthB;
	uint8	*baseAddrB;
	int	internal_baseAddrB;

#ifdef DO_PARTIAL_BOLD
	
	dX = 1;
#else
	CLIENT_ASSERT( dX > 0 );
#endif

	height			= t->height;
	widthA			= t->width;
	rowBytesA		= t->rowBytes;

	widthB			= widthA + dX;
	rowBytesB		= widthB;

	if ( myParams->greyScaleLevel == BLACK_AND_WHITE_BITMAP ) 
	{
		rowBytesB = (widthB+7) >> 3;
	}
	else
	{
		rowBytesB = widthB;
	}

#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
	rowBytesB	= (rowBytesB+3) & (~3);
#endif 

	if ( t->xAdvanceWidth16Dot16 != 0 ) {
		if ( t->is_Identity ) {
			t->xAdvanceWidth16Dot16			+= (dX<<16);
			t->xLinearAdvanceWidth16Dot16	+= (dX<<16);
		} else {
			F16Dot16 multiplier, awDist1;

			awDist1		= util_EuclidianDistance( t->xLinearAdvanceWidth16Dot16, t->yLinearAdvanceWidth16Dot16 );
			multiplier	= util_FixDiv( awDist1 + (dX<<16), awDist1 );

			t->xAdvanceWidth16Dot16 = util_FixMul( multiplier, t->xAdvanceWidth16Dot16);
			t->yAdvanceWidth16Dot16 = util_FixMul( multiplier, t->yAdvanceWidth16Dot16);
			t->xLinearAdvanceWidth16Dot16 = util_FixMul( multiplier, t->xLinearAdvanceWidth16Dot16);
			t->yLinearAdvanceWidth16Dot16 = util_FixMul( multiplier, t->yLinearAdvanceWidth16Dot16);
		}
	}

	
	if ( (baseAddrA == NULL) ) {
		N = 0;
	} else {
	    N = rowBytesB * height;
	}

	baseAddrB	= NULL;
	internal_baseAddrB = false;
	if ( t->GetCacheMemory != NULL && t->okForFilterToTalkToCache) {
		baseAddrB = (uint8*)t->GetCacheMemory( t->theCache,  N * sizeof( uint8 ) ); 
	}
	if ( (baseAddrB == NULL) && (N) ) {
		baseAddrB = (uint8*)tsi_AllocMem( t->mem, N * sizeof( uint8 ) ); CLIENT_ASSERT( baseAddrB != NULL );
		internal_baseAddrB = true;
	}

	
	ptr8 = baseAddrB;
	for ( j = 0; j < N; j++ ) {
		ptr8[j] = 0;
	}

	
	if ( N != 0 ) {
		if ( myParams->greyScaleLevel != BLACK_AND_WHITE_BITMAP ) {

			
			for ( y =  0; y < height; y++ ) {
				for ( x = 0; x < widthA; x++ ) {

					if ( (alpha = baseAddrA[x]) != 0  ) {
#ifdef DO_PARTIAL_BOLD
						
						if ( alpha > ptr8[x] ) ptr8[x] = alpha;

						alpha = (uint8)((alpha>>1) + (alpha>>3));	

						if ( alpha > ptr8[x+1] ) ptr8[x+1] = alpha;
#else
						
						for ( j = 0; j <= dX; j++ ) { 
							
							alpha1 =  (uint16)(ptr8[x+j] + alpha);
							if(alpha1 > T2K_BLACK_VALUE)
							{
							   alpha1 = T2K_BLACK_VALUE;
							}
							ptr8[x+j] = (uint8)alpha1;
						}
#endif
					}
				}
				baseAddrA	+= rowBytesA;
				ptr8		+= rowBytesB;
			}
		} else {
			
			for ( y =  0; y < height; y++ ) {
				for ( x = 0; x < widthA; x++ ) {
					if ( (baseAddrA[x>>3] & (0x80 >> (x&7))) != 0  ) {
						for ( j = 0; j <= dX; j++ ) { 
							ptr8[(x+j)>>3] |= (0x80 >> ((x+j)&7));
						}
					}
				}
				baseAddrA	+= rowBytesA;
				ptr8		+= rowBytesB;
			}
		}

		if ( t->baseAddr != NULL && t->internal_baseAddr ) {
			tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP ); 
		}

		
		t->rowBytes				= rowBytesB;
		t->width				= widthB;
	}

	t->baseAddr				= baseAddrB;
	t->internal_baseAddr	= internal_baseAddrB;

}
#endif 

#ifdef ENABLE_STRONG_FILTER
void T2K_CreateStrongCharacter( T2K *t, void *params )
{
	T2K_StrongFilterParams * myParams = (T2K_StrongFilterParams *)params;
	uint16 strFactor = (uint16)myParams->strongFactor;
	F16Dot16 newFactor = 0;
	register uint16 x = 0;
	register uint16 y = 0;
	register uint16 k = 0;
	register uint16 alpha = 0;
	register uint8 * baseAddrA = t->baseAddr;

	register int32 N, j;
	register uint8 *ptr8;
	uint8	*baseAddrB;
	int	internal_baseAddrB;

	int32 width  = t->width;
	int32 height = t->height;
	uint16 rowBytes  = (uint16)(t->rowBytes);

	if( (myParams->greyScaleLevel == BLACK_AND_WHITE_BITMAP) || (baseAddrA == NULL) )
	{
		
#ifdef FF_DEBUG
		if(baseAddr == NULL)
		{
			printf("BaseAddr is NULL\n");
		}
		else
		{
			printf("Strong filter is only for Greyscale Mode\n");
		}
#endif 
		return;
	}

#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
	rowBytes	= (rowBytes+3) & (~3);
#endif 

	
	if ( (baseAddrA == NULL) ) {
		N = 0;
	} else {
	    N = rowBytes * height;
	}

	baseAddrB	= NULL;
	internal_baseAddrB = false;
	if ( t->GetCacheMemory != NULL && t->okForFilterToTalkToCache) {
		baseAddrB = (uint8*)t->GetCacheMemory( t->theCache,  N * sizeof( uint8 ) ); 
	}
	if ( (baseAddrB == NULL) && (N) ) {
		baseAddrB = (uint8*)tsi_AllocMem( t->mem, N * sizeof( uint8 ) ); 
		CLIENT_ASSERT( baseAddrB != NULL );
		internal_baseAddrB = true;
	}

	
	ptr8 = baseAddrB;
	for ( j = 0; j < N; j++ ) {
		ptr8[j] = baseAddrA[j];
	}

	newFactor = ((ONE16Dot16 + util_FixDiv((strFactor << 16), (100 << 16))) );
	for(y = 0; y < height; y++)
	{
		for(x = 0; x < width; x++)
		{
			alpha = baseAddrA[k + x];
			if(alpha > 64)
			{
				alpha = (uint16)( (util_FixMul( newFactor, (F16Dot16)((F16Dot16)alpha << 16) ) + 0x8000) >> 16);

				if(alpha > T2K_BLACK_VALUE)
				{
					baseAddrB[k + x] = T2K_BLACK_VALUE;
				}
				else
				{
					baseAddrB[k + x] = (uint8)alpha;
				}

			}
		}
		k = (uint16)(k + rowBytes);
	}

	if ( t->baseAddr != NULL && t->internal_baseAddr ){
		tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP );
	}

	t->baseAddr				= baseAddrB;
	t->internal_baseAddr	= internal_baseAddrB;
}
#endif 


#ifdef DRIVE_8BIT_LCD
static const uint8 distributionTableG[] =
{
	0,0,0,0,0,
	0,1,1,1,0,
	0,2,2,2,0,
	1,2,3,2,1,
	1,3,4,3,1,
	1,4,5,4,1,
	2,4,6,4,2,
	2,5,7,5,2,
	2,6,8,6,2,
	3,6,9,6,3,
	3,7,10,7,3
};


static const uint8 distributionTable3B[] =
{
	0,0,0,0,0,
	1,1,1,0,0,
	2,2,2,0,0,
	3,3,3,0,0,
	3,3,4,1,1,
	4,4,5,1,1,
	5,5,6,1,1,
	6,6,7,1,1,
	7,7,8,1,1,
	8,8,9,1,1,
	9,9,10,1,1
};
#endif 

#ifdef ENABLE_LCD_OPTION



#ifdef SAMPLE_PIXEL_USAGE
extern int pixelUsageCleared;
extern int pixelUsage[];
#endif 

#define BUFFER_ROW_BYTES_SIZE 128

#endif 


#ifdef ENABLE_EXTENDED_LCD_OPTION

#ifndef BUFFER_ROW_BYTES_SIZE
#define BUFFER_ROW_BYTES_SIZE 128
#endif

#define BUFFER_COL_BYTES_SIZE 128

#endif 

#ifdef ENABLE_LCD_OPTION

#ifdef DRIVE_8BIT_LCD

static void T2K_WriteToGrayPixelsWith8BitCLUT( T2K *t )
{
	register int32 N;
	register int32 x, y, widthA, widthB, widthC, heightA, heightB, rowBytesA, rowBytesB;
	register uint8 *baseAddrB, *ptrA;
	register int alpha, state;
	register uint8 *ptrB, *ptrC = NULL;
	int internal_baseAddrB;
	int quant = QUANT_VALUE;
	int quant3 = 3*quant;
	uint8 buffer[ BUFFER_ROW_BYTES_SIZE ];

#ifdef DRIVE_8BIT_LCD
	const ff_ColorTableType *colorTable;
#endif

	CLIENT_ASSERT( T2K_BLACK_VALUE == 126 );
	heightA			= t->height;
	widthA			= t->width;
	rowBytesA		= t->rowBytes;

	heightB			= heightA;

	widthB			= widthA + 2 + 2;
	widthB			= (widthB+2)/3;	
	widthC			= widthB+widthB+widthB; 

#ifndef DRIVE_8BIT_LCD
	widthB			= widthC;
#endif

	rowBytesB		= widthB;

#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
	rowBytesB		= (rowBytesB+3) & (~3);
#endif

	t->fLeft26Dot6		-= 64 + 64;
	t->vert_fLeft26Dot6	-= 64 + 64;

#ifdef DRIVE_8BIT_LCD
	{
		int wError = widthB *3 - (widthA + 2 + 2);      
		wError <<= 5;  
		t->fLeft26Dot6							= (t->fLeft26Dot6 + 1 + wError ) / 3;
		t->vert_fLeft26Dot6						= (t->vert_fLeft26Dot6 + 1 + wError ) / 3;
		t->xAdvanceWidth16Dot16					= (t->xAdvanceWidth16Dot16 + 1)/3;
		t->xLinearAdvanceWidth16Dot16			= (t->xLinearAdvanceWidth16Dot16 + 1)/3;
		t->vert_xAdvanceWidth16Dot16			= (t->vert_xAdvanceWidth16Dot16 + 1)/3;
		t->vert_xLinearAdvanceWidth16Dot16		= (t->vert_xLinearAdvanceWidth16Dot16 + 1)/3;
		t->xAdvanceWidth16Dot16 = (t->xAdvanceWidth16Dot16 + 0x8000) >> 16;
		t->xAdvanceWidth16Dot16 <<= 16;

		
		if ((t->fLeft26Dot6 >>6) >= 0 && (widthB + (t->fLeft26Dot6>>6)) >= (t->xAdvanceWidth16Dot16>>16)  ) {
			t->fLeft26Dot6 -= 64;
		}
	}
#endif

	t->rowBytes		= rowBytesB;
	t->height		= heightB;
	t->width		= widthB;

	if ( t->baseAddr == NULL ) {
		N = 0;
	} else {
	N = rowBytesB * heightB;
	}

	CLIENT_ASSERT( LEVEL_COUNT >= (quant3+1) );

	
	baseAddrB = NULL;
	internal_baseAddrB = false;
	if ( t->GetCacheMemory != NULL ) {
		baseAddrB = (uint8*)t->GetCacheMemory( t->theCache,  N * sizeof( uint8 ) ); 
	}
	if ( baseAddrB == NULL ) {
		baseAddrB = (uint8*)tsi_AllocMem( t->mem, N * sizeof( uint8 ) ); CLIENT_ASSERT( baseAddrB != NULL );
		internal_baseAddrB = true;
	}

	if ( N != 0 ) {

	ptrC = widthC <= BUFFER_ROW_BYTES_SIZE ? buffer : (uint8 *) tsi_AllocMem( t->mem, widthC * sizeof( uint8 ) );
	CLIENT_ASSERT( ptrC != NULL );

	CLIENT_ASSERT( T2K_BLACK_VALUE == 126 );

#ifdef SAMPLE_PIXEL_USAGE
	if (!pixelUsageCleared) {
		int i;
		for ( i = LEVEL_COUNT * LEVEL_COUNT * LEVEL_COUNT -1; i >= 0; i-- ) {
			pixelUsage[i] = 0;
		}
		pixelUsageCleared  = true;
	}
#endif 

	
	ptrB = (uint8 *)baseAddrB;
	ptrA = t->baseAddr;

#ifdef DRIVE_8BIT_LCD
	colorTable = FF_GetColorTable();
#endif

	for ( y = 0; y < heightA; y++ ) {
		register int w1, tmp;
		alpha = 0;

		ptrC[0]  = 0;
		ptrC[1]  = 0;
		ptrC[2]  = 0;
		for ( x = 1; x < widthA-2; x += 3) {
			int32 min;

			
			min = ptrA[x+0];
			tmp = ptrA[x+1];
			if ( tmp < min )
				min = tmp;
			tmp = ptrA[x+2];
			if ( tmp < min )
				min = tmp;

			

#if (QUANT_VALUE != 4)
			if ( min > 0 && (w1=((min * quant3 )/126)) > 0 ) {
#else
			if ( min > 10 ) {
				
				min += min+min;				
					
				
				min += min;
				w1 = ((min<<6)+min+12)>>12; 
#endif

				ptrC[x+2]  = (uint8)w1;
				ptrC[x+3]  = (uint8)w1;
				ptrC[x+4]  = (uint8)w1;

#if (QUANT_VALUE != 4)
				min = (w1*126/(quant3));
#else
				CLIENT_ASSERT( w1 >= 0 && w1 <= 12 );
				
				min  = (w1+w1); 
				min += (min+min+min+min); 
				min += (w1>>1); 
#endif

				ptrA[x+0] = (uint8)(ptrA[x+0] - (uint8)min);
				ptrA[x+1] = (uint8)(ptrA[x+1] - (uint8)min);
				ptrA[x+2] = (uint8)(ptrA[x+2] - (uint8)min);
			} else {
				ptrC[x+2]  = 0;
				ptrC[x+3]  = 0;
				ptrC[x+4]  = 0;
			}
		}
		
		for ( x +=2; x < widthC; x++ ) {
			ptrC[x]  = 0;
		}

		
		
		for ( x = 0, state = 2; x < widthA; x++, state++ ) {
			if ( state > 2 ) state = 0;
			if ( (alpha = (ptrA[x]+alpha) ) != 0 ) {
				register uint8 const *distributionTable;

				distributionTable = distributionTableG; 		
				if ( state == 2 ) {
					distributionTable = distributionTable3B;	
				}
				CLIENT_ASSERT( (x+2) % 3 == state );

				w1 = alpha;
				
				if ( w1 > 126 ) w1 = 126;
				else if ( w1 < 0 )
					w1 = 0;
				

#if (QUANT_VALUE == 4)
				
				w1  = (w1 + 17)>>5; 
#else
				w1 = (w1 * quant + 126/2)/126;
#endif

				CLIENT_ASSERT( w1 >= 0 && w1 <= QUANT_VALUE );
				CLIENT_ASSERT( w1 >= 0 && w1 <= QUANT_VALUE );

#if (QUANT_VALUE == 4)
				
				alpha = alpha - (((w1 << 6) - w1) >> 1);	
#else
				alpha = alpha - w1 * 126/quant;		
#endif

				tmp  = w1 + w1;
				w1  += tmp+tmp; 

				ptrC[x+0] = (uint8)(ptrC[x+0] + distributionTable[w1+0]);
				ptrC[x+1] = (uint8)(ptrC[x+1] + distributionTable[w1+1]);
				ptrC[x+2] = (uint8)(ptrC[x+2] + distributionTable[w1+2]);
				ptrC[x+3] = (uint8)(ptrC[x+3] + distributionTable[w1+3]);
				ptrC[x+4] = (uint8)(ptrC[x+4] + distributionTable[w1+4]);
			}
		}
		for ( x = 0;  x < widthC; x += 3 ) {
			int r, g, b;
			register uint16 index;

			r = ptrC[x+0]; if ( r > quant3 ) r = quant3;
			g = ptrC[x+1]; if ( g > quant3 ) g = quant3;
			b = ptrC[x+2]; if ( b > quant3 ) b = quant3;
			index  = (uint16)r;

#if (QUANT_VALUE == 4)
			
			index = (uint16)(index * 13);
			index = (uint16)(index + g);
			index = (uint16)(index * 13);
#else
			index = (uint16)(index * (quant3+1));
			index = (uint16)(index + g);
			index = (uint16)(index * (quant3+1));
#endif

			index = (uint16)(index + b);

#ifdef SAMPLE_PIXEL_USAGE
			pixelUsage[index]++;
#endif

			

#ifdef DRIVE_8BIT_LCD
			CLIENT_ASSERT( index <= colorIndexTableSize);
			*ptrB++ = t->colorIndexTable[index];
#else
			CLIENT_ASSERT( (index) % (quant3+1) == b );
			CLIENT_ASSERT( (index/(quant3+1) ) % (quant3+1) == g );
			CLIENT_ASSERT( (index/((quant3+1)*(quant3+1)) ) % (quant3+1) == r );

			if ( 0 ) {
				register uint32 ARGB;

				

				ptrB[x+0] = (uint8)(((ARGB >> 16) & 0xFF) * 126/255);
				ptrB[x+1] = (uint8)(((ARGB >>  8) & 0xFF) * 126/255);
				ptrB[x+2] = (uint8)(((ARGB >>  0) & 0xFF) * 126/255);
			} else {
				ptrB[x+0] = (uint8)((int)r*126/(quant3));
				ptrB[x+1] = (uint8)((int)g*126/(quant3));
				ptrB[x+2] = (uint8)((int)b*126/(quant3));
			}
#endif
		}

		ptrA += rowBytesA;

#ifdef DRIVE_8BIT_LCD
		ptrB += rowBytesB - widthB;
#else
		ptrB += rowBytesB;
#endif
	}
	}

	if ( ptrC != buffer ) tsi_DeAllocMem( t->mem, ptrC );
	if ( t->baseAddr != NULL && t->internal_baseAddr ) {
		tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP );
	}
	t->baseAddr = baseAddrB;
	t->internal_baseAddr = internal_baseAddrB;
}
#endif 



void T2K_WriteToGrayPixels( T2K *t )
{
#ifndef DRIVE_8BIT_LCD

	register int32 N;
	register int32 x, y, widthA, widthB, heightA, heightB, rowBytesA, rowBytesB;
	register uint8 *baseAddrB, *ptrA;
	register int alpha;
	register uint8 *ptrB;
	int internal_baseAddrB;

	heightA			= t->height;
	widthA			= t->width;
	rowBytesA		= t->rowBytes;

	heightB			= heightA;
	widthB			= widthA + 2 + 2;
	rowBytesB		= widthB;

	t->fLeft26Dot6			-= 64 + 64;
	t->vert_fLeft26Dot6		-= 64 + 64;

	t->rowBytes		= rowBytesB;
	t->height		= heightB;
	t->width		= widthB;

	if ( t->baseAddr == NULL ) {
		N = 0;
	} else {
	N = rowBytesB * heightB;
	}

#ifdef OLD
	baseAddrB = (uint8*)tsi_AllocMem( t->mem, N * sizeof( uint8 ) ); CLIENT_ASSERT( baseAddrB != NULL );
#endif

	
	baseAddrB = NULL;
	internal_baseAddrB = false;
	if ( t->GetCacheMemory != NULL ) {
		baseAddrB = (uint8*)t->GetCacheMemory( t->theCache,  N * sizeof( uint8 ) ); 
	}
	if ( baseAddrB == NULL ) {
		baseAddrB = (uint8*)tsi_AllocMem( t->mem, N * sizeof( uint8 ) ); CLIENT_ASSERT( baseAddrB != NULL );
		internal_baseAddrB = true;
	}

	if ( N != 0 ) {

	CLIENT_ASSERT( T2K_BLACK_VALUE == 126 );

	
	ptrB = (uint8 *)baseAddrB;
	for ( x = 0; x < N; x++ ) {
		ptrB[x] = 0;
	}
	ptrA = t->baseAddr;
	for ( y = 0; y < heightA; y++ ) {
		for ( x = 0; x < widthA; x++ ) {
			if ( (alpha = ptrA[x] ) != 0 ) {
				register int w2, w1;
				
				
				
				
				w2 = (alpha >>3) - (alpha>>6); 
				
				
				w1 = ((alpha+1)>>1) - ((alpha+4)>>3) - ((alpha+15)>>5) - (alpha>>6); 
				ptrB[x+0] = (uint8)(ptrB[x+0] + w2);
				ptrB[x+1] = (uint8)(ptrB[x+1] + w1 - w2);
				ptrB[x+2] = (uint8)(ptrB[x+2] + w1);
				ptrB[x+3] = (uint8)(ptrB[x+3] + w1 - w2);
				ptrB[x+4] = (uint8)(ptrB[x+4] + w2);
			}
		}
		ptrA += rowBytesA;
		ptrB += rowBytesB;
	}
	}

	if ( t->baseAddr != NULL && t->internal_baseAddr ) {
		tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP );
	}
	t->baseAddr = baseAddrB;
	t->internal_baseAddr = internal_baseAddrB;

#else
	T2K_WriteToGrayPixelsWith8BitCLUT( t );
#endif	
}

#endif 

#ifdef ENABLE_EXTENDED_LCD_OPTION

void T2K_WriteToExtHorLCDPixels( T2K *t, uint16 cmd )
{
	register int32 N;
	register int32 x, y, widthA, widthB, widthC, heightA, heightB, rowBytesA, rowBytesB;
	register uint8 *baseAddrB, *ptrA;
	register int alpha, state;
	register uint8 *ptrB, *ptrC = NULL;
	int internal_baseAddrB;
	int quant = QUANT_VALUE;
	int quant3 = 3*quant;
	uint8 buffer[ BUFFER_ROW_BYTES_SIZE ];

#ifdef DRIVE_8BIT_LCD
	const ff_ColorTableType *colorTable;
#endif

	CLIENT_ASSERT( T2K_BLACK_VALUE == 126 );
	heightA			= t->height;
	widthA			= t->width;
	rowBytesA		= t->rowBytes;

	heightB			= heightA;

	widthB			= widthA + 2 + 2;
	widthB			= (widthB+2)/3;	
	widthC			= widthB+widthB+widthB; 

#ifndef DRIVE_8BIT_LCD
	widthB			= widthC;
#endif

	rowBytesB		= widthB;

#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
	rowBytesB		= (rowBytesB+3) & (~3);
#endif

	t->fLeft26Dot6		-= 64 + 64;
	t->vert_fLeft26Dot6	-= 64 + 64;

#ifdef DRIVE_8BIT_LCD
	{
		t->fLeft26Dot6							= (t->fLeft26Dot6 + 1) / 3;
		t->vert_fLeft26Dot6						= (t->vert_fLeft26Dot6 + 1) / 3;
	}
#endif

		t->rowBytes		= rowBytesB;
		t->height		= heightB;
		t->width		= widthB;

	if ( (t->baseAddr == NULL) ) {
		N = 0;
	} else {
	N = rowBytesB * heightB;
	}

	CLIENT_ASSERT( LEVEL_COUNT >= (quant3+1) );

	
	baseAddrB = NULL;
	internal_baseAddrB = false;
	if ( t->GetCacheMemory != NULL ) {
		baseAddrB = (uint8*)t->GetCacheMemory( t->theCache,  N * sizeof( uint8 ) ); 
	}
	if ( baseAddrB == NULL ) {
		baseAddrB = (uint8*)tsi_AllocMem( t->mem, N * sizeof( uint8 ) ); CLIENT_ASSERT( baseAddrB != NULL );
		internal_baseAddrB = true;
	}

	if ( N != 0 ) {

	ptrC = widthC <= BUFFER_ROW_BYTES_SIZE ? buffer : (uint8 *) tsi_AllocMem( t->mem, widthC * sizeof( uint8 ) );
	CLIENT_ASSERT( ptrC != NULL );

	CLIENT_ASSERT( T2K_BLACK_VALUE == 126 );

#ifdef SAMPLE_PIXEL_USAGE
	if (!pixelUsageCleared) {
		int i;
		for ( i = LEVEL_COUNT * LEVEL_COUNT * LEVEL_COUNT -1; i >= 0; i-- ) {
			pixelUsage[i] = 0;
		}
		pixelUsageCleared  = true;
	}
#endif 

	
	ptrB = (uint8 *)baseAddrB;
	ptrA = t->baseAddr;

#ifdef DRIVE_8BIT_LCD
	colorTable = FF_GetColorTable();
#endif

	for ( y = 0; y < heightA; y++ ) {
		register int w1, tmp;
		alpha = 0;

		ptrC[0]  = 0;
		ptrC[1]  = 0;
		ptrC[2]  = 0;

		for ( x = 1; x < widthA-2; x += 3) {
			int32 min;

			
			min = ptrA[x+0];
			tmp = ptrA[x+1];
			if ( tmp < min )
				min = tmp;
			tmp = ptrA[x+2];
			if ( tmp < min )
				min = tmp;

			

#if (QUANT_VALUE != 4)
			if ( min > 0 && (w1=((min * quant3 )/126)) > 0 ) {
#else
			if ( min > 10 ) {
				
				min += min+min;				
					
				
				min += min;
				w1 = ((min<<6)+min+12)>>12; 
#endif

				ptrC[x+2]  = (uint8)w1;
				ptrC[x+3]  = (uint8)w1;
				ptrC[x+4]  = (uint8)w1;

#if (QUANT_VALUE != 4)
				min = (w1*126/(quant3));
#else
				CLIENT_ASSERT( w1 >= 0 && w1 <= 12 );
				
				min  = (w1+w1); 
				min += (min+min+min+min); 
				min += (w1>>1); 
#endif

				ptrA[x+0] = (uint8)(ptrA[x+0] - (uint8)min);
				ptrA[x+1] = (uint8)(ptrA[x+1] - (uint8)min);
				ptrA[x+2] = (uint8)(ptrA[x+2] - (uint8)min);
			} else {
				ptrC[x+2]  = 0;
				ptrC[x+3]  = 0;
				ptrC[x+4]  = 0;
			}
		} 
		
		for ( x +=2; x < widthC; x++ ) {
			ptrC[x]  = 0;
		}

		
		
		for ( x = 0, state = 2; x < widthA; x++, state++ ) {
			if ( state > 2 ) state = 0;
			if ( (alpha = (ptrA[x]+alpha) ) != 0 ) {
				register uint8 const *distributionTable;

				distributionTable = distributionTableG; 		

				if ( (cmd & EXT_HOR_RGB) == EXT_HOR_RGB ) {
					if ( state == 2 )
						distributionTable = distributionTable3B;	
				}
				else if ( (cmd & EXT_HOR_BGR) == EXT_HOR_BGR ) {
					if ( state == 0 )
						distributionTable = distributionTable3B;	
				}

				CLIENT_ASSERT( (x+2) % 3 == state );

				w1 = alpha;
				if ( w1 > 126 ) w1 = 126;
				else if ( w1 < 0 )
					w1 = 0;
				

#if (QUANT_VALUE == 4)
				
				w1  = (w1 + 17)>>5; 
#else
				w1 = (w1 * quant + 126/2)/126;
#endif
				CLIENT_ASSERT( w1 >= 0 && w1 <= QUANT_VALUE );

#if (QUANT_VALUE == 4)
				
				alpha = alpha - (((w1 << 6) - w1) >> 1);	
#else
				alpha = alpha - w1 * 126/quant;		
#endif

				tmp  = w1 + w1;
				w1  += tmp+tmp; 

				ptrC[x+0] = (uint8)(ptrC[x+0] + distributionTable[w1+0]);
				ptrC[x+1] = (uint8)(ptrC[x+1] + distributionTable[w1+1]);
				ptrC[x+2] = (uint8)(ptrC[x+2] + distributionTable[w1+2]);
				ptrC[x+3] = (uint8)(ptrC[x+3] + distributionTable[w1+3]);
				ptrC[x+4] = (uint8)(ptrC[x+4] + distributionTable[w1+4]);
			}
		}
		for ( x = 0;  x < widthC; x += 3 ) {
			int r = 0 , g = 0, b = 0;
			register uint16 index = 0;

			if ( (cmd & EXT_HOR_RGB) == EXT_HOR_RGB ) {
				r = ptrC[x+0]; if ( r > quant3 ) r = quant3;
				g = ptrC[x+1]; if ( g > quant3 ) g = quant3;
				b = ptrC[x+2]; if ( b > quant3 ) b = quant3;
				index  = (uint16)r;
			}
			else if ( (cmd & EXT_HOR_BGR) == EXT_HOR_BGR ) {
				b = ptrC[x+0]; if ( b > quant3 ) b = quant3;
				g = ptrC[x+1]; if ( g > quant3 ) g = quant3;
				r = ptrC[x+2]; if ( r > quant3 ) r = quant3;
				index  = (uint16)r;
			}


#if (QUANT_VALUE == 4)
			
			index = (uint16)(index * 13);
			index = (uint16)(index + g);
			index = (uint16)(index * 13);
#else
			index = (uint16)(index * (quant3+1));
			index = (uint16)(index + g);
			index = (uint16)(index * (quant3+1));
#endif

			index = (uint16)(index + b);

#ifdef SAMPLE_PIXEL_USAGE
			pixelUsage[index]++;
#endif

			

#ifdef DRIVE_8BIT_LCD
			CLIENT_ASSERT( index <= colorIndexTableSize);
			*ptrB++ = t->colorIndexTable[index];
#else
			CLIENT_ASSERT( (index) % (quant3+1) == b );
			CLIENT_ASSERT( (index/(quant3+1) ) % (quant3+1) == g );
			CLIENT_ASSERT( (index/((quant3+1)*(quant3+1)) ) % (quant3+1) == r );

			if ( 0 ) {
				register uint32 ARGB;

				

				ptrB[x+0] = (uint8)(((ARGB >> 16) & 0xFF) * 126/255);
				ptrB[x+1] = (uint8)(((ARGB >>  8) & 0xFF) * 126/255);
				ptrB[x+2] = (uint8)(((ARGB >>  0) & 0xFF) * 126/255);
			} else {
				ptrB[x+0] = (uint8)((int)r*126/(quant3));
				ptrB[x+1] = (uint8)((int)g*126/(quant3));
				ptrB[x+2] = (uint8)((int)b*126/(quant3));
			}
#endif
		}

		ptrA += rowBytesA;

#ifdef DRIVE_8BIT_LCD
		ptrB += rowBytesB - widthB;
#else
		ptrB += rowBytesB;
#endif
		}

	} 

	if ( ptrC != buffer ) tsi_DeAllocMem( t->mem, ptrC );
	if ( t->baseAddr != NULL && t->internal_baseAddr ) {
		tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP );
	}
	t->baseAddr = baseAddrB;
	t->internal_baseAddr = internal_baseAddrB;
}


void T2K_WriteToExtVerLCDPixels( T2K *t, uint16 cmd )
{
	register int32 N;
	register int32 x, y, widthA, widthB, heightA, heightB, heightC, rowBytesA, rowBytesB;
	register uint8 *baseAddrB, *ptrA;
	register int alpha, state;
	register uint8 *ptrB, *ptrC = NULL;
	int internal_baseAddrB;
	int quant = QUANT_VALUE;
	int quant3 = 3*quant;
	uint8 buffer[ BUFFER_COL_BYTES_SIZE ];
	F26Dot6 orig_fTop, orig_vert_fTop;
	F26Dot6 baseCoor, base_vertCoor;

#ifdef DRIVE_8BIT_LCD
	const ff_ColorTableType *colorTable;
#endif

	CLIENT_ASSERT( T2K_BLACK_VALUE == 126 );
	heightA			= t->height;
	widthA			= t->width;
	rowBytesA		= t->rowBytes;

	heightB			= heightA + 2 + 2;
	heightB			= (heightB+2)/3;
	heightC			= heightB+heightB+heightB;

	widthB			= widthA;

#ifndef DRIVE_8BIT_LCD
	heightB			= heightC;
#endif

	rowBytesB		= widthB;

#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
	rowBytesB		= (rowBytesB+3) & (~3);
#endif

	orig_fTop = t->fTop26Dot6;
	orig_vert_fTop = t->vert_fTop26Dot6;

	
	baseCoor = orig_fTop - ((heightA)<<6);
	base_vertCoor = orig_vert_fTop - ((heightA)<<6);

	baseCoor		-= (64+64);
	base_vertCoor	-= (64+64);

#ifdef DRIVE_8BIT_LCD
	baseCoor						= (baseCoor + 1) / 3;
	base_vertCoor						= (base_vertCoor + 1 ) / 3;
	t->fTop26Dot6 = ((heightB-1)<<6) + baseCoor;
	t->vert_fTop26Dot6 = ((heightB-1)<<6) + base_vertCoor;

	
	t->fTop26Dot6 = (( ( t->fTop26Dot6 + 32 ) >> 6 ) << 6);
	t->vert_fTop26Dot6 = (( ( t->vert_fTop26Dot6 + 32 ) >> 6 ) <<6);

#endif

	if ( heightA == 0 ) {
		heightB = 0;
		if ( heightB == 0 && widthB == 0 ) {
			widthB = 1;rowBytesB = 1;
		}
	}

	t->rowBytes		= rowBytesB;
	t->height		= heightB;
	t->width		= widthB;

	if ( (t->baseAddr == NULL ) ) {
		N = 0;
	} else {
	    N = rowBytesB * heightB;
	}

	CLIENT_ASSERT( LEVEL_COUNT >= (quant3+1) );

	
	baseAddrB = NULL;
	internal_baseAddrB = false;
	if ( t->GetCacheMemory != NULL ) {
		baseAddrB = (uint8*)t->GetCacheMemory( t->theCache,  N * sizeof( uint8 ) ); 
	}
	if ( baseAddrB == NULL ) {
		baseAddrB = (uint8*)tsi_AllocMem( t->mem, N * sizeof( uint8 ) ); CLIENT_ASSERT( baseAddrB != NULL );
		internal_baseAddrB = true;
	}

	if ( N != 0 ) {

	ptrC = heightC <= BUFFER_COL_BYTES_SIZE ? buffer : (uint8 *) tsi_AllocMem( t->mem, heightC * sizeof( uint8 ) );
	CLIENT_ASSERT( ptrC != NULL );

	CLIENT_ASSERT( T2K_BLACK_VALUE == 126 );

#ifdef SAMPLE_PIXEL_USAGE
	if (!pixelUsageCleared) {
		int i;
		for ( i = LEVEL_COUNT * LEVEL_COUNT * LEVEL_COUNT -1; i >= 0; i-- ) {
			pixelUsage[i] = 0;
		}
		pixelUsageCleared  = true;
	}
#endif 

	
	ptrB = (uint8 *)baseAddrB;
	ptrA = t->baseAddr;

#ifdef DRIVE_8BIT_LCD
	colorTable = FF_GetColorTable();
#endif

	for ( x = 0; x < widthA; x++ ) {
		register int w1, tmp;
		int yCounter = 0;
		int yCounter2 = 0;

		alpha = 0;

		ptrC[heightC-1]  = 0;
		ptrC[heightC-2]  = 0;
		ptrC[heightC-3]  = 0;
		for ( y = heightA - 3; y > 0 ; y -= 3) {
			int32 min;
			yCounter++;

			
			
			min = ptrA[(y+1)*rowBytesA + x];
			tmp = ptrA[  y  *rowBytesA + x];
			if ( tmp < min )
				min = tmp;
			tmp = ptrA[(y-1)*rowBytesA + x];
			if ( tmp < min )
				min = tmp;

			

#if (QUANT_VALUE != 4)
			if ( min > 0 && (w1=((min * quant3 )/126)) > 0 ) {
#else
			if ( min > 10 ) {
				
				min += min+min;				
					
				
				min += min;
				w1 = ((min<<6)+min+12)>>12; 
#endif

				ptrC[heightC-(3*yCounter+1)]  = (uint8)w1;
				ptrC[heightC-(3*yCounter+2)]  = (uint8)w1;
				ptrC[heightC-(3*yCounter+3)]  = (uint8)w1;

#if (QUANT_VALUE != 4)
				min = (w1*126/(quant3));
#else
				CLIENT_ASSERT( w1 >= 0 && w1 <= 12 );
				
				min  = (w1+w1); 
				min += (min+min+min+min); 
				min += (w1>>1); 
#endif

				ptrA[(y+1)   *rowBytesA+x] = (uint8)(ptrA[(y+1)*rowBytesA + x] - (uint8)min);
				ptrA[(y)     *rowBytesA+x] = (uint8)(ptrA[(y)  *rowBytesA + x] - (uint8)min);
				ptrA[(y-1)   *rowBytesA+x] = (uint8)(ptrA[(y-1)*rowBytesA + x] - (uint8)min);
			} else {
				ptrC[heightC-(3*yCounter+1)]  = 0;
				ptrC[heightC-(3*yCounter+2)]  = 0;
				ptrC[heightC-(3*yCounter+3)]  = 0;
			}
		} 

		
		for ( y = 0; y < heightC - (3*yCounter+3); y++ ) {
			ptrC[y]  = 0;
		}

		
		
		for ( y = heightA - 1, state = 2; y > -1; y--, state++ ) {
			yCounter2++;
			if ( state > 2 ) state = 0;
			if ( (alpha = (ptrA[(y)*rowBytesA + x]+alpha) ) != 0 ) {
				register uint8 const *distributionTable;

				distributionTable = distributionTableG; 		

				if ( (cmd & EXT_VER_RGB) == EXT_VER_RGB ) {
					if ( state == 0 )
						distributionTable = distributionTable3B;	
				}
				else if ( (cmd & EXT_VER_BGR) == EXT_VER_BGR ) {
						if ( state == 2 )
							distributionTable = distributionTable3B;   
					}

				CLIENT_ASSERT( (heightA-y+1) % 3 == state );

				w1 = alpha;
				
				if ( w1 > 126 ) w1 = 126;
				else if ( w1 < 0 )
					w1 = 0;
				

#if (QUANT_VALUE == 4)
				
				w1  = (w1 + 17)>>5; 
#else
				w1 = (w1 * quant + 126/2)/126;
#endif

				CLIENT_ASSERT( w1 >= 0 && w1 <= QUANT_VALUE );

#if (QUANT_VALUE == 4)
				
				alpha = alpha - (((w1 << 6) - w1) >> 1);	
#else
				alpha = alpha - w1 * 126/quant;		
#endif

				tmp  = w1 + w1;
				w1  += tmp+tmp; 

				ptrC[heightC-yCounter2  ] = (uint8)(ptrC[heightC-yCounter2  ] + distributionTable[w1+0]);
				ptrC[heightC-yCounter2-1] = (uint8)(ptrC[heightC-yCounter2-1] + distributionTable[w1+1]);
				ptrC[heightC-yCounter2-2] = (uint8)(ptrC[heightC-yCounter2-2] + distributionTable[w1+2]);
				ptrC[heightC-yCounter2-3] = (uint8)(ptrC[heightC-yCounter2-3] + distributionTable[w1+3]);
				ptrC[heightC-yCounter2-4] = (uint8)(ptrC[heightC-yCounter2-4] + distributionTable[w1+4]);
			}
		}

		
		
		
		for ( y = heightC - 1;  y > -1; y -= 3 ) {
			int r = 0, g = 0, b = 0;
			register uint16 index = 0;

			if ( (cmd & EXT_VER_RGB) == EXT_VER_RGB ) {
				b = ptrC[y-0]; if ( b > quant3 ) b = quant3;
				g = ptrC[y-1]; if ( g > quant3 ) g = quant3;
				r = ptrC[y-2]; if ( r > quant3 ) r = quant3;
				index  = (uint16)r;
			}
			else if ( (cmd & EXT_VER_BGR) == EXT_VER_BGR ) {
				r = ptrC[y-0]; if ( r > quant3 ) r = quant3;
				g = ptrC[y-1]; if ( g > quant3 ) g = quant3;
				b = ptrC[y-2]; if ( b > quant3 ) b = quant3;
				index  = (uint16)r;
			}

#if (QUANT_VALUE == 4)
			
			index = (uint16)(index * 13);
			index = (uint16)(index + g);
			index = (uint16)(index * 13);
#else
			index = (uint16)(index * (quant3+1));
			index = (uint16)(index + g);
			index = (uint16)(index * (quant3+1));
#endif

			index = (uint16)(index + b);

#ifdef SAMPLE_PIXEL_USAGE
			pixelUsage[index]++;
#endif

			

#ifdef DRIVE_8BIT_LCD
			CLIENT_ASSERT( index <= colorIndexTableSize);
			ptrB[x + (y/3) * rowBytesB] = t->colorIndexTable[index];
#else
			CLIENT_ASSERT( (index) % (quant3+1) == b );
			CLIENT_ASSERT( (index/(quant3+1) ) % (quant3+1) == g );
			CLIENT_ASSERT( (index/((quant3+1)*(quant3+1)) ) % (quant3+1) == r );

			if ( 0 ) {
				register uint32 ARGB;

				

				ptrB[x+0] = (uint8)(((ARGB >> 16) & 0xFF) * 126/255);
				ptrB[x+1] = (uint8)(((ARGB >>  8) & 0xFF) * 126/255);
				ptrB[x+2] = (uint8)(((ARGB >>  0) & 0xFF) * 126/255);
			} else {
				ptrB[x+0] = (uint8)((int)r*126/(quant3));
				ptrB[x+1] = (uint8)((int)g*126/(quant3));
				ptrB[x+2] = (uint8)((int)b*126/(quant3));
			}
#endif
		}
	} 
	}

	if ( ptrC != buffer )
		tsi_DeAllocMem( t->mem, ptrC );
	if ( t->baseAddr != NULL && t->internal_baseAddr ) {
		tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP );
	}
	t->baseAddr = baseAddrB;
	t->internal_baseAddr = internal_baseAddrB;
} 

#endif 


#ifdef ENABLE_FLICKER_FILTER

#define FAST_FLICKER_FILTER


void T2K_FlickerFilterExample( T2K *t, void *params )
{
	
	if ( t->baseAddr != NULL ) {
		register int32 N;
		register int32 x, y, widthA, widthB, heightA, heightB, rowBytesA, rowBytesB;
		register uint8 *baseAddrB, *ptrA;
		register int alpha, *baseAddrBig, *ptrBig;

		UNUSED( params );
		heightA		= t->height;
		widthA		= t->width;
		rowBytesA	= t->rowBytes;

		heightB		= heightA + 1 + 1;
		widthB		= widthA  + 1 + 1;
		rowBytesB	= widthB;

		t->fLeft26Dot6			-= 64;
		t->vert_fLeft26Dot6		-= 64;

		t->rowBytes	= rowBytesB;
		t->height	= heightB;
		t->width	= widthB;


		N = rowBytesB * heightB;

		
		baseAddrBig = (int*)tsi_FastAllocN( t->mem, N * sizeof ( int ), T2K_FB_FILTER);
		CLIENT_ASSERT( baseAddrBig != NULL );

		CLIENT_ASSERT( T2K_BLACK_VALUE == 126 );

		
		ptrBig = baseAddrBig;
		for ( x = 0; x < N; x++ ) {
			ptrBig[x] = 0;
		}
		ptrA = t->baseAddr;

		ptrBig += rowBytesB;
		for ( y = 0; y < heightA; y++ ) {
			for ( x = 0; x < widthA; x++ ) {
				if ( (alpha = ptrA[x] ) != 0 ) {
					register int value4x, *iptr;

					value4x = alpha<<2;

					iptr = ptrBig - rowBytesB;

#ifndef FAST_FLICKER_FILTER
					iptr[x+0] += alpha;
#endif

					iptr[x+1] += value4x;

#ifndef FAST_FLICKER_FILTER
					iptr[x+2] += alpha;
#endif

					iptr += rowBytesB;
					iptr[x+0] += alpha+alpha;
					iptr[x+1] += value4x;
					iptr[x+2] += alpha+alpha;

					iptr += rowBytesB;

#ifndef FAST_FLICKER_FILTER
					iptr[x+0] += alpha;
#endif

					iptr[x+1] += value4x;

#ifndef FAST_FLICKER_FILTER
					iptr[x+2] += alpha;
#endif

				}
			}
			ptrA	+= rowBytesA;
			ptrBig	+= rowBytesB;
		}

#ifdef USE_WITH_OLD_T2K_SCALER
		if ( t->baseAddr != NULL ) {
			tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP );
		}
		baseAddrB = (uint8 *) tsi_FastAllocN( t->mem, N * sizeof ( uint8 ), T2K_FB_SC_BITMAP);
		CLIENT_ASSERT( baseAddrB != NULL );
#else
		if ( t->baseAddr != NULL && t->internal_baseAddr ) {
			tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP );
		}
		t->internal_baseAddr = false;
		
		baseAddrB = NULL;
		if ( t->GetCacheMemory != NULL ) {
			baseAddrB = (uint8*)t->GetCacheMemory( t->theCache, N * sizeof ( uint8 ) ); 
		}
		if ( baseAddrB == NULL ) {
			baseAddrB = (uint8*)tsi_FastAllocN( t->mem, N * sizeof( uint8 ), T2K_FB_SC_BITMAP );
			CLIENT_ASSERT( baseAddrB != NULL );
			t->internal_baseAddr = true;
		}
#endif

		for ( x = 0; x < N; x++ ) {

#ifdef FAST_FLICKER_FILTER
			baseAddrB[x] = (uint8)((baseAddrBig[x] + 8 ) >> 4);
#else
			baseAddrB[x] = (uint8)((baseAddrBig[x] + 10 ) / 20);
#endif

		}

		tsi_FastDeAllocN( t->mem, baseAddrBig, T2K_FB_FILTER );
		t->baseAddr = baseAddrB;

	}

}

#endif	


#ifdef ENABLE_UNDERLINEFILTER

void T2K_CreateUnderlineCharacter(T2K *t, void *params)
{
	T2K_UnderLineFilterParams *myParams = (T2K_UnderLineFilterParams*)params;
	uint8 greyscale;
	int16 linePos, lineThickness;
	register uint8 *tPtr;
	register int32 height, width, rowBytes, bufferSize,fTop,fTopNew, i, j, x, r, k;
	register uint8 *baseAddrB = NULL;
	int	internal_baseAddrB;
	register uint8 *baseAddrA = (uint8 *)t->baseAddr;
	uint16 extraPad = 1;
#ifdef ENABLE_EXTENDED_LCD_OPTION
	F16Dot16 oldAw = t->xAdvanceWidth16Dot16;
#endif 

	greyscale = myParams->greyScaleLevel;
	fTop =  fTopNew =  0;


	if ( ((t->xAdvanceWidth16Dot16 >> 16) != 0) ) {
		height   = t->height;
		width    = t->width;
		rowBytes = t->rowBytes;

		if ( myParams->isUnderline == 0 ) {
			linePos =   (int16)((t->yDescender >> 16) + ((((t->yAscender - t->yDescender) >> 16) + 1) >> 1) - 1);
		} else {
			linePos = (int16)(t->yUnderlinePosition >> 16);
		}

		lineThickness = (int16)(t->yUnderlineThickness >> 16);

		if ( lineThickness <= 0 ) {
			lineThickness = 1;
		}

#ifdef ENABLE_EXTENDED_LCD_OPTION

		if ( (myParams->mode == T2K_EXT_LCD_V_RGB) || (myParams->mode == T2K_EXT_LCD_V_BGR) ) {
			linePos = (int16)(linePos + linePos + linePos);
			lineThickness = (int16)(lineThickness + lineThickness + lineThickness);
		} else if ( (myParams->mode == T2K_EXT_LCD_H_RGB) || (myParams->mode == T2K_EXT_LCD_H_BGR) ) {
			t->xAdvanceWidth16Dot16 = t->xAdvanceWidth16Dot16 + t->xAdvanceWidth16Dot16 + t->xAdvanceWidth16Dot16;
		}

#endif 

		if ( height != 0 ) {
			
			if ( linePos < (t->fTop26Dot6 >> 6) ) {
				if ( (linePos - (lineThickness -1)) < ((t->fTop26Dot6 >> 6) - height +1) ) {
					height = (t->fTop26Dot6 >> 6) - linePos + lineThickness;
				}

				fTop = 0;
				fTopNew =  (t->fTop26Dot6 >> 6);
				linePos = (int16)((t->fTop26Dot6 >> 6) - linePos);
			} else {
				height = linePos - (t->fTop26Dot6 >> 6) + height;
				fTop =  linePos - (t->fTop26Dot6 >> 6);
				fTopNew = linePos;
				linePos = 0;

			}
		} else {
			height = lineThickness;
			fTop = 0;
			fTopNew = linePos;
			linePos = 0;
		}

		
		if ( (t->fLeft26Dot6 >> 6) >= 0 ) {
			if( ((t->xAdvanceWidth16Dot16 >> 16)  + extraPad) >= (t->width + (t->fLeft26Dot6 >> 6)) ) {
				
				width =  (t->xAdvanceWidth16Dot16 >> 16) + extraPad ;
			} else {
				width = t->width + ((t->fLeft26Dot6 >> 6));
			}
		} else {
			if ( ((t->xAdvanceWidth16Dot16 >> 16) - (t->fLeft26Dot6 >> 6) + extraPad ) >= t->width ) {
				
				width = (t->xAdvanceWidth16Dot16 >> 16) - (t->fLeft26Dot6 >> 6) + extraPad;
			}
		}

		
		if( width != t->width ) {
			if ( greyscale == BLACK_AND_WHITE_BITMAP ) {
				rowBytes = (width + 7) >> 3;
			} else {
				rowBytes = width;
			}

		}

	   

		
		if ( (baseAddrA == NULL) && (t->height != 0) && (t->width != 0) ) {
			bufferSize = 0;
		} else {
		    bufferSize = rowBytes * height;
		}

		baseAddrB = baseAddrA;

		internal_baseAddrB = t->internal_baseAddr;

		
		if ( (height != t->height) || (rowBytes != t->rowBytes) || (t->okForBitCreationToTalkToCache == 0) ) {

			if ( (t->GetCacheMemory != NULL) && t->okForFilterToTalkToCache ) {
				baseAddrB = (uint8*)t->GetCacheMemory( t->theCache,  bufferSize * sizeof(uint8) ); 
				internal_baseAddrB = false;
			}

			if ( ((baseAddrB == baseAddrA) || (baseAddrB == NULL)) && (bufferSize) ) {
				baseAddrB = (uint8*)tsi_AllocMem( t->mem, bufferSize * sizeof( uint8 ) );
				CLIENT_ASSERT( baseAddrB != NULL );
				internal_baseAddrB = true;
			}

			if ( bufferSize != 0 ) {

			for ( i = 0; i < bufferSize; i++ ) {
				baseAddrB[i] = 0;
			}

			
			k = fTop  * rowBytes;

			r = 0;

			
			if( (t->fLeft26Dot6 >> 6) <= 0 ) {
				tPtr = &baseAddrB[k];

				for( i = 0;i < t->height ;i++ ) {
					for( j = 0;j < t->rowBytes;j++ ) {
						tPtr[j] = baseAddrA[r + j];
					}

					tPtr += rowBytes;
					r += t->rowBytes;
				}
			} else {
				
				if ( greyscale == BLACK_AND_WHITE_BITMAP ) {

					int remainingBits = (t->fLeft26Dot6 >> 6) & (0x7);
					int leftBits = 8 - remainingBits;

					tPtr = &(baseAddrB[k + ((t->fLeft26Dot6 >> 6)>>3)]);

					if ( remainingBits != 0 ) {
						for( i = 0;i < t->height ;i++ ) {
							for( j = 0, k = 0;j < t->rowBytes;j++ ) {
								tPtr[k] |= (baseAddrA[r + j] >> remainingBits);
								k++;
								tPtr[k] |= (baseAddrA[r + j] << leftBits);
							}

							tPtr += rowBytes;
							r += t->rowBytes;

						}
					} else {
						for( i = 0;i < t->height ;i++ ) {
							for( j = 0, k = 0;j < t->rowBytes;j++ ) {
								tPtr[k] |= (baseAddrA[r + j] >> remainingBits);
								k++;
							}

							tPtr += rowBytes;
							r += t->rowBytes;

						}
					}
				
				} else {
					tPtr = &(baseAddrB[k + (t->fLeft26Dot6 >> 6)]);

					for( i = 0;i < t->height ;i++ ) {
						for(j = 0;j < (t->rowBytes) ;j++){
							tPtr[j] = baseAddrA[r + j];
						}

						tPtr += rowBytes;
						r += t->rowBytes;
					}

				}	
			}	
		}
		}

		if ( bufferSize != 0 )	{

		
		x = (linePos ) * rowBytes;

		if ( greyscale == BLACK_AND_WHITE_BITMAP ) {
			if ( (t->fLeft26Dot6 >> 6) < 0 ) {
				int32 lsb = -(t->fLeft26Dot6 >> 6);
				int32 advanceWidth = (t->xAdvanceWidth16Dot16 >> 16) + extraPad;

				j = lsb >> 3;

				
				if ( advanceWidth <= (8 - (lsb & 7)) ) {
					for( i = 0;i < lineThickness;i++ ) {
						
						baseAddrB[x + j] |= ( 0xff>>(lsb & 7) & (0xff << ((8 - (lsb & 7)) - advanceWidth)));
						x += rowBytes;
					}
				} else {
					int byteLoop;

					for( i = 0;i < lineThickness;i++ ) {
						
						advanceWidth = (t->xAdvanceWidth16Dot16 >> 16) + extraPad;
						j = lsb >> 3;

						baseAddrB[x + j] |= 0xff>>(lsb & 7);
						advanceWidth -= (8 - (lsb & 7));
						j++;

						for( byteLoop = (advanceWidth >>3); byteLoop > 0 ;byteLoop-- ) {
							baseAddrB[x + j] |= 0xff;
							j++;
						}

						
						baseAddrB[x + j] |= 0xff << (8 - (advanceWidth & 7));
						x += rowBytes;
					}
				}
			} else {
				uint8 temp = 0xff;

				temp  = (uint8)(temp << (8 - (((t->xAdvanceWidth16Dot16 >> 16) + extraPad) & 7)));

				if( temp != 0 ) {
					for( i = 0;i < lineThickness;i++ ) {
						for( j = 0;j <= ((((t->xAdvanceWidth16Dot16 >> 16) + extraPad))>>3);j++ ) {
							baseAddrB[x + j] = 0xff;
						}

						temp |= baseAddrB[x + (((t->xAdvanceWidth16Dot16 >> 16) + extraPad)>>3)];
						baseAddrB[x + (((t->xAdvanceWidth16Dot16 >> 16) + extraPad)>>3)] &= temp;
						x += rowBytes;
					}
				} else {
					for( i = 0;i < lineThickness;i++ ) {
						for( j = 0;j < ((((t->xAdvanceWidth16Dot16 >> 16) + extraPad))>>3);j++ ) {
							baseAddrB[x + j] = 0xff;
						}

						x += rowBytes;

					}
				}

			}
		
		} else {
			uint8 myBlackValue = (uint8)((t->bitRange255) ? 255 : 126);

			if( (t->fLeft26Dot6 >> 6) < 0 ) {
				k = -(t->fLeft26Dot6 >> 6);
			} else {
				k = 0;
				t->fLeft26Dot6 = 0;
			}

			for ( i = 0;i < lineThickness;i++ ) {
				for( j = 0 ;j <= ((t->xAdvanceWidth16Dot16 >> 16) + extraPad - 1);j++ ) {
					baseAddrB[x + k + j] = myBlackValue;
				}

				x += rowBytes;
			}

		}	

		}

		if( (baseAddrB != t->baseAddr) && t->internal_baseAddr ) {
			tsi_FastDeAllocN( t->mem,t->baseAddr , T2K_FB_SC_BITMAP );
		}

		

		if ( (t->fTop26Dot6 >> 6) != fTopNew )
			t->fTop26Dot6 = (fTopNew<<6);

		if ( (t->fLeft26Dot6 >> 6) > 0 )
			t->fLeft26Dot6 = 0;

		t->baseAddr				= baseAddrB;
		t->internal_baseAddr	= internal_baseAddrB;
		t->height				= height;
		t->width				= width;
		t->rowBytes				= rowBytes;

		baseAddrA = NULL;
		baseAddrB = NULL;

#ifdef ENABLE_EXTENDED_LCD_OPTION
		t->xAdvanceWidth16Dot16 = oldAw ;
#endif 
	}

}

#endif 


#ifdef ENABLE_MULTIPLE_FILTERS

void T2K_MultipleFilter( T2K *t, void *params )
{
	T2K_MultipleFilterParams *args = ( T2K_MultipleFilterParams* )params;
	int current = t->okForFilterToTalkToCache;
	register int16 i = 0;
	int16 filterInit = args->numOfFilters;
	uint8 *baseAddrB ;
	uint32 N ;

	if( filterInit > 0 ) {
		t->okForFilterToTalkToCache = 0;

		for ( i = 0; i < T2K_NUM_MULTIPLE_FILTERS; i++ ) {
			if ( args->activeFilters[i] != NULL ) {
				if ( filterInit == 1 ) {
					t->okForFilterToTalkToCache = current;
					args->activeFilters[i](t, (void*)( args->parameters[i]) );
					break;
				} 
				args->activeFilters[i] ( t, (void*)(args->parameters[i]) );
				filterInit--;
			} 
		} 
	} else if ( (t->okForFilterToTalkToCache) && (t->GetCacheMemory != NULL ) && (t->baseAddr != NULL || t->baseARGB != NULL) ) {
	
	
	
		if ( (t->height) || (t->width) ) {	


			if ( (t->baseAddr != NULL) || (t->baseARGB != NULL) )	{  
				N = t->height * t->rowBytes;
			} else {
				N = 0;
			}

			baseAddrB = (uint8*)t->GetCacheMemory( t->theCache,  N ); 

			if ( baseAddrB != NULL ) {
				
				if ( t->baseAddr ) {
					CLIENT_MEMCPY ( baseAddrB, t->baseAddr, N );
				} else {
					CLIENT_MEMCPY ( baseAddrB, t->baseARGB, N );
				}

				
				if ( t->baseAddr != NULL && t->internal_baseAddr ) {
					tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP );
					t->baseAddr = baseAddrB;
					t->internal_baseAddr = 0;
				} else if ( t->baseARGB != NULL && t->internal_baseARGB ) {
					tsi_FastDeAllocN( t->mem, t->baseARGB, T2K_FB_SC_BITMAP );
					t->baseARGB = (uint32*)baseAddrB;
					t->internal_baseARGB = 0;
				}
			}
		}
	} 
}

void T2K_MultipleFilter_Init ( T2K_MultipleFilterParams *filterParams )
{
	register int16 i;

	for( i = 0; i < T2K_NUM_MULTIPLE_FILTERS; i++ ) {
		filterParams->activeFilters[i] = NULL;
		filterParams->parameters[i] = NULL;
	} 

	filterParams->filterTag = 0;
	filterParams->numOfFilters = 0;

}

uint32 T2K_MultipleFilter_Add ( T2K_MultipleFilterParams *filterParams, uint32 filterTag, uint8 index,
							   FF_T2K_FilterFuncPtr filterToAdd, void *params, int *errCode )
{
	if ((index < T2K_NUM_MULTIPLE_FILTERS)  && (filterParams->activeFilters[index] == NULL) ) {
		filterParams->activeFilters[index] = filterToAdd;
		filterParams->parameters [index] = params;
		filterParams->filterTag |= filterTag;
		filterParams->numOfFilters++;
	} else {
		*errCode = 1;
	} 

	return ( filterParams->filterTag );
}

uint32 T2K_MultipleFilter_Delete( T2K_MultipleFilterParams *filterParams, uint32 filterTag, uint8 index, int *errCode )
{
	if( (index < T2K_NUM_MULTIPLE_FILTERS) && (filterParams->activeFilters[index] != NULL) ) {
		
		filterParams->activeFilters[index] = NULL;
		filterParams->parameters [index] = NULL;
		filterParams->filterTag &= (~filterTag);
		filterParams->numOfFilters--;
	} else {
		*errCode = 1;
	}

	return ( filterParams->filterTag );
}

#endif


#ifdef ENABLE_OUTLINEFILTER

void T2K_CreateOutlineCharacter( T2K *t, void *params )
{
	T2K_OutlineFilterParams *myParams = (T2K_OutlineFilterParams*)params;

	register int32 thickness = myParams->thickness;
	register int32 thicknessX2;
	register uint8 *baseAddrA = (uint8 *)t->baseAddr;
	register int32 x, N, y, end;
	register int32 i, j, k;
	int32 widthA, heightA;
	int32 rowBytesA, rowBytesB;
	int32 widthB, heightB;
	register uint8* tempPtr, *p, *pUp, *pDown;
	register int32 alpha;

	register uint8	*baseAddrB;
	int	internal_baseAddrB;

	heightA			= t->height;
	widthA			= t->width;
	rowBytesA		= t->rowBytes;

	if((heightA == 0)||(widthA == 0)||(baseAddrA == NULL))
	{
		return;
	}

	thicknessX2 = (thickness<<1);
	heightB = heightA + (thicknessX2);
	widthB  = widthA + (thicknessX2);

	if(myParams->greyScaleLevel == GREY_SCALE_BITMAP_HIGH_QUALITY)
	{
		rowBytesB = widthB;
	}
	else
	{
		rowBytesB = ((widthB + 7)>>3);
	}

#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
	rowBytesB	= (rowBytesB+3) & (~3);
#endif 

	t->fTop26Dot6		+= (thickness << 6);
	t->vert_fTop26Dot6	+= (thickness << 6);

	if ( t->xAdvanceWidth16Dot16 != 0 )
	{
		if ( t->is_Identity )
		{
			t->xAdvanceWidth16Dot16			+= (thicknessX2<<16);
			t->xLinearAdvanceWidth16Dot16	+= (thicknessX2<<16);
		}
		else
		{
			F16Dot16 multiplier, awDist1;

			awDist1		= util_EuclidianDistance( t->xLinearAdvanceWidth16Dot16, t->yLinearAdvanceWidth16Dot16 );
			multiplier	= util_FixDiv( awDist1 + (thicknessX2<<16), awDist1 );

			t->xAdvanceWidth16Dot16 = util_FixMul( multiplier, t->xAdvanceWidth16Dot16);
			t->yAdvanceWidth16Dot16 = util_FixMul( multiplier, t->yAdvanceWidth16Dot16);
			t->xLinearAdvanceWidth16Dot16 = util_FixMul( multiplier, t->xLinearAdvanceWidth16Dot16);
			t->yLinearAdvanceWidth16Dot16 = util_FixMul( multiplier, t->yLinearAdvanceWidth16Dot16);
		}
	}

	if ( (baseAddrA == NULL ) )
	{
		N = 0;
	}
	else
	{
		N = rowBytesB * heightB;
	}

	
	baseAddrB	= NULL;
	internal_baseAddrB = false;

	if ( t->GetCacheMemory != NULL && t->okForFilterToTalkToCache)
	{
		baseAddrB = (uint8*)t->GetCacheMemory( t->theCache,  N * sizeof( uint8 ) ); 
	}

	if ( (baseAddrB == NULL) && (N) )
	{
		baseAddrB = (uint8*)tsi_AllocMem( t->mem, N * sizeof( uint8 ) ); CLIENT_ASSERT( baseAddrB != NULL );
		internal_baseAddrB = true;
	}

	if ( N != 0 )
	{
		
		for ( i = 0; i < N; i++ )
		{
			baseAddrB[i] = 0;
		}

		k = 0;
		if (myParams->greyScaleLevel == GREY_SCALE_BITMAP_HIGH_QUALITY )
		{
			tempPtr = &baseAddrB[thickness*rowBytesB + thickness];
			for ( y =  0; y < heightA; y++ )
			{
				for ( x = 0; x < widthA; x++ )
				{
					alpha = baseAddrA[k + x];

					if ( alpha != 0  )
					{
						
						pUp = tempPtr + thickness;						
						for ( p = tempPtr - thickness; p <= pUp; p++ )
						{
							if ( alpha > *p )
								*p = (uint8)alpha;
						}

						
						pUp = tempPtr + thickness + 1;
						pDown = tempPtr + thickness + 1;

						for(j = 0; j < thickness; j++)
						{
							pUp -= (rowBytesB + thicknessX2 +1);
							pDown += (rowBytesB - thicknessX2-1);

							for(i=0; i <= thicknessX2; i++)
						{
								if(alpha > *pUp)
									*pUp = (uint8)alpha;

								if(alpha > *pDown)
									*pDown = (uint8)alpha;

								pUp++;
								pDown++;
							}
						}
					}
					tempPtr++;

				}

				k += rowBytesA;
				tempPtr += (thickness << 1) + rowBytesB - widthB;

			}

			j = thickness*rowBytesB;
			k = 0;

			for ( y =  0; y < heightA; y++ )
			{
				for ( x = 0; x < widthA; x++ )
				{
					baseAddrB[j + (x + thickness)] = (uint8)(baseAddrB[j + (x + thickness)] - baseAddrA[k + x]);
					CLIENT_ASSERT( baseAddrB[j + (x + thickness)] <= 126 );
				}

				j += rowBytesB;
				k += rowBytesA;

			}
		}
		else
		{
			tempPtr = &baseAddrB[(thickness) * rowBytesB ]; 
			for ( y =  0; y < heightA; y++ )
			{
				for ( x = 0; x < widthA; x++ )
				{
					alpha = (uint32)(baseAddrA[k + (x>>3)] & (0x80 >> (x&7)) ? 1 : 0);

					if ( alpha != 0  )
					{
						end = x + thicknessX2;

						for(j = x; j <= end; j++)
						{
							tempPtr[j>>3] |= (0x80 >> (j&7));
						}
						pUp = tempPtr - rowBytesB;
						pDown = tempPtr + rowBytesB;
						for(i = 0; i < thickness; i++)
						{
							for(j=x; j <= end; j++)
						{
								pUp[j>>3] |= (0x80 >> (j&7));
								pDown[j>>3] |= (0x80 >> (j&7));
						}
							pUp = pUp - rowBytesB;
							pDown = pDown + rowBytesB;
					}
					}
				}

				k += rowBytesA;
				tempPtr += rowBytesB;

			}

			j = thickness*rowBytesB;
			k = 0;

			for ( y =  0; y < heightA; y++ )
			{
				for ( x = 0; x < widthA; x++ )
				{
					if(baseAddrA[k + (x>>3)] & (0x80 >> (x&7)))
					{
						baseAddrB[j + ((x + thickness)>>3)] &= ~(0x80 >> ((x + thickness)&7));
					}
				}

				j += rowBytesB;
				k += rowBytesA;
			}
		}
	}

	if ((t->baseAddr != NULL) && (t->internal_baseAddr == true))
	{
		tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP ); 
	}

	t->baseAddr				= baseAddrB;
	t->internal_baseAddr	= internal_baseAddrB;
	t->rowBytes				= rowBytesB;
	t->width				= widthB;
	t->height				= heightB;

}

#endif 

#ifdef ENABLE_BITMAP_CLIP
void T2K_BitmapClip( T2K *t, void *params )
{
	T2K_BitmapClipParams *myParams = (T2K_BitmapClipParams*)params;
	F16Dot16 fraction;
	int32 N;
	register uint8 *baseAddrA = (uint8 *)t->baseAddr;
	register uint32 *baseARGBA = (uint32 *)t->baseARGB;
	int32 widthA, heightA;
	int32 rowBytesA, rowBytesB;
	int32 widthB, heightB;
	register int32  k;
	
	register uint8	*baseAddrB;
	register uint32  *baseARGBB;
	int	internalBaseAddrB;
	int internalBaseARGBB;
	int32 xA, xB, yA, yB;

	fraction = myParams->fraction;	
	
	heightA			= t->height;
	widthA			= t->width;
	rowBytesA		= t->rowBytes;

	heightB = heightA;
	if((heightA == 0)||(widthA == 0)||((baseAddrA == NULL ) && (baseARGBA == NULL)))
	{
		return;
	}
	
	if(fraction == 0)
	{
		if(t->fLeft26Dot6  >0)
			widthB  = ((t->xAdvanceWidth16Dot16 >> 10) + ((t->fLeft26Dot6)>>1)+ 32 )>>6;
		else
			widthB  = ((t->xAdvanceWidth16Dot16 >> 10) - ((t->fLeft26Dot6)>>1) + 32 )>>6;
	}
	else
		widthB = (int32)((widthA * fraction) >> 16);
	
	if(widthB >= widthA )
		return;
	if(t->baseARGB)
	{
		rowBytesB = (int32)(widthB<<2);
	}
	else if ( myParams->greyScaleLevel == BLACK_AND_WHITE_BITMAP ) 
	{
		rowBytesB = (widthB+7) >> 3;
	}
	else
	{
		rowBytesB = widthB;
	}

#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
	rowBytesB	= (rowBytesB+3) & (~3);
#endif 

	if(t->baseARGB)
	{
		N = widthB* heightB;
	}
	else
	{
		N = rowBytesB * heightB;
	}

	
	baseAddrB	= NULL;
	baseARGBB   = NULL;
	internalBaseAddrB = false;
	internalBaseARGBB = false;

	if(t->baseARGB)
	{
		if ( t->GetCacheMemory != NULL && t->okForFilterToTalkToCache)
		{
			baseARGBB = (uint32*)t->GetCacheMemory( t->theCache,  N * sizeof( uint32 ) ); 
		}

		if ( (baseARGBB == NULL) && (N) )
		{
			baseARGBB = baseARGBA;
			internalBaseARGBB = true;
		}

	}
	else
	{
		if ( t->GetCacheMemory != NULL && t->okForFilterToTalkToCache)
		{
			baseAddrB = (uint8*)t->GetCacheMemory( t->theCache,  N * sizeof( uint8 ) ); 
		}

		if ( (baseAddrB == NULL) && (N) )
		{
			baseAddrB = baseAddrA;
			internalBaseAddrB = true;
		}
	}

	if(t->baseARGB && N != 0)
	{
		for(yA = 0, yB = 0; yB < N-1; )
		{
			for( xA = (widthA-widthB)>>1, xB = 0; xB < widthB; xB++, xA++)
			{
				baseARGBB[yB + xB] = baseARGBA[yA + xA];
			}
			yB += widthB;
			yA += widthA;
		}
		
	}
	else if ( N != 0 )
	{
		k = 0;
		if ( myParams->greyScaleLevel != BLACK_AND_WHITE_BITMAP ) 
		{
			for(yA = 0, yB = 0; yB < N-1; )
			{
				for( xA = (widthA-widthB)>>1, xB = 0; xB < widthB; xB++, xA++)
				{
					baseAddrB[yB + xB] = baseAddrA[yA + xA];
				}
				yB += rowBytesB;
				yA += rowBytesA;
			}
		}
		else 
		{
			int16 lShift,rShift, byteShift;
			lShift =(int16) ((widthA-widthB +1)>>1);
			byteShift = (int16)(lShift >> 3);
			lShift = (int16)(lShift & 7);
			rShift = (int16)(8 - lShift);

			for( yA = 0, yB = 0; yB < N; )
			{
				for( xA = byteShift, xB = 0; xB < rowBytesB-1 ; xB++, xA++)
				{
					baseAddrB[xB + yB] = (uint8) (baseAddrA[xA + yA]<<lShift);
					baseAddrB[xB + yB] |= (uint8)(baseAddrA[xA + yA + 1] >> rShift);
				}
				baseAddrB[xB + yB] = (uint8)(baseAddrA[xA + yA]<<lShift);
				yB += rowBytesB;
				yA += rowBytesA;
			}
		}
		
	}

	t->baseAddr				= baseAddrB;
	t->internal_baseAddr	= internalBaseAddrB;
	t->rowBytes				= rowBytesB;
	t->width				= widthB;
	t->height				= heightB;
	t->baseARGB             = baseARGBB;
	t->internal_baseARGB	= internalBaseARGBB;
	if(fraction)
	{
		t->xAdvanceWidth16Dot16 = util_FixMul(fraction,t->xAdvanceWidth16Dot16);
		t->xLinearAdvanceWidth16Dot16 = util_FixMul(fraction,t->xLinearAdvanceWidth16Dot16);
		t->fLeft26Dot6 = util_FixMul(fraction,t->fLeft26Dot6);
	}

} 
#endif 

#ifdef ENABLE_GLOWFILTER


static const uint8 glowMatrix[] =
{
0x00, 0x24, 0x00, 0x28, 0x00, 0x2A, 0x00, 0x33, 0x00, 0x36, 0x00, 0x46, 0x00, 0x4A, 0x00, 0x63, 
0x00, 0x68, 0x00, 0x8C, 0x00, 0x92, 0x00, 0xC3, 0x00, 0xCA, 0x01, 0x0A, 0x01, 0x12, 0x01, 0x63, 
0x01, 0x6C, 0x01, 0xD0, 0x31, 0x1D, 0x1D, 0x16, 0x3F, 0x1F, 0x31, 0x1D, 0x14, 0x1D, 0x16, 0x11, 
0x14, 0x11, 0x0C, 0x3F, 0x1F, 0x15, 0x31, 0x1D, 0x14, 0x0F, 0x1D, 0x16, 0x11, 0x0E, 0x14, 0x11, 
0x0F, 0x0C, 0x0F, 0x0E, 0x0C, 0x03, 0x3F, 0x1F, 0x15, 0x0F, 0x31, 0x1D, 0x14, 0x0F, 0x0C, 0x1D, 
0x16, 0x11, 0x0E, 0x0B, 0x14, 0x11, 0x0F, 0x0F, 0x0A, 0x0F, 0x0E, 0x0C, 0x0B, 0x06, 0x0C, 0x0B, 
0x0A, 0x06, 0x00, 0x3F, 0x1F, 0x15, 0x0F, 0x0C, 0x31, 0x1D, 0x14, 0x0F, 0x0C, 0x0A, 0x1D, 0x16, 
0x11, 0x0E, 0x0B, 0x0A, 0x14, 0x11, 0x0F, 0x0C, 0x0A, 0x09, 0x0F, 0x0E, 0x0C, 0x0B, 0x0A, 0x07, 
0x0C, 0x0B, 0x0A, 0x0A, 0x08, 0x01, 0x0A, 0x0A, 0x09, 0x07, 0x01, 0x00, 0x3F, 0x1F, 0x15, 0x0F, 
0x0C, 0x0A, 0x31, 0x1D, 0x14, 0x0F, 0x0C, 0x0A, 0x09, 0x1D, 0x16, 0x11, 0x0E, 0x0B, 0x0A, 0x08, 
0x14, 0x11, 0x0F, 0x0C, 0x0a, 0x09, 0x08, 0x0F, 0x0E, 0x0C, 0x0B, 0x0A, 0x08, 0x07, 0x0c, 0x0B, 
0x0A, 0x0A, 0x09, 0x08, 0x02, 0x0A, 0x0A, 0x09, 0x08, 0x08, 0x04, 0x00, 0x09, 0x08, 0x08, 0x07, 
0x02, 0x00, 0x00, 0x3F, 0x1f, 0x15, 0x0F, 0x0c, 0x0A, 0x09, 0x31, 0x1D, 0x14, 0x0F, 0x0C, 0x0A, 
0x09, 0x07, 0x1D, 0x16, 0x11, 0x0E, 0x0B, 0x0A, 0x08, 0x07, 0x14, 0x11, 0x0F, 0x0C, 0x0A, 0x09, 
0x08, 0x07, 0x0F, 0x0E, 0x0c, 0x0B, 0x0A, 0x08, 0x07, 0x07, 0x0C, 0x0B, 0x0A, 0x0A, 0x09, 0x08, 
0x07, 0x04, 0x0A, 0x0A, 0x09, 0x08, 0x08, 0x07, 0x05, 0x00, 0x09, 0x08, 0x08, 0x07, 0x07, 0x05, 
0x00, 0x00, 0x07, 0x07, 0x07, 0x07, 0x04, 0x00, 0x00, 0x00, 0x3F, 0x1F, 0x15, 0x0F, 0x0C, 0x0A, 
0x09, 0x07, 0x31, 0x1D, 0x14, 0x0F, 0x0C, 0x0A, 0x09, 0x07, 0x07, 0x1D, 0x16, 0x11, 0x0E, 0x0B, 
0x0A, 0x08, 0x07, 0x06, 0x14, 0x11, 0x0F, 0x0C, 0x0A, 0x09, 0x08, 0x07, 0x06, 0x0F, 0x0E, 0x0C, 
0x0B, 0x0A, 0x08, 0x07, 0x07, 0x06, 0x0C, 0x0B, 0x0A, 0x0A, 0x09, 0x08, 0x07, 0x06, 0x04, 0x0A, 
0x0A, 0x09, 0x08, 0x08, 0x07, 0x06, 0x06, 0x00, 0x09, 0x08, 0x08, 0x07, 0x07, 0x06, 0x06, 0x02, 
0x00, 0x07, 0x07, 0x07, 0x07, 0x06, 0x06, 0x02, 0x00, 0x00, 0x07, 0x06, 0x06, 0x06, 0x04, 0x00, 
0x00, 0x00, 0x00, 0x3F, 0x1F, 0x15, 0x0F, 0x0C, 0x0A, 0x09, 0x07, 0x07, 0x31, 0x1D, 0x14, 0x0F, 
0x0C, 0x0A, 0x09, 0x07, 0x07, 0x06, 0x1D, 0x16, 0x11, 0x0E, 0x0B, 0x0A, 0x08, 0x07, 0x06, 0x06, 
0x14, 0x11, 0x0F, 0x0C, 0x0A, 0x09, 0x08, 0x07, 0x06, 0x06, 0x0F, 0x0E, 0x0C, 0x0B, 0x0A, 0x08, 
0x07, 0x07, 0x06, 0x05, 0x0C, 0x0b, 0x0A, 0x0A, 0x09, 0x08, 0x07, 0x06, 0x06, 0x04, 0x0A, 0x0A, 
0x09, 0x08, 0x08, 0x07, 0x06, 0x06, 0x05, 0x01, 0x09, 0x08, 0x08, 0x07, 0x07, 0x06, 0x06, 0x06, 
0x03, 0x00, 0x07, 0x07, 0x07, 0x07, 0x06, 0x06, 0x06, 0x04, 0x00, 0x00, 0x07, 0x06, 0x06, 0x06, 
0x06, 0x05, 0x03, 0x00, 0x00, 0x00, 0x06, 0x06, 0x06, 0x05, 0x04, 0x01, 0x00, 0x00, 0x00, 0x00, 
0x3F, 0x1F, 0x15, 0x0F, 0x0C, 0x0A, 0x09, 0x07, 0x07, 0x06
};

#define GET_RECT_POS(__f)	((glowMatrix[(__f<<2)-8])<<8)|(glowMatrix[(__f<<2)-7])
#define GET_HOR_POS(__f)	((glowMatrix[(__f<<2)-6])<<8)|(glowMatrix[(__f<<2)-5])

void T2K_CreateGlowCharacter( T2K *t, void *params )
{
	T2K_GlowFilerParams *myParams = (T2K_GlowFilerParams *)params;
	uint8 greyScaleLevel = myParams->greyScaleLevel;
	int32 spread = myParams->spread;
	uint32 R = myParams->Red;
	uint32 G = myParams->Green;
	uint32 B = myParams->Blue;
	uint32 glowR = myParams->glowR;
	uint32 glowG = myParams->glowG;
	uint32 glowB = myParams->glowB;
	register int32 i, N, j;
	register int32 x, y, widthA, widthB, heightA, heightB, rowBytesA, rowBytesB;
	register uint32 *baseARGB, *ptr32, *ptr32Up, *ptr32Dn;
	register uint8 *baseGrey = (uint8 *)t->baseAddr;
	register uint8 *intensityMatrix_Rect;
	register uint8 *intensityMatrix_Rect_temp;
	register uint8 *intensityMatrix_Hor;
	register uint32 result, alpha;
	register int left_x,right_x;
	int gray = greyScaleLevel != BLACK_AND_WHITE_BITMAP;
	register int percentage = myParams->glow;
	register int intMatPerFactor = myParams->spread;


	CLIENT_ASSERT( spread >= 2 );
	CLIENT_ASSERT( spread <= 10 );
	CLIENT_ASSERT( R < 256 );
	CLIENT_ASSERT( G < 256 );
	CLIENT_ASSERT( B < 256 );
	CLIENT_ASSERT( glowR < 256 );
	CLIENT_ASSERT( glowG < 256 );
	CLIENT_ASSERT( glowB < 256 );

	heightA		= t->height;
	widthA		= t->width;
	rowBytesA	= t->rowBytes;

	heightB		= heightA + (spread<<1);
	widthB		= widthA  + (spread<<1);
	rowBytesB	= widthB;

	if ( heightA == 0 )
	{
		heightB = 0;
	}

	t->fTop26Dot6		+= spread << 6;
	t->vert_fTop26Dot6	+= spread << 6;

	t->fLeft26Dot6		-= spread << 6;


	
	t->rowBytes			 = rowBytesB << 2;
	t->height			 = heightB;
	t->width			 = widthB;

	if ( baseGrey == NULL )
	{
		N = 0;
	}
	else
	{
		N = rowBytesB * heightB;
	}

	
	baseARGB = NULL;
	t->internal_baseARGB = false;
	if ( t->GetCacheMemory != NULL )
	{
		baseARGB = (uint32*)t->GetCacheMemory( t->theCache,  N * sizeof( uint32 ) ); 
	}
	if ( baseARGB == NULL )
	{
		baseARGB = (uint32*)tsi_AllocMem( t->mem, N * sizeof( uint32 ) ); CLIENT_ASSERT( baseARGB != NULL );
		t->internal_baseARGB = true;
	}
	t->baseARGB = baseARGB;

	CLIENT_ASSERT( T2K_BLACK_VALUE == 126 );

	if ( N != 0 )
	{
		
		for ( i = N-1; i >= 0; i-- )
		{
			baseARGB[i] = 0;
		}

		intensityMatrix_Rect = (uint8*)&glowMatrix[GET_RECT_POS(intMatPerFactor)];
		intensityMatrix_Hor	 = (uint8*)&glowMatrix[GET_HOR_POS(intMatPerFactor)];

		ptr32 = &baseARGB[(spread)*widthB+(spread)];
		for(i=0;i<heightA;i++)
		{
			for(j=0;j<widthA;j++)
			{
				if ( gray )
				{
					alpha = baseGrey[j];
				}
				else
				{
					alpha = (uint32)(baseGrey[j>>3] & (0x80 >> (j&7)) ? T2K_BLACK_VALUE : 0);
				}

				if(alpha > 0)
				{
					alpha = alpha + alpha + (alpha>>5);

					ptr32[j] += alpha;

					
					for(x = 0; x < intMatPerFactor;x++)
					{
						result = ((alpha*intensityMatrix_Hor[x])>>8);

						ptr32[j+x+1] += result;
						ptr32[j-x-1] += result;

					}

					ptr32Up = ptr32 - widthB;
					ptr32Dn = ptr32 + widthB;

					intensityMatrix_Rect_temp = intensityMatrix_Rect;

					for(y = 0;y < intMatPerFactor;y++)
					{

						result = ((alpha*intensityMatrix_Hor[y])>>8);

						
						ptr32Up[j] += result;
						ptr32Dn[j] += result;

						
						for(x = 0; x < intMatPerFactor;x++)
						{
							result = ((alpha*intensityMatrix_Rect_temp[x])>>8);

							left_x  = j - (x + 1);
							right_x = j + (x + 1);

							ptr32Up[right_x] += result;
							ptr32Up[ left_x] += result;
							ptr32Dn[right_x] += result;
							ptr32Dn[ left_x] += result;
						}

						intensityMatrix_Rect_temp += intMatPerFactor;

						ptr32Up -= widthB;
						ptr32Dn += widthB;

					}

				}
			}
			ptr32 += widthB;
			baseGrey += rowBytesA;
		}

		result  = glowR; result <<= 8;
		result |= glowG; result <<= 8;
		result |= glowB;

		for ( i = N-1; i >= 0; i-- )
		{
			alpha = ((percentage*baseARGB[i])>>7);
				
			if(alpha > 255)
				alpha = 255;
			
			alpha <<= 24;
			alpha |= result;
			baseARGB[i] = alpha;
		}

		baseGrey = (uint8 *)t->baseAddr;
		ptr32   = &baseARGB[(spread) * widthB + spread ];
		for ( y =  0; y < heightA; y++ )
		{
			for ( x = 0; x < widthA; x++ )
			{
				if ( gray )
				{
					alpha = baseGrey[x];
				}
				else
				{
					alpha = (uint32)(baseGrey[x>>3] & (0x80 >> (x&7)) ? T2K_BLACK_VALUE : 0);
				}

				if ( alpha != 0 )
				{
					uint32 old_alpha,oldR,oldG,oldB;

					alpha	= alpha + alpha + (alpha>>5); 
					
					result	= *ptr32;
					old_alpha	= (uint32)( result >> 24);
					oldR		= glowR; 
					oldG		= glowG; 
					oldB		= glowB; 
					alpha++;	
					old_alpha	= old_alpha + (old_alpha>>7); 

					oldR		= oldR + (alpha*( R - oldR ) >> 8); 
					oldG		= oldG + (alpha*( G - oldG ) >> 8);
					oldB		= oldB + (alpha*( B - oldB ) >> 8);
					alpha		= old_alpha + (alpha*(256-old_alpha) >> 8) - 1; 
					

					result  = (uint32)alpha;	result <<= 8;
					result |= oldR; 			result <<= 8;
					result |= oldG; 			result <<= 8;
					result |= oldB;

					*ptr32 = result;
				}
				ptr32++;
			}
			baseGrey += rowBytesA;
			ptr32 += widthB - widthA;
		}
	}

	if ( t->baseAddr != NULL && t->internal_baseAddr )
	{
		tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP );
		t->baseAddr = NULL;
	}

}

#endif 


#ifdef ENABLE_TRIM_FILTER
void T2K_RemoveExtraRows(T2K *t, void *params)
{
	
	if((t->baseAddr != NULL) || (t->baseARGB != NULL))
	{
		register int x;
		register int y;
		register int32 rowBytes = t->rowBytes;
		register uint32 k = 0;
		int32 h = t->height;
		uint32 afterEmptyRowsTop = 0;
		uint8 * baseAddrA = NULL;
		uint8 *baseAddrB = NULL;
		uint8 isInternalAddr = 1;
		T2K_TrimFilterParams *myParams = (T2K_TrimFilterParams *)params;

		if(t->baseAddr)
		{
			baseAddrA = t->baseAddr;
			if(t->internal_baseAddr == 0)
			{
				isInternalAddr = 0;
			}
		}
		else
		{
			baseAddrA = (uint8 *)t->baseARGB;
			if(t->internal_baseARGB == 0)
			{
				isInternalAddr = 0;
			}
		}

		
		for(y = (h - 1); y >= 0; y--)
		{
			for(x = (rowBytes - 1); x >= 0; x--)
			{
				if(baseAddrA[k + x] != 0)
				{
					y = h-1-y;
					t->height = (uint32)(t->height - y);
					t->fTop26Dot6 = (F26Dot6)(t->fTop26Dot6 - (y << 6));
					myParams->numRowsRemFromTop = (uint8)y;

					goto NON_BLANK_LINE_FROM_TOP;
				}
			}

			k = (uint32)(k + rowBytes);
		}

NON_BLANK_LINE_FROM_TOP:

		
		if(y >= 0)
		{

			
			afterEmptyRowsTop = k;

			
			k = (uint32)((h - 1)*rowBytes);

			
			for(y = (h - 1); y >= 0; y--)
			{
				for(x = (rowBytes - 1); x >= 0; x--)
				{
					if(baseAddrA[k + x] != 0)
					{
						y = h-1-y;
						t->height = (uint32)(t->height - y);
						myParams->numRowsRemFromBottom = (uint8)y;

						goto NON_BLANK_LINE_FROM_BOTTOM;
					}
				}

				k = (uint32)(k - rowBytes);
			}

NON_BLANK_LINE_FROM_BOTTOM:

			

			
			if((t->GetCacheMemory != NULL) && (t->okForFilterToTalkToCache) && (isInternalAddr))
			{
				baseAddrB = (uint8*)t->GetCacheMemory( t->theCache, ((&(baseAddrA[k - 1 + rowBytes]) - &(baseAddrA[afterEmptyRowsTop])) + 1) ); 
			}

			if(baseAddrB)
			{
				
				CLIENT_MEMCPY(baseAddrB, &baseAddrA[afterEmptyRowsTop], ((&(baseAddrA[k - 1 + rowBytes]) - &(baseAddrA[afterEmptyRowsTop])) + 1));

				if(t->baseAddr && t->internal_baseAddr)
				{
					tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP );
					t->baseAddr = baseAddrB;
					t->internal_baseAddr = false;
				}
				else if(t->baseARGB && t->internal_baseARGB)
				{
					tsi_FastDeAllocN( t->mem, t->baseARGB, T2K_FB_SC_BITMAP );
					t->baseARGB = (uint32*)baseAddrB;
					t->internal_baseARGB = false;
				}
			}
			else if(afterEmptyRowsTop)
			{
				

				if(t->height <= myParams->numRowsRemFromTop)
				{
					
					CLIENT_MEMCPY(&baseAddrA[0],
								  &baseAddrA[afterEmptyRowsTop],
								  ((&(baseAddrA[k - 1 + rowBytes]) - &(baseAddrA[afterEmptyRowsTop])) + 1));
				}
				else
				{
					

					baseAddrB = &baseAddrA[afterEmptyRowsTop];

					for(y = (t->height - 1), k = 0; y >= 0; y--, k=(uint32)(k+rowBytes))
					{
						CLIENT_MEMCPY(&baseAddrA[k], &baseAddrB[k], rowBytes);
					}
				}
			}

		}
		else
		{
			t->height = 0;
		}
	}

}
#endif 

#ifdef ENABLE_CJK_TRIM_FILTER
void T2K_CJKTrimGlyphMetrics(T2K * t, void * param)
{
	if(t->baseAddr != NULL)
	{
		T2K_CJKTrimGlyphMetricsParams * params = (T2K_CJKTrimGlyphMetricsParams *)param;
		uint8 * baseAddrB = NULL;
		register int height = t->height;
		register int rowBytes = t->rowBytes;
		register int width = t->width;
		int N = 0;
		int internal_baseAddrB = 0;
		int isInternalAddr = 1;
		uint8 * baseAddrA = t->baseAddr;

		params->originalfLeft = (int16)(t->fLeft26Dot6 >> 6);
		params->originalAdvWidth = (F16Dot16)t->xAdvanceWidth16Dot16;
		
		if(t->internal_baseAddr == 0)
		{
			isInternalAddr = 0;
		}

		if(params->spaceTrimFlag == 0x01)
		{
			t->fLeft26Dot6 = (F26Dot6)0;
			t->xAdvanceWidth16Dot16 = (F16Dot16)((t->width + 1) << 16);
		}
		else
		{
			register int x = 0;
			register int y = 0;
			register int k = 0;
			int fleftIndex = 0;

			int16 advanceWidth = 0;
			uint16 fLeft = 0;

			advanceWidth = (uint16)((t->xAdvanceWidth16Dot16 + 0x8000) >> 16);
			fLeft = (int16)(t->fTop26Dot6 >> 6);

			if(params->greyScaleLevel == BLACK_AND_WHITE_BITMAP)
			{
				k = 0;
				fleftIndex = 0;
				for(x = 0; x < width; x++)
				{
					k = 0;
					for(y = 0; y < height; y++)
					{
						if((t->baseAddr[ k + (x>>3) ] & (0x80 >> (x&7))))
						{
							fleftIndex = -x;
							goto GET_INKED_FROM_LAST_MONO;
						}
						k = (int)(k + rowBytes);
					}
				}

GET_INKED_FROM_LAST_MONO:
				for(x = (width -1); x >= 0; x--)
				{
					k = 0;
					for(y = 0; y < height; y++)
					{
						if(t->baseAddr[ k + (x>>3) ] & (0x80 >> (x&7)))
						{
							goto UPDATE_METRICS;
						}
						k = (int)(k + rowBytes);
					}
				}
			}
			else if(params->greyScaleLevel == GREY_SCALE_BITMAP_HIGH_QUALITY)
			{
				k = 0;
				fleftIndex = 0;
				for(x = 0; x < width; x++)
				{
					k = 0;
					for(y = 0; y < height; y++)
					{
						if(t->baseAddr[ k + x])
						{
							fleftIndex = -x;
							goto GET_INKED_FROM_LAST_GREY;
						}
						k = (int)(k + rowBytes);
					}
				}

GET_INKED_FROM_LAST_GREY:
				for(x = (width -1); x >= 0; x--)
				{
					k = 0;
					for(y = 0; y < height; y++)
					{
						if(t->baseAddr[ k + x])
						{
							goto UPDATE_METRICS;
						}
						k = (int)(k + rowBytes);
					}
				}
			}

UPDATE_METRICS:
			
			x = x + 1;
			t->fLeft26Dot6 = (F26Dot6)(fleftIndex << 6);
			t->xAdvanceWidth16Dot16 = (F16Dot16)((x + fleftIndex + 1) << 16);
		}

		baseAddrB	= NULL;
		internal_baseAddrB = false;
		if ( t->GetCacheMemory != NULL && t->okForFilterToTalkToCache && isInternalAddr)
		{
			
			N = rowBytes * height;

			baseAddrB = (uint8*)t->GetCacheMemory( t->theCache,  N * sizeof( uint8 ) ); 
			CLIENT_MEMCPY(baseAddrB, baseAddrA, (N * sizeof(uint8)));

			if ( t->baseAddr != NULL && t->internal_baseAddr ){
				tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP );
			}

			t->baseAddr				= baseAddrB;
			t->internal_baseAddr	= internal_baseAddrB;
		}
	}

}
#endif 

#endif 




