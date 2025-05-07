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



/** Brief description of EwCodecFactoryImpl.h
 * @file   EwCodecFactoryImpl.h
 *******************************************************************************/
#ifndef EWCODECFACTORYIMPL_H
#define EWCODECFACTORYIMPL_H

/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwDecoder.h"
/*******************************************************************************
 * Defines
 *******************************************************************************/
#define UNKNOWN_CODEC_MAPPING				-1
#define INIT_BUFFER_CODEC_FACTORY_SIZE		10
/*******************************************************************************
 * Classes
 *******************************************************************************/
/*construction/destruction*/
EwBool initCodecFactory(EwCodecFactory* cf);
void releaseCodecFactory(EwCodecFactory* cf);
/*on new decoderinit*/
void onNewDecoderInit(EwDecoder* p);
/* access */
EwInt getCodecInstanceID(EwDecoder* p, EwInt iPBDTypeID);
EwDecInstance* getCodec(EwDecoder* p, EwInt iInstanceID);
/* Events generation helpers*/
void sendNewFUEvent(EwCodecFactory* cf);
void sendStartSkippableEvent(EwCodecFactory* cf);
void sendEndSkippableEvent(EwCodecFactory* cf);

#endif

