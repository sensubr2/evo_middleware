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



/** ConatinerDecoder class implementation
 * @file   EwContainerDecoder.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPayloadDecoder.h"
#include "EwOSAL_memory.h"
#include "EwContainerDecoderImpl.h"
#include "EwCustomisationManagerImpl.h"
#include "EwPrimitives.h"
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
EwU32 local_get8(EwByte *p) {
	return *p;
}
EwU32 cdreadVlc8WithSizeInfo(EwByte *p, EwU32 *size) {
	EwU32 result = 0;
	EwU32 flag = 0;
	EwByte *ptr = p;
	*size = 0;

	do{
		flag = local_get8(ptr++);
		result = (result <<7 ) | (flag&127);
		(*size)+=1;
	}while(flag&128);
	return result;
}


#define readBitN(byte, n) (!((byte & (1 << (7-n)))==0))
#define read8Bits(p) (p++)

EwU32 read_vluimsbf5(EwByte *pByte, EwInt *bit, EwInt *pLength) {
	EwU32 i, result = 0;
	EwU32 nbBits = *bit;
	EwByte *p = pByte;

	while (readBitN(*p, (EwByte)(nbBits%8)) != 0) {
		if ((++nbBits)%8 == 0)
			read8Bits(p);
	}
	i = (nbBits+1) % 8;
	if(i==0)
		read8Bits(p);
	nbBits = nbBits - *bit + 1;
	*pLength = nbBits * 5;
	nbBits = nbBits * 4 + i;


	while (i < nbBits) {
		result = (result << 1) | readBitN(*p, (EwByte)(i%8));
		if ((++i)%8 == 0)
			read8Bits(p);
	}
	
	return result;
}

EwContainerHandler EwContainerDecoderCreate(){
    EwContainerDecoder *pContainerDecoder;

	pContainerDecoder = (EwContainerDecoder*)Ewmalloc(sizeof(EwContainerDecoder));

	if(!pContainerDecoder)
		return EW_NULL;

	pContainerDecoder->pContainer = 0;;
	pContainerDecoder->iCompatibilityByte = 0;
	pContainerDecoder->iNbFUs = 0;
	pContainerDecoder->pFirstFUStart = 0;

	return pContainerDecoder;

}


void EwContainerDecoderRelease(EwContainerHandler pContainerDecoder){
	Ewfree(pContainerDecoder);
}


EwU32	EwDecoderSetContainer(EwDecoderHandler hDecoder, EwByte *pContainer){
	if(!hDecoder || !((EwDecoder*)hDecoder)->pContainerDecoder)
		return  !EW_OK;

	((EwContainerDecoder*)((EwDecoder*)hDecoder)->pContainerDecoder)->pContainer = pContainer;

	return EW_OK;
}

EwInt EwDecoderGetNbFUs(EwDecoderHandler hDecoder){
	return ((EwContainerDecoder*)((EwDecoder*)hDecoder)->pContainerDecoder)->iNbFUs;
}

EwByte EwDecoderGetCompatibilityByte(EwDecoderHandler *hDecoder){
	return ((EwContainerDecoder*)((EwDecoder*)hDecoder)->pContainerDecoder)->iCompatibilityByte;
}

EwByte** EwDecoderGetFUs(EwDecoderHandler hDecoder){
	EwU32 size, i;
	EwU32 length = 0;
	EwByte** pFUs;
	EwByte *p;

	if(((EwContainerDecoder*)((EwDecoder*)hDecoder)->pContainerDecoder)->iNbFUs > 0){
		pFUs = (EwByte**)Ewmalloc(sizeof(EwByte*) * ((EwContainerDecoder*)((EwDecoder*)hDecoder)->pContainerDecoder)->iNbFUs);
		p = ((EwContainerDecoder*)((EwDecoder*)hDecoder)->pContainerDecoder)->pFirstFUStart;
	}

	for(i=0;i<((EwContainerDecoder*)((EwDecoder*)hDecoder)->pContainerDecoder)->iNbFUs;i++){
		pFUs[i] = p + length;
		length = cdreadVlc8WithSizeInfo(p, &size);
	}

	return pFUs;
}

EwInt	EwDecoderGetFULength(EwDecoderHandler hDecoder, EwInt iIndex){
	EwInt i;
	EwU32 size;
	EwU32 length = 0;
	EwByte *pFU, *p = ((EwContainerDecoder*)((EwDecoder*)hDecoder)->pContainerDecoder)->pFirstFUStart;

	for(i=0;i<iIndex;i++){
		pFU = p + length;
		length = cdreadVlc8WithSizeInfo(p, &size);
	}
	return length;

}

EwByte *EwDecoderGetPrefixMappings(EwDecoderHandler hDecoder){
	return &((EwContainerDecoder*)((EwDecoder*)hDecoder)->pContainerDecoder)->pContainer[1];
}

#define move1bit() bit_pos++;if(bit_pos==8){bit_pos = 0;byte_pos++;}
EwInt EwDecoderDecodeContainer(EwDecoderHandler hDecoder, EwByte *pBitstream){
	EwU32 iNbBytes = 0;
	EwContainerDecoder *pContainerDecoder = (EwContainerDecoder*)((EwDecoder*)hDecoder)->pContainerDecoder;

	EwInt byte_pos = 1;
	EwInt bit_pos = 0;
	EwInt iLength = 0;
	EwInt iNbNamespaces = 0;
	EwBool bZlibRead = false;
	int i = 0;

	pContainerDecoder->pContainer = pBitstream;

	pContainerDecoder->iCompatibilityByte = pBitstream[0];
	if( pContainerDecoder->iCompatibilityByte != EW_COMPATIBILITY_BYTE) 
		return EW_INCOMPATIBLE_CONTAINER;


	while(pBitstream[byte_pos] & (1<<(7-bit_pos))){
		iNbNamespaces++;
		move1bit();
		if(pContainerDecoder->bZLib){
			if(!bZlibRead){
				byte_pos += read_vluimsbf5(&pBitstream[byte_pos], &bit_pos, &iLength);
				bit_pos += iLength;
				bZlibRead = true;
				while(bit_pos >= 8){
					byte_pos++;
					bit_pos -=8;
				}
			}
			else {
			}
		}
		else{
			byte_pos += read_vluimsbf5(&pBitstream[byte_pos], &bit_pos, &iLength);
			bit_pos += iLength;
			while(bit_pos >= 8){
				byte_pos++;
				bit_pos -=8;
			}
		}

	}
	move1bit();

	if(pBitstream[byte_pos] & (1<<(7-bit_pos))){
		move1bit();
		for(i=0;i< iNbNamespaces + pContainerDecoder->iNbPBDNamespaces;i++){
			if(pBitstream[byte_pos] & (1<<(7-bit_pos))){
				move1bit();
				if(pContainerDecoder->bZLib){
					if(!bZlibRead){
						byte_pos += read_vluimsbf5(&pBitstream[byte_pos], &bit_pos, &iLength);
						bit_pos += iLength;
						bZlibRead = true;
						bit_pos += iNbNamespaces + pContainerDecoder->iNbPBDNamespaces - i + 1;
						while(bit_pos >= 8){
							byte_pos++;
							bit_pos -=8;
						}
						break;
					}
				}
				else{
					byte_pos += read_vluimsbf5(&pBitstream[byte_pos], &bit_pos, &iLength);
					bit_pos += iLength;

					while(bit_pos >= 8){
						byte_pos++;
						bit_pos -=8;
					}
				}
			}
			else {
				move1bit();
			}
		}

	}
	else
		move1bit();


	if(bit_pos){
		byte_pos++;
		bit_pos = 0;
	}
	pBitstream += byte_pos;
	byte_pos = 0;

	pContainerDecoder->iNbFUs = cdreadVlc8WithSizeInfo(pBitstream, &iNbBytes);

	byte_pos += iNbBytes;
	if(bit_pos){
		byte_pos++;
		bit_pos = 0;
	}
	pContainerDecoder->pFirstFUStart = (EwByte*)pBitstream + byte_pos;

	EwDecoderSetPrefixMappings(hDecoder, EwDecoderGetPrefixMappings(hDecoder), 0xFFFF);

	return EW_OK;
}

void setContainerDecoderZLib(EwContainerHandler hContainerHandler, EwBool bFlag){
	((EwContainerDecoder*)hContainerHandler)->bZLib = bFlag;
}

void setContainerDecoderNbNamespaces(EwContainerHandler hContainerHandler, EwInt iNbNS){
	((EwContainerDecoder*)hContainerHandler)->iNbPBDNamespaces = iNbNS;
}
