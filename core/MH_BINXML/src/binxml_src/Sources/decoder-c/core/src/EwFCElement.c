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
#include "EwForwardCompatibility.h"
/*******************************************************************************/
#include "EwPBD.h"
#include "EwBitstream.h"
#include "EwVMExtra.h"
#include "EwVMTools.h"
#include "EwDecoder.h"
#include "EwVirtualMachine.h"
#include "EwForwardCompatibilityImpl.h"
#include "EwDecoderMemoryManagerImpl.h"

#include "EwDecoderStack.h"
#include "EwCodecFactoryImpl.h"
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
	void pushCastInfo(EwDecoder* p, EwCastInfo* cast){
		push32(p, cast->element_offset);
		push32(p, cast->expected_type_id);
		push32(p, cast->real_type_id);
		push32(p, cast->content);
	}

    void popCastInfo(EwDecoder* p, EwCastInfo* cast){
        cast->content		= pop32(p);
        cast->real_type_id	= pop32(p);
        cast->expected_type_id	= pop32(p);
        cast->element_offset	= pop32(p);
    }

    void executeStartElement(EwDecoder* p, EwCastInfo* cast, EwBool bFrozenParent);
	void readMonoCastInfo(EwDecoder* p, EwCastInfo* cast);
	void readMultiCastInfoFirstBlock(EwDecoder* p, EwCastInfo* cast);
	void readMultiCastInfoDeltaBlock(EwDecoder* p, EwCastInfo* cast);
    void executePC(EwDecoder* p, EwCastInfo* cast, EwBool bFrozen);
	EwU32 getContent(EwDecoder* p, EwU32 type_id);

	void setFirstPassState(EwDecoder* p, EwCastInfo* cast){
		p->iStartMultiBlockPos = getGlobalPositionInBits(&p->bitstream);
		p->pbyStartMultiBlockContext = p->pbyContext;		
		p->bDoubleMode = true;
		p->bSkipContent = true;

		p->bBlackPass = true;

		pushSkipContent(p);
		p->cast = *cast;
		p->bBCSkip = false;
		pushStartPoint(p);
	}

    void opcode_e(EwDecoder* p){
	EwBool bNoCast, bFrozenParent;
        p->ecast.element_offset     = p->buffers.parameter1;
        p->ecast.real_type_id       = p->buffers.parameter2;
        p->ecast.expected_type_id   = p->buffers.parameter2;
        p->ecast.flag               = p->buffers.parameter3; 
        p->buffers.parameter3	 = 0;

        if (p->buffers.mixed != 0 && readOneBit(&p->bitstream) == 0) 
		executeStrCodec(p);

        if(p->buffers.byFirstPass) {
		readMonoCastInfo(p, &p->ecast);
		p->buffers.byFirstPass = false;
		readCodingParameters(p);
		bNoCast = true;	
	}
	else
		bNoCast = false;

	bFrozenParent = p->bFrozen;

	isMulti(p);

		if(p->bMono){
		if(bNoCast)
			bNoCast = false;
		else
			readMonoCastInfo(p, &p->ecast);

            	executeStartElement(p, &p->ecast, bFrozenParent);
        }
        else{/* Multi-Version Element Content*/

            	readBlockHeader(p);
            	if(readSchema(p))
			return;

		p->buffers.prev_content = 0;
		p->buffers.bInDelta = false;
            	readMultiCastInfoFirstBlock(p, &p->ecast);

		sendStartSkippableEvent(&p->codecFactory);

		executeStartElement(p, &p->ecast, bFrozenParent);

		setFirstPassState(p, &p->ecast);
        }
    }

    void executeStartElement(EwDecoder* p, EwCastInfo* cast, EwBool bFrozenParent){
	EwInt expectedTypeNameOffset, realTypeNameOffset;

	p->buffers.base_type_id = -1;
	p->buffers.element_type_id = cast->real_type_id;

        realTypeNameOffset = getTypeNameOffset(p, cast->real_type_id);
        expectedTypeNameOffset = getTypeNameOffset(p, cast->expected_type_id);

		if(p->bMono){
#if CONFIG_FEATURE_SKIP == 1
		p->buffers.iCurrentElementDepth = p->buffers.iStackDepth;
		if (!p->bBCSkip && !p->bBCSkipPrev)
			if (p->buffers.iSkipDepth == NO_SKIP_DEPTH)
#endif
		p->init.pPayloadListener->startElement(
			cast->element_offset, 
			expectedTypeNameOffset,
			EW_NO_SUBST,
			realTypeNameOffset == expectedTypeNameOffset ? 
			EW_NO_CAST : realTypeNameOffset,
			EW_DEFAULT_FLAG, p);
	}

        push_context(p);

        if (!p->bMono){
            pushCastInfo(p, cast);

            push32(p, p->iJumpToPos);
        }
        push32(p, p->bMono?1:0);
        push32(p, bFrozenParent?1:0);

        p->byMode = ELT;
        /*if (cast->flag != DEFERRED) */
        execute_type_id(p, cast->real_type_id);

        p->buffers.parameter1	= p->buffers.mixed; 
        p->buffers.parameter2	= cast->real_type_id; 
		p->buffers.i				= get8(p->pbd.pbyTypeNbSubtypeMap + 
										cast->real_type_id * 
										p->pbd.bySubtypeInfoSize);
        p->buffers.mixed	= p->buffers.i&0x40/*isMixed(p, cast->expected_type_id, 0)*/;
    }

