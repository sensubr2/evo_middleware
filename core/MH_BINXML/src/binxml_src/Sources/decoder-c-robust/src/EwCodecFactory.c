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



/**EwCodecFactory class implementation
 * @file   EwCodecFactory.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwOSAL_string.h"
#include "EwContext.h"
#include "EwBitstream.h"
#include "EwCustomisationManagerImpl.h"
#include "EwOSAL_memory.h"
#include "EwVMTools.h"
#include "EwDecoderInitImpl.h"

/*******************************************************************************/

/*******************************************************************************
 * Defines
 *******************************************************************************/
#define UNKNOWN_SCHEMA		-1
#define UNKNOWN_TYPE		-1

#define SCHEMA_ID_NOT_FOUND	-1
/*******************************************************************************
 * Statics & consts
 *******************************************************************************/
EwInt getParentTypeID(EwDecoder* pDecoder, EwU32 typeIndex);
EwInt findAnonymousTypes(EwDecoder* p);
/*******************************************************************************
 * Functions
 *******************************************************************************/


unsigned int read(EwDecoderHandler handler, int nbits){
	return readByte(((EwDecoder*)handler)->pBitstream, nbits);
}

unsigned int readBit(EwDecoderHandler handler){
	return readOneBit(((EwDecoder*)handler)->pBitstream);
}

unsigned int getBitstreamPosition(EwDecoderHandler handler){
	return getGlobalPositionInBits(((EwDecoder*)handler)->pBitstream);
}



EwCodecFactory *createCodecFactory(EwDecoder* pDecoder){
	EwCodecFactory *cf = (EwCodecFactory*)Ewmalloc(sizeof(EwCodecFactory));
	if(!cf)
		return NULL;

	cf->iAllCodecsBufferSize = INIT_BUFFER_CODEC_FACTORY_SIZE;
	cf->iNbAllCodecs = 0;
	cf->iNbCodecs = 0;
	cf->iNbMappings = 0;
	cf->aMappings = 0;
	cf->apCodecs = 0;
	cf->apAllCodecs = (EwDecoderCodec**)Ewmalloc(sizeof(EwDecoderCodec*) * cf->iAllCodecsBufferSize);
	if(!cf->apAllCodecs)
		return NULL;

	cf->aCodecInstances = 0;
	cf->iFirstAnonymousTypeID = -1;
	cf->iLastAnonymousTypeID = -1;

	cf->getPBDSchemaID = NULL;

	return cf;
}

void removeDICodecs(EwCodecFactory* cf);

void releaseCodecFactory(EwCodecFactory* cf){
	Ewfree(cf->aCodecInstances);
	Ewfree(cf->apAllCodecs);
	cf->apAllCodecs = 0;
	cf->iAllCodecsBufferSize = 0;
	cf->iNbAllCodecs = 0;
	removeDICodecs(cf);
	Ewfree(cf);
}

EwBool extendAllCodecsBuffer(EwCodecFactory* cf){
	EwInt i;
	EwDecoderCodec** tmp;
	if(cf->iAllCodecsBufferSize==0)
		cf->iAllCodecsBufferSize = 1;

	tmp = (EwDecoderCodec**)Ewmalloc(sizeof(EwDecoderCodec*) * cf->iAllCodecsBufferSize * 2);
	if(tmp == 0)
		return false;

	for(i = 0; i < cf->iNbAllCodecs; i++)
		tmp[i] = cf->apAllCodecs[i];

	Ewfree(cf->apAllCodecs);
	cf->apAllCodecs = tmp;
	cf->iNbAllCodecs = 2 * cf->iNbAllCodecs;
	return true;
}

