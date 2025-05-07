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



/** EwPBD class implementation
 * @file   EwPBDImpl.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/

#include "EwPBD.h"
#include "EwPBDImpl.h"
#include "EwVMTools.h"
#include "EwVMExtra.h"
#include "EwOSAL_memory.h"

EwPBD *createPBD(EwByte *pPBDBuffer, EwInt iPBDSize){
	EwPBD *pPBD = (EwPBD*)Ewmalloc(sizeof(EwPBD));
	if(!pPBD)
		return EW_NULL;

	if (!pPBDBuffer) 
		return EW_NULL;
	if (pPBDBuffer[PBD_VERSION_OFFSET] != PBD_VERSION) 
		return EW_NULL;

	if(resetPBD(pPBD, pPBDBuffer, iPBDSize) != EW_OK)
		return EW_NULL;

	return pPBD;
}
void releasePBD(EwPBD *pPBD){
	if(pPBD)
		Ewfree(pPBD);
}

EwInt resetPBD(EwPBD *pPBD, EwByte *pPBDBuffer, EwInt iPBDSize){
	if(!pPBD || !pPBDBuffer)
		return EW_INVALID_ARGUMENT;

	if (pPBDBuffer[PBD_VERSION_OFFSET] != PBD_VERSION) 
		return EW_UNSUPPORTED_PBD_VERSION;

	pPBD->pStart = (EwU8*)pPBDBuffer;
	pPBD->pEnd = (EwU8*) (pPBDBuffer + iPBDSize);
	pPBD->iNbPBDErrors = 0;

	pPBD->byElementNameOffsetSize=pPBDBuffer[PBD_ELEMENT_NAME_OFFSET_SIZE];
	pPBD->byAttributeNameOffsetSize=pPBDBuffer[PBD_ATTRIBUTE_NAME_OFFSET_SIZE];
	pPBD->byTypeNameOffsetSize=pPBDBuffer[PBD_TYPE_NAME_OFFSET_SIZE];
	pPBD->byConstantDataOffsetSize=pPBDBuffer[PBD_CONSTANT_DATA_OFFSET_SIZE];
	pPBD->byNumberOfNamespace=pPBDBuffer[PBD_NUMBER_OF_NAMESPACE];
	pPBD->byTypeIdSize=pPBDBuffer[PBD_TYPE_ID_SIZE];
	pPBD->byFunctionIdSize=pPBDBuffer[PBD_FUNCTION_ID_SIZE];
	pPBD->byNamespaceNameOffsetSize = pPBDBuffer[PBD_NAMESPACE_NAME_OFFSET_SIZE];
 
	pPBD->byNumberOfSchemas=pPBDBuffer[PBD_NUMBER_OF_SCHEMAS];
	if(pPBDBuffer[PBD_NUMBER_OF_SCHEMAS] < 1)
		pPBD->bySubtypeInfoSize = 1;
	else
		pPBD->bySubtypeInfoSize = (EwU8)(2 * pPBDBuffer[PBD_NUMBER_OF_SCHEMAS] + 1 + 1);
	pPBD->byNumberOfGlobalElements = (((EwU16)pPBDBuffer[PBD_NUMBER_OF_GLOBAL_ELEMENTS]) << 8) + (EwU8)(pPBDBuffer[PBD_NUMBER_OF_GLOBAL_ELEMENTS + 1]);

	pPBD->pbyElementNameTable=(EwU8*)&pPBDBuffer[ewget32(pPBD, (EwU8*)&pPBDBuffer[PBD_ELEMENT_NAME_TABLE_OFFSET])];
	pPBD->pbyAttributeNameTable=(EwU8*)&pPBDBuffer[ewget32(pPBD, (EwU8*)&pPBDBuffer[PBD_ATTRIBUTE_NAME_TABLE_OFFSET])];
	pPBD->pbyTypeNameTable=(EwU8*)&pPBDBuffer[ewget32(pPBD, (EwU8*)&pPBDBuffer[PBD_TYPE_NAME_TABLE_OFFSET])];
	pPBD->pbyNamespaceNameTable=(EwU8*)&pPBDBuffer[ewget32(pPBD, (EwU8*)&pPBDBuffer[PBD_NAMESPACE_NAME_TABLE_OFFSET])];
	pPBD->pbyConstantDataTable=(EwU8*)&pPBDBuffer[ewget32(pPBD, (EwU8*)&pPBDBuffer[PBD_CONSTANT_DATA_TABLE_OFFSET])];
	pPBD->pbyBytecodeFunctionTable=(EwU8*)&pPBDBuffer[ewget32(pPBD, (EwU8*)&pPBDBuffer[PBD_BYTECODE_FUNCTION_TABLE_OFFSET])];
	pPBD->pbyTypeFunctionMap=(EwU8*)&pPBDBuffer[ewget32(pPBD, (EwU8*)&pPBDBuffer[PBD_TYPE_FUNCTION_TABLE_OFFSET])];
	pPBD->pbyTypeNbSubtypeMap=(EwU8*)&pPBDBuffer[ewget32(pPBD, (EwU8*)&pPBDBuffer[PBD_TYPE_NUMBER_OF_SUBTYPE_TABLE_OFFSET])];
	pPBD->pbyTypeTypeNameOffsetMap=(EwU8*)&pPBDBuffer[ewget32(pPBD, (EwU8*)&pPBDBuffer[PBD_TYPE_TYPE_NAME_OFFSET_TABLE_OFFSET])];
	pPBD->pbyNamespaceNamespaceNameOffsetMap=(EwU8*)&pPBDBuffer[ewget32(pPBD, (EwU8*)&pPBDBuffer[PBD_NAMESPACE_NAMESPACE_NAME_OFFSET_TABLE_OFFSET])];
	pPBD->pbySchemaNameTable=(EwU8*)&pPBDBuffer[ewget32(pPBD, (EwU8*)&pPBDBuffer[PBD_SCHEMA_NAME_TABLE_OFFSET])];
	pPBD->pbyGlobalElementsTable=(EwU8*)&pPBDBuffer[ewget32(pPBD, (EwU8*)&pPBDBuffer[PBD_GLOBAL_ELEMENTS_TABLE_OFFSET])];
	pPBD->pbyAnonymousTypesTable=(EwU8*)&pPBDBuffer[ewget32(pPBD, (EwU8*)&pPBDBuffer[PBD_ANONYMOUS_TYPE_TABLE_OFFSET])];

	if(pPBD->iNbPBDErrors > 0){
		pPBD->pStart = 0;
		return EW_INVALID_ARGUMENT;
	}

	return EW_OK;

}

EwInt getNbSubtypesOfSchema(EwPBD* pPBD, EwInt typeID, EwInt schemaID){
	return ewget16(pPBD, pPBD->pbyTypeNbSubtypeMap + pPBD->bySubtypeInfoSize * typeID + 2 * schemaID + 2);
}

EwByte getSchemaID(EwPBD *pPBD, EwInt typeID){
	return get(pPBD, pPBD->pbyTypeNbSubtypeMap + pPBD->bySubtypeInfoSize * typeID + 1, 1);
}


EwChar*	getPBDSchemaName(EwPBD *pPBD, EwInt iSchemaIndex){
	EwU8* start = pPBD->pbySchemaNameTable + 1;
	EwInt	zeros = 0;
	while(zeros < iSchemaIndex){
		while(*start) start++;
		start += 2;
		zeros++;
	}
	return (EwChar*)start;
}

EwInt getFatherPBDSchemaID(EwPBD *pPBD, EwInt iSchemaIndex){
	EwByte  i = (EwInt)(*((EwByte*)getPBDSchemaName(pPBD, iSchemaIndex) - 1));
	if(i == 0)
		return -1;
	else
		return ((EwInt)i) - 1;
}
EwBool isBetween(EwPBD* pPBD, EwChar fatherSchemaID, EwChar babySchemaID, EwChar testSchemaID){
	EwInt iFather = babySchemaID;
	if(iFather == testSchemaID || fatherSchemaID == testSchemaID)
		return true;
	while((iFather != -1) && (iFather != fatherSchemaID)){
		if(iFather == testSchemaID)
			return true;
		else
			iFather = getFatherPBDSchemaID(pPBD, iFather);
	}
	return false;
}

EwInt getNbSubtypes(EwPBD *pPBD, EwInt iPBDTypeID, EwChar babyPBDSchemaID){
	EwByte fatherSchemaID = getSchemaID(pPBD, iPBDTypeID);
	EwByte iSchemaID;
	EwInt nbSubtypes = 0;
	for(iSchemaID = 0; iSchemaID < pPBD->byNumberOfSchemas; iSchemaID++)
		if(isBetween(pPBD, fatherSchemaID, babyPBDSchemaID, iSchemaID))
				nbSubtypes += getNbSubtypesOfSchema(pPBD, iPBDTypeID, iSchemaID);
	return nbSubtypes;
}

EwInt getNbAllSubtypes(EwPBD* pPBD, EwInt iPBDTypeID){
	EwInt iSchemaID;
	EwInt nbSubtypes = 0;
	for(iSchemaID = 0; iSchemaID < pPBD->byNumberOfSchemas; iSchemaID++)
		nbSubtypes += getNbSubtypesOfSchema(pPBD, iPBDTypeID, iSchemaID);
	return nbSubtypes;
}
EwBool isParentSchemaID(EwPBD* pPBD, EwInt iBabyPBDSchemaID, EwInt iTestParentPBDSchemaID){
	EwInt iFather = iBabyPBDSchemaID;
	while(iFather != -1){
		if(iFather == iTestParentPBDSchemaID)
			return true;
		else
			iFather = getFatherPBDSchemaID(pPBD, iFather);
	}
	return false;
}

EwInt getPBDTypeID(EwPBD* pPBD, EwInt iBixTypeID, EwInt iPBDSchemaID){
	EwInt iPBDTypeID = 0;
	EwInt i = 0;
	while(i < iBixTypeID){
		if(isParentSchemaID(pPBD, iPBDSchemaID, getSchemaID(pPBD, iPBDTypeID)))/*known by decoderInit pbdSchemaID*/
			i++;
		iPBDTypeID++;
	}
	return iPBDTypeID;
}

EwU8 getSchemaIDOfGlobalElement(EwPBD *pPBD, EwU16 iGlobalElement){
	return (EwU8)get(pPBD, pPBD->pbyGlobalElementsTable + iGlobalElement, 1);
}

EwU16 getNbOfGlobalElementsWithParents(EwPBD *pPBD, EwU8 iSchemaID){
	EwU16 nb = 0;
	EwU16 i = 0;
	for(i = 0; i < pPBD->byNumberOfGlobalElements; i++)
		if(isParentSchemaID(pPBD, iSchemaID, getSchemaIDOfGlobalElement(pPBD, i)))
			nb++;
	return nb;
}

EwU16 getNbOfGEBitsFromFatherSchemaID(EwPBD *pPBD, EwU8 iSchemaID){
	return (EwU16)ewlog2(getNbOfGlobalElementsWithParents(pPBD, iSchemaID));
}





