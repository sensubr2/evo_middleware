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



/** Prefix Mapping
 * @file   EwPrefixMapperImpl.h
 *******************************************************************************/
#ifndef EWPREFIXMAPPERIMLP_H
#define EWPREFIXMAPPERIMLP_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"
#include "EwConfig.h"
#include "EwBytecodeFunctionDecoderImpl.h"
#include "EwPrefixMapper.h"
/*******************************************************************************
 * Defines
 *******************************************************************************/

typedef struct _EwPool{
	EwChar		prefix[MAX_NAMESPACES][1 + 3 + 1];
}EwPool;

typedef struct _EwPoolDynamic{
    EwByte		bDeclared[MAX_NAMESPACES];
	EwChar*		szPrefix[MAX_NAMESPACES];
}EwPoolDynamic;

typedef struct _EwPrefixMapper {
	EwPool				pool;
	EwBool				bDynamicPrefixes;
#if CONFIG_DYNAMIC_PREFIXES == 1
	EwPoolDynamic		poolDynamic;
#endif
	EwU8				nbPrefixMappings;

	EwU8				byNbPBDNamespace;
	EwU8				byNbAdditionalNamespace;
} EwPrefixMapper;

void addNamespacesToPrefixMapper(EwPrefixMapper *pPrefixMapper, EwU8 byNbAdditionalNS);

EwInt readDynamicPrefixes(EwBytecodeFunctionDecoder* pBFDecoder, EwPrefixMapper* pPrefixMapper);

void initPrefixMapper(EwBytecodeFunctionDecoder *pBFDecoder, EwPrefixMapper *pPrefixMapper);

void startPrefixMapping(EwBytecodeFunctionDecoder *pBFDecoder, EwPrefixMapper *pPrefixMapper);

void endPrefixMapping(EwBytecodeFunctionDecoder *pBFDecoder, EwPrefixMapper *pPrefixMapper);

#endif