EwInt onNewDecoderInit(EwDecoder* pDecoder){
	EwInt iPBDSchemaID, i, j, k, iFatherAnonymous, fid;
	EwDecoderInit* di = (EwDecoderInit*)pDecoder->pDecoderInit;

	findAnonymousTypes(pDecoder);

	removeDICodecs(pDecoder->pCodecFactory);

	pDecoder->pCodecFactory->iStrCodecInstanceID = UNKNOWN_CODEC_MAPPING;

	pDecoder->pCodecFactory->iNbCodecs = di->iNbInstances;
	if(pDecoder->pCodecFactory->iNbCodecs){
		pDecoder->pCodecFactory->apCodecs = (EwDecInstance*)Ewmalloc(sizeof(EwDecInstance) * pDecoder->pCodecFactory->iNbCodecs);
		if(!pDecoder->pCodecFactory->apCodecs)
			return EW_NOT_ENOUGH_MEMORY;
	}

	pDecoder->pCodecFactory->iNbMappings = di->iNbMappings;
	if(pDecoder->pCodecFactory->iNbMappings){
		pDecoder->pCodecFactory->aMappings = (EwDecMapping*)Ewmalloc(sizeof(EwDecMapping) * pDecoder->pCodecFactory->iNbMappings);
		if(!pDecoder->pCodecFactory->aMappings)
			return EW_NOT_ENOUGH_MEMORY;
	}

	for(i = 0; i < pDecoder->pCodecFactory->iNbMappings; i++){
		
		pDecoder->pCodecFactory->aMappings[i].iCodecInstanceID = di->aMappings[i].iCodecInstanceID;

		if(pDecoder->pCodecFactory->getPBDSchemaID)
			iPBDSchemaID = pDecoder->pCodecFactory->getPBDSchemaID(pDecoder, di->aMappings[i].iSchemaID);
		else
			iPBDSchemaID = di->aMappings[i].iSchemaID;
		if(iPBDSchemaID == UNKNOWN_SCHEMA){
				pDecoder->pCodecFactory->aMappings[i].iFirstFatherTypeID = UNKNOWN_TYPE;
				pDecoder->pCodecFactory->aMappings[i].iLastBabyTypeID	= UNKNOWN_TYPE;
		}
		else{

			pDecoder->pCodecFactory->aMappings[i].iFirstFatherTypeID = getPBDTypeID(pDecoder->pPBD, di->aMappings[i].iTypeID, iPBDSchemaID);
			if(di->aMappings[i].bInheritable){
				pDecoder->pCodecFactory->aMappings[i].iLastBabyTypeID = pDecoder->pCodecFactory->aMappings[i].iFirstFatherTypeID 
					+ getNbAllSubtypes(pDecoder->pPBD, pDecoder->pCodecFactory->aMappings[i].iFirstFatherTypeID);

				if(pDecoder->pCodecFactory->iFirstAnonymousTypeID > -1)
				for(k = pDecoder->pCodecFactory->iFirstAnonymousTypeID; k <= pDecoder->pCodecFactory->iLastAnonymousTypeID; k++){
					iFatherAnonymous = getParentTypeID(pDecoder, k - pDecoder->pCodecFactory->iFirstAnonymousTypeID);  
					if(pDecoder->pCodecFactory->aMappings[i].iFirstFatherTypeID <= iFatherAnonymous &&
						pDecoder->pCodecFactory->aMappings[i].iLastBabyTypeID >= iFatherAnonymous)
						pDecoder->pCodecFactory->aCodecInstances[k - pDecoder->pCodecFactory->iFirstAnonymousTypeID] = pDecoder->pCodecFactory->aMappings[i].iCodecInstanceID;
				}
			}
			else{
				pDecoder->pCodecFactory->aMappings[i].iLastBabyTypeID	= pDecoder->pCodecFactory->aMappings[i].iFirstFatherTypeID;
			}

			fid = get(pDecoder->pPBD, pDecoder->pPBD->pbyTypeFunctionMap+pDecoder->pCodecFactory->aMappings[i].iFirstFatherTypeID*pDecoder->pPBD->byFunctionIdSize, pDecoder->pPBD->byFunctionIdSize);
			if ((fid&0x1) && (fid>>1 == CODEC_UTF8))
				pDecoder->pCodecFactory->iStrCodecInstanceID = pDecoder->pCodecFactory->aMappings[i].iCodecInstanceID;
		}
		
	}


	for(j = 0; j < pDecoder->pCodecFactory->iNbCodecs; j++){
		pDecoder->pCodecFactory->apCodecs[j].codec = 0;
		pDecoder->pCodecFactory->apCodecs[j].userData = 0;
		for(i = 0; i < pDecoder->pCodecFactory->iNbAllCodecs; i++)
			if(Ewstrcmp(di->aInstances[j].szURI, pDecoder->pCodecFactory->apAllCodecs[i]->szCodecURIName) == 0){
				pDecoder->pCodecFactory->apCodecs[j].codec = pDecoder->pCodecFactory->apAllCodecs[i];
				pDecoder->pCodecFactory->apCodecs[j].userData = pDecoder->pCodecFactory->apCodecs[j].codec->createCodecInstance(
						((EwDecoderInit*)pDecoder->pDecoderInit)->aInstances[j].szParameters,
						((EwDecoderInit*)pDecoder->pDecoderInit)->aInstances[j].iParamLength
						);
				break;
			}
	}
	return EW_OK;
}

