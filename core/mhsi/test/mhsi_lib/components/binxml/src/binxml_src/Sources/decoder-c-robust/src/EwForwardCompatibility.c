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



/**EwForwardCompatibility class implementation
 * @file   EwForwardCompatibility.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwOSAL_memory.h"
#include "EwOSAL_string.h"
#include "EwDecoderPayloadListener.h"
#include "EwForwardCompatibilityImpl.h"
#include "EwCustomisationManagerImpl.h"
#include "EwVMTools.h"
#include "EwVMExtra.h"
#include "EwBytecodeFunctionDecoderImpl.h"
#include "EwBitstreamImpl.h"
#include "EwConfig.h"


/*******************************************************************************/
/*******************************************************************************
 * Defines
 *******************************************************************************/
#define INIT_STACK_SIZE			16

/*******************************************************************************
 * Statics & consts
 *******************************************************************************/

/*******************************************************************************
 * Implementation
 *******************************************************************************/

#define pDecoder ((EwDecoder*)hdecoder)
EwInt getPBDSchemaID(EwDecoderHandler hdecoder, EwInt iBixSchemaID){
	EwInt i;
    for(i = 0; i < (EwInt)((EwCompatibilityBlock*)pDecoder->hFCHandler)->iNbMaps; i++)
		if(((EwCompatibilityBlock*)pDecoder->hFCHandler)->aSchemaMaps[i].iBIXSchemaID == iBixSchemaID)
			return ((EwCompatibilityBlock*)pDecoder->hFCHandler)->aSchemaMaps[i].iPBDSchemaID;

	return -1;
}
#undef pDecoder

EwCompatibilityBlock *createFC(){

	EwCompatibilityBlock *pFC = (EwCompatibilityBlock*)Ewmalloc(sizeof(EwCompatibilityBlock));

	if(!pFC)
		return NULL;

	pFC->aSchemaMaps = 0;
	pFC->iNbMaps = 0;

	pFC->aSkippable = 0;
	pFC->iNbSkippables = 0;

    pFC->bIsMultiSchema = false;
    pFC->iSchemaIDEncodingSize = 0;

    pFC->iNbKnownBIXSchemaIDs = 0;
    pFC->iNbUnknwonPBDSchemaIDs = 0;

    pFC->iDepth = 0;
	pFC->iStackSize = INIT_STACK_SIZE;
    pFC->stack = (EwByte*)Ewmalloc(sizeof(EwByte) * pFC->iStackSize);
	if(!pFC->stack)
		return EW_NULL;

	pFC->bInDelta = false;
	pFC->bFrozen = 0;
	pFC->bMono = 1;
#ifdef _DVB_CODECS
	pFC->iDVBStringPosition=0;
#endif
#ifdef CONFIG_ZLIB_CODEC
	pFC->iZlibPosition = 0;
#endif

	pFC->iJumpToPos = 0;
	
	
	pFC->bBCSkip = false;
	pFC->bBCSkipPrev = false;

    pFC->iSPDepth = 0;
	pFC->iSPStackSize = 16;
    pFC->stackSP = (EwU32*)Ewmalloc(sizeof(EwU32) * pFC->iSPStackSize);
	
	if(!pFC->stackSP)
		return EW_NULL;

    pFC->iSSDepth = 0;
	pFC->iSSStackSize = 16;
    pFC->stackSS = (EwU8*)Ewmalloc(sizeof(EwU8) * pFC->iSSStackSize);
	if(!pFC->stackSS)
		return EW_NULL;

	pFC->bDoubleMode = false;

	pFC->sendStartSkippableEvent = EW_NULL;
	pFC->sendEndSkippableEvent = EW_NULL;

	return pFC;
}

void releaseFC(EwCompatibilityBlock* pFC){
	if(!pFC) return;

    pFC->iSSDepth = 0;
	pFC->iSSStackSize = 0;
    Ewfree(pFC->stackSS);
    pFC->stackSS = 0;

    pFC->iSPDepth = 0;
	pFC->iSPStackSize = 0;
    Ewfree(pFC->stackSP);
    pFC->stackSP = 0;


    pFC->iDepth = 0;
	pFC->iStackSize = 0;
    Ewfree(pFC->stack);
    pFC->stack = 0;

	if(pFC->aSchemaMaps){
		Ewfree(pFC->aSchemaMaps);
		pFC->aSchemaMaps = 0;
	}
	pFC->iNbMaps = 0;


	if(pFC->aSkippable){
		Ewfree(pFC->aSkippable);
		pFC->aSkippable = 0;
	}
	pFC->iNbSkippables = 0;
	pFC->bDoubleMode = false;

	Ewfree(pFC);
}

