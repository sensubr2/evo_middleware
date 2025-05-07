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



/** Creation and registration of the required builtincodecs for the Classic
 * Edition ( = all basic types codecs, binary codecs, and UTF8 as dvb locator)
 * The ZLib codec is not registered here, as only the decoder init can tell
 * whether ZLib ot UTF8 must be used as string codec.
 * @file   EwClassicBuiltinCodecFactory.c
 *******************************************************************************/

/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwDecoderPayloadListener.h"

#include "EwBuiltinCodecFactory.h"
#include "EwBuiltinCodecFactoryImpl.h"
#include "EwCodecUTF8.h"
#include "EwOSAL_memory.h"


EwBuiltinCodec default_codecINT32 = {
	&initINT32,
	0,
	&defaultReleaseBuiltinCodec,
	&default_decodeINT32,
	0
};

EwBuiltinCodec default_codecINT_SIGN_VLC5 = {
	&initINT_SIGNED_VLC5,
	0,
	&defaultReleaseBuiltinCodec,
	&default_decodeINT_SIGNED_VLC5,
	0
};

EwBuiltinCodec default_codecDOUBLE = {
	&initDOUBLE,
	0,
	&defaultReleaseBuiltinCodec,
	&default_decodeDOUBLE,
	0
};

EwBuiltinCodec default_codecFLOAT = {
	&initFLOAT,
	0,
	&defaultReleaseBuiltinCodec,
	&default_decodeFLOAT,
	0
};

EwBuiltinCodec default_codecBOOLEAN = {
	&initBOOLEAN,
	0,
	&defaultReleaseBuiltinCodec,
	&default_decodeBOOLEAN,
	0
};

EwBuiltinCodec default_codecQNAME = {
	0,
	0,
	&defaultReleaseBuiltinCodec,
	&default_decodeQNAME,
	0
};

EwBuiltinCodecFactoryHandler createBuiltinCodecFactory(EwInt *errCode){
	EwBuiltinCodecFactory *pFactory = (EwBuiltinCodecFactory*)Ewmalloc(sizeof(EwBuiltinCodecFactory));
	int i;

	if(!pFactory){
		*errCode = EW_NOT_ENOUGH_MEMORY;
		return EW_NULL;
	}
	*errCode = 0;

	pFactory->pPayloadListener = 0;
	pFactory->user_data = 0;
	for(i=0;i<MAX_REGISTERED_BUILTIN_CODEC;i++)
		pFactory->registeredCodecFID[i] = NO_REGISTERED_CODEC;
	for(i=0;i<MAX_REGISTERED_BUILTIN_CODEC;i++)
		pFactory->registeredCodec[i] = 0;

	if(registerBuiltinCodec(pFactory, &default_codecINT32,	CODEC_INT32)!=0)
		return EW_NULL;
	if(registerBuiltinCodec(pFactory, &default_codecINT_SIGN_VLC5, CODEC_INT_SIGN_VLC5)!=0)
		return EW_NULL;
	if(registerBuiltinCodec(pFactory, &default_codecDOUBLE, CODEC_DOUBLE)!=0)
		return EW_NULL;
	if(registerBuiltinCodec(pFactory, &default_codecFLOAT, CODEC_FLOAT)!=0)
		return EW_NULL;
	if(registerBuiltinCodec(pFactory, &default_codecBOOLEAN, CODEC_BOOLEAN)!=0)
		return EW_NULL;
	if(registerBuiltinCodec(pFactory, &default_codecQNAME, CODEC_QNAME)!=0)
		return EW_NULL;
	if(registerBuiltinCodec(pFactory, &default_codecQNAME, CODEC_QNAME_FICTIONAL)!=0)
		return EW_NULL;

	pFactory->stringCodec = createUTF8Codec();
	pFactory->stringCodecType = EW_STRINGCODEC_UTF8;
	if(registerBuiltinCodec(pFactory, pFactory->stringCodec, CODEC_UTF8)!=0)
		return EW_NULL;
	if(registerBuiltinCodec(pFactory, pFactory->stringCodec, CODEC_UTF8_FICTIONAL)!=0)
		return EW_NULL;
	if(registerBuiltinCodec(pFactory, pFactory->stringCodec, CODEC_DVB_DATETIME)!=0)
		return EW_NULL;
	if(registerBuiltinCodec(pFactory, pFactory->stringCodec, CODEC_DVB_DURATION)!=0)
		return EW_NULL;
	if(registerBuiltinCodec(pFactory, pFactory->stringCodec, CODEC_DVB_LOCATOR)!=0)
		return EW_NULL;

	if(registerBuiltinCodec(pFactory, pFactory->stringCodec, CODEC_HEX_BINARY)!=0)
		return EW_NULL;
	if(registerBuiltinCodec(pFactory, pFactory->stringCodec, CODEC_BASE64)!=0)
		return EW_NULL;

	return pFactory;
}


