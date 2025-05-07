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



/**EwFCElement class implementation
 * @file   EwFCElement.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/

#include "EwCustomisationManagerImpl.h"
#include "EwBitstream.h"
#include "EwDecoderPayloadListenerFilterFC.h"
#include "EwForwardCompatibility.h"
#include "EwForwardCompatibilityImpl.h"
#include "EwPBDImpl.h"
#include "EwVMExtra.h"
#include "EwVMTools.h"
#include "EwContext.h"
#include "EwDecoderStack.h"
#include "EwCodecFactoryImpl.h"
#include "EwBytecodeFunctionDecoderImpl.h"
#include "EwGlobal.h"
#include "EwPayloadListenerFilter.h"

#include "EwConfig.h"
#ifdef _DVB_CODECS
	#include "EwCodecsDVBDefs.h"
#endif
#ifdef CONFIG_ZLIB_CODEC
	#include "EwCodecZlib.h"
#endif
/*******************************************************************************
 * Defines
 *******************************************************************************/
#define DEFERRED	1
#define CAST		2

/*******************************************************************************
 * Statics & consts
 *******************************************************************************/


/*******************************************************************************
 * Implementation
 *******************************************************************************/


	void pushCastInfo(EwBytecodeFunctionDecoder* pPBD, EwCastInfo* cast){
		push32(pPBD, cast->element_offset);
		push32(pPBD, cast->expected_type_id);
		push32(pPBD, cast->real_type_id);
		push32(pPBD, cast->content);
	}

    void popCastInfo(EwBytecodeFunctionDecoder* pPBD, EwCastInfo* cast){
        cast->content			= pop32(pPBD);
        cast->real_type_id		= pop32(pPBD);
        cast->expected_type_id	= pop32(pPBD);
        cast->element_offset	= pop32(pPBD);
    }

	void setFirstPassState(EwBytecodeFunctionDecoder *pBFD, EwCompatibilityBlock *pFC, EwCastInfo* cast){
		pFC->iStartMultiBlockPos = getGlobalPositionInBits(pBFD->pBitstream);
#ifdef _DVB_CODECS
		if(getStringCodecID(pBFD->pBuiltinCodecFactory)==EW_STRINGCODEC_DVB)
			pFC->iDVBStringPosition = getDVBStringPosition(pBFD->pBuiltinCodecFactory);
#endif
#ifdef CONFIG_ZLIB_CODEC
		if(getStringCodecID(pBFD->pBuiltinCodecFactory)==EW_STRINGCODEC_ZLIB){
			pFC->iZlibPosition = getZlibPosition(pBFD->pBuiltinCodecFactory);
		}
#endif
		pFC->pbyStartMultiBlockContext = pBFD->pbyContext;		
		pFC->bDoubleMode = true;
		pFC->bSkipContent = true;

		pFC->bBlackPass = true;

		pushSkipContent(pFC);
		pFC->cast = *cast;
		pFC->bBCSkip = false;
		pushStartPoint(pFC);
	}

