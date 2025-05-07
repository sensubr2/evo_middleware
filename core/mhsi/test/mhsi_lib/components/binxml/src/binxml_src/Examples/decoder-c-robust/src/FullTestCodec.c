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




/** FullTestCodec.c
 *  This is an implementation of a DecoderCodec for test purposes
 */

#include "EwDecoder/EwDecoderPayloadListener.h"
#include "FullTestCodec.h"
#include "stdlib.h"
#include "stdio.h"

/* Codec Handler is assumed to be an integer, provided through the codec parameters.
* Parameters are a single byte, with an Instance ID.
*/



char szFtcURI[] = "com.expway.codec/testCodec";

typedef struct _ftcData {
	unsigned int uiID;
	unsigned int uiTotalCalls;
	unsigned int uiStartSkippableCalls;
	unsigned int uiEndSkippableCalls;
} ftcData;


void ftcDoError(char* szErrorMessage) {
	int i = 0;
}


CodecHandler ftcCreate(EwChar* pParameters, unsigned long ulParametersLength) {

	ftcData* codecState;

	if(ulParametersLength !=1)
		return 0;

	codecState = malloc(sizeof(ftcData));
	codecState->uiID = (int)(pParameters[0]);
	codecState->uiStartSkippableCalls = 0;
	codecState->uiEndSkippableCalls = 0;
	codecState->uiTotalCalls = 0;
	return codecState;
}


int ftcDecode(CodecHandler handler,		/*in*/
				EwDecoderHandler pDecoder,/*in*/
				void** pOutputData,			/*out*/
				int* pNativeType			/*out*/
				) {

	
	char szErrorMessage[1024];
	ftcData* codecState;
	unsigned int uiInstanceID, uiNbCalls, uiSSC, uiESC;
	unsigned int uiLength, i, j, uiNbContext;

	codecState = ((ftcData*)handler);
	*pNativeType = EW_STRING_UTF8;

	/* 1. Instance ID */
	uiInstanceID = read(pDecoder, 8);
	if(uiInstanceID != codecState->uiID) {
		sprintf(szErrorMessage, "Decoding Failed, instance %d, nbcalls %d. Unexpected Instance %d\n",
				codecState->uiID, codecState->uiTotalCalls, uiInstanceID);
		ftcDoError(szErrorMessage);
		return 0;
	}

	/* 2. Number Of Calls */
	uiNbCalls = read(pDecoder, 8);
	if(uiNbCalls != codecState->uiTotalCalls) {
		sprintf(szErrorMessage, "Decoding Failed, instance %d, nbcalls %d. Unexpected NbCalls %d\n",
				codecState->uiID, codecState->uiTotalCalls, uiNbCalls);
		ftcDoError(szErrorMessage);
		return 0;
	}

	/* 3. Skippable Calls */
	uiSSC = read(pDecoder, 8);
	if(uiSSC != codecState->uiStartSkippableCalls) {
		sprintf(szErrorMessage, "Decoding Failed, instance %d, nbcalls %d. Bad StartSkippable Calls : %d instead of %d\n",
				codecState->uiID, codecState->uiTotalCalls, uiSSC, codecState->uiStartSkippableCalls);
		ftcDoError(szErrorMessage);
		return 0;
	}
	uiESC = read(pDecoder, 8);
	if(uiESC != codecState->uiEndSkippableCalls) {
		sprintf(szErrorMessage, "Decoding Failed, instance %d, nbcalls %d. Bad EndSkippable Calls : %d instead of %d\n",
				codecState->uiID, codecState->uiTotalCalls, uiESC, codecState->uiEndSkippableCalls);
		ftcDoError(szErrorMessage);
		return 0;
	}


	/* 4. Real encoded value */
	uiLength = read(pDecoder, 8);
	*pOutputData = malloc(uiLength+1);
	for( i = 0; i<uiLength; ++i)
		((unsigned char *)(*pOutputData))[i] = read(pDecoder, 8);
	((unsigned char *)(*pOutputData))[uiLength] = 0;


	/* 5.Contextual Calls ... just skipping the data */
	uiNbContext = read(pDecoder, 8);
	for( j = 0; j<uiNbContext; ++j) {
		uiLength = read(pDecoder, 8);
		for( i = 0; i<uiLength; ++i)
			read(pDecoder, 8);
	}

	codecState->uiTotalCalls++;
	return 1;
}


int ftcFreeOutputBuffer(CodecHandler handler, void* pOutputBuffer) {
	free(pOutputBuffer);
	return 1;
}

int  ftcNewFU(CodecHandler handler) { 
	((ftcData*)handler)->uiStartSkippableCalls = 0;
	((ftcData*)handler)->uiEndSkippableCalls = 0;
	((ftcData*)handler)->uiTotalCalls = 0;
	return 1;
}

int ftcStartSkippablePart(CodecHandler handler) {
	++(((ftcData*)handler)->uiStartSkippableCalls);
	return 1;
}


int ftcEndSkippablePart(CodecHandler handler) {
	++(((ftcData*)handler)->uiEndSkippableCalls);
	return 1;
}

int ftcRelease(CodecHandler handler) {
	free(handler);
	return 1;
}


/** Description of the codec.
 */
EwDecoderCodec FullTestCodec = {
	true,
	szFtcURI,
	&ftcCreate,
	&ftcDecode,
	&ftcFreeOutputBuffer,
	&ftcNewFU,
	&ftcStartSkippablePart,
	&ftcEndSkippablePart,
	&ftcRelease,
};

