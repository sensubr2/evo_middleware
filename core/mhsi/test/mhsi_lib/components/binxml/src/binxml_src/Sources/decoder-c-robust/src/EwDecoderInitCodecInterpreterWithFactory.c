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


/**EwCodecDecoderInitCodecInterpreter class implementation
 * @file   EwCodecDecoderInitCodecInterpreterWithFactory.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwOSAL_memory.h"
#include "EwDecoderInitCodecInterpreter.h"
#include "EwDecoderInitImpl.h"
#include "EwDecoderInit.h"
/*******************************************************************************
 * Defines
 *******************************************************************************/


/*******************************************************************************
 * Statics & consts
 *******************************************************************************/


/*******************************************************************************
 * Implementation
 *******************************************************************************/

EwInt readDecoderInitCodecPart(EwDecoderInit *pInit, EwU8 *buffer, EwInt *pos, EwInt iSize, EwInt *errCode){
	int k;

	pInit->iNbInstances = di_vlc8(buffer, pos, iSize, errCode);
	if(pInit->iNbInstances){
		pInit->aInstances = (EwCodecInstance*)Ewmalloc(pInit->iNbInstances * sizeof(EwCodecInstance));
		for(k = 0; k < pInit->iNbInstances; k++){
				pInit->aInstances[k].szURI = (EwChar*)di_utf8(buffer, pos, iSize, errCode);
				pInit->aInstances[k].szParameters = (EwChar*)di_utf8NoZero(buffer, pos, &pInit->aInstances[k].iParamLength, iSize, errCode);
		}
	}
	else
		pInit->aInstances = 0;

	pInit->iNbMappings = di_vlc8(buffer, pos, iSize, errCode);
	if(pInit->iNbMappings){
		pInit->aMappings = (EwCodecMapping*)Ewmalloc(pInit->iNbMappings * sizeof(EwCodecMapping));
		for(k = 0; k < pInit->iNbMappings; k++){
			pInit->aMappings[k].iCodecInstanceID = di_vlc8(buffer, pos, iSize, errCode);
			pInit->aMappings[k].iSchemaID		 = di_vlc8(buffer, pos, iSize, errCode);
			pInit->aMappings[k].iTypeID			 = di_vlc8(buffer, pos, iSize, errCode);
			pInit->aMappings[k].bInheritable	 = ((0x00000080 & di_byte(buffer, pos, iSize, errCode)) >> 7) == 1;
		}
	}
	else
		pInit->aMappings = 0;

	return EW_OK;
}
