/*****************************************************************************
*  Copyright (c) 2020  : Synamedia
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DVB-SI: SKEVT-B Table Parsing
*  File Name           :  skevtb_parsing.c
*  Author              :  Prashanth Rajashekar
*  Originated          :  06/01/2020
*
*  Description         :  SKEVT-B Table Parsing
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*****************************************************************************/

/* ANSI includes */
#include <string.h>
#include <time.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "nds/xstd.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apidbm.h"

#include "apirtc.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "database.h"
#include "eitsc.h"
#include "crcommon.h"
#include "rtc.h"
#include "crtimes.h"
#include "enqutils.h"
#include "xt_t048.h"
#include "sienq.h"
#include "si_nq.h"
#include "dvb.h"
#include "coredbg.h"
#include "eitevent.h"

/* Intramodule  includes */
#include "skevtb_parsing.h"
#include "systemtime.h"
#include "system_common.h"
#include "saevtb_sqlite.h"

#ifdef ENABLE_DIAG_BDL_PROBE
#include "diag_bdl_probe.h"
#endif /*ENABLE_DIAG_BDL_PROBE*/

/*******************************************************************************************/
/*                                      Static Functions                                                                                               */
/*******************************************************************************************/
SERVICE_REF *f_service_ref = NULL;
static uint16_t f_num_bdl_services = 0;

static void SKEVT_ParseSectionHeader(uint8_t         *section,
                                       uint16_t              *bits_processed,
                                       SKEVT_SECTION_HEADER *header);
static STATUS SKEVT_ExtractEventInfo(uint8_t            *section,
                                           uint16_t                 *bits_processed,
                                           SKEVT_EVENT_INFO *skevt_info);
static void SKEVT_ParseBdlDescriptor(uint8_t  *p_section,
                                uint16_t                     *p_bits_processed,
                                SKEVT_BDL_DESCRIPTOR           *bdl_descriptor);
static void SKEVT_ParseIdentifierDescriptor(uint8_t                *p_section,
                                       uint16_t                     *p_bits_processed,
                                       uint16_t                     end_of_descriptor,
                                       SKEVT_IDENTIFIER_DESCRIPTOR    *p_identifier_desc);
static void SKEVT_XSITimeToClockCalTime(uint16_t  date_mjd,
                                       uint16_t   time_xsi,
                                       SYSTEMTIME_CLOCK_CALENDAR *p_converted_date_time);
static void SKEVT_ParseSkyBasicEventDescriptor(uint8_t *section, uint16_t *bits_processed,
                uint16_t end_of_descriptor, SKY_BASIC_EVENT_DESCRIPTOR *sky_basic_event_descriptor);

static void populateTransportStreamIDandNetworkID(USHORT service_id,
                           uint16_t *transport_stream_id, uint16_t *original_network_id);
/*******************************************************************************************/

/********************************************************************************************
 *
 *  Function Name : SKEVT_ParseSectionHeader
 *  Description   : Parsing SKEVT section header
 *
 *  Parameters    :  [IN] Section
 *                          [IN/OUT] bits_processed
 *                          [OUT] header
 *  Changes       :
 *  Returns       :
 *
 ********************************************************************************************/  
static void SKEVT_ParseSectionHeader(uint8_t         *section,
                                       uint16_t              *bits_processed,
                                       SKEVT_SECTION_HEADER *header)
{
    *bits_processed = 0U;

    header->table_id = RetrieveByteFromSection(section, bits_processed);
    *bits_processed += (BITS_SECTION_SYNTAX_IND + BITS_RESERVED_1 + BITS_RESERVED_2);
    header->section_length      = RetrieveThreeNibblesFromSection(section, bits_processed);
    header->end_of_section      = (uint16_t)((((header->section_length) - LEN_CRC) + LEN_SEC_START) * BITS_IN_BYTE);
    header->table_id_extention  = RetrieveShortFromSection(section, bits_processed);
    *bits_processed += BITS_RESERVED_2;
    header->version_number      = RetrieveByteBitsFromSection(section, bits_processed, 5U);
    header->current_next        = RetrieveByteBitsFromSection(section, bits_processed, 1U);
    header->section_number      = RetrieveByteFromSection(section, bits_processed);
    header->last_section_number = RetrieveByteFromSection(section, bits_processed);
    header->table_id_extention2 = RetrieveShortFromSection(section, bits_processed);

    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseSectionHeader", "table_id = 0x%x", header->table_id));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseSectionHeader", "version_number = %d", header->version_number));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseSectionHeader", "section_number = %d", header->section_number));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseSectionHeader", "last_section_number = %d", header->last_section_number));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseSectionHeader", "table_id_extention = 0x%x", header->table_id_extention));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseSectionHeader", "table_id_extention2 (skevt_event_start_date) = %u", header->table_id_extention2));

