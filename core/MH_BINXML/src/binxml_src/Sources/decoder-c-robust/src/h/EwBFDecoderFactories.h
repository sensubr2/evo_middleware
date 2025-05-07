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
#ifndef EWOPCODESFACTORY_H
#define EWOPCODESFACTORY_H
/*******************************************************************************
 * Includes
 *******************************************************************************/

#include "EwPrimitives.h"
#include "EwBytecodeFunctionDecoder.h"
/*******************************************************************************
 * Defines
 *******************************************************************************/
#define EW_ALREADY_REGISTERED -33
#define EW_FACTORY_SIZE 50
 /*******************************************************************************
 * Functions
 *******************************************************************************/

typedef struct _EwItemProcessor{
	EwInt (*execute)(EwBytecodeFunctionDecoderHandler pBFDecoder, void *data/*, void *olddecoder*/);
	void *data;
} EwItemProcessor;

typedef struct _EwSimpleFactory{
	EwU32				iArraySize;
	EwU32				iNbRegisteredItems;
	EwItemProcessor**	pAllItems;
}EwSimpleFactory;

EwSimpleFactory *createSimpleFactory(EwU32 arraysize);

void releaseSimpleFactory(EwSimpleFactory *pFactory);

EwItemProcessor *lookForRegisteredItem(EwSimpleFactory *pFactory, EwU32 item_id);

EwInt registerOpcodeInFactory(EwBytecodeFunctionDecoderHandler pBFDecoder, EwU32 item_id, EwInt (*execute)(EwBytecodeFunctionDecoderHandler pBFDecoder, void *data), void *data);

EwInt registerStateInFactory(EwBytecodeFunctionDecoderHandler pBFDecoder, EwU32 item_id, EwInt (*execute)(EwBytecodeFunctionDecoderHandler pBFDecoder, void *data), void *data);


#endif