void readMonoCastInfo(EwDecoder* p, EwCastInfo* cast){
	#if CONFIG_FEATURE_SUBTYPING
		EwInt nbBits;
		EwByte sID = getCurrentSchemaID(p);
        
        EwBool bHasNamedSubtypes = hasNamedSubtypesFirstBlock(p, cast->expected_type_id, sID);

        if ((bHasNamedSubtypes) || p->pbd.byAllowsPartialInstantiation)
        {
            if (readOneBit(&p->bitstream) == 1)
            {
                if (bHasNamedSubtypes) {
                    nbBits = getNbSubtypeBitsFirstBlock(p, cast->expected_type_id, sID);
                    if (p->pbd.byAllowsPartialInstantiation) {
                        cast->real_type_id = cast->expected_type_id + 
							readByte(&p->bitstream, 
							nbBits + sizeIncrease(p, cast->expected_type_id));
                        if (cast->real_type_id == cast->expected_type_id)
                            cast->flag = DEFERRED;
                        else
                            cast->flag = CAST;
                    }
                    else {
                        cast->real_type_id = cast->expected_type_id + readByte(&p->bitstream, nbBits) + 1;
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

void readMultiCastInfoFirstBlock(EwDecoder* p, EwCastInfo* cast){
	EwInt nbBits;
	if (readOneBit(&p->bitstream)) {

	if(hasNamedSubtypesFirstBlock(p, cast->expected_type_id, getCurrentSchemaID(p))){
		nbBits = getNbSubtypeBitsFirstBlock(p, cast->expected_type_id, getCurrentSchemaID(p));
		cast->real_type_id = getSubtypeIDFirstBlock(p, cast->expected_type_id, readByte(&p->bitstream, nbBits) + 1, getCurrentSchemaID(p));
	    cast->flag = CAST;
	}
	else{
		cast->real_type_id = cast->expected_type_id;
	    cast->flag = CAST;
	}
	}
	cast->content = getContent(p, cast->real_type_id);
}

void readMultiCastInfoDeltaBlock(EwDecoder* p, EwCastInfo* cast){
	EwInt nbBits;

    nbBits = getNbSubtypeBitsDeltaBlock(p, cast->expected_type_id, getPreviousSchemaID(p), getCurrentSchemaID(p));
    cast->real_type_id = getSubtypeIDDeltaBlock(p, cast->expected_type_id, readByte(&p->bitstream, nbBits) + 1, getCurrentSchemaID(p));
    cast->flag = CAST;

	cast->content = getContent(p, cast->real_type_id);


	popSkipContent(p);
	pushSkipContent(p);
	if(p->bSkipContent)
		p->bBCSkip = false;
	else
		p->bBCSkip = true;
}

EwBool isToGoToSecondPass(EwDecoder *p, EwCastInfo* cast, EwBool bFrozen){
	EwInt expectedTypeNameOffset, realTypeNameOffset;

		popStartPoint(p);
		popSkipContent(p);

		if(p->bBlackPass){

        realTypeNameOffset = getTypeNameOffset(p, cast->real_type_id);
        expectedTypeNameOffset = getTypeNameOffset(p, cast->expected_type_id);

		#if CONFIG_FEATURE_SKIP == 1
			p->buffers.iCurrentElementDepth = p->buffers.iStackDepth;
			if (!p->bBCSkipPrev)
			if (p->buffers.iSkipDepth == NO_SKIP_DEPTH)
		#endif
		p->init.pPayloadListener->startElement(
			p->cast.element_offset,
			expectedTypeNameOffset,
			EW_NO_SUBST,
			realTypeNameOffset == expectedTypeNameOffset ? 
			EW_NO_CAST : realTypeNameOffset,
			EW_DEFAULT_FLAG, p);


			p->bDoubleMode = true;
			p->bSkipContent = true;
			p->bBCSkip = false;

			p->stack[p->iDepth] = p->iTmpSchemaID;
			p->iDepth++;

			pushStartPoint(p);

			p->bBlackPass = false;
			pushSkipContent(p);

			setBitPosition(&p->bitstream, p->iStartMultiBlockPos);
			p->buffers.base_type_id = -1;
			p->buffers.element_type_id = p->cast.real_type_id;

	        pushCastInfo(p, &p->cast);
			push32(p, p->iJumpToPos);
			push32(p, p->bMono?1:0);
			push32(p, bFrozen?1:0);

			execute_type_id(p, cast->real_type_id);
			p->pbyContext = p->pbyStartMultiBlockContext;

			return true;
		}
		else{


		if(p->bSkipContent){
			p->bSkipContent = false;
			pushSkipContent(p);

			p->stack[p->iDepth] = p->iTmpSchemaID;
			p->iDepth++;

			pushStartPoint(p);

			setBitPosition(&p->bitstream, p->iStartMultiBlockPos);
			p->buffers.base_type_id = -1;
			p->buffers.element_type_id = p->cast.real_type_id;

	        pushCastInfo(p, &p->cast);
			push32(p, p->iJumpToPos);
			push32(p, p->bMono?1:0);
			push32(p, bFrozen?1:0);

			p->bBCSkip = true;
			execute_type_id(p, cast->real_type_id);
			p->pbyContext = p->pbyStartMultiBlockContext;

			p->bSkipContent = false;
			return true;
		}
		else{
			p->bBCSkip = false;
			return false;
		}
		}
	return false;
}

void executeOpcodeElt(EwDecoder* p){
 	EwBool bFrozen = pop32(p) == 1;

	p->bMono = pop32(p) == 1;

                if(p->bMono){
		p->bFrozen = bFrozen;

		if (p->buffers.mixed != 0 && readOneBit(&p->bitstream) == 0)
			executeStrCodec(p);
		pop_context(p);
#if CONFIG_FEATURE_SKIP == 1
					if (p->buffers.iSkipDepth == p->buffers.iStackDepth)
			p->buffers.iSkipDepth = NO_SKIP_DEPTH;
		if(!p->bBCSkip && !p->bBCSkipPrev)
			if (p->buffers.iSkipDepth == NO_SKIP_DEPTH)
#endif
				p->init.pPayloadListener->endElement(p);
		p->buffers.mixed = p->buffers.parameter1;   
	}
                else{ /* multi-block case */

		popSchemaID(p);

		p->iJumpToPos = pop32(p);

		popCastInfo(p, &p->ecast);

                    if(getGlobalPositionInBits(&p->bitstream) == p->iJumpToPos){/* element is finished */
						if(isToGoToSecondPass(p, &p->ecast, bFrozen)){
				return;
			}
			sendEndSkippableEvent(&p->codecFactory);

			if (p->buffers.mixed != 0 && readOneBit(&p->bitstream) == 0)
				executeStrCodec(p);
			pop_context(p);
#if CONFIG_FEATURE_SKIP == 1
			if (p->buffers.iSkipDepth == p->buffers.iStackDepth)
				p->buffers.iSkipDepth = NO_SKIP_DEPTH;
			if(!p->bBCSkip && !p->bBCSkipPrev)
				if (p->buffers.iSkipDepth == NO_SKIP_DEPTH)
#endif
					p->init.pPayloadListener->endElement(p);
			p->buffers.mixed = p->buffers.parameter1;   

			p->bFrozen = bFrozen;/* sic!*/
		}
                    else{/* next block */
		/* only FC processing*/

                        if(readSchema(p)){/* not decodable : jump to final end finish element*/
							if(isToGoToSecondPass(p, &p->ecast, bFrozen)){
					return;
				}

				sendEndSkippableEvent(&p->codecFactory);

				if (p->buffers.mixed != 0 && readOneBit(&p->bitstream) == 0)
					executeStrCodec(p);
				pop_context(p);
#if CONFIG_FEATURE_SKIP == 1
				if (p->buffers.iSkipDepth == p->buffers.iStackDepth)
					p->buffers.iSkipDepth = NO_SKIP_DEPTH;
				if(!p->bBCSkip && !p->bBCSkipPrev)
					if (p->buffers.iSkipDepth == NO_SKIP_DEPTH)
#endif
						p->init.pPayloadListener->endElement(p);

				setBitPosition(&p->bitstream, p->iJumpToPos);
				p->bFrozen = bFrozen;
				p->buffers.mixed = p->buffers.parameter1;   
			}
                        else{/* is decodable : decode this Delta*/
				/* 1. cast reconfiguration */
				p->ecast.expected_type_id = p->ecast.real_type_id;
				p->buffers.prev_content = p->ecast.content;
				p->buffers.bInDelta = true;
				/* 2. type cast decoding */
				readMultiCastInfoDeltaBlock(p, &p->ecast);

				/* 3. content decoding */
				executePC(p, &p->ecast, bFrozen);
			}
		}
	}
}

/* read Delta. Only MULTI version !!! */
/* Execute two following things:
 A) stack management
 B) choice of new position in PBD depending of new 'Cast Info'rmation.
 C) prepare data to continue decoding
*/
void executePC(EwDecoder* p, EwCastInfo* cast, EwBool bFrozen){
	/* A.  stack management*/

	/* a) 'Context' has not been poped. That's right - nothing to do. */
		/* 'push_context(p);' - don't do it !*/
		pop_context(p);
		/* get Mixedness */
		/* NB1: We stand on the mixedness of the FIRST block ! */
		/* NB2: Don't read a bit of mixedness here!!! */
		p->buffers.mixed = p->buffers.parameter1;
		push_context(p);
		/* 'Mode' is not changed */
		p->byMode = ELT;

	/* b) Push new 'CastInfo'*/
        pushCastInfo(p, cast);

	/* c) Reset 'Length' info. Has not been changed - but was poped before. */
		push32(p, p->iJumpToPos);

	/* d) Reset 'Multi' info. Has not been changed - but was poped before. */
		
		push32(p, p->bMono?1:0);
		push32(p, bFrozen?1:0);
		/* type restriction test*/
		if(getTypeInfo(p, cast->real_type_id) < 0 ){
			p->buffers.bInDelta = false;
			return;
		}

	/* C. Prepare Current State*/
		/* 1. to see delta of attribute*/
        p->buffers.base_type_id		= cast->expected_type_id;
        p->buffers.element_type_id	= cast->real_type_id;
		/* 2. to see delta of content*/
		/* see call of the method for 'prev_content' definition */

	/* B. New PBD Position */
        execute_type_id(p, cast->real_type_id);
}

EwU32 getContent(EwDecoder* p, EwU32 type_id){
	EwU32 fid=get(p->pbd.pbyTypeFunctionMap+type_id*p->pbd.byFunctionIdSize, p->pbd.byFunctionIdSize);
	return get((fid>>1) + p->pbd.pbyBytecodeFunctionTable + 2 + p->pbd.byFunctionIdSize, p->pbd.byFunctionIdSize);
}
