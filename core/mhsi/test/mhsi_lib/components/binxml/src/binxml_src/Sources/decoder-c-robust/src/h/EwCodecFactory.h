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



/** Brief description of EwCodecFactory.h
 * @file   EwCodecFactory.h
 *******************************************************************************/
#ifndef EWCODECFACTORY_H
#define EWCODECFACTORY_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwCustomisationManager.h"
#include "EwCustomisationManagerImpl.h"
#include "EwDecoderCodec.h"
#include "EwCodecFactoryImpl.h"
/*******************************************************************************
 * Defines
 *******************************************************************************/


/*******************************************************************************
 * Functions
 *******************************************************************************/


EwCodecFactory *createCodecFactory(EwDecoder *pDecoder);
EwU32 registerCodecFactoryOpcodes(EwDecoder *pDecoder);
void releaseCodecFactory(EwCodecFactory* cf);
void onNewDecoderInit(EwDecoder* p);

void setGetPBDSchemaIDFunction(EwCodecFactory *pCF, EwInt (*getPBDSchemaID)(EwDecoderHandler, EwInt));

EwInt getCodecInstanceID(EwDecoder* p, EwInt iPBDTypeID);
EwDecInstance* getCodec(EwDecoder* p, EwInt iInstanceID);

void sendNewFUEvent(EwCodecFactory* cf);
void sendStartSkippableEvent(EwCodecFactoryHandler hCodecFactory);
void sendEndSkippableEvent(EwCodecFactoryHandler hCodecFactory);

void sendResetCodecs(EwCodecFactory* cf);
void sendFlushCodecs(EwCodecFactory* cf);

void executeCodec(EwBytecodeFunctionDecoder *pBFD, EwDecInstance* instance);

#endif

