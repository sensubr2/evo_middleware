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



#include <string.h>

#include "EwPBD.h"
#include "EwVirtualMachine.h"
#include "EwVMTools.h"
#include "EwConfig.h"
#include "EwVMExtra.h"
#include "EwDecoderStack.h"
#include "EwDecoderMemoryManagerImpl.h"

#include "EwForwardCompatibilityImpl.h"

#include "EwCodecFactoryImpl.h"



#define MAX_SIGNED (0xFFFFFFFE)

void executeOpcode(EwDecoder *pDecoder) {
		pDecoder->op = OP_DEFAULT;
		switch (pDecoder->byMode) {
			case ROOTSEQ:
			case SEQ:
				execute_pc(pDecoder);
				if(pDecoder->op == OP_DEFAULT)
					if (pDecoder->byMode == ROOTSEQ)
						pDecoder->op = OP_LAST;
				return;
			break;
			case ELT:
				executeOpcodeElt(pDecoder);
				return;
			break;
			case OCC:
				if (pDecoder->iCounter==0) 
					pop_context(pDecoder);
				else {
					pDecoder->iCounter--;
					push_context(pDecoder);
					pDecoder->byMode=SEQ;
				}
			break;
			case OCC4:
				if (pDecoder->iCounter==0) {
					pop_context(pDecoder);
					pDecoder->pbyContext = (EwU8 *)pDecoder->buffers.parameter1;		/* Special OCC4 stuff */
				}
				else {
					pDecoder->iCounter--;
					push_context(pDecoder);
					pDecoder->byMode=SEQ;
				}
			break;
			case LIS:
				if (pDecoder->iCounter==0) {
					pDecoder->op = OP_EVENT;
					if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
					#if CONFIG_FEATURE_SKIP == 1
					if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
					#endif
						pDecoder->init.pPayloadListener->endList(pDecoder);
					pop_context(pDecoder);
					return;/* endList() cann't be OP_LAST*/
				}
				else {
					pDecoder->iCounter--;
					execute_type_id(pDecoder, (EwU32)pDecoder->pbyContext);/* execute_type_id cann't do endElement()*/
					return;
				}
			break;
		}
		return;
}

void executeCodec(EwDecoder* pDecoder, EwDecInstance* instance){
	instance->codec->decode(instance->userData, pDecoder, &pDecoder->data, &pDecoder->nativeID);
	if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
		#if CONFIG_FEATURE_SKIP == 1
		if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
		#endif
			pDecoder->init.pPayloadListener->newData(pDecoder->data, pDecoder->nativeID, pDecoder);
	instance->codec->freeOutputBuffer(instance->userData, pDecoder->data);
}

