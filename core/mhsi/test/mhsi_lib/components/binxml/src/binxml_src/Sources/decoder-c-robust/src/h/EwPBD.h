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

/** 
 * @file   EwPBD.h
 *******************************************************************************/

#ifndef EWPBD_H
#define EWPBD_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"
#include "EwPBDImpl.h"

/*******************************************************************************
 * Implementation
 *******************************************************************************/

EwPBD *createPBD(EwByte *pBuffer, EwInt iPBDSize);

void releasePBD(EwPBD *pPBD);

EwInt resetPBD(EwPBD *pPBD, EwByte *pBuffer, EwInt iPBDSize);


EwInt getNbSubtypesOfSchema(EwPBD* pPBD, EwInt typeID, EwInt schemaID);
EwByte getSchemaID(EwPBD *pPBD, EwInt typeID);
EwChar*	getPBDSchemaName(EwPBD *pPBD, EwInt iSchemaIndex);
EwInt getFatherPBDSchemaID(EwPBD *pPBD, EwInt iSchemaIndex);
EwBool isBetween(EwPBD* pPBD, EwChar fatherSchemaID, EwChar babySchemaID, EwChar testSchemaID);
EwInt getNbSubtypes(EwPBD *pPBD, EwInt iPBDTypeID, EwChar babyPBDSchemaID);
EwInt getNbAllSubtypes(EwPBD* pPBD, EwInt iPBDTypeID);
EwBool isParentSchemaID(EwPBD* pPBD, EwInt iBabyPBDSchemaID, EwInt iTestParentPBDSchemaID);
EwInt getPBDTypeID(EwPBD* pPBD, EwInt iBixTypeID, EwInt iPBDSchemaID);
EwU8 getSchemaIDOfGlobalElement(EwPBD *pPBD, EwU16 iGlobalElement);
EwU16 getNbOfGlobalElementsWithParents(EwPBD *pPBD, EwU8 iSchemaID);
EwU16 getNbOfGEBitsFromFatherSchemaID(EwPBD *pPBD, EwU8 iSchemaID);
#endif
