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


/**
 * @file   EwExecuteTypeIDWithCodecFactory.c
 *******************************************************************************/

/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwBytecodeFunctionDecoder.h"
#include "EwVMTools.h"
#include "EwCodecFactory.h"
#include "EwCodecFactoryImpl.h"

/*******************************************************************************
 * Implementation
 *******************************************************************************/

void execute_type_id(EwBytecodeFunctionDecoder* pBFDecoder, EwU32 type_id) {
	EwU32 function_id;
	EwDecInstance* instance;
	EwInt instanceID = getCodecInstanceID(pBFDecoder->hDecoderHandler, type_id);
	if(instanceID == UNKNOWN_CODEC_MAPPING){
		function_id=get(pBFDecoder->pPBD, pBFDecoder->pPBD->pbyTypeFunctionMap+type_id*pBFDecoder->pPBD->byFunctionIdSize, pBFDecoder->pPBD->byFunctionIdSize);

		execute_function_id(pBFDecoder, function_id);
	}
	else{
		instance = getCodec(pBFDecoder->hDecoderHandler, instanceID);
		if(instance->codec == 0){
			pBFDecoder->pPayloadListener->fatal(
				EW_FATAL_UNREGISTERED_CODEC, pBFDecoder->hDecoderHandler);
			longjmp(pBFDecoder->mark, EW_FATAL_UNREGISTERED_CODEC);
		}
		else{
			function_id=get(pBFDecoder->pPBD, pBFDecoder->pPBD->pbyTypeFunctionMap+type_id*pBFDecoder->pPBD->byFunctionIdSize, pBFDecoder->pPBD->byFunctionIdSize);
			if ((function_id&0x1)) {
				executeCodec(pBFDecoder, instance);
			}
			else{
				pBFDecoder->elCodecInstance = instance;
				execute_function_id(pBFDecoder, function_id);
			}
		}
	}
}



void execute_attr_type_id(EwBytecodeFunctionDecoder* pBFD, EwU32 type_id) {
	EwU32 function_id;
	EwInt instanceID = getCodecInstanceID(pBFD->hDecoderHandler, type_id);
	EwDecInstance* instance;
	if(instanceID == UNKNOWN_CODEC_MAPPING){
		function_id=get(pBFD->pPBD, pBFD->pPBD->pbyTypeFunctionMap+type_id*pBFD->pPBD->byFunctionIdSize, pBFD->pPBD->byFunctionIdSize);
		execute_function_id(pBFD, function_id);
	}
	else{
		instance = getCodec(pBFD->hDecoderHandler, instanceID);
		if(instance->codec == 0){
			pBFD->pPayloadListener->fatal(
				EW_FATAL_UNREGISTERED_CODEC, pBFD->hDecoderHandler);
			longjmp(pBFD->mark, EW_FATAL_UNREGISTERED_CODEC);
		}
		else{
			executeCodec(pBFD, instance);
		}
	}
}

void executeStrCodec(EwBytecodeFunctionDecoder* pBFD){
	EwDecInstance* instance;
	if(((EwDecoder*)pBFD->hDecoderHandler)->pCodecFactory->iStrCodecInstanceID == UNKNOWN_CODEC_MAPPING){
		execute_function_id(pBFD, (CODEC_UTF8<<1)+1); 
	}
	else{
		instance = getCodec(pBFD->hDecoderHandler, ((EwDecoder*)pBFD->hDecoderHandler)->pCodecFactory->iStrCodecInstanceID);
		
		if(instance->codec == 0){
			pBFD->pPayloadListener->fatal(
				EW_FATAL_UNREGISTERED_CODEC, pBFD->hDecoderHandler);
			longjmp(pBFD->mark, EW_FATAL_UNREGISTERED_CODEC);
		}
		else{
			executeCodec(pBFD, instance);
		}
	}
}