void execute_pc(EwDecoder* pDecoder) {
	EwU32 tid;

	switch(nextPC8(&pDecoder->pbyContext)) {
		case OPCODE_E:		/* Element */
			pDecoder->buffers.parameter1=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byElementNameOffsetSize);
			pDecoder->buffers.parameter2=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byTypeIdSize);

			opcode_e(pDecoder);
			return;
		break;

		case OPCODE_A1:		/* Mandatory attribute */
			pDecoder->buffers.parameter1=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byAttributeNameOffsetSize);
			pDecoder->buffers.parameter2=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byTypeIdSize);

				pDecoder->op = OP_EVENT;
				if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
				#if CONFIG_FEATURE_SKIP == 1
					if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
				#endif
				pDecoder->init.pPayloadListener->newAttribute(
										pDecoder->buffers.parameter1, 
										getTypeNameOffset(pDecoder, pDecoder->buffers.parameter2),
										pDecoder
										);

				execute_attr_type_id(pDecoder, pDecoder->buffers.parameter2);
				return;
		break;

		case OPCODE_A2:		/* Optional attribute */
			pDecoder->buffers.parameter1=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byAttributeNameOffsetSize);
			pDecoder->buffers.parameter2=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byTypeIdSize);

				/*@@GP remove attribute_name_table !*/
				if (readOneBit(&pDecoder->bitstream)==1) {
					pDecoder->op = OP_EVENT;
					if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
					#if CONFIG_FEATURE_SKIP == 1
						if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
					#endif
						pDecoder->init.pPayloadListener->newAttribute(
										pDecoder->buffers.parameter1, 
										getTypeNameOffset(pDecoder, pDecoder->buffers.parameter2),
										pDecoder
										);

					execute_attr_type_id(pDecoder, pDecoder->buffers.parameter2);
					return;
				}
		break;

		case OPCODE_A1_EXT:		/* Mandatory attribute */
			pDecoder->buffers.parameter1=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byAttributeNameOffsetSize);
			pDecoder->buffers.parameter2=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byTypeIdSize);

			tid = nextPC(&pDecoder->pbyContext, pDecoder->pbd.byTypeIdSize);
            if(pDecoder->buffers.base_type_id < (EwInt)tid && 
				tid <= pDecoder->buffers.element_type_id){

					if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
					#if CONFIG_FEATURE_SKIP == 1
						if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
					#endif
					pDecoder->init.pPayloadListener->newAttribute(
										pDecoder->buffers.parameter1, 
										getTypeNameOffset(pDecoder, pDecoder->buffers.parameter2),
										pDecoder
										);

					execute_attr_type_id(pDecoder, pDecoder->buffers.parameter2);
					pDecoder->op =  OP_EVENT;
					return;

			}
		break;

		case OPCODE_A2_EXT:		/* Optional attribute */
			pDecoder->buffers.parameter1=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byAttributeNameOffsetSize);
			pDecoder->buffers.parameter2=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byTypeIdSize);

            tid = nextPC(&pDecoder->pbyContext, pDecoder->pbd.byTypeIdSize);
            if(pDecoder->buffers.base_type_id < (EwInt)tid && 
				tid <= pDecoder->buffers.element_type_id){

				if (readOneBit(&pDecoder->bitstream)==1) {
					if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
					#if CONFIG_FEATURE_SKIP == 1
						if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
					#endif
					pDecoder->init.pPayloadListener->newAttribute(
										pDecoder->buffers.parameter1, 
										getTypeNameOffset(pDecoder, pDecoder->buffers.parameter2),
										pDecoder
										);

					execute_attr_type_id(pDecoder, pDecoder->buffers.parameter2);
					pDecoder->op = OP_EVENT;
					return;
				}
			}
		break;

		case OPCODE_RA:
			if(pDecoder->bDoubleMode && !pDecoder->bMono){
					pDecoder->bBCSkip = !pDecoder->bBCSkip;
			}

		case OPCODE_R:
			pop_context(pDecoder);
		break;

		case OPCODE_O1_8:	/* Occurrence 0 1 */
			pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext);

O1_P:			
				/*  jump ? */
				if (readOneBit(&pDecoder->bitstream)==0) 
					pDecoder->pbyContext = pDecoder->buffers.parameter1 + pDecoder->pbyContext;		
		break;

		case OPCODE_O1_16:	/*  Occurrence 0 1 */
			pDecoder->buffers.parameter1=nextPC16(&pDecoder->pbyContext);

				goto O1_P;
		break;

		/* @@ This Opcode has to be tested ! (never occurs in MPEG-7) */
		case OPCODE_O2_8:	/* Occurrence 0 a */
			pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext); /* Jump */
			pDecoder->buffers.parameter2=nextPC8(&pDecoder->pbyContext); /* Nbits*/


O2_P:			pDecoder->buffers.i=(EwU32)pDecoder->pbyContext;						/* Save temp pc*/
				pDecoder->pbyContext = pDecoder->buffers.parameter1 + pDecoder->pbyContext;	
				if (readOneBit(&pDecoder->bitstream)) { /* Next instruction */
					pDecoder->buffers.parameter1 = readInt(&pDecoder->bitstream, pDecoder->buffers.parameter2);		/* Value */

					if (pDecoder->buffers.parameter1>0) {
						push_context(pDecoder);
						pDecoder->byMode=OCC;
						pDecoder->iCounter=pDecoder->buffers.parameter1;
						pDecoder->pbyContext = (EwU8 *)pDecoder->buffers.i;
					}
				}
		break;

		case OPCODE_O2_16:
			pDecoder->buffers.parameter1=nextPC16(&pDecoder->pbyContext);
			pDecoder->buffers.parameter2=nextPC8(&pDecoder->pbyContext);

				goto O2_P;
		break;

		case OPCODE_O3_8:	/* Occurrence 0 * */
			pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext);

