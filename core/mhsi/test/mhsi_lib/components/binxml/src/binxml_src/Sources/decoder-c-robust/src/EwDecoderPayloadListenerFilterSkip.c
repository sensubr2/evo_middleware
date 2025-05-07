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



/** EwDecoderPayloadListener (fileter) class implementation
 * @file   EwDecoderPayloadListenerFilterSkip.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwDecoderPayloadListenerFilterSkip.h"
#include "EwGlobal.h"
#include "EwPayloadListenerFilterImpl.h"
#include "EwFUDecoderImpl.h"
#include "EwOSAL_memory.h"
/*******************************************************************************/
/*******************************************************************************
 * Defines
 *******************************************************************************/
#define TARGET_PL ((EwPayloadListenerFilter*)((EwDecoder*)hDecoder)->pSkipFilter)->pTargetPayloadListener

/*******************************************************************************
 * Statics & consts
 *******************************************************************************/


/*******************************************************************************
 * Implementation
 *******************************************************************************/
void filtreSkipStartPayload(EwDecoderHandler hDecoder){
	#if CONFIG_FEATURE_SKIP == 1
	if(((EwFUDecoder*)((EwDecoder*)hDecoder)->pFUDecoder)->pBFDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
	#endif
		TARGET_PL->startPayload(hDecoder);
}
	
void filtreSkipEndPayload(EwDecoderHandler hDecoder){
	#if CONFIG_FEATURE_SKIP == 1
	if(((EwFUDecoder*)((EwDecoder*)hDecoder)->pFUDecoder)->pBFDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
	#endif
		TARGET_PL->endPayload(hDecoder);
}
	
void filtreSkipStartElement(EwInt expectedElementNameOffset, EwInt expectedSchemaTypeOffset, 
						EwInt substElementNameOffset, EwInt castSchemaTypeOffset,
						EwInt flags, EwDecoderHandler hDecoder){
	#if CONFIG_FEATURE_SKIP == 1
	if(((EwFUDecoder*)((EwDecoder*)hDecoder)->pFUDecoder)->pBFDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
	#endif
		TARGET_PL->startElement(expectedElementNameOffset,
			expectedSchemaTypeOffset, substElementNameOffset, castSchemaTypeOffset,
			flags, hDecoder);
}

void filtreSkipEndElement(EwDecoderHandler hDecoder){
	#if CONFIG_FEATURE_SKIP == 1
	if(((EwFUDecoder*)((EwDecoder*)hDecoder)->pFUDecoder)->pBFDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
	#endif
		TARGET_PL->endElement(hDecoder);
}
	
void filtreSkipNewAttribute(EwInt attributeNameOffset, EwInt schemaTypeOffset, EwDecoderHandler hDecoder){
	#if CONFIG_FEATURE_SKIP == 1
	if(((EwFUDecoder*)((EwDecoder*)hDecoder)->pFUDecoder)->pBFDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
	#endif
		TARGET_PL->newAttribute(attributeNameOffset,
			schemaTypeOffset, hDecoder);
}
	
void filtreSkipNewData(void* pData, EwNativeType eNativeType, EwDecoderHandler hDecoder){
	#if CONFIG_FEATURE_SKIP == 1
	if(((EwFUDecoder*)((EwDecoder*)hDecoder)->pFUDecoder)->pBFDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
	#endif
		TARGET_PL->newData(pData, eNativeType, hDecoder);
}
	
void filtreSkipStartList(EwInt nbItems, EwInt itemSchemaTypeOffset, EwDecoderHandler hDecoder){
	#if CONFIG_FEATURE_SKIP == 1
	if(((EwFUDecoder*)((EwDecoder*)hDecoder)->pFUDecoder)->pBFDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
	#endif
		TARGET_PL->startList(nbItems, itemSchemaTypeOffset, hDecoder);
}

void filtreSkipEndList(EwDecoderHandler hDecoder){
	#if CONFIG_FEATURE_SKIP == 1
	if(((EwFUDecoder*)((EwDecoder*)hDecoder)->pFUDecoder)->pBFDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
	#endif
		TARGET_PL->endList(hDecoder);
}

void filtreSkipFatal(EwInt errCode, EwDecoderHandler hDecoder){
	#if CONFIG_FEATURE_SKIP == 1
	if(((EwFUDecoder*)((EwDecoder*)hDecoder)->pFUDecoder)->pBFDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
	#endif
		TARGET_PL->fatal(errCode, hDecoder);
}
	
void filtreSkipWarning(EwInt errCode, EwDecoderHandler hDecoder){
	#if CONFIG_FEATURE_SKIP == 1
	if(((EwFUDecoder*)((EwDecoder*)hDecoder)->pFUDecoder)->pBFDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
	#endif
		TARGET_PL->warning(errCode, hDecoder);
}
	
void filtreSkipStartPrefixMapping(EwChar* prefix, EwInt iNamespace, EwDecoderHandler hDecoder){
	#if CONFIG_FEATURE_SKIP == 1
	if(((EwFUDecoder*)((EwDecoder*)hDecoder)->pFUDecoder)->pBFDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
	#endif
		TARGET_PL->startPrefixMapping(prefix, iNamespace, hDecoder);
}
	
void filtreSkipEndPrefixMapping(EwChar* prefix, EwDecoderHandler hDecoder){
	#if CONFIG_FEATURE_SKIP == 1
	if(((EwFUDecoder*)((EwDecoder*)hDecoder)->pFUDecoder)->pBFDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
	#endif
		TARGET_PL->endPrefixMapping(prefix, hDecoder);
}

EwDecoderPayloadListener *createSkipFilter(void **pSkipFilter){
	EwDecoderPayloadListener *pPL = (EwDecoderPayloadListener*)Ewmalloc(sizeof(EwDecoderPayloadListener));
	if(!pPL)
		return EW_NULL;

	*pSkipFilter = Ewmalloc(sizeof(EwPayloadListenerFilter));
	if(!*pSkipFilter)
		return EW_NULL;

	((EwPayloadListenerFilter*)*pSkipFilter)->pTargetPayloadListener = NULL;

	pPL->startPayload = filtreSkipStartPayload;
	pPL->endPayload = filtreSkipEndPayload;
	pPL->startElement = filtreSkipStartElement;
	pPL->endElement = filtreSkipEndElement;
	pPL->newAttribute = filtreSkipNewAttribute;
	pPL->newData = filtreSkipNewData;
	pPL->startList = filtreSkipStartList;
	pPL->endList = filtreSkipEndList;
	pPL->fatal = filtreSkipFatal;
	pPL->warning = filtreSkipWarning;
	pPL->startPrefixMapping = filtreSkipStartPrefixMapping;
	pPL->endPrefixMapping = filtreSkipEndPrefixMapping;

	return pPL;
}

void releaseSkipFilter(EwDecoderPayloadListener **pPL, void *pSkipFilter){
	if(pSkipFilter){
		Ewfree(pSkipFilter);
	}
	if(*pPL)
		Ewfree(*pPL);
	
	*pPL = EW_NULL;
}
