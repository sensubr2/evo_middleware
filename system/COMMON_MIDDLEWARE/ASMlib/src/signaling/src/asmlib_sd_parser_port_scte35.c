/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/
 
/** @addtogroup sd_parser_port_scte35 sd_parser_port_scte35
 * @{
 */
/** 
 * 
 * @file   sd_parser_port_scte35.c
 * @author Yehuda Adler
 * @date   Mon Apr 27 10:00:00 2009
 * 
 * @brief  Parser SCTE specific module
 */

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
/* system include files */							    
#include <string.h>

/* project include files */						    
#include "asmlib_sd_common.h"
#include "asmlib_sd.h"
#include "asmlib_sd_parser_port.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
#define SCTE_SPLICE_COMMAND_TYPE_SPLICE_NULL (0x00)
#define SCTE_SPLICE_COMMAND_TYPE_SPLICE_INSERT (0x05)
#define SCTE_SPLICE_COMMAND_TYPE_PRIVATE_COMMAND (0xFF)

/*****************************************************************************/
/** @name Private Functions                                                  */
/* @{                                                                        */
/*****************************************************************************/
static SYSTEM_STATUS SdParserGenByteTokenizer(
      uint8_t  source, 
      int     n, 
      uint8_t  splitPattern,
     uint8_t *p_tokens);

static SYSTEM_STATUS SdPraserPortMoveCurser(
      SD_PARSER *p_parser, 
      int        n);

static SYSTEM_STATUS SdParserPortParseUchar(
      SD_PARSER *p_parser, 
     uint8_t    *p_one_uchar);

static SYSTEM_STATUS SdParserPortParseUlong(
      SD_PARSER *p_parser, 
     uint32_t    *p_one_ulong);

static SYSTEM_STATUS SdParserPortParseUshort(
      SD_PARSER *p_parser, 
     uint16_t   *p_one_ushort);

ASM_DEFINE_LOGGING_ID


