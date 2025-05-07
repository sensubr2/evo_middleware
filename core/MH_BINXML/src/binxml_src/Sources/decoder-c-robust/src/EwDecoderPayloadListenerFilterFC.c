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
#include "EwForwardCompatibilityImpl.h"
#include "EwDecoderPayloadListenerFilterFC.h"
#include "EwPayloadListenerFilterImpl.h"
#include "EwOSAL_memory.h"


/*******************************************************************************/
/*******************************************************************************
 * Defines
 *******************************************************************************/
#define TARGET_PL ((EwPayloadListenerFilter*)((EwDecoder*)hDecoder)->pFCFilter)->pTargetPayloadListener
#define FC_FILTER ((EwPayloadListenerFilter*)((EwDecoder*)hDecoder)->pFCFilter)
#define FC_DATA ((EwCompatibilityBlock*)((EwPayloadListenerFilter*)((EwDecoder*)hDecoder)->pFCFilter)->pFilterData)
/*******************************************************************************
 * Statics & consts
 *******************************************************************************/


/*******************************************************************************
 * Implementation
 *******************************************************************************/
void filtreFCStartPayload(EwDecoderHandler hDecoder){
	TARGET_PL->startPayload(hDecoder);
}
	
void filtreFCEndPayload(EwDecoderHandler hDecoder){
	TARGET_PL->endPayload(hDecoder);
}
	
void filtreFCStartElement(EwInt expectedElementNameOffset, EwInt expectedSchemaTypeOffset, 
						EwInt substElementNameOffset, EwInt castSchemaTypeOffset,
						EwInt flags, EwDecoderHandler hDecoder){
	if(!FC_DATA->bBCSkip && !FC_DATA->bBCSkipPrev)
		TARGET_PL->startElement(expectedElementNameOffset, expectedSchemaTypeOffset,
								substElementNameOffset, castSchemaTypeOffset, flags, hDecoder);
}

void filtreFCEndElement(EwDecoderHandler hDecoder){
	TARGET_PL->endElement(hDecoder);
}
	
void filtreFCNewAttribute(EwInt attributeNameOffset, EwInt schemaTypeOffset, EwDecoderHandler hDecoder){
	if(!FC_DATA->bBCSkip && !FC_DATA->bBCSkipPrev)
		TARGET_PL->newAttribute(attributeNameOffset, schemaTypeOffset, hDecoder);
}
	
void filtreFCNewData(void* pData, EwNativeType eNativeType, EwDecoderHandler hDecoder){
	if(!FC_DATA->bBCSkip && !FC_DATA->bBCSkipPrev)
		TARGET_PL->newData(pData, eNativeType, hDecoder);
}
	
void filtreFCStartList(EwInt nbItems, EwInt itemSchemaTypeOffset, EwDecoderHandler hDecoder){
	if(!FC_DATA->bBCSkip && !FC_DATA->bBCSkipPrev)
		TARGET_PL->startList(nbItems, itemSchemaTypeOffset, hDecoder);
}

void filtreFCEndList(EwDecoderHandler hDecoder){
	if(!FC_DATA->bBCSkip && !FC_DATA->bBCSkipPrev)
		TARGET_PL->endList(hDecoder);
}

void filtreFCFatal(EwInt errCode, EwDecoderHandler hDecoder){
		TARGET_PL->fatal(errCode, hDecoder);
}
	
void filtreFCWarning(EwInt errCode, EwDecoderHandler hDecoder){
		TARGET_PL->warning(errCode, hDecoder);
}
	
void filtreFCStartPrefixMapping(EwChar* prefix, EwInt iNamespace, EwDecoderHandler hDecoder){
		TARGET_PL->startPrefixMapping(prefix, iNamespace, hDecoder);
}
	
void filtreFCEndPrefixMapping(EwChar* prefix, EwDecoderHandler hDecoder){
		TARGET_PL->endPrefixMapping(prefix, hDecoder);
}
EwDecoderPayloadListener FCFilterPL = {
	&filtreFCStartPayload,
	&filtreFCEndPayload,
	&filtreFCStartElement,
	&filtreFCEndElement,
	&filtreFCNewAttribute,
	&filtreFCNewData,
	&filtreFCStartList,
	&filtreFCEndList,
	&filtreFCFatal,
	&filtreFCWarning,
	&filtreFCStartPrefixMapping,
	&filtreFCEndPrefixMapping,
};
EwDecoderPayloadListener *createFCFilter(void **pFCFilter, EwCompatibilityBlock *pFC){

	*pFCFilter = Ewmalloc(sizeof(EwPayloadListenerFilter));
	if(!*pFCFilter)
		return NULL;

	((EwPayloadListenerFilter*)(*pFCFilter))->pTargetPayloadListener = NULL;
	((EwPayloadListenerFilter*)(*pFCFilter))->pFilterData = pFC;

	return &FCFilterPL;
}

void releaseFCFilter(EwDecoderPayloadListener **pPL, void *pFCFilter){
	if(pFCFilter){
		Ewfree(pFCFilter);
	}
}