#ifdef ENABLE_DIAG_BDL_PROBE
    DIAG_LOG_BDL_PROBE_SKEVT_SECTION_INFO(header->version_number,header->section_number,header->section_length,header->last_section_number,header->table_id,header->table_id_extention,header->table_id_extention2);
#endif /*ENABLE_DIAG_BDL_PROBE*/
}

/********************************************************************************************
 *
 *  Function Name : SKEVT_ParseBdlDescriptor
 *  Description   : Extracts event information from the current event in the event loop of the SKEVT section.
 *
 *  Parameters    :  [IN] section
 *                          [IN/OUT] bits_processed                  
 *                          [OUT] skevt_info     
 *  Changes       :
 *  Returns       : OK if successful.
 *                      ERROR if the end of the section was reached unexpectedly.
 ********************************************************************************************/
static STATUS SKEVT_ExtractEventInfo(uint8_t            *section,
                                           uint16_t                 *bits_processed,
                                           SKEVT_EVENT_INFO *skevt_info)
{
    STATUS status = OK;
    uint16_t   section_length_offset = (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_1 + BITS_RESERVED_2);

     /* Check that bits_processed is not passed the end of the section */
    if((*bits_processed / BITS_IN_BYTE) < ((RetrieveThreeNibblesFromSection(section, &section_length_offset) + TABLE_ID_EXTENSION_1_OFFSET) - LEN_CRC))
    {
        skevt_info->event_id        = RetrieveShortFromSection(section, bits_processed);
        skevt_info->skevt_a_flags   = RetrieveByteBitsFromSection(section, bits_processed, 1U);
        skevt_info->ca_related_flag = RetrieveByteBitsFromSection(section, bits_processed, 1U);
        *bits_processed += BITS_RESERVED_2;
        skevt_info->descriptor_loop_length = RetrieveThreeNibblesFromSection(section, bits_processed);
    }
    else
    {
        SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ExtractEventInfo", "ERROR"));
        status = ERROR;
    }

    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ExtractEventInfo", "event_id = 0x%x", skevt_info->event_id));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ExtractEventInfo", "skevt_a_flags = %d", skevt_info->skevt_a_flags));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ExtractEventInfo", "ca_related_flag = %d", skevt_info->ca_related_flag));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ExtractEventInfo", "descriptor_loop_length = %d", skevt_info->descriptor_loop_length));

    return (status);
}

/********************************************************************************************
 *
 *  Function Name : SKEVT_ParseBdlDescriptor
 *  Description   : Parsing SKEVT-B BDL Descriptor
 *
 *  Parameters    :  [IN] p_section
 *                          [IN/OUT] p_bits_processed                  
 *                          [OUT] bdl_descriptor    
 *  Changes       :
 *  Returns       :
 *
 ********************************************************************************************/
static void SKEVT_ParseBdlDescriptor(uint8_t  *p_section,
                                uint16_t                     *p_bits_processed,
                                SKEVT_BDL_DESCRIPTOR           *bdl_descriptor)
{
    bdl_descriptor->last_tx_date_mjd = RetrieveShortFromSection(p_section, p_bits_processed);
    bdl_descriptor->file_size_msb = RetrieveLongFromSection(p_section, p_bits_processed); 
    bdl_descriptor->file_size_lsb = RetrieveLongFromSection(p_section, p_bits_processed);
    bdl_descriptor->asset_type = RetrieveByteFromSection(p_section, p_bits_processed);
    bdl_descriptor->asset_expiration_date_mjd = RetrieveLongFromSection(p_section, p_bits_processed);

    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseBdlDescriptor", "last_tx_date_mjd = 0x%x", ConvertExpiryDateToXTime(bdl_descriptor->last_tx_date_mjd)));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseBdlDescriptor", "msb = 0x%x, lsb = 0x%x, file_size = 0x%08x%08x", bdl_descriptor->file_size_msb, bdl_descriptor->file_size_lsb, 
		                                                                                                                                                         bdl_descriptor->file_size_msb, bdl_descriptor->file_size_lsb));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseBdlDescriptor", "asset_type = %d", bdl_descriptor->asset_type));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseBdlDescriptor", "asset_expiration_date_mjd = 0x%x", ConvertExpiryDateToXTime(bdl_descriptor->asset_expiration_date_mjd)));
}

