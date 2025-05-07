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



/** EwCodecsBinary class implementation
 * @file   EwCodecsBinary.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwDecoderInterface.h"
#include "EwBuiltinCodecFactory.h"
#include "EwBuiltinCodecFactoryImpl.h"
#include "EwOSAL_memory.h"
#include "EwDecoderPayloadListener.h"
#include "EwBytecodeFunctionDecoderImpl.h"
#include "EwBitstreamImpl.h"

/*******************************************************************************
 * Implementation
 *******************************************************************************/


static EwChar hexChars[16]={
	'0','1','2','3',
	'4','5','6','7',
	'8','9','A','B',
	'C','D','E','F'
};


EwUInt getHexBinaryStringLength(EwBinary* hexBinary){
	return hexBinary->length * 2;
}

void getHexBinaryAsString(EwBinary* hexBinary, EwChar* str){
	EwUInt	stri = 0;
	EwUInt	j = 0;
	while(stri < 2* hexBinary->length){
		str[stri++] = hexChars[((unsigned char)hexBinary->binaryBuffer[j])>> 4];
		str[stri++] = hexChars[((unsigned char)hexBinary->binaryBuffer[j]) & 0x0F];
		j++;
	}
	str[stri] = 0;
}

static EwChar base64Chars[64]={
'A','B','C','D','E','F','G','H',
'I','J','K','L','M','N','O','P',
'Q','R','S','T','U','V','W','X',
'Y','Z','a','b','c','d','e','f',
'g','h','i','j','k','l','m','n',
'o','p','q','r','s','t','u','v',
'w','x','y','z','0','1','2','3',
'4','5','6','7','8','9','+','/'
};

EwUInt getBase64StringLength(EwBinary* base64){
    EwUInt iNbPaddingChars;
    if(base64->length%3 == 0)
		iNbPaddingChars = 0;
    else
		iNbPaddingChars = 3 - (base64->length%3);
	return (base64->length * 8) / 6 + ((base64->length*8) % 6 ? 1:0) + iNbPaddingChars;
}
void getBase64AsString(EwBinary* base64, EwChar* str){
	EwUInt i = 0,j;
	EwByte bitpos = 0;
	EwUInt pos = 0;
	EwUInt strLength = getBase64StringLength(base64);
    EwUInt iNbPaddingChars;
    if(base64->length%3 == 0)
		iNbPaddingChars = 0;
    else
		iNbPaddingChars = 3 - (base64->length%3);
	for(i = 0; i < strLength - iNbPaddingChars;i++){
		switch(bitpos){
			case 0:
				j = ((EwUInt)base64->binaryBuffer[pos]) >> 2;
				bitpos = 6;
				break;
			case 2:
				j = (base64->binaryBuffer[pos] & 0x3F);
				pos++;
				bitpos = 0;
				break;
			case 4:
				j = (base64->binaryBuffer[pos] & 0x0F) << 2;
				pos++;
					j += ((EwUInt)base64->binaryBuffer[pos]) >> 6;
				bitpos = 2;
				break;
			case 6:
				j = (base64->binaryBuffer[pos] & 0x03) << 4;
				pos++;
					j += ((EwUInt)base64->binaryBuffer[pos]) >> 4;
				bitpos = 4;
				break;
		}
		str[i] = base64Chars[j];
	}
	for(i = 0; i < iNbPaddingChars; i++)
		str[strLength - iNbPaddingChars + i] = '=';
	str[strLength] = 0;
}

EwInt initHEX_BINARY(EwBuiltinCodecHandler hBuiltinCodec){
	if(((EwBuiltinCodec*)hBuiltinCodec)->custom_data==0){
		((EwBuiltinCodec*)hBuiltinCodec)->custom_data = Ewmalloc(sizeof(EwBinary));
		if(!((EwBuiltinCodec*)hBuiltinCodec)->custom_data)
			return EW_NOT_ENOUGH_MEMORY;
	}
	return EW_OK;}

