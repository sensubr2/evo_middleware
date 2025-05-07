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



/** Brief description of EwBuiltinCodecFactory.c
 * @file   EwBuiltinCodecFactory.c
 *******************************************************************************/

/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwDecoderPayloadListener.h"

#include "EwBuiltinCodecFactory.h"
#include "EwBuiltinCodecFactoryImpl.h"
#include "EwCodecUTF8.h"
#include "EwOSAL_memory.h"
#include "EwCodecsBinary.h"


EwStringCodecID getStringCodecID(EwBuiltinCodecFactoryHandler hFactoryHandler){
	return ((EwBuiltinCodecFactory*)hFactoryHandler)->stringCodecType;
}
void setStringCodecID(EwBuiltinCodecFactoryHandler hFactoryHandler, EwStringCodecID newID){
	((EwBuiltinCodecFactory*)hFactoryHandler)->stringCodecType = newID;
}


EwInt setBuiltinCodecFactoryUserData(EwBuiltinCodecFactoryHandler hFactoryHandler, void *user_data){

	((EwBuiltinCodecFactory*)hFactoryHandler)->user_data = user_data;

	return EW_OK;
}
EwInt setBuiltinCodecFactoryPayloadListener(EwBuiltinCodecFactoryHandler hFactoryHandler, EwDecoderPayloadListener *pPL){
	if(pPL==NULL)
		return INVALID_PAYLOADLISTENER;

	((EwBuiltinCodecFactory*)hFactoryHandler)->pPayloadListener = pPL;

	return EW_OK;
}

EwBuiltinCodecHandler getBuiltinCodec(EwBuiltinCodecFactoryHandler hFactoryHandler, EwInt fid){
	EwInt iIndex = 0;

	while((iIndex < MAX_REGISTERED_BUILTIN_CODEC)){
		if(((EwBuiltinCodecFactory*)hFactoryHandler)->registeredCodecFID[iIndex]==fid){
			return ((EwBuiltinCodecFactory*)hFactoryHandler)->registeredCodec[iIndex];
		}
		iIndex++;
	}

	return EW_NULL;
}

EwInt resetBuiltinCodec(EwBuiltinCodecFactoryHandler hFactoryHandler, EwInt fid, void *reset_info){

	EwBuiltinCodecFactory *pFactory = (EwBuiltinCodecFactory*)hFactoryHandler;
	EwInt iIndex = 0;

	while((iIndex < MAX_REGISTERED_BUILTIN_CODEC)){
		if(pFactory->registeredCodecFID[iIndex]==fid){
			if(pFactory->registeredCodec[iIndex]->reset)
				return pFactory->registeredCodec[iIndex]->reset(pFactory->registeredCodec[iIndex], reset_info);
			else
				return EW_OK;
		}
		iIndex++;
	}

	return EW_FATAL_UNREGISTERED_CODEC;
}

EwInt resetBuiltinCodecs(EwBuiltinCodecFactoryHandler hFactoryHandler){
	EwBuiltinCodecFactory *pFactory = (EwBuiltinCodecFactory*)hFactoryHandler;
	EwInt i;


	for(i=0;i<MAX_REGISTERED_BUILTIN_CODEC;i++){
		if(pFactory->registeredCodec[i]!=0 && pFactory->registeredCodec[i]->reset){
			pFactory->registeredCodec[i]->reset(pFactory->registeredCodec[i], NULL);
		}

	}

	return EW_OK;
}

EwInt replaceBuiltinCodec(EwBuiltinCodecFactoryHandler hFactory, EwBuiltinCodecHandler hNewCodec, EwInt fid/*, EwNativeType datatype*/){
	EwBuiltinCodecFactory *pFactory = (EwBuiltinCodecFactory*)hFactory;
	EwInt i, j;
	EwInt errCode = EW_OK;

	for(i=0;i<MAX_REGISTERED_BUILTIN_CODEC;i++){
		if(pFactory->registeredCodecFID[i]==fid){

			if(pFactory->registeredCodec[i] == hNewCodec)
				return EW_OK;

			for(j=0;j<MAX_REGISTERED_BUILTIN_CODEC;j++){
				if((j != i) && pFactory->registeredCodec[j]==pFactory->registeredCodec[i])
					pFactory->registeredCodec[j]=hNewCodec;
			}
			pFactory->registeredCodec[i]->release(pFactory->registeredCodec[i]);
			pFactory->registeredCodec[i]=hNewCodec;
			errCode = pFactory->registeredCodec[i]->init(pFactory->registeredCodec[i]);

			return errCode;
		}
	}
	
	return !EW_OK;
}

