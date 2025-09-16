/******************************************************************************
 *
 * meta_pmt.c -- Project specific PDL implementation file
 *
 * This file contains the source code that implements project specific 
 * functionality for PDL.
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_pmt.c"
#endif

#include "meta_pmt.h"
#include "meta_utl.h"
#include "meta_mw.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct _PARSER_GEN_CONTEXT {
	char* buff;
	XULONG buffSize;
	XULONG offset;
	XULONG partialNumBytes;
} PARSER_GEN_CONTEXT;


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
#endif



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*<<<<<<<<<<<<<<<<<<<< local (static) functions prototypes >>>>>>>>>>>>>>>>>>*/

static META_STATUS getPmtInternal (	PARSER_GEN_CONTEXT *context, 
								   XULONG* currentByte, 
									PMT_PARSED_PMT *pmt);

static META_STATUS readComponentLoop(PARSER_GEN_CONTEXT *context,
									 XULONG* currentByte,
									 XULONG remainingBytes, 
									 PMT_PARSER_COMPONENT *componentLoop, 
									 int *loopSize);

static META_STATUS readComponent(PARSER_GEN_CONTEXT *context,
								 XULONG* currentByte,
								 PMT_PARSER_COMPONENT* component,
								 XULONG *remainingBytes);

static META_STATUS readDescriptorLoop(PARSER_GEN_CONTEXT *context,
									  XULONG* currentByte, 
									  XULONG remainingBytes, 
									  PMT_PARSER_DESCRIPTOR *descriptorLoop,
									  int *loopSize);

static META_STATUS readDescriptor(PARSER_GEN_CONTEXT *context,
								  XULONG* currentByte,
								  PMT_PARSER_DESCRIPTOR* descriptor, 
								  XULONG *remainingBytes);

static META_STATUS readDescriptorCa(PARSER_GEN_CONTEXT *context, 
									XULONG* currentByte,
									PMT_PARSER_CA_DESCRIPTOR* caDescriptor, 
									XULONG descriptorLength);

static META_STATUS skipDescriptorUnusedData(PARSER_GEN_CONTEXT	*context,
										 XULONG* currentByte,
										 XULONG descriptorLength);

static META_STATUS indexParserVerifyPMT(int condition);

static void PARSER_GEN_ByteTokenizer(XUCHAR source, XUCHAR *tokens, int n, XUCHAR splitPattern);

static META_STATUS PARSER_GEN_ReadChar (XUCHAR* target, PARSER_GEN_CONTEXT *context, XULONG* currentByte, XBOOL* wasRead);

static META_STATUS PARSER_GEN_ReadLongPartial (XULONG* target, PARSER_GEN_CONTEXT *context,
											  XULONG* currentByte, int howManyBytes);

static META_STATUS PARSER_GEN_ReadShortPartial (XUSHORT* target, PARSER_GEN_CONTEXT *context,
											  XULONG* currentByte, int howManyBytes);

static META_STATUS PARSER_GEN_ReadLong (XULONG* target, PARSER_GEN_CONTEXT *context, XULONG* currentByte);

static META_STATUS PARSER_GEN_ReadShort (XUSHORT* target,
										PARSER_GEN_CONTEXT *context, 
										XULONG* currentByte);

static void PARSER_GEN_PushByteToLong (XULONG* target, XUCHAR byte);

static void PARSER_GEN_PushByteToShort (XUSHORT* target, XUCHAR byte);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*<<<<<<<<<<<<<<<<<<<< MDI Logic interface implementation >>>>>>>>>>>>>>>>>>>*/

/*===========================================================================*/

META_STATUS MetaPdlPmtParsePmt (char* pmtBuff, XULONG buffSize, PMT_PARSED_PMT *parsedPmt)
{
	META_STATUS			status;
	XULONG				currentByte = 0;
	PARSER_GEN_CONTEXT	parserContext;

    META_PRINT_0 (moduleDebug, "MetaPdlPmtParsePmt called");

	parserContext.buff = pmtBuff;
	parserContext.buffSize = buffSize;
	parserContext.offset = 0;
	parserContext.partialNumBytes = 0;

	status = getPmtInternal(&parserContext, &currentByte, parsedPmt);

	return (status);
}


/*<<<<<<<<<<<<<<<<< local (static) functions implementation >>>>>>>>>>>>>>>>>*/

