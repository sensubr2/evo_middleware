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


/**EwInterfaceFunctions class implementation
 * @file   EwInterfaceFunctions.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwDecoderInterface.h"
#include "EwDecoderMemoryManagerImpl.h"
#include "EwDecoder.h"
#include "EwVMTools.h"

#include <stdlib.h>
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

EwInt EwDecoderSetPayloadListener(EwDecoderHandler handler, EwDecoderPayloadListener *pListener) {
	if (!handler) 
		return EW_INVALID_ARGUMENT;
	((EwDecoder*)handler)->init.pPayloadListener = pListener;
	return EW_OK;
}

/**** Optimisation ****/
EwInt EwDecoderSetStackSize(EwDecoderHandler handler, EwU32 stackSize){
	EwUInt i;
	if(!handler)
		return EW_INVALID_ARGUMENT;
	if(stackSize <= ((EwDecoder*)handler)->buffers.iStackSize) 
		return EW_INVALID_OPERATION;
	((EwDecoder*)handler)->buffers.i = (EwU32)CUSTOM_MALLOC(stackSize);
	if(((EwDecoder*)handler)->buffers.i){
		for(i = 0; i < ((EwDecoder*)handler)->buffers.iStackSize;i++)
			((EwU8*)((EwDecoder*)handler)->buffers.i)[i] = ((EwDecoder*)handler)->buffers.pbyStack[i];
		CUSTOM_FREE(((EwDecoder*)handler)->buffers.pbyStack);
		((EwDecoder*)handler)->buffers.pbyStack = (EwU8*)((EwDecoder*)handler)->buffers.i;
		((EwDecoder*)handler)->buffers.iStackSize = stackSize;
		((EwDecoder*)handler)->init.pPayloadListener->warning(
			EW_WARNING_STACK_MEMORY_ALLOCATED,
			handler);
	}
	else
		return EW_NOT_ENOUGH_MEMORY;
	return EW_OK;
}

EwU32 EwDecoderGetStackSize(EwDecoderHandler handler){
	return ((EwDecoder*)handler)->buffers.iStackSize;
}

EwInt EwDecoderSetStringBufferSize(EwDecoderHandler handler, EwU32 stringBufferSize){
	if(!handler)
		return EW_INVALID_ARGUMENT;
	switch(setStringBufferSize(&((EwDecoder*)handler)->bitstream, stringBufferSize)){
		case BS_OK					:
			((EwDecoder*)handler)->init.pPayloadListener->warning(
				EW_WARNING_STRING_BUFFER_MEMORY_ALLOCATED,
				handler);
			return EW_OK;
		case BS_NOT_ENOUGH_MEMORY	:
			((EwDecoder*)handler)->init.pPayloadListener->warning(
				EW_WARNING_MEMORY_NOT_AVAILABLE, handler);
			return EW_NOT_ENOUGH_MEMORY;
		case BS_INVALID_OPERATION	:
		default	:
			return EW_INVALID_OPERATION;
	};
}

EwU32 EwDecoderGetStringBufferSize(EwDecoderHandler handler){
	return ((EwDecoder*)handler)->bitstream.iStringBufferSize;
}

