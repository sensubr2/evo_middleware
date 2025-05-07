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


/** EwAnyOffsetResolver Implementation
 * @file   EwAnyOffsetResolver.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwDecoderInterface.h"
#include "EwCustomisationManagerImpl.h"
#include "EwBytecodeFunctionDecoder.h"
#include "EwAnyOffsetResolver.h"
#include "EwAnyOffsetResolverImpl.h"
#include "EwOSAL_memory.h"
#include "EwOSAL_string.h"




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



EwANYOffsetResolverHandler createANYOffsetResolver(EwBitstream *pBitstream, EwU8 byNumberOfPBDNamepace){
	EwANYOffsetResolver *pANYOffsetResolver = (EwANYOffsetResolver*)Ewmalloc(sizeof(EwANYOffsetResolver));
	if(!pANYOffsetResolver)
		return EW_NULL;

	pANYOffsetResolver->pBitstream = pBitstream;
	pANYOffsetResolver->byNumperOfPBDNamespace = byNumberOfPBDNamepace;
	pANYOffsetResolver->bixNSList = EW_NULL;
	pANYOffsetResolver->iNSCount = 0;
	
	return pANYOffsetResolver;
}

void releaseANYOffsetResolver(EwANYOffsetResolverHandler pANYOffsetResolver){
	if(((EwANYOffsetResolver*)pANYOffsetResolver)->bixNSList){
		Ewfree(((EwANYOffsetResolver*)pANYOffsetResolver)->bixNSList);
	}
	if(pANYOffsetResolver)
		Ewfree(pANYOffsetResolver);
}


void resetANYOffsetResolver(EwANYOffsetResolver *pANYOffsetResolver) {
	while(pANYOffsetResolver->iNSCount){
	    Ewfree(pANYOffsetResolver->bixNSList[--pANYOffsetResolver->iNSCount]);
	}

	pANYOffsetResolver->byNumperOfPBDNamespace = 0;
	pANYOffsetResolver->iNSCount = 0;
	if(pANYOffsetResolver->bixNSList){
		Ewfree(pANYOffsetResolver->bixNSList);
		pANYOffsetResolver->bixNSList = EW_NULL;
	}
}

EwInt readBIXNamespaceList(EwBytecodeFunctionDecoder* pBFDecoder, EwANYOffsetResolver* pANYOffsetResolver){
	EwNS* nw;
	EwNS* od;
	int i;

	od = NULL;
	if(pANYOffsetResolver->iNSCount){
		for(i=0;i<pANYOffsetResolver->iNSCount;i++)
			Ewfree(pANYOffsetResolver->bixNSList[i]);
		Ewfree(pANYOffsetResolver->bixNSList);
		pANYOffsetResolver->bixNSList = EW_NULL;
	}
	pANYOffsetResolver->iNSCount = 0;
#ifdef __ROBUSTNESS__
	while(readOneBit(pBFDecoder->pBitstream) && (pBFDecoder->pBitstream->noMoreData <= 4)){
#else
	while(readOneBit(pBFDecoder->pBitstream)){
#endif
		executeDefaultCodecFict(pBFDecoder);
		nw = (EwNS*)Ewmalloc(sizeof(EwNS));
		if(!nw)
			return EW_NOT_ENOUGH_MEMORY;

		nw->next = od;
		nw->szNS = (EwChar*)Ewmalloc(Ewstrlen((char*)pBFDecoder->pBitstream->pStaticBuffer) + 1);
		if(!nw->szNS)
			return EW_NOT_ENOUGH_MEMORY;

		od = nw;
		Ewstrcpy((char*)nw->szNS, (char*)pBFDecoder->pBitstream->pStaticBuffer);
		pANYOffsetResolver->iNSCount++;
	}
	if(pANYOffsetResolver->iNSCount){
		pANYOffsetResolver->bixNSList = (EwChar**)Ewmalloc(sizeof(EwChar*) * pANYOffsetResolver->iNSCount);
		if(!pANYOffsetResolver->bixNSList)
			return EW_NOT_ENOUGH_MEMORY;
	}

	/**/
	pBFDecoder->buffers.parameter2 = pANYOffsetResolver->iNSCount;
	while(pBFDecoder->buffers.parameter2){
		pANYOffsetResolver->bixNSList[--pBFDecoder->buffers.parameter2] = od->szNS;
		nw = od;
		od = od->next;
		Ewfree(nw);
		nw = 0;
	}
	return EW_OK;
}

EwChar*	EwDecoderGetANYLocalNameFromOffset(EwDecoderHandler hDecoderHandler){
	return (EwChar*)((EwDecoder*)hDecoderHandler)->pBitstream->pStaticBuffer + 1;
}

EwInt	EwDecoderGetANYNamespaceIndexFromOffset(EwDecoderHandler hDecoderHandler){
	return (EwInt)(((EwDecoder*)hDecoderHandler)->pBitstream->pStaticBuffer[0]);
}

EwInt	EwDecoderGetNbANYNamespace(EwDecoderHandler hDecoderHandler){

	if(!((EwDecoder*)hDecoderHandler)->pANYOffsetResolver)
		return 0;

	return ((EwANYOffsetResolver*)((EwDecoder*)hDecoderHandler)->pANYOffsetResolver)->iNSCount;

}

EwChar*	EwDecoderGetANYNamespaceNameFromIndex(EwDecoderHandler hDecoderHandler, EwInt iNamespace){
	if(((EwDecoder*)hDecoderHandler)->pANYOffsetResolver && (iNamespace - ((EwANYOffsetResolver*)((EwDecoder*)hDecoderHandler)->pANYOffsetResolver)->byNumperOfPBDNamespace) < ((EwANYOffsetResolver*)((EwDecoder*)hDecoderHandler)->pANYOffsetResolver)->iNSCount)
		return ((EwANYOffsetResolver*)((EwDecoder*)hDecoderHandler)->pANYOffsetResolver)->bixNSList[iNamespace - ((EwANYOffsetResolver*)((EwDecoder*)hDecoderHandler)->pANYOffsetResolver)->byNumperOfPBDNamespace];
	else
		return EW_NULL;
}