static META_STATUS getPmtInternal (PARSER_GEN_CONTEXT *context, XULONG* currentByte, PMT_PARSED_PMT *pmt)
{

	META_STATUS status;

	XUCHAR temp;
	XBOOL wasRead;
	XUCHAR byteArray[8];
	XULONG componentSectionLength = 0;
	XULONG prevCurrentByte = 0;

	status = PARSER_GEN_ReadChar(&pmt->tableId,context,currentByte,XNULL);
    if (status == META_SUCCESS)
	{
		status = indexParserVerifyPMT(pmt->tableId == 0x02);
	}
	if (status == META_SUCCESS)
	{
		status = PARSER_GEN_ReadChar(&temp,context,currentByte,&wasRead);
	}
	if ((status == META_SUCCESS) && (wasRead == XTRUE))
	{
		PARSER_GEN_ByteTokenizer(temp,byteArray,5,0x4C/*01001100*/);
		
		status = indexParserVerifyPMT(byteArray[0] == 0x01);
	}
	if (status == META_SUCCESS)
	{
		pmt->sectionSyntaxIndicator = byteArray[0] ? XTRUE : XFALSE;
		
		status = indexParserVerifyPMT(byteArray[1] == 0x00);
	}
	if (status == META_SUCCESS)
	{
		status = indexParserVerifyPMT(byteArray[3] == 0x00);
	}
	if (status == META_SUCCESS)
	{	
		PARSER_GEN_PushByteToShort(&(pmt->sectionLength),byteArray[4]);
	}
	if (status == META_SUCCESS)
	{
		status = PARSER_GEN_ReadShortPartial(&(pmt->sectionLength),context,currentByte,1);
	}
	if (status == META_SUCCESS)
	{
		prevCurrentByte = *currentByte;

		status = PARSER_GEN_ReadShort(&(pmt->programNumber),context,currentByte);
	}
    if (status == META_SUCCESS)
	{
		status = PARSER_GEN_ReadChar(&temp,context,currentByte,&wasRead);
	}
	if ((status == META_SUCCESS) && (wasRead == XTRUE))
	{
		PARSER_GEN_ByteTokenizer(temp,byteArray,3,0x3E/*00111110*/);
		pmt->versionNumber = byteArray[1];
		pmt->currentNextIndicator = byteArray[2] ? XTRUE : XFALSE;
		
		status = PARSER_GEN_ReadChar(&pmt->sectionNumber,context,currentByte, &wasRead);
	}
	if ((status == META_SUCCESS) && (wasRead == XTRUE))
	{
		status = indexParserVerifyPMT(pmt->sectionNumber == 0x00);
	}
    if (status == META_SUCCESS)
	{
		status = PARSER_GEN_ReadChar(&pmt->lastSectionNumber,context,currentByte, &wasRead);
	}
	if ((status == META_SUCCESS) && (wasRead == XTRUE))
	{
		status = indexParserVerifyPMT(pmt->lastSectionNumber == 0x00);
	}
    if (status == META_SUCCESS)
	{
		status = PARSER_GEN_ReadChar(&temp,context,currentByte, &wasRead);
	}
	if ((status == META_SUCCESS) && (wasRead == XTRUE))
	{
		PARSER_GEN_ByteTokenizer(temp,byteArray,2,0x1F/*00011111*/);
		PARSER_GEN_PushByteToShort(&(pmt->pcrPid),byteArray[1]);

		status = PARSER_GEN_ReadShortPartial(&(pmt->pcrPid),context,currentByte,1);
	}
    if (status == META_SUCCESS)
	{
		status = PARSER_GEN_ReadChar(&temp,context,currentByte, &wasRead);
	}
	if ((status == META_SUCCESS) && (wasRead == XTRUE))
	{
		PARSER_GEN_ByteTokenizer(temp,byteArray,3,0x0C/*00001100*/);

		status = indexParserVerifyPMT(byteArray[1] == 0x00);
	}
    if (status == META_SUCCESS)
	{
		PARSER_GEN_PushByteToShort(&(pmt->programInfoLength),byteArray[2]);

		status = PARSER_GEN_ReadShortPartial(&(pmt->programInfoLength),context,currentByte,1);
	}
    if (status == META_SUCCESS)
	{
		status = readDescriptorLoop(context,currentByte,pmt->programInfoLength,(pmt->descriptors),&pmt->descriptorCount);
	}

    if (status == META_SUCCESS)
	{
		if (pmt->descriptorCount > 0)
		{
			META_PRINT_0  (moduleDebug, "getPmtInternal: there is CA descriptor in PMT level");
		}

		componentSectionLength = (pmt->sectionLength) - (*currentByte - prevCurrentByte);
		componentSectionLength -= PMT_PARSER_POST_COMPONENTS_NUM_BYTES; /* this is for the CRC that is after the component section */

		status = readComponentLoop(context,currentByte,componentSectionLength  ,pmt->components,&pmt->ComponentCount);
	}
    if (status == META_SUCCESS)
	{
		status = PARSER_GEN_ReadLong(&(pmt->crc32),context,currentByte);
	}
	
	return status; 
}

