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

#include "EwCustomisationManagerImpl.h"
#include "EwFUDecoderImpl.h"
#include "EwGlobal.h"
#include "EwOSAL_memory.h"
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

EwInt EwDecoderSetStackSize(EwDecoderHandler hDecoder, EwU32 stackSize){
	EwBytecodeFunctionDecoder *pBFD;
	EwUInt i;
	if(!hDecoder)
		return EW_INVALID_ARGUMENT;

	pBFD = ((EwFUDecoder*)((EwDecoder*)hDecoder)->pFUDecoder)->pBFDecoder;

	if(stackSize <= pBFD->buffers.iStackSize) 
		return EW_INVALID_OPERATION;
	pBFD->buffers.i = (EwU32)Ewmalloc(stackSize);
	if(pBFD->buffers.i){
		for(i = 0; i < pBFD->buffers.iStackSize;i++)
			((EwU8*)pBFD->buffers.i)[i] = pBFD->buffers.pbyStack[i];
		Ewfree(pBFD->buffers.pbyStack);
		pBFD->buffers.pbyStack = (EwU8*)pBFD->buffers.i;
		pBFD->buffers.iStackSize = stackSize;
		pBFD->pPayloadListener->warning(
			EW_WARNING_STACK_MEMORY_ALLOCATED,
			hDecoder);
	}
	else
		return EW_NOT_ENOUGH_MEMORY;
	return EW_OK;
}

EwU32 EwDecoderGetStackSize(EwDecoderHandler hDecoder){
	if(!hDecoder)
		return EW_INVALID_ARGUMENT;

	return ((EwFUDecoder*)((EwDecoder*)hDecoder)->pFUDecoder)->pBFDecoder->buffers.iStackSize;
}

EwInt EwDecoderSetStringBufferSize(EwDecoderHandler hDecoder, EwU32 stringBufferSize){
	if(!hDecoder)
		return EW_INVALID_ARGUMENT;

	switch(setStringBufferSize(((EwDecoder*)hDecoder)->pBitstream, stringBufferSize)){
		case BS_OK:
			((EwDecoder*)hDecoder)->pPayloadListener->warning(
				EW_WARNING_STRING_BUFFER_MEMORY_ALLOCATED,
				hDecoder);
			return EW_OK;
		case BS_NOT_ENOUGH_MEMORY:
			((EwDecoder*)hDecoder)->pPayloadListener->warning(
				EW_WARNING_MEMORY_NOT_AVAILABLE, hDecoder);
			return EW_NOT_ENOUGH_MEMORY;
		case BS_INVALID_OPERATION	:
		default	:
			return EW_INVALID_OPERATION;
	};
}

EwU32 EwDecoderGetStringBufferSize(EwDecoderHandler hDecoder){
	if(!hDecoder)
		return EW_INVALID_ARGUMENT;
	return ((EwDecoder*)hDecoder)->pBitstream->iStringBufferSize;
}

void	EwDecoderSetUserData(EwDecoderHandler handler, void* pUserData){
	((EwDecoder*)handler)->pUserData = pUserData;
}


void*	EwDecoderGetUserData(EwDecoderHandler handler){
	return ((EwDecoder*)handler)->pUserData;
}

void EwDecoderStop(EwDecoderHandler handler){
	stopFUDecoder(((EwDecoder*)handler)->pFUDecoder);
}
EwInt EwDecoderSkipCurrentElement(EwDecoderHandler handler){
	return skipElement(((EwDecoder*)handler)->pFUDecoder, 0);
}
EwInt EwDecoderSkipElement(EwDecoderHandler handler, EwInt depth){
	return skipElement(((EwDecoder*)handler)->pFUDecoder, depth);
}

EwStatus EwDecoderGetStatus(EwDecoderHandler handler){
	return getFUDecoderStatus(((EwDecoder*)handler)->pFUDecoder);
}
EwInt EwDecoderPause(EwDecoderHandler handler){
	return pauseFUDecoder(((EwDecoder*)handler)->pFUDecoder);

}
EwInt EwDecoderContinue(EwDecoderHandler handler){
	return continueFUDecoder(((EwDecoder*)handler)->pFUDecoder);
}