O3_P:			pDecoder->buffers.i=(EwU32)pDecoder->pbyContext;						/* Save temp pc */
				pDecoder->pbyContext = pDecoder->buffers.parameter1 + pDecoder->pbyContext;				/* Next instruction */

				if (readOneBit(&pDecoder->bitstream)) {
					push_context(pDecoder);
					pDecoder->byMode = OCC;
					pDecoder->iCounter = readIntVlc(&pDecoder->bitstream);
					pDecoder->pbyContext = (EwU8 *)pDecoder->buffers.i;
				} 
		break;

		case OPCODE_O3_16:
			pDecoder->buffers.parameter1=nextPC16(&pDecoder->pbyContext);

				goto O3_P;
		break;

		case OPCODE_O4:		/* Occurrence 1 a */
			pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext);

				/* At this stage, we don't know the next instruction pc.
				  Therefore, pc is here incorrect. That is why a
				  special OCC4 mode is needed. When restoring from
				  an OCC4 context, we will use the local PC (from the
				  the OCC4 context) instead of taking this one (which
				  is incorrect at this tage)
				*/
				push_context(pDecoder);
				pDecoder->byMode=OCC4;
				pDecoder->iCounter=1+readInt(&pDecoder->bitstream, pDecoder->buffers.parameter1);
		break;

		case OPCODE_O5:		/* Occurence 1 * */
				/*  See O4 comments */
				push_context(pDecoder);
				pDecoder->byMode = OCC4;
				pDecoder->iCounter = 1 + readIntVlc(&pDecoder->bitstream);
		break;

		case OPCODE_O6_8:	/* Occurence a b */
			pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext);
			pDecoder->buffers.parameter2=nextPC8(&pDecoder->pbyContext);

O6_P:			/* See O4 comments */
				push_context(pDecoder);
				pDecoder->byMode=OCC4;
				pDecoder->iCounter=pDecoder->buffers.parameter2+readInt(&pDecoder->bitstream, pDecoder->buffers.parameter1);
		break;

		case OPCODE_O6_16:
			pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext);
			pDecoder->buffers.parameter2=nextPC16(&pDecoder->pbyContext);

				goto O6_P;
		break;

		case OPCODE_O6_32:
			pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext);
			pDecoder->buffers.parameter2=nextPC32(&pDecoder->pbyContext);

				goto O6_P;
			break;

		case OPCODE_O7_8:	/* Occurence a * */
			pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext);

O7_P:			/* See O4 comments */
				push_context(pDecoder);
				pDecoder->byMode = OCC4;
				pDecoder->iCounter = pDecoder->buffers.parameter1 + readIntVlc(&pDecoder->bitstream);
		break;

		case OPCODE_O7_16:
			pDecoder->buffers.parameter1=nextPC16(&pDecoder->pbyContext);

				goto O7_P;
		break;

		case OPCODE_O7_32:
			pDecoder->buffers.parameter1=nextPC32(&pDecoder->pbyContext);

				goto O7_P;
			break;
		case OPCODE_C_8:
			if(pDecoder->buffers.byFirstPass){
				nextPC8(&pDecoder->pbyContext);
				pDecoder->buffers.parameter1 = getNbOfGEBitsFromFatherSchemaID(pDecoder, getCurrentSchemaID(pDecoder));
			}
			else
				pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext);

			pDecoder->buffers.parameter2=nextPC8(&pDecoder->pbyContext);					/* Saut global */

			pDecoder->buffers.parameter2+=(EwUInt)pDecoder->pbyContext;

				pDecoder->buffers.i=readInt(&pDecoder->bitstream, pDecoder->buffers.parameter1);
				pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext);
				while(pDecoder->buffers.i!=0) { pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext); pDecoder->buffers.i--; }

				pDecoder->buffers.parameter1=(EwU32)(pDecoder->pbyContext + pDecoder->buffers.parameter1);

				pDecoder->pbyContext = (EwU8 *)pDecoder->buffers.parameter2;
				push_context(pDecoder);
				pDecoder->byMode = SEQ;
				pDecoder->pbyContext = (EwU8 *)pDecoder->buffers.parameter1;

		break;

		case OPCODE_C_16:
			if(pDecoder->buffers.byFirstPass){
				pDecoder->buffers.parameter1 = nextPC8(&pDecoder->pbyContext);
				pDecoder->buffers.parameter1 = getNbOfGEBitsFromFatherSchemaID(pDecoder, getCurrentSchemaID(pDecoder));
			}
			else
				pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext);

			pDecoder->buffers.parameter2=nextPC16(&pDecoder->pbyContext);					/* Saut global */
			pDecoder->buffers.parameter2+=(EwUInt)pDecoder->pbyContext;
			
				pDecoder->buffers.i=readInt(&pDecoder->bitstream, pDecoder->buffers.parameter1);
				pDecoder->buffers.parameter1=nextPC16(&pDecoder->pbyContext);
				while(pDecoder->buffers.i!=0) { pDecoder->buffers.parameter1=nextPC16(&pDecoder->pbyContext); pDecoder->buffers.i--; }

				pDecoder->buffers.parameter1=(EwU32)(pDecoder->pbyContext + pDecoder->buffers.parameter1);
				pDecoder->pbyContext = (EwU8 *)pDecoder->buffers.parameter2;
				push_context(pDecoder);
				pDecoder->byMode = SEQ;
				pDecoder->pbyContext = (EwU8 *)pDecoder->buffers.parameter1;
		break;

		case OPCODE_GF:
			pDecoder->buffers.parameter1=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byFunctionIdSize);


				if(pDecoder->buffers.bInDelta){
					if(pDecoder->buffers.parameter1 == pDecoder->buffers.prev_content){
						pDecoder->buffers.bInDelta = false;
						break;
					}
				}

			execute_function_id(pDecoder, pDecoder->buffers.parameter1);
		break;

		case OPCODE_GT:
			pDecoder->buffers.parameter1=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byTypeIdSize);

			if(pDecoder->elCodecInstance){
				executeCodec(pDecoder, pDecoder->elCodecInstance);
				pDecoder->elCodecInstance = 0;
			}
			else{
				execute_function_id(pDecoder, get(pDecoder->pbd.pbyTypeFunctionMap+pDecoder->buffers.parameter1*pDecoder->pbd.byFunctionIdSize, pDecoder->pbd.byFunctionIdSize));
			}
			break;

		case OPCODE_ST:
			if(pDecoder->elCodecInstance){
				executeCodec(pDecoder, pDecoder->elCodecInstance);
				pDecoder->elCodecInstance = 0;
				pop_context(pDecoder);
			}
			break;

		case OPCODE_EN_8:
			pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext);
			pDecoder->buffers.parameter2=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byTypeIdSize);
			
