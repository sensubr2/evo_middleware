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
 * @file   EwCodecsBinary.h
 *******************************************************************************/

#ifndef EWCODECSBINARY_H
#define EWCODECSBINARY_H

/*******************************************************************************
 * Includes
 *******************************************************************************/

#include "EwBuiltinCodecFactory.h"
#include "EwDecoderInterface.h"
#include "EwOSAL_memory.h"
#include "EwDecoderPayloadListener.h"
#include "EwBitstreamImpl.h"

/*******************************************************************************
 * Implementation
 *******************************************************************************/

EwInt initBASE64(EwBuiltinCodecHandler hBuiltinCodec);


void* default_decodeBASE64(EwBuiltinCodecFactoryHandler hFactory,
				  EwBuiltinCodecHandler handler,
				  EwBitstream *pBitstream,
				  EwInt *datatype,
				  EwInt *warning,
				  EwInt *error);

EwInt initHEX_BINARY(EwBuiltinCodecHandler hBuiltinCodec);
void* default_decodeHEX_BINARY(EwBuiltinCodecFactoryHandler hFactory,
				  EwBuiltinCodecHandler handler,
				  EwBitstream *pBitstream,
				  EwInt *datatype,
				  EwInt *warning,
				  EwInt *error);

#endif