EwBool extendSchemaIDStack(EwCompatibilityBlock* pFC){
	EwU32 i;
	EwByte* tmp = (EwByte*)Ewmalloc(sizeof(EwByte*) * pFC->iStackSize * 2);
	if(tmp == 0)
		return false;

	for(i = 0; i < pFC->iDepth; i++)
		tmp[i] = pFC->stack[i];

	Ewfree(pFC->stack);
	pFC->stack = tmp;
	pFC->iStackSize = 2 * pFC->iStackSize;
	return true;
}

EwBool extendSPStack(EwCompatibilityBlock* pFC){
	EwU32 i;
	EwU32* tmp = (EwU32*)Ewmalloc(sizeof(EwU32*) * pFC->iSPStackSize * 2);
	if(tmp == 0)
		return false;

	for(i = 0; i < pFC->iSPDepth; i++)
		tmp[i] = pFC->stackSP[i];

	Ewfree(pFC->stackSP);
	pFC->stackSP = tmp;
	pFC->iSPStackSize = 2 * pFC->iSPStackSize;

	return true;
}

EwBool extendSSStack(EwCompatibilityBlock* pFC){
	EwU32 i;
	EwU8* tmp = (EwU8*)Ewmalloc(sizeof(EwU8*) * pFC->iSSStackSize * 2);
	if(tmp == 0)
		return false;

	for(i = 0; i < pFC->iSSDepth; i++)
		tmp[i] = pFC->stackSS[i];

	Ewfree(pFC->stackSS);
	pFC->stackSS = tmp;
	pFC->iSSStackSize = 2 * pFC->iSSStackSize;
	return true;
}

void setEncodingSize(EwCompatibilityBlock* pFC, EwInt iNbBixSchemas){
	int k = iNbBixSchemas;

	pFC->bIsMultiSchema = iNbBixSchemas > 1;
    
    pFC->iSchemaIDEncodingSize=0;
    k--;
    while (k>0) { k=k/2; pFC->iSchemaIDEncodingSize++;}
}

