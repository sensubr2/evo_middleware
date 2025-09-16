/*
    Copyright (c) NDS Limited 2007
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xdebug_ng.h"
#include "index_converter_common.h"
#include "pmt_parser.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, IMPEXP)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS PMT_PARSER_GetPmtInternal (PMT_PARSER_PMT *pmt, PMT_PARSER_CONTEXT *context, XULONG* currentByte);
PRVFUNC XSTATUS PMT_PARSER_ReadComponentLoop(PMT_PARSER_CONTEXT *context, XULONG* currentByte, XULONG remainingBytes, PMT_PARSER_COMPONENT *componentLoop, int *loopSize);
PRVFUNC XSTATUS PMT_PARSER_ReadComponent(PMT_PARSER_CONTEXT *context, XULONG* currentByte, PMT_PARSER_COMPONENT* component, XULONG *remainingBytes);
PRVFUNC XSTATUS PMT_PARSER_ReadDescriptorLoop(PMT_PARSER_CONTEXT *context, XULONG* currentByte, XULONG remainingBytes, PMT_PARSER_DESCRIPTOR *descriptorLoop, int *loopSize);
PRVFUNC XSTATUS PMT_PARSER_ReadDescriptor(PMT_PARSER_CONTEXT *context, XULONG* currentByte, PMT_PARSER_DESCRIPTOR* descriptor, XULONG *remainingBytes);
PRVFUNC XSTATUS PMT_PARSER_ReadDescriptorCa(PMT_PARSER_CONTEXT *context, XULONG* currentByte, PMT_PARSER_CA_DESCRIPTOR* caDescriptor, XULONG descriptorLength);
PRVFUNC XSTATUS PMT_PARSER_ReadDescriptorUnknown(PMT_PARSER_CONTEXT *context, XULONG* currentByte, PMT_PARSER_UNKNOWN_DESCRIPTOR* unknownDescriptor, XULONG descriptorLength);
PRVFUNC XSTATUS IndexParserVerifyPMT(int condition);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC XSTATUS PMT_PARSER_GetPmt (PMT_PARSER_PMT *pmt, PMT_PARSER_CONTEXT *context) {

	XDEBUG_DEFINE_FUNC(PMT_PARSER_GetPmt)

	XULONG currentByte = 0;

	return PMT_PARSER_GetPmtInternal(pmt, context, &currentByte);
}

PRVFUNC XSTATUS PMT_PARSER_GetPmtInternal (PMT_PARSER_PMT *pmt, PMT_PARSER_CONTEXT *context, XULONG* currentByte) {

	XDEBUG_DEFINE_FUNC(PMT_PARSER_GetPmtInternal)

	XSTATUS stat = X_OK;

	XUCHAR temp;
	XBOOL wasRead;
	XUCHAR byteArray[8];
	XULONG componentSectionLength = 0;
	XULONG prevCurrentByte = 0;

	stat = PARSER_GEN_ReadChar(&pmt->tableId,&(context->gen),currentByte,XNULL);
	XERR_OK_GOTO(stat);
	stat = IndexParserVerifyPMT(pmt->tableId == 0x02);
	XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadChar(&temp,&(context->gen),currentByte,&wasRead);
	XERR_OK_GOTO(stat);
	if (wasRead == XTRUE) {
		PARSER_GEN_ByteTokenizer(temp,byteArray,5,0x4C/*01001100*/);
		
		stat = IndexParserVerifyPMT(byteArray[0] == 0x01);
		XERR_OK_GOTO(stat);
		
		pmt->sectionSyntaxIndicator = byteArray[0] ? XTRUE : XFALSE;
		
		stat = IndexParserVerifyPMT(byteArray[1] == 0x00);
		XERR_OK_GOTO(stat);
		
		stat = IndexParserVerifyPMT(byteArray[3] == 0x00);
		XERR_OK_GOTO(stat);
		
		PARSER_GEN_PushByteToShort(&(pmt->sectionLength),byteArray[4]);
	}

	stat = PARSER_GEN_ReadShortPartial(&(pmt->sectionLength),&(context->gen),currentByte,1);
    XERR_OK_GOTO(stat);

	prevCurrentByte = *currentByte;

	stat = PARSER_GEN_ReadShort(&(pmt->programNumber),&(context->gen),currentByte);
    XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadChar(&temp,&(context->gen),currentByte,&wasRead);
	XERR_OK_GOTO(stat);
	if (wasRead == XTRUE) {
		PARSER_GEN_ByteTokenizer(temp,byteArray,3,0x3E/*00111110*/);
		pmt->versionNumber = byteArray[1];
		pmt->currentNextIndicator = byteArray[2] ? XTRUE : XFALSE;
	}
	
	stat = PARSER_GEN_ReadChar(&pmt->sectionNumber,&(context->gen),currentByte, &wasRead);
	XERR_OK_GOTO(stat);
	if (wasRead == XTRUE) {
		stat = IndexParserVerifyPMT(pmt->sectionNumber == 0x00);
		XERR_OK_GOTO(stat);
	}
	
	stat = PARSER_GEN_ReadChar(&pmt->lastSectionNumber,&(context->gen),currentByte, &wasRead);
	XERR_OK_GOTO(stat);
	if (wasRead == XTRUE) {
		stat = IndexParserVerifyPMT(pmt->lastSectionNumber == 0x00);
		XERR_OK_GOTO(stat);
	}

    stat = PARSER_GEN_ReadChar(&temp,&(context->gen),currentByte, &wasRead);
	XERR_OK_GOTO(stat);
	if (wasRead == XTRUE) {
		PARSER_GEN_ByteTokenizer(temp,byteArray,2,0x1F/*00011111*/);
		PARSER_GEN_PushByteToShort(&(pmt->pcrPid),byteArray[1]);
	}

	stat = PARSER_GEN_ReadShortPartial(&(pmt->pcrPid),&(context->gen),currentByte,1);
    XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadChar(&temp,&(context->gen),currentByte, &wasRead);
	XERR_OK_GOTO(stat);
	if (wasRead == XTRUE) {
		PARSER_GEN_ByteTokenizer(temp,byteArray,3,0x0C/*00001100*/);

		stat = IndexParserVerifyPMT(byteArray[1] == 0x00);
		XERR_OK_GOTO(stat);

		PARSER_GEN_PushByteToShort(&(pmt->programInfoLength),byteArray[2]);
	}

	stat = PARSER_GEN_ReadShortPartial(&(pmt->programInfoLength),&(context->gen),currentByte,1);
    XERR_OK_GOTO(stat);

	stat = PMT_PARSER_ReadDescriptorLoop(context,currentByte,pmt->programInfoLength,(pmt->descriptors),&pmt->descriptorCount);
    XERR_OK_GOTO(stat);

	componentSectionLength = (pmt->sectionLength) - (*currentByte - prevCurrentByte);
	componentSectionLength -= PMT_PARSER_POST_COMPONENTS_NUM_BYTES; /* this is for the CRC that is after the component section */

	stat = PMT_PARSER_ReadComponentLoop(context,currentByte,componentSectionLength  ,pmt->components,&pmt->ComponentCount);
	XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadLong(&(pmt->crc32),&(context->gen),currentByte);
	XERR_OK_GOTO(stat);
	
	XDEBUG_EXIT_POINT;
	return stat; 
}

