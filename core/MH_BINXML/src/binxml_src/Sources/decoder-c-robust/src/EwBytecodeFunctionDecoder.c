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



/** EwBytecodeFunctionDecoder class implementation
 * @file   EwBytecodeFunctionDecoder.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwBuiltinCodecFactory.h"
#include "EwBytecodeFunctionDecoder.h"
#include "EwBytecodeFunctionDecoderImpl.h"
#include "EwBFDecoderFactories.h"
#include "EwOSAL_memory.h"
#include "EwOSAL_memory.h"
#include "EwVMExtra.h"
#include "EwContext.h"
#include "EwVMTools.h"
#include "EwGlobal.h"

#ifdef _DEBUG
#include <stdio.h>
#endif

#ifdef __ROBUSTNESS__
#define MAX_OCC_BEFORE_ERROR 32000
#endif

//#include "EwContainerDecoderInterface.h"

/*******************************************************************************
 * Implementation
 *******************************************************************************/

int initBytecodeFunctionDecoder(EwBytecodeFunctionDecoder* pBFDecoder,
								EwDecoderPayloadListener *pPayloadListener,
								EwPBD *pPBD,
								EwBuiltinCodecFactoryHandler hFactoryHandler,
								EwBitstream* pBitstream,
								EwDecoderHandler hDecoderHandler);

#ifdef __ROBUSTNESS__
extern void onEndErrorMode(EwDecoderHandler hDecoder);
#endif

EwSimpleFactory *createSimpleFactory(EwU32 arraysize);
EwU32 initSimpleFactory(EwSimpleFactory *pFactory, EwU32 arraysize);
void releaseSimpleFactory(EwSimpleFactory *pFactory);
EwInt registerItem(EwSimpleFactory* pFactory, EwU32 item_id, EwInt (*execute)(EwBytecodeFunctionDecoderHandler pBFDecoder, void *data), void *data);