#define pBFD ((EwBytecodeFunctionDecoder*)pBFDeco)
EwInt opcodeElement_WithCompatibility(EwBytecodeFunctionDecoderHandler pBFDeco, void *custom_data){
	EwCompatibilityBlock *pFC = (EwCompatibilityBlock*)custom_data;
	EwBool bNoCast, bFrozenParent;
		
	pBFD->buffers.parameter1=nextPC(pBFD->pPBD, &pBFD->pbyContext,pBFD->pPBD->byElementNameOffsetSize);
	pBFD->buffers.parameter2=nextPC(pBFD->pPBD, &pBFD->pbyContext,pBFD->pPBD->byTypeIdSize);

	pFC->ecast.element_offset     = ((EwBytecodeFunctionDecoder*)pBFD)->buffers.parameter1;
	pFC->ecast.real_type_id       = ((EwBytecodeFunctionDecoder*)pBFD)->buffers.parameter2;
	pFC->ecast.expected_type_id   = ((EwBytecodeFunctionDecoder*)pBFD)->buffers.parameter2;

	#if CONFIG_FEATURE_MIXED == 1
		if (((EwBytecodeFunctionDecoder*)pBFD)->buffers.mixed != 0 && readOneBit(((EwBytecodeFunctionDecoder*)pBFD)->pBitstream) == 0) 
			executeStrCodec(pBFD);
	#endif

	bNoCast = false;

	bFrozenParent = pFC->bFrozen;
	isMulti(((EwBytecodeFunctionDecoder*)pBFD), pFC);

	if(pFC->bMono){

		if(bNoCast)
			bNoCast = false;
		else
			readMonoCastInfo(((EwBytecodeFunctionDecoder*)pBFD), pFC, &pFC->ecast);

		executeStartElement(((EwBytecodeFunctionDecoder*)pBFD), pFC, &pFC->ecast, bFrozenParent);
	}
	else{
		readBlockHeader(((EwBytecodeFunctionDecoder*)pBFD), pFC);
		if(readSchema(((EwBytecodeFunctionDecoder*)pBFD), pFC)){
			return EW_OK;
		}

		pFC->prev_content = 0;
		pFC->bInDelta = false;
		readMultiCastInfoFirstBlock(((EwBytecodeFunctionDecoder*)pBFD), pFC, &pFC->ecast);

		if(pFC->sendStartSkippableEvent)
			pFC->sendStartSkippableEvent(((EwDecoder*)((EwBytecodeFunctionDecoder*)pBFD)->hDecoderHandler)->pCodecFactory);

		executeStartElement(((EwBytecodeFunctionDecoder*)pBFD), pFC, &pFC->ecast, bFrozenParent);

		setFirstPassState(((EwBytecodeFunctionDecoder*)pBFD), pFC, &pFC->ecast);
	}
	return EW_OK;
}


#undef pBFD














    void executeStartElement(EwBytecodeFunctionDecoder* pBFD, EwCompatibilityBlock *pFC, EwCastInfo* cast, EwBool bFrozenParent){
		EwInt expectedTypeNameOffset, realTypeNameOffset;


		pBFD->buffers.base_type_id = -1;
		pBFD->buffers.element_type_id = cast->real_type_id;

        realTypeNameOffset = getTypeNameOffset(pBFD->pPBD, cast->real_type_id);
        expectedTypeNameOffset = getTypeNameOffset(pBFD->pPBD, cast->expected_type_id);

		if(pFC->bMono){
		#if CONFIG_FEATURE_SKIP == 1
			pBFD->buffers.iCurrentElementDepth = pBFD->buffers.iStackDepth;
			if (!pFC->bBCSkip && !pFC->bBCSkipPrev)
			if (pBFD->buffers.iSkipDepth == NO_SKIP_DEPTH)
		#endif
		pBFD->pPayloadListener->startElement(
			cast->element_offset, 
			expectedTypeNameOffset,
			EW_NO_SUBST,
			realTypeNameOffset == expectedTypeNameOffset ? 
			EW_NO_CAST : realTypeNameOffset,
			EW_DEFAULT_FLAG, pBFD->hDecoderHandler);
		}

        push_context(pBFD);

        if (!pFC->bMono){
            pushCastInfo(pBFD, cast);

            push32(pBFD, pFC->iJumpToPos);
        }
        push32(pBFD, pFC->bMono?1:0);
        push32(pBFD, bFrozenParent?1:0);

        pBFD->byMode = ELT;
            execute_type_id(pBFD, cast->real_type_id);
		#if CONFIG_FEATURE_MIXED == 1
			pBFD->buffers.parameter1	= pBFD->buffers.mixed; 
		#endif
        pBFD->buffers.parameter2	= cast->real_type_id; 
		pBFD->buffers.i				= ewget8(pBFD->pPBD, pBFD->pPBD->pbyTypeNbSubtypeMap + 
										cast->real_type_id * 
										pBFD->pPBD->bySubtypeInfoSize);
		#if CONFIG_FEATURE_MIXED == 1
	        pBFD->buffers.mixed		= pBFD->buffers.i&0x40;
		#endif
    }