/********************************************************************************************
 *
 *  Function Name : SKEVT_ParseIdentifierDescriptor
 *  Description   : Parsing SKEVT-B Content Identifier / CRID Descriptor
 *
 *  Parameters    :  [IN] p_section
 *                          [IN/OUT] p_bits_processed
 *                          [IN] end_of_descriptor
 *                          [OUT] p_bdl_info    
 *  Changes       :
 *  Returns       :
 *
 ********************************************************************************************/
static void SKEVT_ParseIdentifierDescriptor(uint8_t                *p_section,
                                       uint16_t                     *p_bits_processed,
                                       uint16_t                     end_of_descriptor,
                                       SKEVT_IDENTIFIER_DESCRIPTOR    *p_identifier_desc)
{
    uint8_t                     id_length_minus_1;
    uint8_t                     reserved_length;

    p_identifier_desc->num_identifiers = 0u;

    while (*p_bits_processed < end_of_descriptor)
    {
        p_identifier_desc->identifier[p_identifier_desc->num_identifiers].identifier = RetrieveByteBitsFromSection(p_section, p_bits_processed, 3U);
        id_length_minus_1  = RetrieveByteBitsFromSection(p_section, p_bits_processed, 2U);
        reserved_length    = RetrieveByteBitsFromSection(p_section, p_bits_processed, 3U);
        p_identifier_desc->identifier[p_identifier_desc->num_identifiers].expiration_date_mjd = RetrieveShortFromSection(p_section, p_bits_processed);
        p_identifier_desc->identifier[p_identifier_desc->num_identifiers].id = RetrieveLongBitsFromSection(p_section, p_bits_processed, (uint8_t) (BITS_IN_BYTE * (id_length_minus_1 + 1U)));
        *p_bits_processed += (uint16_t) ((uint32_t) reserved_length << BITS_TO_BYTES);

        SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseIdentifierDescriptor", "identifier[%d].identifier = 0x%x", p_identifier_desc->num_identifiers, p_identifier_desc->identifier[p_identifier_desc->num_identifiers].identifier));
        SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseIdentifierDescriptor", "id_length_minus_1 = 0x%x", id_length_minus_1));
        SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseIdentifierDescriptor", "identifier[%d].expiration_date_mjd = 0x%x", p_identifier_desc->num_identifiers, ConvertExpiryDateToXTime(p_identifier_desc->identifier[p_identifier_desc->num_identifiers].expiration_date_mjd)));
        SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseIdentifierDescriptor", "identifier[%d].id = 0x%x", p_identifier_desc->num_identifiers, p_identifier_desc->identifier[p_identifier_desc->num_identifiers].id));

        p_identifier_desc->num_identifiers++;

        if (p_identifier_desc->num_identifiers >= SKEVT_IDENTIFIER_NUM_IDENTIFIERS)
        {
            break;
        }
    }
}

