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



/**EwDecoderStack class implementation
 * @file   EwDecoderStack.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/

#include "EwDecoderStack.h"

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
void push32(EwBytecodeFunctionDecoder *pBFDecoder, EwU32 value) {
	EwU32 *p;

	if(pBFDecoder->buffers.iStackDepth >= pBFDecoder->buffers.iStackSize)
		if(EwDecoderSetStackSize(pBFDecoder, 2 * pBFDecoder->buffers.iStackSize) == EW_NOT_ENOUGH_MEMORY){
			pBFDecoder->pPayloadListener->fatal(
				EW_FATAL_STACK_OVERFLOW,
				pBFDecoder->hDecoderHandler);
			longjmp(pBFDecoder->mark, EW_FATAL_STACK_OVERFLOW);
		}

	p=(EwU32 *)&pBFDecoder->buffers.pbyStack[pBFDecoder->buffers.iStackDepth];
	*p=value;

	pBFDecoder->buffers.iStackDepth+=4;
}
EwU32 pop32(EwBytecodeFunctionDecoder *pBFDecoder) {
	if(pBFDecoder->buffers.iStackDepth < 4){
		pBFDecoder->pPayloadListener->fatal(
			EW_FATAL_STACK_UNDERFLOW, pBFDecoder->hDecoderHandler);
		longjmp(pBFDecoder->mark, EW_FATAL_STACK_UNDERFLOW);
	}
	pBFDecoder->buffers.iStackDepth-=4;
	
	return *((EwU32 *)&pBFDecoder->buffers.pbyStack[pBFDecoder->buffers.iStackDepth]);
}


