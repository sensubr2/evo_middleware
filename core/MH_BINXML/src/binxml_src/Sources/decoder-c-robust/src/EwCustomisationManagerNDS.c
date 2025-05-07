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



/**EwCustomizationManager class implementation
 * @file   EwCustomization.c
 *******************************************************************************/

/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwOSAL_memory.h"
#include "EwContainerDecoderInterface.h"
#include "EwForwardCompatibility.h"
#include "EwCustomisationManager.h"
#include "EwCustomisationManagerImpl.h"
#include "EwPrimitives.h"
#include "EwPathDecoder.h"
#include "EwOpcodesImplementation.h"
#include "EwOffsetResolver.h"
#include "EwOffsetResolverCM.h"
#include "EwOffsetResolverImpl.h"
#include "EwContainerDecoderImpl.h"
#include "EwBuiltinCodecFactory.h"
#include "EwGlobalChoicePathDecoder.h"
#include "EwPrefixMapper.h"
#include "EwAnyOffsetResolver.h"
#include "EwCodecFactory.h"
#include "EwDecoderInit.h"
#include "EwPayloadListenerFilter.h"
#include "EwPayloadListenerFilterImpl.h"
#include "EwDecoderPayloadListenerFilterSkip.h"
#include "EwCodecUTF8.h"
#include "EwAnyOffsetResolverImpl.h"
#include "EwCodecFactory.h"
#include "EwDecoderInit.h"
#include "EwOpcodesImplementation.h"
#include "EwFUDecoderImpl.h"

	#include "EwForwardCompatibility.h"
	#include "EwForwardCompatibilityImpl.h"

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
EwInt EwDecoderSetPrefixMappings(EwDecoderHandler hDecoder, EwByte* pPrefixMappings, EwInt iPrefixMappingSize);

/** Decoder Constructor.
 * This function creates a base decoder instance. It returns the pointer to a hidden structure 
 * of the created decoder. This 'handler' is a pointer to the created object, and it must be
 * used with all function calls of decoder interface. You pass it as a first parameter to function,
 * and the function processes its operation over the decoder. \n
 * To delete the created instance of decoder you must call the function 'EwDecoderRelease'.
 * (Don't use 'free' function.)\n
 * To change precompiled schema you should use EwDecoderResetPrecompiledSchema().
 *
 * @param pPrecompiledSchema	:	memory buffer that contains precompiled schema.
 * @return EwDecoderHandler		:	pointer to base decoder, or\n
 *		NULL - if the object has not been constructed. This is possible if the version of 
 *		the precompiled schema is not supported or if...
 **/
