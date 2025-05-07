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



/**EwDecoderControl class implementation
 * @file   EwDecoderControl.c
 *******************************************************************************/
#ifndef EWCUSTOMISATIONMANAGERIMPL_H
#define EWCUSTOMISATIONMANAGERIMPL_H

/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"
#include "EwConfig.h"

#include "EwDecoderPayloadListener.h"
#include "EwPathDecoder.h"
#include "EwVMExtra.h"
#include "EwBuiltinCodecFactory.h"
#include "EwOffsetResolver.h"
#include "EwAnyOffsetResolver.h"
#include "EwPrefixMapper.h"
#include "EwCodecFactoryImpl.h"
#include "EwDecoderInit.h"
#include "EwFUDecoder.h"

/*******************************************************************************/


/*******************************************************************************
 * Defines
 *******************************************************************************/
typedef void* EwCompatibilityHandler;
typedef void* EwCodecFactoryHandler;

/*******************************************************************************
 * Statics & consts
 *******************************************************************************/
/*******************************************************************************
 * Implementation
 *******************************************************************************/

 


typedef struct _EwDecoder {

	EwBitstream *pBitstream;

	EwPathDecoder *pPathDecoder;
	EwPBD *pPBD;
	EwContainerHandler pContainerDecoder;
	EwFUDecoderHandler pFUDecoder;
	EwDecoderPayloadListener *pPayloadListener;
	EwCompatibilityHandler hFCHandler;
	void *pSkipFilter;
	EwDecoderPayloadListener *pSkipFilterPL;
	void *pFCFilter;
	EwDecoderPayloadListener *pFCFilterPL;
	void *pBSAXFilter;
	EwDecoderPayloadListener *pBSAXFilterPL;
	EwDecoderPayloadListener *pClientPayloadListener;

	EwBuiltinCodecFactoryHandler hBuiltinCodecFactoryHandler;
	EwDecoderInitHandler pDecoderInit;
	EwCodecFactory *pCodecFactory;

	EwOffsetResolver *pOffsetResolver;
	EwANYOffsetResolverHandler pANYOffsetResolver;
	EwPrefixMapper *pPrefixMapper;

	void *pUserData;

#ifdef __ROBUSTNESS__
	EwDecoderPayloadListener *pBackupPayloadListener;
#endif
} EwDecoder;

void setContainerDecoderNbNamespaces(EwContainerHandler hContainerHandler, EwInt iNbNS);
void setContainerDecoderZLib(EwContainerHandler hContainerHandler, EwBool bFlag);

EwContainerHandler EwContainerDecoderCreate(void);
void EwContainerDecoderRelease(EwContainerHandler hContainerDecoder);


#endif
