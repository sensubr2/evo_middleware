/*
 * T2KEXEC.c
 * Copyright (C) 1989-1998 all rights reserved by Type Solutions, Inc. Plaistow, NH, USA.
 * Author: Sampo Kaasila
 *.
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
#include "syshead.h"

#include "config.h"
#include "dtypes.h"
#include "tsimem.h"
#include "t2kstrm.h"
#include "glyph.h"
#include "truetype.h"
#include "util.h"
#include "t2kexec.h"

#ifdef ENABLE_T2KE_EDITING
#include "dbase.h"
#endif /* ENABLE_T2KE_EDITING */



#ifdef ENABLE_T2KE

extern int debugOn;
/* #define LOG_CMD( s, d ) if (debugOn)  printf("%s %d\n", s, d ) */
/* #define LOG_CMD( s, d ) printf("%s %d\n", s, d ) */
/* #define LOG_CMD( s, d ) LogToFile(s, d )  */
/* #define LOG_CMD( s, d ) NULL */

static FILE *fp = NULL;

#ifdef TEST
static void LogToFile( char *s, long d )
{
	if ( fp == NULL ) {
		fp = fopen("log.txt", "w" );
		assert( fp != NULL );
	}
	fprintf(fp, "%s %d\n", s, d ) ;
	fflush(fp);
}
#endif /* TEST */
#define LOG_CMD( s, d ) NULL 





							
#define MAX_HW_REGISTERS 32
static int ExecCode( T2KEClass *t, InputStream *in, uint32 byteCount, int nestingLevel )
{
	register int32	v1, v2;
	register uint32	pos, utmp32, endpos	= Tell_InputStream( in ) + byteCount;
	F16Dot16 registerData[ MAX_HW_REGISTERS ], *R;

	uint32	maxRegisters;
	uint32 *funcs3 = NULL, numFuncs3 = 0; /* These are the level 3 (local)  functions */
	int		returnValue		= 0;
	uint32	dBlockOffset	= 0, dBlockLength	= 0;
	
	/* cache x, y, gNumStackValues in local variables */
	register F16Dot16 	x 				= t->x; 				/* x */
	register F16Dot16 	y 				= t->y;					/* y */
	register uint32 	gNumStackValues = t->gNumStackValues; 	/* Cache gNumStackValues */
	
	register F16Dot16 	*gStackValues 	= t->gStackValues; 		/* Cache the "stack"-array pointer in a local variable, gStackValues is constant*/
	
	/* initialize */
	R 				= registerData;
	maxRegisters	= MAX_HW_REGISTERS;
	

	while ( (Tell_InputStream( in )) < endpos  ) {
		v1 = ReadUnsignedByteMacro( in );
		if ( v1 < 64 ) {
			switch ( v1 ) {
			case T2KE_NOP:
				break;
			case T2KE_DrawContour:
				LOG_CMD( "DrawContour", gNumStackValues );
				/* glyph_StartLine( t->glyph, x>>16, y>>16 ); */
				for ( pos = 0; pos < gNumStackValues; pos += 3 ) {
					uint8 onCurveBit;
					x += gStackValues[ pos + 0 ];
					y += gStackValues[ pos + 1 ];
					onCurveBit = (uint8)(gStackValues[ pos + 2 ] != 0);
					glyph_AddPoint( t->glyph, x>>16, y>>16, onCurveBit );
				}
				/* glyph_CloseContour( t->glyph ); */
				glyph_CloseColorContour( t->glyph, &(t->color) );
				gNumStackValues = 0; /* clear the stack */
				break;
			case T2KE_MoveTo:
				LOG_CMD( "T2KE_MoveTo", gNumStackValues );
				gNumStackValues -= 2;
				x = gStackValues[ gNumStackValues + 0 ];
				y = gStackValues[ gNumStackValues + 1 ];
				assert( gNumStackValues >= 0 );
				break;
			case T2KE_ADD_AXES:
				if ( gNumStackValues >= 2 ) {
					gNumStackValues -= 2;
					t->granularity[t->numAxes] 			= gStackValues[gNumStackValues+0] == 0 ? ONE16Dot16 : gStackValues[gNumStackValues+0];
					t->defaultCoordinate[t->numAxes]	= gStackValues[gNumStackValues+1];
					t->currentCoordinate[t->numAxes]	= t->defaultCoordinate[t->numAxes];
					t->numAxes++;
				}
				break;
			case T2KE_READ_COORD:
				if ( gNumStackValues > 0 ) {
					gStackValues[gNumStackValues-1] = t->currentCoordinate[ gStackValues[gNumStackValues-1]>>16 ];
				
				}
				break;
			case T2KE_DBLOCK:
				if ( gNumStackValues > 0 ) {
					dBlockLength	= (uint32)gStackValues[ --gNumStackValues ] >>16;
					dBlockOffset	= Tell_InputStream( in );
					Seek_InputStream( in, dBlockOffset + dBlockLength );
				}
				break;
			case T2KE_RDATA:
				if ( gNumStackValues > 0 && dBlockOffset > 0 ) {
					utmp32			= (uint32)gStackValues[ --gNumStackValues ] >>16;
					if ( gNumStackValues < T2KE_MAX_STACK && utmp32 < dBlockLength ) {
						uint32 savepos	= Tell_InputStream( in );
						F16Dot16 num;
						
						Seek_InputStream( in, dBlockOffset+utmp32 );
						num = ReadUnsignedByteMacro( in );
						gStackValues[gNumStackValues++] = num << 16;
						Seek_InputStream( in, savepos );
					}
				}
				break;
			case T2KE_PointRead:
				LOG_CMD( "PointRead", gNumStackValues );
				
				utmp32 = (uint32)((gStackValues[ --gNumStackValues ]>>16) + 1); /* (numPoints-1) is on the stack */
				utmp32 *= 3;
				
				for ( pos = 0; pos < utmp32; pos += 3 ) {
					F16Dot16 tmp16Dot16;
					uint8 onCurveBit;
					int16 dx16, dy16;
					
					onCurveBit = (uint8)ReadDeltaXYValue( in, &dx16, &dy16 );
					tmp16Dot16 = dx16; tmp16Dot16 <<= 16;
					gStackValues[ pos + 0 ] = tmp16Dot16; /* push dx as a 16.16 value */
					tmp16Dot16 = dy16; tmp16Dot16 <<= 16;
					gStackValues[ pos + 1 ] = tmp16Dot16; /* push dy as a 16.16 value */
					gStackValues[ pos + 2 ] = onCurveBit; /* push onCurveBit */
					/* We are creating (dx,dy,on/off) triplets */
				}
				gNumStackValues += pos;
				break;
			case T2KE_RETURN:
				LOG_CMD( "T2KE_RETURN", gNumStackValues );
				gNumStackValues--;
				returnValue = gNumStackValues >= 0 ? gStackValues[ gNumStackValues ] : 0;
				endpos = 0; /* force a return out of here */
				break; /***** ***** *****/
				
			case T2KE_IFELSE:
				LOG_CMD( "T2KE_IFELSE", gNumStackValues );
				assert( gNumStackValues >= 3 );
				gNumStackValues -= 3;
				
				gStackValues[ gNumStackValues + 0 ] =	gStackValues[ gNumStackValues + 2 ] ?
														gStackValues[ gNumStackValues + 0 ] :
														gStackValues[ gNumStackValues + 1 ];
				gNumStackValues++;
				break;
				
			case T2KE_RPROP:
				LOG_CMD( "Read Property", gNumStackValues );
				/* STACK: N -> Property[N] */
				if ( gNumStackValues >= 1 ) {
					utmp32 = (uint32)gStackValues[ --gNumStackValues ] >> 16;
				 	if ( utmp32 < T2KE_MAX_PROPERTIES ) {
						gStackValues[ gNumStackValues++ ] = t->properties[ utmp32 ];
					}
				}
				break;
			case T2KE_WPROP:
				LOG_CMD( "Write Property", gNumStackValues );
				/* STACK: N, value -> - */
				if ( gNumStackValues >= 2 ) {
					v1  	= gStackValues[ --gNumStackValues ];
					utmp32  = (uint32)gStackValues[ --gNumStackValues ] >>16;
					if ( utmp32 < T2KE_MAX_PROPERTIES ) {
						t->properties[ utmp32 ] = v1;
					}
				}
				break;
				
			case T2KE_SetARGB:
				t->color.paintType	= 0;
				t->color.ARGB = ReadUnsignedByteMacro( in );
				t->color.ARGB <<= 8;
				t->color.ARGB |= ReadUnsignedByteMacro( in );
				t->color.ARGB <<= 8;
				t->color.ARGB |= ReadUnsignedByteMacro( in );
				t->color.ARGB <<= 8;
				t->color.ARGB |= ReadUnsignedByteMacro( in );
				break;
			case T2KE_SetRGB:
				t->color.paintType	= 0;
				t->color.ARGB &= 0xff000000;
				t->color.ARGB >>= 16;
				t->color.ARGB |= ReadUnsignedByteMacro( in );
				t->color.ARGB <<= 8;
				t->color.ARGB |= ReadUnsignedByteMacro( in );
				t->color.ARGB <<= 8;
				t->color.ARGB |= ReadUnsignedByteMacro( in );
				
#ifdef ENABLE_T2KE_EDITING
				if ( edit_ColorSet ) {
					t->color.ARGB &= 0xff000000;
					t->color.ARGB >>= 16;
					t->color.ARGB |= edit_Red[t->glyph->contourCount];
					t->color.ARGB <<= 8;
					t->color.ARGB |= edit_Green[t->glyph->contourCount];
					t->color.ARGB <<= 8;
					t->color.ARGB |= edit_Blue[t->glyph->contourCount];
				} else {
					edit_Red[  t->glyph->contourCount] 	= (t->color.ARGB >> 16) & 0xff;
					edit_Green[ t->glyph->contourCount]	= (t->color.ARGB >>  8) & 0xff;
					edit_Blue[  t->glyph->contourCount]	= (t->color.ARGB >>  0) & 0xff;
				}
#endif /* ENABLE_T2KE_EDITING */

				break;
			case T2KE_SetCTYPE:
				if ( gNumStackValues > 0 ) {
					t->color.curveType = gStackValues[ --gNumStackValues ] >> 16;
				}
				break;
			case T2KE_SetPTYPE_CTR:
				if ( gNumStackValues > 0 ) {
					t->color.scaleType	= T2K_SCALE_BY_CONTOUR;
					t->color.paintType 	= (uint32)(gStackValues[ --gNumStackValues ] >> 16);
					t->color.paintType	= t->color.paintType  + subr2Bias;
				}
				break;
			case T2KE_SetPTYPE_EM:
				if ( gNumStackValues > 0 ) {
					t->color.scaleType	= T2K_SCALE_BY_EM;
					t->color.paintType 	= (uint32)(gStackValues[ --gNumStackValues ] >> 16);
					t->color.paintType	= t->color.paintType  + subr2Bias;
				}
				break;
				
			case T2KE_POP:
				LOG_CMD( "POP", gNumStackValues );
				if ( gNumStackValues > 0 ) {
					gNumStackValues--;
				}
				break;
			case T2KE_DUP:
				LOG_CMD( "DUP", gNumStackValues );
				if ( gNumStackValues < T2KE_MAX_STACK ) {
					gStackValues[ gNumStackValues + 0 ] = gStackValues[ gNumStackValues - 1 ];
					gNumStackValues++;
				}
				break;
			case T2KE_ROT:
				LOG_CMD( "ROT", gNumStackValues );
				{
					F16Dot16 a,b,c;
					
					a = gStackValues[ gNumStackValues - 3 ];
					b = gStackValues[ gNumStackValues - 2 ];
					c = gStackValues[ gNumStackValues - 1 ];
					
					gStackValues[ gNumStackValues - 3 ] = b;
					gStackValues[ gNumStackValues - 2 ] = c;
					gStackValues[ gNumStackValues - 1 ] = a;
				}
				break;
			case T2KE_SWAP:
				LOG_CMD( "SWAP", gNumStackValues );
				{
					F16Dot16 a;
					
					a	= gStackValues[ gNumStackValues - 2 ];
					gStackValues[ gNumStackValues - 2 ]	= gStackValues[ gNumStackValues - 1 ];
					gStackValues[ gNumStackValues - 1 ]	= a;
				}
				break;
				
				
				
			case T2KE_AREG:
				LOG_CMD( "Alloc Registers", gNumStackValues );
				/* STACK: N, value -> - */
				if ( gNumStackValues >= 1 ) {
					maxRegisters = (uint32)gStackValues[ --gNumStackValues ] >> 16;
					R = (int32 *)tsi_AllocMem( t->mem, maxRegisters * sizeof(int32) );
				}
				break;
				
			case T2KE_RREG:
				LOG_CMD( "Read Register", gNumStackValues );
				/* STACK: N -> R[N] */
				if ( gNumStackValues >= 1 ) {
					utmp32 = (uint32)gStackValues[ --gNumStackValues ] >> 16;
				 	if ( utmp32 < maxRegisters ) {
						gStackValues[ gNumStackValues++ ] = R[ utmp32 ];
					}
				}
				break;
			case T2KE_WREG:
				LOG_CMD( "Write Register", gNumStackValues );
				/* STACK: N, value -> - */
				if ( gNumStackValues >= 2 ) {
					v1  	= gStackValues[ --gNumStackValues ];
					utmp32  = (uint32)gStackValues[ --gNumStackValues ] >>16;
					if ( utmp32 < maxRegisters ) {
						R[ utmp32 ] = v1;
					}
				}
				break;
				
			case T2KE_CALL1:
			case T2KE_CALL2:
			case T2KE_CALL3:
				LOG_CMD( "Call numstackvalues=", gNumStackValues );
				assert( gNumStackValues >= 1 );
				gNumStackValues -= 1;
				{
					uint32 index = (uint32)(gStackValues[ gNumStackValues + 0 ] >> 16); /* topmost element */
					sfntClass *sfnt = (sfntClass *)(t->sfnt);
					uint32 offset = 0, length = 0;
					int loopAgain;
					assert( sfnt != NULL );
					
					if ( v1 == T2KE_CALL1 ) {
						sfnt_DirectoryEntry *dirEntry	= GetTableDirEntry_sfntClass( sfnt, tag_GlyphData );
						LOG_CMD( "T2KE_CALL1", index );
						index = index + subr1Bias;
						if ( dirEntry != NULL && index >= 0 && index < sfnt->maxp->numGlyphs  ) {
							offset = sfnt->loca->offsets[index];
							length = sfnt->loca->offsets[index+1] - offset;
							offset = offset + dirEntry->offset;
						}
					} else if ( v1 == T2KE_CALL2 ) {
						LOG_CMD( "T2KE_CALL2", index );
						index = index + subr2Bias;
						if ( index >= 0 && index < t->numFuncs2 ) {
							offset = t->funcs2[index];
							length = t->funcs2[index+1]-offset;
						}
					} else {
						LOG_CMD( "T2KE_CALL3", index );
						index = index + subr3Bias;
						if ( index >= 0 && index < numFuncs3 ) {
							offset = funcs3[index];
							length = funcs3[index+1]-offset;
						}
					}
					

					LOG_CMD("***callsubr number =  ", index);			
					LOG_CMD("***callsubr length = ", length);			
					LOG_CMD("***BEGIN CALL = ", index );	
					if ( length > 0 && nestingLevel < 10 ) {
						uint32 savepos 	= Tell_InputStream( in );
						/* Save state from registers. */
						t->x = x;	t->y = y;	t->gNumStackValues = gNumStackValues;
						
						do {
							Seek_InputStream( t->in, offset );
							/* Go do it! */
							assert( t->sfnt != NULL );
							loopAgain = ExecCode( t, t->in, length, nestingLevel+1 );
						} while ( loopAgain );
						/* Cache state in registers. */
						x = t->x;	y = t->y;	gNumStackValues = t->gNumStackValues;
						
						Seek_InputStream( t->in, savepos );
					}
					LOG_CMD("***END CALL = ", index );			

					assert( gNumStackValues >= 0 );
					assert( gNumStackValues <= T2KE_MAX_STACK );
				}
				/* Do not clear the stack */
				/* gNumStackValues = 0; */
				LOG_CMD( "End call numstackvalues=", gNumStackValues );
				break;
			case T2KE_FDEFS:
				{
					uint32 i;

					assert( gNumStackValues >= 1 );
					numFuncs3 	= gNumStackValues;
					if ( t->index == 0 && t->funcs2 != NULL ) {
						funcs3 = t->funcs2;
						assert( numFuncs3 == t->numFuncs2 );
					} else {
						funcs3 = (uint32 *)tsi_AllocMem( t->mem, sizeof( uint32 ) * (gNumStackValues+1) );
					}
					for ( i = 0; i < gNumStackValues; i++ ) {
						uint32 offset, length = (uint32)(gStackValues[ i ] >> 16);
						funcs3[i] = offset = Tell_InputStream( in );
						Seek_InputStream( in, offset + length );
					}
					/* One extra offset so that we can compute the length of the last segment */
					funcs3[i] = Tell_InputStream( in );
					if ( t->index == 0 ) {
						t->funcs2 		= funcs3;
						t->numFuncs2 	= numFuncs3;
					}
					gNumStackValues = 0;
				}
				break;

			case T2KE_ADD:
				LOG_CMD( "ADD", gNumStackValues );
				gNumStackValues--;
				gStackValues[gNumStackValues - 1 ] = gStackValues[gNumStackValues - 1] + gStackValues[gNumStackValues + 0];
				break;
			case T2KE_SUB:
				LOG_CMD( "SUB", gNumStackValues );
				gNumStackValues--;
				gStackValues[gNumStackValues - 1 ] = gStackValues[gNumStackValues - 1] - gStackValues[gNumStackValues + 0];
				break;
			case T2KE_MUL:
				LOG_CMD( "MUL", gNumStackValues );
				gNumStackValues--;
				gStackValues[gNumStackValues - 1 ] = util_FixMul(gStackValues[gNumStackValues - 1], gStackValues[gNumStackValues + 0] );
				break;
			case T2KE_DIV:
				LOG_CMD( "DIV", gNumStackValues );
				gNumStackValues--;
				gStackValues[gNumStackValues - 1 ] = util_FixDiv(gStackValues[gNumStackValues - 1], gStackValues[gNumStackValues + 0] );
				break;
			case T2KE_AND:
				LOG_CMD( "and", gNumStackValues );
				assert( gNumStackValues >= 2 );
				gNumStackValues--;
				gStackValues[ gNumStackValues - 1 ] = 	gStackValues[ gNumStackValues - 1 ] &&
														gStackValues[ gNumStackValues + 0 ] ? ONE16Dot16 : 0;
				break;
			case T2KE_OR:
				LOG_CMD( "or", gNumStackValues );
				assert( gNumStackValues >= 2 );
				gNumStackValues--;
				gStackValues[ gNumStackValues - 1 ] = 	gStackValues[ gNumStackValues - 1] ||
														gStackValues[ gNumStackValues + 0 ] ? ONE16Dot16 : 0;
				break;
			case T2KE_NOT:
				LOG_CMD( "not", gNumStackValues );
				assert( gNumStackValues >= 1 );
				gStackValues[ gNumStackValues - 1 ] =	gStackValues[ gNumStackValues - 1 ] == 0 ? ONE16Dot16 : 0;
				break;
			case T2KE_GT:
				LOG_CMD( ">", gNumStackValues );
				assert( gNumStackValues >= 2 );
				gNumStackValues--;
				gStackValues[ gNumStackValues - 1 ] = 	gStackValues[ gNumStackValues - 1] >
														gStackValues[ gNumStackValues + 0 ] ? ONE16Dot16 : 0;
			case T2KE_GTEQ:
				LOG_CMD( ">=", gNumStackValues );
				assert( gNumStackValues >= 2 );
				gNumStackValues--;
				gStackValues[ gNumStackValues - 1 ] = 	gStackValues[ gNumStackValues - 1 ] >=
														gStackValues[ gNumStackValues + 0 ] ? ONE16Dot16 : 0;
				break;
			case T2KE_EQ:
				LOG_CMD( "==", gNumStackValues );
				assert( gNumStackValues >= 2 );
				gNumStackValues--;
				gStackValues[ gNumStackValues - 1 ] = 	gStackValues[ gNumStackValues - 1 ] ==
														gStackValues[ gNumStackValues + 0 ] ? ONE16Dot16 : 0;
				break;
			case T2KE_NEQ:
				LOG_CMD( "!=", gNumStackValues );
				assert( gNumStackValues >= 2 );
				gNumStackValues--;
				gStackValues[ gNumStackValues - 1 ] = 	gStackValues[ gNumStackValues - 1 ] !=
														gStackValues[ gNumStackValues + 0 ] ? ONE16Dot16 : 0;
				break;
			case T2KE_LT:
				LOG_CMD( "<", gNumStackValues );
				assert( gNumStackValues >= 2 );
				gNumStackValues--;
				gStackValues[ gNumStackValues - 1 ] = 	gStackValues[ gNumStackValues - 1 ] <
														gStackValues[ gNumStackValues + 0 ] ? ONE16Dot16 : 0;
				break;
			case T2KE_LTEQ:
				LOG_CMD( "<=", gNumStackValues );
				assert( gNumStackValues >= 2 );
				gNumStackValues--;
				gStackValues[ gNumStackValues - 1 ] = 	gStackValues[ gNumStackValues - 1 ] <=
														gStackValues[ gNumStackValues + 0 ] ? ONE16Dot16 : 0;
				break;
			case T2KE_BOR:
				LOG_CMD( "BOR", gNumStackValues );
				assert( gNumStackValues >= 2 );
				gNumStackValues--;
				gStackValues[ gNumStackValues - 1 ] |= 	gStackValues[ gNumStackValues + 0 ];
				break;
			case T2KE_BAND:
				LOG_CMD( "BAND", gNumStackValues );
				assert( gNumStackValues >= 2 );
				gNumStackValues--;
				gStackValues[ gNumStackValues - 1 ] &= 	gStackValues[ gNumStackValues + 0 ];
				break;
			case T2KE_BSHIFT:
				LOG_CMD( "BSHIFT", gNumStackValues );
				assert( gNumStackValues >= 2 );
				gNumStackValues--;
				{
					int shift = gStackValues[ gNumStackValues + 0 ] >> 16;
					
					if ( shift >= 0 ) {
						gStackValues[ gNumStackValues - 1 ] = (int32)((uint32)gStackValues[ gNumStackValues - 1 ] >> shift);
					} else {
						gStackValues[ gNumStackValues - 1 ] = (int32)((uint32)gStackValues[ gNumStackValues - 1 ] << -shift);
					}
				}
				break;
			case T2KE_BNOT:
				LOG_CMD( "BNOT", gNumStackValues );
				assert( gNumStackValues >= 1 );
				gStackValues[ gNumStackValues - 1 ] = ~gStackValues[ gNumStackValues - 1 ];
				break;

			}
		} else {
			/* 64-255 */
			register F16Dot16 num = 0;
			
			if ( v1 == 64 ) {
				num = ReadUnsignedByteMacro( in );	/* 3 bytes 2 bytes 16.0 number */
				num <<= 8;
				num |= ReadUnsignedByteMacro( in );
				num <<= 16;
			} else if ( v1 == 65 ) {
				/* v1 == 255 */					 	/* 5 bytes: +-16.16 bit signed number  */
				num = ReadUnsignedByteMacro( in );
				num <<= 8;
				num |= ReadUnsignedByteMacro( in );
				num <<= 8;
				num |= ReadUnsignedByteMacro( in );
				num <<= 8;
				num |= ReadUnsignedByteMacro( in );
			} else if ( v1 < 66+8 ) {
				v2 = ReadUnsignedByteMacro( in );
				num = ((v1-66)*256) + v2 + 88;	/* 2 bytes: [88, 88 + 1792 + 255] */
				num <<= 16;
			} else if ( v1 < 66+8+8 ) {
				v2 = ReadUnsignedByteMacro( in );
				num = -((v1-74)*256) - v2 - 87;	/* 2 bytes: [-87, -87 - 1792 - 255 ] */
				num <<= 16;
			} else {
				/* 82-255 */
				/* >= 32 => A number */
				num = v1 - 168; 					/* 1 byte: [-86, +87] */
				num <<= 16;
			} 
			LOG_CMD( "PUSH", num>>16 );
			if ( gNumStackValues < T2KE_MAX_STACK ) {
				gStackValues[gNumStackValues++] = num;
			}
			LOG_CMD( "gNumStackValues:", gNumStackValues );
		}
	}
	/* Save state from registers. */
	t->x = x;	t->y = y;	t->gNumStackValues = gNumStackValues;
	if ( R != registerData ) tsi_DeAllocMem( t->mem, R );
	if ( t->index != 0 ) {
		tsi_DeAllocMem( t->mem, funcs3 );
	}
	return returnValue; /*****/
}