static META_STATUS readComponentLoop(PARSER_GEN_CONTEXT *context,
												XULONG* currentByte, 
												XULONG remainingBytes, 
												PMT_PARSER_COMPONENT *componentLoop, 
												int *loopSize) 
{
    META_STATUS status;

	status = META_SUCCESS;

	*loopSize = 0;
	while ((remainingBytes > 0) && (status == META_SUCCESS)) 
	{
        status = readComponent(context,currentByte,(&(componentLoop[*loopSize])),&remainingBytes);
		(*loopSize)++;
	}

	return(status); 
}

static META_STATUS readComponent(PARSER_GEN_CONTEXT *context,
											XULONG* currentByte,
											PMT_PARSER_COMPONENT* component, 
											XULONG *remainingBytes) 
{
    META_STATUS status;
	XBOOL wasRead = XFALSE;
	XUCHAR byteArray[8];
	XUCHAR temp;
	XULONG prevCurrentByte = *currentByte;

	status = PARSER_GEN_ReadChar(&component->streamType,context,currentByte,XNULL);

	if (status == META_SUCCESS)
	{
		status = PARSER_GEN_ReadChar(&temp,context,currentByte,&wasRead);
	}
	if ((status == META_SUCCESS) && (wasRead == XTRUE))
	{
		PARSER_GEN_ByteTokenizer(temp,byteArray,2,0x1F/*00011111*/);
		PARSER_GEN_PushByteToShort(&(component->elementryPid),byteArray[1]);

		status = PARSER_GEN_ReadShortPartial(&(component->elementryPid),context,currentByte,1);
	}
	if (status == META_SUCCESS)
	{
		status = PARSER_GEN_ReadChar(&temp, context, currentByte, &wasRead);
	}
	if ((status == META_SUCCESS) && (wasRead == XTRUE))
	{
		PARSER_GEN_ByteTokenizer(temp,byteArray,2,0x0F/*00001111*/);
		PARSER_GEN_PushByteToShort(&(component->esInfoLength),byteArray[1]);
	
		status = PARSER_GEN_ReadShortPartial(&(component->esInfoLength),context,currentByte,1);
	}
	if (status == META_SUCCESS)
	{
		status = readDescriptorLoop(context,currentByte,
			                                 component->esInfoLength,
											 (component->descriptors),
											 &component->descriptorCount);
	}

	if (status == META_SUCCESS)
	{
		if (component->descriptorCount > 0)
		{
			META_PRINT_0  (moduleDebug, "readComponent: there is CA descriptor in the component level");
		}
		(*remainingBytes) -= (*currentByte - prevCurrentByte);
	}

	return(status); 
}

static META_STATUS readDescriptorLoop(PARSER_GEN_CONTEXT *context,
												 XULONG* currentByte, 
												 XULONG remainingBytes,
												 PMT_PARSER_DESCRIPTOR* descriptorLoop,
												 int *loopSize) 
{
	META_STATUS				status;
	PMT_PARSER_DESCRIPTOR	descriptor;
	XBOOL					bCaDescAlreadyFound;

	status				= META_SUCCESS;
	bCaDescAlreadyFound = XFALSE;

	*loopSize = 0;
	while ((remainingBytes > 0) && (status == META_SUCCESS))
	{
        status = readDescriptor(context,
								currentByte,
								&descriptor,
								&remainingBytes);
		
		/* 
		  We only store CA descriptors, other descriptors have no effect 
		  We expect only one CA descriptor.
		  We keep reading descriptors in order to advance currentByte.
		*/
		if (   (status == META_SUCCESS)
			&& (descriptor.descriptorTag == (XUCHAR)E_PMT_PARSER_DESCRIPTOR_TAGS_CA)
			&& (bCaDescAlreadyFound == XFALSE)
		   )
		{
			META_PRINT_2  (moduleDebug, 
						   "readDescriptorLoop: descriptor tag %d length %d",
						   descriptor.descriptorTag,
						   descriptor.descriptorLength);

			descriptorLoop[*loopSize] = descriptor;

			bCaDescAlreadyFound = XTRUE;
			(*loopSize)++;
		}
	}

	return(status); 
}