static void SKEVT_XSITimeToClockCalTime(uint16_t  date_mjd,
                                       uint16_t   time_xsi,
                                       SYSTEMTIME_CLOCK_CALENDAR *p_converted_date_time)
{
    uint32_t       vl_time_i;
    /* xsi encoded time is stored as 2 seconds increments from midnight */
    const uint16_t MAX_TODAY_VALUE = (SYSTEMTIME_SECS_IN_DAY / 2u) - 1u;

    /* is time for today or yesterday */
    if (time_xsi <= MAX_TODAY_VALUE)
    {
         /* today */
        vl_time_i                    = ((uint32_t)time_xsi * 2u);
        p_converted_date_time->hour    = (uint8_t)((vl_time_i - (vl_time_i % SYSTEMTIME_SECS_IN_HOUR)) / SYSTEMTIME_SECS_IN_HOUR);
        vl_time_i                   -= (uint32_t)(SYSTEMTIME_SECS_IN_HOUR * (uint32_t)p_converted_date_time->hour);
        p_converted_date_time->minute  = (uint8_t)((vl_time_i - (vl_time_i % SYSTEMTIME_SECS_IN_MIN)) / SYSTEMTIME_SECS_IN_MIN);
        vl_time_i                   -= (uint32_t)(SYSTEMTIME_SECS_IN_MIN * (uint32_t)p_converted_date_time->minute);
        p_converted_date_time->second  = (uint8_t)(vl_time_i);

        MjdToYMD(date_mjd,
            &p_converted_date_time->year,
            &p_converted_date_time->month,
            &p_converted_date_time->day);

	p_converted_date_time->month += 1;
	p_converted_date_time->year += 1900u;
		
    }
    else
    {
        /* previous day */
        vl_time_i                    = (131071u - ((uint32_t)time_xsi * 2u));
        p_converted_date_time->hour    = (uint8_t)((vl_time_i - (vl_time_i % SYSTEMTIME_SECS_IN_HOUR)) / SYSTEMTIME_SECS_IN_HOUR);
        vl_time_i                   -= (uint32_t)(SYSTEMTIME_SECS_IN_HOUR * (uint32_t)p_converted_date_time->hour);
            p_converted_date_time->minute  = (uint8_t)((vl_time_i - (vl_time_i % SYSTEMTIME_SECS_IN_MIN)) / SYSTEMTIME_SECS_IN_MIN);
            vl_time_i                   -= (uint32_t)(SYSTEMTIME_SECS_IN_MIN * (uint32_t)p_converted_date_time->minute);
            p_converted_date_time->second  = (uint8_t)(vl_time_i);
            p_converted_date_time->hour    = (uint8_t)(23u - p_converted_date_time->hour);
            p_converted_date_time->minute  = (uint8_t)(59u - p_converted_date_time->minute);
            p_converted_date_time->second  = (uint8_t)(59u - p_converted_date_time->second);

            MjdToYMD((uint16_t)(date_mjd - (uint16_t)1),
                    &p_converted_date_time->year,
                    &p_converted_date_time->month,
                    &p_converted_date_time->day);

	     p_converted_date_time->month += 1;
	     p_converted_date_time->year += 1900u;		
			
        }
}

/********************************************************************************************
 *
 *  Function Name : SKEVT_ParseSkyBasicEventDescriptor
 *  Description   : Parsing SKEVT-B Sky Basic Event Descriptor
 *
 *  Parameters    :  [IN] Section
 *                          [IN/OUT] bits_processed                  
 *                          [OUT] sky_basic_event_descriptor    
 *  Changes       :
 *  Returns       :
 *
 ********************************************************************************************/
static void SKEVT_ParseSkyBasicEventDescriptor(uint8_t *section, uint16_t *bits_processed, uint16_t end_of_descriptor, SKY_BASIC_EVENT_DESCRIPTOR *sky_basic_event_descriptor)
{
	
    sky_basic_event_descriptor->start_time_2 = RetrieveShortFromSection(section, bits_processed);
    sky_basic_event_descriptor->duration = RetrieveShortFromSection(section, bits_processed) * 2U;
    sky_basic_event_descriptor->xsi_genre_bits = RetrieveByteBitsFromSection(section, bits_processed, 3U);
    sky_basic_event_descriptor->xsi_subgenre_bits = RetrieveByteBitsFromSection(section, bits_processed, 5U);
    sky_basic_event_descriptor->flags_a1_a8 = RetrieveByteFromSection(section, bits_processed);
    sky_basic_event_descriptor->flags_b1_b2 = RetrieveByteBitsFromSection(section, bits_processed, 2U);
    sky_basic_event_descriptor->rating_value = RetrieveByteBitsFromSection(section, bits_processed, 6U);

    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseSkyBasicEventDescriptor", "start_time_2 = %u", sky_basic_event_descriptor->start_time_2));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseSkyBasicEventDescriptor", "duration = %u", sky_basic_event_descriptor->duration));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseSkyBasicEventDescriptor", "xsi_genre_bits = %u", sky_basic_event_descriptor->xsi_genre_bits));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseSkyBasicEventDescriptor", "xsi_subgenre_bits = %u", sky_basic_event_descriptor->xsi_subgenre_bits));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseSkyBasicEventDescriptor", "flags_a1_a8 = %u", sky_basic_event_descriptor->flags_a1_a8));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseSkyBasicEventDescriptor", "flags_b1_b2 = %u", sky_basic_event_descriptor->flags_b1_b2));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseSkyBasicEventDescriptor", "rating_value = %u", sky_basic_event_descriptor->rating_value));
    /* compressed_text_length and compressed_text_byte are added for debug printing purposes only 
	  and these are not added to the sky_basic_event_descriptor structure explicitly since they are not used */	
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseSkyBasicEventDescriptor", "compressed_text_length = %u", (end_of_descriptor - (*bits_processed /BITS_IN_BYTE))));
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SKEVT_ParseSkyBasicEventDescriptor", "compressed_text_byte = 0x%x", &section[*bits_processed / BITS_IN_BYTE]));

}

