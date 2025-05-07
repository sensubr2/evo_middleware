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
#include "EwCodecFactoryImpl.h"

#include "EwDecoderCodec.h"

#include "EwForwardCompatibilityImpl.h"

#include "EwDecoderMemoryManagerImpl.h"
#include "EwDecoderInterface.h"

#include "EwVMTools.h"
#include "EwPBD.h"

#include <string.h>
/*******************************************************************************/

/*******************************************************************************
 * Defines
 *******************************************************************************/

/*******************************************************************************
 * Statics & consts
 *******************************************************************************/


/*******************************************************************************
 * Functions
 *******************************************************************************/

/* Bitstream Reading Functions */
/* LokeshB: read cannot be overridden */
unsigned int binxml_read(EwDecoderHandler handler, int nbits){
	return readByte(&((EwDecoder*)handler)->bitstream, nbits);
}

unsigned int readBit(EwDecoderHandler handler){
	return readOneBit(&((EwDecoder*)handler)->bitstream);
}

unsigned int getBitstreamPosition(EwDecoderHandler handler){
	return getGlobalPositionInBits(&((EwDecoder*)handler)->bitstream);
}

void findAnonymousTypes(EwDecoder* p){
	EwInt type_id = 0, k;
	EwU8* ttnOffset = p->pbd.pbyTypeTypeNameOffsetMap;

	p->codecFactory.iFirstAnonymousTypeID = -1;
	while(ttnOffset < p->pbd.pbyNamespaceNamespaceNameOffsetMap){
		if(get(ttnOffset, p->pbd.byTypeNameOffsetSize) == 0){
			if(p->codecFactory.iFirstAnonymousTypeID == -1)
				p->codecFactory.iFirstAnonymousTypeID = type_id;
		}
		type_id++;
		ttnOffset = p->pbd.pbyTypeTypeNameOffsetMap + type_id * p->pbd.byTypeNameOffsetSize;
	}
	if(p->codecFactory.iFirstAnonymousTypeID == -1){/*no anonymous types*/
		p->codecFactory.iLastAnonymousTypeID = -1;
		CUSTOM_FREE(p->codecFactory.aCodecInstances);
		p->codecFactory.aCodecInstances = 0;
	}
	else{
		p->codecFactory.iLastAnonymousTypeID = type_id - 1;

		CUSTOM_FREE(p->codecFactory.aCodecInstances);
		p->codecFactory.aCodecInstances = (EwInt*)CUSTOM_MALLOC(sizeof(EwInt) * 
			(p->codecFactory.iLastAnonymousTypeID - p->codecFactory.iFirstAnonymousTypeID + 1));

		for(k = 0; k < (p->codecFactory.iLastAnonymousTypeID - p->codecFactory.iFirstAnonymousTypeID + 1); k++)
			p->codecFactory.aCodecInstances[k] = UNKNOWN_CODEC_MAPPING;
	}
}

EwInt getParentTypeID(EwDecoder* pDecoder, EwU32 typeIndex){
	return get32(pDecoder->pbd.pbyAnonymousTypesTable + typeIndex * 4);
}

/* Constrctor/Destructor */

/* on Decoder construction */
EwBool initCodecFactory(EwCodecFactory* cf){
	cf->iAllCodecsBufferSize = INIT_BUFFER_CODEC_FACTORY_SIZE;
	cf->iNbAllCodecs = 0;
	cf->iNbCodecs = 0;
	cf->iNbMappings = 0;
	cf->aMappings = 0;
	cf->apCodecs = 0;
	cf->apAllCodecs = (EwDecoderCodec**)CUSTOM_MALLOC(sizeof(EwDecoderCodec*) * cf->iAllCodecsBufferSize);
	cf->aCodecInstances = 0;
	cf->iFirstAnonymousTypeID = -1;
	cf->iLastAnonymousTypeID = -1;
	return cf->apAllCodecs != 0;
}