void readMonoCastInfo(EwBytecodeFunctionDecoder* pBFD, EwCompatibilityBlock *pFC, EwCastInfo* cast){
	#if CONFIG_FEATURE_SUBTYPING
		EwInt nbBits;
		EwChar sID = getCurrentSchemaID(pFC);
        
        EwBool bHasNamedSubtypes = hasNamedSubtypesFirstBlock(pBFD->pPBD, cast->expected_type_id, sID);

        if ((bHasNamedSubtypes) || pBFD->pPBD->byAllowsPartialInstantiation)
        {
            if (readOneBit(pBFD->pBitstream) == 1)
            {
                if (bHasNamedSubtypes) {
                    nbBits = getNbSubtypeBitsFirstBlock(pBFD->pPBD, cast->expected_type_id, sID);
                    if (pBFD->pPBD->byAllowsPartialInstantiation) {
                        cast->real_type_id = cast->expected_type_id + 
							readByte(pBFD->pBitstream, 
							nbBits + sizeIncrease(pBFD->pPBD, cast->expected_type_id));
                        if (cast->real_type_id == cast->expected_type_id)
                            cast->flag = DEFERRED;
                        else
                            cast->flag = CAST;
                    }
                    else {
                        cast->real_type_id = cast->expected_type_id + readByte(pBFD->pBitstream, nbBits) + 1;
                        cast->flag = CAST;
                    }
                }
                else {
                    cast->flag = DEFERRED;
                }
            }
        }
#endif
}

void readMultiCastInfoFirstBlock(EwBytecodeFunctionDecoder *pBFD, EwCompatibilityBlock *pFC, EwCastInfo* cast){
	EwInt nbBits;
	if (readOneBit(pBFD->pBitstream)) {

	if(hasNamedSubtypesFirstBlock(pBFD->pPBD, cast->expected_type_id, getCurrentSchemaID(pFC))){
		nbBits = getNbSubtypeBitsFirstBlock(pBFD->pPBD, cast->expected_type_id, getCurrentSchemaID(pFC));
		cast->real_type_id = getSubtypeIDFirstBlock(pFC, pBFD->pPBD, cast->expected_type_id, readByte(pBFD->pBitstream, nbBits) + 1, getCurrentSchemaID(pFC));
	    cast->flag = CAST;
	}
	else{
		cast->real_type_id = cast->expected_type_id;
	    cast->flag = CAST;
	}
	}
	cast->content = getContent(pBFD->pPBD, cast->real_type_id);
}

void readMultiCastInfoDeltaBlock(EwBytecodeFunctionDecoder* pBFD, EwCompatibilityBlock *pFC, EwCastInfo* cast){
	EwInt nbBits;

    nbBits = getNbSubtypeBitsDeltaBlock(pBFD->pPBD, cast->expected_type_id, getPreviousSchemaID(pFC), getCurrentSchemaID(pFC));
    cast->real_type_id = getSubtypeIDDeltaBlock(pFC, pBFD->pPBD, cast->expected_type_id, readByte(pBFD->pBitstream, nbBits) + 1, getCurrentSchemaID(pFC));
    cast->flag = CAST;

	cast->content = getContent(pBFD->pPBD, cast->real_type_id);


	popSkipContent(pFC);
	pushSkipContent(pFC);
	if(pFC->bSkipContent)
		pFC->bBCSkip = false;
	else
		pFC->bBCSkip = true;
}