int executeByteCodeFunction(int type_id, EwBytecodeFunctionDecoderHandler hBFDecoderHandler/*,	EwDecoder *deco*/) {
	EwBytecodeFunctionDecoder *pBFDecoder = (EwBytecodeFunctionDecoder*)hBFDecoderHandler;

	if(pBFDecoder->status == EW_NO_DATA)
		return EW_IMPOSSIBLE_TO_PARSE;

	if(pBFDecoder->status == EW_READY){

		int fid;

		pBFDecoder->op = OP_DEFAULT; 
		pBFDecoder->byMode = ROOTSEQ;
		pBFDecoder->buffers.iStackDepth = 0;
		pBFDecoder->buffers.parameter3 = 1;
		push_context(pBFDecoder);



		fid = get(pBFDecoder->pPBD, pBFDecoder->pPBD->pbyTypeFunctionMap+type_id*pBFDecoder->pPBD->byFunctionIdSize, pBFDecoder->pPBD->byFunctionIdSize);
#ifdef __ROBUSTNESS__
		if(pBFDecoder->pPBD->iNbPBDErrors > 0){
			pBFDecoder->pPayloadListener->fatal(EW_FATAL_DATA_CORRUPTED, pBFDecoder);
			return EW_PARSING_ERROR;
		}
#endif
		if(fid&0x1){
			if(decodeBuiltinCodec(pBFDecoder->pBuiltinCodecFactory, pBFDecoder->pBitstream, fid) != EW_OK){
				#ifdef _DEBUG
					printf(">>Unknown builtin codec !\n");
				#endif
				return EW_FATAL_UNSUPPORTED_DECODING_MODE;
			}

			pBFDecoder->status = EW_NO_DATA;
			return EW_OK;
		}

		pBFDecoder->pbyContext = (fid>>1) + pBFDecoder->pPBD->pbyBytecodeFunctionTable;
	
		pBFDecoder->byMode = SEQ;
	
		pBFDecoder->status = EW_PARSING;
	}

	if(pBFDecoder->status == EW_PAUSE)
		pBFDecoder->status = EW_PARSING;

	if(!setjmp(pBFDecoder->mark)){
#ifdef __ROBUSTNESS__
		while(pBFDecoder->op < OP_LAST && pBFDecoder->status == EW_PARSING && pBFDecoder->pBitstream->noMoreData <=4 && pBFDecoder->pPBD->iNbPBDErrors == 0){
#else
		while(pBFDecoder->op < OP_LAST && pBFDecoder->status == EW_PARSING){
#endif
			executeState(pBFDecoder);
			if(pBFDecoder->op == OP_STOP)
				return EW_STOP;
		}
	}
	else{
		pBFDecoder->status = EW_NO_DATA;
		return EW_PARSING_ERROR;
	}
#ifdef __ROBUSTNESS__
	if(pBFDecoder->pBitstream->noMoreData > 4  || pBFDecoder->pPBD->iNbPBDErrors > 0){
		if(pBFDecoder->pBitstream->noMoreData > 4)
			onEndErrorMode(pBFDecoder->hDecoderHandler);
		pBFDecoder->pPayloadListener->fatal(EW_FATAL_DATA_CORRUPTED, pBFDecoder->hDecoderHandler);
		return EW_PARSING_ERROR;
	}
#endif
	if(pBFDecoder->status == EW_PARSING)
		pBFDecoder->status = EW_NO_DATA;

	return EW_OK;
}

EwBytecodeFunctionDecoderHandler createBytecodeFunctionDecoder(EwDecoderPayloadListener *pPayloadListener, 
								  EwPBD *pPBD,
								  EwBuiltinCodecFactoryHandler hFactoryHandler,
								  EwBitstream* pBitstream,
								  EwDecoderHandler hDecoderHandler){
	EwBytecodeFunctionDecoder *pBFDecoder;
	
	pBFDecoder = (EwBytecodeFunctionDecoder *)Ewmalloc(sizeof(EwBytecodeFunctionDecoder));
	if(!pBFDecoder)
		return EW_NULL;

	if(initBytecodeFunctionDecoder(pBFDecoder, pPayloadListener, pPBD, hFactoryHandler, pBitstream, hDecoderHandler)!=EW_OK)
		return EW_NULL;

	return pBFDecoder;
}

int initBytecodeFunctionDecoder(EwBytecodeFunctionDecoder* pBFDecoder,
								EwDecoderPayloadListener *pPayloadListener,
								EwPBD *pPBD,
								EwBuiltinCodecFactoryHandler hFactoryHandler,
								EwBitstream* pBitstream,
								EwDecoderHandler hDecoderHandler){
	if(!pBitstream)
		return EW_INVALID_ARGUMENT;
	pBFDecoder->pBuiltinCodecFactory = hFactoryHandler;
	pBFDecoder->hDecoderHandler = hDecoderHandler;
	pBFDecoder->pPayloadListener = pPayloadListener;
	pBFDecoder->pPBD = pPBD;
	pBFDecoder->pBitstream = pBitstream;

	pBFDecoder->buffers.parameter3 = 1;
	pBFDecoder->buffers.iStackSize = STACK_DEFAULT_SIZE;
	pBFDecoder->buffers.pbyStack = (EwU8 *)Ewmalloc(STACK_DEFAULT_SIZE);
	if(!(pBFDecoder->buffers.pbyStack))
		return EW_NOT_ENOUGH_MEMORY;
	pBFDecoder->buffers.iStackDepth = 0;


	
	pBFDecoder->pOpcodeFactory = createSimpleFactory(EW_FACTORY_SIZE);
	if(!pBFDecoder->pOpcodeFactory)
		return EW_NOT_ENOUGH_MEMORY;

	pBFDecoder->pStateFactory = createSimpleFactory(EW_FACTORY_SIZE);
	if(!pBFDecoder->pStateFactory)
		return EW_NOT_ENOUGH_MEMORY;

	pBFDecoder->buffers.parameter1 = 0;
	pBFDecoder->buffers.parameter2 = 0;
	pBFDecoder->buffers.i = 0;
	pBFDecoder->buffers.uData.m_iData = 0;
	#if CONFIG_FEATURE_SKIP == 1
	pBFDecoder->buffers.iSkipDepth = NO_SKIP_DEPTH;
	#endif

	#if CONFIG_FEATURE_MIXED
	pBFDecoder->buffers.mixed = 0;
	#endif

	pBFDecoder->iCounter = 0;				 
	pBFDecoder->byMode = 0;				 

	pBFDecoder->status = EW_NO_DATA;
	pBFDecoder->pbyContext = 0;				 
	pBFDecoder->buffers.str = 0;

	pBFDecoder->pPBD->byAllowsPartialInstantiation = 0;

	if(!pBFDecoder->pStateFactory)
		return EW_NOT_ENOUGH_MEMORY;

	pBFDecoder->elCodecInstance = NULL;
	pBFDecoder->data = NULL;

	return EW_OK;

}

void setBytecodefunctionDecoderPayloadListener(EwBytecodeFunctionDecoderHandler hDecoderHandler, EwDecoderPayloadListener *pPayloadListener){
	((EwBytecodeFunctionDecoder*)hDecoderHandler)->pPayloadListener = pPayloadListener;
}

void releaseBytecodeFunctionDecoder(EwBytecodeFunctionDecoderHandler pBFDecoder){
	releaseSimpleFactory(((EwBytecodeFunctionDecoder*)pBFDecoder)->pOpcodeFactory);
	releaseSimpleFactory(((EwBytecodeFunctionDecoder*)pBFDecoder)->pStateFactory);

	Ewfree(((EwBytecodeFunctionDecoder*)pBFDecoder)->buffers.pbyStack);

	Ewfree(pBFDecoder);
}







EwSimpleFactory *createSimpleFactory(EwU32 arraysize){
	EwSimpleFactory *pFactory = (EwSimpleFactory*)Ewmalloc(sizeof(EwSimpleFactory));

	if(!pFactory)
		return EW_NULL;

	if(initSimpleFactory(pFactory, arraysize)!=0)
		return EW_NULL;
	
	return pFactory;

}


EwU32 initSimpleFactory(EwSimpleFactory *pFactory, EwU32 arraysize){
	EwU32 i;
	if(!pFactory)
		return EW_INVALID_ARGUMENT;

	pFactory->iArraySize = arraysize;
	pFactory->iNbRegisteredItems = 0;
	if(arraysize>0)
		pFactory->pAllItems = (EwItemProcessor**)Ewmalloc((arraysize) * sizeof(EwItemProcessor*));
	if(!pFactory->pAllItems)
		return EW_NOT_ENOUGH_MEMORY;

	for(i=0;i<arraysize;i++)
		pFactory->pAllItems[i] = EW_NULL;

	return EW_OK;
}

void releaseSimpleFactory(EwSimpleFactory *pFactory) {
	EwU32 i;

	if(pFactory){
		for(i=0;i<pFactory->iArraySize;i++) {
			if(pFactory->pAllItems[i]) {
				Ewfree(pFactory->pAllItems[i]);
			}
		}

		Ewfree(pFactory->pAllItems);
		Ewfree(pFactory);
	}
}
EwInt registerItem(EwSimpleFactory* pFactory, EwU32 item_id, EwInt (*executeOpcode)(EwBytecodeFunctionDecoderHandler pBFDecoder, void *data), void *data) {
	if(item_id >= pFactory->iArraySize)
		return EW_INVALID_ARGUMENT;

	if(!pFactory)
		return EW_INVALID_ARGUMENT;

	if(!pFactory->pAllItems)
		return EW_INVALID_ARGUMENT;

	if(pFactory->pAllItems[item_id]==NULL){
		pFactory->pAllItems[item_id] = Ewmalloc(sizeof(EwItemProcessor));
		if(!pFactory->pAllItems[item_id])
			return EW_NOT_ENOUGH_MEMORY;
		pFactory->pAllItems[item_id]->execute = executeOpcode;
		pFactory->pAllItems[item_id]->data = data;
		pFactory->iNbRegisteredItems++;
		return EW_OK;
	}
	#ifdef _DEBUG
		printf(">>Registratino of an already registered built-incodec\n");
	#endif
	return EW_ALREADY_REGISTERED;
}

__inline EwItemProcessor *lookForRegisteredItem(EwSimpleFactory *pFactory, EwU32 item_id){
	if(item_id >= pFactory->iArraySize){
		return NULL;
	}

	return pFactory->pAllItems[item_id];
}

EwInt registerOpcodeInFactory(EwBytecodeFunctionDecoderHandler pBFDecoder, EwU32 item_id, EwInt (*execute)(EwBytecodeFunctionDecoderHandler pBFDecoder, void *data), void *data){
	return registerItem(((EwBytecodeFunctionDecoder*)pBFDecoder)->pOpcodeFactory, item_id, execute, data);
}

EwInt registerStateInFactory(EwBytecodeFunctionDecoderHandler pBFDecoder, EwU32 item_id, EwInt (*execute)(EwBytecodeFunctionDecoderHandler pBFDecoder, void *data), void *data){
	return registerItem(((EwBytecodeFunctionDecoder*)pBFDecoder)->pStateFactory, item_id, execute, data);
}


void executeBuiltinState(EwBytecodeFunctionDecoder *pBFDecoder) {
		pBFDecoder->op = OP_DEFAULT;
		switch (pBFDecoder->byMode) {
			case ROOTSEQ:
			case SEQ:
				executeOpcode(pBFDecoder);
				if(pBFDecoder->op == OP_DEFAULT)
					if (pBFDecoder->byMode == ROOTSEQ)
						pBFDecoder->op = OP_LAST;
				return;
			break;
			case ELT:
				#if CONFIG_FEATURE_MIXED
				if (pBFDecoder->buffers.mixed)
					if (!readOneBit(pBFDecoder->pBitstream))
						execute_function_id(pBFDecoder, (CODEC_UTF8<<1)+1);
				#endif

				pop_context(pBFDecoder);

				#if CONFIG_FEATURE_SKIP == 1
				if ((EwU32)pBFDecoder->buffers.iSkipDepth == pBFDecoder->buffers.iStackDepth)
					pBFDecoder->buffers.iSkipDepth = NO_SKIP_DEPTH;
				#endif
					pBFDecoder->pPayloadListener->endElement(pBFDecoder->hDecoderHandler);
				
				/*----------------------*/
				if (pBFDecoder->byMode == ROOTSEQ)
					pBFDecoder->op = OP_LAST;


				#if CONFIG_FEATURE_MIXED
				pBFDecoder->buffers.mixed = pBFDecoder->buffers.parameter1;
				#endif

				pBFDecoder->op = OP_EVENT;
			break;
			case OCC:
				if (pBFDecoder->iCounter==0) 
					pop_context(pBFDecoder);
				else {
					pBFDecoder->iCounter--;
					push_context(pBFDecoder);
					pBFDecoder->byMode=SEQ;
				}
			break;
			case OCC4:
				if (pBFDecoder->iCounter==0) {
					pop_context(pBFDecoder);
					pBFDecoder->pbyContext = (EwU8 *)pBFDecoder->buffers.parameter1;
				}
				else {
					pBFDecoder->iCounter--;
					push_context(pBFDecoder);
					pBFDecoder->byMode=SEQ;
				}
			break;
			case LIS:
				if (pBFDecoder->iCounter==0) {
					pBFDecoder->op = OP_EVENT;
					pBFDecoder->pPayloadListener->endList(pBFDecoder->hDecoderHandler);
					pop_context(pBFDecoder);
					return;
				}
				else {
					pBFDecoder->iCounter--;
					execute_type_id(pBFDecoder, (EwU32)pBFDecoder->pbyContext);
					return;
				}
			break;
		}
		return;
}



void executeBuiltinOpcode(EwBytecodeFunctionDecoder* pBFDecoder, EwU32 opc) {
	EwU32 tid;
	EwInt offset;

	switch(opc) {
		case OPCODE_A1:
			pBFDecoder->buffers.parameter1=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byAttributeNameOffsetSize);
			pBFDecoder->buffers.parameter2=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byTypeIdSize);

				pBFDecoder->op = OP_EVENT;
				offset = getTypeNameOffset(pBFDecoder->pPBD, pBFDecoder->buffers.parameter2);
#ifdef __ROBUSTNESS__
				if(pBFDecoder->pPBD->iNbPBDErrors) {
					pBFDecoder->op = OP_LAST;
					return;
				}
#endif
				pBFDecoder->pPayloadListener->newAttribute(
										pBFDecoder->buffers.parameter1, 
										offset,
										pBFDecoder->hDecoderHandler
										);
				execute_attr_type_id(pBFDecoder, pBFDecoder->buffers.parameter2);
				return;
		break;

		case OPCODE_A2:
			pBFDecoder->buffers.parameter1=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byAttributeNameOffsetSize);
			pBFDecoder->buffers.parameter2=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byTypeIdSize);

				if (readOneBit(pBFDecoder->pBitstream)==1) {
					pBFDecoder->op = OP_EVENT;

					offset = getTypeNameOffset(pBFDecoder->pPBD, pBFDecoder->buffers.parameter2);
#ifdef __ROBUSTNESS__
					if(pBFDecoder->pPBD->iNbPBDErrors) {
						pBFDecoder->op = OP_LAST;
						return;
					}
#endif
					pBFDecoder->pPayloadListener->newAttribute(
									pBFDecoder->buffers.parameter1, 
									offset,
									pBFDecoder->hDecoderHandler
									);

					execute_type_id(pBFDecoder, pBFDecoder->buffers.parameter2);
					return;
				}
		break;

		case OPCODE_A1_EXT:
			pBFDecoder->buffers.parameter1=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byAttributeNameOffsetSize);
			pBFDecoder->buffers.parameter2=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byTypeIdSize);

			tid = nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byTypeIdSize);
            if(pBFDecoder->buffers.base_type_id < (EwInt)tid && 
				tid <= pBFDecoder->buffers.element_type_id){

					offset = getTypeNameOffset(pBFDecoder->pPBD, pBFDecoder->buffers.parameter2);
#ifdef __ROBUSTNESS__
					if(pBFDecoder->pPBD->iNbPBDErrors) {
						pBFDecoder->op = OP_LAST;
						return;
					}
#endif
					pBFDecoder->pPayloadListener->newAttribute(
									pBFDecoder->buffers.parameter1, 
									offset,
									pBFDecoder->hDecoderHandler
									);

					execute_type_id(pBFDecoder, pBFDecoder->buffers.parameter2);
					pBFDecoder->op =  OP_EVENT;
					return;

			}
		break;

		case OPCODE_A2_EXT:
			pBFDecoder->buffers.parameter1=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byAttributeNameOffsetSize);
			pBFDecoder->buffers.parameter2=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byTypeIdSize);

            tid = nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byTypeIdSize);
            if(pBFDecoder->buffers.base_type_id < (EwInt)tid && 
				tid <= pBFDecoder->buffers.element_type_id){
				offset = getTypeNameOffset(pBFDecoder->pPBD, pBFDecoder->buffers.parameter2);
#ifdef __ROBUSTNESS__
				if(pBFDecoder->pPBD->iNbPBDErrors) {
					pBFDecoder->op = OP_LAST;
					return;
				}
#endif
				if (readOneBit(pBFDecoder->pBitstream)==1) {
					pBFDecoder->pPayloadListener->newAttribute(
										pBFDecoder->buffers.parameter1, 
										offset,
										pBFDecoder->hDecoderHandler
										);

					execute_type_id(pBFDecoder, pBFDecoder->buffers.parameter2);
					pBFDecoder->op = OP_EVENT;
					return;
				}
			}
		break;

		case OPCODE_RA:
		case OPCODE_R:
				pop_context(pBFDecoder);
		break;

		case OPCODE_O1_8:
			pBFDecoder->buffers.parameter1=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);

