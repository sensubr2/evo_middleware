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



/**EwFUDecoder class interface
 * @file   EwFUDecoder.h
 *******************************************************************************/
#ifndef EWFUDECODER_H
#define EWFUDECODER_H

/*******************************************************************************
 * Includes
 *******************************************************************************/

#include "EwCustomisationManager.h"
#include "EwOffsetResolver.h"
#include "EwBuiltinCodecFactory.h"
#include "EwBitstream.h"
#include "EwPBD.h"
#include "EwPathDecoder.h"
#include "EwOffsetResolverImpl.h"
#include "EwDecoderPayloadListener.h"
#include "EwVMExtra.h"

/*******************************************************************************/
/*******************************************************************************
 * Defines
 *******************************************************************************/

/*******************************************************************************
 * Statics & consts
 *******************************************************************************/
/*******************************************************************************
 * Implementation
 *******************************************************************************/
typedef void* EwFUDecoderHandler;

EwFUDecoderHandler EwFUDecoderCreate(EwPBD* pPBD,
											 EwPathDecoder *pPathDecoder,
											 EwBuiltinCodecFactoryHandler hFactoryHander,
											 EwBitstream *pBitstream,
											 EwOffsetResolver *pOffsetResolver,
											 EwDecoderPayloadListener *pPayloadListener,
											 EwDecoderHandler handler);

void releaseFUDecoder(EwFUDecoderHandler pContainerDecoder);

EwInt registerOpcode(EwFUDecoderHandler pFUDecoder, EwU32 item_id, EwInt (*execute)(EwBytecodeFunctionDecoderHandler pBFDecoder, void *data), void *data);
EwInt registerState(EwFUDecoderHandler pFUDecoder, EwU32 item_id, EwInt (*execute)(EwBytecodeFunctionDecoderHandler pBFDecoder, void *data), void *data);
EwU32 decodeFU(EwFUDecoderHandler hFUDecoder, EwBitstream *pBitstream, void *data, EwInt iStringRepoSize);
void setFUDecoderPayloadListener(EwFUDecoderHandler hFUDecoder, EwDecoderPayloadListener *pPL);

void stopFUDecoder(EwFUDecoderHandler hFUDecoder);
EwInt skipElement(EwFUDecoderHandler hFUDecoder, EwInt depth);

EwStatus getFUDecoderStatus(EwFUDecoderHandler hFUDecoder);
EwInt pauseFUDecoder(EwFUDecoderHandler hFUDecoder);
EwInt continueFUDecoder(EwFUDecoderHandler hFUDecoder);

#endif
