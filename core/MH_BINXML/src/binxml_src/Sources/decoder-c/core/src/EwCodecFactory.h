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
#include "EwDecoderCodec.h"

/*******************************************************************************
 * Defines
 *******************************************************************************/
/*******************************************************************************
 * Functions
 *******************************************************************************/
typedef struct _EwDecMapping{
	EwInt iCodecInstanceID;
	/* 'First Father' and 'LastBaby' typeIds defines 
	 * the borders of applicabiltiy for this Codec Instance.
	 * This codec is applied to type_id that:
	 *	iFirstFatherTypeID <= type_id <= iLastBabyTypeID.
	 *	If It's not a heritable codec, IFirstFatherTypeID = iLastBabyTypeID;
	 */
	EwInt iFirstFatherTypeID;
	EwInt iLastBabyTypeID;
}EwDecMapping;

typedef struct _EwDecInstance{
	EwDecoderCodec*		codec;
	EwDecoderHandler	userData;
}EwDecInstance;

typedef struct _EwCodecFactory{
	/* client's codec implementation in order of codecs declaration in DecoderInit */
	EwInt				iNbCodecs;
	EwDecInstance*		apCodecs;		/* associated DecodeInit codecs*/
	EwInt				iNbMappings;
	EwDecMapping*		aMappings;

	EwInt				iAllCodecsBufferSize;
	EwInt				iNbAllCodecs;
	EwDecoderCodec**	apAllCodecs;	/* ALL registered codecs */

	EwInt				iFirstAnonymousTypeID;
	EwInt				iLastAnonymousTypeID;
	EwInt*				aCodecInstances;

	EwInt				iStrCodecInstanceID;
}EwCodecFactory;

#endif