/********************************************************************************************
 *
 *  Function Name : DistillSectionSKEVTB
 *  Description   : Parsing SKEVT-B sections
 *
 *  Parameters    :  [IN] *access
 *                          [IN] *section
 *  Changes       :
 *  Returns         :
 *
 ********************************************************************************************/
STATUS DistillSectionSKEVTB (DB_ACCESS_CONTROL *access, UBYTE *section)
{
    SKEVT_SECTION_HEADER    skevt_head = {0};
    SKEVT_EVENT_INFO skevt_info = {0};
    SKEVT_BDL_DESCRIPTOR bdl_descriptor ={0};
    SKEVT_IDENTIFIER_DESCRIPTOR identifier_descriptor ={{{0}},0};
    SKY_BASIC_EVENT_DESCRIPTOR sky_basic_event_descriptor ={0};
    SKEVTB_DB_DATA skevtb_db_data ={0};
    SYSTEMTIME_CLOCK_CALENDAR start_time_cal;
    SYSTEMTIME_TIMEDATE start_time = (SYSTEMTIME_TIMEDATE)0;
    uint16_t    bits_processed = 0U;
    uint16_t    bits_processed_at_start_of_desc = 0U;
    uint16_t end_of_desc_loop = 0U;
    STATUS  status = OK;
    uint8_t descriptor_tag = 0U;
    uint8_t descriptor_length= 0U;
    uint8_t i=0;
    uint16_t transport_stream_id = 0;
    uint16_t original_network_id = 0;

    /* Parsing the SKEVT section header */
    SKEVT_ParseSectionHeader(section, &bits_processed, &skevt_head);

    /*SKEVTB sections do not contain TS ID and NW ID. Filling it here
     so that the database can be correctly populated.
     Compare service_key (table_id_extention) with all the elements
     service references array. Wherever service key is matching with
     service references array elements then breaking loop populating
     transport stream id and network id.
    */
    populateTransportStreamIDandNetworkID(skevt_head.table_id_extention,
                                                &transport_stream_id,
                                                &original_network_id);
    SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "DistillSectionSKEVTB",
                     "Service Reference [0x%x:0x%x:0x%x]",
                     skevt_head.table_id_extention,
                     transport_stream_id,
                     original_network_id));

     while ((bits_processed < skevt_head.end_of_section) && (status == OK))
     {
        memset (&skevtb_db_data, 0, sizeof(SKEVTB_DB_DATA));

        /* Extract the event information for the current event */
        status = SKEVT_ExtractEventInfo(section, &bits_processed, &skevt_info);

        if (status == OK)
        {
            end_of_desc_loop = bits_processed + (skevt_info.descriptor_loop_length * BITS_IN_BYTE);

            /* Loop around the descriptor loop */
             while ((bits_processed < end_of_desc_loop) && (status == OK))
            {
                descriptor_tag = RetrieveByteFromSection(section, &bits_processed);
                descriptor_length   = RetrieveByteFromSection(section, &bits_processed);

                switch (descriptor_tag)
                {
                    case DT_BDL_DESCRIPTOR: /*BdlDescriptor [0xEE (238)]*/

                        SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "DT_BDL_DESCRIPTOR for event : 0x%x in section : %d", skevt_info.event_id, skevt_head.section_number));

                        SKEVT_ParseBdlDescriptor(section, &bits_processed, &bdl_descriptor);

                        break;

                    case DT_CRID_IDENTIFIER: /*ContentIdentifiersDescriptor [0xCE (206)]*/
                            
                        SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "DT_CRID_IDENTIFIER for event : 0x%x in section : %d", skevt_info.event_id, skevt_head.section_number));

                        SKEVT_ParseIdentifierDescriptor(section, &bits_processed, (uint16_t) (bits_processed + (descriptor_length << BYTES_TO_BITS)), &identifier_descriptor);      
                        
                        break;

                    case DT_SKY_BASIC_EVENT_DESCRIPTOR: /*SKY_basic_event_descriptor [0xB5 (181)]*/

                        SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "DT_SKY_BASIC_EVENT_DESCRIPTOR for event : 0x%x in section : %d", skevt_info.event_id, skevt_head.section_number));

                        bits_processed_at_start_of_desc = bits_processed;

                        SKEVT_ParseSkyBasicEventDescriptor(section, &bits_processed, (uint16_t) (bits_processed + (descriptor_length << BYTES_TO_BITS)), &sky_basic_event_descriptor);

                        bits_processed = bits_processed_at_start_of_desc+(descriptor_length << BYTES_TO_BITS);

                        break;
                            
                    default :
                        break;

                }
            }

            bits_processed = end_of_desc_loop;
        
            /* Preparing for Stroing in DB : Fill all the fields of structure of the DB here */

            /* Calculate the start time of the SKEVT BDL event based on the start_time_2 value
                in sky_basic_event_descriptor and the MJD as provided by table_id_extension_2 of the SKEVT section header */

            SKEVT_XSITimeToClockCalTime(skevt_head.table_id_extention2,
                                                      sky_basic_event_descriptor.start_time_2,
                                                      &start_time_cal);
            
            SYSTEMTIME_ConvertClockCalendarToTimeDate(&start_time_cal, &start_time);

                /* copy the dvb service triplets */
                skevtb_db_data.service_id = skevt_head.table_id_extention;
                skevtb_db_data.transport_stream_id = transport_stream_id;
                skevtb_db_data.original_network_id = original_network_id;

                /* copy the service_key (table_id_extention) */
                skevtb_db_data.service_key = skevt_head.table_id_extention;

                /* copy the event inormation  */
                skevtb_db_data.event_id = skevt_info.event_id;
                skevtb_db_data.start_time = start_time;
                skevtb_db_data.duration = sky_basic_event_descriptor.duration;

                /* upid and push related inormation */
                /* As per Spec, BDL Delivery Schedule ICD, Section 3.1.2,
                For Identifier_descriptor, expiration_date field is not
                used and so shall be set to 0xFFFF. */
                for (i = 0;  i < identifier_descriptor.num_identifiers; i++)
                {
                    switch(identifier_descriptor.identifier[i].identifier)
                    {
                        case UPID :
                            skevtb_db_data.ucrid = identifier_descriptor.identifier[i].id;
                            skevtb_db_data.upid_exp_time = identifier_descriptor.identifier[i].expiration_date_mjd;
                            skevtb_db_data.upid_exp_time = SAEVTB_TIME_NO_EXPIRY_16BIT;
                            break;

                        case PUSH :
                            skevtb_db_data.push_id = identifier_descriptor.identifier[i].id;
                            skevtb_db_data.push_exp_time = identifier_descriptor.identifier[i].expiration_date_mjd;
                            skevtb_db_data.push_exp_time = SAEVTB_TIME_NO_EXPIRY_16BIT;
                            break;

                        default :
                            SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "Invalid Identifier type : %u", identifier_descriptor.identifier[i].identifier));
                            break;
                   }
               }
			   
               /* BDL asset related inormation */
               skevtb_db_data.bdl_content_size_msb = bdl_descriptor.file_size_msb;
               skevtb_db_data.bdl_content_size_lsb = bdl_descriptor.file_size_lsb;

               skevtb_db_data.bdl_content_last_transmission_time = bdl_descriptor.last_tx_date_mjd;
               skevtb_db_data.bdl_asset_expiration_date_mjd = bdl_descriptor.asset_expiration_date_mjd;
               /* As per Spec DYN-ICD-075 BSkyB-BDL Delivery Schedule ICD Section 3.1.3,
               For BDL_descriptor, expiration time shall be set to 0xFFFFFFFF to signal that
               this field is not used. Deletion of assets is controlled through the Campaign
               metadata delivered as a separate carousel.
               Same way last_tx_date shall be set to 0xFFFF to signal that the field is not used.
               , So if the expiration time and last transmission is defined ,
               it should be assigned to no expiry ie 0xFFFFFFFF */
