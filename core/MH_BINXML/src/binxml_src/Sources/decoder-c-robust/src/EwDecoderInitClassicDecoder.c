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


/**EwDecoderInit class implementation
 * @file   EwDecoderInit.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwDecoderInit.h"
#include "EwDecoderInitCodecInterpreter.h"
#include "EwOSAL_memory.h"
#include "EwCustomisationManagerImpl.h"
#include "EwPathDecoder.h"
/*******************************************************************************
 * Defines
 *******************************************************************************/


/*******************************************************************************
 * Statics & consts
 *******************************************************************************/


/*******************************************************************************
 * Implementation
 *******************************************************************************/

EwU32 di_vlc8(EwU8* buffer,  EwInt* pos, EwInt iSize, EwInt *errCode) {
	EwU32 result = 0;
	EwU32 flag = 0;
	do{
		if(*pos >= iSize){
			*errCode = -1;
			return 0;
		}
		flag = buffer[(*pos)++];
		result = (result <<7 ) | (flag&127);
	}while(flag&128);
	return result;
}

EwU32 di_byte(EwU8* buffer, EwInt* pos, EwInt iSize, EwInt *errCode){
	if(*pos >= iSize){
		*errCode = -1;
		return 0;
	}

	return buffer[(*pos)++];
}

EwU8* di_utf8(EwU8* buffer, EwInt* pos, EwInt iSize, EwInt *errCode){
	EwU8* pStr;
	EwU32 utflen = 0; 
	EwU32 i = 0;

	utflen=di_vlc8(buffer, pos, iSize, errCode);
	
	pStr = (EwU8*)Ewmalloc(utflen + 1);
	if(!pStr){
		*errCode = EW_NOT_ENOUGH_MEMORY;
		return EW_NULL;
	}

	for (i = 0; i < utflen; i++) 
		pStr[i] = (EwU8)di_byte(buffer, pos, iSize, errCode);
	if(*errCode != 0)
		return EW_NULL;
	pStr[utflen] = 0;
	return pStr;
}

EwU8* di_utf8NoZero(EwU8* buffer, EwInt* pos, EwU32* length, EwInt iSize, EwInt *errCode){
	EwU8* pStr;
	EwU32 i = 0;

	*length=di_vlc8(buffer, pos, iSize, errCode);
	pStr = (EwU8*)Ewmalloc(*length + 1);
	if(!pStr){
		*errCode = EW_NOT_ENOUGH_MEMORY;
		return EW_NULL;
	}
	for (i = 0; i < *length; i++) 
		pStr[i] = (EwU8)di_byte(buffer, pos, iSize, errCode);

	if(*errCode != 0)
		return EW_NULL;

	return pStr;
}


int initDecoderInitWithBuffer(EwDecoderInit *pDecoderInit, EwU8* buffer, EwInt iInitbufferSize, EwPBD *pPBD){
	EwInt k;
	EwInt pos = 0;
	EwInt errcode = 0;
	EwInt* p;
	p = &pos;

	pDecoderInit->iSystemsProfileLevelIndication = di_vlc8(buffer, p, iInitbufferSize, &errcode);
	pDecoderInit->iUnitSizeCode = (0x11100000&di_byte(buffer, p, iInitbufferSize, &errcode))>>5;

	pDecoderInit->iNbSchemas = di_vlc8(buffer, p, iInitbufferSize, &errcode);
	if(pDecoderInit->iNbSchemas){
		pDecoderInit->schemas = (EwSchemaDesc*)Ewmalloc(pDecoderInit->iNbSchemas * sizeof(EwSchemaDesc));
		for(k = 0; k < pDecoderInit->iNbSchemas; k++){
 			pDecoderInit->schemas[k].szURI = (EwChar*)di_utf8(buffer, p, iInitbufferSize, &errcode);
 			pDecoderInit->schemas[k].szLocationHint = (EwChar*)di_utf8(buffer, p, iInitbufferSize, &errcode);
			if(!(pDecoderInit->iSystemsProfileLevelIndication == BinXML_NoZlib4 || 
				pDecoderInit->iSystemsProfileLevelIndication == BinXML_Zlib4))
					di_vlc8(buffer, p, iInitbufferSize, &errcode); 
		}
	}
	else
		pDecoderInit->schemas = 0;

	if(pDecoderInit->iNbSchemas > 1){
		pDecoderInit->iNbNamespaces = di_vlc8(buffer, p, iInitbufferSize, &errcode);
		if(pDecoderInit->iNbNamespaces)
			pDecoderInit->aSchemaIDs = (EwInt*)Ewmalloc(pDecoderInit->iNbNamespaces *sizeof(EwInt));
		for(k = 0; k < pDecoderInit->iNbNamespaces; k++)
			pDecoderInit->aSchemaIDs[k] = di_vlc8(buffer, p, iInitbufferSize, &errcode);
	}
	else{
		pDecoderInit->iNbNamespaces = 0;
		pDecoderInit->aSchemaIDs = 0;
	}

	if(pDecoderInit->iSystemsProfileLevelIndication == BinXML_NoZlib4 || 
		pDecoderInit->iSystemsProfileLevelIndication == BinXML_Zlib4){
		if(readDecoderInitCodecPart(pDecoderInit, buffer, p, iInitbufferSize, &errcode)!=EW_OK)
			return !EW_OK;
	}
	else{
		pDecoderInit->iNbInstances	= 0;
		pDecoderInit->aInstances	= 0;
		pDecoderInit->iNbMappings	= 0;
		pDecoderInit->aMappings	= 0;
	}
	
	pDecoderInit->iInitialDescription_Length = di_vlc8(buffer, p, iInitbufferSize, &errcode);

	return EW_OK;
}


