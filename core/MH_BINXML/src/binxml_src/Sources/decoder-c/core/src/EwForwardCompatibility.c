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
#include "EwForwardCompatibilityImpl.h"
#include "EwDecoder.h"
#include "EwVMTools.h"
#include "EwVMExtra.h"

#include "EwDecoderMemoryManagerImpl.h"

#include <string.h>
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
EwBool isParentSchemaID(EwDecoder* p, EwInt iBabyPBDSchemaID, EwInt iTestParentPBDSchemaID);

EwInt getNbSubtypesOfSchema(EwDecoder* p, EwInt typeID, EwInt schemaID){
	return get16(p->pbd.pbyTypeNbSubtypeMap + p->pbd.bySubtypeInfoSize * typeID + 2 * schemaID + 2);
}

EwInt getPBDSchemaID(EwDecoder* p, EwInt iBixSchemaID){
	EwInt i;
    for(i = 0; i < (EwInt)p->iNbMaps; i++)
		if(p->aSchemaMaps[i].iBIXSchemaID == iBixSchemaID)
			return p->aSchemaMaps[i].iPBDSchemaID;

	return -1;
}

EwInt getPBDTypeID(EwDecoder* p, EwInt iBixTypeID, EwInt iPBDSchemaID){
	EwInt iPBDTypeID = 0;
	EwInt i = 0;
	while(i < iBixTypeID){
		if(isParentSchemaID(p, iPBDSchemaID, getSchemaID(p, iPBDTypeID)))/*known by decoderInit pbdSchemaID*/
			i++;
		iPBDTypeID++;
	}
	return iPBDTypeID;
}

EwInt getNbAllSubtypes(EwDecoder* p, EwInt iPBDTypeID){
	EwInt iSchemaID;
	EwInt nbSubtypes = 0;
	for(iSchemaID = 0; iSchemaID < p->pbd.byNumberOfSchemas; iSchemaID++)
		nbSubtypes += getNbSubtypesOfSchema(p, iPBDTypeID, iSchemaID);
	return nbSubtypes;
}
EwBool isBetween(EwDecoder* p, EwByte fatherSchemaID, EwByte babySchemaID, EwByte testSchemaID);

EwInt getNbSubtypes(EwDecoder* p, EwInt iPBDTypeID, EwByte babyPBDSchemaID){
	EwByte fatherSchemaID = getSchemaID(p, iPBDTypeID);
	EwByte iSchemaID;
	EwInt nbSubtypes = 0;
	for(iSchemaID = 0; iSchemaID < p->pbd.byNumberOfSchemas; iSchemaID++)
		if(isBetween(p, fatherSchemaID, babyPBDSchemaID, iSchemaID))
				nbSubtypes += getNbSubtypesOfSchema(p, iPBDTypeID, iSchemaID);
	return nbSubtypes;
}


EwChar*	getPBDSchemaName(EwDecoder* p, EwInt iSchemaIndex){
	EwU8* start = p->pbd.pbySchemaNameTable + 1;
	EwInt	zeros = 0;
	while(zeros < iSchemaIndex){
		while(*start) start++;
		start += 2;
		zeros++;
	}
	return (EwChar*)start;
}

EwInt getFatherPBDSchemaID(EwDecoder* p, EwInt iSchemaIndex){
	EwByte  i = (EwInt)(*((EwByte*)getPBDSchemaName(p, iSchemaIndex) - 1));
	if(i == 0)
		return -1;
	else
		return ((EwInt)i) - 1;
}

EwBool isParentSchemaID(EwDecoder* p, EwInt iBabyPBDSchemaID, EwInt iTestParentPBDSchemaID){
	EwInt iFather = iBabyPBDSchemaID;
	while(iFather != -1){
		if(iFather == iTestParentPBDSchemaID)
			return true;
		else
			iFather = getFatherPBDSchemaID(p, iFather);
	}
	return false;
}

EwBool isBetween(EwDecoder* p, EwByte fatherSchemaID, EwByte babySchemaID, EwByte testSchemaID){
	EwByte iFather = babySchemaID;
	if(iFather == testSchemaID || fatherSchemaID == testSchemaID)
		return true;
	while((iFather != -1) && (iFather != fatherSchemaID)){
		if(iFather == testSchemaID)
			return true;
		else
			iFather = getFatherPBDSchemaID(p, iFather);
	}
	return false;
}

#define SCHEMA_ID_NOT_FOUND -1