void removeDICodecs(EwCodecFactory* cf);
/* on Decoder Distruction*/
void releaseCodecFactory(EwCodecFactory* cf){
	CUSTOM_FREE(cf->aCodecInstances);
	CUSTOM_FREE(cf->apAllCodecs);
	cf->apAllCodecs = 0;
	cf->iAllCodecsBufferSize = 0;
	cf->iNbAllCodecs = 0;
	removeDICodecs(cf);
}

EwBool extendAllCodecsBuffer(EwCodecFactory* cf){
	EwInt i;
	EwDecoderCodec** tmp = (EwDecoderCodec**)CUSTOM_MALLOC(sizeof(EwDecoderCodec*) * cf->iAllCodecsBufferSize * 2);
	if(tmp == 0)
		return false;

	for(i = 0; i < cf->iNbAllCodecs; i++)
		tmp[i] = cf->apAllCodecs[i];

	CUSTOM_FREE(cf->apAllCodecs);
	cf->apAllCodecs = tmp;
	cf->iNbAllCodecs = 2 * cf->iNbAllCodecs;
	return true;
}

/* Register/Remove/Use codecs */

/* called when new decoder init is arrived */
void onNewDecoderInit(EwDecoder* p){
	EwInt iPBDSchemaID, i, j, k, iFatherAnonymous, fid;
	EwDecoderInit* di = p->init.pInit;

	findAnonymousTypes(p);

	/* Release Old */
	removeDICodecs(&p->codecFactory);

	p->codecFactory.iStrCodecInstanceID = UNKNOWN_CODEC_MAPPING;
	/* New structure of CodecFactory */
	p->codecFactory.iNbCodecs = di->iNbInstances;
	p->codecFactory.apCodecs = (EwDecInstance*)CUSTOM_MALLOC(sizeof(EwDecInstance) * p->codecFactory.iNbCodecs);

	p->codecFactory.iNbMappings = di->iNbMappings;
	p->codecFactory.aMappings = (EwDecMapping*)CUSTOM_MALLOC(sizeof(EwDecMapping) * p->codecFactory.iNbMappings);
	for(i = 0; i < p->codecFactory.iNbMappings; i++){
		p->codecFactory.aMappings[i].iCodecInstanceID = di->aMappings[i].iCodecInstanceID;
		iPBDSchemaID = getPBDSchemaID(p, di->aMappings[i].iSchemaID);
		if(iPBDSchemaID == UNKNOWN_SCHEMA){
				p->codecFactory.aMappings[i].iFirstFatherTypeID = UNKNOWN_TYPE;
				p->codecFactory.aMappings[i].iLastBabyTypeID	= UNKNOWN_TYPE;
		}
		else{
			/*calculate type_id limits */
			p->codecFactory.aMappings[i].iFirstFatherTypeID = getPBDTypeID(p, di->aMappings[i].iTypeID, iPBDSchemaID/*di->aMappings[i].iSchemaID*/);
			if(di->aMappings[i].bInheritable){
				p->codecFactory.aMappings[i].iLastBabyTypeID = p->codecFactory.aMappings[i].iFirstFatherTypeID 
					+ getNbAllSubtypes(p, p->codecFactory.aMappings[i].iFirstFatherTypeID);
				/* find all anonymous types associated with a given codec instance*/
				if(p->codecFactory.iFirstAnonymousTypeID > -1)
				for(k = p->codecFactory.iFirstAnonymousTypeID; k <= p->codecFactory.iLastAnonymousTypeID; k++){
					iFatherAnonymous = getParentTypeID(p, k - p->codecFactory.iFirstAnonymousTypeID);  
					if(p->codecFactory.aMappings[i].iFirstFatherTypeID <= iFatherAnonymous &&
						p->codecFactory.aMappings[i].iLastBabyTypeID >= iFatherAnonymous)
						p->codecFactory.aCodecInstances[k - p->codecFactory.iFirstAnonymousTypeID] = p->codecFactory.aMappings[i].iCodecInstanceID;
				}
			}
			else{/* non-inheritable */
				p->codecFactory.aMappings[i].iLastBabyTypeID	= p->codecFactory.aMappings[i].iFirstFatherTypeID;
			}
			/* find string codec */
			fid = get(p->pbd.pbyTypeFunctionMap+p->codecFactory.aMappings[i].iFirstFatherTypeID*p->pbd.byFunctionIdSize, p->pbd.byFunctionIdSize);
			if ((fid&0x1) && (fid>>1 == CODEC_UTF8))
				p->codecFactory.iStrCodecInstanceID = p->codecFactory.aMappings[i].iCodecInstanceID;
		}
	}

	/* All Codecs -> Codecs' Association */
	for(j = 0; j < p->codecFactory.iNbCodecs; j++){
		p->codecFactory.apCodecs[j].codec = 0;
		p->codecFactory.apCodecs[j].userData = 0;
		for(i = 0; i < p->codecFactory.iNbAllCodecs; i++)
			if(strcmp(di->aInstances[j].szURI, p->codecFactory.apAllCodecs[i]->szCodecURIName) == 0){
				p->codecFactory.apCodecs[j].codec = p->codecFactory.apAllCodecs[i];
				p->codecFactory.apCodecs[j].userData = p->codecFactory.apCodecs[j].codec->createCodecInstance(
						p->init.pInit->aInstances[j].szParameters,
						p->init.pInit->aInstances[j].iParamLength
						);
				break;
			}
	}
}

