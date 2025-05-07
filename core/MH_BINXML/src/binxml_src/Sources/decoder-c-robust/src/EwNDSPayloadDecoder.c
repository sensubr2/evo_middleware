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



/**EwPayloadDecoder class implementation
 * @file   EwPayloadDecoder.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwOSAL_string.h"
#include "EwGlobal.h"
#include "EwPayloadDecoder.h"
#include "EwVMTools.h"
#include "EwContext.h"
#include "EwVMExtra.h"
#include "EwPBD.h"

#include "EwPrefixMapper.h"
#include "EwCustomisationManagerImpl.h"
#include "EwBuiltinCodecFactory.h"

#include "EwPathDecoder.h"

#include "EwForwardCompatibility.h"
#include "EwForwardCompatibilityImpl.h"
#include "EwDecoderStack.h"

#ifdef _DEBUG
#include "stdio.h"
#endif

/*******************************************************************************
 * Implementation
 *******************************************************************************/
static EwU32 pl_findBSAXTypeId(EwPBD* pPBD){
	const EwU8* p = pPBD->pbyTypeTypeNameOffsetMap;
	EwInt typeId = 0;
	while (p < pPBD->pbyNamespaceNamespaceNameOffsetMap){
		if (Ewstrcmp(
			"bsax.CT",
			(char*)(pPBD->pbyTypeNameTable 
			        + get(pPBD, (EwU8*)p, pPBD->byTypeNameOffsetSize))
			) == 0){
			return typeId;
		}

		typeId++;
		p+= pPBD->byTypeNameOffsetSize;
	}
	return 0xFFFFFFFF;
}