/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS SD_PARSER_PORT_Init()
{
    return ASM_COMMON_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS SD_PARSER_PORT_Term()
{
    return ASM_COMMON_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS SD_PARSER_PORT_ParseHeader(
      SD_PARSER     *p_parser,
     ASM_SESSION_EVENT_TYPE *p_real_data_type)
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    uint8_t oneChar;
    uint8_t protocolVersion;
    uint32_t oneUlong;
    uint16_t oneUshort;
    uint8_t charArray[8] = {0U};
    uint16_t spliceCommandLength = 0u;
    
	DIAG_DECLARE_FUNCTION("SD_PARSER_PORT_ParseHeader");

    *p_real_data_type = ASM_SESSION_EVENT_TYPE_UNDEF;
    
    /* table_id */
    stat = SdParserPortParseUchar(p_parser, &oneChar); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    ASM_ERR_CHECK_RAISE((oneChar == 0xFCu), stat, ASM_COMMON_STATUS_FAILURE);

    /* section_syntax, private_indicator , section length*/
    stat = SdParserPortParseUchar(p_parser, &oneChar); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
	
    stat = SdParserGenByteTokenizer(oneChar, 4, /* 01001111 */ 0x4Fu, charArray); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
	
    ASM_ERR_CHECK_RAISE((charArray[0] == 0u), stat, ASM_COMMON_STATUS_FAILURE);
    ASM_ERR_CHECK_RAISE((charArray[1] == 0u), stat, ASM_COMMON_STATUS_FAILURE);

    /* section length */
    p_parser->parser_header_info.total_info_length = charArray[3];
    p_parser->parser_header_info.total_info_length <<= 8;
    
    stat = SdParserPortParseUchar(p_parser, &oneChar); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

    p_parser->parser_header_info.total_info_length += oneChar;
	ASM_LOG_LOW_REPORT_1("total_info_len=%d",p_parser->parser_header_info.total_info_length);

    /* set header length hard coded 11 bytes */
    p_parser->parser_header_info.header_length = 11u;

    /* protocol version */
    stat = SdParserPortParseUchar(p_parser, &protocolVersion); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
	
    /* encripted packet, algo, pts_adjusment 33 bits */
    stat = SdParserPortParseUchar(p_parser, &oneChar); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    stat = SdParserGenByteTokenizer(oneChar, 3, /* 01111110 */ 0x7Eu, charArray);  
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

    /* encripted packet, effects CRC size */
    if (charArray[0] > 0x00u) 
    {
	ASM_LOG_ERROR_0("Encripted SCTE signaling not supported"); /* not ASSERT because want to support effect on size */
	p_parser->parser_header_info.crc_length = 8u;
    }
    else 
    {
	p_parser->parser_header_info.crc_length = 4u;
    }
	
    /* encryption algorithm */
    ASM_ERR_CHECK_RAISE((charArray[1] == 0x00u), stat, ASM_COMMON_STATUS_FAILURE);

    stat = SdParserPortParseUlong(p_parser, &oneUlong); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
	
    SD_XI64SetLong(&(p_parser->parser_header_info.header_pts), 
		(int32_t)charArray[2], 
		oneUlong);
	
    /* jump over cw_index */
    stat = SdPraserPortMoveCurser(p_parser, 2); 
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));

    /* splice command length */
    stat = SdParserPortParseUchar(p_parser, &oneChar); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
	
    stat = SdParserGenByteTokenizer(oneChar, 2, /* 00001111 */ 0x0Fu, charArray); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

    spliceCommandLength = charArray[1];
    spliceCommandLength = (uint16_t)(spliceCommandLength << 8);

    stat = SdParserPortParseUchar(p_parser, &oneChar); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    spliceCommandLength += oneChar;

	p_parser->parser_header_info.splice_command_length = spliceCommandLength;
	ASM_LOG_LOW_REPORT_1("spliceCommandLength=%d",spliceCommandLength);

    /* jump temorarly to get desriptor_loop_lengh */
    stat = SdPraserPortMoveCurser(p_parser, (int)spliceCommandLength); 
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
    stat = SdParserPortParseUshort(p_parser, &oneUshort); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    p_parser->parser_header_info.descriptors_loop_length = oneUshort;
    /* for the descriptor loop length itself (ushort) */
    p_parser->parser_header_info.descriptors_loop_length += 2u; 
	ASM_LOG_LOW_REPORT_1("descriptors_loop_length=%d",p_parser->parser_header_info.descriptors_loop_length);

    stat = SdPraserPortMoveCurser(p_parser, (-1)*(((int)spliceCommandLength+2))); 
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));

    /* splice_command_type */
    stat = SdParserPortParseUchar(p_parser, &oneChar); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    ASM_LOG_LOW_REPORT_1("splice_command_type=0x%x",oneChar);

    switch (oneChar) 
    {
	case SCTE_SPLICE_COMMAND_TYPE_SPLICE_NULL:
	    *p_real_data_type = ASM_SESSION_EVENT_TYPE_UNDEF;
		ASM_LOG_ERROR_0("SCTE_SPLICE_COMMAND_TYPE_SPLICE_NULL recieved from SFM!!!");
		ASM_ASSERT((int)oneChar!=SCTE_SPLICE_COMMAND_TYPE_SPLICE_NULL);
	    break;
		
	case SCTE_SPLICE_COMMAND_TYPE_SPLICE_INSERT:
	    *p_real_data_type = ASM_SESSION_EVENT_TYPE_SPLICE_EVENT;
	    break;
		
	case SCTE_SPLICE_COMMAND_TYPE_PRIVATE_COMMAND:
	    *p_real_data_type = ASM_SESSION_EVENT_TYPE_RULES_EVENT;
	    break;

	default: /* unknown command */
	    *p_real_data_type = ASM_SESSION_EVENT_TYPE_UNDEF;
	    ASM_LOG_ERROR_1("unknown SCTE command:%u", oneChar);
	    ASM_ERR_RAISE(stat, ASM_COMMON_STATUS_FAILURE);
    }

    /* if protocol version > 0 need to disregard this command */
    if (protocolVersion > 0u) 
    {
	*p_real_data_type = ASM_SESSION_EVENT_TYPE_UNDEF;
	ASM_LOG_WARNING_1("SCTE protocol changed:%u, disregarding command", 
		       protocolVersion);
    }

    p_parser->parser_header_info.is_valid = true;
	