void removeDICodecs(EwCodecFactory* cf){
	EwInt i;
	for(i = 0; i < cf->iNbCodecs; i++)
		/* call release codec*/
		if(cf->apCodecs[i].codec)
			cf->apCodecs[i].codec->release(cf->apCodecs[i].userData);
	cf->iNbCodecs = 0;
	CUSTOM_FREE(cf->apCodecs);
	cf->apCodecs = 0;
	cf->iNbMappings = 0;
	CUSTOM_FREE(cf->aMappings);
	cf->aMappings = 0;
}

EwBool saveCodec(EwCodecFactory* cf, EwDecoderCodec* decodingCodec){
	EwInt i;
	for(i = 0; i < cf->iNbAllCodecs; i++)
		if(strcmp(cf->apAllCodecs[i]->szCodecURIName, decodingCodec->szCodecURIName) == 0){
			cf->apAllCodecs[i] = decodingCodec;
			return true;
		}
	/* if it's not found between already saved codecs*/
	if(cf->iNbAllCodecs >= cf->iAllCodecsBufferSize)
		if(!extendAllCodecsBuffer(cf))
			return false;
	cf->apAllCodecs[cf->iNbAllCodecs] = decodingCodec;
	cf->iNbAllCodecs++;
	return true;
}

/** Returns CodecInstanceID
 */
#define p ((EwDecoder*)handler)
EwInt EwDecoderRegisterCodec(EwDecoderHandler handler, EwDecoderCodec* decodingCodec){
	EwInt i;
	if(handler == 0)
		return EW_INVALID_ARGUMENT;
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

	/* save in all codecs */
	if(!saveCodec(&p->codecFactory, decodingCodec))
		return EW_NOT_ENOUGH_MEMORY;

	/* associate with Decoder Init Codecs */
	for(i = 0; i < p->codecFactory.iNbCodecs; i++)
		if(strcmp(p->init.pInit->aInstances[i].szURI, decodingCodec->szCodecURIName) == 0){
			p->codecFactory.apCodecs[i].codec = decodingCodec;
			p->codecFactory.apCodecs[i].userData = p->codecFactory.apCodecs[i].codec->createCodecInstance(
						p->init.pInit->aInstances[i].szParameters,
						p->init.pInit->aInstances[i].iParamLength
						);
		}

	return EW_OK;
}
#undef p

