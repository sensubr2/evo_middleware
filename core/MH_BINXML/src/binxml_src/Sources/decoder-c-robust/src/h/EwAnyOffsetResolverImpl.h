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



/** AnyOffsetResolver
 * @file   AnyOffsetResolver.h
 *******************************************************************************/
#ifndef EWANYOFFSETRESOLVERIMPL_H
#define EWANYOFFSETRESOLVERIMPL_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwBytecodeFunctionDecoderImpl.h"
#include "EwOffsetResolverImpl.h"
#include "EwAnyOffsetResolver.h"
/*******************************************************************************
 * Defines
 *******************************************************************************/

typedef struct _EwNS{
	EwChar*			szNS;
	struct _EwNS*	next;
}EwNS;


typedef struct _EwANYOffsetResolver {
	/* used for resolution */
	EwU8				byNumperOfPBDNamespace; /* Number of namespaces in the PBD */
	EwChar**			bixNSList;		/* Namespaces, declared in BIX */
	EwInt				iNSCount;		/* Number of namespaces of BIX */

	EwBitstream*		pBitstream;		/* Needed for ANY attributes */

} EwANYOffsetResolver;

/** Read the namespace defined in the BIX file.
 *
 * To be called in the ContainerDecoder, as it's part of the header.
 *
 * @param pBFDecoder - the BytecodeFunctionDecoder is here because of
 *                     its internal buffer and the executeUTF8 function
 *                     that need a BFDecoder.
 *
 *
 * @param pANYOffsetResolver - ...
 * @return EW_OK : no problem
 * @return EW_NOT_ENOUGH_MEMORY
 */

EwInt readBIXNamespaceList(EwBytecodeFunctionDecoder* pBFDecoder, EwANYOffsetResolver* pANYOffsetResolver);

/** Get the number of additional namespaces read in the BIX.
 *
 * @param hDecoderHandler - This *must* be a corect value, as no security tests
 *                          are made. It provides access to the ANYOffsetResolver. 
 *                          
 * @return - The number of namespaces that were read in the BIX
 */
EwInt	EwDecoderGetNbANYNamespace(EwDecoderHandler hDecoderHandler);

/** Get the index of the namespace of the last ANY-element encountered while decoding the bitstream.
 *
 * It is to be called from the OffsetResolver module.
 *
 * @param hDecoderHandler - This *must* be a corect value, as no security tests
 *                          are made. It provides access to Bitstream. 
 *
 * @return - The name of the last ANY-attribute encountered whilde decoding the bitstream.
 */
EwInt	EwDecoderGetANYNamespaceIndexFromOffset(EwDecoderHandler hDecoderHandler);

/** Get the name of an additional  namespace read in the BIX.
 *
 * It is to be called from the OffsetResolver module.
 *
 * @param hDecoderHandler - This *must* be a corect value, as no security tests
 *                          are made. It provides access to the ANYOffsetResolver. 
 *
 * @param iNamespace - the index of the namespace which name is requested.
 *                     It's based on the total number of namespaces, with PBD
 *                     namespaces coming first.So the index must be between
 *                     the total number of namespaces & the number of PBD namespaces.
 *
 * @return - The name of the namespace, or EW_NULL if not found
 */
EwChar*	EwDecoderGetANYNamespaceNameFromIndex(EwDecoderHandler hDecoderHandler, EwInt iNamespace);

/** Get the name of the last ANY-attribute encountered whilde decoding the bitstream.
 *
 * It is to be called from the OffsetResolver module.
 *
 * @param hDecoderHandler - This *must* be a corect value, as no security tests
 *                          are made. It provides access to Bitstream. 
 *
 * @return - The name of the last ANY-attribute encountered whilde decoding the bitstream.
 */
EwChar*	EwDecoderGetANYLocalNameFromOffset(EwDecoderHandler hDecoderHandler);
#endif

