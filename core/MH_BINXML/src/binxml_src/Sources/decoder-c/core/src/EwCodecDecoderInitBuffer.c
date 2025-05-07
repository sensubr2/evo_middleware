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


/**EwCodecDecoderInitBuffer class implementation
 * @file   EwCodecDecoderInitBuffer.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwCodecDecoderInitBuffer.h"
/*******************************************************************************/
#include "EwDecoderMemoryManagerImpl.h"
/*******************************************************************************
 * Defines
 *******************************************************************************/


/*******************************************************************************
 * Statics & consts
 *******************************************************************************/


/*******************************************************************************
 * Implementation
 *******************************************************************************/
EwU32 vlc8(EwU8* buffer, EwInt* pos) {
	EwU32 result = 0;
	EwU32 flag = 0;
	do{
		flag = buffer[(*pos)++];
		result = (result <<7 ) | (flag&127);
	}while(flag&128);
	return result;
}

EwU32 byte(EwU8* buffer, EwInt* pos){
	return buffer[(*pos)++];
}

/* Returns UTF-8 '\0' terminated string*/
EwU8* utf8(EwU8* buffer, EwInt* pos){
	EwU8* pStr;
	EwU32 utflen = 0; 
	EwU32 i = 0;

	utflen=vlc8(buffer, pos);
	pStr = (EwU8*)CUSTOM_MALLOC(utflen + 1);
	for (i = 0; i < utflen; i++) 
		pStr[i] = (EwU8)byte(buffer, pos);
	pStr[utflen] = 0;
	return pStr;
}

/* Returns UTF-8 without '\0' terminated string*/
EwU8* utf8NoZero(EwU8* buffer, EwInt* pos, EwU32* length){
	EwU8* pStr;
	EwU32 i = 0;

	*length=vlc8(buffer, pos);
	pStr = (EwU8*)CUSTOM_MALLOC(*length + 1);
	for (i = 0; i < *length; i++) 
		pStr[i] = (EwU8)byte(buffer, pos);
	return pStr;
}

EwDecoderInit* loadCodecDecoderInitFromBuffer(EwU8* buffer){
	EwInt k;
	EwInt pos = 0;
	EwInt* p;
	EwDecoderInit* pInit;
	p = &pos;
	/*create*/
	pInit = (EwDecoderInit*)CUSTOM_MALLOC(sizeof(EwDecoderInit));
	/*decode*/
	/* BAZAR */
	pInit->iSystemsProfileLevelIndication = vlc8(buffer, p);		/*SystemsProfileLevelIndication*/
	pInit->iUnitSizeCode = (0x11100000&byte(buffer, p))>>5;	/*UnitSizeCode*/

	/* SCHEMAS */
	pInit->iNbSchemas = vlc8(buffer, p);
	if(pInit->iNbSchemas){
		pInit->aSchemas = (EwSchemaDesc*)CUSTOM_MALLOC(pInit->iNbSchemas * sizeof(EwSchemaDesc));
		for(k = 0; k < pInit->iNbSchemas; k++){/* for each schema */
 			pInit->aSchemas[k].szURI = (EwChar*)utf8(buffer, p);/*URI*/
 			pInit->aSchemas[k].szLocationHint = (EwChar*)utf8(buffer, p);/*location hint*/
			if(!(pInit->iSystemsProfileLevelIndication == BinXML_NoZlib4 || 
				pInit->iSystemsProfileLevelIndication == BinXML_Zlib4))
					vlc8(buffer, p); 
		}
	}
	else
		pInit->aSchemas = 0;

	/* NAMESPACE REPARTITION BETWEEN SCHEMAS */
	if(pInit->iNbSchemas > 1){
		/* Read Schema IDs for namespaces */
		pInit->iNbNamespaces = vlc8(buffer, p);
		pInit->aSchemaIDs = (EwInt*)CUSTOM_MALLOC(pInit->iNbNamespaces *sizeof(EwInt));
		for(k = 0; k < pInit->iNbNamespaces; k++)
			pInit->aSchemaIDs[k] = vlc8(buffer, p);
	}
	else{
		pInit->iNbNamespaces = 0;
		pInit->aSchemaIDs = 0;
	}

	if(pInit->iSystemsProfileLevelIndication == BinXML_NoZlib4 || 
		pInit->iSystemsProfileLevelIndication == BinXML_Zlib4){

		/* CODEC INSTANCES */
		pInit->iNbInstances = vlc8(buffer, p);
		if(pInit->iNbInstances){
			pInit->aInstances = (EwCodecInstance*)CUSTOM_MALLOC(pInit->iNbInstances * sizeof(EwCodecInstance));
			for(k = 0; k < pInit->iNbInstances; k++){/* for each schema */
 				pInit->aInstances[k].szURI = (EwChar*)utf8(buffer, p);
 				pInit->aInstances[k].szParameters = (EwChar*)utf8NoZero(buffer, p, &pInit->aInstances[k].iParamLength);
			}
		}
		else
			pInit->aInstances = 0;

		/* INSTANCES MAPPING */
		pInit->iNbMappings = vlc8(buffer, p);
		if(pInit->iNbMappings){
			pInit->aMappings = (EwCodecMapping*)CUSTOM_MALLOC(pInit->iNbMappings * sizeof(EwCodecMapping));
			for(k = 0; k < pInit->iNbMappings; k++){/* for each schema */
 				pInit->aMappings[k].iCodecInstanceID = vlc8(buffer, p);
 				pInit->aMappings[k].iSchemaID		 = vlc8(buffer, p);
 				pInit->aMappings[k].iTypeID			 = vlc8(buffer, p);
 				pInit->aMappings[k].bInheritable	 = ((0x00000080 & byte(buffer, p)) >> 7) == 1;
			}
		}
		else
			pInit->aMappings = 0;
	}
	else{
		pInit->iNbInstances	= 0;
		pInit->aInstances	= 0;
		pInit->iNbMappings	= 0;
		pInit->aMappings	= 0;
	}

	pInit->iInitialDescription_Length = vlc8(buffer, p);/*initial description length = should be 0*/
	/*
	here read a Container. In the current version it is absent.
	*/
	return pInit;
}

void releaseCodecDecoderInit(EwDecoderInit* pInit){
	EwInt k;

	if(!pInit)	return;
	/* SCHEMAS */
	for(k = 0; k < pInit->iNbSchemas; k++){
 		CUSTOM_FREE(pInit->aSchemas[k].szURI);
 		CUSTOM_FREE(pInit->aSchemas[k].szLocationHint);
	}
	CUSTOM_FREE(pInit->aSchemas);

	/* NAMESPACE REPARTITION BETWEEN SCHEMAS */
	CUSTOM_FREE(pInit->aSchemaIDs);

	/* CODEC INSTANCES */
	for(k = 0; k < pInit->iNbInstances; k++){
 		CUSTOM_FREE(pInit->aInstances[k].szURI);
 		CUSTOM_FREE(pInit->aInstances[k].szParameters);
	}
	CUSTOM_FREE(pInit->aInstances);

	/* INSTANCES MAPPING */
	CUSTOM_FREE(pInit->aMappings);

	/*release structure*/
	CUSTOM_FREE(pInit);
}
