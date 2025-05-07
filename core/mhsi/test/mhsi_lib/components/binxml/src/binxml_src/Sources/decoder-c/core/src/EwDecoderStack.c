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
/*
 Beware of byte alignement of some architecture like ARM !
 In these kind of architecture, only EwU32 values can be
 pushed or popped in a stack. because if mod(p,4)=0 then
 *p=*(p+1)=*(p+2)=*(p+3) !
*/
void push32(EwDecoder *pDecoder, EwU32 value) {
	EwU32 *p;

	if(pDecoder->buffers.iStackDepth >= pDecoder->buffers.iStackSize)
		if(EwDecoderSetStackSize(pDecoder, 2 * pDecoder->buffers.iStackSize) == EW_NOT_ENOUGH_MEMORY){
			pDecoder->init.pPayloadListener->fatal(
				EW_FATAL_STACK_OVERFLOW,
				pDecoder);
			longjmp(pDecoder->mark, EW_FATAL_STACK_OVERFLOW);
		}

	p=(EwU32 *)&pDecoder->buffers.pbyStack[pDecoder->buffers.iStackDepth];
	*p=value;

	pDecoder->buffers.iStackDepth+=4;
}
/* Beware of byte alignement of some architecture like ARM !
	See above. */
EwU32 pop32(EwDecoder *pDecoder) {
	EwU32 *p;
	if(pDecoder->buffers.iStackDepth < 4){
		pDecoder->init.pPayloadListener->fatal(
			EW_FATAL_STACK_UNDERFLOW, pDecoder);
		longjmp(pDecoder->mark, EW_FATAL_STACK_UNDERFLOW);
	}
	pDecoder->buffers.iStackDepth-=4;
	p=(EwU32 *)&pDecoder->buffers.pbyStack[pDecoder->buffers.iStackDepth];
	return *p;
}
