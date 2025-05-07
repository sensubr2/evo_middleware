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



/** FUDecoder class implementation
 * @file   EwFUDecoder.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPayloadDecoder.h"
#include "EwFUDecoderImpl.h"
#include "EwFUDecoder.h"
#include "EwCustomisationManagerImpl.h"
#include "EwBytecodeFunctionDecoder.h"
#include "EwPrimitives.h"
#include "EwBuiltinCodecFactory.h"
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

EwFUDecoderHandler EwFUDecoderCreate(EwPBD* pPBD, EwPathDecoder *pPathDecoder, EwBuiltinCodecFactoryHandler hFactoryHandler, EwBitstream *pBitstream, EwOffsetResolver *pOffsetResolver, EwDecoderPayloadListener *pPayloadListener, EwDecoderHandler handler){
    EwFUDecoder *pFUDecoder;

	pFUDecoder = (EwFUDecoder*)Ewmalloc(sizeof(EwFUDecoder));
	if(!pFUDecoder)
		return NULL;

	pFUDecoder->pPBD = pPBD;

	pFUDecoder->iCommand = 0;
	pFUDecoder->pPathDecoder = pPathDecoder;
	pFUDecoder->pBFDecoder = createBytecodeFunctionDecoder(pPayloadListener,
								  pPBD,
								  hFactoryHandler,
								  pBitstream,
								  handler);


	if(!pFUDecoder->pBFDecoder || !pFUDecoder->pPathDecoder)
		return NULL;

	return pFUDecoder;
}

void releaseFUDecoder(EwFUDecoderHandler hFUDecoder){
	releaseBytecodeFunctionDecoder(((EwFUDecoder*)hFUDecoder)->pBFDecoder);
	Ewfree(hFUDecoder);

}

EwU32 decodeFU(EwFUDecoderHandler hFUDecoder, EwBitstream *pBitstream, void *pStringRepo, EwInt iStringRepoSize){
	EwFUDecoder *pFUDecoder = (EwFUDecoder*)hFUDecoder;
	EwInt iNbBytes;

	int fid;
	
#ifdef __ROBUSTNESS__
	pFUDecoder->pPBD->iNbPBDErrors = 0;
#endif
	
	readIntVlc8(pBitstream, &iNbBytes);

	pFUDecoder->iCommand = readByte(pBitstream, 4);

	readSchemaID(pFUDecoder->pPathDecoder, pBitstream);


	if (readByte(pBitstream, 3) != 1)
		return EW_PARSING_ERROR;

	if(readZlibFlag(pBitstream)!=0)
		return EW_PARSING_ERROR;

	if(readIntVlc(pBitstream) > 0)
		return EW_PARSING_ERROR;
	
	fid = decodePath(pFUDecoder->pPathDecoder, pBitstream);

	if(fid == 0)
		return EW_PARSING_ERROR;
	return decodePayload(fid, pFUDecoder->pBFDecoder);
}

EwInt registerOpcode(EwFUDecoderHandler pFUDecoder, EwU32 item_id, EwInt (*execute)(EwBytecodeFunctionDecoderHandler pBFDecoder, void *data), void *data){
	return registerOpcodeInFactory(((EwFUDecoder*)pFUDecoder)->pBFDecoder, item_id, execute, data);
}
EwInt registerState(EwFUDecoderHandler pFUDecoder, EwU32 item_id, EwInt (*execute)(EwBytecodeFunctionDecoderHandler pBFDecoder, void *data), void *data){
	return registerStateInFactory(((EwFUDecoder*)pFUDecoder)->pBFDecoder, item_id, execute, data);
}

void setFUDecoderPayloadListener(EwFUDecoderHandler hFUDecoder, EwDecoderPayloadListener *pPL){
	((EwFUDecoder*)hFUDecoder)->pBFDecoder->pPayloadListener = pPL;
	setBuiltinCodecFactoryPayloadListener(((EwFUDecoder*)hFUDecoder)->pBFDecoder->pBuiltinCodecFactory, pPL);
}

void stopFUDecoder(EwFUDecoderHandler hFUDecoder){
	((EwFUDecoder*)hFUDecoder)->pBFDecoder->op = OP_STOP;
}

EwInt skipElement(EwFUDecoderHandler hFUDecoder, EwInt depth){
#if CONFIG_FEATURE_SKIP == 1
	if(((EwFUDecoder*)hFUDecoder)->pBFDecoder->status == EW_PARSING){
			if(((EwFUDecoder*)hFUDecoder)->pBFDecoder->buffers.iSkipDepth == NO_SKIP_DEPTH){
				((EwFUDecoder*)hFUDecoder)->pBFDecoder->buffers.iSkipDepth = ((EwFUDecoder*)hFUDecoder)->pBFDecoder->buffers.iCurrentElementDepth - depth;
				return EW_OK;
			}
	}
#endif
	return EW_SKIP_IGNORED;
}

EwStatus getFUDecoderStatus(EwFUDecoderHandler hFUDecoder){
	return ((EwFUDecoder*)hFUDecoder)->pBFDecoder->status;
}
EwInt pauseFUDecoder(EwFUDecoderHandler hFUDecoder){
	if(((EwFUDecoder*)hFUDecoder)->pBFDecoder->status == EW_PARSING){
		((EwFUDecoder*)hFUDecoder)->pBFDecoder->status = EW_PAUSE;
		return EW_OK;
	}
	else {
		return EW_INVALID_OPERATION;
	}
}
EwInt continueFUDecoder(EwFUDecoderHandler hFUDecoder){
	if(((EwFUDecoder*)hFUDecoder)->pBFDecoder->status == EW_PAUSE){
		return decodePayload(0, ((EwFUDecoder*)hFUDecoder)->pBFDecoder);
	}
	else {
		return EW_INVALID_OPERATION;
	}
}
