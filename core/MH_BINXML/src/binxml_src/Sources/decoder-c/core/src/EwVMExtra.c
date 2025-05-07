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
#include "EwDecoderMemoryManagerImpl.h"
#include <string.h>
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
void startPrefixMapping(EwDecoder* pDecoder){
	EwInt i;
                /* PBD namespaces (generic prefixes)*/
	for(i = 1; i < pDecoder->pbd.byNumberOfNamespace; i++)
		if(strcmp((char*)pDecoder->pool.prefix[i], XML_PREFIX) != 0)
			pDecoder->init.pPayloadListener->startPrefixMapping(
				(EwChar*)pDecoder->pool.prefix[i], i, pDecoder);

	    		/* BIX namespaces (generic prefixes)*/
	for(i = pDecoder->pbd.byNumberOfNamespace; 
		i < (pDecoder->iNSCount + pDecoder->pbd.byNumberOfNamespace); i++)
			pDecoder->init.pPayloadListener->startPrefixMapping(
				(EwChar*)pDecoder->pool.prefix[i], i, pDecoder);
		        /* DYNAMIC prefixes */
	if(pDecoder->bDynamicPrefixes)
	   for(i = 1; i < (pDecoder->iNSCount + pDecoder->pbd.byNumberOfNamespace); i++)
			if(pDecoder->poolDynamic.bDeclared[i])
				pDecoder->init.pPayloadListener->startPrefixMapping(
					(EwChar*)pDecoder->poolDynamic.szPrefix[i], i, pDecoder);

}

void endPrefixMapping(EwDecoder* pDecoder){
	EwInt i;

		        /* DYNAMIC prefixes */
    for(i = 1; i < (pDecoder->iNSCount + pDecoder->pbd.byNumberOfNamespace); i++)
		if(pDecoder->poolDynamic.bDeclared[i])
			pDecoder->init.pPayloadListener->endPrefixMapping(
						(EwChar*)pDecoder->poolDynamic.szPrefix[i], pDecoder);
                    
	    		/* BIX namespaces (generic prefixes)*/
	for(i = 0; i < pDecoder->iNSCount; i++)
		pDecoder->init.pPayloadListener->endPrefixMapping(
						(EwChar*)pDecoder->pool.prefix[i], pDecoder);

                /* PBD namespaces (generic prefixes)*/
	for(i = 1; i < pDecoder->pbd.byNumberOfNamespace; i++)
		if(strcmp((char*)pDecoder->pool.prefix[i], XML_PREFIX) != 0)
				pDecoder->init.pPayloadListener->endPrefixMapping(
						(EwChar*)pDecoder->pool.prefix[i], pDecoder);
}


void readNamespaceList(EwDecoder* pDecoder){
	EwNS* nw;
	EwNS* od;

	od = 0;
	pDecoder->iNSCount = pDecoder->pbd.byNumberOfNamespace;
	while(readOneBit(&pDecoder->bitstream)){
		executeDefaultCodecFict(pDecoder);
				nw = (EwNS*)CUSTOM_MALLOC(sizeof(EwNS));
				nw->next = od;
				nw->szNS = (EwChar*)CUSTOM_MALLOC(strlen((char*)pDecoder->buffers.str) + 1);
				od = nw;
				strcpy((char*)nw->szNS, (char*)pDecoder->buffers.str);
				pDecoder->iNSCount++;
			}
			pDecoder->iNSCount -= pDecoder->pbd.byNumberOfNamespace;
			pDecoder->bixNSList = (EwChar**)CUSTOM_MALLOC(sizeof(EwChar*) * pDecoder->iNSCount);
			/**/
			pDecoder->buffers.parameter2 = pDecoder->iNSCount;
			while(pDecoder->buffers.parameter2){
				pDecoder->bixNSList[--pDecoder->buffers.parameter2] = od->szNS;
				nw = od;
				od = od->next;
				CUSTOM_FREE(nw);
				nw = 0;
			}
			/**/
			/* QSD Prefix Mapping list ka220503*/
            /* Reading the dynamic prefixes from the bitstream */
            pDecoder->bDynamicPrefixes = false;
			if(readOneBit(&pDecoder->bitstream)){
                pDecoder->bDynamicPrefixes = true;
				for(pDecoder->buffers.parameter2 = 0; 
                    pDecoder->buffers.parameter2 < (EwUInt)(pDecoder->iNSCount + pDecoder->pbd.byNumberOfNamespace);
                    pDecoder->buffers.parameter2++) {

                    pDecoder->poolDynamic.bDeclared[pDecoder->buffers.parameter2] = false;
					if(readOneBit(&pDecoder->bitstream)){
						executeDefaultCodecFict(pDecoder);
						if(strlen((char*)pDecoder->buffers.str) > INITIAL_DYN_PREFIX_SIZE){
							CUSTOM_FREE(pDecoder->poolDynamic.szPrefix[pDecoder->buffers.parameter2]);
							pDecoder->poolDynamic.szPrefix[pDecoder->buffers.parameter2] = (char*)CUSTOM_MALLOC(strlen((char*)pDecoder->buffers.str) + 1);
						}
						strcpy(pDecoder->poolDynamic.szPrefix[pDecoder->buffers.parameter2], (char*)pDecoder->buffers.str);/* TO do : faire un stockage à coté*/

                        if(strcmp(pDecoder->poolDynamic.szPrefix[pDecoder->buffers.parameter2], 
							pDecoder->pool.prefix[pDecoder->buffers.parameter2])){
		                        pDecoder->poolDynamic.bDeclared[pDecoder->buffers.parameter2] = true;
						}
					}
                }
			}
	/* padding bits */
	if(pDecoder->bitstream.bitpos > 0 && pDecoder->bitstream.bitpos != 8){
		if(pDecoder->bitstream.bitpos <= 7)	
			readByte(&pDecoder->bitstream, 8 - pDecoder->bitstream.bitpos);
		else
			readByte(&pDecoder->bitstream, 16 - pDecoder->bitstream.bitpos);
	}
}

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
		str[i] = 48 + (val%10);
		val = val/10;
		i--;
	}while(val);
}