ASM_EXIT_POINT
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS SD_PARSER_PORT_ParseSpliceEvent( SD_PARSER *p_parser)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    uint8_t oneChar;
    uint32_t oneUlong;
    uint16_t oneUshort;
    uint8_t charArray[8] = {0U};
    uint8_t descriptorLength;

	DIAG_DECLARE_FUNCTION("SD_PARSER_PORT_ParseSpliceEvent");
	
    ASM_ERR_CHECK_RAISE((p_parser->parser_header_info.is_valid == true),stat, ASM_COMMON_STATUS_FAILURE);
	
    /* id, set id in internal and external structure */
    stat = SdParserPortParseUlong(p_parser, &(p_parser->parser_splice_event_info.id)); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    p_parser->parser_splice_event_info.parsed_splice_event.splice_event_id = 
	p_parser->parser_splice_event_info.id;

    /* cancle indicator */
    stat = SdParserPortParseUchar(p_parser, &oneChar); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    stat = SdParserGenByteTokenizer(oneChar, 2, /* 01111111 */ 0x7Fu, charArray); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    ASM_ERR_CHECK_RAISE((charArray[0] == 0x00u), stat, ASM_COMMON_STATUS_FAILURE);

    /* out_of_network, program_splice_flag, duration_flag, splice_immediate_flag */
    stat = SdParserPortParseUchar(p_parser, &oneChar); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    stat = SdParserGenByteTokenizer(oneChar, 5, /* 01010000 */ 0x50u, charArray); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

    /* splice point type: according to out_of_network */
    p_parser->parser_splice_event_info.splice_point_types = E_ASMLIB_SD_POINT_INVALID;
    if (charArray[0] == 0x1u) 
    {
		p_parser->parser_splice_event_info.splice_point_types = (ASMLIB_SD_POINT_TYPE)((uint32_t)p_parser->parser_splice_event_info.splice_point_types | (uint32_t)E_ASMLIB_SD_POINT_OUT_POINT);
		p_parser->parser_splice_event_info.parsed_splice_event.point_type = E_ASMLIB_SD_POINT_OUT_POINT;
    } 
    else /* in point */
    { 
#ifdef ASMLIB_SD_SPLICE_IN_SCTE35_SUPPORTED
		p_parser->parser_splice_event_info.splice_point_types = (ASMLIB_SD_POINT_TYPE)((uint32_t)p_parser->parser_splice_event_info.splice_point_types | (uint32_t)E_ASMLIB_SD_POINT_IN_POINT);
		p_parser->parser_splice_event_info.parsed_splice_event.point_type = E_ASMLIB_SD_POINT_IN_POINT;
#else
		ASM_ERR_CHECK_RAISE((charArray[0] == 0x1u), stat, ASM_COMMON_STATUS_FAILURE);
#endif
    }
	
    /* program_splice_flag */
    /* Today, no program specific splicing. Assuming program splice flag TRUE */
    ASM_ERR_CHECK_RAISE((charArray[1] == 0x1u), stat, ASM_COMMON_STATUS_FAILURE);
    
    /* duration flag */
    p_parser->parser_splice_event_info.parsed_splice_event.duration_info.duration_flag = charArray[2] ? true : false;
    
    /* splice_immediate */
    ASM_ERR_CHECK_RAISE((charArray[3] == 0x0u), stat, ASM_COMMON_STATUS_FAILURE);
    
    /* splice time - Assuming program splice flag TRUE */
    stat = SdParserPortParseUchar(p_parser, &oneChar); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    stat = SdParserGenByteTokenizer(oneChar, 3, /* 01111110 */ 0x7Eu, charArray); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    
    /* time specified flag */
    ASM_ERR_CHECK_RAISE((charArray[0] == 0x1u), stat, ASM_COMMON_STATUS_FAILURE);

    /* pts_time */
    stat = SdParserPortParseUlong(p_parser, &oneUlong); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    SD_XI64SetLong(&(p_parser->parser_splice_event_info.parsed_splice_event.splice_point_pts), 
		(int32_t)charArray[2], 
		oneUlong);
	
    /* add to pts_time pts_adjustment from header */
    SD_PARSER_AddPts(&(p_parser->parser_splice_event_info.parsed_splice_event.splice_point_pts), 
		      &(p_parser->parser_splice_event_info.parsed_splice_event.splice_point_pts),
		      &(p_parser->parser_header_info.header_pts));
	ASM_LOG_LOW_REPORT_2("pts_adjustment:(%d;%u)", SD_XI64Hi(&(p_parser->parser_header_info.header_pts)), SD_XI64Low(&(p_parser->parser_header_info.header_pts)));           

    /* break_duration, if exists */
    if (p_parser->parser_splice_event_info.parsed_splice_event.duration_info.duration_flag == true) 
    {
	stat = SdParserPortParseUchar(p_parser, &oneChar); 
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
	stat = SdParserGenByteTokenizer(oneChar, 3, /* 01111110 */ 0x7Eu, charArray); 
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
	
	/* auto return */
	ASM_ERR_CHECK_RAISE((charArray[0] == 0x1u), stat, ASM_COMMON_STATUS_FAILURE);
	p_parser->parser_splice_event_info.parsed_splice_event.duration_info.auto_return = true;
	    
	/* set OUT/IN point and make sure this is an OUT point */
	ASM_ERR_CHECK_RAISE(((uint32_t)p_parser->parser_splice_event_info.splice_point_types & (uint32_t)E_ASMLIB_SD_POINT_OUT_POINT), stat, ASM_COMMON_STATUS_FAILURE);
	p_parser->parser_splice_event_info.splice_point_types = (ASMLIB_SD_POINT_TYPE)((uint32_t)p_parser->parser_splice_event_info.splice_point_types | (uint32_t)E_ASMLIB_SD_POINT_IN_POINT);
	    
	/* duration */
	stat = SdParserPortParseUlong(p_parser, &oneUlong); 
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
	SD_XI64SetLong(&(p_parser->parser_splice_event_info.parsed_splice_event.duration_info.duration), 
		    (int32_t)charArray[2], 
		    oneUlong);
    }

    /* jump over unique prog id, avail_num, evails_expected */
    stat = SdPraserPortMoveCurser(p_parser, 4); 
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
    /* Assume that there is an Avail ID descriptor for each "splice_insert" */
	
    /* loop length */
    stat = SdParserPortParseUshort(p_parser, &oneUshort); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    ASM_ERR_CHECK_RAISE((oneUshort > 0u), stat, ASM_COMMON_STATUS_FAILURE);

    /* serch for Avail Id descriptor in loop */
    while (oneUshort > 0u) 
    {
		/* splice descriptor tag */
		stat = SdParserPortParseUchar(p_parser, &oneChar); 
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		ASM_ERR_CHECK_RAISE((oneChar == 0x00u), stat, ASM_COMMON_STATUS_FAILURE);
		
		/* descriptor length */
		stat = SdParserPortParseUchar(p_parser, &descriptorLength); 
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		ASM_ERR_CHECK_RAISE((descriptorLength == 0x08u), stat, ASM_COMMON_STATUS_FAILURE);
		
		stat = SdParserPortParseUlong(p_parser, &oneUlong); 
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		if (oneUlong == 0x43554549u) 
		{ /* if found Avail Id */
			break;
		}
		oneUshort = (oneUshort - descriptorLength) - 2u; /* the 2 is for tag byte, and length byte */
    }

    /* make sure that we found an Avail Id */
    ASM_ERR_CHECK_RAISE((oneUshort > 0u), stat, ASM_COMMON_STATUS_FAILURE);

    /* parse the avail Id */
    stat = SdParserPortParseUlong(
	p_parser, 
	&(p_parser->parser_splice_event_info.parsed_splice_event.specific_id[0].id)); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    /* currently type is not supposed to be used */
    p_parser->parser_splice_event_info.parsed_splice_event.specific_id[0].type = 0x01u; 
    p_parser->parser_splice_event_info.parsed_splice_event.num_specific_ids = 1u;

    p_parser->parser_splice_event_info.is_valid = true;
	
