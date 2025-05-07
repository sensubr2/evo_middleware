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



/**EwVMExtra class implementation
 * @file   EwVMExtra.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwVMExtra.h"
#include "EwNamespaces.h"
#include "EwDecoderStack.h"
#include "EwVMTools.h"
#include "EwBytecodeFunctionDecoder.h"
//#include "EwContainerDecoder.h"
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

EwU32 ewlog2(EwU32 i) {
	EwU32 nbits=0;
	if(i==0)
		return 0;
	i--;
	while (i>0) { i=i/2; nbits++;}
	return nbits;
}

void intToStr(char* str, EwUInt val){
	EwUInt temp = val;
	EwInt i = -1;
	do{temp = temp/10; i++;}while(temp);
	str[i + 1] = 0;
	do{
		str[i] = (char)(48 + (val%10));
		val = val/10;
		i--;
	}while(val);
}

EwInt readCodingParameters(EwBytecodeFunctionDecoder* pBFDecoder) {
	if (readOneBit(pBFDecoder->pBitstream)) {
		if (readOneBit(pBFDecoder->pBitstream)) {
			pBFDecoder->pPayloadListener->fatal(
			EW_FATAL_UNSUPPORTED_DECODING_MODE,
			pBFDecoder->hDecoderHandler);
			longjmp(pBFDecoder->mark, EW_FATAL_UNSUPPORTED_DECODING_MODE);
		} else {
			pBFDecoder->pPBD->byMandatorySkip=1;
			pBFDecoder->pPBD->byAllowsSkip=1;
		}
	} else {
		if (readOneBit(pBFDecoder->pBitstream)) {
			pBFDecoder->pPBD->byAllowsSkip=1;
			pBFDecoder->pPBD->byMandatorySkip=0;
		} else {
			pBFDecoder->pPBD->byAllowsSkip=0;
			pBFDecoder->pPBD->byMandatorySkip=0;
		}
	}

	#if CONFIG_FEATURE_SKIP_HARDWARE == 0
	if (pBFDecoder->pPBD->byMandatorySkip || pBFDecoder->pPBD->byAllowsSkip) {
		pBFDecoder->pPayloadListener->fatal(
			EW_FATAL_UNSUPPORTED_DECODING_MODE,
			pBFDecoder->hDecoderHandler);
		return EW_FATAL_UNSUPPORTED_DECODING_MODE;
	}
	#endif

	pBFDecoder->pPBD->byAllowsPartialInstantiation = (EwU8)readOneBit(pBFDecoder->pBitstream);
	
	pBFDecoder->pPBD->byAllowsSubtyping = (EwU8)readOneBit(pBFDecoder->pBitstream);
	readByte(pBFDecoder->pBitstream, 4);

	return EW_OK;
}


EwInt getTypeNameOffset(EwPBD* pbd, EwU32 type_id){
	EwU32 offset = get(pbd, pbd->pbyTypeTypeNameOffsetMap + type_id * pbd->byTypeNameOffsetSize, pbd->byTypeNameOffsetSize);

#ifdef __ROBUSTNESS__
	if(pbd->iNbPBDErrors > 0)
		return 0;
#endif

	if(offset == 0) 
		return EW_ANONYMOUS_TYPE;

	return offset;
}
