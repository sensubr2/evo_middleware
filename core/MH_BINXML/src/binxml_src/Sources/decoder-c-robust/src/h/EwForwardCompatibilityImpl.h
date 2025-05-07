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



/** Brief description of EwForwardCompatibilityImpl.h
 * @file   EwForwardCompatibilityImpl.h
 *******************************************************************************/
#ifndef EWFORWARDCOMPATIBILITYIMPL_H
#define EWFORWARDCOMPATIBILITYIMPL_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwCustomisationManagerImpl.h"
#include "EwForwardCompatibility.h"
#include "EwDecoderInitImpl.h"
#include "EwConfig.h"


/*******************************************************************************
 * Defines
 *******************************************************************************/

typedef struct _EwSchemaMapping{
	EwChar	iPBDSchemaID;
	EwChar	iBIXSchemaID;
}EwSchemaMapping;

typedef struct _EwCastInfo{
    EwU32 element_offset;
    EwU32 expected_type_id;
    EwU32 real_type_id;
    EwU32 flag;
	EwU32 content;
	EwBool bBCSkip;
}EwCastInfo;


typedef struct _EwCompatibilityBlock {
	EwU32				iNbMaps;
	EwSchemaMapping*	aSchemaMaps;

    EwBool				bIsMultiSchema;
    EwByte				iSchemaIDEncodingSize;
	EwByte				iNbUnknwonPBDSchemaIDs;

    EwByte				iNbKnownBIXSchemaIDs;

	EwByte				iNbSkippables;
    EwByte*				aSkippable;

     EwU32 iDepth;
	EwU32 iStackSize;
    EwByte* stack;


	EwBool			bInDelta;
	EwBool			bFrozen;
	EwBool			bMono;
	EwU32			prev_content;
	EwU32			iJumpToPos;

	EwBool			bBlackPass;
	EwBool			bDoubleMode;
	EwBool			bSkipContent;
	EwU32			iStartMultiBlockPos;
	EwU8*			pbyStartMultiBlockContext;		

    EwU32	iSPDepth;
	EwU32	iSPStackSize;
    EwU32*	stackSP;

    EwU32	iSSDepth;
	EwU32	iSSStackSize;
    EwU8*	stackSS;

	EwU8	iTmpSchemaID;
	EwBool	bBCSkip;
	EwBool	bBCSkipPrev;

	EwCastInfo			cast;
	EwCastInfo			ecast;

	void (*sendStartSkippableEvent)(void *);
	void (*sendEndSkippableEvent)(void *);

#ifdef _DVB_CODECS
	EwU32 iDVBStringPosition;
#endif
#ifdef CONFIG_ZLIB_CODEC
	EwU32 iZlibPosition;
#endif
} EwCompatibilityBlock;


/*******************************************************************************
 * Classes
 *******************************************************************************/

EwInt executeStateElt_WithCompatibility(EwBytecodeFunctionDecoderHandler pBFD, void *pFC);
EwInt opcodeElement_WithCompatibility(EwBytecodeFunctionDecoderHandler pBFD, void *custom_data);
EwInt opcodeGF_WithCompatibility(EwBytecodeFunctionDecoderHandler pBFD, void *custom_data);
EwInt opcodeRA_WithCompatibility(EwBytecodeFunctionDecoderHandler pBFD, void *custom_data);
EwInt mapSchemas(EwDecoder* pDecoder, EwBaseDecoderInitHandler hBaseDecoderInit);


void pushCastInfo(EwBytecodeFunctionDecoder* pPBD, EwCastInfo* cast);


void executeStartElement(EwBytecodeFunctionDecoder* pBFD, EwCompatibilityBlock *pFC, EwCastInfo* cast, EwBool bFrozenParent);
void readMonoCastInfo(EwBytecodeFunctionDecoder *pBFD, EwCompatibilityBlock *pFC, EwCastInfo* cast);
void readMultiCastInfoFirstBlock(EwBytecodeFunctionDecoder *pBFD, EwCompatibilityBlock *pFC, EwCastInfo* cast);
void readMultiCastInfoDeltaBlock(EwBytecodeFunctionDecoder* pBFD, EwCompatibilityBlock *pFC, EwCastInfo* cast);
void executePC(EwBytecodeFunctionDecoder* pBFD, EwCompatibilityBlock *pFC, EwCastInfo* cast, EwBool bFrozen);
EwU32 getContent(EwPBD* pPBD, EwU32 type_id);
void setFirstPassState(EwBytecodeFunctionDecoder *pBFD, EwCompatibilityBlock *pFC, EwCastInfo* cast);

EwCompatibilityBlock *createFC(void);
void releaseFC(EwCompatibilityBlock* pFC);

EwBool pushSchemaID(EwPBD* pPBD, EwCompatibilityBlock *pFC, EwU32 bixSchemaID);
EwByte getPreviousSchemaID(EwCompatibilityBlock* pFC);
EwChar getCurrentSchemaID(EwCompatibilityBlock *pFC);
EwByte popSchemaID(EwCompatibilityBlock* pFC);


EwBool isMulti(EwBytecodeFunctionDecoder* pBFD, EwCompatibilityBlock *pFC);
void readBlockHeader(EwBytecodeFunctionDecoder *pBFD, EwCompatibilityBlock* pFC);
EwBool readSchema(EwBytecodeFunctionDecoder *pBFD, EwCompatibilityBlock *pFC);

EwInt getNbSubtypesFirstBlock(EwPBD *pPBD, EwInt typeID, EwByte pbdSchemaID);
EwInt getNbSubtypesDeltaBlock(EwPBD *pPBD, EwInt typeID, EwByte prevPbdSchemaID, EwByte pbdSchemaID);
EwInt getNbSubtypeBitsFirstBlock(EwPBD *pPBD, EwInt typeID, EwByte pbdSchemaID);
EwInt getNbSubtypeBitsDeltaBlock(EwPBD *pPBD, EwInt typeID, EwByte prevPbdSchemaID, EwByte pbdSchemaID);
EwInt getSubtypeIDFirstBlock(EwCompatibilityBlock *pFC, EwPBD *pPBD, EwInt typeID, EwInt subtypeShift, EwByte pbdSchemaID);
EwInt getSubtypeIDDeltaBlock(EwCompatibilityBlock *pFC, EwPBD *pPBD, EwInt typeID, EwInt subtypeShift, EwByte pbdSchemaID);
EwBool hasNamedSubtypesFirstBlock(EwPBD *pPBD, EwInt type_id, EwChar pbdSchemaID);
EwBool hasNamedSubtypesDeltaBlock(EwPBD *pPBD, EwInt type_id, EwChar prevPbdSchemaID, EwChar pbdSchemaID);

EwByte getTypeInfo(EwPBD *pPBD, EwInt typeID);
EwBool isMixed(EwPBD *pPBD, EwInt typeID);
EwByte sizeIncrease(EwPBD *pPBD, EwInt type_id);

void pushStartPoint(EwCompatibilityBlock* pFC);
void popStartPoint(EwCompatibilityBlock* pFC);
void dumpSPStack(EwDecoder* p);
EwBool getContentHistory(EwCompatibilityBlock* pFC);

void pushSkipContent(EwCompatibilityBlock* pFC);
void popSkipContent(EwCompatibilityBlock* pFC);


#endif