EwDecoderHandler EwDecoderCreate(EwByte *pPrecompiledSchema, EwInt iPBDSize, EwByte *pDecoderInitBuffer, EwInt iInitBufferSize, EwDecoderPayloadListener *pPayloadListener){
	EwDecoder *pDecoder;
	EwInt errcode = 0;

	pDecoder = (EwDecoder*)Ewmalloc(sizeof(EwDecoder));

	if(!pDecoder)
		return NULL;

	pDecoder->pBitstream = createBitstream(STRING_BUFFER_DEFAULT_SIZE);
	if(!pDecoder->pBitstream)
		return NULL;

	pDecoder->pPBD = createPBD(pPrecompiledSchema, iPBDSize);
	if(!pDecoder->pPBD)
		return NULL;
	pDecoder->pSkipFilterPL = createSkipFilter(&pDecoder->pSkipFilter);

	pDecoder->pCodecFactory = createCodecFactory(pDecoder);
	if(!pDecoder->pCodecFactory)
		return NULL;

	pDecoder->hBuiltinCodecFactoryHandler = createBuiltinCodecFactory(&errcode);

	if(errcode == EW_NOT_ENOUGH_MEMORY){
		pPayloadListener->fatal(EW_FATAL_NOT_ENOUGH_MEMORY, pDecoder);
		return EW_NULL;
	}
	if(!pDecoder->hBuiltinCodecFactoryHandler)
		return EW_NULL;

	setBuiltinCodecFactoryUserData(pDecoder->hBuiltinCodecFactoryHandler, pDecoder);

	pDecoder->pDecoderInit = loadDecoderInitFromBuffer((EwU8*)pDecoderInitBuffer, iInitBufferSize, pDecoder->pPBD, getPBDSchemaID, pDecoder);
	if(!pDecoder->pDecoderInit)
		return NULL;

	onNewDecoderInit(pDecoder);

	pDecoder->pPathDecoder = createGlobalchoicePathDecoder(pDecoder->pPBD);
	if(!pDecoder->pPathDecoder)
		return NULL;


	pDecoder->pPrefixMapper = createPrefixMapper(pDecoder->pPBD->byNumberOfNamespace);
	if(!pDecoder->pPrefixMapper)
		return NULL;

	pDecoder->pANYOffsetResolver = createANYOffsetResolver(pDecoder->pBitstream, pDecoder->pPBD->byNumberOfNamespace);
	if(!pDecoder->pANYOffsetResolver)
		return NULL;

	pDecoder->pOffsetResolver = createOffsetResolver(pDecoder->pPBD);
	if(!pDecoder->pOffsetResolver)
		return NULL;



	pDecoder->pContainerDecoder = EwContainerDecoderCreate();
	setContainerDecoderZLib(pDecoder->pContainerDecoder, false);
	setContainerDecoderNbNamespaces(pDecoder->pContainerDecoder, pDecoder->pPBD->byNumberOfNamespace);

	pDecoder->pFUDecoder = EwFUDecoderCreate(pDecoder->pPBD, pDecoder->pPathDecoder, pDecoder->hBuiltinCodecFactoryHandler,
											pDecoder->pBitstream, pDecoder->pOffsetResolver, pDecoder->pClientPayloadListener, pDecoder);


	if(registerCodecFactoryOpcodes(pDecoder)!=EW_OK)
		return NULL;

	if(registerForwardCompatibility(pDecoder)!=EW_OK)
		return NULL;
	if(pDecoder->pSkipFilter)
		setFilterTargetPayloadListener(pDecoder->pSkipFilter, pPayloadListener);
	if(pDecoder->pFCFilter){
		if(pDecoder->pSkipFilter)
			setFilterTargetPayloadListener(pDecoder->pFCFilter, pDecoder->pSkipFilterPL);
		else
			setFilterTargetPayloadListener(pDecoder->pFCFilter, pPayloadListener);
		pDecoder->pPayloadListener = pDecoder->pFCFilterPL;
	}

	EwDecoderSetPayloadListener(pDecoder, pPayloadListener);


	if(!pDecoder->pContainerDecoder)
		return NULL;

	if(pDecoder->hFCHandler && pDecoder->pCodecFactory) {
		setGetPBDSchemaIDFunction(pDecoder->pCodecFactory,
									getPBDSchemaID);
		setSendSkippableEvent(pDecoder->hFCHandler, 
				sendStartSkippableEvent, 
				sendEndSkippableEvent);

	}
	if(pDecoder->hFCHandler && pDecoder->pDecoderInit){
		setGetPBDSchemaIDFunctionForDI(pDecoder->pDecoderInit, getPBDSchemaID, pDecoder);
	}

	if(pDecoderInitBuffer){
		mapSchemas(pDecoder, getBaseDecoderInitHandler(pDecoder->pDecoderInit));
		setPathDecoderSchemaNumber(pDecoder->pPathDecoder, ((EwDecoderInit*)pDecoder->pDecoderInit)->iNbSchemas);
	}
	return pDecoder;
}


EwInt EwDecoderRelease(EwDecoderHandler handler){
	EwDecoder *pDecoder;

	if(!handler)
		return EW_INVALID_ARGUMENT;

	pDecoder = (EwDecoder*)handler;

	releaseCodecFactory(pDecoder->pCodecFactory);

	releaseDecoderInit(pDecoder->pDecoderInit);

	releasePathDecoder(pDecoder->pPathDecoder);

	releaseOffsetResolver(pDecoder->pOffsetResolver);

	releaseANYOffsetResolver(pDecoder->pANYOffsetResolver);

	releasePrefixMapper(pDecoder->pPrefixMapper);

	EwContainerDecoderRelease(pDecoder->pContainerDecoder);

	releaseBuiltinCodecFactory(pDecoder->hBuiltinCodecFactoryHandler);

	releaseForwardCompatibility(pDecoder);
	
	releasePBD(pDecoder->pPBD);

	releaseBitstream(pDecoder->pBitstream);

	Ewfree(handler);

	return EW_OK;
}

EwInt EwDecoderDecodeFU(EwDecoderHandler handler, EwByte *pFU, EwInt iFUSize, EwByte *pData, EwInt iDataSize){

	if(handler==0 || pFU==0)
		return EW_IMPOSSIBLE_TO_PARSE;

	setDocumentBitstream(((EwDecoder*)handler)->pBitstream, (unsigned char *)pFU, iFUSize);

	return decodeFU(((EwDecoder*)handler)->pFUDecoder, ((EwDecoder*)handler)->pBitstream, NULL, 0);
}


EwInt EwDecoderResetPBD(EwDecoderHandler handler,
						EwByte *pPBDBuffer, EwInt iPBDSize){
	resetPBD(((EwDecoder*)handler)->pPBD, pPBDBuffer, iPBDSize);
	setContainerDecoderNbNamespaces(((EwDecoder*)handler)->pContainerDecoder, ((EwDecoder*)handler)->pPBD->byNumberOfNamespace);
	return EW_OK;
}