T2KEClass *tsi_NewT2KEClass( void *sfnt, InputStream *in, int32 fontNum )
{
	register T2KEClass *t = NULL;
	GlyphClass *glyph;
	uint16 aw, ah;
	

	assert( sfnt != NULL );
	assert( fontNum >= 0 );

	UNUSED( fontNum );
	
	t = (T2KEClass *)tsi_AllocMem( ((sfntClass *)sfnt)->mem, sizeof( T2KEClass ) );
	t->mem		= ((sfntClass *)sfnt)->mem;
	t->sfnt		= (sfntClass *)sfnt;
	t->in 		= in;
	
	t->numAxes = 0;
	
	t->properties[T2KE_PROP_HINTS_DISABLED] = 0;
	/* Cache the global functions */
	t->funcs2 = NULL; t->numFuncs2 = 0;
	glyph = tsi_T2KEGetGlyphByIndex( t, 0, &aw, &ah );
	Delete_GlyphClass( glyph );

	return t; /*****/
}


void tsi_DeleteT2KEClass( T2KEClass *t )
{
	if ( t != NULL ) {
		tsi_DeAllocMem( t->mem, (char *)t->funcs2 );
		tsi_DeAllocMem( t->mem, (char *)t );
	}
}


static FILE *fplog = NULL;



