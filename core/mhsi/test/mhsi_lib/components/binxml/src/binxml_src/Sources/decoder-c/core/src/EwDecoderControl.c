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



/**EwDecoderControl class implementation
 * @file   EwDecoderControl.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwDecoderInterface.h"

#include "EwDecoder.h"
#include "EwPBD.h"
#include "EwVMTools.h"
#include "EwVMExtra.h"
#include "EwNamespaces.h"
#include "EwCodecDecoderInitBuffer.h"
#include "EwDecoderMemoryManager.h"
#include "EwDecoderMemoryManagerImpl.h"
#include "EwCodecFactoryImpl.h"
#include "EwForwardCompatibilityImpl.h"

/*******************************************************************************/
#include <stdlib.h>
#include <string.h>
/*******************************************************************************
 * Defines
 *******************************************************************************/

/*******************************************************************************
 * Statics & consts
 *******************************************************************************/
/*******************************************************************************
 * Implementation
 *******************************************************************************/
EwInt EwParseAll(EwDecoderHandler handler);

EwDecoderHandler EwInit(EwDecoder* pDecoder, EwByte* pPrecompiledSchema, EwByte* pInitBuffer, EwDecoderPayloadListener* pListener);

EwInt resetVM(EwDecoder* pDecoder);


EwDecoderHandler EwDecoderCreate(EwByte* pPrecompiledSchema, EwByte* pInitBuffer, EwDecoderPayloadListener* pListener) {
    
    EwDecoder *pDecoder;

	pDecoder = (EwDecoder *)CUSTOM_MALLOC(sizeof(EwDecoder));
	if(!pDecoder)
		return 0;
	pDecoder->pOwner = 0;
	return EwInit(pDecoder, pPrecompiledSchema, pInitBuffer, pListener);
}

EwDecoderHandler EwInit(EwDecoder* pDecoder, EwByte* pPrecompiledSchema, EwByte* pInitBuffer, EwDecoderPayloadListener* pListener) {

	    EwInt i;


	if(pListener == 0 || pListener->warning == 0 || pListener->fatal == 0)
		return 0;

	pDecoder->init.pPayloadListener = pListener;

	pDecoder->bFrozen = 0;
	pDecoder->iJumpToPos = 0;
	pDecoder->bMono = 1;
	pDecoder->aSkippable = 0;
	pDecoder->buffers.parameter3 = 1;

	initFC(pDecoder);
	initCodecFactory(&pDecoder->codecFactory);

	pDecoder->buffers.iStackSize = STACK_DEFAULT_SIZE;
	pDecoder->buffers.pbyStack = (EwU8 *)CUSTOM_MALLOC(STACK_DEFAULT_SIZE);
	if(!(pDecoder->buffers.pbyStack))
		return 0;
	pDecoder->buffers.iStackDepth = 0;			/* stack depth */

	    pDecoder->init.pInit = 0;
	if(EwDecoderResetPrecompiledSchema(pDecoder, pPrecompiledSchema) != EW_OK) {
		if(pDecoder->init.pPayloadListener)
			pDecoder->init.pPayloadListener->fatal(EW_FATAL_INVALID_PRECOMPILED_SCHEMA, pDecoder);
		CUSTOM_FREE(pDecoder);
		pDecoder = 0;
		return 0;
	};

	if(EwDecoderResetInitBuffer(pDecoder, pInitBuffer) != EW_OK) {
		if(pDecoder->init.pPayloadListener)
			pDecoder->init.pPayloadListener->fatal(EW_FATAL_INVALID_DECODER_INIT, pDecoder);
		CUSTOM_FREE(pDecoder);
		pDecoder = 0;
		return 0;
	};

	    pDecoder->iNSCount = 0;
	    pDecoder->bixNSList = 0;


	initBitstream(&((EwDecoder*)pDecoder)->bitstream, STRING_BUFFER_DEFAULT_SIZE);
	    if(((EwDecoder*)pDecoder)->bitstream.pStaticBuffer == 0)
		    return 0;


	    /*Allouer la memoire pour les prefixes dynamiques */
	    for(i = 0; i < MAX_NAMESPACES; i++){
		    pDecoder->poolDynamic.szPrefix[i] = (char*)CUSTOM_MALLOC(INITIAL_DYN_PREFIX_SIZE + 1);
		    pDecoder->poolDynamic.bDeclared[i] = false;
	    }

	    pDecoder->bPublishing = false;

	return pDecoder;
}


