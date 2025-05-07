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


/** Bitstream
 * @file   EwBitstream.h
 *******************************************************************************/
#ifndef EWBITSTREAM_H
#define EWBITSTREAM_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"

 /*******************************************************************************
 * Defines
 *******************************************************************************/
/*temporaire emplacement des defs!*/
#define BS_OK							1
#define BS_NOT_ENOUGH_MEMORY			5
#define BS_INVALID_OPERATION			6
#define BS_MEMORY_ALLOCATED				10

#define DEFAULTPIECESIZE		4

/*******************************************************************************
 *******************************************************************************/

typedef void* EwBitstreamHandler;

#ifdef  __cplusplus
extern "C" {
#endif


EwBitstreamHandler createBitstream(EwU32 iInitStringBufferSize);

void releaseBitstream(EwBitstreamHandler handler);

void setDocumentBitstream(EwBitstreamHandler handler, EwU8 *szBitstreamData, EwInt iBitstreamSize);

#ifdef  __cplusplus
}
#endif
#endif