EwInt mapSchemas(EwDecoder* pDecoder, EwBaseDecoderInitHandler hBaseDecoderInit){
	EwDecoderInit *pDecoderInit = (EwDecoderInit*)hBaseDecoderInit;
	EwSchemaMapping*	tmp = 0;
	EwInt				iNbTmp = 0;
	EwU32				i;
	EwInt pbdSchemaID, bixSchemaID, j;
	EwCompatibilityBlock *pFC = (EwCompatibilityBlock*)pDecoder->hFCHandler;

	if(!pFC || !pDecoderInit)
		return -1;

	setEncodingSize(pFC, pDecoderInit->iNbSchemas);

	if(pFC->aSchemaMaps){
		Ewfree(pFC->aSchemaMaps);
		pFC->aSchemaMaps = 0;
	}


	if(pDecoder->pPBD->byNumberOfSchemas + pDecoderInit->iNbSchemas != 0){
		tmp = (EwSchemaMapping*)Ewmalloc(sizeof(EwSchemaMapping) * (pDecoder->pPBD->byNumberOfSchemas + pDecoderInit->iNbSchemas));
		if(!tmp)
			return EW_NOT_ENOUGH_MEMORY;
	}

	if(!tmp)
		return 0;

    for(pbdSchemaID = 0; pbdSchemaID < pDecoder->pPBD->byNumberOfSchemas; pbdSchemaID++){
        bixSchemaID = SCHEMA_ID_NOT_FOUND;
        for(j = 0; j < pDecoderInit->iNbSchemas; j++)
			if(Ewstrcmp(getPBDSchemaName(pDecoder->pPBD, pbdSchemaID), pDecoderInit->schemas[j].szURI) == 0){
				bixSchemaID = j;
                break;
            }

		tmp[iNbTmp].iPBDSchemaID = pbdSchemaID;
		tmp[iNbTmp].iBIXSchemaID = bixSchemaID;
		if(bixSchemaID == SCHEMA_ID_NOT_FOUND)
			pFC->iNbUnknwonPBDSchemaIDs++;
		iNbTmp++;
	}

    for(bixSchemaID = 0; bixSchemaID < pDecoderInit->iNbSchemas; bixSchemaID++){
		pbdSchemaID = SCHEMA_ID_NOT_FOUND;
        for(j = 0; j < pDecoder->pPBD->byNumberOfSchemas; j++)
			if(tmp[j].iBIXSchemaID == bixSchemaID){
				pbdSchemaID = j;
                break;
            }

		if(pbdSchemaID == SCHEMA_ID_NOT_FOUND){
			tmp[iNbTmp].iPBDSchemaID = pbdSchemaID;
			tmp[iNbTmp].iBIXSchemaID = bixSchemaID;
			iNbTmp++;
		}
    }

	pFC->iNbMaps = iNbTmp;
	if(iNbTmp != 0){
		pFC->aSchemaMaps = (EwSchemaMapping*)Ewmalloc(iNbTmp * sizeof(EwSchemaMapping));
		if(!pFC->aSchemaMaps)
			return EW_NOT_ENOUGH_MEMORY;
		for(i = 0; i < pFC->iNbMaps; i++){
			pFC->aSchemaMaps[i].iPBDSchemaID = tmp[i].iPBDSchemaID;
			pFC->aSchemaMaps[i].iBIXSchemaID = tmp[i].iBIXSchemaID;
		}
		Ewfree(tmp);
	}

	pFC->iNbKnownBIXSchemaIDs = pDecoderInit->iNbSchemas - (pFC->iNbMaps - pDecoder->pPBD->byNumberOfSchemas);// true if no BIX schema is known

	pFC->iNbSkippables = pFC->iNbMaps - pDecoder->pPBD->byNumberOfSchemas;
	if(pFC->iNbSkippables ){
		pFC->aSkippable = (EwByte*)Ewmalloc(sizeof(EwByte) * pFC->iNbSkippables);
		if(!pFC->aSkippable)
			return EW_NOT_ENOUGH_MEMORY;
	}
    for(i = pDecoder->pPBD->byNumberOfSchemas; i < pFC->iNbMaps; i++)
		pFC->aSkippable[i - pDecoder->pPBD->byNumberOfSchemas] = pFC->aSchemaMaps[i].iBIXSchemaID;

    return pFC->iNbKnownBIXSchemaIDs;


}

EwInt getNbSubtypesFirstBlock(EwPBD* pPBD, EwInt typeID, EwByte pbdSchemaID){
	return getNbSubtypes(pPBD, typeID, pbdSchemaID);
}

EwInt getNbSubtypesDeltaBlock(EwPBD* pPBD, EwInt typeID, EwByte prevPbdSchemaID, EwByte pbdSchemaID){
	return getNbSubtypes(pPBD, typeID, pbdSchemaID);
}

EwInt getNbSubtypeBitsFirstBlock(EwPBD* pPBD, EwInt typeID, EwByte pbdSchemaID){
	return ewlog2(getNbSubtypesFirstBlock(pPBD, typeID, pbdSchemaID));
}

EwInt getNbSubtypeBitsDeltaBlock(EwPBD* pPBD, EwInt typeID, EwByte prevPbdSchemaID, EwByte pbdSchemaID){
	return ewlog2(getNbSubtypesDeltaBlock(pPBD, typeID, prevPbdSchemaID, pbdSchemaID));
}

EwInt getSubtypeIDFirstBlock(EwCompatibilityBlock *pFC, EwPBD *pPBD, EwInt typeID, EwInt subtypeShift, EwByte pbdSchemaID) {
    return getSubtypeIDDeltaBlock(pFC, pPBD, typeID, subtypeShift, pbdSchemaID);
}

EwInt getSubtypeIDDeltaBlock(EwCompatibilityBlock *pFC, EwPBD *pPBD, EwInt typeID, EwInt subtypeShift, EwByte pbdSchemaID) {

	EwByte fatherSchemaID = getSchemaID(pPBD, typeID);
	if(pFC->iNbUnknwonPBDSchemaIDs > 0){
        while(subtypeShift > 0){
			typeID++;
            if(isBetween(pPBD, fatherSchemaID, pbdSchemaID, getSchemaID(pPBD, typeID)))
				subtypeShift--;
        }
    }
    else
		typeID += subtypeShift;

    return typeID;
}

EwBool hasNamedSubtypesFirstBlock(EwPBD *pPBD, EwInt typeID, EwChar pbdSchemaID){
	return getNbSubtypesFirstBlock(pPBD, typeID, pbdSchemaID) > 0;
}