void initFC(EwDecoder* p){
	p->aSchemaMaps = 0;
	p->iNbMaps = 0;

	p->aSkippable = 0;
	p->iNbSkippables = 0;

    p->bIsMultiSchema = false;
    p->iSchemaIDEncodingSize = 0;

    p->iNbKnownBIXSchemaIDs = 0;
    p->iNbUnknwonPBDSchemaIDs = 0;

    p->iDepth = 0;
	p->iStackSize = INIT_STACK_SIZE;
    p->stack = (EwByte*)CUSTOM_MALLOC(sizeof(EwByte) * p->iStackSize);
	p->buffers.bInDelta = false;

    p->iSPDepth = 0;
	p->iSPStackSize = 16;
    p->stackSP = (EwU32*)CUSTOM_MALLOC(sizeof(EwU32) * p->iSPStackSize);

    p->iSSDepth = 0;
	p->iSSStackSize = 16;
    p->stackSS = (EwU8*)CUSTOM_MALLOC(sizeof(EwU8) * p->iSSStackSize);

	p->bDoubleMode = false;
}

void releaseFC(EwDecoder* p){
    p->iSSDepth = 0;
	p->iSSStackSize = 0;
    CUSTOM_FREE(p->stackSS);
    p->stackSS = 0;

    p->iSPDepth = 0;
	p->iSPStackSize = 0;
    CUSTOM_FREE(p->stackSP);
    p->stackSP = 0;


    p->iDepth = 0;
	p->iStackSize = 0;
    CUSTOM_FREE(p->stack);
    p->stack = 0;

	CUSTOM_FREE(p->aSchemaMaps);
	p->aSchemaMaps = 0;
	p->iNbMaps = 0;

	CUSTOM_FREE(p->aSkippable);
	p->aSkippable = 0;
	p->iNbSkippables = 0;

	p->bDoubleMode = false;
}

EwBool extendSchemaIDStack(EwDecoder* p){
	EwU32 i;
	EwByte* tmp = (EwByte*)CUSTOM_MALLOC(sizeof(EwByte*) * p->iStackSize * 2);
	if(tmp == 0)
		return false;

	for(i = 0; i < p->iDepth; i++)
		tmp[i] = p->stack[i];

	CUSTOM_FREE(p->stack);
	p->stack = tmp;
	p->iStackSize = 2 * p->iStackSize;
	return true;
}

EwBool extendSPStack(EwDecoder* p){
	EwU32 i;
	EwU32* tmp = (EwU32*)CUSTOM_MALLOC(sizeof(EwU32*) * p->iSPStackSize * 2);
	if(tmp == 0)
		return false;

	for(i = 0; i < p->iSPDepth; i++)
		tmp[i] = p->stackSP[i];

	CUSTOM_FREE(p->stackSP);
	p->stackSP = tmp;
	p->iSPStackSize = 2 * p->iSPStackSize;

	return true;
}

EwBool extendSSStack(EwDecoder* p){
	EwU32 i;
	EwU8* tmp = (EwU8*)CUSTOM_MALLOC(sizeof(EwU8*) * p->iSSStackSize * 2);
	if(tmp == 0)
		return false;

	for(i = 0; i < p->iSSDepth; i++)
		tmp[i] = p->stackSS[i];

	CUSTOM_FREE(p->stackSS);
	p->stackSS = tmp;
	p->iSSStackSize = 2 * p->iSSStackSize;
	return true;
}

void setEncodingSize(EwDecoder* p, EwInt iNbBixSchemas){
	int k = iNbBixSchemas;

	p->bIsMultiSchema = iNbBixSchemas > 1;
    
    p->iSchemaIDEncodingSize=0;
    k--;
    while (k>0) { k=k/2; p->iSchemaIDEncodingSize++;}
}

