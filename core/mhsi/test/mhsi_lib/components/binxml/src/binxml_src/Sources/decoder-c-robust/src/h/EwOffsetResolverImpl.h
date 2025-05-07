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



/** Offset Resolver
 * @file   EwOffsetResolverImpl.h
 *******************************************************************************/
#ifndef EWOFFSETRESOLVERIMPL_H
#define EWOFFSETRESOLVERIMPL_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"
#include "EwPBD.h"
#include "EwPrefixMapper.h"
#include "EwPrefixMapperImpl.h"
/*******************************************************************************
 * Defines
 *******************************************************************************/

typedef struct _EwOffsetResolver{
	EwU8 *pbyElementNameTable;
	EwU8 *pbyAttributeNameTable;
	EwU8 *pbyTypeNameTable;
	EwU8 *pbyConstantDataTable;
	EwU8 *pbyNamespaceNameTable;
	
	EwU8 *pbyNamespaceNamespaceNameOffsetMap;
	EwU8 byNamespaceNameOffsetSize;
	EwU8 byNumberOfNamespace;

} EwOffsetResolver;

#endif