EN_P:		
				pDecoder->buffers.i=readInt(&pDecoder->bitstream, ewlog2(pDecoder->buffers.parameter1));
				pDecoder->buffers.parameter2=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byConstantDataOffsetSize);
				pDecoder->buffers.parameter1=pDecoder->buffers.parameter1 - pDecoder->buffers.i - 1;
				while(pDecoder->buffers.i!=0) { pDecoder->buffers.parameter2=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byConstantDataOffsetSize); pDecoder->buffers.i--; }

				/* Repositionnement */
				while(pDecoder->buffers.parameter1!=0) { nextPC(&pDecoder->pbyContext, pDecoder->pbd.byConstantDataOffsetSize); pDecoder->buffers.parameter1--; }

				pDecoder->op = OP_EVENT;
				if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
				#if CONFIG_FEATURE_SKIP == 1
				if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
				#endif
					pDecoder->init.pPayloadListener->newData(
						pDecoder->buffers.parameter2 + pDecoder->pbd.pbyConstantDataTable, EW_STRING_UTF8,
						pDecoder);

				return;
		break; 

		case OPCODE_EN_16:
			pDecoder->buffers.parameter1=nextPC16(&pDecoder->pbyContext);
			pDecoder->buffers.parameter2=nextPC(&pDecoder->pbyContext,pDecoder->pbd.byTypeIdSize);

				goto EN_P;
		break;


		/*@@GP OPTI in PBD V2, simple type codecs won't have a Return command and
		for unions, the number of unionable types won't be coded anymore
		*but log of number of unionable types instead. see enumerations.
		*/
		case OPCODE_U_8:
			pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext);
			
U_P:			pDecoder->buffers.i=0;			
				pDecoder->buffers.i=readInt(&pDecoder->bitstream, ewlog2(pDecoder->buffers.parameter1));
				pDecoder->buffers.parameter2=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byTypeIdSize);
				pDecoder->buffers.parameter1=pDecoder->buffers.parameter1-pDecoder->buffers.i-1;
				while(pDecoder->buffers.i!=0) { pDecoder->buffers.parameter2=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byTypeIdSize); pDecoder->buffers.i--; }

				/* Repositionnement */
				while(pDecoder->buffers.parameter1!=0) { nextPC(&pDecoder->pbyContext, pDecoder->pbd.byTypeIdSize); pDecoder->buffers.parameter1--; }

				execute_type_id(pDecoder, pDecoder->buffers.parameter2);
		break;

		case OPCODE_U_16:
			pDecoder->buffers.parameter1=nextPC16(&pDecoder->pbyContext);

				goto U_P;
		break;

		case OPCODE_L1:
			pDecoder->buffers.parameter1=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byTypeIdSize);

				push_context(pDecoder);

				pDecoder->byMode = LIS;
				pDecoder->iCounter = readIntVlc(&pDecoder->bitstream);
				pDecoder->pbyContext = (EwU8 *)pDecoder->buffers.parameter1;

				pDecoder->op = OP_EVENT;
				if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
				#if CONFIG_FEATURE_SKIP == 1
				if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
				#endif
					pDecoder->init.pPayloadListener->startList(
						pDecoder->iCounter, 
						getTypeNameOffset(pDecoder, pDecoder->buffers.parameter1),
						pDecoder
					);
				return;
		break;

		case OPCODE_L2_8:
			pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext);
			pDecoder->buffers.parameter2=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byTypeIdSize);