ASM_EXIT_POINT
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS SD_PARSER_PORT_ParseRulesHeader( SD_PARSER *p_parser)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    uint8_t oneChar;
    uint32_t oneUlong;
	uint8_t charArray[8];

	uint32_t NDS_SCTEPrivateDataLength = 0u;
	uint32_t NDS_SCTEPrivateDataHeaderLength = 0u;
	uint8_t data_format;
	uint16_t data_length;
	uint32_t total_data_read=0u;
	uint32_t stream_descriptors_data_read=0u;

	const uint8_t* temp_p_rules_payload_start; /* to save start of payload when no parsing of rules is done */

	DIAG_DECLARE_FUNCTION("SD_PARSER_PORT_ParseRulesHeader");
	
	ASM_LOG_LOW_REPORT_0("Start.");

	p_parser->parser_rules_event_info.encoding_profile = ASMLIB_SD_ENCODING_PROFILE_ILLEGAL;

    /* SCTE private command */
    /* identifier */
    stat = SdParserPortParseUlong(p_parser, &oneUlong); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    ASM_ERR_CHECK_RAISE((oneUlong == 0x00000001u), stat, ASM_COMMON_STATUS_FAILURE);


	NDS_SCTEPrivateDataHeaderLength = 1u + 4u; /* splice_command_type + identifier */
	ASM_LOG_LOW_REPORT_2("splice_command_length=%d NDS_SCTEPrivDataHeadLen=%d", 
		p_parser->parser_header_info.splice_command_length,
		NDS_SCTEPrivateDataHeaderLength);
    
	ASM_ERR_CHECK_RAISE((NDS_SCTEPrivateDataHeaderLength <= p_parser->parser_header_info.splice_command_length), stat, ASM_COMMON_STATUS_FAILURE);
	NDS_SCTEPrivateDataLength = p_parser->parser_header_info.splice_command_length - NDS_SCTEPrivateDataHeaderLength;
	ASM_LOG_LOW_REPORT_1("NDS_SCTEPrivDataLength=%d",NDS_SCTEPrivateDataLength);

	
	temp_p_rules_payload_start = p_parser->p_cursor;


	/* NDS_SCTEPrivateData */
	while(total_data_read < NDS_SCTEPrivateDataLength)
	{
		/* data_format */
		stat = SdParserPortParseUchar(p_parser, &data_format); 
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

		/* 4 bits reserved, 4 bits for most significant bits of length */
		stat = SdParserPortParseUchar(p_parser, &oneChar); 
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		
		stat = SdParserGenByteTokenizer(oneChar, 2, /* 00001111 */ 0x0Fu, charArray); 
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		
		data_length = charArray[1];
		data_length = (uint16_t)(data_length << 8);
		
		stat = SdParserPortParseUchar(p_parser, &oneChar); 
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		data_length += oneChar;

		ASM_LOG_LOW_REPORT_2("data_format=0x%x data_length=%d",data_format,data_length);
		
		switch(data_format) 
		{
		case 0x00: /* direct rules */
			ASM_LOG_LOW_REPORT_1("Direct rules found. data_format=0x%x",data_format);
			ASM_ERR_CHECK_RAISE((data_format == 0x00u), stat, ASM_COMMON_STATUS_FAILURE);
			p_parser->parser_rules_event_info.rules_type = E_ASMLIB_SD_RULES_TYPE_DIRECT;
			/* Substitute_rules_Payload() */
			/* version */
			stat = SdParserPortParseUchar(p_parser, &oneChar); 
			ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
			p_parser->parser_rules_event_info.id.version = (uint32_t)oneChar;
			ASM_LOG_LOW_REPORT_1("version=%d",p_parser->parser_rules_event_info.id.version);
			
			/* avail id */
			stat = SdParserPortParseUlong(p_parser, 
				&p_parser->parser_rules_event_info.id.avail_id); 
			ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
			ASM_LOG_LOW_REPORT_1("avail_id=%d",p_parser->parser_rules_event_info.id.avail_id);

			p_parser->parser_rules_event_info.payload_length = 
				(uint32_t)(((uint32_t)data_length - 1u/*version*/)-4u/*avail_id*/);
			ASM_LOG_LOW_REPORT_1("payload_length=%d",
				p_parser->parser_rules_event_info.payload_length);

			/* set pointer to begining of rules payload */
			p_parser->parser_rules_event_info.p_rules_payload_start = p_parser->p_cursor;
			
			/* jump and jump back to make sure that our buffer has all the data */
			stat = SdPraserPortMoveCurser(p_parser, 
				(int)p_parser->parser_rules_event_info.payload_length); 
			ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat)); 
			
			p_parser->parser_rules_event_info.is_valid = true;

			break;
		case 0x01: /* stream descriptors */
			ASM_LOG_LOW_REPORT_1("Stream descriptors found. data_format=0x%x",data_format);
			stream_descriptors_data_read=0u;
			while (stream_descriptors_data_read < data_length) 
			{
				/* descriptor tag */
				stat = SdParserPortParseUchar(p_parser, &oneChar); 
				ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
				/* only encoding profile descriptor is currently supported */
				ASM_ERR_CHECK_RAISE((oneChar == 0x01u), stat, ASM_COMMON_STATUS_FAILURE);
				
				/* descriptor length */
				stat = SdParserPortParseUchar(p_parser, &oneChar); 
				ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
				ASM_ERR_CHECK_RAISE((oneChar == 4u), stat, ASM_COMMON_STATUS_FAILURE);
				stream_descriptors_data_read += oneChar;
				stream_descriptors_data_read += 2u; /* desc. tag and length */
				
				/* encoding profile */
				stat = SdParserPortParseUlong(p_parser, &(p_parser->parser_rules_event_info.encoding_profile)); 
				ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
				
				ASM_LOG_LOW_REPORT_1("Got encoding_profile=%ld",p_parser->parser_rules_event_info.encoding_profile);

			}

			break;
		case 0x02: /* campaign rules */
			ASM_LOG_LOW_REPORT_1("Campaign rules found. data_format=0x%x",data_format);
			ASM_ERR_CHECK_RAISE((data_format == 0x02u), stat, ASM_COMMON_STATUS_FAILURE);
			p_parser->parser_rules_event_info.rules_type = E_ASMLIB_SD_RULES_TYPE_CAMPAIGN;
			/* campaign_rules_Payload() */
			/* version */
			stat = SdParserPortParseUchar(p_parser, &oneChar); 
			ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
			p_parser->parser_rules_event_info.id.version = (uint32_t)oneChar;
			ASM_LOG_LOW_REPORT_1("version=%d",p_parser->parser_rules_event_info.id.version);
			
			/* avail id */
			stat = SdParserPortParseUlong(p_parser, 
				&p_parser->parser_rules_event_info.id.avail_id); 
			ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
			ASM_LOG_LOW_REPORT_1("avail_id=%d",p_parser->parser_rules_event_info.id.avail_id);

			p_parser->parser_rules_event_info.payload_length = 
				(((uint32_t)data_length - 1u/*version*/)-4u/*avail_id*/);
			ASM_LOG_LOW_REPORT_1("payload_length=%d",
				p_parser->parser_rules_event_info.payload_length);

			/* set pointer to begining of campaign rules payload */
			p_parser->parser_rules_event_info.p_rules_payload_start = p_parser->p_cursor;
			
			/* jump to the end of campaign rules payload */
			stat = SdPraserPortMoveCurser(p_parser, 
				(int)p_parser->parser_rules_event_info.payload_length); 
			ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat)); 
			
			p_parser->parser_rules_event_info.is_valid = true;

			ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
			break;
		default:
			ASM_LOG_ERROR_1( "Unknown data_format=0x%x",data_format);
			stat = SdPraserPortMoveCurser(p_parser, (int)data_length);
			ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
		}
		total_data_read +=data_length;
		total_data_read +=3u; /* data_format, reserved, length */
		ASM_LOG_LOW_REPORT_1("total_data_read=%d",total_data_read);
	}

		

	p_parser->parser_rules_event_info.payload_length = NDS_SCTEPrivateDataLength;
	p_parser->parser_rules_event_info.p_rules_payload_start = temp_p_rules_payload_start;
	ASM_LOG_LOW_REPORT_2("End. payload_length=%d p_rules_payload_start=%p",
		p_parser->parser_rules_event_info.payload_length,
		p_parser->parser_rules_event_info.p_rules_payload_start);

		
