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



/** Opcodes implementation
 * @file   EwOpcodesImplementation.c
 *******************************************************************************/

 /*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwOpcodesImplementation.h"
#include "EwVMExtra.h"
#include "EwContext.h"
#include "EwVMTools.h"
#include "EwPBD.h"
#include "EwBytecodeFunctionDecoder.h"
#include "EwGlobal.h"
#include "EwConfig.h"

 /*******************************************************************************
 * Implementation
 *******************************************************************************/

#define pBFDecoder ((EwBytecodeFunctionDecoder*)hDecoder)
EwInt opcodeElement_nocompatibility(EwBytecodeFunctionDecoderHandler hDecoder, void *opcode_data){
	EwU32 ppp;
	EwInt offset, castoffset;

	pBFDecoder->buffers.parameter1=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext,pBFDecoder->pPBD->byElementNameOffsetSize);
	pBFDecoder->buffers.parameter2=nextPC(pBFDecoder->pPBD, &pBFDecoder->pbyContext,pBFDecoder->pPBD->byTypeIdSize);

#if CONFIG_FEATURE_MIXED
	if (pBFDecoder->buffers.mixed)
		if (!readOneBit(pBFDecoder->pBitstream))
			execute_function_id(pBFDecoder, (CODEC_UTF8<<1)+1);
#endif

#if CONFIG_FEATURE_SUBTYPING
		pBFDecoder->buffers.i = ewget8(pBFDecoder->pPBD, pBFDecoder->pPBD->pbyTypeNbSubtypeMap+pBFDecoder->buffers.parameter2 * pBFDecoder->pPBD->bySubtypeInfoSize);
#ifdef __ROBUSTNESS__
		if(pBFDecoder->pPBD->iNbPBDErrors) {
			pBFDecoder->op = OP_LAST;
			return EW_PARSING_ERROR;
		}
#endif
		if (pBFDecoder->pPBD->byAllowsPartialInstantiation){
			if (readOneBit(pBFDecoder->pBitstream)) {
				ppp = pBFDecoder->buffers.parameter2;
				if (pBFDecoder->buffers.i&0x20){
					pBFDecoder->buffers.temp =
						readByte(pBFDecoder->pBitstream, (pBFDecoder->buffers.i&0x0f) +
						((pBFDecoder->buffers.i&0x10)>>4));
					if (pBFDecoder->buffers.temp == 0)
						pBFDecoder->buffers.parameter2 = 0;
					else
					pBFDecoder->buffers.parameter2 += pBFDecoder->buffers.temp;
				}
				else
					pBFDecoder->buffers.parameter2 = 0;
				
				pBFDecoder->buffers.i = ppp;
			}
			else
				pBFDecoder->buffers.i = pBFDecoder->buffers.parameter2;
		}
		else{
			if (pBFDecoder->buffers.i&0x20) {
				if (readOneBit(pBFDecoder->pBitstream)) {
					ppp = pBFDecoder->buffers.parameter2;
					pBFDecoder->buffers.parameter2 += readByte(pBFDecoder->pBitstream,
						pBFDecoder->buffers.i&0x0f) + 1;
					pBFDecoder->buffers.i = ppp;
				} else
					pBFDecoder->buffers.i = pBFDecoder->buffers.parameter2;
			}
			else
				pBFDecoder->buffers.i = pBFDecoder->buffers.parameter2;
		}
#endif
		if (pBFDecoder->buffers.parameter2 != 0 || !pBFDecoder->pPBD->byAllowsPartialInstantiation){
#if CONFIG_FEATURE_SKIP == 1
			if (pBFDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
#endif
			{
				offset = getTypeNameOffset(pBFDecoder->pPBD, pBFDecoder->buffers.i);
				castoffset = pBFDecoder->buffers.i == pBFDecoder->buffers.parameter2 ? EW_NO_CAST :	
					get(pBFDecoder->pPBD, pBFDecoder->pPBD->pbyTypeTypeNameOffsetMap + pBFDecoder->buffers.parameter2 *
					pBFDecoder->pPBD->byTypeNameOffsetSize, pBFDecoder->pPBD->byTypeNameOffsetSize);
#ifdef __ROBUSTNESS__
				if(pBFDecoder->pPBD->iNbPBDErrors) {
					pBFDecoder->op = OP_LAST;
					return EW_PARSING_ERROR;
				}
#endif
				pBFDecoder->pPayloadListener->startElement(
				pBFDecoder->buffers.parameter1,
				offset,
				EW_NO_SUBST,
				castoffset,
				EW_DEFAULT_FLAG, pBFDecoder->hDecoderHandler);
			}
			push_context(pBFDecoder);
			
			pBFDecoder->byMode = ELT;
			pBFDecoder->buffers.element_type_id = pBFDecoder->buffers.parameter2;
			execute_type_id(pBFDecoder, pBFDecoder->buffers.parameter2);
			
		}
		else{
#if CONFIG_FEATURE_SKIP == 1
			if (pBFDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH)
#endif
			{
				offset = getTypeNameOffset(pBFDecoder->pPBD, pBFDecoder->buffers.i);
#ifdef __ROBUSTNESS__
				if(pBFDecoder->pPBD->iNbPBDErrors) {
					pBFDecoder->op = OP_LAST;
					return EW_PARSING_ERROR;
				}
#endif
				pBFDecoder->pPayloadListener->startElement(
				pBFDecoder->buffers.parameter1,
				offset,
				EW_NO_SUBST,
				EW_NO_CAST,
				EW_DEFERRED_NODE_FLAG, pBFDecoder->hDecoderHandler);
			}
			push_context(pBFDecoder);

			pBFDecoder->byMode = ELT;
		}
#if CONFIG_FEATURE_MIXED
		pBFDecoder->buffers.parameter1 = pBFDecoder->buffers.mixed;
				pBFDecoder->buffers.i = ewget8(pBFDecoder->pPBD, pBFDecoder->pPBD->pbyTypeNbSubtypeMap +
			pBFDecoder->buffers.parameter2 * pBFDecoder->pPBD->bySubtypeInfoSize);
#ifdef __ROBUSTNESS__
		if(pBFDecoder->pPBD->iNbPBDErrors) {
			pBFDecoder->op = OP_LAST;
			return EW_PARSING_ERROR;
		}
#endif
		pBFDecoder->buffers.mixed = pBFDecoder->buffers.i&0x40;

#endif
		pBFDecoder->op = OP_EVENT;

		

	return EW_OK;
}

#undef pBFDecoder