EwBool hasNamedSubtypesDeltaBlock(EwPBD *pPBD, EwInt typeID, EwChar prevPbdSchemaID, EwChar pbdSchemaID){
	return getNbSubtypesDeltaBlock(pPBD, typeID, prevPbdSchemaID, pbdSchemaID) > 0;
}

EwByte getTypeInfo(EwPBD *pPBD, EwInt typeID) {
	return get(pPBD, pPBD->pbyTypeNbSubtypeMap + pPBD->bySubtypeInfoSize * typeID, 1);
}

EwBool isMixed(EwPBD *pPBD, EwInt typeID){
	return getTypeInfo(pPBD, typeID) & 0x40;
}

EwByte sizeIncrease(EwPBD *pPBD, EwInt type_id){
	return ((getTypeInfo(pPBD, type_id) & 0x10) >> 4);
}


void pushStartPoint(EwCompatibilityBlock* pFC){
	if(pFC->iSPDepth + 6 >= pFC->iSPStackSize)
		if(!extendSPStack(pFC))
			return;
#ifdef CONFIG_ZLIB_CODEC
	pFC->stackSP[pFC->iSPDepth] = pFC->iZlibPosition;
	pFC->iSPDepth++;
#endif
#ifdef _DVB_CODECS
	pFC->stackSP[pFC->iSPDepth] = pFC->iDVBStringPosition;
	pFC->iSPDepth++;
#endif
	pFC->stackSP[pFC->iSPDepth] = pFC->iStartMultiBlockPos;
	pFC->iSPDepth++;
	pFC->stackSP[pFC->iSPDepth] = (EwU32)pFC->pbyStartMultiBlockContext;
	pFC->iSPDepth++;
	pFC->stackSP[pFC->iSPDepth] = pFC->cast.element_offset;
	pFC->iSPDepth++;
	pFC->stackSP[pFC->iSPDepth] = pFC->cast.expected_type_id;
	pFC->iSPDepth++;
	pFC->stackSP[pFC->iSPDepth] = pFC->cast.real_type_id;
	pFC->iSPDepth++;
	pFC->stackSP[pFC->iSPDepth] = pFC->cast.content;
	pFC->iSPDepth++;
	pFC->stackSP[pFC->iSPDepth] = getCurrentSchemaID(pFC);
	pFC->iSPDepth++;
}

void popStartPoint(EwCompatibilityBlock* pFC){
	pFC->iSPDepth--;
	pFC->iTmpSchemaID				= pFC->stackSP[pFC->iSPDepth];
	pFC->iSPDepth--;
    pFC->cast.content				= pFC->stackSP[pFC->iSPDepth];
	pFC->iSPDepth--;
    pFC->cast.real_type_id			= pFC->stackSP[pFC->iSPDepth];
	pFC->iSPDepth--;
    pFC->cast.expected_type_id		= pFC->stackSP[pFC->iSPDepth];
	pFC->iSPDepth--;
    pFC->cast.element_offset		= pFC->stackSP[pFC->iSPDepth];
    pFC->iSPDepth--;
	pFC->pbyStartMultiBlockContext	= (EwU8*)pFC->stackSP[pFC->iSPDepth];
    pFC->iSPDepth--;
	pFC->iStartMultiBlockPos		= pFC->stackSP[pFC->iSPDepth];
#ifdef _DVB_CODECS
    pFC->iSPDepth--;
	pFC->iDVBStringPosition			= pFC->stackSP[pFC->iSPDepth];
#endif
#ifdef CONFIG_ZLIB_CODEC
    pFC->iSPDepth--;
	pFC->iZlibPosition				= pFC->stackSP[pFC->iSPDepth];
#endif
}

void pushSkipContent(EwCompatibilityBlock* pFC){
	if((pFC->iSSDepth + 1) >= pFC->iSSStackSize)
		if(!extendSSStack(pFC))
			return;

	pFC->stackSS[pFC->iSSDepth] = pFC->bSkipContent;
	pFC->iSSDepth++;
	pFC->stackSS[pFC->iSSDepth] = pFC->bBlackPass;
	pFC->iSSDepth++;
	pFC->bBCSkipPrev = pFC->bBlackPass | !getContentHistory(pFC);
}