/* Namespace Control */
EwChar*	EwDecoderGetLocalNameFromOffset(EwDecoderHandler handler, EwTableType eTableType, EwInt iOffset){
	if(!handler)
		return EW_LOCAL_NAME_NOT_FOUND;

	switch(eTableType){
		case EW_ELEMENT_NAMES:

			if(!((EwDecoder*)handler)->pbd.pbyElementNameTable)
				return EW_LOCAL_NAME_NOT_FOUND;
			return (EwChar*)(((EwDecoder*)handler)->pbd.pbyElementNameTable + iOffset);
		break;
		case EW_TYPE_NAMES:

			if(iOffset == EW_ANY_TYPE_NAME_OFFSET)
				return (EwChar*)EW_ANY_TYPE_NAME;

			if(!((EwDecoder*)handler)->pbd.pbyTypeNameTable)
				return EW_LOCAL_NAME_NOT_FOUND;
			return (EwChar*)(((EwDecoder*)handler)->pbd.pbyTypeNameTable + iOffset);
		break;
		case EW_ATTRIBUTE_NAMES:

			if(iOffset == EW_ANY_ATTRIBUTE_NAME_OFFSET)
				return (EwChar*)((EwDecoder*)handler)->bitstream.pStaticBuffer + 1;

			if(!((EwDecoder*)handler)->pbd.pbyAttributeNameTable)
				return EW_LOCAL_NAME_NOT_FOUND;
			return (EwChar*)(((EwDecoder*)handler)->pbd.pbyAttributeNameTable + iOffset);
		break;
		default:
			return EW_LOCAL_NAME_NOT_FOUND;
		break;
	}
}
EwChar*	EwDecoderGetQNameFromOffset(EwDecoderHandler handler, EwTableType eTableType, EwInt iOffset, EwChar *qnameBuffer){
	char* szPrefix;
	char* szLocalName;
	/* static char qnameBuffer[128]; */

	if(!handler)
		return EW_NULL;

	if(eTableType == EW_TYPE_NAMES && iOffset == EW_ANY_TYPE_NAME_OFFSET)
		return (EwChar*)EW_ANY_TYPE_NAME;

	szPrefix = (char*)EwDecoderGetPrefixFromNamespaceIndex(handler, EwDecoderGetNamespaceIndexFromOffset(handler, eTableType, iOffset));
	szLocalName = (char*)EwDecoderGetLocalNameFromOffset(handler, eTableType, iOffset);

	if (szPrefix == 0 || strlen(szPrefix) == 0){
		if(strlen(szLocalName) + 1 >= EW_MAX_QNAME_BUFFER_SIZE){
			return EW_NULL;
		}
		strcpy(qnameBuffer, szLocalName); 
	}
	else{
		strcpy(qnameBuffer, szPrefix); 
		strcat(qnameBuffer, ":"); 
		strcat(qnameBuffer, szLocalName); 
	}
	return qnameBuffer;
}
/* Get Prefix */
EwChar* EwDecoderGetPrefixFromNamespaceIndex(EwDecoderHandler handler, EwInt iNamespace){
	if(!handler)
		return EW_NULL;
	return (EwChar*)((EwDecoder*)handler)->pool.prefix[iNamespace];
}

/* Namespace index 0..(n-1). n is a number of namespaces. */
EwInt	EwDecoderGetNamespaceIndexFromOffset(EwDecoderHandler handler, EwTableType eTableType, EwInt iOffset){
	if(!handler)
		return EW_NAMESPACE_NOT_FOUND;
	switch(eTableType){
		case EW_ELEMENT_NAMES:

			if(!((EwDecoder*)handler)->pbd.pbyElementNameTable)
				return EW_NAMESPACE_NOT_FOUND;
			return *(((EwDecoder*)handler)->pbd.pbyElementNameTable + iOffset - 1);
		break;
		case EW_TYPE_NAMES:

			if(iOffset == EW_ANY_TYPE_NAME_OFFSET)
				return EW_NAMESPACE_NOT_FOUND;

			if(!((EwDecoder*)handler)->pbd.pbyTypeNameTable)
				return EW_NAMESPACE_NOT_FOUND;
			return *(((EwDecoder*)handler)->pbd.pbyTypeNameTable + iOffset - 1);
		break;
		case EW_ATTRIBUTE_NAMES:

			if(iOffset == EW_ANY_ATTRIBUTE_NAME_OFFSET)
				return (EwInt)(((EwDecoder*)handler)->bitstream.pStaticBuffer[0]);

			if(!((EwDecoder*)handler)->pbd.pbyAttributeNameTable)
				return EW_NAMESPACE_NOT_FOUND;
			return *(((EwDecoder*)handler)->pbd.pbyAttributeNameTable + iOffset - 1);
		break;
		default:
			return EW_NAMESPACE_NOT_FOUND;
		break;
	}
}

EwInt	EwDecoderGetNbNamespaces(EwDecoderHandler handler){
	if(!handler)
		return EW_INVALID_ARGUMENT;
	return ((EwDecoder*)handler)->pbd.byNumberOfNamespace + ((EwDecoder*)handler)->iNSCount;
}