O1_P:			
				if (readOneBit(pBFDecoder->pBitstream)==0) 
					pBFDecoder->pbyContext = pBFDecoder->buffers.parameter1 + pBFDecoder->pbyContext;		
		break;

		case OPCODE_O1_16:
			pBFDecoder->buffers.parameter1=nextPC16(pBFDecoder->pPBD, &pBFDecoder->pbyContext);

				goto O1_P;
		break;

		case OPCODE_O2_8:
			pBFDecoder->buffers.parameter1=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			pBFDecoder->buffers.parameter2=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);


O2_P:			pBFDecoder->buffers.i=(EwU32)pBFDecoder->pbyContext;
				pBFDecoder->pbyContext = pBFDecoder->buffers.parameter1 + pBFDecoder->pbyContext;	
				if (readOneBit(pBFDecoder->pBitstream)) {
					pBFDecoder->buffers.parameter1 = readInt(pBFDecoder->pBitstream, pBFDecoder->buffers.parameter2);

					if (pBFDecoder->buffers.parameter1>0) {
						push_context(pBFDecoder);
						pBFDecoder->byMode=OCC;
						pBFDecoder->iCounter=pBFDecoder->buffers.parameter1;
#ifdef __ROBUSTNESS__
						if(pBFDecoder->iCounter >= MAX_OCC_BEFORE_ERROR)
							longjmp(pBFDecoder->mark, EW_FATAL_DATA_CORRUPTED);
#endif
						pBFDecoder->pbyContext = (EwU8 *)pBFDecoder->buffers.i;
					}
				}
		break;

		case OPCODE_O2_16:
			pBFDecoder->buffers.parameter1=nextPC16(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			pBFDecoder->buffers.parameter2=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);

				goto O2_P;
		break;

		case OPCODE_O3_8:
			pBFDecoder->buffers.parameter1=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);

