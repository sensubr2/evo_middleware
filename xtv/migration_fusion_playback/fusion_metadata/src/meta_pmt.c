/******************************************************************************
 *
 * meta_pdl_proj.c -- Project specific PDL implementation file
 *
 * This file contains the source code that implements project specific
 * functionality for PDL.
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#include <string.h>

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_pmt.c"
#endif

#include "meta_pmt.h"
#include "meta_utl.h"
#include "meta_mw.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_PMT_FILE_ID, "META_PMT");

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

static META_STATUS indexParserVerifyPMT(XBOOL bCondition);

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

void MetaPmtInit	(void)
{
	return;
}

/*===========================================================================*/
META_STATUS MetaPdlPmtParsePmt (char* pmtBuff, XULONG buffSize, PMT_PARSED_PMT *parsedPmt)
{
	META_DEBUG_DEFINE_FUNC("MetaPdlPmtParsePmt");

	META_STATUS  status;
	XULONG		 currentByte = 0U;
	PARSER_GEN_CONTEXT parserContext;

    META_PRINT_DEBUG_0( "MetaPdlPmtParsePmt called");

    parserContext.buff = pmtBuff;
	parserContext.buffSize = buffSize;
	parserContext.offset = 0U;
	parserContext.partialNumBytes = 0U;

	status = getPmtInternal(&parserContext, &currentByte, parsedPmt);

	return (status);
}


/*<<<<<<<<<<<<<<<<< local (static) functions implementation >>>>>>>>>>>>>>>>>*/