EwBool isToGoToSecondPass(EwBytecodeFunctionDecoder *pBFD, EwCompatibilityBlock *pFC, EwCastInfo* cast, EwBool bFrozen){
	EwInt expectedTypeNameOffset, realTypeNameOffset;

	popStartPoint(pFC);
	popSkipContent(pFC);

	if(pFC->bBlackPass){
		pFC->bBCSkip = false;
		realTypeNameOffset = getTypeNameOffset(pBFD->pPBD, cast->real_type_id);
		expectedTypeNameOffset = getTypeNameOffset(pBFD->pPBD, cast->expected_type_id);

#if CONFIG_FEATURE_SKIP == 1
		pBFD->buffers.iCurrentElementDepth = pBFD->buffers.iStackDepth;
		if (!pFC->bBCSkipPrev)
		if (pBFD->buffers.iSkipDepth == NO_SKIP_DEPTH)
#endif
		pBFD->pPayloadListener->startElement(
			pFC->cast.element_offset,
			expectedTypeNameOffset,
			EW_NO_SUBST,
			realTypeNameOffset == expectedTypeNameOffset ? 
			EW_NO_CAST : realTypeNameOffset,
			EW_DEFAULT_FLAG, pBFD->hDecoderHandler);


			pFC->bDoubleMode = true;
			pFC->bSkipContent = true;


			pFC->stack[pFC->iDepth] = pFC->iTmpSchemaID;
			pFC->iDepth++;

			pushStartPoint(pFC);

			pFC->bBlackPass = false;
			pushSkipContent(pFC);

			setBitPosition(pBFD->pBitstream, pFC->iStartMultiBlockPos);
			#ifdef _DVB_CODECS
				if(getStringCodecID(pBFD->pBuiltinCodecFactory)==EW_STRINGCODEC_DVB)
					setDVBStringPosition(pBFD->pBuiltinCodecFactory, pFC->iDVBStringPosition);
			#endif
			#ifdef CONFIG_ZLIB_CODEC
				if(getStringCodecID(pBFD->pBuiltinCodecFactory)==EW_STRINGCODEC_ZLIB)
					setZlibPosition(pBFD->pBuiltinCodecFactory, pFC->iZlibPosition);
			#endif


			pBFD->buffers.base_type_id = -1;
			pBFD->buffers.element_type_id = pFC->cast.real_type_id;

	        pushCastInfo(pBFD, &pFC->cast);
			push32(pBFD, pFC->iJumpToPos);
			push32(pBFD, pFC->bMono?1:0);
			push32(pBFD, bFrozen?1:0);

			execute_type_id(pBFD, cast->real_type_id);
			pBFD->pbyContext = pFC->pbyStartMultiBlockContext;
			return true;
		}
		else{

		if(pFC->bSkipContent){
			pFC->bSkipContent = false;
			pushSkipContent(pFC);

			pFC->stack[pFC->iDepth] = pFC->iTmpSchemaID;
			pFC->iDepth++;

			pushStartPoint(pFC);

			setBitPosition(pBFD->pBitstream, pFC->iStartMultiBlockPos);
			#ifdef _DVB_CODECS
				if(getStringCodecID(pBFD->pBuiltinCodecFactory)==EW_STRINGCODEC_DVB)
					setDVBStringPosition(pBFD->pBuiltinCodecFactory, pFC->iDVBStringPosition);
			#endif
			#ifdef CONFIG_ZLIB_CODEC
				if(getStringCodecID(pBFD->pBuiltinCodecFactory)==EW_STRINGCODEC_ZLIB)
					setZlibPosition(pBFD->pBuiltinCodecFactory, pFC->iZlibPosition);
			#endif

			pBFD->buffers.base_type_id = -1;
			pBFD->buffers.element_type_id = pFC->cast.real_type_id;

	        pushCastInfo(pBFD, &pFC->cast);
			push32(pBFD, pFC->iJumpToPos);
			push32(pBFD, pFC->bMono?1:0);
			push32(pBFD, bFrozen?1:0);

			pFC->bBCSkip = true;
			execute_type_id(pBFD, cast->real_type_id);
			pBFD->pbyContext = pFC->pbyStartMultiBlockContext;

			pFC->bSkipContent = false;
			return true;
		}
		else{
			#ifdef CONFIG_ZLIB_CODEC
				resetBuiltinCodec(((EwDecoder*)pBFD->hDecoderHandler)->hBuiltinCodecFactoryHandler, CODEC_STRING, EW_NULL);
			#endif

			pFC->bBCSkip = false;
			return false;
		}
	}

	return false;
}