O3_P:			pBFDecoder->buffers.i=(EwU32)pBFDecoder->pbyContext;
				pBFDecoder->pbyContext = pBFDecoder->buffers.parameter1 + pBFDecoder->pbyContext;

				if (readOneBit(pBFDecoder->pBitstream)) {
					push_context(pBFDecoder);
					pBFDecoder->byMode = OCC;
					pBFDecoder->iCounter = readIntVlc(pBFDecoder->pBitstream);
#ifdef __ROBUSTNESS__
					if(pBFDecoder->iCounter >= MAX_OCC_BEFORE_ERROR)
						longjmp(pBFDecoder->mark, EW_FATAL_DATA_CORRUPTED);
#endif
					pBFDecoder->pbyContext = (EwU8 *)pBFDecoder->buffers.i;
				} 
		break;

		case OPCODE_O3_16:
			pBFDecoder->buffers.parameter1=nextPC16(pBFDecoder->pPBD, &pBFDecoder->pbyContext);

				goto O3_P;
		break;

		case OPCODE_O4:
			pBFDecoder->buffers.parameter1=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
				push_context(pBFDecoder);
				pBFDecoder->byMode=OCC4;
				pBFDecoder->iCounter=1+readInt(pBFDecoder->pBitstream, pBFDecoder->buffers.parameter1);