ASM_EXIT_POINT
    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS SD_PARSER_PORT_ParseRulesEvent(
      const SD_PARSER      *p_parser,
     ASMLIB_SD_RULES_EVENT *p_rules_event)
{    
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    
	DIAG_DECLARE_FUNCTION("SD_PARSER_PORT_ParseRulesEvent");

    ASM_ERR_CHECK_RAISE((p_parser->parser_rules_event_info.is_valid == true),stat, ASM_COMMON_STATUS_FAILURE);

	/* rules type */
	/*TBD - we need it? p_rules_event->rules_type = p_parser->parser_rules_event_info.rules_type;*/
	
    /* rules id */
    p_rules_event->rules_id = p_parser->parser_rules_event_info.id;
    
    /* rules length */
    p_rules_event->payload_length = p_parser->parser_rules_event_info.payload_length;

    /* copy the rules buffer */
    memcpy((void*)p_rules_event->rules_payload, 
	   (void*)p_parser->parser_rules_event_info.p_rules_payload_start, 
	   (size_t)p_rules_event->payload_length);

	/* encoding profile */
	/*TBD-we need it?p_rules_event->encoding_profile = p_parser->parser_rules_event_info.encoding_profile; */

ASM_EXIT_POINT
    return stat;
}

/*****************************************************************************/
/** @name Private Functions                                                  */
/* @{                                                                        */
/*****************************************************************************/

