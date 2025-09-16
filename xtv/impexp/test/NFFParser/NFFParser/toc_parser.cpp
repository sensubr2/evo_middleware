#include "stdafx.h"

#include "index_converter_common.h"
#include "toc_parser.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_INDEX_PARSER_FILE_ID, "INDEX_CONVERTER");

PRVFUNC XSTATUS TOC_PARSER_GetHeaderInternal (TOC_PARSER_HEADER *header, TOC_PARSER_CONTEXT *context, XULONG* currentByte);
PRVFUNC XSTATUS TOC_PARSER_GetNextDescriptorInternal (TOC_PARSER_DESCRIPTOR *descriptor, TOC_PARSER_CONTEXT *context, XULONG* currentByte);

PUBFUNC XSTATUS TOC_PARSER_GetHeader (TOC_PARSER_HEADER *header, TOC_PARSER_CONTEXT *context)
{
	XDEBUG_DEFINE_FUNC_INFO("TOC_PARSER_GetHeader");

	XULONG currentByte = 0;

	return TOC_PARSER_GetHeaderInternal(header, context, &currentByte);
}

PUBFUNC XSTATUS TOC_PARSER_GetNextDescriptor (TOC_PARSER_DESCRIPTOR *descriptor, TOC_PARSER_CONTEXT *context)
{
	XDEBUG_DEFINE_FUNC_INFO("TOC_PARSER_GetNextDescriptor");

	XULONG currentByte = 0;
	
	return TOC_PARSER_GetNextDescriptorInternal (descriptor, context, &currentByte);
}

PRVFUNC XSTATUS TOC_PARSER_GetHeaderInternal (TOC_PARSER_HEADER *header, TOC_PARSER_CONTEXT *context, XULONG* currentByte)
{
	XDEBUG_DEFINE_FUNC_INFO("TOC_PARSER_GetHeaderInternal");

	XSTATUS stat = X_OK;
	int i = 0;

	stat = PARSER_GEN_ReadLong(&(header->MPEG_null),&(context->gen),currentByte);
	XERR_OK_GOTO(stat);
	
	for (i=0; i<TOC_PARSER_ID_STRING_LENGTH; i++) {
		stat = PARSER_GEN_ReadChar(&(header->id_string_char[i]),&(context->gen),currentByte,XNULL);
		XERR_OK_GOTO(stat);
	}
	XDEBUG_ASSERT(strcmp((char*)header->id_string_char, "NDS File Format") == 0);

	stat = PARSER_GEN_ReadChar(&(header->file_format_version),&(context->gen),currentByte,XNULL);
	XERR_OK_GOTO(stat);
	XDEBUG_ASSERT(header->file_format_version == 0x01);

	stat = PARSER_GEN_ReadShort(&(header->packet_size),&(context->gen),currentByte);
	XERR_OK_GOTO(stat);
	XDEBUG_ASSERT((header->packet_size == 188) || (header->packet_size == 130));

	stat = PARSER_GEN_ReadChar(&(header->toc_packets),&(context->gen),currentByte,XNULL);
	XERR_OK_GOTO(stat);
	XDEBUG_ASSERT(header->toc_packets == 0x01); /* this is the parser's constraint, not from NFF spec */

	stat = PARSER_GEN_ReadChar(&(header->object_type),&(context->gen),currentByte,XNULL);
	XERR_OK_GOTO(stat);
	XDEBUG_ASSERT(header->object_type == 0x00);

	stat = PARSER_GEN_ReadShort(&(header->object_id),&(context->gen),currentByte);
	XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadChar(&(header->object_format_version),&(context->gen),currentByte,XNULL);
	XERR_OK_GOTO(stat);
	XDEBUG_ASSERT(header->object_format_version == 0x01);

	stat = PARSER_GEN_ReadXI64(&(header->object_length), &(context->gen), currentByte);
	XERR_OK_GOTO(stat);

	stat = PARSER_GEN_ReadShort(&(header->descriptor_count),&(context->gen),currentByte);
	XERR_OK_GOTO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS TOC_PARSER_GetNextDescriptorInternal (TOC_PARSER_DESCRIPTOR *descriptor, TOC_PARSER_CONTEXT *context, XULONG* currentByte)
{
	XDEBUG_DEFINE_FUNC_INFO("TOC_PARSER_GetNextDescriptorInternal");

    XSTATUS stat = X_OK;
	int i;
	XUCHAR temp;
	XUCHAR byteArray[8];
	XBOOL wasRead;

	stat = PARSER_GEN_ReadShort(&(descriptor->descriptor_tag),&(context->gen),currentByte);
	XERR_OK_GOTO(stat);
	XDEBUG_ASSERT((descriptor->descriptor_tag == E_TOC_PARSER_DESCRIPTOR_TAG_ASSET) || (descriptor->descriptor_tag == E_TOC_PARSER_DESCRIPTOR_TAG_LOCAL_OBJECT));

	stat = PARSER_GEN_ReadShort(&(descriptor->length),&(context->gen),currentByte);
	XERR_OK_GOTO(stat);

	switch (descriptor->descriptor_tag) {
		case E_TOC_PARSER_DESCRIPTOR_TAG_ASSET:
			
			stat = PARSER_GEN_ReadChar(&temp,&(context->gen),currentByte,&wasRead);
			XERR_OK_GOTO(stat);
			if (wasRead == XTRUE) {
				PARSER_GEN_ByteTokenizer(temp, byteArray, 4, 0x5F/*01011111*/);
				descriptor->descriptor.asset.contiguous = (byteArray[0]) ? XTRUE : XFALSE;
				descriptor->descriptor.asset.external_objects = (byteArray[1]) ? XTRUE : XFALSE;
				descriptor->descriptor.asset.scrambled = (byteArray[2]) ? XTRUE : XFALSE;
				XDEBUG_ASSERT(byteArray[3] == 0x0);
			}

			stat = PARSER_GEN_ReadChar(&(descriptor->descriptor.asset.asset_id_length),&(context->gen),currentByte,XNULL);
			XERR_OK_GOTO(stat);

			for (i=0; i<descriptor->descriptor.asset.asset_id_length; i++) {
				stat = PARSER_GEN_ReadChar(&(descriptor->descriptor.asset.asset_id_byte[i]),&(context->gen),currentByte,XNULL);
				XERR_OK_GOTO(stat);
			}

			stat = PARSER_GEN_ReadLong(&(descriptor->descriptor.asset.descriptor_count),&(context->gen),currentByte);
			XERR_OK_GOTO(stat);

			break;

		case E_TOC_PARSER_DESCRIPTOR_TAG_LOCAL_OBJECT:
			
			stat = PARSER_GEN_ReadChar(&(descriptor->descriptor.local.object_type),&(context->gen),currentByte,XNULL);
			XERR_OK_GOTO(stat);

			stat = PARSER_GEN_ReadShort(&(descriptor->descriptor.local.object_id),&(context->gen),currentByte);
			XERR_OK_GOTO(stat);

			stat = PARSER_GEN_ReadXI64(&(descriptor->descriptor.local.object_ref),&(context->gen),currentByte);
			XERR_OK_GOTO(stat);

			stat = PARSER_GEN_ReadXI64(&(descriptor->descriptor.local.object_length),&(context->gen),currentByte);
			XERR_OK_GOTO(stat);

			break;

		default:
			XDEBUG_ASSERT_ZERO("unsupported descriptor");

	};

	XDEBUG_EXIT_POINT;
	return stat;
}