void removeDICodecs(EwCodecFactory* cf){
	EwInt i;
	for(i = 0; i < cf->iNbCodecs; i++)

		if(cf->apCodecs[i].codec)
			cf->apCodecs[i].codec->release(cf->apCodecs[i].userData);
	cf->iNbCodecs = 0;
	Ewfree(cf->apCodecs);
	cf->apCodecs = 0;
	cf->iNbMappings = 0;
	Ewfree(cf->aMappings);
	cf->aMappings = 0;
}

EwBool saveCodec(EwCodecFactory* cf, EwDecoderCodec* decodingCodec){
	EwInt i;
	for(i = 0; i < cf->iNbAllCodecs; i++)
		if(Ewstrcmp(cf->apAllCodecs[i]->szCodecURIName, decodingCodec->szCodecURIName) == 0){
			cf->apAllCodecs[i] = decodingCodec;
			return true;
		}

	if(cf->iNbAllCodecs >= cf->iAllCodecsBufferSize)
		if(!extendAllCodecsBuffer(cf))
			return false;
	cf->apAllCodecs[cf->iNbAllCodecs] = decodingCodec;
	cf->iNbAllCodecs++;
	return true;
}

EwInt EwDecoderRegisterCodec(EwDecoderHandler handler, EwDecoderCodec* decodingCodec){
	EwDecoder *pDecoder;
	EwInt i;
	if(handler == 0)
		return EW_INVALID_ARGUMENT;
	pDecoder = ((EwDecoder*)handler);

	if(decodingCodec == 0 ||
	   decodingCodec->szCodecURIName == 0 ||	
	   decodingCodec->createCodecInstance == 0 ||	
	   decodingCodec->decode == 0 ||	
	   decodingCodec->endSkippablePart == 0 ||	
	   decodingCodec->freeOutputBuffer == 0 ||	
	   decodingCodec->newFU == 0 ||	
	   decodingCodec->release == 0 ||	
	   decodingCodec->startSkippablePart == 0)	
		return EW_INVALID_ARGUMENT;


	if(!saveCodec(pDecoder->pCodecFactory, decodingCodec))
		return EW_NOT_ENOUGH_MEMORY;


	for(i = 0; i < pDecoder->pCodecFactory->iNbCodecs; i++)
		if(Ewstrcmp(((EwDecoderInit*)pDecoder->pDecoderInit)->aInstances[i].szURI, decodingCodec->szCodecURIName) == 0){
			pDecoder->pCodecFactory->apCodecs[i].codec = decodingCodec;
			pDecoder->pCodecFactory->apCodecs[i].userData = pDecoder->pCodecFactory->apCodecs[i].codec->createCodecInstance(
						((EwDecoderInit*)pDecoder->pDecoderInit)->aInstances[i].szParameters,
						((EwDecoderInit*)pDecoder->pDecoderInit)->aInstances[i].iParamLength
						);
		}

	return EW_OK;
}


void EwDecoderRemoveAllCodecs(EwDecoderHandler hDecoderHandler){
	EwInt i;
	EwDecoder *pDecoder;
	EwCodecFactory* cf;
	if(hDecoderHandler == 0)
		return;
	pDecoder	= ((EwDecoder*)hDecoderHandler);
	cf = pDecoder->pCodecFactory;

	Ewfree(cf->apAllCodecs);
	cf->apAllCodecs = 0;
	cf->iAllCodecsBufferSize = 0;
	cf->iNbAllCodecs = 0;

	for(i = 0; i < pDecoder->pCodecFactory->iNbCodecs; i++){

		if(pDecoder->pCodecFactory->apCodecs[i].codec)
			pDecoder->pCodecFactory->apCodecs[i].codec->release(pDecoder->pCodecFactory->apCodecs[i].userData);

		pDecoder->pCodecFactory->apCodecs[i].codec = 0;
		pDecoder->pCodecFactory->apCodecs[i].userData = 0;
	}
}



