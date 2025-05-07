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


/**EwParseParts class implementation
 * @file   EwParseParts.c
 *******************************************************************************/
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwParseParts.h"
/*******************************************************************************/
#include "EwVMExtra.h"
#include "EwVirtualMachine.h"
#include "EwForwardCompatibilityImpl.h"
/*******************************************************************************
 * Defines
 *******************************************************************************/


/*******************************************************************************
 * Statics & consts
 *******************************************************************************/


/*******************************************************************************
 * Implementation
 *******************************************************************************/

EwInt decodeHeader(EwDecoder* p){
	if(readFUHeader(p) != EW_OK )
					return EW_PARSING_ERROR;
	if(readOneBit(&p->bitstream))
		return EW_PARSING_ERROR;
	if(readIntVlc(&p->bitstream) > 0)
		return EW_PARSING_ERROR;
	return EW_OK;
}

EwInt decodePath(EwDecoder* p){
	p->init.pPayloadListener->startPayload(p);
	startPrefixMapping(p);

	p->pbd.byAllowsPartialInstantiation = 0;
	p->bFrozen		= false;
	p->bMono		= true;
	p->buffers.byFirstPass = true;
	p->bBCSkip		= false;
	p->bBCSkipPrev	= false;
	p->bSkipContent	= false;
	p->op = OP_DEFAULT;
	return EW_OK;
}

void decodeEnd(EwDecoder* p){
	endPrefixMapping(p);
	popSchemaID(p);
	p->init.pPayloadListener->endPayload(p);
}

EwBool testSecurity(EwDecoder* p){
	if(!p)
		return false;

	if(!p->init.pPayloadListener) 
		return false;

	if(p->init.pInit != 0)
	if(p->iNbKnownBIXSchemaIDs == 0)
		return false;

	return true;
}

