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
#include "EwForwardCompatibility.h"
#include "EwDecoder.h"

/*******************************************************************************
 * Defines
 *******************************************************************************/



/*******************************************************************************
 * Classes
 *******************************************************************************/
EwInt getPBDSchemaID(EwDecoder* p, EwInt iBixSchemaID);
EwInt getPBDTypeID(EwDecoder* p, EwInt iBixTypeID, EwInt iPBDSchemaID);
EwInt getNbAllSubtypes(EwDecoder* p, EwInt iPBDTypeID);
EwInt getNbSubtypes(EwDecoder* p, EwInt iPBDTypeID, EwByte babyPBDSchemaID);

/**/
void initFC(EwDecoder* p);
void releaseFC(EwDecoder* p);
EwByte mapSchemas(EwDecoder* p);

/**/
EwBool pushSchemaID(EwDecoder* p, EwU32 bixSchemaID);
EwByte getPreviousSchemaID(EwDecoder* p);
EwByte getCurrentSchemaID(EwDecoder* p);
EwByte popSchemaID(EwDecoder* p);

/**/
EwBool isMulti(EwDecoder* p);
void readBlockHeader(EwDecoder* p);
EwBool readSchema(EwDecoder* p);

/**/
void opcode_e(EwDecoder* p);
void executeOpcodeElt(EwDecoder* p);

/***********************************************************************/
EwByte getSchemaID(EwDecoder* p, EwInt typeID);
/* GET Number Ob Subtypes */
EwInt getNbSubtypesFirstBlock(EwDecoder* p, EwInt typeID, EwByte pbdSchemaID);
EwInt getNbSubtypesDeltaBlock(EwDecoder* p, EwInt typeID, EwByte prevPbdSchemaID, EwByte pbdSchemaID);
/* GET Number of Bits for encoded subtype */
EwInt getNbSubtypeBitsFirstBlock(EwDecoder* p, EwInt typeID, EwByte pbdSchemaID);
EwInt getNbSubtypeBitsDeltaBlock(EwDecoder* p, EwInt typeID, EwByte prevPbdSchemaID, EwByte pbdSchemaID);
/* FIND Subtype ID*/
EwInt getSubtypeIDFirstBlock(EwDecoder* p, EwInt typeID, EwInt subtypeShift, EwByte pbdSchemaID);
EwInt getSubtypeIDDeltaBlock(EwDecoder* p, EwInt typeID, EwInt subtypeShift, EwByte pbdSchemaID);
/* HAS Named Subtypes? */
EwBool hasNamedSubtypesFirstBlock(EwDecoder* p, EwInt type_id, EwByte pbdSchemaID);
EwBool hasNamedSubtypesDeltaBlock(EwDecoder* p, EwInt type_id, EwByte prevPbdSchemaID, EwByte pbdSchemaID);

EwByte getTypeInfo(EwDecoder* p, EwInt typeID);
EwBool isMixed(EwDecoder* p, EwInt typeID);
EwByte sizeIncrease(EwDecoder* p, EwInt type_id);

/* Global Elements Management */
EwU16 getNbOfGEBitsFromFatherSchemaID(EwDecoder* p, EwU8 iSchemaID);

void pushStartPoint(EwDecoder* p);
void popStartPoint(EwDecoder* p);
void dumpSPStack(EwDecoder* p);
EwBool getContentHistory(EwDecoder* p);

void pushSkipContent(EwDecoder* p);
void popSkipContent(EwDecoder* p);


#endif
