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


/** Global functions for PathDecoder implementation
 * @file   EwPathDecoder.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPathDecoder.h"
#include "EwOSAL_memory.h"

/*******************************************************************************
 * Implementation
 *******************************************************************************/

void releasePathDecoder(EwPathDecoder *pPathDecoder){
	pPathDecoder->release(pPathDecoder);
}

void resetPathDecoder(EwPathDecoder *pPathDecoder){
	pPathDecoder->reset(pPathDecoder);
}

EwU32 decodePath(EwPathDecoder *pPathDecoder, EwBitstream *pBitstream){
	return pPathDecoder->decodePath(pPathDecoder , pBitstream);
}

void setPathDecoderSchemaNumber(EwPathDecoder *pPathDecoder, EwU32 iNbOfSchemas){
	pPathDecoder->iNbShemas = iNbOfSchemas;
}

EwInt readSchemaID(EwPathDecoder *pPathDecoder, EwBitstream *pBitstream){
	return pPathDecoder->readSchemaID(pPathDecoder, pBitstream);
}