#define p ((EwDecoder*)handler)
EwInt EwDecoderRelease(EwDecoderHandler handler) {
	    EwInt i;

	if(!handler)
		return EW_INVALID_ARGUMENT;

	    if(p->bPublishing){
		    CUSTOM_FREE(p->currentFU.path);
		    p->currentFU.path = 0;
		    CUSTOM_FREE(p->aPrefixMapping);
		    p->aPrefixMapping = 0;
	    }

	releaseCodecFactory(&p->codecFactory);
	releaseFC(p);

		for(i = 0; i < MAX_NAMESPACES; i++){
		    CUSTOM_FREE(p->poolDynamic.szPrefix[i]);
		    p->poolDynamic.szPrefix[i] = 0;
		}


	    releaseCodecDecoderInit(p->init.pInit);
	    p->init.pInit = 0;
	releaseBitstream(&p->bitstream);
	CUSTOM_FREE(p->buffers.pbyStack);
	p->buffers.pbyStack = 0;

	while(p->iNSCount){
		    CUSTOM_FREE(p->bixNSList[--(((EwDecoder*)handler)->iNSCount)]);
		    p->bixNSList[(((EwDecoder*)handler)->iNSCount)] = 0;
		}
	    CUSTOM_FREE(p->bixNSList);
	    p->bixNSList = 0;

	CUSTOM_FREE(p->aSkippable);
	CUSTOM_FREE(p->aNewNamespaceIndex);
	CUSTOM_FREE(handler);

	return EW_OK;
}
#undef p


void synchronizeDecoderParameters(EwDecoder* pDecoder);


