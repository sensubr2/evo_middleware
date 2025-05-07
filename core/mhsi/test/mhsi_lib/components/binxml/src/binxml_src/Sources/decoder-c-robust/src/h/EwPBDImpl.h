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

/** Brief description of EwPBDImpl.h
 * @file   EwPBDImpl.h
 *******************************************************************************/
#ifndef EWPBDIMPL_H
#define EWPBDIMPL_H

/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"

/*******************************************************************************
 * Defines
 *******************************************************************************/



#define PBD_VERSION_OFFSET						 		0
#define PBD_ELEMENT_NAME_OFFSET_SIZE			 		1
#define PBD_ATTRIBUTE_NAME_OFFSET_SIZE			 		2
#define PBD_TYPE_NAME_OFFSET_SIZE				 		3
#define PBD_CONSTANT_DATA_OFFSET_SIZE			 		4
#define PBD_NUMBER_OF_NAMESPACE					 		5
#define PBD_TYPE_ID_SIZE						 		6
#define PBD_FUNCTION_ID_SIZE					 		7
#define	PBD_NAMESPACE_NAME_OFFSET_SIZE					8

#define PBD_NUMBER_OF_SCHEMAS							9
#define PBD_NUMBER_OF_GLOBAL_ELEMENTS					10

#define PBD_ELEMENT_NAME_TABLE_OFFSET					12
#define PBD_ATTRIBUTE_NAME_TABLE_OFFSET					16
#define PBD_TYPE_NAME_TABLE_OFFSET						20
#define PBD_NAMESPACE_NAME_TABLE_OFFSET					24
#define PBD_CONSTANT_DATA_TABLE_OFFSET					28
#define PBD_BYTECODE_FUNCTION_TABLE_OFFSET				32
#define PBD_TYPE_FUNCTION_TABLE_OFFSET					36
#define PBD_TYPE_NUMBER_OF_SUBTYPE_TABLE_OFFSET			40
#define PBD_TYPE_TYPE_NAME_OFFSET_TABLE_OFFSET			44
#define PBD_NAMESPACE_NAMESPACE_NAME_OFFSET_TABLE_OFFSET	48
#define PBD_SCHEMA_NAME_TABLE_OFFSET                    52
#define PBD_GLOBAL_ELEMENTS_TABLE_OFFSET                56
#define PBD_ANONYMOUS_TYPE_TABLE_OFFSET					60

#define	PBD_NUMBER_OF_SCHEMAS							9

typedef struct _EwPBD{
	EwU8 byAllowsPartialInstantiation;
	EwU8 byAllowsSubtyping;
	EwU8 byMandatorySkip;
	EwU8 byAllowsSkip;

	EwU8 *pbyBytecodeFunctionTable;
	EwU8 *pbyElementNameTable;
	EwU8 *pbyAttributeNameTable;
	EwU8 *pbyTypeNameTable;
	EwU8 *pbyConstantDataTable;
	EwU8 *pbyTypeFunctionMap;
	EwU8 *pbyTypeNbSubtypeMap;
	EwU8 *pbyTypeTypeNameOffsetMap;
	EwU8 *pbyNamespaceNameTable;
	EwU8 *pbyNamespaceNamespaceNameOffsetMap;
	EwU8 *pbySchemaNameTable;
	EwU8 *pbyGlobalElementsTable;
	EwU8 *pbyAnonymousTypesTable;

	EwU8 byElementNameOffsetSize;
	EwU8 byAttributeNameOffsetSize;
	EwU8 byTypeNameOffsetSize;
	EwU8 byTypeIdSize;
	EwU8 byFunctionIdSize;
	EwU8 byConstantDataOffsetSize;
	EwU8 byNumberOfNamespace;
    EwU8 byNamespaceNameOffsetSize;
	EwU8 byNumberOfSchemas;
	EwU16 byNumberOfGlobalElements;

	EwU8 bySubtypeInfoSize;

#ifdef __ROBUSTNESS__
	EwU8* pStart;
	EwU8* pEnd;
	EwInt iNbPBDErrors;
#endif

}EwPBD;

/*******************************************************************************
* Functions
*******************************************************************************/


#endif
