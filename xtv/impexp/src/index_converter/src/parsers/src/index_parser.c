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
#include "index_parser.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, IMPEXP)

#define INDEX_PARSER_MAX_INDEX_SIZE (250)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS INDEX_PARSER_GetHeaderInternal (INDEX_PARSER_HEADER *header, INDEX_PARSER_CONTEXT *context, XULONG* currentByte);
PRVFUNC XSTATUS INDEX_PARSER_GetNextEventInternal (INDEX_PARSER_INDEX *index, INDEX_PARSER_CONTEXT *context, XULONG* currentByte);
PRVFUNC XSTATUS IndexParserVerifyNFF(int condition);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC XSTATUS INDEX_PARSER_GetHeader (INDEX_PARSER_HEADER *header, INDEX_PARSER_CONTEXT *context) {
	
	XDEBUG_DEFINE_FUNC(INDEX_PARSER_GetHeader)

	XSTATUS stat = X_OK;
	XULONG currentByte = 0;

	if ((context->state != INDEX_PARSER_STATE_START) && 
		(context->state != INDEX_PARSER_STATE_PARTIAL_HEADER)) {
            stat = E_INDEX_CONVERTER_ERROR_PARSER_WRONG_TRANS;
            XERR_OK_AB(stat);
	}	
		
	/* make sure that if there are partial bytes, the state is partial */
	XDEBUG_ASSERT(context->gen.partialNumBytes > 0 ? INDEX_PARSER_STATE_IS_PARTIAL(context->state) : 1);
	
	stat = INDEX_PARSER_GetHeaderInternal(header,context,&currentByte);
	XERR_OK_GOTO(stat);

	XDEBUG_EXIT_POINT;

	if (stat == X_OK) {
		context->state = INDEX_PARSER_STATE_INDEX_LOOP;
	} 
	else if (stat == E_INDEX_CONVERTER_ERROR_PARSER_OUT_OF_BUFF) {
		context->state = INDEX_PARSER_STATE_PARTIAL_HEADER;
	}

	return stat;
}