#ifdef __ROBUSTNESS__
				if(pBFDecoder->iCounter >= MAX_OCC_BEFORE_ERROR)
					longjmp(pBFDecoder->mark, EW_FATAL_DATA_CORRUPTED);
#endif
		break;

		case OPCODE_O5:
				push_context(pBFDecoder);
				pBFDecoder->byMode = OCC4;
				pBFDecoder->iCounter = 1 + readIntVlc(pBFDecoder->pBitstream);
#ifdef __ROBUSTNESS__
				if(pBFDecoder->iCounter >= MAX_OCC_BEFORE_ERROR)
					longjmp(pBFDecoder->mark, EW_FATAL_DATA_CORRUPTED);
#endif
		break;

		case OPCODE_O6_8:
			pBFDecoder->buffers.parameter1=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			pBFDecoder->buffers.parameter2=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);

O6_P:
				push_context(pBFDecoder);
				pBFDecoder->byMode=OCC4;
				pBFDecoder->iCounter=pBFDecoder->buffers.parameter2+readInt(pBFDecoder->pBitstream, pBFDecoder->buffers.parameter1);
#ifdef __ROBUSTNESS__
				if(pBFDecoder->iCounter >= MAX_OCC_BEFORE_ERROR)
					longjmp(pBFDecoder->mark, EW_FATAL_DATA_CORRUPTED);
#endif
		break;

		case OPCODE_O6_16:
			pBFDecoder->buffers.parameter1=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			pBFDecoder->buffers.parameter2=nextPC16(pBFDecoder->pPBD, &pBFDecoder->pbyContext);

				goto O6_P;
		break;

		case OPCODE_O6_32:
			pBFDecoder->buffers.parameter1=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			pBFDecoder->buffers.parameter2=nextPC32(pBFDecoder->pPBD, &pBFDecoder->pbyContext);

				goto O6_P;
			break;

		case OPCODE_O7_8:
			pBFDecoder->buffers.parameter1=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);

O7_P:
				push_context(pBFDecoder);
				pBFDecoder->byMode = OCC4;
				pBFDecoder->iCounter = pBFDecoder->buffers.parameter1 + readIntVlc(pBFDecoder->pBitstream);
#ifdef __ROBUSTNESS__
				if(pBFDecoder->iCounter >= MAX_OCC_BEFORE_ERROR)
					longjmp(pBFDecoder->mark, EW_FATAL_DATA_CORRUPTED);
