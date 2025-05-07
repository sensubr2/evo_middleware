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



/** Brief description of EwDecoderInit.h
 * @file   EwDecoderInit.h
 *******************************************************************************/
#ifndef EWCODECDECODERINIT_H
#define EWCODECDECODERINIT_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#define BinXML_NoZlib	0x3800
#define BinXML_Zlib		0x3801
#define BinXML_NoZlib4	0x3802
#define BinXML_Zlib4	0x3803

/*******************************************************************************
 * Defines
 *******************************************************************************/
typedef struct _EwCodecInstance{
	EwChar*		szURI;						/* type codec URI */
	EwChar*		szParameters;		
	EwU32		iParamLength;
}EwCodecInstance;

typedef struct _EwCodecMapping{
	EwInt		iCodecInstanceID;
	EwInt		iSchemaID;
	EwInt		iTypeID;
	EwBool		bInheritable;		
}EwCodecMapping;

typedef struct _EwSchemaDesc{
	EwChar*		szURI;					/* schema URI */
	EwChar*		szLocationHint;			/* location hint */
}EwSchemaDesc;


typedef struct _EwDecoderInit{
	EwInt				iSystemsProfileLevelIndication; /* SystemsProfileLevelIndication */
	EwInt				iUnitSizeCode;			/* unit size code */

	EwInt				iNbSchemas;		/* number of schemas */
	EwSchemaDesc*		aSchemas;		/* array of the schema descriptions */

	EwInt				iNbNamespaces;
	EwInt*				aSchemaIDs;

	EwInt				iNbInstances;
	EwCodecInstance*	aInstances;

	EwInt				iNbMappings;
	EwCodecMapping*		aMappings;

	EwInt		iInitialDescription_Length;/* initial description length */
}EwDecoderInit;

#endif

