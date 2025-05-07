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

 /*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwBitstream.h"
#include "EwBitstreamImpl.h"
#include "EwOSAL_memory.h"

#ifdef _DEBUG
#include <stdio.h>
#endif

/*******************************************************************************
 * Implementation
 *******************************************************************************/

double (*readDouble)(EwBitstream *pBitstream);

EwInt setBSErrorCallback(EwBitstream *pBitstream, void (*newErrorCallback)(EwBitstream *, void *), void *data){
	if(!pBitstream || !newErrorCallback)
		return BS_INVALID_OPERATION;

	pBitstream->onError = newErrorCallback;
	pBitstream->onErrorArg = data;

	return BS_OK;
}



void detectPlatform(void);
EwInt initBitstream(EwBitstream *pBitstream, EwU32 iInitStringBufferSize);

__inline EwU8 nextByte(EwBitstream *h){
	if((EwInt)h->pStart <= (EwInt)h->bitstreamdata && (EwInt)h->bitstreamdata < (EwInt)h->pEnd)
		return  *h->bitstreamdata++;
	else{
		h->noMoreData++;
		h->bitstreamdata++;

		if(h->noMoreData > 4){
			h->onError((EwBitstreamHandler)h, h->onErrorArg);
#ifdef _DEBUG
			printf(">>Trying to read out of the bitstream\n");
#endif
		}
		return 0x0;
	}
}



void setDocumentBitstream(EwBitstreamHandler handler, EwU8 *szBitstreamData, EwInt iBitstreamSize) {
	((EwBitstream*)handler)->bitpos = 0;
	((EwBitstream*)handler)->bitstreamdata=szBitstreamData;
	((EwBitstream*)handler)->init = szBitstreamData;
	((EwBitstream*)handler)->pStart = szBitstreamData;
	((EwBitstream*)handler)->pEnd = szBitstreamData + iBitstreamSize;
	((EwBitstream*)handler)->noMoreData = 0;
	((EwBitstream*)handler)->buffer16 = (EwU16)(nextByte((EwBitstream*)handler) << 8);
	((EwBitstream*)handler)->bitpos=0;
}

EwBitstreamHandler createBitstream(EwU32 iInitStringBufferSize){
	EwBitstream *handler = (EwBitstream*)Ewmalloc(sizeof(EwBitstream));

	if(!handler)
		return NULL;

	if(initBitstream(handler, iInitStringBufferSize)!=BS_OK)
		return NULL;

	if(handler->pStaticBuffer)
		return handler;


	return NULL;
}

EwInt initBitstream(EwBitstream *pBitstream, EwU32 iInitStringBufferSize){
	if(iInitStringBufferSize!=0){
		pBitstream->pStaticBuffer = (EwU8*)Ewmalloc(iInitStringBufferSize);
		if(!pBitstream->pStaticBuffer)
			return BS_NOT_ENOUGH_MEMORY;
	}
	pBitstream->iStringBufferSize = iInitStringBufferSize;
	pBitstream->bitstreamdata = 0;
	pBitstream->bitpos = 0;
	pBitstream->buffer16 = 0; 

	detectPlatform();

	return BS_OK;
}
void releaseBitstream(EwBitstreamHandler handler){
	if(handler){
		Ewfree(((EwBitstream*)handler)->pStaticBuffer);
		((EwBitstream*)handler)->iStringBufferSize = 0;
		Ewfree(handler);
	}
}

EwU32 readByte(EwBitstream *pBitstream, EwU32 nbits) {
	EwU32 a = 0;
	
	if (nbits == 0) 
        return 0;

	if(pBitstream->bitpos + nbits > 7){
		pBitstream->buffer16 |= nextByte(pBitstream);
		a = (((EwU16)(pBitstream->buffer16<<pBitstream->bitpos))>>(16-nbits));
		pBitstream->bitpos += nbits;
		pBitstream->bitpos -= 8; 
		pBitstream->buffer16 <<= 8;
	}
	else{
		a = (((EwU16)(pBitstream->buffer16<<pBitstream->bitpos))>>(16-nbits));
		pBitstream->bitpos += nbits;
	}
	return a;
}


EwU32 readInt(EwBitstream *pBitstream, EwU32 nbits) {
		EwU32 piecenum      = nbits >>3;
		EwU32 result = 0;
		
		result = result | readByte(pBitstream, nbits % 8);
		
		while (piecenum!=0){
			result = result << 8;
			result = result | (readByte(pBitstream, 8) & 0xFF);
			piecenum --;
		}
		
		return result;
}

EwU32 readInfiniteLong(EwBitstream *pBitstream, EwU32 piecesize) {
	EwU32 quart=0;

	while(readOneBit(pBitstream)) quart++;
	quart++;
	
	return readInt(pBitstream, quart*piecesize);
}

EwU32 readIntVlc(EwBitstream *pBitstream) {
	return readInfiniteLong(pBitstream, 4);
}
EwU8* readQName(EwBitstream *pBitstream, EwInt* errCode){
	pBitstream->pStaticBuffer[0] = (EwU8)readByte(pBitstream, 8);
	pBitstream->pStaticBuffer++;
	pBitstream->iStringBufferSize--;
	readUTF(pBitstream, errCode);
	pBitstream->iStringBufferSize++;
	return --pBitstream->pStaticBuffer;
}