#endif
		break;

		case OPCODE_O7_16:
			pBFDecoder->buffers.parameter1=nextPC16(pBFDecoder->pPBD, &pBFDecoder->pbyContext);

				goto O7_P;
		break;

		case OPCODE_O7_32:
			pBFDecoder->buffers.parameter1=nextPC32(pBFDecoder->pPBD, &pBFDecoder->pbyContext);

				goto O7_P;
			break;
		case OPCODE_C_8:
			pBFDecoder->buffers.parameter1=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);

			pBFDecoder->buffers.parameter2=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);

			pBFDecoder->buffers.parameter2+=(EwUInt)pBFDecoder->pbyContext;

			pBFDecoder->buffers.i=readInt(pBFDecoder->pBitstream, pBFDecoder->buffers.parameter1);
			pBFDecoder->buffers.parameter1=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			if(pBFDecoder->buffers.i>0){ 
				pBFDecoder->buffers.parameter1 = nextPCN(pBFDecoder->pPBD, &pBFDecoder->pbyContext, 1, pBFDecoder->buffers.i); 
				pBFDecoder->buffers.i = 0;
			}
			pBFDecoder->buffers.parameter1=(EwU32)(pBFDecoder->pbyContext + pBFDecoder->buffers.parameter1);

			pBFDecoder->pbyContext = (EwU8 *)pBFDecoder->buffers.parameter2;
			push_context(pBFDecoder);
			pBFDecoder->byMode = SEQ;
			pBFDecoder->pbyContext = (EwU8 *)pBFDecoder->buffers.parameter1;
		break;

		case OPCODE_C_16:
			pBFDecoder->buffers.parameter1=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);

			pBFDecoder->buffers.parameter2=nextPC16(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			pBFDecoder->buffers.parameter2+=(EwUInt)pBFDecoder->pbyContext;
			
			pBFDecoder->buffers.i=readInt(pBFDecoder->pBitstream, pBFDecoder->buffers.parameter1);
			pBFDecoder->buffers.parameter1=nextPC16(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			if(pBFDecoder->buffers.i>0) { 
				pBFDecoder->buffers.parameter1=
					nextPCN(pBFDecoder->pPBD, &pBFDecoder->pbyContext, 2, pBFDecoder->buffers.i); 
				pBFDecoder->buffers.i = 0; 
			}
			pBFDecoder->buffers.parameter1=(EwU32)(pBFDecoder->pbyContext + pBFDecoder->buffers.parameter1);
			pBFDecoder->pbyContext = (EwU8 *)pBFDecoder->buffers.parameter2;
			push_context(pBFDecoder);
			pBFDecoder->byMode = SEQ;
			pBFDecoder->pbyContext = (EwU8 *)pBFDecoder->buffers.parameter1;
		break;

		case OPCODE_GF:
	        if(pBFDecoder->buffers.parameter1 == 0)
		        pBFDecoder->buffers.parameter4 = 0;
			else
				pBFDecoder->buffers.parameter4 = 1;

			pBFDecoder->buffers.parameter1=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byFunctionIdSize);

			execute_function_id(pBFDecoder, pBFDecoder->buffers.parameter1);
		break;

		case OPCODE_GT:
			pBFDecoder->buffers.parameter1=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byTypeIdSize);

			execute_type_id(pBFDecoder, pBFDecoder->buffers.parameter1);
		break;

		case OPCODE_EN_8:
			pBFDecoder->buffers.parameter1=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			pBFDecoder->buffers.parameter2=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byTypeIdSize);
			
EN_P:			pBFDecoder->buffers.i=readInt(pBFDecoder->pBitstream, ewlog2(pBFDecoder->buffers.parameter1));
				pBFDecoder->buffers.parameter2=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byConstantDataOffsetSize);
				pBFDecoder->buffers.parameter1=pBFDecoder->buffers.parameter1 - pBFDecoder->buffers.i - 1;
				if(pBFDecoder->buffers.i > 0)
					pBFDecoder->buffers.parameter2 = nextPCN(pBFDecoder->pPBD, 
						&pBFDecoder->pbyContext, 
						pBFDecoder->pPBD->byConstantDataOffsetSize, 
						pBFDecoder->buffers.i);
				pBFDecoder->buffers.i = 0;

				nextPCN(pBFDecoder->pPBD, 
					&pBFDecoder->pbyContext, 
					pBFDecoder->pPBD->byConstantDataOffsetSize, 
					pBFDecoder->buffers.parameter1);
				pBFDecoder->buffers.parameter1 = 0;

				pBFDecoder->op = OP_EVENT;
				pBFDecoder->pPayloadListener->newData(
					pBFDecoder->buffers.parameter2 + pBFDecoder->pPBD->pbyConstantDataTable, EW_STRING_UTF8,
					pBFDecoder->hDecoderHandler);
				return;
		break; 

		case OPCODE_EN_16:
			pBFDecoder->buffers.parameter1=nextPC16(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			pBFDecoder->buffers.parameter2=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext,pBFDecoder->pPBD->byTypeIdSize);

				goto EN_P;
		break;

		case OPCODE_U_8:
			pBFDecoder->buffers.parameter1=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			
U_P:			pBFDecoder->buffers.i=0;			
				pBFDecoder->buffers.i=readInt(pBFDecoder->pBitstream, ewlog2(pBFDecoder->buffers.parameter1));
				pBFDecoder->buffers.parameter2=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byTypeIdSize);
				pBFDecoder->buffers.parameter1=pBFDecoder->buffers.parameter1-pBFDecoder->buffers.i-1;
				if(pBFDecoder->buffers.i > 0){ 
					pBFDecoder->buffers.parameter2=nextPCN(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byTypeIdSize, pBFDecoder->buffers.i); 
					pBFDecoder->buffers.i = 0; 
				}

				if(pBFDecoder->buffers.parameter1 > 0) { 
					nextPCN(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byTypeIdSize, pBFDecoder->buffers.parameter1); 
					pBFDecoder->buffers.parameter1 = 0; 
				}
				execute_type_id(pBFDecoder, pBFDecoder->buffers.parameter2);
		break;

		case OPCODE_U_16:
			pBFDecoder->buffers.parameter1=nextPC16(pBFDecoder->pPBD, &pBFDecoder->pbyContext);

				goto U_P;
		break;

		case OPCODE_L1:
			pBFDecoder->buffers.parameter1=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byTypeIdSize);

				push_context(pBFDecoder);

				pBFDecoder->byMode = LIS;
				pBFDecoder->iCounter = readIntVlc(pBFDecoder->pBitstream);
				pBFDecoder->pbyContext = (EwU8 *)pBFDecoder->buffers.parameter1;

				pBFDecoder->op = OP_EVENT;
				offset = getTypeNameOffset(pBFDecoder->pPBD, pBFDecoder->buffers.parameter1);