/* returns the stack pointer with A << 16, R << 16, G << 16, B << 16 */
F16Dot16 *tsi_T2KEGetARGB( void *T2KE, F16Dot16 x, F16Dot16 y, uint32 index )
{
	T2KEClass *t = (T2KEClass *)T2KE;
	register F16Dot16 *gStackValues = t->gStackValues;
	uint32 offset, length;
	

#ifdef TEST
	if ( 0 ) {
		uint32 alpha,R,G,B;
		assert( index == 1 );
		
		alpha = 255;
		R = G = B = 0;
		if ( x >= 0x7fff ) {
			if ( y >= 0x7fff ) {
				G = 255;
			} else {
				B = 255;
			}
		} else {
			if ( y >= 0x7fff ) {
				R = 255;
			} else {
				R = G = 255;
			}
		}
		gStackValues[0] = alpha << 16;
		gStackValues[1] = R<< 16;
		gStackValues[2] = G<< 16;
		gStackValues[3] = B<< 16;
	} else

#endif	

	{
		/* Set to default color descriptor state */
		t->color.ARGB 		= 0xff000000;
		t->color.curveType	= 2;
		t->color.paintType	= 0;
		t->color.scaleType  = T2K_SCALE_BY_EM;

		if ( index < t->numFuncs2 ) {
			gStackValues[0] = x;
			gStackValues[1] = y;
			offset = t->funcs2[index];
			length = t->funcs2[index+1]-offset;
			Seek_InputStream( t->in, offset );
			/* Init the Interpreter state */
			t->gNumStackValues = 2;
			t->x = 0;
			t->y = 0;
			t->glyph = NULL;
			assert( t->sfnt != NULL );
			ExecCode( t, t->in, length, 0 );
		}
	}
#ifdef TESTING
	if ( 1 ) {
		F16Dot16 t1, t2;
		
		t2 = t->currentCoordinate[0];
		t2 = ONE16Dot16/2;
		t1 = ONE16Dot16 - t2;
		
		gStackValues[1] = util_FixMul( gStackValues[1], t1 );
		gStackValues[2] = util_FixMul( gStackValues[2], t1 ) + util_FixMul( 128L << 16, t2 );
		gStackValues[3] = util_FixMul( gStackValues[3], t1 );
	
	}
#endif

	return gStackValues; /*****/
}