PRVFUNC XSTATUS PMT_PARSER_ReadComponentLoop(PMT_PARSER_CONTEXT *context, XULONG* currentByte, XULONG remainingBytes, PMT_PARSER_COMPONENT *componentLoop, int *loopSize) {

	XDEBUG_DEFINE_FUNC(PMT_PARSER_ReadComponentLoop)

    XSTATUS stat = X_OK;

	*loopSize = 0;
	while (remainingBytes > 0) {
        stat = PMT_PARSER_ReadComponent(context,currentByte,(&(componentLoop[*loopSize])),&remainingBytes);
        XERR_OK_GOTO(stat);
		(*loopSize)++;
	}

	XDEBUG_EXIT_POINT;
	return stat; 
}

PRVFUNC XSTATUS PMT_PARSER_ReadComponent(PMT_PARSER_CONTEXT *context, XULONG* currentByte, PMT_PARSER_COMPONENT* component, XULONG *remainingBytes) {

	XDEBUG_DEFINE_FUNC(PMT_PARSER_ReadComponent)

    XSTATUS stat = X_OK;
	XBOOL wasRead = XFALSE;
	XUCHAR byteArray[8];
	XUCHAR temp;
	XULONG prevCurrentByte = *currentByte;

	stat = PARSER_GEN_ReadChar(&component->streamType,&(context->gen),currentByte,XNULL);
	XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadChar(&temp,&(context->gen),currentByte,&wasRead);
	XERR_OK_GOTO(stat);
	if (wasRead == XTRUE) {
		PARSER_GEN_ByteTokenizer(temp,byteArray,2,0x1F/*00011111*/);
		PARSER_GEN_PushByteToShort(&(component->elementryPid),byteArray[1]);
	}

	stat = PARSER_GEN_ReadShortPartial(&(component->elementryPid),&(context->gen),currentByte,1);
	XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadChar(&temp,&(context->gen),currentByte,&wasRead);
	XERR_OK_GOTO(stat);
	if (wasRead == XTRUE) {
		PARSER_GEN_ByteTokenizer(temp,byteArray,2,0x0F/*00001111*/);
		PARSER_GEN_PushByteToShort(&(component->esInfoLength),byteArray[1]);
	}

	stat = PARSER_GEN_ReadShortPartial(&(component->esInfoLength),&(context->gen),currentByte,1);
	XERR_OK_GOTO(stat);

	stat = PMT_PARSER_ReadDescriptorLoop(context,currentByte,component->esInfoLength,(component->descriptors),&component->descriptorCount);
    XERR_OK_GOTO(stat);
	
	(*remainingBytes) -= (*currentByte - prevCurrentByte);

    XDEBUG_EXIT_POINT;
	return stat; 
}

