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
 
#include <stdlib.h>

#include "EwBitstream.h"
#include "EwDecoderMemoryManagerImpl.h"


double (*readDouble)(EwBitstreamHandler handler);

void detectPlatform(void);

void setDocumentBitstream(EwBitstreamHandler handler, EwU8 *szBitstreamData) {
	handler->bitpos = 0;
	handler->bitstreamdata=szBitstreamData;
	handler->init = szBitstreamData;
	handler->buffer16=(*handler->bitstreamdata++)<<8;
	handler->bitpos=0;
}
void initBitstream(EwBitstreamHandler handler, EwU32 iInitStringBufferSize){
	handler->pStaticBuffer = (EwU8*)CUSTOM_MALLOC(iInitStringBufferSize);
	handler->iStringBufferSize = iInitStringBufferSize;

	handler->bitstreamdata = 0;
	handler->bitpos = 0;
	handler->buffer16 = 0; 

	detectPlatform();
}
void releaseBitstream(EwBitstreamHandler handler){
	CUSTOM_FREE(handler->pStaticBuffer);
	handler->iStringBufferSize = 0;
}

EwU32 readOneBit(EwBitstreamHandler handler) {
	return readByte(handler, 1);
}

EwU32 readByte(EwBitstreamHandler handler, EwU32 nbits) {
	EwU32 a = 0;
	
	if (nbits == 0) 
        return 0;

	if(handler->bitpos + nbits > 7){
		handler->buffer16|=(*handler->bitstreamdata++);
		a = (((EwU16)(handler->buffer16<<handler->bitpos))>>(16-nbits));
		handler->bitpos += nbits;
		handler->bitpos -= 8; 
		handler->buffer16 <<= 8;
	}
	else{
		a = (((EwU16)(handler->buffer16<<handler->bitpos))>>(16-nbits));
		handler->bitpos += nbits;
	}
	
	return a;
}

/*lit jusqu'a 32 bits*/
EwU32 readInt(EwBitstreamHandler handler, EwU32 nbits) {
		EwU32 piecenum      = nbits / 8;
		EwU32 result = 0;
		
		result = result | readByte(handler, nbits % 8);
		
		while (piecenum!=0){
			result = result << 8;
			result = result | (readByte(handler, 8) & 0xFF);
			piecenum --;
		}
		
		return result;
}

EwU32 readInfiniteLong(EwBitstreamHandler handler, EwU32 piecesize) {
	EwU32 quart=0;

	while(readOneBit(handler)) quart++;
	quart++;
	
	return readInt(handler, quart*piecesize);
}

EwU32 readIntVlc(EwBitstreamHandler handler) {
	return readInfiniteLong(handler, 4);
}
EwInt setStringBufferSize(EwBitstreamHandler handler,
						  EwU32 stringBufferSize){
	EwU8* plus = 0;
	EwU32 i = 0;
	if (stringBufferSize <= handler->iStringBufferSize)
		return BS_INVALID_OPERATION;
	plus = (EwU8*)CUSTOM_MALLOC(stringBufferSize);
	if (plus){
		while(i<handler->iStringBufferSize){plus[i] = handler->pStaticBuffer[i];i++;};
		CUSTOM_FREE(handler->pStaticBuffer);
		handler->pStaticBuffer = (EwU8*)plus;
		handler->iStringBufferSize = stringBufferSize;
		return BS_OK;
	}
	else
		return BS_NOT_ENOUGH_MEMORY;
}

EwU8* readQName(EwBitstreamHandler handler, EwInt* errCode){
	handler->pStaticBuffer[0] = readByte(handler, 8);
	handler->pStaticBuffer++;
	handler->iStringBufferSize--;
	readUTF(handler, errCode);
	handler->iStringBufferSize++;
	return --handler->pStaticBuffer;
}
/* Returns UTF-8 '\0' terminated string*/
EwU8* readUTF(EwBitstreamHandler handler, EwInt* errCode){
	EwU32 utflen = 0; 
	EwU32 i = 0;
	EwU32 plus = 0;
	*errCode = BS_OK;

	utflen=readIntVlc(handler);

	if (utflen + 1 > handler->iStringBufferSize){
		if (setStringBufferSize(handler, utflen + 1) == BS_NOT_ENOUGH_MEMORY){ 
			/*can't allocate the memory block*/
			plus = utflen - handler->iStringBufferSize + 1;
			utflen = handler->iStringBufferSize - 1;
			*errCode = BS_NOT_ENOUGH_MEMORY;
		}
		else{
			plus =0;
			*errCode = BS_MEMORY_ALLOCATED;
		}
	}

	for (i = 0; i < utflen; i++) 
		handler->pStaticBuffer[i] = (EwU8)readByte(handler, 8);

	handler->pStaticBuffer[i] = 0;

	for (i = 0; i < plus; i++) /* to pass through the lettres that were not loaded.*/
		readByte(handler, 8);

	return handler->pStaticBuffer;
}

/* The bitstream is big-endianess : first byte is the most important one.
   The decoding of the double can pose the problems at the several platforms
   in the case of the "mixed" endianess. In this case two words of 4 bytes
   have to be reversed(For example, Zaurus).
*/

double readDoubleStandard(EwBitstreamHandler handler) {
	union{
		double d;
		EwU32 a[2];
	}d;
	
	d.a[1]=readInt(handler, 32);
	d.a[0]=readInt(handler, 32);
	return d.d;
}

double readDoubleMixed(EwBitstreamHandler handler) {
	union{
		double d;
		EwU32 a[2];
	}d;
	
	d.a[0]=readInt(handler, 32);
	d.a[1]=readInt(handler, 32);	
	return d.d;
}

/* Big-Endian OK and Little Endian OK*/
float readFloat(EwBitstreamHandler handler) {
	union{
		float f;
		EwU32 a;
	}f;
	
	f.a=readInt(handler, 32);
	return f.f;
}

/* The bitstream is bigendianess.
 But the format of the stockage of the data is platform dependant.
 Here, we do run-time test to detect the endianess of the different
 types of the data.
 */
void detectPlatform(void){
	union{
		double d;
		EwU32 a[2];
	}d;
	/*Is the double has "mixed" endianess as, for example, Zaurus?*/
	if (!readDouble){/*The test is executed only one time.*/
		d.d = 1;
		if (d.a[0] == 0 && d.a[1] == 1072693248)
			readDouble = &readDoubleStandard;
		else
			readDouble = &readDoubleMixed;
	}
}

EwU32 readIntVlc8(EwBitstreamHandler handler, EwInt* pInt) {
	EwU32 result = 0;
	EwU32 flag = 0;
	*pInt = 0;
	do{
		flag = readByte(handler, 8);
		result = (result <<7 ) | (flag&127);
		(*pInt)++;
	}while(flag&128);
	return result;
}

EwU32 getBitSkipPosition(EwBitstreamHandler handler){
	EwU32 ttt = readIntVlc(handler);
	return ttt + (handler->bitstreamdata - handler->init) * 8 + handler->bitpos;
}
void setBitPosition(EwBitstreamHandler handler, EwU32 nbits){
	handler->bitstreamdata = handler->init + (EwInt)(nbits/8) - 1;
	handler->buffer16=(*handler->bitstreamdata++)<<8;
	handler->bitpos = nbits%8;
}

EwU32 getGlobalPositionInBits(EwBitstreamHandler handler){
	return (handler->bitstreamdata - handler->init) * 8 + handler->bitpos;
}