#define pBFD	((EwBytecodeFunctionDecoder*)pBFDecoder)
EwInt executeStateElt_WithCompatibility(EwBytecodeFunctionDecoderHandler pBFDecoder, void *pFCompat){
	EwCompatibilityBlock *pFC = ((EwCompatibilityBlock*)pFCompat);
	EwBool bFrozen = (EwBool)pop32(pBFD) == 1;
	pFC->bMono = (EwBool)pop32(pBFD) == 1;
	

	if(pFC->bMono){
		pFC->bFrozen = bFrozen;
		#if CONFIG_FEATURE_MIXED == 1
			if (pBFD->buffers.mixed != 0 && readOneBit(pBFD->pBitstream) == 0)
				executeStrCodec(pBFD);
		#endif
				#if CONFIG_FEATURE_SKIP == 1
					if (pBFD->buffers.iSkipDepth == (EwInt)pBFD->buffers.iStackDepth)
						pBFD->buffers.iSkipDepth = NO_SKIP_DEPTH;
					if(!pFC->bBCSkip && !pFC->bBCSkipPrev)
					if (pBFD->buffers.iSkipDepth == NO_SKIP_DEPTH)
				#endif
						pBFD->pPayloadListener->endElement(pBFD->hDecoderHandler);
		pop_context(pBFD);
		#if CONFIG_FEATURE_MIXED == 1
			pBFD->buffers.mixed = pBFD->buffers.parameter1;   
		#endif
	}
	else{
		popSchemaID(pFC);


		pFC->iJumpToPos = pop32(pBFD);

		popCastInfo(pBFD, &pFC->ecast);
		if(getGlobalPositionInBits(pBFD->pBitstream) == pFC->iJumpToPos){
			if(isToGoToSecondPass(pBFD, pFC, &pFC->ecast, bFrozen)){
				return EW_OK;
			}
			if(pFC->sendEndSkippableEvent)
				pFC->sendEndSkippableEvent(((EwDecoder*)((EwBytecodeFunctionDecoder*)pBFD)->hDecoderHandler)->pCodecFactory);
			#if CONFIG_FEATURE_MIXED == 1
	            if (pBFD->buffers.mixed != 0 && readOneBit(pBFD->pBitstream) == 0)
					executeStrCodec(pBFD);
			#endif
			#if CONFIG_FEATURE_SKIP == 1
				if (pBFD->buffers.iSkipDepth == (EwInt)pBFD->buffers.iStackDepth)
					pBFD->buffers.iSkipDepth = NO_SKIP_DEPTH;
				if(!pFC->bBCSkip && !pFC->bBCSkipPrev)
				if (pBFD->buffers.iSkipDepth == NO_SKIP_DEPTH)
			#endif
				pBFD->pPayloadListener->endElement(pBFD->hDecoderHandler);
			pop_context(pBFD);
			#if CONFIG_FEATURE_MIXED == 1
				pBFD->buffers.mixed = pBFD->buffers.parameter1;   
			#endif
			pFC->bFrozen = bFrozen;
		}
		else{
			if(readSchema(pBFD, pFC)){
				if(isToGoToSecondPass(pBFD, pFC, &pFC->ecast, bFrozen))
					return EW_OK;

				if(pFC->sendEndSkippableEvent)
					pFC->sendEndSkippableEvent(((EwDecoder*)((EwBytecodeFunctionDecoder*)pBFD)->hDecoderHandler)->pCodecFactory);

				#if CONFIG_FEATURE_MIXED == 1
					if (pBFD->buffers.mixed != 0 && readOneBit(pBFD->pBitstream) == 0)
						executeStrCodec(pBFD);
				#endif

				#if CONFIG_FEATURE_SKIP == 1
					if (pBFD->buffers.iSkipDepth == (EwInt)pBFD->buffers.iStackDepth)
						pBFD->buffers.iSkipDepth = NO_SKIP_DEPTH;
					if(!pFC->bBCSkip && !pFC->bBCSkipPrev)
					if (pBFD->buffers.iSkipDepth == NO_SKIP_DEPTH)
				#endif
						pBFD->pPayloadListener->endElement(pBFD->hDecoderHandler);
				pop_context(pBFD);

				setBitPosition(pBFD->pBitstream, pFC->iJumpToPos);
				pFC->bFrozen = bFrozen;
				#if CONFIG_FEATURE_MIXED == 1
		            pBFD->buffers.mixed = pBFD->buffers.parameter1;   
				#endif
            }
			else{

				pFC->ecast.expected_type_id = pFC->ecast.real_type_id;
				pFC->prev_content = pFC->ecast.content;
				pFC->bInDelta = true;
				readMultiCastInfoDeltaBlock(pBFD, pFC, &pFC->ecast);

				executePC(pBFD, pFC, &pFC->ecast, bFrozen);
			}
		}
	}

	return EW_OK;
}
#undef pBFD