void readCodingParameters(EwDecoder* pDecoder) {
	if (readOneBit(&pDecoder->bitstream)) {
		if (readOneBit(&pDecoder->bitstream)) {
			pDecoder->init.pPayloadListener->fatal(
			EW_FATAL_UNSUPPORTED_DECODING_MODE,
			pDecoder);
			longjmp(pDecoder->mark, EW_FATAL_UNSUPPORTED_DECODING_MODE);
		} else {
			pDecoder->pbd.byMandatorySkip=1;
			pDecoder->pbd.byAllowsSkip=1;
		}
	} else {
		if (readOneBit(&pDecoder->bitstream)) {
			pDecoder->pbd.byAllowsSkip=1;
			pDecoder->pbd.byMandatorySkip=0;
		} else {
			pDecoder->pbd.byAllowsSkip=0;
			pDecoder->pbd.byMandatorySkip=0;
		}
	}

	/* Skip not still supported*/
	#if CONFIG_FEATURE_SKIP_HARDWARE == 0
	if (pDecoder->pbd.byMandatorySkip || pDecoder->pbd.byAllowsSkip) {
		pDecoder->init.pPayloadListener->fatal(
			EW_FATAL_UNSUPPORTED_DECODING_MODE,
			pDecoder);
		longjmp(pDecoder->mark, EW_FATAL_UNSUPPORTED_DECODING_MODE);
	}
	#endif

	pDecoder->pbd.byAllowsPartialInstantiation = readOneBit(&pDecoder->bitstream);
	
	/* PartialInstantiation is not supported*/
	if (pDecoder->pbd.byAllowsPartialInstantiation){
		pDecoder->init.pPayloadListener->fatal(
			EW_FATAL_UNSUPPORTED_DECODING_MODE,
			pDecoder);
		longjmp(pDecoder->mark, EW_FATAL_UNSUPPORTED_DECODING_MODE);
	}

	pDecoder->pbd.byAllowsSubtyping = readOneBit(&pDecoder->bitstream);
	if(!pDecoder->pbd.byAllowsSubtyping){
		pDecoder->init.pPayloadListener->fatal(
			EW_FATAL_UNSUPPORTED_DECODING_MODE,
			pDecoder);
		longjmp(pDecoder->mark, EW_FATAL_UNSUPPORTED_DECODING_MODE);
	}
	readByte(&pDecoder->bitstream, 4);
}

void push_context(EwDecoder *pDecoder) {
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

void pop_context(EwDecoder *pDecoder) {
	pDecoder->byMode=pop32(pDecoder);

	switch(pDecoder->byMode) {
		case ELT:
		#if CONFIG_FEATURE_MIXED
		pDecoder->buffers.parameter1 = pop32(pDecoder); /* In ELT mode, parameter1 is the old mixed mode */
		#endif
  		break;
		case OCC4:
			pDecoder->buffers.parameter1=(EwU32)pDecoder->pbyContext;		/* No break after the case OCC4. */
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

EwU32 getTypeNameOffset(EwDecoder* pDecoder, EwU32 type_id){
	EwU32 offset = get(pDecoder->pbd.pbyTypeTypeNameOffsetMap + type_id * pDecoder->pbd.byTypeNameOffsetSize, pDecoder->pbd.byTypeNameOffsetSize);
	if(offset == 0) 
		return EW_ANONYMOUS_TYPE;
	return offset;
}

