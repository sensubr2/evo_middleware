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
#ifndef EWANYOFFSETRESOLVER_H
#define EWANYOFFSETRESOLVER_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwBytecodeFunctionDecoder.h"
#include "EwOffsetResolverImpl.h"
#include "EwBitstream.h"
/*******************************************************************************
 * Defines
 *******************************************************************************/
typedef void* EwANYOffsetResolverHandler; 

/* This module provides the various function that will allow the OffsetResolver
   to manage the ANY case.

   If the ANY case shall not be implemented, then all those functions must be
   empty.

   The creation happen in the Customization Manager.
   The reading happen in the ContainerDecoder
   The resolution functions are to be used by the OffsetResolver.
*/


/** Constructor
 *
 * To be called in the CustomizationManager
 *
 * @param pBitstream - the bitstream object the newly created ANYOffsetResolver
 *                     will read from
 *
 * @param byNbNamespace - the number of namespace initialy in the PBD
 *                        (needed because the nemaspace resolution uses the
 *                        global index NS(pbd)+NS(bix)
 */
EwANYOffsetResolverHandler createANYOffsetResolver(EwBitstream *pBitstream, EwU8 byNbNamespace);

/** Destructor
 *
 * To be called in the CustomizationManager
 *
 * @param pANYOffsetResolver - the ANYOffsetResolver to be released
 */
void releaseANYOffsetResolver(EwANYOffsetResolverHandler pANYOffsetResolver);

#endif

