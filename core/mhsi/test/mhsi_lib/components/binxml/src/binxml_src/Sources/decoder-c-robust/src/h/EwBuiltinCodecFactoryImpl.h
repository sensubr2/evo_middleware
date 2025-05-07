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



/** Brief description of EwBuiltinCodecFactoryImpl.h
 * @file   EwBuiltinCodecFactoryImpl.h
 *******************************************************************************/
#ifndef EWBUILTINCODECFACTORYIMPL_H
#define EWBUILTINCODECFACTORYIMPL_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"
#include "EwBuiltinCodecFactory.h"
#include "EwDecoderPayloadListener.h"

/*******************************************************************************
 * Defines
 *******************************************************************************/

#define MAX_REGISTERED_BUILTIN_CODEC 30
#define INVALID_PAYLOADLISTENER			123456

#define NO_REGISTERED_CODEC				-1


typedef struct _EwBuiltinCodec{

	EwInt (*init)(EwBuiltinCodecHandler hBuiltinCodec);

	EwInt (*reset)(EwBuiltinCodecHandler hBuiltinCodec, void *reset_info);

	EwInt (*release)(EwBuiltinCodecHandler hBuiltinCodec);

	void* (*decode)(EwBuiltinCodecFactoryHandler factory, /* so that codec can call other codecs (e.g:QNAME) */
					EwBuiltinCodecHandler hBuiltinCodec,
					EwBitstream *pBitstream,
					EwInt *datatype,
					EwInt *warning,
					EwInt *error);

	void *custom_data;

} EwBuiltinCodec;

typedef struct _EwBuiltinCodecFactory{
	EwStringCodecID stringCodecType;
	EwBuiltinCodec *stringCodec;

	void *user_data;
	EwDecoderPayloadListener *pPayloadListener;

	EwInt registeredCodecFID[MAX_REGISTERED_BUILTIN_CODEC];
	EwBuiltinCodec *registeredCodec[MAX_REGISTERED_BUILTIN_CODEC];

} EwBuiltinCodecFactory;

int defaultReleaseBuiltinCodec(EwBuiltinCodecHandler codec);

int initINT32(EwBuiltinCodecHandler hBuiltinCodec);
void* default_decodeINT32(EwBuiltinCodecFactoryHandler factory, EwBuiltinCodecHandler handler,
						  EwBitstream *pBitstream,				EwInt *datatype,
						  EwInt *warning,						EwInt *error);
int initINT_SIGNED_VLC5(EwBuiltinCodecHandler hBuiltinCodec);
void* default_decodeINT_SIGNED_VLC5(EwBuiltinCodecFactoryHandler factory, EwBuiltinCodecHandler handler,
						  EwBitstream *pBitstream,				EwInt *datatype,
						  EwInt *warning,						EwInt *error);
int initDOUBLE(EwBuiltinCodecHandler hBuiltinCodec);
void* default_decodeDOUBLE(EwBuiltinCodecFactoryHandler factory, EwBuiltinCodecHandler handler,
						  EwBitstream *pBitstream,				EwInt *datatype,
						  EwInt *warning,						EwInt *error);
int initFLOAT(EwBuiltinCodecHandler hBuiltinCodec);
void* default_decodeFLOAT(EwBuiltinCodecFactoryHandler factory, EwBuiltinCodecHandler handler,
						  EwBitstream *pBitstream,				EwInt *datatype,
						  EwInt *warning,						EwInt *error);
int initBOOLEAN(EwBuiltinCodecHandler hBuiltinCodec);
void* default_decodeBOOLEAN(EwBuiltinCodecFactoryHandler factory, EwBuiltinCodecHandler handler,
						  EwBitstream *pBitstream,				EwInt *datatype,
						  EwInt *warning,						EwInt *error);
void* default_decodeQNAME(EwBuiltinCodecFactoryHandler factory, EwBuiltinCodecHandler handler,
						  EwBitstream *pBitstream,				EwInt *datatype,
						  EwInt *warning,						EwInt *error);
void* default_decodeDVB_CONTROLLED_TERM(EwBuiltinCodecFactoryHandler factory, EwBuiltinCodecHandler handler,
						  EwBitstream *pBitstream,				EwInt *datatype,
						  EwInt *warning,						EwInt *error);
int initHEX_BINARY(EwBuiltinCodecHandler hBuiltinCodec);
int initBASE64(EwBuiltinCodecHandler hBuiltinCodec);

#endif