void setInternalyUsedPayloadListener(EwDecoderHandler handler,
									 EwDecoderPayloadListener *pPayloadListener){
	if(((EwDecoder*)handler)->pSkipFilter)
		setFilterTargetPayloadListener(((EwDecoder*)handler)->pSkipFilter, pPayloadListener);
	if(((EwDecoder*)handler)->pFCFilter){
		if(((EwDecoder*)handler)->pSkipFilter)
			setFilterTargetPayloadListener(((EwDecoder*)handler)->pFCFilter, ((EwDecoder*)handler)->pSkipFilterPL);
		else
			setFilterTargetPayloadListener(((EwDecoder*)handler)->pFCFilter, pPayloadListener);
		((EwDecoder*)handler)->pPayloadListener = ((EwDecoder*)handler)->pFCFilterPL;
	}
	if(!((EwDecoder*)handler)->pSkipFilter && !((EwDecoder*)handler)->pFCFilter)
		((EwDecoder*)handler)->pPayloadListener = pPayloadListener;

	((EwFUDecoder*)((EwDecoder*)handler)->pFUDecoder)->pBFDecoder->pPayloadListener = ((EwDecoder*)handler)->pPayloadListener;
	setBuiltinCodecFactoryPayloadListener(((EwDecoder*)handler)->hBuiltinCodecFactoryHandler, ((EwDecoder*)handler)->pPayloadListener);

	return;
}


void EwDecoderSetPayloadListener(EwDecoderHandler handler,
								 EwDecoderPayloadListener *pPayloadListener){

	((EwDecoder*)handler)->pClientPayloadListener = pPayloadListener;
	setInternalyUsedPayloadListener(handler, pPayloadListener);
}

EwInt EwDecoderSetPrefixMappings(EwDecoderHandler hDecoder, EwByte* pPrefixMappings, EwInt iPrefixMappingSize){
	#ifdef	_ANY_OFFSET_RESOLVER_
		if(pPrefixMappings)
		{
			if(((EwDecoder*)hDecoder)->pANYOffsetResolver){
				setDocumentBitstream(((EwDecoder*)hDecoder)->pBitstream, (EwU8*)pPrefixMappings, iPrefixMappingSize);

				resetBuiltinCodecs( ((EwDecoder*)hDecoder)->hBuiltinCodecFactoryHandler);

				if(readBIXNamespaceList(((EwFUDecoder*)((EwDecoder*)hDecoder)->pFUDecoder)->pBFDecoder,
					((EwDecoder*)hDecoder)->pANYOffsetResolver)==EW_NOT_ENOUGH_MEMORY)
					return EW_NOT_ENOUGH_MEMORY;

				addNamespacesToPrefixMapper(((EwDecoder*)hDecoder)->pPrefixMapper,
					(EwU8)EwDecoderGetNbANYNamespace(hDecoder));

				if(readDynamicPrefixes(((EwFUDecoder*)((EwDecoder*)hDecoder)->pFUDecoder)->pBFDecoder,
					((EwDecoder*)hDecoder)->pPrefixMapper)==EW_NOT_ENOUGH_MEMORY){
					return EW_NOT_ENOUGH_MEMORY;
				}
			}
		}
	#endif
	initPrefixMapper(((EwFUDecoder*)((EwDecoder*)hDecoder)->pFUDecoder)->pBFDecoder,
		((EwDecoder*)hDecoder)->pPrefixMapper);

	return EW_OK;

}

#ifdef __ROBUSTNESS__

void el_startPayload(EwDecoderHandler handler) {
	return;
}

void el_endPayload(EwDecoderHandler handler) {
	return;
}

void el_startElement(EwInt expectedElementNameOffset, EwInt expectedSchemaTypeOffset, 
					EwInt substElementNameOffset, EwInt castSchemaTypeOffset,
					EwInt flags, EwDecoderHandler handler){
	return;
}

void el_endElement(EwDecoderHandler handler) {
	return;
}

void el_newAttribute(EwInt attributeNameOffset, EwInt schemaTypeOffset, EwDecoderHandler handler) {
	return;
}

void el_newData(void* pData, EwNativeType eNativeType, EwDecoderHandler handler) {
	return;
}

void el_startList(EwInt nbElements, EwInt itemSchemaTypeOffset, EwDecoderHandler handler) {
	return;
}

void el_endList(EwDecoderHandler handler) {
	return;
}

void el_fatal(EwInt errCode, EwDecoderHandler handler){}

void el_warning(EwInt errCode, EwDecoderHandler handler){}

void el_startPrefixMapping(EwChar* prefix, EwInt schemaID, EwDecoderHandler handler){
	return;
}

void el_endPrefixMapping(EwChar* prefix, EwDecoderHandler handler){
	return;
}

EwDecoderPayloadListener EmptyListener = {
	&el_startPayload,
	&el_endPayload,
	&el_startElement,
	&el_endElement,
	&el_newAttribute,
	&el_newData,
	&el_startList,
	&el_endList,
	&el_fatal,
	&el_warning,
	&el_startPrefixMapping,
	&el_endPrefixMapping,
};
void onBitstreamError(struct _EwBitstream *pBitstream, void *hDecoder){
	((EwDecoder*)hDecoder)->pBackupPayloadListener = ((EwDecoder*)hDecoder)->pClientPayloadListener;
	setInternalyUsedPayloadListener(hDecoder, &EmptyListener);
}

void onEndErrorMode(EwDecoderHandler hDecoder){
	setInternalyUsedPayloadListener(hDecoder, ((EwDecoder*)hDecoder)->pBackupPayloadListener);
}
#endif