/* Namespace index 0..(n-1). n is a number of namespaces. */
EwChar*	EwDecoderGetNamespaceNameFromIndex(EwDecoderHandler handler, EwInt iNamespace){
	if(!handler)
		return EW_NULL;
	if(iNamespace < ((EwDecoder*)handler)->pbd.byNumberOfNamespace)
		return (EwChar*)((EwDecoder*)handler)->pbd.pbyNamespaceNameTable + get(((EwDecoder*)handler)->pbd.pbyNamespaceNamespaceNameOffsetMap +
				iNamespace * ((EwDecoder*)handler)->pbd.byNamespaceNameOffsetSize, 
				((EwDecoder*)handler)->pbd.byNamespaceNameOffsetSize);
	else
		return ((EwDecoder*)handler)->bixNSList[iNamespace - ((EwDecoder*)handler)->pbd.byNumberOfNamespace];
}

EwDecoderInit* EwDecoderGetDecoderInit(EwDecoderHandler handler){
	return ((EwDecoder*)handler)->init.pInit;
}

EwInt EwDecoderSkipCurrentElement(EwDecoderHandler handler){
	#if CONFIG_FEATURE_SKIP == 1
	if(((EwDecoder*)handler)->status == EW_PARSING){
			if(((EwDecoder*)handler)->buffers.iSkipDepth == NO_SKIP_DEPTH){
				((EwDecoder*)handler)->buffers.iSkipDepth = ((EwDecoder*)handler)->buffers.iCurrentElementDepth;
				return EW_OK;
			}
	}
	#endif
	return EW_SKIP_IGNORED;
}

EwInt EwDecoderSkipCurrentFU(EwDecoderHandler handler){
	if(((EwDecoder*)handler)->status != EW_NO_DATA){
		((EwDecoder*)handler)->currentFU.bSkip = true;
		return EW_OK;
	}
	return EW_SKIP_IGNORED;
}

EwStatus EwDecoderGetStatus(EwDecoderHandler handler){
	return ((EwDecoder*)handler)->status;
}

EwInt EwDecoderGetOffsetFromLocalName(EwDecoderHandler handler, EwTableType eTableType, EwChar* szLocalName, EwChar* szURI){
	EwU8* start;
	EwU8* table;
	EwU8* end;
	EwU8* p;
	EwInt ns;

	if(!handler)
		return EW_INVALID_ARGUMENT;
	switch(eTableType){
		case EW_ELEMENT_NAMES:
			table = ((EwDecoder*)handler)->pbd.pbyElementNameTable;
			start = ((EwDecoder*)handler)->pbd.pbyElementNameTable + 1;
			break;
		case EW_TYPE_NAMES:
			table = ((EwDecoder*)handler)->pbd.pbyTypeNameTable;
			start = ((EwDecoder*)handler)->pbd.pbyTypeNameTable + 2;
			break;
		case EW_ATTRIBUTE_NAMES:
			table = ((EwDecoder*)handler)->pbd.pbyAttributeNameTable;
			start = ((EwDecoder*)handler)->pbd.pbyAttributeNameTable + 1;
			break;
		default:
			return EW_INVALID_ARGUMENT;
	}
	end = ((EwDecoder*)handler)->pbd.pbyNamespaceNameTable;
	/* find namespace */
	for(ns = 0; ns < ((EwDecoder*)handler)->pbd.byNumberOfNamespace; ns++)
		if(strcmp((char*)EwDecoderGetNamespaceNameFromIndex(handler, ns), (char*)szURI) == 0)
			break;
	if(ns == ((EwDecoder*)handler)->pbd.byNumberOfNamespace)
		return EW_INVALID_ARGUMENT;
	/* find local name */
	p = start;
	while(p < end){
		if(*(p - 1) == ns)
			if(strcmp((char*)szLocalName, (char*)p) == 0)
				return p - table;
		p +=strlen((char*)p) + 2;
	}
	return EW_INVALID_ARGUMENT;
}




void	EwDecoderSetUserData(EwDecoderHandler handler, void* pUserData){
	((EwDecoder*)handler)->pOwner = pUserData;
}


void*	EwDecoderGetUserData(EwDecoderHandler handler){
	return ((EwDecoder*)handler)->pOwner;
}