PRVFUNC XSTATUS PMT_PARSER_ReadDescriptorLoop(PMT_PARSER_CONTEXT *context, XULONG* currentByte, XULONG remainingBytes, PMT_PARSER_DESCRIPTOR* descriptorLoop, int *loopSize) {

    XDEBUG_DEFINE_FUNC(PMT_PARSER_ReadDescriptorLoop)

	XSTATUS stat = X_OK;

	*loopSize = 0;
	while (remainingBytes > 0) {
        stat = PMT_PARSER_ReadDescriptor(context,currentByte,(&(descriptorLoop[*loopSize])),&remainingBytes);
        XERR_OK_GOTO(stat);
		(*loopSize)++;
	}

	XDEBUG_EXIT_POINT;
	return stat; 
}

PRVFUNC XSTATUS PMT_PARSER_ReadDescriptor(PMT_PARSER_CONTEXT *context, XULONG* currentByte, PMT_PARSER_DESCRIPTOR* descriptor, XULONG *remainingBytes) {
	
	XDEBUG_DEFINE_FUNC(PMT_PARSER_ReadDescriptor)

	XSTATUS stat = X_OK;
	XULONG prevCurrentByte = *currentByte;

	stat = PARSER_GEN_ReadChar(&(descriptor->descriptorTag),&(context->gen),currentByte,XNULL);
	XERR_OK_GOTO(stat);
		
	stat = PARSER_GEN_ReadChar(&(descriptor->descriptorLength),&(context->gen),currentByte,XNULL);
	XERR_OK_GOTO(stat);
		
	switch (descriptor->descriptorTag) {
		case (E_PMT_PARSER_DESCRIPTOR_TAGS_CA):
			stat = PMT_PARSER_ReadDescriptorCa(context,currentByte,&(descriptor->payload.ca),descriptor->descriptorLength);
			XERR_OK_GOTO(stat);
			break;

		default:
			stat = PMT_PARSER_ReadDescriptorUnknown(context,currentByte,&(descriptor->payload.unknown),descriptor->descriptorLength);
			XERR_OK_GOTO(stat);
			break;
	}

	(*remainingBytes) -= (*currentByte - prevCurrentByte);

	XDEBUG_EXIT_POINT;
	return stat; 
}

PRVFUNC XSTATUS PMT_PARSER_ReadDescriptorUnknown(PMT_PARSER_CONTEXT *context, XULONG* currentByte, PMT_PARSER_UNKNOWN_DESCRIPTOR* unknownDescriptor, XULONG descriptorLength) {
	
	XDEBUG_DEFINE_FUNC(PMT_PARSER_ReadDescriptorUnknown)

	XSTATUS stat = X_OK;
	XULONG i;
	
	for (i=0; i<descriptorLength; i++) {
		stat = PARSER_GEN_ReadChar(&(unknownDescriptor->unknown[i]),&(context->gen),currentByte,XNULL);
		XERR_OK_GOTO(stat);
	}

	XDEBUG_EXIT_POINT;
	return stat; 
}

PRVFUNC XSTATUS PMT_PARSER_ReadDescriptorCa(PMT_PARSER_CONTEXT *context, XULONG* currentByte, PMT_PARSER_CA_DESCRIPTOR* caDescriptor, XULONG descriptorLength) {

	XDEBUG_DEFINE_FUNC(PMT_PARSER_ReadDescriptorCa)

	XSTATUS stat = X_OK;
	XUCHAR temp;
	XUCHAR byteArray[8];
	XBOOL wasRead = XFALSE;
	XULONG prevCurrentByte = *currentByte;
	XULONG privateDataLength = 0;
    XULONG i;

	stat = PARSER_GEN_ReadShort(&(caDescriptor->caSystemId),&(context->gen),currentByte);
    XERR_OK_GOTO(stat); 

	stat = PARSER_GEN_ReadChar(&temp,&(context->gen),currentByte,&wasRead);
	XERR_OK_GOTO(stat);

	if (wasRead == XTRUE) {
		PARSER_GEN_ByteTokenizer(temp,byteArray,2,0x1F/*00011111*/);
		PARSER_GEN_PushByteToShort(&(caDescriptor->caPid),byteArray[1]);
	}

	stat = PARSER_GEN_ReadShortPartial(&(caDescriptor->caPid),&(context->gen),currentByte,1);
	XERR_OK_GOTO(stat);

	privateDataLength = descriptorLength - (*currentByte - prevCurrentByte);
	for (i=0; i<privateDataLength; i++) {
		stat = PARSER_GEN_ReadChar(&(caDescriptor->privateDataByte[i]),&(context->gen),currentByte,XNULL);
		XERR_OK_GOTO(stat);
	}
	
	XDEBUG_EXIT_POINT;
	return stat; 
}

PRVFUNC XSTATUS IndexParserVerifyPMT(int condition) {

	XSTATUS stat = X_OK;
			
	if (!condition) {
		stat = XSTATUS_IP_IMPORT_BAD_FILE;
	}
	return stat;
}

