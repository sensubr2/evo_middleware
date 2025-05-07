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
#ifndef EWBITSTREAMIMPL_H
#define EWBITSTREAMIMPL_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"
#include "EwBitstream.h"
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
	EwU8* init;

	EwU8 *pStaticBuffer;
	EwU32 iStringBufferSize;

#ifdef __ROBUSTNESS__
	EwU8* pStart;
	EwU8* pEnd;
	EwU8 noMoreData;
	void*  pClientPL;
	void*  pEmptyListener;
	void (*onError)(struct _EwBitstream *, void *);
	void *onErrorArg;
#endif
}EwBitstream;

#ifdef  __cplusplus
extern "C" {
#endif


#ifdef __ROBUSTNESS__
	EwInt setBSErrorCallback(EwBitstream *pBitstream, void (*newErrorCallback)(EwBitstream *, void *), void *data);
#endif

EwU32 getBitSkipPosition(EwBitstreamHandler handler);
void setBitPosition(EwBitstreamHandler handler, EwU32 nbits);
EwU32 getGlobalPositionInBits(EwBitstreamHandler handler);


EwU32 readByte(EwBitstream *pBitstream, EwU32 nbits);
#define readOneBit(pBitstream) readByte(pBitstream, 1)

EwU32 readInt(EwBitstream *pBitstream, EwU32 nbits);
EwU32 readIntVlc(EwBitstream *pBitstream);
EwU32 readIntVlc8(EwBitstream *pBitstream, EwInt* pInt);
EwLong readLongVlc8(EwBitstream *pBitstream, EwInt* pSize);
float readFloat(EwBitstream *pBitstream);
double readDoubleStandard(EwBitstream *pBitstream);
double readDoubleMixed(EwBitstream *pBitstream);
EwU32 readZlibFlag(EwBitstream *pBitstream);
EwU8* readQName(EwBitstream *pBitstream, EwInt* errCode);
EwU8* readUTF(EwBitstream *pBitstream, EwInt* errCode);
EwU32 readInfiniteLong(EwBitstream *pBitstream, EwU32 piecesize);



EwInt setStringBufferSize(EwBitstreamHandler handler, EwU32 stringBufferSize);

extern double (*readDouble)(EwBitstream *pBitstream);

#ifdef  __cplusplus
}
#endif
#endif