/** 
 * @brief Splits one byte into an array of up to [8] bytes. 
 * The devision is defined by the splitPattern
 * For example: Lets assume that the spec says that 1 bit is a flag, the next 6 are reserved, and the last 1 bit is the
 * first of a 33 bit variable. We want to split the byte to 1, 6, 1 bits. The input to the function would be:
 * source = 01010011 (the specific byte in the buffer)
 * n = 3 (the number of tokens)
 * splitPattern = 01111110 (0x7E). This indicates 1 bit, then 6 bits, then 1 bit.
 * For this specific source byte the result would be:
 * tokens[0] = 0,
 * tokens[1] = 101001
 * tokens[2] = 1
 * @pre 
 * 
 * @param source 
 * @param n 
 * @param splitPattern 
 * @param p_tokens 
 * 
 * @return 
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
static SYSTEM_STATUS SdParserGenByteTokenizer(
      uint8_t  source, 
      int     n, 
      uint8_t  splitPattern,
     uint8_t *p_tokens)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    uint8_t prevPattern = 0u;
    uint8_t currentPattern = 0u;
    uint8_t currentBit = 0u;
    int currentToken = 0;
    int i = 0;
    
	DIAG_DECLARE_FUNCTION("SdParserGenByteTokenizer");

    for (i=0; i<n; i++) 
    {
	p_tokens[i] = 0u;
    }

    ASM_ERR_CHECK_RAISE(((splitPattern & 0x80u) == 0u), stat, ASM_COMMON_STATUS_FAILURE);

    for (i=0; i<8; i++) 
    {
		currentPattern = (splitPattern & 0x80u);
		if (currentPattern != prevPattern) 
		{
		    currentToken++;
		}

	    ASM_ERR_CHECK_RAISE(currentToken <= 7, stat, ASM_COMMON_STATUS_FAILURE);

		currentBit = (source & 0x80u);
		p_tokens[currentToken] = (uint8_t)(p_tokens[currentToken] << 1);
		p_tokens[currentToken] |= ((currentBit) ? 1u : 0u);
		
		source = (uint8_t)(source << 1);
		prevPattern = currentPattern;
		splitPattern = (uint8_t)(splitPattern << 1);
    }

    ASM_ERR_CHECK_RAISE(((currentToken + 1) == n), stat, ASM_COMMON_STATUS_FAILURE);
	
ASM_EXIT_POINT
    return stat;
}

/** 
 * @brief move the parser forword or backwords (negitave n values) n bytes. 
 * The function will make sure that buffer boundries aren't passed.
 * @pre 
 * 
 * @param p_parser 
 * @param n 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
static SYSTEM_STATUS SdPraserPortMoveCurser(
     SD_PARSER *p_parser, 
     int n)
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    int bytesReadInt = (int)p_parser->bytes_read + n;
 
	DIAG_DECLARE_FUNCTION("SdPraserPortMoveCurser");

    ASM_ERR_CHECK_RAISE((bytesReadInt >= 0), stat, ASM_COMMON_STATUS_FAILURE);

    (p_parser->p_cursor) += n;
	p_parser->bytes_read = (uint32_t)bytesReadInt;
    
    ASM_ERR_CHECK_RAISE((p_parser->bytes_read <= p_parser->raw_buffer_length), stat, ASM_COMMON_STATUS_FAILURE);	
	
ASM_EXIT_POINT
    return stat;
}

/** 
 * @brief parses one byte from the buffer, 
 * including buffer boundries checks
 * @pre 
 * 
 * @param p_parser 
 * @param p_one_uchar 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
static SYSTEM_STATUS SdParserPortParseUchar(
     SD_PARSER *p_parser, 
     uint8_t *p_one_uchar)
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SdParserPortParseUchar");

    *p_one_uchar = *(p_parser->p_cursor);
    
    stat = SdPraserPortMoveCurser(p_parser, 1); 
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
    
ASM_EXIT_POINT
    return stat;
}

/** 
 * @brief parses 4 bytes from the buffer, into a long, 
 * in an big/little endian safe mode, including buffer boundries checks
 * @pre 
 * 
 * @param p_parser 
 * @param p_one_ulong 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
static SYSTEM_STATUS SdParserPortParseUlong(
     SD_PARSER *p_parser, 
     uint32_t *p_one_ulong)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    uint8_t oneChar;
    int i;
    
	DIAG_DECLARE_FUNCTION("SdParserPortParseUlong");

    *p_one_ulong = 0u;
    
    for (i=0; i<4; i++)
    {
	stat = SdParserPortParseUchar(p_parser, &oneChar); 
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
	*p_one_ulong <<= 8;
	*p_one_ulong += oneChar;
    }

ASM_EXIT_POINT
    return stat;
}


/** 
 * @brief parses 2 bytes from the buffer, into a short, 
 * in an big/little endian safe mode, including buffer boundries checks
 * @pre 
 * 
 * @param p_parser 
 * @param p_one_ushort 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
static SYSTEM_STATUS SdParserPortParseUshort(
     SD_PARSER *p_parser, 
     uint16_t *p_one_ushort)
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    uint8_t oneChar;
    int i;
 
	DIAG_DECLARE_FUNCTION("SdParserPortParseUshort");

    *p_one_ushort = 0u;
    
    for (i=0; i<2; i++)
    {
	stat = SdParserPortParseUchar(p_parser, &oneChar); 
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
	*p_one_ushort = (uint16_t)(*p_one_ushort << 8);
	*p_one_ushort += oneChar;
    }
    
ASM_EXIT_POINT
    return stat;
}

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/** @} end addtogroup sd_parser_scte35
 */

