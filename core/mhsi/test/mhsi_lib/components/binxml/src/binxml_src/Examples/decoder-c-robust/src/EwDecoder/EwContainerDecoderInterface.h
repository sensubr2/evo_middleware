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



/** Container Decoder Interface
 * @file   EwContainerDecoderInterface.h
 *******************************************************************************/
#ifndef EWCONTAINERDECODERINTERFACE_H
#define EWCONTAINERDECODERINTERFACE_H

/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"
#include "EwDecoderPayloadListener.h"
/*******************************************************************************/


/*******************************************************************************
 * Defines
 *******************************************************************************/

/*******************************************************************************
 * Statics & consts
 *******************************************************************************/

/*******************************************************************************
 * Implementation
 *******************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

/** Decode a container, which is mandatory before using any function to retrieve data from a container.
 *
 * @return	EW_INCOMPATIBLE_CONTAINER : if the container is not compatible \n
 *			EW_OK : if there was no error
 */
EwInt	EwDecoderDecodeContainer(EwDecoderHandler handler, EwByte *pContainer);

/** Retrieve the number of FragmentUnit(FU) in the container.
 * It should be 1.
 */
EwInt	EwDecoderGetNbFUs(EwDecoderHandler handler);

/** Retrieve the array of FragmentUnit(FU) in the container.
 * The array itself must be freed when it's no longer needed.
 */
EwByte**	EwDecoderGetFUs(EwDecoderHandler handler);

/** Retrieve the length of a FragmentUnit(FU) in the container.
 */
EwInt	EwDecoderGetFULength(EwDecoderHandler hDecoder, EwInt iIndex);

/** Retrieve the CompatibilityByte from the container.
 * It should always be 0x01 for now.
 */
EwByte	EwDecoderGetCompatibilityByte(EwDecoderHandler *hDecoderContainer);

/** Retrieve the Command information from the container.
 */ 
EwInt	EwDecoderGetCommand(EwDecoderHandler handler);

#ifdef __cplusplus
}
#endif


#endif
