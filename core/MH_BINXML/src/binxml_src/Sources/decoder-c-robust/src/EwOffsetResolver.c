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


/**EwOffsetResolver class implementation
 * @file   EwOffsetResolver.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwOSAL_string.h"
#include "EwOSAL_memory.h"
#include "EwConfig.h"
#include "EwVMTools.h"
#include "EwOffsetResolver.h"
#include "EwOffsetResolverCM.h"
#include "EwOffsetResolverImpl.h"
#include "EwCustomisationManagerImpl.h"
#include "EwPrefixMapper.h"
#include "EwPBD.h"
#ifdef _ANY_OFFSET_RESOLVER_
#include "EwAnyOffsetResolverImpl.h"
#endif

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

EwOffsetResolverHandler createOffsetResolver(EwPBD *pPBD){
	EwOffsetResolver *pOffsetResolver = (EwOffsetResolver*)Ewmalloc(sizeof(EwOffsetResolver));
	if(!pOffsetResolver)
		return NULL;

	pOffsetResolver->pbyAttributeNameTable = pPBD->pbyAttributeNameTable;
	pOffsetResolver->pbyConstantDataTable = pPBD->pbyConstantDataTable;
	pOffsetResolver->pbyElementNameTable = pPBD->pbyElementNameTable;
	pOffsetResolver->pbyTypeNameTable = pPBD->pbyTypeNameTable;
	pOffsetResolver->pbyNamespaceNameTable = pPBD->pbyNamespaceNameTable;
	
	pOffsetResolver->pbyNamespaceNamespaceNameOffsetMap = pPBD->pbyNamespaceNamespaceNameOffsetMap;
	pOffsetResolver->byNamespaceNameOffsetSize = pPBD->byNamespaceNameOffsetSize;
	pOffsetResolver->byNumberOfNamespace = pPBD->byNumberOfNamespace;
	
	return pOffsetResolver;
}

void releaseOffsetResolver(EwOffsetResolverHandler pOffsetResolver){
	if(pOffsetResolver)
		Ewfree(pOffsetResolver);
}

EwChar*	EwDecoderGetLocalNameFromOffset(EwDecoderHandler hDecoderHandler, EwTableType eTableType, EwInt iOffset){
	EwU8* nm;

	EwOffsetResolver *pOffsetResolver = ((EwDecoder*)hDecoderHandler)->pOffsetResolver;

	if(!pOffsetResolver)
		return EW_LOCAL_NAME_NOT_FOUND;

	switch(eTableType){
		case EW_ELEMENT_NAMES:
			if(iOffset == EW_ANY_TYPE_NAME_OFFSET)
#ifdef _ANY_OFFSET_RESOLVER_
				return EwDecoderGetANYLocalNameFromOffset(hDecoderHandler);
#else
				return EW_LOCAL_NAME_NOT_FOUND;
#endif


			if(!pOffsetResolver->pbyElementNameTable)
				return EW_LOCAL_NAME_NOT_FOUND;

			nm = pOffsetResolver->pbyElementNameTable + iOffset;
#ifdef __ROBUSTNESS__
			if((EwInt)((EwDecoder*)hDecoderHandler)->pPBD->pStart <= (EwInt)nm && (EwInt)((EwDecoder*)hDecoderHandler)->pPBD->pEnd > (EwInt)nm)
				return (EwChar*)nm;
			else
				return NULL;
#else
			return (EwChar*)nm;
#endif
		break;
		case EW_TYPE_NAMES:

			if(iOffset == EW_ANY_TYPE_NAME_OFFSET)
				return (EwChar*)EW_ANY_TYPE_NAME;

			if(!pOffsetResolver->pbyTypeNameTable)
				return EW_LOCAL_NAME_NOT_FOUND;

			nm = (pOffsetResolver->pbyTypeNameTable + iOffset);
#ifdef __ROBUSTNESS__

			if((EwInt)((EwDecoder*)hDecoderHandler)->pPBD->pStart <= (EwInt)nm && (EwInt)((EwDecoder*)hDecoderHandler)->pPBD->pEnd > (EwInt)nm)
				return (EwChar*)nm;
			else
				return NULL;
#else
			return (EwChar*)nm;
#endif

		break;
		case EW_ATTRIBUTE_NAMES:

			if(iOffset == EW_ANY_ATTRIBUTE_NAME_OFFSET)
#ifdef _ANY_OFFSET_RESOLVER_
				return EwDecoderGetANYLocalNameFromOffset(hDecoderHandler);
#else
				return EW_LOCAL_NAME_NOT_FOUND;
#endif
			if(!pOffsetResolver->pbyAttributeNameTable)
				return EW_LOCAL_NAME_NOT_FOUND;
			nm = pOffsetResolver->pbyAttributeNameTable + iOffset;
#ifdef __ROBUSTNESS__

			if((EwInt)((EwDecoder*)hDecoderHandler)->pPBD->pStart <= (EwInt)nm && (EwInt)((EwDecoder*)hDecoderHandler)->pPBD->pEnd > (EwInt)nm)
				return (EwChar*)nm;
			else
				return NULL;
#else
			return (EwChar*)nm;
#endif

		break;
		default:
			return EW_LOCAL_NAME_NOT_FOUND;
		break;
	}
}

EwChar* EwDecoderGetQNameFromOffset(EwDecoderHandler hDecoderHandler, EwTableType eTableType, EwInt iOffset){
	char* szPrefix;
	char* szLocalName;
	static char qnameBuffer[128];

	if(!hDecoderHandler)
		return EW_NULL;
	if(eTableType == EW_TYPE_NAMES && iOffset == EW_ANY_TYPE_NAME_OFFSET)
		return (EwChar*)EW_ANY_TYPE_NAME;
	szPrefix = (char*)EwDecoderGetPrefixFromNamespaceIndex(hDecoderHandler, EwDecoderGetNamespaceIndexFromOffset(hDecoderHandler, eTableType, iOffset));
	szLocalName = (char*)EwDecoderGetLocalNameFromOffset(hDecoderHandler, eTableType, iOffset);

	if(!szLocalName)
		return EW_NULL;

	if (szPrefix == 0 || Ewstrlen(szPrefix) == 0){
		if(Ewstrlen(szLocalName) + 1 >= 128){
			return EW_NULL;
		}
		Ewstrcpy(qnameBuffer, szLocalName); 
	}
	else{
		if(Ewstrlen(szPrefix) + 1 + Ewstrlen(szLocalName) + 1 >= 128){
			return EW_NULL;
		}

		Ewstrcpy(qnameBuffer, szPrefix); 
		Ewstrcat(qnameBuffer, ":"); 
		Ewstrcat(qnameBuffer, szLocalName); 
	}
	return qnameBuffer;
}

EwInt	EwDecoderGetNamespaceIndexFromOffset(EwDecoderHandler hDecoderHandler, EwTableType eTableType, EwInt iOffset){
	EwOffsetResolver *pOffsetResolver = ((EwDecoder*)hDecoderHandler)->pOffsetResolver;
	EwChar *nm;// = -1;

	if(!pOffsetResolver)
		return EW_NAMESPACE_NOT_FOUND;
	switch(eTableType){
		case EW_ELEMENT_NAMES:

			if(!pOffsetResolver->pbyElementNameTable)
				return EW_NAMESPACE_NOT_FOUND;

			if(iOffset==-1)
				#ifdef _ANY_OFFSET_RESOLVER_
					return EwDecoderGetANYNamespaceIndexFromOffset(hDecoderHandler);
				#else
					return -1;
				#endif
			nm = (char*)(((EwDecoder*)hDecoderHandler)->pPBD->pbyElementNameTable + iOffset - 1);
#ifdef __ROBUSTNESS__
			if((EwInt)((EwDecoder*)hDecoderHandler)->pPBD->pStart <= (EwInt)nm && (EwInt)((EwDecoder*)hDecoderHandler)->pPBD->pEnd > (EwInt)nm)
				return *nm;
			else
				return EW_NAMESPACE_NOT_FOUND;
#else
			return *nm;
#endif


		break;
		case EW_TYPE_NAMES:

			if(iOffset == EW_ANY_TYPE_NAME_OFFSET)
				return EW_NAMESPACE_NOT_FOUND;

			if(!pOffsetResolver->pbyTypeNameTable)
				return EW_NAMESPACE_NOT_FOUND;
			nm = (char*)(pOffsetResolver->pbyTypeNameTable + iOffset - 1);
#ifdef __ROBUSTNESS__
			if((EwInt)((EwDecoder*)hDecoderHandler)->pPBD->pStart <= (EwInt)nm && (EwInt)((EwDecoder*)hDecoderHandler)->pPBD->pEnd > (EwInt)nm)
				return *nm;
			else
				return EW_NAMESPACE_NOT_FOUND;
#else
			return *nm;
#endif

		break;
		case EW_ATTRIBUTE_NAMES:

			if(iOffset == EW_ANY_ATTRIBUTE_NAME_OFFSET)
				#ifdef _ANY_OFFSET_RESOLVER_
					return EwDecoderGetANYNamespaceIndexFromOffset(hDecoderHandler);
				#else
					return EW_NAMESPACE_NOT_FOUND;
				#endif
			if(!pOffsetResolver->pbyAttributeNameTable)
				return EW_NAMESPACE_NOT_FOUND;
			nm = (char*)pOffsetResolver->pbyAttributeNameTable + iOffset - 1;
#ifdef __ROBUSTNESS__
			if((EwInt)((EwDecoder*)hDecoderHandler)->pPBD->pStart <= (EwInt)nm && (EwInt)((EwDecoder*)hDecoderHandler)->pPBD->pEnd > (EwInt)nm)
				return *nm;
			else
				return EW_NAMESPACE_NOT_FOUND;
#else
			return *nm;
#endif

		break;
		default:
			return EW_NAMESPACE_NOT_FOUND;
		break;
	}
}

EwInt	EwDecoderGetNbNamespaces(EwDecoderHandler hDecoderHandler){
	if(!hDecoderHandler)
		return EW_INVALID_ARGUMENT;

	#ifdef _ANY_OFFSET_RESOLVER_
		return ((EwDecoder*)hDecoderHandler)->pOffsetResolver->byNumberOfNamespace + EwDecoderGetNbANYNamespace(hDecoderHandler);
	#else
		return ((EwDecoder*)hDecoderHandler)->pOffsetResolver->byNumberOfNamespace;
	#endif
}

EwChar*	EwDecoderGetNamespaceNameFromIndex(EwDecoderHandler hDecoderHandler, EwInt iNamespace){

	EwU8* nsn = EW_NULL;
	EwOffsetResolver *pOffsetResolver = ((EwDecoder*)hDecoderHandler)->pOffsetResolver;

	if(!pOffsetResolver)
		return EW_NULL;

	if(iNamespace < pOffsetResolver->byNumberOfNamespace){
		nsn = pOffsetResolver->pbyNamespaceNameTable + get(((EwDecoder*)hDecoderHandler)->pPBD, pOffsetResolver->pbyNamespaceNamespaceNameOffsetMap +
				iNamespace * pOffsetResolver->byNamespaceNameOffsetSize, 
				pOffsetResolver->byNamespaceNameOffsetSize);
#ifdef __ROBUSTNESS__
		if(((EwDecoder*)hDecoderHandler)->pPBD->iNbPBDErrors){
			return EW_NULL;
		}
		else{
			if((EwInt)((EwDecoder*)hDecoderHandler)->pPBD->pStart <= (EwInt)nsn && (EwInt)((EwDecoder*)hDecoderHandler)->pPBD->pEnd > (EwInt)nsn)

				return (EwChar*)nsn;
			else
				return EW_NULL;
		}
#else
		return (EwChar*)nsn;
#endif
	}
	else
		#ifdef _ANY_OFFSET_RESOLVER_
			return EwDecoderGetANYNamespaceNameFromIndex(hDecoderHandler, iNamespace);
		#else
			return EW_NULL;
		#endif
}


EwInt EwDecoderGetOffsetFromLocalName(EwDecoderHandler hDecoderHandler, EwTableType eTableType, EwChar* szLocalName, EwChar* szURI){
	EwU8* start;
	EwU8* table;
	EwU8* end;
	EwU8* p;
	EwInt ns;

	if(!hDecoderHandler)
		return EW_INVALID_ARGUMENT;
	switch(eTableType){
		case EW_ELEMENT_NAMES:
			table = ((EwDecoder*)hDecoderHandler)->pPBD->pbyElementNameTable;
			start = ((EwDecoder*)hDecoderHandler)->pPBD->pbyElementNameTable + 1;
			break;
		case EW_TYPE_NAMES:
			table = ((EwDecoder*)hDecoderHandler)->pPBD->pbyTypeNameTable;
			start = ((EwDecoder*)hDecoderHandler)->pPBD->pbyTypeNameTable + 2;
			break;
		case EW_ATTRIBUTE_NAMES:
			table = ((EwDecoder*)hDecoderHandler)->pPBD->pbyAttributeNameTable;
			start = ((EwDecoder*)hDecoderHandler)->pPBD->pbyAttributeNameTable + 1;
			break;
		default:
			return EW_INVALID_ARGUMENT;
	}
	end = ((EwDecoder*)hDecoderHandler)->pPBD->pbyNamespaceNameTable;
	for(ns = 0; ns < ((EwDecoder*)hDecoderHandler)->pPBD->byNumberOfNamespace; ns++)
		if(Ewstrcmp((char*)EwDecoderGetNamespaceNameFromIndex(hDecoderHandler, ns), (char*)szURI) == 0)
			break;
	if(ns == ((EwDecoder*)hDecoderHandler)->pPBD->byNumberOfNamespace)
		return EW_INVALID_ARGUMENT;
	p = start;
	while(p < end){
		if(*(p - 1) == ns)
			if(Ewstrcmp((char*)szLocalName, (char*)p) == 0)
				return p - table;
		p +=Ewstrlen((char*)p) + 2;
	}
	return EW_INVALID_ARGUMENT;
}





