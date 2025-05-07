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



/** Brief description of EwVMExtra.h
 * @file   EwVMExtra.h
 *******************************************************************************/
#ifndef EWVMEXTRA_H
#define EWVMEXTRA_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwDecoder.h"
/*******************************************************************************
 * Defines
 *******************************************************************************/
/* States */
#define SEQ 0		/* Sequential */
#define ELT 1		/* Epsilon-transition : trigger endElement when popping */
#define OCC 2		/* Loop (counter,pc) */
#define LIS 3		/* Loop (counter,type_id) */
#define ROOTSEQ 4	/* The first sequential	*/
#define OCC4 5		/* Loop (when PC is not correct in the sub stack)	 */

void	startPrefixMapping(EwDecoder* pDecoder);
void	endPrefixMapping(EwDecoder* pDecoder);

void	readNamespaceList(EwDecoder* pDecoder);
void	executeDefaultCodecFict(EwDecoder* pDecoder);
void	executeDefaultCodec(EwDecoder* pDecoder);
void	executeStrCodec(EwDecoder* pDecoder);
EwU32		ewlog2(EwU32 i);
void	intToStr(char* str, EwUInt val);
void	readCodingParameters(EwDecoder* pDecoder);
EwInt	findOffset(const EwU8* start, const EwU8* end, char* name, EwInt iNamespace);
void	push_context(EwDecoder *pDecoder);
void	pop_context(EwDecoder *pDecoder);
EwU32		getTypeNameOffset(EwDecoder* pDecoder, EwU32 type_id);

#endif

