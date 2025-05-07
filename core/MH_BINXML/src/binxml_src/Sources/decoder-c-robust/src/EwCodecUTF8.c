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



/** EwDecoderCodec class implementation
 * @file   EwCodecUTF8.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwBuiltinCodecFactory.h"
#include "EwBuiltinCodecFactoryImpl.h"
#include "EwOSAL_memory.h"
#include "EwDecoderPayloadListener.h"
#include "EwBytecodeFunctionDecoderImpl.h"
#include "EwBitstreamImpl.h"

/*******************************************************************************
 * Implementation
 *******************************************************************************/

EwU8* readUTF8(EwBitstream *pBitstream, EwInt* errCode){
	EwU32 utflen = 0; 
	EwU32 i = 0;
	EwU32 plus = 0;
	*errCode = BS_OK;
	utflen=readIntVlc(pBitstream);

	if (utflen + 1 > pBitstream->iStringBufferSize){
		if (setStringBufferSize((EwBitstreamHandler*)pBitstream, utflen + 1) == BS_NOT_ENOUGH_MEMORY){ 
			/*can't allocate the memory block*/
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

void* decodeUTF8(EwBuiltinCodecFactoryHandler factory,
				 EwBuiltinCodecHandler hBuiltinCodec,
				 EwBitstream *pBitstream,
				 EwInt *datatype,
				 EwInt *warning,
				 EwInt *error)
{
	char *str = (EwChar*)readUTF8(pBitstream, error);

	*datatype = EW_STRING_UTF8;

	if (*error == BS_MEMORY_ALLOCATED){
		*warning = EW_WARNING_STRING_BUFFER_MEMORY_ALLOCATED;
		*error = EW_OK;
		return str;
	}


	if(*error != BS_OK)
		*error = 1;
	else
		*error = EW_OK;

	return str;
}
int releaseUTF8Codec(EwBuiltinCodecHandler handler){
	Ewfree(handler);
	return EW_OK;
}

EwBuiltinCodec *createUTF8Codec(){
	EwBuiltinCodec *new_codec = (EwBuiltinCodec*)Ewmalloc(sizeof(EwBuiltinCodec));

	if(!new_codec)
		return NULL;

	new_codec->init = 0;
	new_codec->decode = decodeUTF8;
	new_codec->release = releaseUTF8Codec;
	new_codec->reset = 0;

	new_codec->custom_data = 0;
		
	return new_codec;
}