void* default_decodeHEX_BINARY(EwBuiltinCodecFactoryHandler hFactory,
				  EwBuiltinCodecHandler handler,
				  EwBitstream *pBitstream,
				  EwInt *datatype,
				  EwInt *warning,
				  EwInt *error){
	EwBinary *binary = (EwBinary*)((EwBuiltinCodec*)handler)->custom_data;
	EwU32 plus = 0;
	EwU32 i;

	binary->length = readIntVlc(pBitstream);
	if (binary->length > pBitstream->iStringBufferSize){
		if (setStringBufferSize(pBitstream, binary->length) == BS_NOT_ENOUGH_MEMORY){ 
			plus = binary->length - pBitstream->iStringBufferSize;
			binary->length = pBitstream->iStringBufferSize;
			*warning = EW_WARNING_MEMORY_NOT_AVAILABLE;
		}
		else{
			*warning = EW_WARNING_STRING_BUFFER_MEMORY_ALLOCATED;
		}
	}

	binary->binaryBuffer = pBitstream->pStaticBuffer;

	for(i = 0; i < binary->length; i++)
		binary->binaryBuffer[i] = readByte(pBitstream, 8);
	for(i = 0; i < plus; i++)
		readByte(pBitstream, 8);
			
	*datatype = EW_HEX_BINARY;

	return binary;
}

EwInt initBASE64(EwBuiltinCodecHandler hBuiltinCodec){
	if(((EwBuiltinCodec*)hBuiltinCodec)->custom_data==0){
		((EwBuiltinCodec*)hBuiltinCodec)->custom_data = Ewmalloc(sizeof(EwBinary));
		if(!((EwBuiltinCodec*)hBuiltinCodec)->custom_data)
			return EW_NOT_ENOUGH_MEMORY;
	}
	return EW_OK;
}


void* default_decodeBASE64(EwBuiltinCodecFactoryHandler hFactory,
				  EwBuiltinCodecHandler handler,
				  EwBitstream *pBitstream,
				  EwInt *datatype,
				  EwInt *warning,
				  EwInt *error){
	EwBinary *binary = (EwBinary*)((EwBuiltinCodec*)handler)->custom_data;
	EwU32 plus = 0;
	EwU32 i, iNbPaddingChars, len, bitpos, j, bt;

	binary->length = readIntVlc(pBitstream);
	plus = 0;
	if(binary->length%3 == 0)
		iNbPaddingChars = 0;
	else
		iNbPaddingChars = 3 - (binary->length%3);

	if ((binary->length + iNbPaddingChars) > pBitstream->iStringBufferSize){
		if (setStringBufferSize(pBitstream, binary->length + iNbPaddingChars) == BS_NOT_ENOUGH_MEMORY){ 
			plus = binary->length - pBitstream->iStringBufferSize;
			binary->length = pBitstream->iStringBufferSize;
			*warning = EW_WARNING_MEMORY_NOT_AVAILABLE;
		}
		else{
			*warning = EW_WARNING_STRING_BUFFER_MEMORY_ALLOCATED;
		}
	}
	binary->binaryBuffer = pBitstream->pStaticBuffer;

	len = getBase64StringLength(binary) - iNbPaddingChars;

	bitpos = 0;
	j = 0;
	for(i = 0; i < len; i++){
		bt = readByte(pBitstream, 6);
		switch(bitpos){
		case 0:
			binary->binaryBuffer[j] = bt << 2;
			bitpos = 6;
			break;
		case 6:
			binary->binaryBuffer[j++] += bt >> 4;
				binary->binaryBuffer[j] = bt << 4;
			bitpos = 4;
			break;
		case 4:
			binary->binaryBuffer[j++] += bt >> 2;
				binary->binaryBuffer[j] = bt << 6;
			bitpos = 2;
			break;
		case 2:
			binary->binaryBuffer[j++] += bt;
			bitpos = 0;
			break;
		}
	}


	*datatype = EW_BASE64;

	return binary;
}

