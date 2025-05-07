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
#include "EwBytecodeFunctionDecoder.h"
#include "EwOffsetResolverImpl.h"

/*******************************************************************************
 * Defines
 *******************************************************************************/

#define SEQ 0
#define ELT 1
#define OCC 2
#define LIS 3
#define ROOTSEQ 4
#define OCC4 5
#define BSAX_MODE 6

EwU32		ewlog2(EwU32 i);
void	intToStr(char* str, EwUInt val);
EwInt	readCodingParameters(EwBytecodeFunctionDecoder* pBFDecoder);

EwInt	getTypeNameOffset(EwPBD *pPBD,EwU32 type_id);

#endif

