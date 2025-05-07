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



/**EwContextDVB class implementation
  * @file   EwContextDVB.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwContext.h"
#include "EwDecoderStack.h"
#include "EwBytecodeFunctionDecoder.h"
#include "EwBytecodeFunctionDecoderImpl.h"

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


void push_context(EwBytecodeFunctionDecoder *pDecoder) {
	switch(pDecoder->byMode) {
		case ROOTSEQ:
		case SEQ:
			push32(pDecoder, (EwU32)(pDecoder->pbyContext));
		break;
		case ELT:
			#if CONFIG_FEATURE_MIXED
			push32(pDecoder, (EwU32)pDecoder->buffers.mixed);
			#endif
		break;
		case OCC:
		case OCC4:
		case LIS:
			push32(pDecoder, (EwU32)pDecoder->pbyContext);
			push32(pDecoder, pDecoder->iCounter);
		break;
	};
	push32(pDecoder, pDecoder->byMode);
}

void pop_context(EwBytecodeFunctionDecoder *pDecoder) {
	pDecoder->byMode=(EwU8)pop32(pDecoder);

	switch(pDecoder->byMode) {
		case ELT:
		#if CONFIG_FEATURE_MIXED
		pDecoder->buffers.parameter1 = pop32(pDecoder);
		#endif
  		break;
		case OCC4:
			pDecoder->buffers.parameter1=(EwU32)pDecoder->pbyContext;
		case OCC:
		case LIS:
			pDecoder->iCounter=pop32(pDecoder);
		case ROOTSEQ:
		case SEQ:
			pDecoder->pbyContext=(EwU8 *)pop32(pDecoder);
		break;
		default:
		break;
	}
}
