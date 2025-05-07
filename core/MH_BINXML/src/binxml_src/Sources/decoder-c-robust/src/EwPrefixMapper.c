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


/** EwPrefixMapper
 * @file   EwPrefixMapper.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwOSAL_string.h"
#include "EwOSAL_memory.h"
#include "EwOffsetResolver.h"
#include "EwOffsetResolverImpl.h"
#include "EwNamespaces.h"
#include "EwBytecodeFunctionDecoderImpl.h"
#include "EwPrefixMapperImpl.h"
#include "EwPBDImpl.h"
#include "EwCustomisationManagerImpl.h"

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

EwPrefixMapper *createPrefixMapper(EwU8 byNumberOfPBDNamespace){
	EwPrefixMapper *pPrefixMapper = (EwPrefixMapper*)Ewmalloc(sizeof(EwPrefixMapper));
#if CONFIG_DYNAMIC_PREFIXES == 1
	int i;
#endif

	if(!pPrefixMapper)
		return EW_NULL;

	pPrefixMapper->byNbPBDNamespace = byNumberOfPBDNamespace;
	pPrefixMapper->byNbAdditionalNamespace = 0;
	pPrefixMapper->nbPrefixMappings = 0;
	pPrefixMapper->bDynamicPrefixes = false;
#if CONFIG_DYNAMIC_PREFIXES == 1
    for(i = 0; i < MAX_NAMESPACES; i++){
	    pPrefixMapper->poolDynamic.szPrefix[i] = (char*)Ewmalloc(INITIAL_DYN_PREFIX_SIZE + 1);
		if(!pPrefixMapper->poolDynamic.szPrefix[i])
			return EW_NULL;
	    pPrefixMapper->poolDynamic.bDeclared[i] = false;
    }
#endif
	Ewstrcpy((char*)pPrefixMapper->pool.prefix[0], EW_EMPTY_PREFIX);

	return pPrefixMapper;
}

void releasePrefixMapper(EwPrefixMapper *pPrefixMapper){
#if CONFIG_DYNAMIC_PREFIXES == 1
	int i;
	for(i = 0; i < MAX_NAMESPACES; i++){
		if(pPrefixMapper->poolDynamic.szPrefix[i]){
			Ewfree(pPrefixMapper->poolDynamic.szPrefix[i]);
			pPrefixMapper->poolDynamic.szPrefix[i] = NULL;
		}
	}
#endif
	if(pPrefixMapper)
		Ewfree(pPrefixMapper);
}


void resetPrefixMapper(EwPrefixMapper *pPrefixMapper) {
	pPrefixMapper->byNbPBDNamespace = 0;
	pPrefixMapper->byNbAdditionalNamespace = 0;
	pPrefixMapper->nbPrefixMappings = 0;
	pPrefixMapper->bDynamicPrefixes = false;
}

void addNamespacesToPrefixMapper(EwPrefixMapper *pPrefixMapper, EwU8 byNbAdditionalNS){
	pPrefixMapper->byNbAdditionalNamespace += byNbAdditionalNS;
}


EwChar* EwDecoderGetPrefixFromNamespaceIndex(EwDecoderHandler hDecoder, EwInt iNamespace){
	if(!hDecoder || iNamespace < 0)
		return EW_NULL;

	#if CONFIG_DYNAMIC_PREFIXES == 1
		if(((EwDecoder*)hDecoder)->pPrefixMapper->bDynamicPrefixes && ((EwDecoder*)hDecoder)->pPrefixMapper->poolDynamic.bDeclared[iNamespace]){
			return (EwChar*)((EwDecoder*)hDecoder)->pPrefixMapper->poolDynamic.szPrefix[iNamespace];
		}

	#endif

	return (EwChar*)((EwDecoder*)hDecoder)->pPrefixMapper->pool.prefix[iNamespace];
}

void startPrefixMapping(EwBytecodeFunctionDecoder *pBFDecoder, EwPrefixMapper *pPrefixMapper){
	EwInt i;

	for(i = 1; i < pPrefixMapper->byNbPBDNamespace; i++)
		if(Ewstrcmp((char*)pPrefixMapper->pool.prefix[i], XML_PREFIX) != 0){
			#if CONFIG_DYNAMIC_PREFIXES == 1
				if(pPrefixMapper->bDynamicPrefixes && pPrefixMapper->poolDynamic.bDeclared[i]){
					pBFDecoder->pPayloadListener->startPrefixMapping(
						(EwChar*)pPrefixMapper->poolDynamic.szPrefix[i], i, pBFDecoder->hDecoderHandler);
				}
				else
			#endif
				pBFDecoder->pPayloadListener->startPrefixMapping(
					(EwChar*)pPrefixMapper->pool.prefix[i], i, pBFDecoder->hDecoderHandler);
		}

	for(i = pPrefixMapper->byNbPBDNamespace; 
		i < (pPrefixMapper->byNbAdditionalNamespace + pPrefixMapper->byNbPBDNamespace); i++)
			#if CONFIG_DYNAMIC_PREFIXES == 1
				if(pPrefixMapper->bDynamicPrefixes && pPrefixMapper->poolDynamic.bDeclared[i]){
					pBFDecoder->pPayloadListener->startPrefixMapping(
						(EwChar*)pPrefixMapper->poolDynamic.szPrefix[i], i, pBFDecoder->hDecoderHandler);
				}
				else
			#endif
				pBFDecoder->pPayloadListener->startPrefixMapping(
					(EwChar*)pPrefixMapper->pool.prefix[i], i, pBFDecoder->hDecoderHandler);

}
void endPrefixMapping(EwBytecodeFunctionDecoder* pBFDecoder, EwPrefixMapper *pPrefixMapper){
	EwInt i;

#if CONFIG_DYNAMIC_PREFIXES == 1
    for(i = 1; i < (pPrefixMapper->byNbAdditionalNamespace + pPrefixMapper->byNbPBDNamespace); i++)
		if(pPrefixMapper->poolDynamic.bDeclared[i])
			pBFDecoder->pPayloadListener->endPrefixMapping(
						(EwChar*)pPrefixMapper->poolDynamic.szPrefix[i], pBFDecoder->hDecoderHandler);
#endif                    
	for(i = 0; i < pPrefixMapper->byNbAdditionalNamespace; i++)
		pBFDecoder->pPayloadListener->endPrefixMapping(
						(EwChar*)pPrefixMapper->pool.prefix[i], pBFDecoder->hDecoderHandler);

	for(i = 1; i < pPrefixMapper->byNbPBDNamespace; i++)
		if(Ewstrcmp((char*)pPrefixMapper->pool.prefix[i], XML_PREFIX) != 0)
				pBFDecoder->pPayloadListener->endPrefixMapping(
						(EwChar*)pPrefixMapper->pool.prefix[i], pBFDecoder->hDecoderHandler);
}
void initPrefixMapper(EwBytecodeFunctionDecoder *pBFDecoder, EwPrefixMapper *pPrefixMapper){
	int i;

	pPrefixMapper->nbPrefixMappings = 0;
	pPrefixMapper->byNbAdditionalNamespace = 0;

	for(i = 1; i < pBFDecoder->pPBD->byNumberOfNamespace; i++){
		pBFDecoder->buffers.str = EwDecoderGetNamespaceNameFromIndex(pBFDecoder->hDecoderHandler, i);

		if(Ewstrcmp((char*)pBFDecoder->buffers.str, XML_NS) == 0){
			Ewstrcpy((char*)pPrefixMapper->pool.prefix[i], XML_PREFIX);
		}
		else{

		    pPrefixMapper->nbPrefixMappings++;

			Ewstrcpy((char*)pPrefixMapper->pool.prefix[i], PREFIX);
			intToStr((char*)pPrefixMapper->pool.prefix[i] + Ewstrlen((char*)pPrefixMapper->pool.prefix[i]), i);
		}
	}
	for(i = pBFDecoder->pPBD->byNumberOfNamespace; i < MAX_NAMESPACES;i++){
		Ewstrcpy((char*)pPrefixMapper->pool.prefix[i], PREFIX);
		intToStr((char*)pPrefixMapper->pool.prefix[i] + Ewstrlen((char*)pPrefixMapper->pool.prefix[i]), i);
	}
	pBFDecoder->pbyContext = 0;				 
	pBFDecoder->buffers.str = 0;
}

EwInt readDynamicPrefixes(EwBytecodeFunctionDecoder* pBFDecoder, EwPrefixMapper* pPrefixMapper){
#if CONFIG_DYNAMIC_PREFIXES == 1

	pPrefixMapper->nbPrefixMappings = 0;
	pPrefixMapper->bDynamicPrefixes = false;

	if(readOneBit(pBFDecoder->pBitstream)){
		pPrefixMapper->bDynamicPrefixes = true;
		for(pBFDecoder->buffers.parameter2 = 0; 
				pBFDecoder->buffers.parameter2 < (EwUInt)(pPrefixMapper->byNbAdditionalNamespace + pPrefixMapper->byNbPBDNamespace);
				pBFDecoder->buffers.parameter2++) {

			pPrefixMapper->poolDynamic.bDeclared[pBFDecoder->buffers.parameter2] = false;
			if(readOneBit(pBFDecoder->pBitstream)){
				pBFDecoder->buffers.str = executeUTF8(pBFDecoder);

				if(Ewstrlen((char*)pBFDecoder->buffers.str) > INITIAL_DYN_PREFIX_SIZE){
					Ewfree(pPrefixMapper->poolDynamic.szPrefix[pBFDecoder->buffers.parameter2]);
					pPrefixMapper->poolDynamic.szPrefix[pBFDecoder->buffers.parameter2] = (char*)Ewmalloc(Ewstrlen((char*)pBFDecoder->buffers.str) + 1);
					if(!pPrefixMapper->poolDynamic.szPrefix[pBFDecoder->buffers.parameter2]){
						return EW_NOT_ENOUGH_MEMORY;
					}
				}
				Ewstrcpy(pPrefixMapper->poolDynamic.szPrefix[pBFDecoder->buffers.parameter2], (char*)pBFDecoder->buffers.str);

				if(Ewstrcmp(pPrefixMapper->poolDynamic.szPrefix[pBFDecoder->buffers.parameter2], 
							pPrefixMapper->pool.prefix[pBFDecoder->buffers.parameter2])){
					pPrefixMapper->poolDynamic.bDeclared[pBFDecoder->buffers.parameter2] = true;
				}
			}
		}
	}
	if(pBFDecoder->pBitstream->bitpos > 0 && pBFDecoder->pBitstream->bitpos != 8){
		if(pBFDecoder->pBitstream->bitpos <= 7)	
			readByte(pBFDecoder->pBitstream, 8 - pBFDecoder->pBitstream->bitpos);
		else
			readByte(pBFDecoder->pBitstream, 16 - pBFDecoder->pBitstream->bitpos);
	}
#endif
	return EW_OK;
}