EwBool EwDecoderRemoveCodec(EwDecoderHandler hDecoderHandler, EwChar* szCodecURIName){
	EwInt i, j;
	EwDecoder *pDecoder;
	if(hDecoderHandler == 0)
		return false;
	pDecoder = ((EwDecoder*)hDecoderHandler);
	
	for(i = 0; i < pDecoder->pCodecFactory->iNbCodecs; i++)
		if(Ewstrcmp(((EwDecoderInit*)pDecoder->pDecoderInit)->aInstances[i].szURI, szCodecURIName) == 0){

			if(pDecoder->pCodecFactory->apCodecs[i].codec)
				pDecoder->pCodecFactory->apCodecs[i].codec->release(pDecoder->pCodecFactory->apCodecs[i].userData);

			pDecoder->pCodecFactory->apCodecs[i].codec = 0;
			pDecoder->pCodecFactory->apCodecs[i].userData = 0;

			for(j = 0; j < pDecoder->pCodecFactory->iNbAllCodecs; j++)
				if(Ewstrcmp(pDecoder->pCodecFactory->apAllCodecs[j]->szCodecURIName, szCodecURIName) == 0){
					j++;
					break;
				}

			if(j > 0)//security 
				for(; j < pDecoder->pCodecFactory->iNbAllCodecs; j++)
					pDecoder->pCodecFactory->apAllCodecs[j - 1] = pDecoder->pCodecFactory->apAllCodecs[j];
			return true;
		}

	return false;
}

EwInt getCodecInstanceID(EwDecoder *pDecoder, EwInt iPBDTypeID){

	EwInt i;

	if((pDecoder->pCodecFactory->iFirstAnonymousTypeID > -1) && (iPBDTypeID >= pDecoder->pCodecFactory->iFirstAnonymousTypeID)){

		return pDecoder->pCodecFactory->aCodecInstances[iPBDTypeID - pDecoder->pCodecFactory->iFirstAnonymousTypeID];
	}
	else{
		for(i = pDecoder->pCodecFactory->iNbMappings - 1; i > - 1; i--)
			if(pDecoder->pCodecFactory->aMappings[i].iFirstFatherTypeID	<= iPBDTypeID &&
			   pDecoder->pCodecFactory->aMappings[i].iLastBabyTypeID		>= iPBDTypeID)
			return pDecoder->pCodecFactory->aMappings[i].iCodecInstanceID;
	}
	return UNKNOWN_CODEC_MAPPING;

}

EwDecInstance* getCodec(EwDecoder* pDecoder, EwInt iInstanceID){
	return &pDecoder->pCodecFactory->apCodecs[iInstanceID];
}

void sendNewFUEvent(EwCodecFactory* cf){
	EwInt i;
	for(i = 0; i < cf->iNbCodecs; i++)
		if(!cf->apCodecs[i].codec)
			cf->apCodecs[i].codec->newFU(cf->apCodecs[i].userData);
}

void sendStartSkippableEvent(EwCodecFactory* cf){
	EwInt i;
	for(i = 0; i < cf->iNbCodecs; i++)
		if(!cf->apCodecs[i].codec && cf->apCodecs[i].codec->bContextual)
			cf->apCodecs[i].codec->startSkippablePart(cf->apCodecs[i].userData);
}

void sendEndSkippableEvent(EwCodecFactory* cf){
	EwInt i;
	for(i = 0; i < cf->iNbCodecs; i++)
		if(!cf->apCodecs[i].codec && cf->apCodecs[i].codec->bContextual)
			cf->apCodecs[i].codec->endSkippablePart(cf->apCodecs[i].userData);
}

void sendResetCodecs(EwCodecFactory* cf){
}
void sendFlushCodecs(EwCodecFactory* cf){
}