void popSkipContent(EwCompatibilityBlock* pFC){
	pFC->bBCSkipPrev	=  !getContentHistory(pFC);
	pFC->iSSDepth--;
	pFC->bBlackPass		= pFC->stackSS[pFC->iSSDepth];
	pFC->iSSDepth--;
	pFC->bSkipContent	= pFC->stackSS[pFC->iSSDepth];
}

EwBool getContentHistory(EwCompatibilityBlock* pFC){
	EwBool h = true;
	EwU32 n, len = pFC->iSSDepth/2;
	for(n = 0; n < len - 1; n++)
		h = h && (!pFC->stackSS[2*n]);
	return h;
}

EwBool setFCInitialSchemaID(EwDecoderHandler hDecoder, EwInt iSchemaID){
	return pushSchemaID(	((EwDecoder*)hDecoder)->pPBD, 
					(EwCompatibilityBlock*)((EwDecoder*)hDecoder)->hFCHandler,
					iSchemaID);
}


EwBool pushSchemaID(EwPBD* pPBD, EwCompatibilityBlock *pFC, EwU32 bixSchemaID){
	int i;
	int sz = pPBD->byNumberOfSchemas;
	if((sz==1)&&(pFC->aSchemaMaps==0)){
		pFC->stack[pFC->iDepth] = 0;
		pFC->iDepth++;
		return true;
	}
	else if(pFC->aSchemaMaps==0)
		return false;

    for(i = 0; i < sz; i++)
		if(pFC->aSchemaMaps[i].iBIXSchemaID == (EwInt)bixSchemaID){
			if(pFC->iDepth >= pFC->iStackSize){
				if(extendSchemaIDStack(pFC)){
					pFC->stack[pFC->iDepth] = pFC->aSchemaMaps[i].iPBDSchemaID;
					pFC->iDepth++;
					return true;
				}
				else
					return false;
			}
			else{
				pFC->stack[pFC->iDepth] = pFC->aSchemaMaps[i].iPBDSchemaID;
				pFC->iDepth++;
				return true;
			}
        }

    return false;
}

EwByte getPreviousSchemaID(EwCompatibilityBlock* pFC){
	if(pFC->iDepth == 0)
        return -1;
    else if(pFC->iDepth == 1)
		return pFC->stack[0];

    return pFC->stack[pFC->iDepth - 2];
}

EwChar getCurrentSchemaID(EwCompatibilityBlock* pFC){
    if(pFC->iDepth == 0)
		return -1;

	return pFC->stack[pFC->iDepth - 1];
}

EwByte popSchemaID(EwCompatibilityBlock* pFC){
    pFC->iDepth--;
	return pFC->stack[pFC->iDepth];
}



EwBool isMulti(EwBytecodeFunctionDecoder* pBFD, EwCompatibilityBlock *pFC){
	if (!pFC->bIsMultiSchema)
		return false;


    if (!pFC->bFrozen){

		if (readOneBit(pBFD->pBitstream) == 1){
			if (readOneBit(pBFD->pBitstream) == 1){
				pFC->bFrozen = true;
				if (readOneBit(pBFD->pBitstream) == 1){
					pFC->bMono = false;
				}
                else{
					pFC->bMono = true;
				}
            }
            else{
                pFC->bMono = false;
				pFC->bFrozen = false;
			}
        }
        else{
            pFC->bMono = true;
			pFC->bFrozen = false;
		}
    }
	else
		pFC->bMono = true;

	return !pFC->bMono;
}

void readBlockHeader(EwBytecodeFunctionDecoder *pBFD, EwCompatibilityBlock* pFC){
	pFC->iJumpToPos = getBitSkipPosition(pBFD->pBitstream);

    readOneBit(pBFD->pBitstream);
}

EwBool readSchema(EwBytecodeFunctionDecoder *pBFD, EwCompatibilityBlock *pFC){
	if(pFC->iSchemaIDEncodingSize == 0)
		return !pushSchemaID(pBFD->pPBD, pFC, 0);
	else
		return !pushSchemaID(pBFD->pPBD, pFC, readByte(pBFD->pBitstream, pFC->iSchemaIDEncodingSize));
}

EwInt setSendSkippableEvent(EwCompatibilityHandler hFC, void (*start)(void *), void (*end)(void *)){
	((EwCompatibilityBlock*)hFC)->sendStartSkippableEvent = start;
	((EwCompatibilityBlock*)hFC)->sendEndSkippableEvent = end;

	return EW_OK;
}