#define p ((EwDecoder*)handler)
EwInt EwDecoderResetPrecompiledSchema(EwDecoderHandler handler, EwByte* pPrecompiledSchema){
	EwByte *pbd;
	EwInt i;
	if (!pPrecompiledSchema || !handler) 
		return EW_INVALID_ARGUMENT;
	pbd = pPrecompiledSchema;
	if (pbd[PBD_VERSION_OFFSET] != PBD_VERSION) 
		return EW_UNSUPPORTED_PBD_VERSION;

	p->init.pCompiledSchema = pPrecompiledSchema;
	/* _EwPBDParameters */
	p->pbd.byElementNameOffsetSize=pbd[PBD_ELEMENT_NAME_OFFSET_SIZE];
	p->pbd.byAttributeNameOffsetSize=pbd[PBD_ATTRIBUTE_NAME_OFFSET_SIZE];
	p->pbd.byTypeNameOffsetSize=pbd[PBD_TYPE_NAME_OFFSET_SIZE];
	p->pbd.byConstantDataOffsetSize=pbd[PBD_CONSTANT_DATA_OFFSET_SIZE];
	p->pbd.byNumberOfNamespace=pbd[PBD_NUMBER_OF_NAMESPACE];
	p->pbd.byTypeIdSize=pbd[PBD_TYPE_ID_SIZE];
	p->pbd.byFunctionIdSize=pbd[PBD_FUNCTION_ID_SIZE];
	p->pbd.byNamespaceNameOffsetSize = pbd[PBD_NAMESPACE_NAME_OFFSET_SIZE];
 
	p->pbd.byNumberOfSchemas=pbd[PBD_NUMBER_OF_SCHEMAS];
	if(pbd[PBD_NUMBER_OF_SCHEMAS] < 1)
		p->pbd.bySubtypeInfoSize = 1;
	else
		p->pbd.bySubtypeInfoSize = 2 * pbd[PBD_NUMBER_OF_SCHEMAS] + 1 + 1;
	p->pbd.byNumberOfGlobalElements = (((EwU16)pbd[PBD_NUMBER_OF_GLOBAL_ELEMENTS]) << 8) + (EwU8)(pbd[PBD_NUMBER_OF_GLOBAL_ELEMENTS + 1]);

	p->pbd.pbyElementNameTable=(EwU8*)&pbd[get32((EwU8*)&pbd[PBD_ELEMENT_NAME_TABLE_OFFSET])];
	p->pbd.pbyAttributeNameTable=(EwU8*)&pbd[get32((EwU8*)&pbd[PBD_ATTRIBUTE_NAME_TABLE_OFFSET])];
	p->pbd.pbyTypeNameTable=(EwU8*)&pbd[get32((EwU8*)&pbd[PBD_TYPE_NAME_TABLE_OFFSET])];
	p->pbd.pbyNamespaceNameTable=(EwU8*)&pbd[get32((EwU8*)&pbd[PBD_NAMESPACE_NAME_TABLE_OFFSET])];
	p->pbd.pbyConstantDataTable=(EwU8*)&pbd[get32((EwU8*)&pbd[PBD_CONSTANT_DATA_TABLE_OFFSET])];
	p->pbd.pbyBytecodeFunctionTable=(EwU8*)&pbd[get32((EwU8*)&pbd[PBD_BYTECODE_FUNCTION_TABLE_OFFSET])];
	p->pbd.pbyTypeFunctionMap=(EwU8*)&pbd[get32((EwU8*)&pbd[PBD_TYPE_FUNCTION_TABLE_OFFSET])];
	p->pbd.pbyTypeNbSubtypeMap=(EwU8*)&pbd[get32((EwU8*)&pbd[PBD_TYPE_NUMBER_OF_SUBTYPE_TABLE_OFFSET])];
	p->pbd.pbyTypeTypeNameOffsetMap=(EwU8*)&pbd[get32((EwU8*)&pbd[PBD_TYPE_TYPE_NAME_OFFSET_TABLE_OFFSET])];
	p->pbd.pbyNamespaceNamespaceNameOffsetMap=(EwU8*)&pbd[get32((EwU8*)&pbd[PBD_NAMESPACE_NAMESPACE_NAME_OFFSET_TABLE_OFFSET])];
	p->pbd.pbySchemaNameTable=(EwU8*)&pbd[get32((EwU8*)&pbd[PBD_SCHEMA_NAME_TABLE_OFFSET])];
	p->pbd.pbyGlobalElementsTable=(EwU8*)&pbd[get32((EwU8*)&pbd[PBD_GLOBAL_ELEMENTS_TABLE_OFFSET])];
	p->pbd.pbyAnonymousTypesTable=(EwU8*)&pbd[get32((EwU8*)&pbd[PBD_ANONYMOUS_TYPE_TABLE_OFFSET])];

	p->buffers.parameter1 = 0;
	p->buffers.parameter2 = 0;
	p->buffers.i = 0;
	p->buffers.uData.m_iData = 0;
	#if CONFIG_FEATURE_SKIP == 1
	p->buffers.iSkipDepth = NO_SKIP_DEPTH;
	#endif

	#if CONFIG_FEATURE_MIXED
	p->buffers.mixed = 0;
	#endif

	p->iCounter = 0;				 
	p->byMode = 0;				 
	p->buffers.byFirstPass = 1;

	p->status = EW_NO_DATA;

	/* define the prefixes*/
	strcpy((char*)p->pool.prefix[0], EW_EMPTY_PREFIX);

	    p->nbPrefixMappings = 0;

	for(i = 1; i < p->pbd.byNumberOfNamespace; i++){
		p->buffers.str = EwDecoderGetNamespaceNameFromIndex(handler, i);

			if(strcmp((char*)p->buffers.str, XML_NS) == 0){
			strcpy((char*)p->pool.prefix[i], XML_PREFIX);
			}
		else{

			    p->nbPrefixMappings++;

			strcpy((char*)p->pool.prefix[i], PREFIX);
			intToStr((char*)p->pool.prefix[i] + strlen((char*)p->pool.prefix[i]), i);
		}
	}
		for(i = p->pbd.byNumberOfNamespace; i < MAX_NAMESPACES; i++){
			strcpy((char*)p->pool.prefix[i], PREFIX);
			intToStr((char*)p->pool.prefix[i] + strlen((char*)p->pool.prefix[i]), i);
		}
	p->pbyContext = 0;				 
	p->buffers.str = 0;
    

	synchronizeDecoderParameters(handler);

	return EW_OK;
}
#undef p

/* Interface */
EwInt resetVM(EwDecoder* pDecoder){/* Reset per Container*/
	pDecoder->pbyContext = pDecoder->pbd.pbyBytecodeFunctionTable;
	pDecoder->byMode = ROOTSEQ;
	pDecoder->buffers.iStackDepth = 0;
	pDecoder->buffers.byFirstPass = 1;
	pDecoder->buffers.parameter3 = 1;
	pDecoder->currentFU.iNextFUPosition = 0;
	pDecoder->currentFU.bSkip = false;

	pDecoder->elCodecInstance = 0;

	#if CONFIG_FEATURE_SKIP == 1
	pDecoder->buffers.iSkipDepth = NO_SKIP_DEPTH;
	#endif

	    /* Destruction of the table of BIX Namespaces*/
		while(pDecoder->iNSCount){
		    CUSTOM_FREE(pDecoder->bixNSList[--pDecoder->iNSCount]);
		    pDecoder->bixNSList[pDecoder->iNSCount] = 0;
		}
	    CUSTOM_FREE(pDecoder->bixNSList);
	    pDecoder->bixNSList = 0;

	return EW_OK;
}