L2_8:			push_context(pDecoder);

				pDecoder->byMode = LIS;
				pDecoder->iCounter = readIntVlc(&pDecoder->bitstream) + pDecoder->buffers.parameter1;
				pDecoder->pbyContext = (EwU8 *)pDecoder->buffers.parameter2;

				pDecoder->op = OP_EVENT;
				if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
				#if CONFIG_FEATURE_SKIP == 1
				if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
				#endif
					pDecoder->init.pPayloadListener->startList(
						pDecoder->iCounter,
						getTypeNameOffset(pDecoder, pDecoder->buffers.parameter2),
						pDecoder
					);
				return;
		break;

		case OPCODE_L2_16:
			pDecoder->buffers.parameter1=nextPC16(&pDecoder->pbyContext);
			pDecoder->buffers.parameter2=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byTypeIdSize);

				goto L2_8;
		break;

		case OPCODE_L3_8:
			pDecoder->buffers.i = nextPC8(&pDecoder->pbyContext);
			pDecoder->buffers.parameter1 = nextPC8(&pDecoder->pbyContext);
			pDecoder->buffers.parameter2 = nextPC(&pDecoder->pbyContext, pDecoder->pbd.byTypeIdSize);

L3_8:			push_context(pDecoder);

				pDecoder->byMode = LIS;
				pDecoder->iCounter = pDecoder->buffers.parameter1 + readInt(&pDecoder->bitstream, pDecoder->buffers.i);
				pDecoder->pbyContext = (EwU8 *)pDecoder->buffers.parameter2;

				pDecoder->op = OP_EVENT;
				if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
				#if CONFIG_FEATURE_SKIP == 1
				if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
				#endif
					pDecoder->init.pPayloadListener->startList(
						pDecoder->iCounter,
						getTypeNameOffset(pDecoder, pDecoder->buffers.parameter2),
						pDecoder
					);
				return;
			break;

		case OPCODE_L3_16:
			pDecoder->buffers.i=nextPC8(&pDecoder->pbyContext);
			pDecoder->buffers.parameter1=nextPC16(&pDecoder->pbyContext);
			pDecoder->buffers.parameter2=nextPC(&pDecoder->pbyContext, pDecoder->pbd.byTypeIdSize);

				goto L3_8;
			break;

		case OPCODE_I1:
			pDecoder->buffers.parameter1 = nextPC8(&pDecoder->pbyContext);

			pDecoder->op = OP_EVENT;
				pDecoder->buffers.uData.m_iData=readInt(&pDecoder->bitstream, pDecoder->buffers.parameter1);
				if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
				#if CONFIG_FEATURE_SKIP == 1
				if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
				#endif
					pDecoder->init.pPayloadListener->newData(
						&pDecoder->buffers.uData.m_iData, EW_INT, pDecoder);
				return;
		break;

		case OPCODE_I2_8:
			pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext);
			pDecoder->buffers.parameter2=/*(EwU32)*/nextPCS8((EwS8**)&pDecoder->pbyContext);

I2_P:			pDecoder->buffers.uData.m_iData=readInt(&pDecoder->bitstream, pDecoder->buffers.parameter1);
				/* asserts "min < 0" !!*/
				if (pDecoder->buffers.uData.m_iData > (EwInt)MAX_SIGNED){
					pDecoder->buffers.uData.m_iData = ((EwS32)MAX_SIGNED + (EwS32)pDecoder->buffers.parameter2 + 1 + (EwS32)(pDecoder->buffers.uData.m_iData - ((EwS32)MAX_SIGNED + 1)));
				}
				else
					pDecoder->buffers.uData.m_iData = ((EwS32)pDecoder->buffers.uData.m_iData + (EwS32)pDecoder->buffers.parameter2);
				pDecoder->op = OP_EVENT;
				if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
				#if CONFIG_FEATURE_SKIP == 1
				if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
				#endif
					pDecoder->init.pPayloadListener->newData(
						&pDecoder->buffers.uData.m_iData, EW_INT,
						pDecoder);
				return;
		break;

		case OPCODE_I2_16:
			pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext);
			pDecoder->buffers.parameter2=(EwU32)nextPCS16((EwS8**)&pDecoder->pbyContext);

				goto I2_P;
				
		break;

		case OPCODE_I2_32:
			pDecoder->buffers.parameter1=nextPC8(&pDecoder->pbyContext);
			pDecoder->buffers.parameter2=(EwU32)nextPCS32((EwS8**)&pDecoder->pbyContext);

				goto I2_P;
		break;

		case OPCODE_I3:
				pDecoder->buffers.uData.m_iData=readIntVlc(&pDecoder->bitstream);
				pDecoder->op = OP_EVENT;
				if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
				#if CONFIG_FEATURE_SKIP == 1
				if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
				#endif
					pDecoder->init.pPayloadListener->newData(
						&pDecoder->buffers.uData.m_iData, EW_UINT, pDecoder);
				return;
		break;

		case OPCODE_I4_8:
			pDecoder->buffers.parameter2=nextPCS8((EwS8**)&pDecoder->pbyContext);