static META_STATUS readDescriptor(PARSER_GEN_CONTEXT *context, 
											XULONG* currentByte,
											PMT_PARSER_DESCRIPTOR* descriptor, 
											XULONG *remainingBytes)
{
	
	META_STATUS status;
	XULONG prevCurrentByte = *currentByte;

	status = PARSER_GEN_ReadChar(&(descriptor->descriptorTag),context,currentByte,XNULL);
    if (status == META_SUCCESS)
	{
		status = PARSER_GEN_ReadChar(&(descriptor->descriptorLength),context,currentByte,XNULL);
	}

	if (status == META_SUCCESS)
	{
		switch (descriptor->descriptorTag) {
			case (E_PMT_PARSER_DESCRIPTOR_TAGS_CA):
				status = readDescriptorCa(context,currentByte,&(descriptor->payload.ca),descriptor->descriptorLength);
				break;

			default:
				/* skip the entire descriptor payload, since it not needed	*/
				status = skipDescriptorUnusedData(context,currentByte,descriptor->descriptorLength);
				break;
		}
	}

	if (status == META_SUCCESS)
	{
		(*remainingBytes) -= (*currentByte - prevCurrentByte);
	}

	return(status); 
}

static META_STATUS skipDescriptorUnusedData(PARSER_GEN_CONTEXT	*context,
													XULONG* currentByte,
													XULONG descriptorLength) 
{
	META_STATUS status;
	XULONG i;
	
	status = META_SUCCESS;
	
	if(descriptorLength > PMT_PARSER_MAX_DESCRIPTOR_DATA)
	{
		status = META_FAILURE;
		META_PRINT_2 (META_MESSAGE_ERROR, 
					  "skipDescriptorUnusedData: descriptorLength(=%d) > max "
					  "descriptor length(=%d)", 
					  descriptorLength,
					  PMT_PARSER_MAX_DESCRIPTOR_DATA);
	}
	
	for (i=0; ((i < descriptorLength) && (status == META_SUCCESS)); i++) 
	{
		/* 1st param is XNULL since no need to save the data just advance the pointers	*/
		status = PARSER_GEN_ReadChar(XNULL,context,currentByte,XNULL);
	}

	return(status); 
}

static META_STATUS readDescriptorCa(PARSER_GEN_CONTEXT *context, 
											   XULONG* currentByte,
											   PMT_PARSER_CA_DESCRIPTOR* caDescriptor, 
											   XULONG descriptorLength) 
{


	META_STATUS status;
	XUCHAR temp;
	XUCHAR byteArray[8];
	XBOOL wasRead = XFALSE;
	XULONG prevCurrentByte = *currentByte;
	XULONG privateDataLength = 0;

	status = PARSER_GEN_ReadShort(&(caDescriptor->caSystemId),context,currentByte);
	if (status == META_SUCCESS)
	{
		status = PARSER_GEN_ReadChar(&temp, context,currentByte,&wasRead);
	}
	if ((status == META_SUCCESS) && (wasRead == XTRUE))
	{
		PARSER_GEN_ByteTokenizer(temp,byteArray,2,0x1F/*00011111*/);
		PARSER_GEN_PushByteToShort(&(caDescriptor->caPid),byteArray[1]);

		status = PARSER_GEN_ReadShortPartial(&(caDescriptor->caPid),context,currentByte,1);
	}

	if (status == META_SUCCESS)
	{
		privateDataLength = descriptorLength - (*currentByte - prevCurrentByte);
		/*	Skip the descriptor's payload since it is NOT needed.
			We only use the caPid information	*/
		status = skipDescriptorUnusedData(context,currentByte,privateDataLength);
	}
	
	return(status); 
}