EwU32 decodePayload(EwU32 fid, EwBytecodeFunctionDecoder *pBFDecoder){
	EwU32 ppp;
	EwU8 err;
	EwBool bBSAX = false;
	EwBool bMixed;

	EwInt iTypeID, iElement;
	EwInt iSchemaID;
	EwByte *p;
	EwCompatibilityBlock *pFC = (EwCompatibilityBlock*)((EwDecoder*)pBFDecoder->hDecoderHandler)->hFCHandler;

	if(pBFDecoder->status!=EW_PAUSE){
		resetBuiltinCodecs( ((EwDecoder*)pBFDecoder->hDecoderHandler)->hBuiltinCodecFactoryHandler);

		pBFDecoder->status = EW_READY;

		pBFDecoder->pPayloadListener->startPayload(pBFDecoder->hDecoderHandler);
		
		startPrefixMapping(pBFDecoder,((EwDecoder*)pBFDecoder->hDecoderHandler)->pPrefixMapper);

		pBFDecoder->pbyContext = (fid>>1) + pBFDecoder->pPBD->pbyBytecodeFunctionTable;
		ppp = nextPC8(pBFDecoder->pPBD, &pBFDecoder->pbyContext);
		if(ppp != OPCODE_E && ppp != OPCODE_SW){
			pBFDecoder->pPayloadListener->fatal(EW_FATAL_INVALID_PRECOMPILED_SCHEMA, pBFDecoder->hDecoderHandler);
			return EW_PARSING_ERROR;
		}

		if(ppp==OPCODE_SW){
			if (nextPC8((pBFDecoder)->pPBD, &(pBFDecoder)->pbyContext) == 1){
						(pBFDecoder)->buffers.i = (pBFDecoder)->byMode;
						(pBFDecoder)->byMode = BSAX_MODE;
						push_context(pBFDecoder);
						(pBFDecoder)->byMode = (pBFDecoder)->buffers.i;
						bBSAX = true;
			}
			else{
				return EW_PARSING_ERROR;
			}

		}

		pBFDecoder->buffers.base_type_id = -1;
		pBFDecoder->status = EW_READY;

		pBFDecoder->buffers.parameter1=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byElementNameOffsetSize);
		pBFDecoder->buffers.parameter2=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext, pBFDecoder->pPBD->byTypeIdSize);
		if(bBSAX){
			pBFDecoder->buffers.parameter2 = pl_findBSAXTypeId(pBFDecoder->pPBD);
			if(pBFDecoder->buffers.parameter2 == 0xFFFFFFFF){
				#ifdef _DEBUG
					printf("BSAX opcode as root element, but no BSAX Element found in the PBD.\n");
				#endif
				return EW_PARSING_ERROR;

			}
		}

		iElement = pBFDecoder->buffers.parameter1;
		iTypeID = pBFDecoder->buffers.parameter2;
		pBFDecoder->buffers.base_type_id = -1;
		pBFDecoder->buffers.element_type_id = iTypeID;
		pFC->ecast.element_offset	= iElement;
		pFC->ecast.expected_type_id	= iTypeID;
		pFC->ecast.real_type_id		= iTypeID;

		iSchemaID = getSchemaID(pBFDecoder->pPBD, iTypeID);

		pFC->bFrozen = false;
		readMonoCastInfo(pBFDecoder, pFC, &pFC->ecast);

		err = readCodingParameters(pBFDecoder);
		if(err != EW_OK)
			return err;


		isMulti(pBFDecoder, pFC);
		

		if(!setFCInitialSchemaID(pBFDecoder->hDecoderHandler, iSchemaID))
				return EW_PARSING_ERROR;
	}

	if(pFC->bMono){

		if(pBFDecoder->status!=EW_PAUSE){

			pBFDecoder->pPayloadListener->startElement(
					iElement, 
					getTypeNameOffset(pBFDecoder->pPBD, iTypeID), 
					EW_NO_SUBST, 
					pFC->ecast.real_type_id==(EwU32)iTypeID?EW_NO_CAST: getTypeNameOffset(pBFDecoder->pPBD, pFC->ecast.real_type_id), 
					EW_DEFAULT_FLAG, 
					pBFDecoder->hDecoderHandler);

			push_context(pBFDecoder);

			push32(pBFDecoder, pFC->bMono?1:0);
			push32(pBFDecoder, pFC->bFrozen?1:0);

			#if CONFIG_FEATURE_MIXED
			pBFDecoder->buffers.parameter1	= pBFDecoder->buffers.mixed; 
			pBFDecoder->buffers.parameter2	= pFC->ecast.real_type_id; 
			pBFDecoder->buffers.i				= ewget8(pBFDecoder->pPBD, pBFDecoder->pPBD->pbyTypeNbSubtypeMap + 
											pFC->ecast.real_type_id * 
											pBFDecoder->pPBD->bySubtypeInfoSize);
			pBFDecoder->buffers.mixed		= pBFDecoder->buffers.i&0x40;
			bMixed = (pBFDecoder->buffers.mixed!=0);
			#endif

		}
		if(executeByteCodeFunction(pFC->ecast.real_type_id, pBFDecoder) != EW_OK)
			return EW_PARSING_ERROR;

		if(pBFDecoder->status == EW_PAUSE)
			return EW_OK;

		#if CONFIG_FEATURE_MIXED
		pBFDecoder->buffers.parameter1 = pBFDecoder->buffers.mixed;
		pBFDecoder->buffers.i = ewget8(pBFDecoder->pPBD, pBFDecoder->pPBD->pbyTypeNbSubtypeMap +
					pBFDecoder->buffers.parameter2 * pBFDecoder->pPBD->bySubtypeInfoSize);
		pBFDecoder->buffers.mixed = pBFDecoder->buffers.i&0x40;
		if(pBFDecoder->buffers.mixed)
			if (!readOneBit(pBFDecoder->pBitstream))
				execute_function_id(pBFDecoder, (CODEC_UTF8<<1)+1);

		#endif
		pBFDecoder->op = OP_EVENT;




		//~element

		pBFDecoder->pPayloadListener->endElement(pBFDecoder->hDecoderHandler);

	}
	else{
		if(pBFDecoder->status != EW_PAUSE){
			pBFDecoder->status = EW_PARSING;
			pBFDecoder->byMode = ROOTSEQ;
			pBFDecoder->op = OPCODE_R;
			p = pBFDecoder->pPBD->pbyBytecodeFunctionTable;
	#ifdef __ROBUSTNESS__
			while((ewget8(pBFDecoder->pPBD, p) != OPCODE_R) && (pBFDecoder->pPBD->iNbPBDErrors == 0))
	#else
			while(ewget8(pBFDecoder->pPBD, p) != OPCODE_R)
	#endif
				p++;
			pBFDecoder->pbyContext =  p;
			pBFDecoder->buffers.parameter3 = 1;
			push_context(pBFDecoder);

			readBlockHeader(pBFDecoder, pFC);
			if(readSchema(pBFDecoder, pFC)){
				return EW_OK;
			}

			pFC->prev_content = 0;
			pFC->bInDelta = false;
			readMultiCastInfoFirstBlock(pBFDecoder, pFC, &pFC->ecast);

			if(pFC->sendStartSkippableEvent)
				pFC->sendStartSkippableEvent(((EwDecoder*)pBFDecoder->hDecoderHandler)->pCodecFactory);// pBuiltinCodecFactory);

			executeStartElement(pBFDecoder, pFC, &pFC->ecast, pFC->bFrozen);

			setFirstPassState(pBFDecoder, pFC, &pFC->ecast);

		}
		if(executeByteCodeFunction(pFC->ecast.real_type_id, pBFDecoder) != EW_OK)
			return EW_PARSING_ERROR;

		if(pBFDecoder->status == EW_PAUSE)
			return EW_OK;

	}


			

	endPrefixMapping(pBFDecoder,
						((EwDecoder*)pBFDecoder->hDecoderHandler)->pPrefixMapper);

	pBFDecoder->pPayloadListener->endPayload(pBFDecoder->hDecoderHandler);
	return EW_OK;
}
