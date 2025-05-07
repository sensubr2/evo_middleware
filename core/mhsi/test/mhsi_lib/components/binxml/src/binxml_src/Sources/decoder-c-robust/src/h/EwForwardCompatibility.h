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



/** Brief description of EwForwardCompatibility.h
 * @file   EwForwardCompatibility.h
 *******************************************************************************/
#ifndef EWFORWARDCOMPATIBILITY_H
#define EWFORWARDCOMPATIBILITY_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwDecoderPayloadListener.h"
#include "EwCustomisationManagerImpl.h"
#include "EwPrimitives.h"



/*******************************************************************************
 * Defines
 *******************************************************************************/
#define UNKNOWN_SCHEMA		-1
#define UNKNOWN_TYPE		-1

#define SCHEMA_ID_NOT_FOUND	-1

 
 /*******************************************************************************
 * Classes
 *******************************************************************************/

int registerForwardCompatibility(EwDecoder *pDecoder);

void releaseForwardCompatibility(EwDecoder *pDecoder);

EwBool setFCInitialSchemaID(EwDecoderHandler hDecoder, EwInt iSchemaID);
EwInt getPBDSchemaID(EwDecoderHandler p, EwInt iBixSchemaID);
EwInt setSendSkippableEvent(EwCompatibilityHandler hFC, void (*start)(void *), void (*end)(void *));
#endif