#ifdef __ROBUSTNESS__
				if(pBFDecoder->pPBD->iNbPBDErrors) {
					pBFDecoder->op = OP_LAST;
					return;
				}
#endif
				pBFDecoder->pPayloadListener->startList(
					pBFDecoder->iCounter, 
					offset,
					pBFDecoder->hDecoderHandler
				);
				return;
		break;

		case OPCODE_L2_8:
			pBFDecoder->buffers.parameter1=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			pBFDecoder->buffers.parameter2=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byTypeIdSize);

L2_8:			push_context(pBFDecoder);

				pBFDecoder->byMode = LIS;
				pBFDecoder->iCounter = readIntVlc(pBFDecoder->pBitstream) + pBFDecoder->buffers.parameter1;
				pBFDecoder->pbyContext = (EwU8 *)pBFDecoder->buffers.parameter2;

				pBFDecoder->op = OP_EVENT;
				offset = getTypeNameOffset(pBFDecoder->pPBD, pBFDecoder->buffers.parameter2);
#ifdef __ROBUSTNESS__
				if(pBFDecoder->pPBD->iNbPBDErrors) {
					pBFDecoder->op = OP_LAST;
					return;
				}
#endif
				pBFDecoder->pPayloadListener->startList(
					pBFDecoder->iCounter,
					offset,
					pBFDecoder->hDecoderHandler
				);
				return;
		break;

		case OPCODE_L2_16:
			pBFDecoder->buffers.parameter1=nextPC16(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			pBFDecoder->buffers.parameter2=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byTypeIdSize);

				goto L2_8;
		break;

		case OPCODE_L3_8:
			pBFDecoder->buffers.i = nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			pBFDecoder->buffers.parameter1 = nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			pBFDecoder->buffers.parameter2 = nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byTypeIdSize);

L3_8:			push_context(pBFDecoder);

				pBFDecoder->byMode = LIS;
				pBFDecoder->iCounter = pBFDecoder->buffers.parameter1 + readInt(pBFDecoder->pBitstream, pBFDecoder->buffers.i);
				pBFDecoder->pbyContext = (EwU8 *)pBFDecoder->buffers.parameter2;

				pBFDecoder->op = OP_EVENT;
				offset = getTypeNameOffset(pBFDecoder->pPBD, pBFDecoder->buffers.parameter2);

#ifdef __ROBUSTNESS__
				if(pBFDecoder->pPBD->iNbPBDErrors) {
					pBFDecoder->op = OP_LAST;
					return;
				}
#endif

				pBFDecoder->pPayloadListener->startList(
					pBFDecoder->iCounter,
					offset,
					pBFDecoder->hDecoderHandler
				);
				return;
			break;

		case OPCODE_L3_16:
			pBFDecoder->buffers.i=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			pBFDecoder->buffers.parameter1=nextPC16(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			pBFDecoder->buffers.parameter2=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byTypeIdSize);

				goto L3_8;
			break;

		case OPCODE_I1:
			pBFDecoder->buffers.parameter1 = nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);

			pBFDecoder->op = OP_EVENT;
				pBFDecoder->buffers.uData.m_iData=readInt(pBFDecoder->pBitstream, pBFDecoder->buffers.parameter1);
				pBFDecoder->pPayloadListener->newData(
					&pBFDecoder->buffers.uData.m_iData, EW_INT, pBFDecoder->hDecoderHandler);
				return;
		break;

		case OPCODE_I2_8:
			pBFDecoder->buffers.parameter1=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			pBFDecoder->buffers.parameter2=nextPCS8(pBFDecoder->pPBD, (EwS8**)&pBFDecoder->pbyContext);

I2_P:			pBFDecoder->buffers.uData.m_iData=readInt(pBFDecoder->pBitstream, pBFDecoder->buffers.parameter1);
				if (pBFDecoder->buffers.uData.m_iData > (EwInt)MAX_SIGNED){
					pBFDecoder->buffers.uData.m_iData = ((EwS32)MAX_SIGNED + (EwS32)pBFDecoder->buffers.parameter2 + 1 + (EwS32)(pBFDecoder->buffers.uData.m_iData - ((EwS32)MAX_SIGNED + 1)));
				}
				else
					pBFDecoder->buffers.uData.m_iData = ((EwS32)pBFDecoder->buffers.uData.m_iData + (EwS32)pBFDecoder->buffers.parameter2);
				pBFDecoder->op = OP_EVENT;
					pBFDecoder->pPayloadListener->newData(
						&pBFDecoder->buffers.uData.m_iData, EW_INT,
						pBFDecoder->hDecoderHandler);
				return;
		break;

		case OPCODE_I2_16:
			pBFDecoder->buffers.parameter1=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			pBFDecoder->buffers.parameter2=(EwU32)nextPCS16(pBFDecoder->pPBD, (EwS8**)&pBFDecoder->pbyContext);

				goto I2_P;
				
		break;

		case OPCODE_I2_32:
			pBFDecoder->buffers.parameter1=nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
			pBFDecoder->buffers.parameter2=(EwU32)nextPCS32(pBFDecoder->pPBD, (EwS8**)&pBFDecoder->pbyContext);

				goto I2_P;
		break;

		case OPCODE_I3:
				pBFDecoder->buffers.uData.m_iData=readIntVlc(pBFDecoder->pBitstream);
				pBFDecoder->op = OP_EVENT;
					pBFDecoder->pPayloadListener->newData(
						&pBFDecoder->buffers.uData.m_iData, EW_UINT, pBFDecoder->hDecoderHandler);
				return;
		break;

		case OPCODE_I4_8:
			pBFDecoder->buffers.parameter2=nextPCS8(pBFDecoder->pPBD, (EwS8**)&pBFDecoder->pbyContext);