/*
 *
 */
GlyphClass *tsi_T2KEGetGlyphByIndex( T2KEClass *t, uint16 index, uint16 *aWidth, uint16 *aHeight )
{
	/* T2KEClass *t = (T2KEClass *)ptr; */
	GlyphClass *glyph = NULL;
	sfntClass *sfnt = (sfntClass*)(t->sfnt);
	uint16 ah;
	int16 tsb;
	
	t->glyph = New_EmptyGlyph( t->mem, 0, 0, 0, 0 );
	t->glyph->curveType = 2;
	/* Set to default color descriptor state */
	t->color.ARGB 		= 0xff000000;
	t->color.curveType	= 2;
	t->color.paintType	= 0;
	t->color.scaleType  = T2K_SCALE_BY_EM;
	/* Init the Interpreter state */
	t->gNumStackValues = 0;
	t->x = 0;
	t->y = 0;

	LOG_CMD( "tsi_T2KEGetGlyphByIndex", byteCount );
	if ( index >= 0 && index < GetNumGlyphs_sfntClass(sfnt) ) {
		sfnt_DirectoryEntry *dirEntry  = GetTableDirEntry_sfntClass( sfnt, tag_GlyphData );
		uint32 offset, length;
		
		t->index	= index;
		offset 		= sfnt->loca->offsets[index];
		length 		= sfnt->loca->offsets[index+1] - offset;
		offset 		= offset + dirEntry->offset;
		Seek_InputStream( t->in, offset );
		assert( t->sfnt != NULL );
		ExecCode( t, t->in, length, 0 );
		glyph = t->glyph;
	}
	if ( sfnt->vmtx != NULL ) {
		ah  = sfnt->vmtx->aw[index];
		tsb	= sfnt->vmtx->lsb[index];
	} else if ( sfnt->hhea != NULL ) {
		ah	= (uint16)(sfnt->hhea->Ascender - sfnt->hhea->Descender + sfnt->hhea->LineGap);
		tsb = (int16)(ah/10);
	} else {
		ah  = 0;
		tsb = 0;
	}
	*aHeight = ah;
	
	glyph->ooy[glyph->pointCount + 0] = 0;
	glyph->oox[glyph->pointCount + 0] = 0;
	
	*aWidth = sfnt->hmtx->aw[index];
	glyph->ooy[glyph->pointCount + 1] = 0;  /* (short)t->awy; */
	glyph->oox[glyph->pointCount + 1] = (short)*aWidth; /* (short)t->awx; */
	
#if SbPtCount >= 4
	{
		long xMid = (glyph->oox[glyph->pointCount + 0] + glyph->oox[glyph->pointCount + 1]) >> 1;
		int16 ymax, *ooy = glyph->ooy;
		int i, limit = glyph->pointCount;
		
		ymax = ooy[0];
		for ( i = 1; i < limit; i++ ) {
			if ( ooy[i] > ymax ) ymax = ooy[i];
		}
		
		ooy[glyph->pointCount + 2] 			= (short)(ymax + tsb);
		glyph->oox[glyph->pointCount + 2]	= (short)xMid;
		
		ooy[glyph->pointCount + 3]			= (short)(ooy[glyph->pointCount + 2] - ah);
		glyph->oox[glyph->pointCount + 3]	= (short)xMid;
	}
#else
tsb;ah;
#endif	
	
#ifdef ENABLE_T2KE_EDITING
	edit_ContourCount = glyph->contourCount;
#endif
	
	return glyph; /*****/
}




#endif /* ENABLE_T2KE */