static META_STATUS indexParserVerifyPMT(int condition) {

	META_STATUS status;

	status = META_SUCCESS;
			
	if (!condition) 
	{
		status = META_FAIL_INTERNAL;
	}
	return(status); 
}

static void PARSER_GEN_ByteTokenizer(XUCHAR source, XUCHAR *tokens, int n, XUCHAR splitPattern) 
{
	XUCHAR prevPattern = 0;
	XUCHAR currentPattern = 0;
	XUCHAR currentBit = 0;
	int currentToken = 0;
	int i = 0;

	for (i=0; i<n; i++) {
		tokens[i] = 0;
	}

	if ((splitPattern & 0x80) != 0)
	{
		META_PRINT_1 (META_MESSAGE_ERROR, 
					  "splitPattern %d & 0x80) != 0!", 
					  splitPattern);
	}

	for (i=0; i<8; i++) {
		currentPattern = (splitPattern & 0x80);
		if (currentPattern != prevPattern) {
			currentToken++;
		}

		currentBit = (source & 0x80);
		tokens[currentToken] <<= 1;
		tokens[currentToken] |= ((currentBit) ? 1 : 0);

		source <<= 1;
		prevPattern = currentPattern;
		splitPattern <<= 1;
	}

}

static META_STATUS PARSER_GEN_ReadChar (XUCHAR* target, PARSER_GEN_CONTEXT *context, XULONG* currentByte, XBOOL* wasRead)
{

	META_STATUS status;
	
	status = META_SUCCESS;
	
	if (wasRead != XNULL) {
		*wasRead = XFALSE;
	}

	if (*currentByte < context->partialNumBytes) 
	{
		(*currentByte)++;
	} 
	else if (context->offset >= context->buffSize) 
	{
		context->partialNumBytes = *currentByte;
		status = META_FAIL_INTERNAL;
	}
	else 
	{
		if (target != XNULL)
		{
			*target = context->buff[context->offset];
		}
		(context->offset)++;
		(*currentByte)++;
		if (wasRead != XNULL) 
		{
			*wasRead = XTRUE;
		}
	}

	return(status); 
}

static META_STATUS PARSER_GEN_ReadLongPartial (XULONG* target, PARSER_GEN_CONTEXT *context,
											  XULONG* currentByte, int howManyBytes)
{

	META_STATUS status;
	XUCHAR temp = 0;
	XBOOL wasRead = XFALSE;
	int i;

	status = META_SUCCESS;

	for (i=0; (i<howManyBytes) && (status == META_SUCCESS); i++) {
		status = PARSER_GEN_ReadChar(&temp,context,currentByte,&wasRead);
		if ((status == META_SUCCESS) && (wasRead == XTRUE))
		{
			PARSER_GEN_PushByteToLong (target, temp);
		}
	}

	return(status); 
}


static META_STATUS PARSER_GEN_ReadShortPartial (XUSHORT* target, PARSER_GEN_CONTEXT *context,
											  XULONG* currentByte, int howManyBytes) 
{
	
	META_STATUS status;
	XUCHAR temp = 0;
	XBOOL wasRead = XFALSE;
	int i;

	status = META_SUCCESS;

	for (i=0; i<howManyBytes; i++) {
		status = PARSER_GEN_ReadChar(&temp,context,currentByte,&wasRead);
		if ((status == META_SUCCESS) && (wasRead == XTRUE))
		{
			PARSER_GEN_PushByteToShort(target, temp);
		}
	}

	return(status); 
}

static META_STATUS PARSER_GEN_ReadLong (XULONG* target, PARSER_GEN_CONTEXT *context, XULONG* currentByte) 
{
	return PARSER_GEN_ReadLongPartial(target, context, currentByte, 4);
}


static META_STATUS PARSER_GEN_ReadShort (XUSHORT* target,
										PARSER_GEN_CONTEXT *context, 
										XULONG* currentByte) 
{
	return(PARSER_GEN_ReadShortPartial(target,context,currentByte,2));
}

static void PARSER_GEN_PushByteToLong (XULONG* target, XUCHAR byte) 
{
	(*target) <<= 8;
	(*target) |= byte;
}

static void PARSER_GEN_PushByteToShort (XUSHORT* target, XUCHAR byte)
{
	(*target) <<= 8;
	(*target) |= byte;
}