EwInt EwSetCurrentContainer(EwDecoderHandler handler, EwByte* pBitstream) {
	EwInt iNbBytes;
	/* ------------SECURITY start---------*/
	if (!handler) 
		return EW_INVALID_ARGUMENT;

	if (pBitstream[0] != EW_COMPATIBILITY_BYTE) 
		return EW_INCOMPATIBLE_CONTAINER;

	/* ------------SECURITY end-----------*/

	/* ------------PREPARE start----------*/
		/* RESET VM */
	if(resetVM((EwDecoder*)handler) != EW_OK)
		return EW_INVALID_OPERATION;
		/* BITSTREAM INIT */
	setDocumentBitstream(&((EwDecoder*)handler)->bitstream, (EwU8*)pBitstream + 1);
		/* SATUS - READY */
	((EwDecoder*)handler)->status = EW_READY;
	/* ------------PREPARE end------------*/

	/* ------------READ Container HEADER start---*/
		/* NAMESPACE LIST */
	readNamespaceList(handler);
		/* READ NB FU*/

	((EwDecoder*)handler)->iNbFU = readIntVlc8(&((EwDecoder*)handler)->bitstream, &iNbBytes);

	if(!((EwDecoder*)handler)->bPublishing && ((EwDecoder*)handler)->iNbFU > 1){
		((EwDecoder*)handler)->status = EW_NO_DATA;
		return EW_NOT_ROOT_ELEMENT;
	}
	/* ------------READ Container HEADER end-----*/

	return ((EwDecoder*)handler)->iNbFU;
}

EwInt EwDecoderDecodeContainer(EwDecoderHandler handler, EwByte* pBitstream) {
	EwInt result;
	result = EwSetCurrentContainer(handler, pBitstream);
	if(result<=0){
		return result;
	}
	return EwParseAll(handler);
}
EwInt EwDecoderResetInitBuffer(EwDecoderHandler handler, EwByte* pInitBuffer){
	void* pInit;
	pInit = loadCodecDecoderInitFromBuffer((EwU8*)pInitBuffer);
	if(pInit == 0)
		return EW_INVALID_ARGUMENT;
	releaseCodecDecoderInit(((EwDecoder*)handler)->init.pInit);
	((EwDecoder*)handler)->init.pInit = pInit;

	switch(((EwDecoder*)handler)->init.pInit->iSystemsProfileLevelIndication){
		case BinXML_Zlib:
		case BinXML_Zlib4:
		case BinXML_NoZlib:
		case BinXML_NoZlib4:
			break;
		default:/* problem */
			CUSTOM_FREE(handler);
			return EW_INVALID_ARGUMENT;
	}

	if(((EwDecoder*)handler)->init.pInit->iUnitSizeCode != 0)
		return EW_INVALID_ARGUMENT;

	if(((EwDecoder*)handler)->init.pInit->iInitialDescription_Length != 0)
		return EW_INVALID_ARGUMENT;

	((EwDecoder*)handler)->init.iSchemaIDEncodingSize = ewlog2(((EwDecoder*)handler)->init.pInit->iNbSchemas);

	synchronizeDecoderParameters(handler);

	onNewDecoderInit(handler);

	return EW_OK;
}


EwInt isKnown(EwDecoder* pDecoder, EwInt iSchemaID){
	EwInt i;
    for(i = 0; i < pDecoder->iNbSkippables; i++)
        if (pDecoder->aSkippable[i] == iSchemaID)
            return 0;
    return 1;
}

void setNamespaceSchemaID(EwDecoder* pDecoder){
	EwInt i;
	EwInt k = -1;

    pDecoder->aNewNamespaceIndex = (EwInt*)CUSTOM_MALLOC(pDecoder->init.pInit->iNbNamespaces * sizeof(EwInt));

    for(i = 0; i < pDecoder->init.pInit->iNbNamespaces; i++){
        if(isKnown(pDecoder, pDecoder->init.pInit->aSchemaIDs[i])){
            k++;
            pDecoder->aNewNamespaceIndex[i] = k;
        }
        else
            pDecoder->aNewNamespaceIndex[i] = -1;
    }
}

void synchronizeDecoderParameters(EwDecoder* pDecoder){
	if (pDecoder->init.pInit == 0)/* for the first time. */
		return;

	mapSchemas(pDecoder);

		setNamespaceSchemaID(pDecoder);

	if(pDecoder->iNbSkippables > 0)
		if(pDecoder->init.pPayloadListener){
			if(pDecoder->iNbKnownBIXSchemaIDs == 0)
				pDecoder->init.pPayloadListener->fatal(EW_FATAL_ALL_SCHEMAS_UNKNOWN, pDecoder);
			else
				pDecoder->init.pPayloadListener->warning(EW_WARNING_SCHEMA_UNKNOWN, pDecoder);
		}
}