EwInt restoreDefaultBuiltinStringCodec(EwBuiltinCodecFactoryHandler hFactory){
	return replaceBuiltinCodec(hFactory, ((EwBuiltinCodecFactory*)hFactory)->stringCodec, CODEC_STRING/*, EW_STRING_UTF8*/);
}





EwInt releaseBuiltinCodec(EwBuiltinCodecFactoryHandler hFactoryHandler, EwInt fid){
	EwBuiltinCodecFactory *pFactory = (EwBuiltinCodecFactory*)hFactoryHandler;
	EwInt iIndex = 0;

	while((iIndex < MAX_REGISTERED_BUILTIN_CODEC)){
		if(pFactory->registeredCodecFID[iIndex]==fid){
			if(pFactory->registeredCodec[iIndex]->release)
				pFactory->registeredCodec[iIndex]->release(pFactory->registeredCodec[iIndex]);
			pFactory->registeredCodec[iIndex] = 0;
			pFactory->registeredCodecFID[iIndex] = NO_REGISTERED_CODEC;
			return EW_OK;
		}
		iIndex++;
	}

	return EW_FATAL_UNREGISTERED_CODEC;
}


EwInt registerBuiltinCodec(EwBuiltinCodecFactoryHandler hFactoryHandler, EwBuiltinCodecHandler hBuiltinCodec,
						   EwInt fid){
	EwBuiltinCodecFactory *pFactory = (EwBuiltinCodecFactory*)hFactoryHandler;
	EwInt iIndex = 0;
	EwInt errCode = EW_OK;

	for(iIndex=0;iIndex < MAX_REGISTERED_BUILTIN_CODEC;iIndex++){
		if(pFactory->registeredCodecFID[iIndex]==fid){
			pFactory->registeredCodec[iIndex] = (EwBuiltinCodec*)hBuiltinCodec;
			if(pFactory->registeredCodec[iIndex]->init)
				errCode = pFactory->registeredCodec[iIndex]->init(pFactory->registeredCodec[iIndex]);
			return errCode;
		}
	}

	for(iIndex=0;iIndex < MAX_REGISTERED_BUILTIN_CODEC;iIndex++){
		if(pFactory->registeredCodecFID[iIndex]==NO_REGISTERED_CODEC){
			pFactory->registeredCodecFID[iIndex] = fid;
			pFactory->registeredCodec[iIndex] = (EwBuiltinCodec*)hBuiltinCodec;
			if(pFactory->registeredCodec[iIndex]->init)
				errCode = pFactory->registeredCodec[iIndex]->init(pFactory->registeredCodec[iIndex]);
			return errCode;
		}
	}

	return EW_FATAL_UNREGISTERED_CODEC;
}




 /*******************************************************************************
 * Functions
 *******************************************************************************/
EwInt setBuiltinCodecFactoryStringCodec(EwBuiltinCodecFactoryHandler hFactoryHandler, EwStringCodecID stringCodecID){
	//WTF?
/*	switch(stringCodecID){
		case EW_STRINGCODEC_UTF8:
			if(((EwBuiltinCodecFactory*)hFactoryHandler)->stringCodec)
				((EwBuiltinCodecFactory*)hFactoryHandler)->stringCodec->release(((EwBuiltinCodecFactory*)hFactoryHandler)->stringCodec);
			((EwBuiltinCodecFactory*)hFactoryHandler)->stringCodec = createUTF8Codec();
			if(!((EwBuiltinCodecFactory*)hFactoryHandler)->stringCodec)
				return EW_NOT_ENOUGH_MEMORY;
			break;
		case EW_STRINGCODEC_UTF16:
			break;
		case EW_STRINGCODEC_ZLIB:
			break;
	}
*/	return EW_OK;
}

