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



/** Brief description of EwBuiltinCodecFactory.h
 * @file   EwBuiltinCodecFactory.h
 *******************************************************************************/
#ifndef EWBUILTINCODECFACTORY_H
#define EWBUILTINCODECFACTORY_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"
#include "EwDecoderPayloadListener.h"
#include "EwDecoderCodec.h"
#include "EwBitstreamImpl.h"
#include "EwDecoderPayloadListener.h"



/*******************************************************************************
 * Defines
 *******************************************************************************/
typedef void* EwBuiltinCodecFactoryHandler;
typedef void* EwBuiltinCodecHandler;

typedef enum _EwStringCodecID{
	EW_STRINGCODEC_UTF8,
	EW_STRINGCODEC_UTF16,
	EW_STRINGCODEC_ZLIB,
	EW_STRINGCODEC_DVB
} EwStringCodecID;	

#define CODEC_STRING				1
#define CODEC_UTF8					1
#define CODEC_ZLIB					1
#define CODEC_INT32 				2
#define CODEC_DOUBLE				3
#define CODEC_FLOAT					4
#define CODEC_BOOLEAN				5
#define CODEC_QNAME					6
#define CODEC_INT_SIGN_VLC5			7
#define CODEC_UTF8_FICTIONAL		90
#define CODEC_QNAME_FICTIONAL		91
#define CODEC_DVB_CONTROLLED_TERM	40
#define CODEC_DVB_DATETIME		    41
#define CODEC_DVB_DURATION		    42
#define CODEC_DVB_LOCATOR		    43
#define CODEC_DVB_STRING			1


#define CODEC_HEX_BINARY			50
#define CODEC_BASE64				51

#define CODEC_DICTIONARY_GENRE						121
#define CODEC_DICTIONARY_SERVICEIDREF				122
#define CODEC_RELATIVE_DATE							123
#define CODEC_DICTIONARY_CONTENTID					124
#define CODEC_DICTIONARY_SCHEDULEID					125
#define CODEC_DICTIONARY_PREVIEWDATAID				126
#define CODEC_DICTIONARY_ACCESSID					127
#define CODEC_DICTIONARY_INTERACTIVITYDATAID		128
#define CODEC_DICTIONARY_INTERACTIVITYMEDIAID		129


 /*******************************************************************************
 * Functions
 *******************************************************************************/

void *decodeBuiltinCodecSimple(EwBuiltinCodecFactoryHandler hFactoryHandler, EwBitstream *pBitstream, EwInt fid, EwInt *datatype, EwInt *warning, EwInt *error);

EwStringCodecID getStringCodecID(EwBuiltinCodecFactoryHandler hFactoryHandler);
void setStringCodecID(EwBuiltinCodecFactoryHandler hFactoryHandler, EwStringCodecID newID);

EwBuiltinCodecHandler getBuiltinCodec(EwBuiltinCodecFactoryHandler hFactoryHandler, EwInt fid);

EwInt resetBuiltinCodec(EwBuiltinCodecFactoryHandler hFactoryHandler, EwInt fid, void *reset_info);

EwInt resetBuiltinCodecs(EwBuiltinCodecFactoryHandler hFactoryHandler);

EwInt replaceBuiltinCodec(EwBuiltinCodecFactoryHandler hFactory, EwBuiltinCodecHandler hNewCodec, EwInt fid);

EwInt registerBuiltinCodec(EwBuiltinCodecFactoryHandler hFactoryHandler,
						   EwBuiltinCodecHandler hBuiltinCodec,
						   EwInt fid);

EwInt releaseBuiltinCodec(EwBuiltinCodecFactoryHandler hFactoryHandler, EwInt fid);

EwInt restoreDefaultBuiltinStringCodec(EwBuiltinCodecFactoryHandler hFactory);

EwBuiltinCodecFactoryHandler createBuiltinCodecFactory(EwInt *errCode);
void releaseBuiltinCodecFactory(EwBuiltinCodecFactoryHandler factory);

EwInt setBuiltinCodecFactoryPayloadListener(EwBuiltinCodecFactoryHandler hFactoryHandler, EwDecoderPayloadListener *pPL);
EwInt setBuiltinCodecFactoryUserData(EwBuiltinCodecFactoryHandler hFactoryHandler, void *user_data);

EwInt decodeBuiltinCodec(EwBuiltinCodecFactoryHandler hFactoryHandler, EwBitstream *pBitstream, EwInt fid);

#endif
