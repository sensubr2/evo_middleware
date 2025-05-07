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



/** Brief description of EwDecoderInit.h
 * @file   EwDecoderInit.h
 *******************************************************************************/
#ifndef EWDECODERINIT_H
#define EWDECODERINIT_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwDecoderCodec.h"
#include "EwPBD.h"

 /*******************************************************************************
 * Defines
 *******************************************************************************/



/*******************************************************************************
 * Classes
 *******************************************************************************/
typedef void* EwDecoderInitHandler;
typedef void* EwBaseDecoderInitHandler;

EwBaseDecoderInitHandler getBaseDecoderInitHandler(EwDecoderInitHandler hBaseDecoderInit);

EwDecoderInitHandler loadDecoderInitFromBuffer(EwU8* buffer, EwInt iBufferSize, EwPBD* pPBD, EwInt (*getPBDSchemaID)(EwDecoderHandler, EwInt), EwDecoderHandler hDecoderHandler);
void releaseDecoderInit(EwDecoderInitHandler pDecoderInit);

EwU32 di_vlc8(EwU8* buffer, EwInt* pos, EwInt iSize, EwInt* errCode);
EwU32 di_byte(EwU8* buffer, EwInt* pos, EwInt iSize, EwInt* errCode);
EwU8* di_utf8(EwU8* buffer, EwInt* pos, EwInt iSize, EwInt *errCode);
EwU8* di_utf8NoZero(EwU8* buffer, EwInt* pos, EwU32* length, EwInt iSize, EwInt *errCode);

void setGetPBDSchemaIDFunctionForDI(EwDecoderInitHandler hDecoderInit, EwInt (*getPBDSchemaID)(EwDecoderHandler, EwInt), EwDecoderHandler hDecoder);
void processFragmentationMapping(EwDecoderInitHandler *hDI, EwPBD *pPBD);

#endif