#ifdef ENABLE_DIAG_BDL_PROBE
               if(bdl_descriptor.last_tx_date_mjd != SAEVTB_TIME_NO_EXPIRY_16BIT ||
                    bdl_descriptor.asset_expiration_date_mjd != SAEVTB_TIME_NO_EXPIRY_32BIT)
                {
                    DIAG_LOG_BDL_PROBE_SKEVT_EXPIRY_TIME(skevtb_db_data.ucrid,bdl_descriptor.last_tx_date_mjd,bdl_descriptor.asset_expiration_date_mjd);
                }
#endif /*ENABLE_DIAG_BDL_PROBE*/
               skevtb_db_data.bdl_content_last_transmission_time = SAEVTB_TIME_NO_EXPIRY_32BIT;
               skevtb_db_data.bdl_asset_expiration_date_mjd = SAEVTB_TIME_NO_EXPIRY_32BIT;
               skevtb_db_data.asset_type = bdl_descriptor.asset_type;

               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "*********** Information to be stored in DB ***********"));
               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "event_id : 0x%x", skevt_info.event_id));
               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "duration : %u", sky_basic_event_descriptor.duration));
               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "start_time : %u", start_time));
               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "service_id : %u", skevtb_db_data.service_id));
               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "transport_stream_id : %u", skevtb_db_data.transport_stream_id));
               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "original_network_id : %u", skevtb_db_data.original_network_id));
               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "service_key : %u", skevtb_db_data.service_key));
               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "ucrid/upid : %u", skevtb_db_data.ucrid));
               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "upid_exp_time : %u", skevtb_db_data.upid_exp_time));
               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "push_id : %u", skevtb_db_data.push_id));
               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "push_exp_time : %u", skevtb_db_data.push_exp_time));
               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "bdl_content_size_msb : %u", skevtb_db_data.bdl_content_size_msb));
               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "bdl_content_size_lsb : %u", skevtb_db_data.bdl_content_size_lsb));
               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "bdl_content_last_transmission_time : %u", skevtb_db_data.bdl_content_last_transmission_time));
               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "bdl_asset_expiration_date_mjd : %u", skevtb_db_data.bdl_asset_expiration_date_mjd));
               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "bdl asset_type : %u", skevtb_db_data.asset_type));
               SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "**********************************************************"));

               /* Storing events details in new DB */
               SAEVTB_InsertRecordInDB(&skevtb_db_data);
        }

        SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DistillSectionSKEVTB", "Parsing complete for section %d event 0x%x", skevt_head.section_number, skevt_info.event_id));

     }
    return (status);
}