EwInt decodeBuiltinCodec(EwBuiltinCodecFactoryHandler hFactoryHandler,EwBitstream *pBitstream, EwInt fid){
	EwBuiltinCodecFactory *pFactory = (EwBuiltinCodecFactory*)hFactoryHandler;
	//EwInt iIndex = 0;
	void *decoded;
	EwInt datatype = 0;
	EwInt error = 0;
	EwInt warning = 0;

	fid >>=1 ;
	decoded = decodeBuiltinCodecSimple(hFactoryHandler,pBitstream, fid, &datatype, &warning, &error);
	if(warning!=0){
		pFactory->pPayloadListener->warning(warning, pFactory->user_data);
	}
	if(error!=0){
		pFactory->pPayloadListener->fatal(error, pFactory->user_data);
		return error;
	}
	if(decoded==0){
		pFactory->pPayloadListener->fatal(EW_FATAL_UNREGISTERED_CODEC,pFactory->user_data);
	}
	else if((fid != CODEC_UTF8_FICTIONAL) && (fid != CODEC_QNAME_FICTIONAL)){
		pFactory->pPayloadListener->newData(decoded, datatype/*pFactory->dataTypes[iIndex]*/, pFactory->user_data);
	}
	return error;
				/*	while((iIndex < MAX_REGISTERED_BUILTIN_CODEC)){
		if(pFactory->registeredCodecFID[iIndex]==fid){
			decoded = pFactory->registeredCodec[iIndex]->decode(hFactoryHandler, pFactory->registeredCodec[iIndex], pBitstream, &datatype, &warning, &error);
			if(warning!=0){
				pFactory->pPayloadListener->warning(warning, pFactory->user_data);
				return error;
			}
			if(error!=0){
				pFactory->pPayloadListener->fatal(error, pFactory->user_data);
				return error;
			}

			if( (fid != CODEC_UTF8_FICTIONAL)
				&& (fid != CODEC_QNAME_FICTIONAL))
				pFactory->pPayloadListener->newData(decoded, datatype*//*pFactory->dataTypes[iIndex]*//*, pFactory->user_data);*/
//			return error;
//		}
//		iIndex++;
//	}
//		return EW_FATAL_UNREGISTERED_CODEC;	
}

/* the fid has already been >>1 */
/* it's meant to be used by the builtin-in codecs, when they need to access another, and use the
 * resulting data, not only to generate thr new_data event.
 */
void *decodeBuiltinCodecSimple(EwBuiltinCodecFactoryHandler hFactoryHandler,EwBitstream *pBitstream, EwInt fid, EwInt *datatype, EwInt *warning, EwInt *error){
	EwBuiltinCodecFactory *pFactory = (EwBuiltinCodecFactory*)hFactoryHandler;
	EwInt iIndex = 0;

	while((iIndex < MAX_REGISTERED_BUILTIN_CODEC)){
		if(pFactory->registeredCodecFID[iIndex]==fid){
			return pFactory->registeredCodec[iIndex]->decode(hFactoryHandler, pFactory->registeredCodec[iIndex], pBitstream, datatype, warning, error);
		}
		iIndex++;
	}
	*error =  EW_FATAL_UNREGISTERED_CODEC;
	*datatype = 0;
	*warning = 0;
	return 0;
}

void releaseBuiltinCodecFactory(EwBuiltinCodecFactoryHandler factory){
	EwBuiltinCodecFactory *pFactory = (EwBuiltinCodecFactory*)factory;
	EwInt i,j;
	EwBuiltinCodec *tmp;

	for(i=0;i<MAX_REGISTERED_BUILTIN_CODEC;i++){
		if(pFactory->registeredCodecFID[i] != NO_REGISTERED_CODEC){
			tmp = pFactory->registeredCodec[i];
			for(j=i;j<MAX_REGISTERED_BUILTIN_CODEC;j++){
				if(pFactory->registeredCodec[j]==tmp){
					pFactory->registeredCodec[j] = 0;
					pFactory->registeredCodecFID[j] = NO_REGISTERED_CODEC;
				}
			}

			tmp->release(tmp);
		}
	}
	
	Ewfree(pFactory);
}