EwByte mapSchemas(EwDecoder* p){
	EwSchemaMapping*	tmp;
	EwInt				iNbTmp = 0;
	EwU32				i;
	EwInt pbdSchemaID, bixSchemaID, j;

	setEncodingSize(p, p->init.pInit->iNbSchemas);

    /* schemaIDMapping
     {                0, 1, ..., .., pbd.number_of_schemas - 1} {-1, -1, -1}
     {bixSchemaID   = 7,-1, ..., -1, bixSchemaID = 2          } { 3,  5,  9}
                                                                    { corresponds to skippable bixSchemaIDs}
	*/
	CUSTOM_FREE(p->aSchemaMaps);


	tmp = (EwSchemaMapping*)CUSTOM_MALLOC(sizeof(EwSchemaMapping) * (p->pbd.byNumberOfSchemas + p->init.pInit->iNbSchemas));
    /* enter ALL PBD schemas (and corresponding BIX Schema ID) in Mapping Table*/
    for(pbdSchemaID = 0; pbdSchemaID < p->pbd.byNumberOfSchemas; pbdSchemaID++){
		/* find corresponding BIX schema*/
        bixSchemaID = SCHEMA_ID_NOT_FOUND;
        for(j = 0; j < p->init.pInit->iNbSchemas; j++)
			if(strcmp(getPBDSchemaName(p, pbdSchemaID), p->init.pInit->aSchemas[j].szURI) == 0){
				bixSchemaID = j;
                break;
            }

		tmp[iNbTmp].iPBDSchemaID = pbdSchemaID;
		tmp[iNbTmp].iBIXSchemaID = bixSchemaID;
		if(bixSchemaID == SCHEMA_ID_NOT_FOUND)
			p->iNbUnknwonPBDSchemaIDs++;
		iNbTmp++;
	}

    /* enter BIX schemas that are NOT yet in Mapping Table*/
    for(bixSchemaID = 0; bixSchemaID < p->init.pInit->iNbSchemas; bixSchemaID++){
		pbdSchemaID = SCHEMA_ID_NOT_FOUND;
        for(j = 0; j < p->pbd.byNumberOfSchemas; j++)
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

	/* tmp -> EwDecoder SchemaMap*/
	p->iNbMaps = iNbTmp;
	p->aSchemaMaps = (EwSchemaMapping*)CUSTOM_MALLOC(iNbTmp * sizeof(EwSchemaMapping));
	for(i = 0; i < p->iNbMaps; i++){
		p->aSchemaMaps[i].iPBDSchemaID = tmp[i].iPBDSchemaID;
		p->aSchemaMaps[i].iBIXSchemaID = tmp[i].iBIXSchemaID;
	}
	CUSTOM_FREE(tmp);

	p->iNbKnownBIXSchemaIDs = p->init.pInit->iNbSchemas - (p->iNbMaps - p->pbd.byNumberOfSchemas);/* true if no BIX schema is known*/

	p->iNbSkippables = p->iNbMaps - p->pbd.byNumberOfSchemas;
    p->aSkippable = (EwByte*)CUSTOM_MALLOC(sizeof(EwByte) * p->iNbSkippables);
    for(i = p->pbd.byNumberOfSchemas; i < p->iNbMaps; i++)
		p->aSkippable[i - p->pbd.byNumberOfSchemas] = p->aSchemaMaps[i].iBIXSchemaID;

    return p->iNbKnownBIXSchemaIDs;
}

/* GET Schema ID of the given Type ID */

EwByte getSchemaID(EwDecoder* p, EwInt typeID){
	return get(p->pbd.pbyTypeNbSubtypeMap + p->pbd.bySubtypeInfoSize * typeID + 1, 1);
}

/**************************
 * GET Number Ob Subtypes *
 **************************/

/* get number of subtypes of the given 'type_id' in the set of schemas from S0 to the gibven SchemaID*/
/* used only in the first block */
EwInt getNbSubtypesFirstBlock(EwDecoder* p, EwInt typeID, EwByte pbdSchemaID){
	return getNbSubtypes(p, typeID, pbdSchemaID);
}
/* get number of subtypes of the given 'type_id'in the given SchemaID*/
/* used only in the delat block */
EwInt getNbSubtypesDeltaBlock(EwDecoder* p, EwInt typeID, EwByte prevPbdSchemaID, EwByte pbdSchemaID){
	return getNbSubtypes(p, typeID, pbdSchemaID);
}

/* GET Number of Bits for encoded subtype */

EwInt getNbSubtypeBitsFirstBlock(EwDecoder* p, EwInt typeID, EwByte pbdSchemaID){
	return ewlog2(getNbSubtypesFirstBlock(p, typeID, pbdSchemaID));
}

EwInt getNbSubtypeBitsDeltaBlock(EwDecoder* p, EwInt typeID, EwByte prevPbdSchemaID, EwByte pbdSchemaID){
	return ewlog2(getNbSubtypesDeltaBlock(p, typeID, prevPbdSchemaID, pbdSchemaID));
}

/* FIND Subtype ID*/

EwInt getSubtypeIDFirstBlock(EwDecoder* p, EwInt typeID, EwInt subtypeShift, EwByte pbdSchemaID) {
    return getSubtypeIDDeltaBlock(p, typeID, subtypeShift, pbdSchemaID);
}

EwInt getSubtypeIDDeltaBlock(EwDecoder* p, EwInt typeID, EwInt subtypeShift, EwByte pbdSchemaID) {
	EwByte fatherSchemaID = getSchemaID(p, typeID);
	if(p->iNbUnknwonPBDSchemaIDs > 0){
		/* some of the pbd subtypes are unknown to the encoder */
        while(subtypeShift > 0){
			typeID++;
            if(isBetween(p, fatherSchemaID, pbdSchemaID, getSchemaID(p, typeID)))
				subtypeShift--;
        }
    }
    else
		typeID += subtypeShift;

    return typeID;
}

/* HAS Named Subtypes? */

EwBool hasNamedSubtypesFirstBlock(EwDecoder* p, EwInt typeID, EwByte pbdSchemaID){
	return getNbSubtypesFirstBlock(p, typeID, pbdSchemaID) > 0;
}

EwBool hasNamedSubtypesDeltaBlock(EwDecoder* p, EwInt typeID, EwByte prevPbdSchemaID, EwByte pbdSchemaID){
	return getNbSubtypesDeltaBlock(p, typeID, prevPbdSchemaID, pbdSchemaID) > 0;
}

/*************************************************
	Mixedness, deferredness - no FC management ! 
 *************************************************/

EwByte getTypeInfo(EwDecoder* p, EwInt typeID) {
	return get(p->pbd.pbyTypeNbSubtypeMap + p->pbd.bySubtypeInfoSize * typeID, 1);
}

EwBool isMixed(EwDecoder* p, EwInt typeID){
	return getTypeInfo(p, typeID) & 0x40;
}

EwByte sizeIncrease(EwDecoder* p, EwInt type_id){
	return ((getTypeInfo(p, type_id) & 0x10) >> 4);
}

/*******************
 * GLOBAL ELEMENTS *
 *******************/


EwU8 getSchemaIDOfGlobalElement(EwDecoder* p, EwU16 iGlobalElement){
	return get(p->pbd.pbyGlobalElementsTable + iGlobalElement, 1);
}
/* with derived !! */
/* here you should look for all global elements that was imported from the bases schemas to the given,
*/
EwU16 getNbOfGlobalElementsWithParents(EwDecoder* p, EwU8 iSchemaID){
	EwU16 nb = 0;
	EwU16 i = 0;
	for(i = 0; i < p->pbd.byNumberOfGlobalElements; i++)
		if(isParentSchemaID(p, iSchemaID, getSchemaIDOfGlobalElement(p, i)))
			nb++;
	return nb;
}

EwU16 getNbOfGEBitsFromFatherSchemaID(EwDecoder* p, EwU8 iSchemaID){
	return ewlog2(getNbOfGlobalElementsWithParents(p, iSchemaID));
}


/******************/
/* Context Stack*/
/******************/

void pushStartPoint(EwDecoder* p){
	if(p->iSPDepth + 6 >= p->iSPStackSize)
		if(!extendSPStack(p))
			return;

	p->stackSP[p->iSPDepth] = p->iStartMultiBlockPos;
	p->iSPDepth++;
	p->stackSP[p->iSPDepth] = (EwU32)p->pbyStartMultiBlockContext;
	p->iSPDepth++;
	p->stackSP[p->iSPDepth] = p->cast.element_offset;
	p->iSPDepth++;
	p->stackSP[p->iSPDepth] = p->cast.expected_type_id;
	p->iSPDepth++;
	p->stackSP[p->iSPDepth] = p->cast.real_type_id;
	p->iSPDepth++;
	p->stackSP[p->iSPDepth] = p->cast.content;
	p->iSPDepth++;
	p->stackSP[p->iSPDepth] = getCurrentSchemaID(p);
	p->iSPDepth++;
}

void popStartPoint(EwDecoder* p){
	p->iSPDepth--;
	p->iTmpSchemaID				= p->stackSP[p->iSPDepth];
	p->iSPDepth--;
    p->cast.content				= p->stackSP[p->iSPDepth];
	p->iSPDepth--;
    p->cast.real_type_id		= p->stackSP[p->iSPDepth];
	p->iSPDepth--;
    p->cast.expected_type_id	= p->stackSP[p->iSPDepth];
	p->iSPDepth--;
    p->cast.element_offset		= p->stackSP[p->iSPDepth];
    p->iSPDepth--;
	p->pbyStartMultiBlockContext = (EwU8*)p->stackSP[p->iSPDepth];
    p->iSPDepth--;
	p->iStartMultiBlockPos = p->stackSP[p->iSPDepth];
}
/* skip stack*/
void pushSkipContent(EwDecoder* p){
	if((p->iSSDepth + 1) >= p->iSSStackSize)
		if(!extendSSStack(p))
			return;

	p->stackSS[p->iSSDepth] = p->bSkipContent;
	p->iSSDepth++;
	p->stackSS[p->iSSDepth] = p->bBlackPass;
	p->iSSDepth++;
	p->bBCSkipPrev = p->bBlackPass | !getContentHistory(p);
}

void popSkipContent(EwDecoder* p){
	p->bBCSkipPrev =  !getContentHistory(p);
	p->iSSDepth--;
	p->bBlackPass				= p->stackSS[p->iSSDepth];
	p->iSSDepth--;
	p->bSkipContent				= p->stackSS[p->iSSDepth];
}

EwBool getContentHistory(EwDecoder* p){
	EwBool h = true;
	EwU32 n, len = p->iSSDepth/2;
	for(n = 0; n < len - 1; n++)
		h = h && (!p->stackSS[2*n]);
	return h;
}





/***********************/
/* Cast SchemaID stack */
/***********************/

    /****************************************************************************
     * PBD Schema ID for the current block
     ****************************************************************************/
    /* Get BIX SchemaID, and search for an equivalent PBDSchemaID.
    * (a) if it is not found, return 'false' and does not change 'currentPBDSchemaID'
    * (b) if it is found, return 'true' and changes 'currentPBDSchemaID'
    */
EwBool pushSchemaID(EwDecoder* p, EwU32 bixSchemaID){
	int i;
	int sz = p->pbd.byNumberOfSchemas;
    for(i = 0; i < sz; i++)
		if(p->aSchemaMaps[i].iBIXSchemaID == (EwInt)bixSchemaID){
			if(p->iDepth >= p->iStackSize){
				if(extendSchemaIDStack(p)){
					p->stack[p->iDepth] = p->aSchemaMaps[i].iPBDSchemaID;
					p->iDepth++;
					return true;
				}
				else
					return false;
			}
			else{
				p->stack[p->iDepth] = p->aSchemaMaps[i].iPBDSchemaID;
				p->iDepth++;
				return true;
			}
        }

    return false;
}

EwByte getPreviousSchemaID(EwDecoder* p){
	if(p->iDepth == 0)
        return -1;
    else if(p->iDepth == 1)
		return p->stack[0];

    return p->stack[p->iDepth - 2];
}

EwByte getCurrentSchemaID(EwDecoder* p){
    if(p->iDepth == 0)
		return -1;

	return p->stack[p->iDepth - 1];
}
/* returns PBDSchemaID */
EwByte popSchemaID(EwDecoder* p){
    p->iDepth--;
	return p->stack[p->iDepth];
}


/*********************************************************************/

EwBool isMulti(EwDecoder* p){
	if (!p->bIsMultiSchema)
		return false;
    /* multi- schema*/

    if (!p->bFrozen){
            /*read Schema Mode Update*/
		if (readOneBit(&p->bitstream) == 1){
			if (readOneBit(&p->bitstream) == 1){
				p->bFrozen = true;
				if (readOneBit(&p->bitstream) == 1){/* multi_children_frozen */
					p->bMono = false;
				}
                else{/* mono_frozen*/
					p->bMono = true;
				}
            }
            else{/*multi_not_frozen*/
                p->bMono = false;
				p->bFrozen = false;
			}
        }
        else{/*mono_not_frozen*/
            p->bMono = true;
			p->bFrozen = false;
		}
    }
	else
		p->bMono = true;
	return !p->bMono;
}

void readBlockHeader(EwDecoder* p){
	p->iJumpToPos = getBitSkipPosition(&p->bitstream);
    /* substitutionFlag*/
    readOneBit(&p->bitstream);
}

EwBool readSchema(EwDecoder* p){
	if(p->iSchemaIDEncodingSize == 0)
		return !pushSchemaID(p, 0);
	else
		return !pushSchemaID(p, readByte(&p->bitstream, p->iSchemaIDEncodingSize));
}