I4_P:			pDecoder->buffers.uData.m_iData=readIntVlc(&pDecoder->bitstream);
				/* asserts "min < 0" !!*/
				if (pDecoder->buffers.uData.m_iData > (EwInt)MAX_SIGNED){
					pDecoder->buffers.uData.m_iData = ((EwS32)MAX_SIGNED + (EwS32)pDecoder->buffers.parameter2 + 1 + (EwS32)(pDecoder->buffers.uData.m_iData - ((EwS32)MAX_SIGNED + 1)));
				}
				else
					pDecoder->buffers.uData.m_iData = ((EwS32)pDecoder->buffers.uData.m_iData + (EwS32)pDecoder->buffers.parameter2);
				pDecoder->op = OP_EVENT;
				if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
				#if CONFIG_FEATURE_SKIP == 1
				if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
				#endif
					pDecoder->init.pPayloadListener->newData(
						&pDecoder->buffers.uData.m_iData, EW_INT,
						pDecoder);
				return;
		break;

		case OPCODE_I4_16:
			pDecoder->buffers.parameter2=(EwU32)nextPCS16((EwS8**)&pDecoder->pbyContext);

				goto I4_P;
				
		break;

		case OPCODE_I4_32:
			pDecoder->buffers.parameter2=(EwU32)nextPCS32((EwS8**)&pDecoder->pbyContext);

				goto I4_P;
		break;


		case OPCODE_AA:
			while(readOneBit(&pDecoder->bitstream)){
				/* Codec QName*/
				execute_function_id(pDecoder, (CODEC_QNAME_FICTIONAL<<1)+1);/* local name of attribute*/
				if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
				#if CONFIG_FEATURE_SKIP == 1
				if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
				#endif
				pDecoder->init.pPayloadListener->newAttribute(
					EW_ANY_ATTRIBUTE_NAME_OFFSET,
					EW_ANY_TYPE_NAME_OFFSET,
					pDecoder);
				executeDefaultCodec(pDecoder);/* decodes 'value' and sends 'newData' event.*/
			};
		break;


		default:
				pDecoder->init.pPayloadListener->fatal(
				EW_FATAL_UNKNOWN_COMMAND,
				pDecoder);
				longjmp(pDecoder->mark, EW_FATAL_UNKNOWN_COMMAND);
		break;
	}
	pDecoder->op = OP_DEFAULT;

}

