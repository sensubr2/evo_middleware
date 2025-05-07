/*
 *					NOTICE
 *
 * This source code is protected by copyright laws,
 * international copyright, patents, trade secrets and other
 * intellectual property rights.
 *
 * Except otherwise specified in the relevant written license
 * agreement duly executed between you and EXPWAY S.A., EXPWAY
 * S.A. shall retain all right, title, interest, ownership and
 * intellectual property rights in and to this source code.
 *
 * Whatever the rights granted to you in the license agreement,
 * you shall not, in any case, modify or create derivative
 * works of this source code in whole or part.
 *
 * You shall be responsible to take any appropriate security
 * measures to avoid such unauthorized actions.
 *
 * The present notice shall not be removed from the present
 * file nor altered.
 *
 * (c) EXPWAY S.A. - 2005
 */


/** Bitstream
 * @file   EwBitstream.h
 *******************************************************************************/
#ifndef EWBITSTREAM_H
#define EWBITSTREAM_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"
 /*******************************************************************************
 * Defines
 *******************************************************************************/
/*temporaire emplacement des defs!*/
#define BS_OK							1
#define BS_NOT_ENOUGH_MEMORY			5
#define BS_INVALID_OPERATION			6
#define BS_MEMORY_ALLOCATED				10

#define DEFAULTPIECESIZE		4

/*******************************************************************************
 *******************************************************************************/
typedef struct _EwBitstream{
	EwU8 *bitstreamdata;
	EwU32 bitpos;
	EwU16 buffer16; 
	EwU8 *pStaticBuffer;
	EwU32 iStringBufferSize;
	EwU8* init;
}EwBitstream;
typedef EwBitstream* EwBitstreamHandler;

#ifdef  __cplusplus
extern "C" {
#endif

EwU32 getBitSkipPosition(EwBitstreamHandler handler);
void setBitPosition(EwBitstreamHandler handler, EwU32 nbits);
EwU32 getGlobalPositionInBits(EwBitstreamHandler handler);

EwU32 readByte(EwBitstreamHandler handler, EwU32 nbits);
EwU32 readOneBit(EwBitstreamHandler handler);

EwU32 readInt(EwBitstreamHandler handler, EwU32 nbits);
EwU32 readIntVlc(EwBitstreamHandler handler);
EwU32 readIntVlc8(EwBitstreamHandler handler, EwInt* pInt);
float readFloat(EwBitstreamHandler handler);
double readDoubleStandard(EwBitstreamHandler handler);
double readDoubleMixed(EwBitstreamHandler handler);

EwU8* readQName(EwBitstreamHandler handler, EwInt* errCode);
EwU8* readUTF(EwBitstreamHandler handler, EwInt* errCode);
EwInt setStringBufferSize(EwBitstreamHandler handler, EwU32 stringBufferSize);
EwU32 readInfiniteLong(EwBitstreamHandler handler, EwU32 piecesize);
void setDocumentBitstream(EwBitstreamHandler handler, EwU8 *szBitstreamData);
void initBitstream(EwBitstreamHandler handler, EwU32 iInitStringBufferSize);
void releaseBitstream(EwBitstreamHandler handler);
/** It is pointer to a function that implements the reading
 a double from the bitstream. The choice of the function is 
 made at run-time, but is complitely dependent of the platform.
 This choice is realized at initialisation of a decoder and is 
 shared by all decoder instances because we don't change platform
 at run-time.
 */
extern double (*readDouble)(EwBitstreamHandler handler);

#ifdef  __cplusplus
}
#endif
#endif