void executePC(EwBytecodeFunctionDecoder* pBFD, EwCompatibilityBlock *pFC, EwCastInfo* cast, EwBool bFrozen){
		pop_context(pBFD);

		#if CONFIG_FEATURE_MIXED == 1
			pBFD->buffers.mixed = pBFD->buffers.parameter1;
		#endif
		push_context(pBFD);
		pBFD->byMode = ELT;

        pushCastInfo(pBFD, cast);

		push32(pBFD, pFC->iJumpToPos);

		push32(pBFD, pFC->bMono?1:0);
		push32(pBFD, bFrozen?1:0);

		if(((signed char)getTypeInfo(pBFD->pPBD, cast->real_type_id)) < 0 ){
			pFC->bInDelta = false;
			return;
		}

        pBFD->buffers.base_type_id		= cast->expected_type_id;
        pBFD->buffers.element_type_id	= cast->real_type_id;

        execute_type_id(pBFD, cast->real_type_id);
}

EwU32 getContent(EwPBD* pPBD, EwU32 type_id){
	EwU32 fid=get(pPBD, pPBD->pbyTypeFunctionMap+type_id*pPBD->byFunctionIdSize, pPBD->byFunctionIdSize);
	return get(pPBD, (fid>>1) + pPBD->pbyBytecodeFunctionTable + 2 + pPBD->byFunctionIdSize, pPBD->byFunctionIdSize);
}

EwInt opcodeGF_WithCompatibility(EwBytecodeFunctionDecoderHandler pBFD, void *custom_data){
	if(((EwBytecodeFunctionDecoder*)pBFD)->buffers.parameter1 == 0)
		((EwBytecodeFunctionDecoder*)pBFD)->buffers.parameter4 = 0;
	else
		((EwBytecodeFunctionDecoder*)pBFD)->buffers.parameter4 = 1;

	((EwBytecodeFunctionDecoder*)pBFD)->buffers.parameter1=nextPC(((EwBytecodeFunctionDecoder*)pBFD)->pPBD, &((EwBytecodeFunctionDecoder*)pBFD)->pbyContext, ((EwBytecodeFunctionDecoder*)pBFD)->pPBD->byFunctionIdSize);

	if(((EwCompatibilityBlock*)custom_data)->bInDelta){
		if(((EwBytecodeFunctionDecoder*)pBFD)->buffers.parameter1 == ((EwCompatibilityBlock*)custom_data)->prev_content){
			((EwCompatibilityBlock*)custom_data)->bInDelta = false;
			return EW_OK;
		}
	}

	execute_function_id(((EwBytecodeFunctionDecoder*)pBFD), ((EwBytecodeFunctionDecoder*)pBFD)->buffers.parameter1);
	return EW_OK;
}


EwInt opcodeRA_WithCompatibility(EwBytecodeFunctionDecoderHandler pBFD, void *custom_data){
	if(((EwCompatibilityBlock*)custom_data)->bDoubleMode && !((EwCompatibilityBlock*)custom_data)->bMono){
		((EwCompatibilityBlock*)custom_data)->bBCSkip = !((EwCompatibilityBlock*)custom_data)->bBCSkip;
	}
	pop_context(((EwBytecodeFunctionDecoder*)pBFD));
	return EW_OK;
}

int registerForwardCompatibility(EwDecoder *pDecoder){
	EwCompatibilityBlock *pFC= createFC();
	pDecoder->hFCHandler = pFC;
	pDecoder->pFCFilterPL = createFCFilter(&pDecoder->pFCFilter, pFC);
	if(registerOpcode(pDecoder->pFUDecoder,OPCODE_E,
		opcodeElement_WithCompatibility, pFC)!=EW_OK){
		return !EW_OK;
	}

	if(registerOpcode(pDecoder->pFUDecoder,OPCODE_GF,
		opcodeGF_WithCompatibility, pFC)!=EW_OK){
		return !EW_OK;
	}

	if(registerOpcode(pDecoder->pFUDecoder,OPCODE_RA,
		opcodeRA_WithCompatibility, pFC)!=EW_OK){
		return !EW_OK;
	}
	
	if(registerState((void*)pDecoder->pFUDecoder,ELT,
		executeStateElt_WithCompatibility,(void*)pFC)!=EW_OK){
		return !EW_OK;
	}

	return EW_OK;
}

void releaseForwardCompatibility(EwDecoder *pDecoder){
	releaseFC((EwCompatibilityBlock*)pDecoder->hFCHandler);
	releaseFCFilter(&pDecoder->pFCFilterPL, pDecoder->pFCFilter);
}
