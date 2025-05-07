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


/**EwParse class implementation
 * @file   EwParse.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/

#include "EwDecoder.h"
#include "EwVirtualMachine.h"
#include "EwVMExtra.h"

#include "EwCodecFactoryImpl.h"

#include "EwParseParts.h"
/*******************************************************************************/
#include <stdlib.h>
/*******************************************************************************
 * Defines
 *******************************************************************************/
/*******************************************************************************
 * Statics & consts
 *******************************************************************************/
/*******************************************************************************
 * Implementation
 *******************************************************************************/
#define p ((EwDecoder*)handler)
EwInt EwParseAll(EwDecoderHandler handler) {
	if(!testSecurity(handler))
		return EW_IMPOSSIBLE_TO_PARSE;

	if(p->status == EW_NO_DATA) 
		return EW_IMPOSSIBLE_TO_PARSE;

	if(p->status == EW_READY){
		sendNewFUEvent(&p->codecFactory);

		if(decodeHeader(p) != EW_OK){ 
			p->status = EW_NO_DATA;
			return EW_PARSING_ERROR;
		}

		decodePath(p);

		if(p->currentFU.bSkip){
			p->status = EW_NO_DATA;
			return EW_SKIP_FU;
		}

		p->status = EW_PARSING;
	}

	if(!setjmp(p->mark)){
		while(p->op < OP_LAST && (p->status == EW_PARSING) ){
			executeOpcode(p);
			if(p->currentFU.bSkip){
				p->status = EW_NO_DATA;
				return EW_SKIP_FU;
			}
		}
	}
	else{
		p->status = EW_NO_DATA;
		return EW_PARSING_ERROR;
	}
	
	if(p->status == EW_PARSING){
		decodeEnd(p);
		p->status = EW_NO_DATA;
	}
	return EW_OK;
}
#undef p

EwInt EwDecoderPause(EwDecoderHandler handler){
	if(((EwDecoder*)handler)->status == EW_PARSING){
		((EwDecoder*)handler)->status = EW_PAUSE;
		return EW_OK;
	}
	else {
		return EW_INVALID_OPERATION;
	}

}

EwInt EwDecoderContinue(EwDecoderHandler handler){
	if(((EwDecoder*)handler)->status == EW_PAUSE){
		((EwDecoder*)handler)->status = EW_PARSING;
		return EwParseAll(handler);
	}
	else {
		return EW_INVALID_OPERATION;
	}
}