void execute_function_id(EwDecoder* pDecoder, EwU32 fid) {
	if (fid&0x1)  
	switch (fid>>1) {
		case CODEC_UTF8_FICTIONAL:
		case CODEC_UTF8:

label_UTF8:		pDecoder->buffers.str = (EwChar*)readUTF(&pDecoder->bitstream, &pDecoder->buffers.temp);
				if (pDecoder->buffers.temp == BS_NOT_ENOUGH_MEMORY)
					pDecoder->init.pPayloadListener->warning(
						EW_WARNING_MEMORY_NOT_AVAILABLE, pDecoder);
				else
					if (pDecoder->buffers.temp == BS_MEMORY_ALLOCATED)
						pDecoder->init.pPayloadListener->warning(
							EW_WARNING_STRING_BUFFER_MEMORY_ALLOCATED, pDecoder);
				if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
				#if CONFIG_FEATURE_SKIP == 1
				if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
				#endif
				if ((fid>>1) != CODEC_UTF8_FICTIONAL)
					pDecoder->init.pPayloadListener->newData(
					pDecoder->buffers.str,
					EW_STRING_UTF8, pDecoder);
			return;
		break;

		case CODEC_INT32:
			pDecoder->buffers.uData.m_iData = readInt(&pDecoder->bitstream, 32);
			goto INT_SEND;
		case CODEC_INT_SIGN_VLC5:
			if (readOneBit(&pDecoder->bitstream))
				pDecoder->buffers.uData.m_iData = -((EwInt)readIntVlc(&pDecoder->bitstream));
			else
				pDecoder->buffers.uData.m_iData = readIntVlc(&pDecoder->bitstream);
INT_SEND:
			pDecoder->op = OP_EVENT; 
			if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
			#if CONFIG_FEATURE_SKIP == 1
			if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
			#endif
				pDecoder->init.pPayloadListener->newData(
					&(pDecoder->buffers.uData.m_iData), EW_INT, pDecoder);
			return;
		break;

		case CODEC_DOUBLE:
			pDecoder->buffers.uData.m_dData=readDouble(&pDecoder->bitstream);
			pDecoder->op = OP_EVENT; 
			if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
			#if CONFIG_FEATURE_SKIP == 1
			if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
			#endif
				pDecoder->init.pPayloadListener->newData(
					&pDecoder->buffers.uData.m_dData, EW_DOUBLE, pDecoder);
			return;
		break;

		case CODEC_FLOAT:
			pDecoder->buffers.uData.m_fData=readFloat(&pDecoder->bitstream);
			pDecoder->op = OP_EVENT; 
			if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
			#if CONFIG_FEATURE_SKIP == 1
			if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
			#endif
				pDecoder->init.pPayloadListener->newData(
					&pDecoder->buffers.uData.m_fData, EW_FLOAT, pDecoder);
			return;
		break;

		case CODEC_BOOLEAN:
			pDecoder->buffers.uData.m_iData=readOneBit(&pDecoder->bitstream);
			pDecoder->op = OP_EVENT; 
			if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
			#if CONFIG_FEATURE_SKIP == 1
			if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
			#endif
				pDecoder->init.pPayloadListener->newData(
					&pDecoder->buffers.uData.m_iData, EW_BOOLEAN, pDecoder);
			return;
		break;

		case CODEC_DVB_CONTROLLED_TERM:
			readOneBit(&pDecoder->bitstream);
		case CODEC_DVB_DATETIME:
		case CODEC_DVB_DURATION:
		case CODEC_DVB_LOCATOR:
			goto label_UTF8;
			break;
		case CODEC_QNAME_FICTIONAL:
		case CODEC_QNAME:
			pDecoder->bitstream.pStaticBuffer[0] = readByte(&pDecoder->bitstream, 8);
			/**/
			if(pDecoder->init.pInit->iNbNamespaces > 0){
		        if(pDecoder->bitstream.pStaticBuffer[0] >= pDecoder->init.pInit->iNbNamespaces)
				    pDecoder->bitstream.pStaticBuffer[0] += pDecoder->pbd.byNumberOfNamespace - pDecoder->init.pInit->iNbNamespaces;
				else
					pDecoder->bitstream.pStaticBuffer[0] = pDecoder->aNewNamespaceIndex[pDecoder->bitstream.pStaticBuffer[0]];
			}
			/**/
			pDecoder->bitstream.pStaticBuffer++;
			pDecoder->bitstream.iStringBufferSize--;
			executeDefaultCodecFict(pDecoder);
			pDecoder->bitstream.iStringBufferSize++;
			pDecoder->bitstream.pStaticBuffer--;
			if ((fid>>1) == CODEC_QNAME)
				if(!pDecoder->bBCSkip && !pDecoder->bBCSkipPrev)
				#if CONFIG_FEATURE_SKIP == 1
				if (pDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
				#endif
				pDecoder->init.pPayloadListener->newData(
					pDecoder->bitstream.pStaticBuffer + 1, EW_QNAME, pDecoder);
		break;
		default:
			pDecoder->init.pPayloadListener->fatal(
				EW_FATAL_UNKNOWN_CODEC, pDecoder);
			longjmp(pDecoder->mark, EW_FATAL_UNKNOWN_CODEC);
		break;
	}
	else {
		push_context(pDecoder);
		pDecoder->byMode = SEQ;
		pDecoder->pbyContext = (fid>>1) + pDecoder->pbd.pbyBytecodeFunctionTable;
	}
	pDecoder->op = OP_DEFAULT; 
	return;
}

void execute_type_id(EwDecoder* pDecoder, EwU32 type_id) {
	EwU32 function_id;
	EwInt instanceID = getCodecInstanceID(pDecoder, type_id);
	EwDecInstance* instance;
	if(instanceID == UNKNOWN_CODEC_MAPPING){
		/* no information in Decoder Init about Codec*/
		function_id=get(pDecoder->pbd.pbyTypeFunctionMap+type_id*pDecoder->pbd.byFunctionIdSize, pDecoder->pbd.byFunctionIdSize);
		execute_function_id(pDecoder, function_id);
	}
	else{/* a codec has been defined by Decoder Init*/
		instance = getCodec(pDecoder, instanceID);
		if(instance->codec == 0){
			/* codec has NOT been registered*/
			pDecoder->init.pPayloadListener->fatal(
				EW_FATAL_UNREGISTERED_CODEC, pDecoder);
			longjmp(pDecoder->mark, EW_FATAL_UNREGISTERED_CODEC);
		}
		else{
			/* codec has been registered */
			function_id=get(pDecoder->pbd.pbyTypeFunctionMap+type_id*pDecoder->pbd.byFunctionIdSize, pDecoder->pbd.byFunctionIdSize);
			if ((function_id&0x1)) {
				/* execute immediately*/
				executeCodec(pDecoder, instance);
			}
			else{
				pDecoder->elCodecInstance = instance;
				execute_function_id(pDecoder, function_id);
			}
		}
	}
}

void execute_attr_type_id(EwDecoder* pDecoder, EwU32 type_id) {
	EwU32 function_id;
	EwInt instanceID = getCodecInstanceID(pDecoder, type_id);
	EwDecInstance* instance;
	if(instanceID == UNKNOWN_CODEC_MAPPING){
		/* no information in Decoder Init about Codec*/
		function_id=get(pDecoder->pbd.pbyTypeFunctionMap+type_id*pDecoder->pbd.byFunctionIdSize, pDecoder->pbd.byFunctionIdSize);
		execute_function_id(pDecoder, function_id);
	}
	else{/* a codec has been defined by Decoder Init*/
		instance = getCodec(pDecoder, instanceID);
		if(instance->codec == 0){
			/* codec has NOT been registered*/
			pDecoder->init.pPayloadListener->fatal(
				EW_FATAL_UNREGISTERED_CODEC, pDecoder);
			longjmp(pDecoder->mark, EW_FATAL_UNREGISTERED_CODEC);
		}
		else{
			/* codec has been registered */
			executeCodec(pDecoder, instance);
		}
	}
}

EwInt readFUHeader(EwDecoder* pDecoder){/* without ZipCode NamespaceList and Path */
	EwInt iNbBytes = 0;
	EwInt old = (EwU32)pDecoder->bitstream.bitstreamdata;
	old +=pDecoder->bitstream.bitpos/8; 
	/*read 'length'*/
	pDecoder->currentFU.iNextFUPosition = readIntVlc8(&pDecoder->bitstream, &iNbBytes);
	pDecoder->currentFU.iNextFUPosition += old + iNbBytes  - 4;
	/*read 'command'*/
	pDecoder->currentFU.command = readByte(&pDecoder->bitstream, 4);/* don't verify the command code !*/
	/*read 'schemaID' */
	if(readSchema(pDecoder)){
		if (pDecoder->init.pPayloadListener)
			pDecoder->init.pPayloadListener->warning(EW_WARNING_PATH_SCHEMA_ID_NOT_RECOGNIZED, pDecoder);
		return EW_PARSING_ERROR;
	}

	/*read 'ContextModeCode' that must be equal to 1*/
	if (readByte(&pDecoder->bitstream, 3) != 1)
		return EW_PARSING_ERROR; /*is not correct*/

	return EW_OK;
}

void executeStrCodec(EwDecoder* pDecoder){
	EwDecInstance* instance;
	if(pDecoder->codecFactory.iStrCodecInstanceID == UNKNOWN_CODEC_MAPPING){
		execute_function_id(pDecoder, (CODEC_UTF8<<1)+1); 
	}
	else{/* a codec has been defined by Decoder Init*/
		instance = getCodec(pDecoder, pDecoder->codecFactory.iStrCodecInstanceID);
		if(instance->codec == 0){
			pDecoder->init.pPayloadListener->fatal(
				EW_FATAL_UNREGISTERED_CODEC, pDecoder);
			longjmp(pDecoder->mark, EW_FATAL_UNREGISTERED_CODEC);
		}
		else{
			executeCodec(pDecoder, instance);
		}
	}
}

void executeDefaultCodecFict(EwDecoder* pDecoder){
		execute_function_id(pDecoder, (CODEC_UTF8_FICTIONAL<<1)+1); 
}

void executeDefaultCodec(EwDecoder* pDecoder){
		execute_function_id(pDecoder, (CODEC_UTF8<<1)+1); 
}