static META_STATUS getPmtInternal (PARSER_GEN_CONTEXT *context, XULONG* currentByte, PMT_PARSED_PMT *pmt)
{
	META_DEBUG_DEFINE_FUNC("getPmtInternal");
	META_STATUS status;

	XUCHAR temp;
	XBOOL wasRead;
	XUCHAR byteArray[8];
	XULONG	componentSectionLength = 0U;
	XULONG	prevCurrentByte = 0U;

	memset(byteArray, 0, sizeof(XUCHAR)*8U);

	status = PARSER_GEN_ReadChar(&pmt->tableId,context,currentByte,XNULL);
	if (status == META_SUCCESS)
	{
		status = indexParserVerifyPMT((XBOOL)(pmt->tableId == 0x02U));
	}
	if (status == META_SUCCESS)
	{
		/* the variable temp wasn't initialized, but it's right */
		/*lint -save -e644 */
		status = PARSER_GEN_ReadChar(&temp,context,currentByte,&wasRead);
		/*lint +e644 */
	}
	/* the variable wasRead was initialized */
	/*lint -save -e644 */
	if ((status == META_SUCCESS) && (wasRead == XTRUE))
	/*lint +e644 */
	{
		/* the variable temp was initialized */
		/*lint -save -e644 */
		PARSER_GEN_ByteTokenizer(temp,byteArray,5,0x4CU/*01001100*/);
		/*lint +e644 */

		status = indexParserVerifyPMT((XBOOL)(byteArray[0] == 0x01U));
	}
	if (status == META_SUCCESS)
	{
		pmt->sectionSyntaxIndicator = byteArray[0] ? XTRUE : XFALSE;

		status = indexParserVerifyPMT((XBOOL)(byteArray[1] == 0x00U));
	}
	if (status == META_SUCCESS)
	{
		status = indexParserVerifyPMT((XBOOL)(byteArray[3] == 0x00U));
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
		PARSER_GEN_ByteTokenizer(temp,byteArray,3,0x3EU/*00111110*/);
		pmt->versionNumber = byteArray[1];
		pmt->currentNextIndicator = byteArray[2] ? XTRUE : XFALSE;

		status = PARSER_GEN_ReadChar(&pmt->sectionNumber,context,currentByte, &wasRead);
	}
	if ((status == META_SUCCESS) && (wasRead == XTRUE))
	{
		status = indexParserVerifyPMT((XBOOL)(pmt->sectionNumber == 0x00U));
	}
	if (status == META_SUCCESS)
	{
		status = PARSER_GEN_ReadChar(&pmt->lastSectionNumber,context,currentByte, &wasRead);
	}
	if ((status == META_SUCCESS) && (wasRead == XTRUE))
	{
		status = indexParserVerifyPMT((XBOOL)(pmt->lastSectionNumber == 0x00U));
	}
	if (status == META_SUCCESS)
	{
		status = PARSER_GEN_ReadChar(&temp,context,currentByte, &wasRead);
	}
	if ((status == META_SUCCESS) && (wasRead == XTRUE))
	{
		PARSER_GEN_ByteTokenizer(temp,byteArray,2,0x1FU/*00011111*/);
		PARSER_GEN_PushByteToShort(&(pmt->pcrPid),byteArray[1]);

		status = PARSER_GEN_ReadShortPartial(&(pmt->pcrPid),context,currentByte,1);
	}
	if (status == META_SUCCESS)
	{
		status = PARSER_GEN_ReadChar(&temp,context,currentByte, &wasRead);
	}
	if ((status == META_SUCCESS) && (wasRead == XTRUE))
	{
		PARSER_GEN_ByteTokenizer(temp,byteArray,3,0x0CU/*00001100*/);

		status = indexParserVerifyPMT((XBOOL)(byteArray[1] == 0x00));
	}
	if (status == META_SUCCESS)
	{
		PARSER_GEN_PushByteToShort(&(pmt->programInfoLength),byteArray[2]);

		status = PARSER_GEN_ReadShortPartial(&(pmt->programInfoLength),context,currentByte,1);
	}
	if (status == META_SUCCESS)
	{
		status = readDescriptorLoop(context,currentByte,(XULONG)(pmt->programInfoLength),(pmt->descriptors),&pmt->descriptorCount);
	}

	if (status == META_SUCCESS)
	{
		if (pmt->descriptorCount > 0)
		{
			META_PRINT_DEBUG_0  ("getPmtInternal: there is CA descriptor in PMT level");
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
	while ((remainingBytes > 0U) && (status == META_SUCCESS))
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
	META_DEBUG_DEFINE_FUNC("readComponent");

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
		/* the variable temp was initialized */
		/*lint -save -e644 */
		PARSER_GEN_ByteTokenizer(temp,byteArray,2,0x1FU/*00011111*/);
		/*lint +e644 */
		PARSER_GEN_PushByteToShort(&(component->elementryPid),byteArray[1]);

		status = PARSER_GEN_ReadShortPartial(&(component->elementryPid),context,currentByte,1);
	}
	if (status == META_SUCCESS)
	{
		status = PARSER_GEN_ReadChar(&temp, context, currentByte, &wasRead);
	}
	if ((status == META_SUCCESS) && (wasRead == XTRUE))
	{
		PARSER_GEN_ByteTokenizer(temp,byteArray,2,0x0FU/*00001111*/);
		PARSER_GEN_PushByteToShort(&(component->esInfoLength),byteArray[1]);

		status = PARSER_GEN_ReadShortPartial(&(component->esInfoLength),context,currentByte,1);
	}
	if (status == META_SUCCESS)
	{
		status = readDescriptorLoop(context,
									currentByte,
			                        (XULONG)(component->esInfoLength),
									component->descriptors,
									&component->descriptorCount);
	}

	if (status == META_SUCCESS)
	{
		if (component->descriptorCount > 0)
		{
			META_PRINT_DEBUG_0  ("readComponent: there is CA descriptor in the component level");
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
	META_STATUS status;

	status = META_SUCCESS;
	*loopSize = 0;
	while ((remainingBytes > 0U) && (status == META_SUCCESS))
	{
        status = readDescriptor(context,currentByte,(&(descriptorLoop[*loopSize])),&remainingBytes);
		(*loopSize)++;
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
				status = readDescriptorCa(context,currentByte,&(descriptor->payload.ca),(XULONG)(descriptor->descriptorLength));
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

static META_STATUS skipDescriptorUnusedData(PARSER_GEN_CONTEXT *context,
											XULONG* currentByte,
											XULONG descriptorLength)
{
	META_DEBUG_DEFINE_FUNC("skipDescriptorUnusedData");

	META_STATUS status;
	XULONG i;

	status = META_SUCCESS;

	if(descriptorLength > PMT_PARSER_MAX_DESCRIPTOR_DATA)
	{
		status = META_FAILURE;
		META_PRINT_ERROR_2("skipDescriptorUnusedData: descriptorLength(=%lu) > max "
					  "descriptor length(=%d)",
					  descriptorLength,
					  PMT_PARSER_MAX_DESCRIPTOR_DATA);
	}

	for (i=0U; ((i < descriptorLength) && (status == META_SUCCESS)); i++)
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
	XULONG privateDataLength = 0U;

	status = PARSER_GEN_ReadShort(&(caDescriptor->caSystemId),context,currentByte);
	if (status == META_SUCCESS)
	{
		status = PARSER_GEN_ReadChar(&temp, context,currentByte,&wasRead);
	}
	if ((status == META_SUCCESS) && (wasRead == XTRUE))
	{
		/* the variable temp was initialized */
		/*lint -save -e644 */
		PARSER_GEN_ByteTokenizer(temp,byteArray,2,0x1FU/*00011111*/);
		/*lint +e644 */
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

static META_STATUS indexParserVerifyPMT(XBOOL bCondition) {

	META_STATUS status;

	status = META_SUCCESS;

	if (bCondition == XFALSE)
	{
		status = META_FAIL_INTERNAL;
	}
	return(status);
}

static void PARSER_GEN_ByteTokenizer(XUCHAR source, XUCHAR *tokens, int n, XUCHAR splitPattern)
{
	META_DEBUG_DEFINE_FUNC("PARSER_GEN_ByteTokenizer");

	XUCHAR prevPattern = 0U;
	XUCHAR currentPattern = 0U;
	XUCHAR currentBit = 0U;
	int currentToken = 0;
	int i = 0;

	for (i=0; (i<n) && (i<8); i++) {
		tokens[i] = 0U;
	}

	if ((splitPattern & (XUCHAR)(0x80)) != 0U)
	{
		META_PRINT_ERROR_1( "splitPattern %d & 0x80) != 0!", splitPattern);
	}

	for (i=0; i<8; i++) {
		currentPattern = (XUCHAR)(splitPattern & (XUCHAR)(0x80));
		if (currentPattern != prevPattern) {
			currentToken++;
		}

		if (currentToken >= 8){
			META_PRINT_ERROR_0("tokens Array out of bounds");
		}
		else
		{
			currentBit = (XUCHAR)(source & (XUCHAR)(0x80U));
			tokens[currentToken] = (XUCHAR)(tokens[currentToken] << 1);
			tokens[currentToken] |= ((currentBit) ? 1U : 0U);

			source = (XUCHAR)(source << 1);
			prevPattern = currentPattern;
			splitPattern = (XUCHAR)(splitPattern << 1);
		}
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
			*target = (XUCHAR)(context->buff[context->offset]);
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
	int i;
	META_STATUS status;
	XUCHAR temp;
	XBOOL wasRead;

	wasRead = XFALSE;
	status = META_SUCCESS;
	temp = 0U;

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

	META_STATUS status = META_SUCCESS;
	XUCHAR temp = 0U;
	XBOOL wasRead = XFALSE;
	int i;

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
	(*target) = (XUSHORT)(*target << 8);
	(*target) |= byte;
}

