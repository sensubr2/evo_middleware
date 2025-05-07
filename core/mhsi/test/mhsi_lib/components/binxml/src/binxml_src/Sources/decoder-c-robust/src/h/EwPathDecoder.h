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

/** Path Decoder
 * @file   EwPathDecoder.h
 *******************************************************************************/
#ifndef EWPATHDECODER_H
#define EWPATHDECODER_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"
#include "EwBitstream.h"
#include "EwBitstreamImpl.h"
/*******************************************************************************
 * Defines
 *******************************************************************************/

/*******************************************************************************
 *******************************************************************************/
typedef struct _EwPathDecoder {

	EwU32 (*decodePath)(struct _EwPathDecoder *pPathDecoder, EwBitstream *pBitstream);
	void (*release)(struct _EwPathDecoder *pPathDecoder);
	void (*reset)(struct _EwPathDecoder *pPathDecoder);
	EwInt (*readSchemaID)(struct _EwPathDecoder *pPathdecoder, EwBitstream *pBitstream);

	void *custom_data;
	EwU32 iNbShemas;
	EwU8 iRootElementSchemaID;
} EwPathDecoder;


void setPathDecoderSchemaNumber(EwPathDecoder *pPathDecoder, EwU32 iNbOfSchemas);

EwInt readSchemaID(EwPathDecoder *pPathDecoder, EwBitstream *pBitstream);

void releasePathDecoder(EwPathDecoder *pPathDecoder);

void resetPathDecoder(EwPathDecoder *pPathDecoder);

EwU32 decodePath(EwPathDecoder *pPathDecoder, EwBitstream *pBitstream);

#endif