EwDecoderInitHandler loadDecoderInitFromBuffer(EwU8* buffer, EwInt iBufferSize, EwPBD* pPBD, EwInt (*getPBDSchemaID)(EwDecoderHandler, EwInt), EwDecoderHandler hDecoderHandler){
	EwDecoderInit* pInit;

	if(!buffer)
		return NULL;

	pInit = (EwDecoderInit*)Ewmalloc(sizeof(EwDecoderInit));
	if(!pInit)
		return NULL;

	if(initDecoderInitWithBuffer(pInit, buffer, iBufferSize, pPBD)!=EW_OK){
		Ewfree(pInit);
		return NULL;
	}

	return pInit;
}


void clearDecoderInit(EwDecoderInit* pInit){
	EwInt k;

	for(k = 0; k < pInit->iNbSchemas; k++){
 		Ewfree(pInit->schemas[k].szURI);
 		Ewfree(pInit->schemas[k].szLocationHint);
	}
	Ewfree(pInit->schemas);

	Ewfree(pInit->aSchemaIDs);

	for(k = 0; k < pInit->iNbInstances; k++){
 		Ewfree(pInit->aInstances[k].szURI);
 		Ewfree(pInit->aInstances[k].szParameters);
	}
	Ewfree(pInit->aInstances);

	Ewfree(pInit->aMappings);
}

void releaseDecoderInit(EwDecoderInitHandler pInit){
	if(!pInit)	return;

	clearDecoderInit((EwDecoderInit*)pInit);
	Ewfree(pInit);
}

EwInt EwDecoderResetInitBuffer(EwDecoderHandler hDecoderHandler, EwByte* pInitBuffer, EwInt iBufferSize){

	if(!hDecoderHandler ||!pInitBuffer)
		return EW_INVALID_ARGUMENT;

	if(((EwDecoder*)hDecoderHandler)->pDecoderInit)
		clearDecoderInit(((EwDecoder*)hDecoderHandler)->pDecoderInit);


	if(initDecoderInitWithBuffer(((EwDecoder*)hDecoderHandler)->pDecoderInit, (EwU8*)pInitBuffer, iBufferSize, ((EwDecoder*)hDecoderHandler)->pPBD)!=EW_OK)
		return EW_INVALID_ARGUMENT;

	if(((EwDecoderInit*)((EwDecoder*)hDecoderHandler)->pDecoderInit)->iNbSchemas > 1)
		setPathDecoderSchemaNumber(((EwDecoder*)hDecoderHandler)->pPathDecoder, ((EwDecoderInit*)((EwDecoder*)hDecoderHandler)->pDecoderInit)->iNbSchemas);

	return EW_OK;
}


EwInt EwDecoderGetNumberOfFragmentType(EwDecoderHandler hDecoderHandler){
	return -1;
}

EwChar * EwDecoderGetXPathFromFragmentID(EwDecoderHandler hDecoderHandler, EwInt iFragmentID){
	return NULL;
}

void setGetPBDSchemaIDFunctionForDI(EwDecoderInitHandler pDecoderInit, EwInt (*getPBDSchemaID)(EwDecoderHandler, EwInt),EwDecoderHandler hDecoderHandler){
}
EwBaseDecoderInitHandler getBaseDecoderInitHandler(EwDecoderInitHandler hBaseDecoderInit){
	return (EwBaseDecoderInitHandler*)hBaseDecoderInit;
}