EwInt findAnonymousTypes(EwDecoder* p){
	EwInt type_id = 0, k;
	EwU8* ttnOffset = p->pPBD->pbyTypeTypeNameOffsetMap;

	p->pCodecFactory->iFirstAnonymousTypeID = -1;
	while(ttnOffset < p->pPBD->pbyNamespaceNamespaceNameOffsetMap){
		if(get(p->pPBD, ttnOffset, p->pPBD->byTypeNameOffsetSize) == 0){
			if(p->pCodecFactory->iFirstAnonymousTypeID == -1)
				p->pCodecFactory->iFirstAnonymousTypeID = type_id;
		}
		type_id++;
		ttnOffset = p->pPBD->pbyTypeTypeNameOffsetMap + type_id * p->pPBD->byTypeNameOffsetSize;
	}
	if(p->pCodecFactory->iFirstAnonymousTypeID == -1){/*no anonymous types*/
		p->pCodecFactory->iLastAnonymousTypeID = -1;
		Ewfree(p->pCodecFactory->aCodecInstances);
		p->pCodecFactory->aCodecInstances = 0;
	}
	else{
		p->pCodecFactory->iLastAnonymousTypeID = type_id - 1;

		Ewfree(p->pCodecFactory->aCodecInstances);
		if((p->pCodecFactory->iLastAnonymousTypeID - p->pCodecFactory->iFirstAnonymousTypeID + 1) > 0){
			p->pCodecFactory->aCodecInstances = (EwInt*)Ewmalloc(sizeof(EwInt) * 
				(p->pCodecFactory->iLastAnonymousTypeID - p->pCodecFactory->iFirstAnonymousTypeID + 1));

			if(!p->pCodecFactory->aCodecInstances)
				return EW_NOT_ENOUGH_MEMORY;
		}

		for(k = 0; k < (p->pCodecFactory->iLastAnonymousTypeID - p->pCodecFactory->iFirstAnonymousTypeID + 1); k++)
			p->pCodecFactory->aCodecInstances[k] = UNKNOWN_CODEC_MAPPING;
	}
	return EW_OK;
}
EwInt getParentTypeID(EwDecoder* pDecoder, EwU32 typeIndex){
	return ewget32(pDecoder->pPBD, pDecoder->pPBD->pbyAnonymousTypesTable + typeIndex * 4);
}



void executeCodec(EwBytecodeFunctionDecoder *pBFD, EwDecInstance* instance){
	instance->codec->decode(instance->userData, pBFD->hDecoderHandler, &pBFD->data, &pBFD->nativeID);

	pBFD->pPayloadListener->newData(pBFD->data, pBFD->nativeID, pBFD->hDecoderHandler);

	instance->codec->freeOutputBuffer(instance->userData, pBFD->data);
}


EwInt opcode_GT(void *hBFD, void *opcode_data){
	EwBytecodeFunctionDecoder *pBFD = (EwBytecodeFunctionDecoder*)hBFD;
	pBFD->buffers.parameter1=nextPC(pBFD->pPBD, &pBFD->pbyContext, pBFD->pPBD->byTypeIdSize);
		if(pBFD->elCodecInstance){
			executeCodec(pBFD, pBFD->elCodecInstance);
			pBFD->elCodecInstance = 0;
	}
	else{
		execute_function_id(pBFD, 
			get(pBFD->pPBD, pBFD->pPBD->pbyTypeFunctionMap+pBFD->buffers.parameter1*pBFD->pPBD->byFunctionIdSize, pBFD->pPBD->byFunctionIdSize)
			);
	}
	return EW_OK;
}
EwInt opcode_ST(void *hBFD, void *opcode_data){
	EwBytecodeFunctionDecoder *pBFD = (EwBytecodeFunctionDecoder*)hBFD;

	if(pBFD->elCodecInstance){
		executeCodec(pBFD, pBFD->elCodecInstance);
		pBFD->elCodecInstance = 0;
		pop_context(pBFD);
	}
	return EW_OK;
}

void setGetPBDSchemaIDFunction(EwCodecFactory *pCF, EwInt (*getPBDSchemaID)(EwDecoderHandler, EwInt)){
	pCF->getPBDSchemaID = getPBDSchemaID;
}

EwU32 registerCodecFactoryOpcodes(EwDecoder *pDecoder){

	if(registerOpcode(pDecoder->pFUDecoder,OPCODE_ST,
		opcode_ST, NULL)!=EW_OK){
		return !EW_OK;
	}
	if(registerOpcode(pDecoder->pFUDecoder,OPCODE_GT,
		opcode_GT, NULL)!=EW_OK){
		return !EW_OK;
	}

	return EW_OK;
}