void SKEVT_SetBDLServiceReferences(SERVICE_REF *service_ref,
                                   uint16_t num_bdl_services)
{
    uint16_t index = 0;

    if (f_service_ref != NULL)
    {
        APIFree(f_service_ref);
        f_service_ref = NULL;
        f_num_bdl_services = 0;
        SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "SKEVT_SetBDLServiceReferences",
                    "Relased service refernce memory. f_service_ref 0x%x",
                    f_service_ref));
    }

    f_service_ref = (SERVICE_REF *)APIMalloc((sizeof(SERVICE_REF)
                                             * num_bdl_services));
    if (f_service_ref != NULL)
    {
        f_num_bdl_services	= num_bdl_services;
        for(index = 0; index < f_num_bdl_services; ++index)
        {
            (f_service_ref + index)->service_id
                                  = (service_ref + index)->service_id ;
            (f_service_ref + index)->transport_stream_id
                                = (service_ref + index)->transport_stream_id;
            (f_service_ref + index)->original_network_id
                                = (service_ref + index)->original_network_id;
        }
    }
    else
    {
        SKEVT_PARSING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "SKEVT_SetBDLServiceReferences",
                   "Allocating memory is failed. f_service_ref 0x%x",
                   f_service_ref));
    }
}

static void populateTransportStreamIDandNetworkID(uint16_t service_id,
                           uint16_t *transport_stream_id, uint16_t *original_network_id)
{
    uint16_t index = 0;
    if (f_service_ref != NULL)
    {
        for(index = 0; index < f_num_bdl_services; ++index)
        {
            if ((f_service_ref + index)->service_id == service_id)
            {
                *transport_stream_id
                          = (f_service_ref + index)->transport_stream_id;
                *original_network_id
                          = (f_service_ref + index)->original_network_id;
                break;
            }
        }
    }
}