int defaultReleaseBuiltinCodec(EwBuiltinCodecHandler codec){
	if(((EwBuiltinCodec*)codec)->custom_data){
		Ewfree(((EwBuiltinCodec*)codec)->custom_data);
		((EwBuiltinCodec*)codec)->custom_data = 0;
	}

	return EW_OK;
}

//## CODEC_INT32 ##
EwInt initINT32(EwBuiltinCodecHandler hBuiltinCodec){
	if(((EwBuiltinCodec*)hBuiltinCodec)->custom_data==0){
		((EwBuiltinCodec*)hBuiltinCodec)->custom_data = Ewmalloc(sizeof(EwInt));
		if(!((EwBuiltinCodec*)hBuiltinCodec)->custom_data)
			return EW_NOT_ENOUGH_MEMORY;

	}
	return EW_OK;
}
void* default_decodeINT32(EwBuiltinCodecFactoryHandler factory,
				  EwBuiltinCodecHandler handler,
				  EwBitstream *pBitstream,
				  EwInt *datatype,
				  EwInt *warning,
				  EwInt *error){
	*datatype = EW_INT;
	*(EwInt*)((EwBuiltinCodec*)handler)->custom_data = readInt(pBitstream, 32);
	//EwInt m_iData = readInt(pBitstream, 32);
	//pPayloadListener->newData(&m_iData, EW_INT, user_data);

	return ((EwBuiltinCodec*)handler)->custom_data;
}


//## INT_SIGNED_VLC5
EwInt initINT_SIGNED_VLC5(EwBuiltinCodecHandler hBuiltinCodec){
	if(((EwBuiltinCodec*)hBuiltinCodec)->custom_data==0){
		((EwBuiltinCodec*)hBuiltinCodec)->custom_data = Ewmalloc(sizeof(EwInt));
		if(!((EwBuiltinCodec*)hBuiltinCodec)->custom_data)
			return EW_NOT_ENOUGH_MEMORY;

	}
	return EW_OK;
}

void* default_decodeINT_SIGNED_VLC5(EwBuiltinCodecFactoryHandler factory,
							EwBuiltinCodecHandler handler,
							EwBitstream *pBitstream,
							EwInt *datatype,
							EwInt *warning,
							EwInt *error){
	*datatype = EW_INT;
	if (readOneBit(pBitstream))
		*(EwInt*)((EwBuiltinCodec*)handler)->custom_data = -((EwInt)readIntVlc(pBitstream));
	else
		*(EwInt*)((EwBuiltinCodec*)handler)->custom_data = readIntVlc(pBitstream);

	return ((EwBuiltinCodec*)handler)->custom_data;
	//pPayloadListener->newData(&m_iData, EW_INT, user_data);
}

//## CODEC_DOUBLE ##
EwInt initDOUBLE(EwBuiltinCodecHandler hBuiltinCodec){
	if(((EwBuiltinCodec*)hBuiltinCodec)->custom_data==0){
		((EwBuiltinCodec*)hBuiltinCodec)->custom_data = Ewmalloc(sizeof(EwDouble));
		if(!((EwBuiltinCodec*)hBuiltinCodec)->custom_data)
			return EW_NOT_ENOUGH_MEMORY;

	}
	return EW_OK;
}

void* default_decodeDOUBLE(EwBuiltinCodecFactoryHandler factory,
				   EwBuiltinCodecHandler handler,
				   EwBitstream *pBitstream,
				   EwInt *datatype,
				   EwInt *warning,
				   EwInt *error){
	*datatype = EW_DOUBLE;
	//EwDouble m_dData = readDouble(pBitstream);
	 *(EwDouble*)((EwBuiltinCodec*)handler)->custom_data = readDouble(pBitstream);
	//((EwBuiltinCodecFactory*)factory)->pPayloadListener->newData(&m_dData, EW_DOUBLE, ((EwBuiltinCodecFactory*)factory)->user_data);
	// *(EwDouble*)((EwBuiltinCodec*)handler)->custom_data = m_dData;
	return ((EwBuiltinCodec*)handler)->custom_data;
}