EwU8* readUTF(EwBitstream *pBitstream, EwInt* errCode){
	EwU32 utflen = 0; 
	EwU32 i = 0;
	EwU32 plus = 0;
	*errCode = BS_OK;

	utflen=readIntVlc(pBitstream);

	if (utflen + 1 > pBitstream->iStringBufferSize){
		if (setStringBufferSize(pBitstream, utflen + 1) == BS_NOT_ENOUGH_MEMORY){ 
			plus = utflen - pBitstream->iStringBufferSize + 1;
			utflen = pBitstream->iStringBufferSize - 1;
			*errCode = BS_NOT_ENOUGH_MEMORY;
		}
		else{
			plus =0;
			*errCode = BS_MEMORY_ALLOCATED;
		}
	}

	for (i = 0; i < utflen; i++) 
		pBitstream->pStaticBuffer[i] = (EwU8)readByte(pBitstream, 8);

	pBitstream->pStaticBuffer[i] = 0;

	for (i = 0; i < plus; i++)
		readByte(pBitstream, 8);

	return pBitstream->pStaticBuffer;
}

double readDoubleStandard(EwBitstream *pBitstream) {
	union{
		double d;
		EwU32 a[2];
	}d;
	
	d.a[1]=readInt(pBitstream, 32);
	d.a[0]=readInt(pBitstream, 32);
	return d.d;
}

double readDoubleMixed(EwBitstream *pBitstream) {
	union{
		double d;
		EwU32 a[2];
	}d;
	
	d.a[0]=readInt(pBitstream, 32);
	d.a[1]=readInt(pBitstream, 32);	
	return d.d;
}

/* Big-Endian OK and Little Endian OK*/
float readFloat(EwBitstream *pBitstream) {
	union{
		float f;
		EwU32 a;
	}f;
	
	f.a=readInt(pBitstream, 32);
	return f.f;
}

EwLong readLongVlc8(EwBitstream *pBitstream, EwInt* pSize) {
	EwLong result = 0;
	EwLong flag = 0;
	*pSize = 0;
	do{
		flag = readByte(pBitstream, 8);
		result = (result <<7 ) | (flag&127);
		(*pSize)++;
	}while(flag&128);
	return result;
}

EwU32 readIntVlc8(EwBitstream *pBitstream, EwInt* pInt) {
	EwU32 result = 0;
	EwU32 flag = 0;
	*pInt = 0;
	do{
		flag = readByte(pBitstream, 8);
		result = (result <<7 ) | (flag&127);
		(*pInt)++;
	}while(flag&128);
	return result;
}
EwU32 readZlibFlag(EwBitstream *pBitstream){
	return readOneBit(pBitstream);	  
}

EwU32 getBitSkipPosition(EwBitstreamHandler handler){
	EwU32 ttt = readIntVlc(((EwBitstream*)handler));
	return ttt + (((EwBitstream*)handler)->bitstreamdata - ((EwBitstream*)handler)->init) * 8 + ((EwBitstream*)handler)->bitpos;
}
void setBitPosition(EwBitstreamHandler handler, EwU32 nbits){
	((EwBitstream*)handler)->bitstreamdata = ((EwBitstream*)handler)->init + (EwInt)(nbits/8) - 1;
	((EwBitstream*)handler)->buffer16 = (EwU16)(nextByte((EwBitstream*)handler)<<8);
	((EwBitstream*)handler)->bitpos = nbits%8;
	((EwBitstream*)handler)->noMoreData = 0;
}

EwU32 getGlobalPositionInBits(EwBitstreamHandler handler){
	return (((EwBitstream*)handler)->bitstreamdata - ((EwBitstream*)handler)->init) * 8 + ((EwBitstream*)handler)->bitpos;
}

EwInt setStringBufferSize(EwBitstreamHandler handler,
						  EwU32 stringBufferSize){
	EwU8* plus = 0;
	EwU32 i = 0;
	if (stringBufferSize <= ((EwBitstream*)handler)->iStringBufferSize)
		return BS_INVALID_OPERATION;
	plus = (EwU8*)Ewmalloc(stringBufferSize);
	if (plus){
		while(i<((EwBitstream*)handler)->iStringBufferSize){plus[i] = ((EwBitstream*)handler)->pStaticBuffer[i];i++;};
		Ewfree(((EwBitstream*)handler)->pStaticBuffer);
		((EwBitstream*)handler)->pStaticBuffer = (EwU8*)plus;
		((EwBitstream*)handler)->iStringBufferSize = stringBufferSize;
		return BS_OK;
	}
	else
		return BS_NOT_ENOUGH_MEMORY;
}

void detectPlatform(void){
	union{
		double d;
		EwU32 a[2];
	}d;
	if (!readDouble){/*The test is executed only one time.*/
		d.d = 1;
		if (d.a[0] == 0 && d.a[1] == 1072693248)
			readDouble = &readDoubleStandard;
		else
			readDouble = &readDoubleMixed;
	}
}
