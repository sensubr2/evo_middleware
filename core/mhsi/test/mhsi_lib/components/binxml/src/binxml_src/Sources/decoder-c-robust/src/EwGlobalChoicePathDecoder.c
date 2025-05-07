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



/**EwGlobalChoicePathdecoder class implementation
 * @file   EwGlobalChoicePathdecoder.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwOSAL_memory.h"
#include "EwPathDecoder.h"
#include "EwPBD.h"
#include "EwVMTools.h"
#include "EwVMExtra.h"

#ifdef _DEBUG
#include <stdio.h>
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

EwInt readGlobalChoiceSchemaID(EwPathDecoder *pPathDecoder, EwBitstream *pBitstream);
void releaseGlobalChoicePathDecoder(EwPathDecoder *pPathDecoder);
void resetGlobalChoicePathDecoder(EwPathDecoder *pPathDecoder);
EwU32 decodeGlobalChoicePath(EwPathDecoder *pPathDecoder, EwBitstream *pBitstream);

EwPathDecoder *createGlobalchoicePathDecoder(EwPBD *pPBD){
	EwPathDecoder *pPathDecoder;

	if(!pPBD)
		return NULL;

	pPathDecoder = (EwPathDecoder*)Ewmalloc(sizeof(EwPathDecoder));
	if(!pPathDecoder)
		return NULL;


	pPathDecoder->iNbShemas = 1;
	pPathDecoder->readSchemaID =  readGlobalChoiceSchemaID;
	pPathDecoder->decodePath = decodeGlobalChoicePath;
	pPathDecoder->release = releaseGlobalChoicePathDecoder;
	pPathDecoder->reset = resetGlobalChoicePathDecoder;
	pPathDecoder->custom_data = pPBD;

	return pPathDecoder;

}

void releaseGlobalChoicePathDecoder(EwPathDecoder *pPathDecoder){
	Ewfree(pPathDecoder);
	return;
}
void resetGlobalChoicePathDecoder(EwPathDecoder *pPathDecoder){
	return;
}
EwInt readGlobalChoiceSchemaID(EwPathDecoder *pPathDecoder, EwBitstream *pBitstream){
	int iSchemaIDEncodingSize = 0;
	int k = pPathDecoder->iNbShemas - 1;

	while (k>0) { k=k/2; iSchemaIDEncodingSize++;}

	pPathDecoder->iRootElementSchemaID = readByte(pBitstream, iSchemaIDEncodingSize);
	return 0;
}

EwU32 decodeGlobalChoicePath(EwPathDecoder *pPathDecoder, EwBitstream *pBitstream){
	EwU8* pbyContext = ((EwPBD*)pPathDecoder->custom_data)->pbyBytecodeFunctionTable;
	EwBuffers buffers;
	EwU32 opc = nextPC8(((EwPBD*)pPathDecoder->custom_data), &pbyContext);

	buffers.parameter1 = 0;

	switch(opc){
		case OPCODE_C_8:
			buffers.parameter1 = getNbOfGEBitsFromFatherSchemaID(((EwPBD*)pPathDecoder->custom_data), pPathDecoder->iRootElementSchemaID);
			nextPC8(((EwPBD*)pPathDecoder->custom_data), &pbyContext);

			buffers.parameter2=nextPC8(((EwPBD*)pPathDecoder->custom_data), &pbyContext);

			buffers.parameter2+=(EwUInt)pbyContext;

			buffers.i=readInt(pBitstream, buffers.parameter1);
			buffers.parameter1=nextPC8(((EwPBD*)pPathDecoder->custom_data), &pbyContext);
			if(buffers.i>0){ 
				buffers.parameter1 = nextPCN(((EwPBD*)pPathDecoder->custom_data), &pbyContext, 1, buffers.i); 
				buffers.i = 0;
			}
			buffers.parameter1=(EwU32)(pbyContext + buffers.parameter1);

			break;

		case OPCODE_C_16:
			buffers.parameter1 = getNbOfGEBitsFromFatherSchemaID(((EwPBD*)pPathDecoder->custom_data), pPathDecoder->iRootElementSchemaID);
			nextPC8(((EwPBD*)pPathDecoder->custom_data), &pbyContext);

			buffers.parameter2=nextPC16(((EwPBD*)pPathDecoder->custom_data), &pbyContext);
			buffers.parameter2+=(EwUInt)pbyContext;
			
			buffers.i=readInt(pBitstream, buffers.parameter1);
			buffers.parameter1=nextPC16(((EwPBD*)pPathDecoder->custom_data), &pbyContext);
			if(buffers.i>0) { 
				buffers.parameter1=
					nextPCN(((EwPBD*)pPathDecoder->custom_data), &pbyContext, 2, buffers.i); 
				buffers.i = 0; 
			}
			buffers.parameter1=(EwU32)(pbyContext + buffers.parameter1);

			break;

		case OPCODE_GF:
			buffers.parameter1=nextPC(((EwPBD*)pPathDecoder->custom_data), &pbyContext, ((EwPBD*)pPathDecoder->custom_data)->byFunctionIdSize);
			return buffers.parameter1;

		default:
#ifdef _DEBUG
		printf("Unknown root opcode found where C8/C16/GF was expected\n");
#endif
			break;
	}
	pbyContext = (EwU8*)buffers.parameter1;
	opc = nextPC8(((EwPBD*)pPathDecoder->custom_data), &pbyContext);
	if(opc == OPCODE_GF) {
		buffers.parameter1=nextPC(((EwPBD*)pPathDecoder->custom_data), &pbyContext, ((EwPBD*)pPathDecoder->custom_data)->byFunctionIdSize);
	}
	else {
#ifdef _DEBUG
		printf("Unknown opcode found in PBD where GF was expected\n");
#endif
	}
	return buffers.parameter1;
}