//## CODEC_FLOAT ##
EwInt initFLOAT(EwBuiltinCodecHandler hBuiltinCodec){
	if(((EwBuiltinCodec*)hBuiltinCodec)->custom_data==0){
		((EwBuiltinCodec*)hBuiltinCodec)->custom_data = Ewmalloc(sizeof(EwFloat));
		if(!((EwBuiltinCodec*)hBuiltinCodec)->custom_data)
			return EW_NOT_ENOUGH_MEMORY;

	}
	return EW_OK;

}

void* default_decodeFLOAT(EwBuiltinCodecFactoryHandler factory,
				  EwBuiltinCodecHandler handler,
				  EwBitstream *pBitstream,
				  EwInt*datatype,
				  EwInt *warning,
				  EwInt *error){
	*datatype = EW_FLOAT;
	*(EwFloat*)((EwBuiltinCodec*)handler)->custom_data = readFloat(pBitstream);
	//pPayloadListener->newData(&m_fData, EW_FLOAT, user_data);
	return ((EwBuiltinCodec*)handler)->custom_data;

}

//## CODEC_BOOLEAN ##
EwInt initBOOLEAN(EwBuiltinCodecHandler hBuiltinCodec){
	if(((EwBuiltinCodec*)hBuiltinCodec)->custom_data==0){
		((EwBuiltinCodec*)hBuiltinCodec)->custom_data = Ewmalloc(sizeof(EwInt));
		if(!((EwBuiltinCodec*)hBuiltinCodec)->custom_data)
			return EW_NOT_ENOUGH_MEMORY;

	}
	return EW_OK;
}

void* default_decodeBOOLEAN(EwBuiltinCodecFactoryHandler factory,
					EwBuiltinCodecHandler handler,
					EwBitstream *pBitstream,
					EwInt *datatype,
					EwInt *warning,
					EwInt *error){
	*datatype = EW_BOOLEAN;
	*(EwInt*)((EwBuiltinCodec*)handler)->custom_data = readOneBit(pBitstream);
	//pPayloadListener->newData(&m_iData, EW_BOOLEAN, user_data);

	return ((EwBuiltinCodec*)handler)->custom_data;

}


//## CODEC_QNAME ##
void* default_decodeQNAME(EwBuiltinCodecFactoryHandler pBuiltinCodecFactory,
				  EwBuiltinCodecHandler handler,
				  EwBitstream *pBitstream,
				  EwInt *datatype,
				  EwInt *warning,
				  EwInt *error){

	*datatype = EW_QNAME;

	pBitstream->pStaticBuffer[0] = readByte(pBitstream, 8);
	pBitstream->pStaticBuffer++;
	pBitstream->iStringBufferSize--;
		//execute_function_id(pBFDecoder, (CODEC_UTF8_FICTIONAL<<1)+1);
	decodeBuiltinCodec(pBuiltinCodecFactory, pBitstream, (CODEC_UTF8_FICTIONAL<<1)+1);
	//executeDefaultCodecFict(pBFDecoder);
		//decodeBuiltinCodecFactoryBaseEdition(pFactory, pBFDecoder, (CODEC_UTF8_FICTIONAL<<1)+1);
	pBitstream->iStringBufferSize++;
	pBitstream->pStaticBuffer--;
	//if ((fid>>1) == CODEC_QNAME)
	//	pPayloadListener->newData(pBitstream->pStaticBuffer + 1, EW_QNAME, user_data);

	return pBitstream->pStaticBuffer + 1;
}

//## CODEC_DVB_CONTROLLED_TERM ##
void* default_decodeDVB_CONTROLLED_TERM(EwBuiltinCodecFactoryHandler hFactory,
				  EwBuiltinCodecHandler handler,
				  EwBitstream *pBitstream,
				  EwInt *datatype,
				  EwInt *warning,
				  EwInt *error){
	EwBuiltinCodecFactory *pFactory = (EwBuiltinCodecFactory*)hFactory;
	EwInt i;
	
	*datatype = EW_STRING_UTF8;
	readOneBit(pBitstream);
	for(i=0;i<MAX_REGISTERED_BUILTIN_CODEC;i++)
		if(pFactory->registeredCodecFID[i]==CODEC_STRING){
			break;
		}
	return pFactory->registeredCodec[i]->decode(hFactory, pFactory->registeredCodec[i], pBitstream, datatype, warning, error);
}