#define p ((EwDecoder*)handler)
void EwDecoderRemoveAllCodecs(EwDecoderHandler handler){
	EwInt i;
	EwCodecFactory* cf;
	if(handler == 0)
		return;

	cf = &p->codecFactory;

	/* remove registered codecs array : no more registered codecs*/
	CUSTOM_FREE(cf->apAllCodecs);
	cf->apAllCodecs = 0;
	cf->iAllCodecsBufferSize = 0;
	cf->iNbAllCodecs = 0;

	/* structure of DICodecs is not changed */
	for(i = 0; i < p->codecFactory.iNbCodecs; i++){
		/* call release codec*/
		if(p->codecFactory.apCodecs[i].codec)
			p->codecFactory.apCodecs[i].codec->release(p->codecFactory.apCodecs[i].userData);

		p->codecFactory.apCodecs[i].codec = 0;
		p->codecFactory.apCodecs[i].userData = 0;
	}
}
#undef p

#define p ((EwDecoder*)handler)
EwBool EwDecoderRemoveCodec(EwDecoderHandler handler, EwChar* szCodecURIName){
	EwInt i, j;
	if(handler == 0)
		return false;
	
	for(i = 0; i < p->codecFactory.iNbCodecs; i++)
		if(strcmp(p->init.pInit->aInstances[i].szURI, szCodecURIName) == 0){
			/* call release codec*/
			if(p->codecFactory.apCodecs[i].codec)
				p->codecFactory.apCodecs[i].codec->release(p->codecFactory.apCodecs[i].userData);

			p->codecFactory.apCodecs[i].codec = 0;
			p->codecFactory.apCodecs[i].userData = 0;

			for(j = 0; j < p->codecFactory.iNbAllCodecs; j++)
				if(strcmp(p->codecFactory.apAllCodecs[j]->szCodecURIName, szCodecURIName) == 0){
					j++;
					break;
				}

			if(j > 0)/*security */
				for(; j < p->codecFactory.iNbAllCodecs; j++)
					p->codecFactory.apAllCodecs[j - 1] = p->codecFactory.apAllCodecs[j];
			return true;
		}

	return false;
}
#undef p

/* Access to registered codecs */
EwInt getCodecInstanceID(EwDecoder* p, EwInt iPBDTypeID){
	EwInt i;

	if((p->codecFactory.iFirstAnonymousTypeID > -1) && (iPBDTypeID >= p->codecFactory.iFirstAnonymousTypeID)){/*Anonymous Type ID*/
		/* contains UNKNOWN_CODEC_MAPPING if no associated codec instance */
		return p->codecFactory.aCodecInstances[iPBDTypeID - p->codecFactory.iFirstAnonymousTypeID];
	}
	else{
		for(i = p->codecFactory.iNbMappings - 1; i > - 1; i--)
			if(p->codecFactory.aMappings[i].iFirstFatherTypeID	<= iPBDTypeID &&
			   p->codecFactory.aMappings[i].iLastBabyTypeID		>= iPBDTypeID)
			return p->codecFactory.aMappings[i].iCodecInstanceID;
	}
	return UNKNOWN_CODEC_MAPPING;
}

EwDecInstance* getCodec(EwDecoder* p, EwInt iInstanceID){
	return &p->codecFactory.apCodecs[iInstanceID];
}

/* Events generation helpers*/

void sendNewFUEvent(EwCodecFactory* cf){
	EwInt i;
	for(i = 0; i < cf->iNbCodecs; i++)
		if(cf->apCodecs[i].codec)
			cf->apCodecs[i].codec->newFU(cf->apCodecs[i].userData);
}

void sendStartSkippableEvent(EwCodecFactory* cf){
	EwInt i;
	for(i = 0; i < cf->iNbCodecs; i++)
		if(cf->apCodecs[i].codec && cf->apCodecs[i].codec->bContextual)
			cf->apCodecs[i].codec->startSkippablePart(cf->apCodecs[i].userData);
}

void sendEndSkippableEvent(EwCodecFactory* cf){
	EwInt i;
	for(i = 0; i < cf->iNbCodecs; i++)
		if(cf->apCodecs[i].codec && cf->apCodecs[i].codec->bContextual)
			cf->apCodecs[i].codec->endSkippablePart(cf->apCodecs[i].userData);
}