I4_P:			pBFDecoder->buffers.uData.m_iData= readIntVlc(pBFDecoder->pBitstream);
				if (pBFDecoder->buffers.uData.m_iData > (EwInt)MAX_SIGNED){
					pBFDecoder->buffers.uData.m_iData = ((EwS32)MAX_SIGNED + (EwS32)pBFDecoder->buffers.parameter2 + 1 + (EwS32)(pBFDecoder->buffers.uData.m_iData - ((EwS32)MAX_SIGNED + 1)));
				}
				else
					pBFDecoder->buffers.uData.m_iData = ((EwS32)pBFDecoder->buffers.uData.m_iData + (EwS32)pBFDecoder->buffers.parameter2);
				pBFDecoder->op = OP_EVENT;
					pBFDecoder->pPayloadListener->newData(
						&pBFDecoder->buffers.uData.m_iData, EW_INT,
						pBFDecoder->hDecoderHandler);
				return;
		break;

		case OPCODE_I4_16:
			pBFDecoder->buffers.parameter2=(EwU32)nextPCS16(pBFDecoder->pPBD, (EwS8**)&pBFDecoder->pbyContext);

				goto I4_P;
				
		break;

		case OPCODE_I4_32:
			pBFDecoder->buffers.parameter2=(EwU32)nextPCS32(pBFDecoder->pPBD, (EwS8**)&pBFDecoder->pbyContext);

				goto I4_P;
		break;


		case OPCODE_AA:
#ifdef __ROBUSTNESS__
			while(readOneBit(pBFDecoder->pBitstream) && (pBFDecoder->pBitstream->noMoreData <= 4)){
#else
			while(readOneBit(pBFDecoder->pBitstream)){
#endif

				execute_function_id(pBFDecoder, (CODEC_QNAME_FICTIONAL<<1)+1);// local name of attribute
				pBFDecoder->pPayloadListener->newAttribute(
					EW_ANY_ATTRIBUTE_NAME_OFFSET,
					EW_ANY_TYPE_NAME_OFFSET,
					pBFDecoder->hDecoderHandler);
				executeDefaultCodec(pBFDecoder);
			};
		break;

		case OPCODE_ST:
			break;		

		default:
				pBFDecoder->pPayloadListener->fatal(
				EW_FATAL_UNKNOWN_COMMAND,
				pBFDecoder->hDecoderHandler);
				longjmp(pBFDecoder->mark, EW_FATAL_UNKNOWN_COMMAND);
		break;
	}
	pBFDecoder->op = OP_DEFAULT;
}

void execute_function_id(EwBytecodeFunctionDecoder* pBFDecoder, EwU32 fid) {
	if(fid&0x1){
		if(decodeBuiltinCodec(pBFDecoder->pBuiltinCodecFactory, pBFDecoder->pBitstream, fid) != EW_OK){
			longjmp(pBFDecoder->mark, EW_FATAL_UNSUPPORTED_DECODING_MODE);
#ifdef _DEBUG
			printf(">>Problem trying to decode with the codec factory\n");
#endif
		}

	}
	else {
		push_context(pBFDecoder);
		pBFDecoder->byMode = SEQ;
		pBFDecoder->pbyContext = (fid>>1) + pBFDecoder->pPBD->pbyBytecodeFunctionTable;
	}
	pBFDecoder->op = OP_DEFAULT; 
		
}

void executeOpcode(EwBytecodeFunctionDecoder* pBFDecoder) {
	EwItemProcessor *opcodeProcessor;
	EwU32 opc = nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext); 

	opcodeProcessor = lookForRegisteredItem(pBFDecoder->pOpcodeFactory, opc);

	if(opcodeProcessor) {
		opcodeProcessor->execute(pBFDecoder, opcodeProcessor->data/*, olddecoder*/);
		pBFDecoder->op = OP_DEFAULT;
	}
	else
		executeBuiltinOpcode(pBFDecoder, opc);
}

void executeState(EwBytecodeFunctionDecoder* pBFDecoder) {
	EwItemProcessor *currentRegisteredState;

	pBFDecoder->op = OP_DEFAULT;

	currentRegisteredState = lookForRegisteredItem(pBFDecoder->pStateFactory, pBFDecoder->byMode);

	if(currentRegisteredState) {
		currentRegisteredState->execute(pBFDecoder, currentRegisteredState->data);
	}
	else
		executeBuiltinState(pBFDecoder);
}

char *executeUTF8(EwBytecodeFunctionDecoder* pBFDecoder){
	EwInt datatype, warning, error;
	return (char*)decodeBuiltinCodecSimple(pBFDecoder->pBuiltinCodecFactory,pBFDecoder->pBitstream, CODEC_UTF8_FICTIONAL, &datatype, &warning, &error);

}
void executeDefaultCodecFict(EwBytecodeFunctionDecoder* pBFDecoder){
		execute_function_id(pBFDecoder, (CODEC_UTF8_FICTIONAL<<1)+1); 
}

void executeDefaultCodec(EwBytecodeFunctionDecoder* pBFDecoder){
		execute_function_id(pBFDecoder, (CODEC_UTF8<<1)+1); 
}