PRVFUNC XSTATUS INDEX_PARSER_GetHeaderInternal (INDEX_PARSER_HEADER *header, INDEX_PARSER_CONTEXT *context, XULONG* currentByte) {

	XDEBUG_DEFINE_FUNC(INDEX_PARSER_GetHeaderInternal)

	XSTATUS stat = X_OK;

	XUCHAR temp;
	XUCHAR byteArray[8];
	XBOOL wasRead;
	
	stat = PARSER_GEN_ReadChar(&(header->objectType),&(context->gen),currentByte,XNULL);
	XERR_OK_GOTO(stat);
	stat = IndexParserVerifyNFF(header->objectType == 0x03);
	XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadShort(&(header->objectId),&(context->gen),currentByte);
	XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadChar(&(header->objFormatVersion),&(context->gen),currentByte,XNULL);
	XERR_OK_GOTO(stat);
	stat = IndexParserVerifyNFF(header->objFormatVersion == 0x01);
	XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadXI64(&(header->objectLength),&(context->gen),currentByte);
	XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadChar(&(header->transportType),&(context->gen),currentByte,XNULL);
	XERR_OK_GOTO(stat);
	stat = IndexParserVerifyNFF(header->transportType == 0x01);
	XERR_OK_GOTO(stat);

    stat = PARSER_GEN_ReadShort(&(header->packetSize),&(context->gen),currentByte);
	XERR_OK_GOTO(stat);
	
	stat = PARSER_GEN_ReadLong(&(header->endTime),&(context->gen),currentByte);
	XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadLong(&(header->maximumBitRate),&(context->gen),currentByte);
	XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadChar(&temp,&(context->gen),currentByte,&wasRead);
	XERR_OK_GOTO(stat);
	if (wasRead == XTRUE) {
		PARSER_GEN_ByteTokenizer(temp, byteArray, 2, 0x7F/*01111111*/);
		header->pcrFlag = (byteArray[0]) ? XTRUE : XFALSE; 
	}
	
	stat = PARSER_GEN_ReadLong(&(header->eventUsageFlags),&(context->gen),currentByte);
	XERR_OK_GOTO(stat);

	if (header->pcrFlag == XTRUE) {

		stat = INDEX_PARSER_GetNextEventInternal(&(header->firstPcrIe),context,currentByte);
		XERR_OK_GOTO(stat);

		stat = INDEX_PARSER_GetNextEventInternal(&(header->lastPcrIe),context,currentByte);
		XERR_OK_GOTO(stat);
	}

	stat = PARSER_GEN_ReadLong(&(header->indexLoopCount),&(context->gen),currentByte);
	XERR_OK_GOTO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC void IP_GetNextEventInternal (INDEX_PARSER_INDEX *index, INDEX_PARSER_CONTEXT *context) {

	XDEBUG_DEFINE_FUNC(IP_GetNextEventInternal)

	int i;
	XUCHAR byteArray[8];
	XUCHAR temp;
	
	char *buff = context->gen.buff;
	XULONG offset = (context->gen.offset);

	PG_ReadChar(temp, buff, offset);
	index->ieType = (INDEX_PARSER_IE_TYPE)temp;
	PG_ReadLong((index->refHigh), buff, offset);
	PG_ReadLong((index->refLow), buff, offset);
	PG_ReadLong((index->ieTime), buff, offset);
	PG_ReadShort((index->iePid), buff, offset);
	PG_ReadShort((index->ieLength), buff, offset);
	
	switch (index->ieType) {
		case E_INDEX_PARSER_IE_TYPE_PMT:
			
			for (i=0; i<(index->ieLength); i++) {
				PG_ReadChar((index->iePayload.pmt.pmtDataByte[i]), buff, offset);
			}
			break;
		
		case E_INDEX_PARSER_IE_TYPE_PCR:
			offset += 6; /* skip PCR's */
			break;
		
		case E_INDEX_PARSER_IE_TYPE_VIDEO:
			
			PG_ReadChar((index->iePayload.video.type), buff, offset);

			PG_ReadChar(temp, buff, offset);
			PG_PushByteToLong(index->iePayload.video.frameLength, 0);
			PG_PushByteToLong(index->iePayload.video.frameLength, temp);
			PG_ReadLongPartial_2((index->iePayload.video.frameLength), buff, offset)
			
			break;
			
		case E_INDEX_PARSER_IE_TYPE_SP:

			PG_ReadChar((index->iePayload.sp.type), buff, offset);
            break;

		case E_INDEX_PARSER_IE_TYPE_XECM:

			PG_ReadChar((index->iePayload.xecm.xecmPolarity), buff, offset);
			PG_ReadShort((index->iePayload.xecm.xecmDataLength), buff, offset);
			
			for (i=0; i<(index->iePayload.xecm.xecmDataLength); i++) {
				PG_ReadChar((index->iePayload.xecm.xecmDataByte[i]), buff, offset);
			}
		
			break;

		case E_INDEX_PARSER_IE_TYPE_TIMECODE:
			PG_ReadChar(temp, buff, offset);
			PARSER_GEN_ByteTokenizer(temp, byteArray, 2, 0x7F/*01111111*/);
			index->iePayload.timecode.dropFrameFlag = (byteArray[0]) ? XTRUE : XFALSE; 
			PG_ReadChar((index->iePayload.timecode.timecodeHours), buff, offset);
			PG_ReadChar((index->iePayload.timecode.timecodeMinutes), buff, offset);
			PG_ReadChar((index->iePayload.timecode.timecodeSeconds), buff, offset);
			PG_ReadChar((index->iePayload.timecode.timecodePictures), buff, offset);


			break;

		default:
			/* unknown index type or type with out payload: read according to length */
			for (i=0; i<(index->ieLength); i++) {
				PG_ReadChar(temp, buff, offset);
			}
			break;
	}

    context->gen.offset = offset;
}


PUBFUNC XSTATUS INDEX_PARSER_GetNextEvent (INDEX_PARSER_INDEX *index, INDEX_PARSER_CONTEXT *context) {
	
	XDEBUG_DEFINE_FUNC(INDEX_PARSER_GetNextEvent)

	XSTATUS stat = X_OK;
	XULONG currentByte = 0;

	if ((context->state != INDEX_PARSER_STATE_INDEX_LOOP) && 
		(context->state != INDEX_PARSER_STATE_PARTIAL_INDEX)) {
            stat = E_INDEX_CONVERTER_ERROR_PARSER_WRONG_TRANS;
            XERR_OK_AB(stat);
	}	

	/* make sure that if there are partial bytes, the state is partial */
	XDEBUG_ASSERT(context->gen.partialNumBytes > 0 ? INDEX_PARSER_STATE_IS_PARTIAL(context->state) : 1);

	if ((context->gen.offset < INDEX_PARSER_MAX_INDEX_SIZE) || (context->gen.offset + INDEX_PARSER_MAX_INDEX_SIZE > context->gen.buffSize))
	{
	stat = INDEX_PARSER_GetNextEventInternal(index,context,&currentByte);
		XERR_OK_GO(stat);
	}
	else
	{
		IP_GetNextEventInternal(index, context);	
	}

	XDEBUG_EXIT_POINT;

	if (stat == X_OK) {
		context->state = INDEX_PARSER_STATE_INDEX_LOOP;
	} 
	else if (stat == E_INDEX_CONVERTER_ERROR_PARSER_OUT_OF_BUFF) {
		context->state = INDEX_PARSER_STATE_PARTIAL_INDEX;
	}

	return stat;
}

PRVFUNC XSTATUS INDEX_PARSER_GetNextEventInternal (INDEX_PARSER_INDEX *index, INDEX_PARSER_CONTEXT *context, XULONG* currentByte) {

	XDEBUG_DEFINE_FUNC(INDEX_PARSER_GetNextEventInternal)

	XSTATUS stat = X_OK;

	int i;
	XUCHAR temp;
	XUCHAR byteArray[8];
	XBOOL wasRead;

	stat = PARSER_GEN_ReadChar(&temp,&(context->gen),currentByte,&wasRead);
	XERR_OK_GOTO(stat); 
	if (wasRead == XTRUE) {
		index->ieType = (INDEX_PARSER_IE_TYPE)temp;
	}

	stat = PARSER_GEN_ReadLong(&(index->refHigh),&(context->gen),currentByte);
    XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadLong(&(index->refLow),&(context->gen),currentByte);
	XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadLong(&(index->ieTime),&(context->gen),currentByte);
    XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadShort(&(index->iePid),&(context->gen),currentByte);
    XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadShort(&(index->ieLength),&(context->gen),currentByte);
    XERR_OK_GOTO(stat);

	switch (index->ieType) {
		case E_INDEX_PARSER_IE_TYPE_PMT:
			
			for (i=0; i<(index->ieLength); i++) {
				stat = PARSER_GEN_ReadChar(&(index->iePayload.pmt.pmtDataByte[i]),&(context->gen),currentByte,XNULL);
				XERR_OK_GOTO(stat); 
			}
			break;
		
		case E_INDEX_PARSER_IE_TYPE_PCR:
			
			stat = PARSER_GEN_ReadChar(&temp,&(context->gen),currentByte,&wasRead);
			XERR_OK_GOTO(stat);
			if (wasRead == XTRUE) {
				PARSER_GEN_ByteTokenizer(temp, byteArray, 2, 0x7F/*01111111*/);
				index->iePayload.pcr.pcrDiscontinuity = (byteArray[0]) ? XTRUE : XFALSE; 
				PARSER_GEN_PushByteToXI64(&(index->iePayload.pcr.pcrValue),0x00);
				PARSER_GEN_PushByteToXI64(&(index->iePayload.pcr.pcrValue),0x00);
				PARSER_GEN_PushByteToXI64(&(index->iePayload.pcr.pcrValue),byteArray[1]);
			}

			stat = PARSER_GEN_ReadXI64Partial(&(index->iePayload.pcr.pcrValue),&(context->gen),currentByte,5);
            XERR_OK_GOTO(stat); 

			break;
		
		case E_INDEX_PARSER_IE_TYPE_VIDEO:
			
			stat = PARSER_GEN_ReadChar(&(index->iePayload.video.type),&(context->gen),currentByte,XNULL);
			XERR_OK_GOTO(stat);

			stat = PARSER_GEN_ReadChar(&temp,&(context->gen),currentByte,&wasRead);
			XERR_OK_GOTO(stat);

			if (wasRead == XTRUE) {
				PARSER_GEN_PushByteToLong(&(index->iePayload.video.frameLength),0x00);
				PARSER_GEN_PushByteToLong(&(index->iePayload.video.frameLength),temp);
			}

			stat = PARSER_GEN_ReadLongPartial(&(index->iePayload.video.frameLength),&(context->gen),currentByte,2);
            XERR_OK_GOTO(stat); 

			break;
			
		case E_INDEX_PARSER_IE_TYPE_SP:
            stat = PARSER_GEN_ReadChar(&(index->iePayload.sp.type),&(context->gen),currentByte,XNULL);
			XERR_OK_GOTO(stat); 
			break;

		case E_INDEX_PARSER_IE_TYPE_XECM:
			
			stat = PARSER_GEN_ReadChar(&(index->iePayload.xecm.xecmPolarity),&(context->gen),currentByte,XNULL);
            XERR_OK_GOTO(stat); 

			stat = PARSER_GEN_ReadShort(&(index->iePayload.xecm.xecmDataLength),&(context->gen),currentByte);
            XERR_OK_GOTO(stat); 

			for (i=0; i<(index->iePayload.xecm.xecmDataLength); i++) {
				stat = PARSER_GEN_ReadChar(&(index->iePayload.xecm.xecmDataByte[i]),&(context->gen),currentByte,XNULL);
				XERR_OK_GOTO(stat); 
			}
		
			break;

		case E_INDEX_PARSER_IE_TYPE_TIMECODE:
			
			stat = PARSER_GEN_ReadChar(&temp,&(context->gen),currentByte,&wasRead);
			XERR_OK_GOTO(stat);
			if (wasRead == XTRUE) {
				PARSER_GEN_ByteTokenizer(temp, byteArray, 2, 0x7F/*01111111*/);
				index->iePayload.timecode.dropFrameFlag = (byteArray[0]) ? XTRUE : XFALSE; 
			}

            stat = PARSER_GEN_ReadChar(&(index->iePayload.timecode.timecodeHours),&(context->gen),currentByte,XNULL);
            XERR_OK_GOTO(stat);
			
			stat = PARSER_GEN_ReadChar(&(index->iePayload.timecode.timecodeMinutes),&(context->gen),currentByte,XNULL);
            XERR_OK_GOTO(stat);

			stat = PARSER_GEN_ReadChar(&(index->iePayload.timecode.timecodeSeconds),&(context->gen),currentByte,XNULL);
            XERR_OK_GOTO(stat);

			stat = PARSER_GEN_ReadChar(&(index->iePayload.timecode.timecodePictures),&(context->gen),currentByte,XNULL);
            XERR_OK_GOTO(stat);

			break;

		default:
			/* unknown index type, or type with out payload: read according to length */
			for (i=0; i<(index->ieLength); i++) {
				stat = PARSER_GEN_ReadChar(&temp,&(context->gen),currentByte,XNULL);
				XERR_OK_GOTO(stat); 
			}
			break;
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC char* IPType2strType(INDEX_PARSER_IE_TYPE type)
{

XDEBUG_DEFINE_FUNC(IPType2strType)

	switch (type) {

		case E_INDEX_PARSER_IE_TYPE_TIMEMARKER: return "E_INDEX_PARSER_IE_TYPE_TIMEMARKER";
		case E_INDEX_PARSER_IE_TYPE_PMT: return "E_INDEX_PARSER_IE_TYPE_PMT";
		case E_INDEX_PARSER_IE_TYPE_XECM: return "E_INDEX_PARSER_IE_TYPE_XECM";
		case E_INDEX_PARSER_IE_TYPE_PCR: return "E_INDEX_PARSER_IE_TYPE_PCR";
		case E_INDEX_PARSER_IE_TYPE_TIMECODE: return "E_INDEX_PARSER_IE_TYPE_TIMECODE";
		case E_INDEX_PARSER_IE_TYPE_VIDEO: return "E_INDEX_PARSER_IE_TYPE_VIDEO";
		case E_INDEX_PARSER_IE_TYPE_SP: return "E_INDEX_PARSER_IE_TYPE_SP";
		
		default:
			XDEBUG_ERROR_1(0u, "unknown type:%d", type);
			XDEBUG_ASSERT_ZERO("INDEX_PARSER_IE_TYPE unknown");
			break;
	}
	return "unknown";
}

PRVFUNC XSTATUS IndexParserVerifyNFF(int condition) {

	XSTATUS stat = X_OK;
	
	if (!condition) {
		stat = XSTATUS_IP_IMPORT_BAD_FILE;
	}
	return stat;
}

