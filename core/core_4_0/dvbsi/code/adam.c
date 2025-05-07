/*****************************************************************************
*  Copyright (c) 2000 - 2005  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core Middleware
*  Task/Module Name    :  A-Z Data Acquisition Module
*  File Name           :  ADAM.c
*  Author              :  Shri Ganesh S
*  Originated          :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:08:12  $
*
******************************************************************************/

/* General includes */
#include "string.h"
#include "type.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "api_eve.h"

/* Intermodule includes */
#include "xt_t048.h"
#include "database.h"
#include "apicagen.h"
#include "sienq.h"
#include "enqutils.h"
#include "si_nq.h"
#include "eve.h"
#include "dvb.h"
#include "adam.h"

#ifdef AZ_MODULE
#define SERVICE_MODULE_ID                      (0x0001)
#define INVALID_COLLAPSED_EVENT_REFERENCE    (1023)
#define MOST_SIGNIFICANT_BIT_RESET           (0x7FFF)

#define LANG_ISO_CODE_15_BITS               (4518)

/* Selected language code */
static USHORT cur_lang_iso_code_15_bits = 0;

static UBYTE service_map_version = 0xFF;

static UBYTE last_free_letter_in_list = 0;
static USHORT total_no_of_services = 0;

static UBYTE character_acquiring_inprogress = 0;

static USHORT cur_char_mod_id_buf[MAX_NO_OF_LANG_CHARS];
static USHORT start_module_id_buf[MAX_NO_OF_LANG_CHARS];
static UBYTE no_of_module_ids = 0;
static UBYTE start_module_id_cnt = 0;
static USHORT last_module_id = 0xFFFF;
static USHORT second_letter_index_buf[MAX_NO_OF_LANG_CHARS];
static UBYTE  second_character_buf[MAX_NO_OF_LANG_CHARS];

static void ADAMConvertLanguageCode (ULONG iso_lang_code, USHORT *iso_lang_code_15_bits);
static STATUS ExtractLmtHeader(UBYTE *section, USHORT *bits_processed, LMT_HEADER *lmthead);
static STATUS ExtractSmtHeader(UBYTE *section, USHORT *bits_processed, SMT_HEADER *smthead);
static STATUS ExtractEmtHeader(UBYTE *section, USHORT *bits_processed, EMT_HEADER *emthead);
static STATUS ScheduleEventModuleIds(void);
static STATUS NotifyAppAZDataIsReady(void);
static STATUS checkServiceRefInBat(SERVICE_REF *service_ref);

extern STATUS EnableAzTable(USHORT identity,TABLE_TYPE table);
extern STATUS DisableAzTable(USHORT identity,TABLE_TYPE table);



static BOOLEAN takeBackup = FALSE;


/*******************************************************************************
 *
 *  Function Name : ADAMFlushAllAZData
 *  Description   : Flushes all the AZ related data structures and initializes
 *                  with default value.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ADAMFlushAllAZData (void)
{
    /* reset the counters */
    total_no_of_services = 0;
    memset ((void*)az_service_key_map_list, 0xFF, sizeof(az_service_key_map_list));
    memset ((void*)cur_char_mod_id_buf, 0xFFFF, sizeof(cur_char_mod_id_buf));
    no_of_module_ids = 0;
    service_map_version = 0xFF;

    ADAMFlushLetterAndEventAZData ();
}

/*******************************************************************************
 *
 *  Function Name : ADAMFlushLetterAndEventAZData
 *  Description   : Flushes language module and event module related data
 *                  structures and initializes with default value.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ADAMFlushLetterAndEventAZData (void)
{
    /* reset the counters */

#if defined (AZ_MULTIPLE_BUFFER) && !defined (CDB_USED)
    if(GetEnquiryStatus() & OUTSIDE_AZ_SCREEN)
    {
        /* copy the AZ data to the second buffer */
        ADAMGetBackupInAZMultiBuffer();
    }
#endif
    takeBackup = FALSE;

    total_no_of_normal_events = 0;
    total_no_of_collapsed_events = 0;

    last_free_letter_in_list = 0;
    character_acquiring_inprogress = 0;
#ifndef AZ_MULTIPLE_BUFFER
    success_in_updating_az_data = 0;
#endif

       start_module_id_cnt = 0;
    last_module_id = 0xFFFF;

    /* clear the memory */
    memset (event_data_buffer, 0, sizeof(event_data_buffer));
    memset (letter_map_list, 0xFF, sizeof(letter_map_list));
    memset (letter_index_list, 0xFFFF, sizeof(letter_index_list));
    memset (start_module_id_buf, 0xFF, sizeof(start_module_id_buf));

    /* Reset the pointers to initial values */
    main_event_list_pointer = (AZ_MAIN_EVENT_LIST *)event_data_buffer;
    collapsed_event_list_pointer = (AZ_COLLAPSED_EVENT_LIST *)((event_data_buffer + sizeof(event_data_buffer)) - sizeof(AZ_COLLAPSED_EVENT_LIST));
}

/*******************************************************************************
 *
 *  Function Name : ADAMGetBackupInAZMultiBuffer
 *  Description   : Flushes language module and event module related data
 *                  structures and initializes with default value.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
#ifdef AZ_MULTIPLE_BUFFER

void ADAMGetBackupInAZMultiBuffer(void)

{
   
    if((total_no_of_normal_events!=0) && (main_event_list_pointer!=NULL) && (takeBackup == TRUE))
    {
        
        total_no_of_normal_multi_buffer_events = total_no_of_normal_events;
        total_no_of_collapsed_multi_buffer_events =total_no_of_collapsed_events ;

#if !defined(CDB_USED)
        ResetEnquiryStatus(UPDATE_AZ_PENDING);
#endif

        memset (event_data_multi_buffer, 0, sizeof(event_data_multi_buffer));
        memcpy(event_data_multi_buffer,event_data_buffer,sizeof(event_data_buffer));

        memset (letter_map_multi_buffer_list, 0xFF, sizeof(letter_map_multi_buffer_list));
        memcpy(letter_map_multi_buffer_list,letter_map_list,sizeof(letter_map_list));

        memset (letter_index_multi_buffer_list, 0xFFFF, sizeof(letter_index_multi_buffer_list));
        memcpy(letter_index_multi_buffer_list,letter_index_list,sizeof(letter_index_list));

        /* Reset the pointers to initial values */

        main_event_list_multi_buffer_pointer = (AZ_MAIN_EVENT_LIST *)event_data_multi_buffer;

           collapsed_event_list_multi_buffer_pointer = (AZ_COLLAPSED_EVENT_LIST *)((event_data_buffer + sizeof(event_data_buffer)) - sizeof(AZ_COLLAPSED_EVENT_LIST));
    
    }


}

#endif

/*******************************************************************************
 *
 *  Function Name : ADAMConvertLanguageCode
 *  Description   : This function is to get the ISO language code in 15 bit
 *                  format as in section information.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ADAMConvertLanguageCode (ULONG iso_lang_code, USHORT *iso_lang_code_15_bits )
{
    UBYTE lang_code_array[3];

    lang_code_array[0] = (UBYTE)((iso_lang_code & 0x00FF0000 )>> BITS_IN_SHORT);
    lang_code_array[1] = (UBYTE)((iso_lang_code & 0x0000FF00 )>> BITS_IN_BYTE);
    lang_code_array[2] = (UBYTE)((iso_lang_code & 0x000000FF));

    /* Convert to lowercase, if any charecter is in uppercase */
    lang_code_array[0] = (UBYTE)tolower(lang_code_array[0]);
    lang_code_array[1] = (UBYTE)tolower(lang_code_array[1]);
    lang_code_array[2] = (UBYTE)tolower(lang_code_array[2]);

     /*
     * compressed_ISO_639_language_code: This 15-bit field identifies the language described in this
     * section. The ISO_639_language_code contains a 3-character code as specified by ISO 639-2 [3].
     * Each character is coded into 8 bits according to ISO/IEC 8859-1 [5] and further reduced to
     * 5 bits by ensuring it is an lowercase character and then subtracting 0x61 from the 8 bit value.
     * Each 5 bit character is inserted in order into the 15-bit field.
     */
    lang_code_array[0] = lang_code_array[0] - 0x61;
    lang_code_array[1] = lang_code_array[1] - 0x61;
    lang_code_array[2] = lang_code_array[2] - 0x61;

    *iso_lang_code_15_bits = lang_code_array[0] << 5;
    *iso_lang_code_15_bits = *iso_lang_code_15_bits | lang_code_array[1];
    *iso_lang_code_15_bits = *iso_lang_code_15_bits << 5;
    *iso_lang_code_15_bits = *iso_lang_code_15_bits | lang_code_array[2];
}

/*******************************************************************************
 *
 *  Function Name : ADAMInformLanguageChanged
 *  Description   : This function will disable all the AZ related table acquiring
 *                  activity and begins acquiring again with new language.
 *                  Also it frees all the AZ data.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ADAMInformLanguageChanged (ULONG iso_lang_code)
{
    STATUS status = NOT_OK;
    USHORT new_selected_lang_iso_code = 0;

    ADAMConvertLanguageCode (iso_lang_code, &new_selected_lang_iso_code);

    new_selected_lang_iso_code &= MOST_SIGNIFICANT_BIT_RESET;

    if (new_selected_lang_iso_code != cur_lang_iso_code_15_bits)
    {
        /* Deschedule the old language module section filtering */
        status = DisableAzTable (cur_lang_iso_code_15_bits, LMT);
        /* Deschedule the old service module section filtering */
        status = DisableAzTable (SERVICE_MODULE_ID, SMT);
        /* Disable the old event module section filtering */
        DisableAzTable (0xFFFF, EMT);

        /* Flush all internal data structures */
        ADAMFlushAllAZData ();

        /* Schedule the new language's section filtering */
        cur_lang_iso_code_15_bits = (new_selected_lang_iso_code & MOST_SIGNIFICANT_BIT_RESET);

        /* schedule AZ tables only for English */
        if ( LANG_ISO_CODE_15_BITS == cur_lang_iso_code_15_bits )
        {
            status = EnableAzTable (new_selected_lang_iso_code, LMT);
        }

        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ADAMProcessLangSection
 *  Description   : For processing the lang module section and updating the AZ
 *                  internal data structure.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ADAMProcessLangSection (UBYTE *section)
{
    STATUS status = NOT_OK;
    UBYTE section_number = section [6];
    USHORT last_section_number = section [7];
    USHORT letter_found_16_bits;
    UBYTE first_letter_position;
    UBYTE next_free_letter_map_index;
    UBYTE module_version;
    USHORT module_loop_length = 0;
    UBYTE module_counter;
    USHORT module_id_to_acquire;
    UBYTE update_existing_char_map,
          index_to_update;

    USHORT bits_processed = 0;
    LMT_HEADER lmthead;

    if (EVECanUpdateAZDataStructures () != OK)
    {
        return status;
    }

    ExtractLmtHeader(section, &bits_processed, &lmthead);

    if (cur_lang_iso_code_15_bits == lmthead.iso_lang_code)
    {
        while (bits_processed < lmthead.end_of_section)
        {
           letter_found_16_bits = RetrieveShortFromSection(section, &bits_processed);

           bits_processed += BITS_RESERVED_3;
           module_version = RetrieveByteBitsFromSection(section, &bits_processed,5);

           first_letter_position = EVEGetLangFirstCharPosition (letter_found_16_bits);
           next_free_letter_map_index = EVEGetNextLetterMapListIndex (letter_found_16_bits);
           if (next_free_letter_map_index != first_letter_position)
           {
               /* There is some module information stored there */
               /* Set the flag to append to this data */
               update_existing_char_map = 1;
               index_to_update = letter_map_list[next_free_letter_map_index];
               module_counter = letter_index_list[index_to_update][0];
               letter_map_list[first_letter_position] = index_to_update;
           }
           else
           {
               update_existing_char_map = 0;
               module_counter = 0;
               index_to_update = last_free_letter_in_list;
               letter_map_list[first_letter_position] = index_to_update;
           }

           module_loop_length = RetrieveByteFromSection(section, &bits_processed);
           module_loop_length = (module_loop_length * BITS_IN_BYTE) + bits_processed;

           while (bits_processed < module_loop_length)
           {
               module_id_to_acquire = RetrieveShortFromSection(section, &bits_processed);

               /*
                * Update the first letter map with module id. Later once all module
                * details are collected, program to acquire all those modules and
                * update the letter map once again.
                * The total number of modules for a character will be in the 0th second letter loop.
                */
               letter_index_list[index_to_update][module_counter + 1] = module_id_to_acquire;
               module_counter ++;
           }
           letter_index_list[index_to_update][0] = module_counter;

           if(module_counter == 0)
           {
               letter_map_list[first_letter_position] = 0xFF;

               update_existing_char_map = 1;
           }

           if (!update_existing_char_map)
           {
               last_free_letter_in_list ++;
           }
        }

        if (section_number == last_section_number)
        {
            if (service_map_version != lmthead.service_map_version)
            {
                memset (az_service_key_map_list, 0xFF, sizeof(az_service_key_map_list));
                total_no_of_services = 0;

                status = EnableAzTable (SERVICE_MODULE_ID, SMT);
            }
            else
            {
                status = ScheduleEventModuleIds();
            }
        }
        else
        {
            status = OK;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ExtractLmtHeader
 *  Description   : Extract language module table header
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ExtractLmtHeader(UBYTE *section, USHORT *bits_processed, LMT_HEADER *lmthead)
{
    bits_processed[0] += (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3);
    lmthead->end_of_section     = (USHORT)((((RetrieveThreeNibblesFromSection(section, bits_processed)) - LEN_CRC + LEN_SEC_START) * BITS_IN_BYTE));
    bits_processed[0] += (BITS_SERVICE_ID + BITS_RESERVED_2 + BITS_VERSION_NUMBER + BITS_CURRENT_NEXT +
                          BITS_SECTION_NUMBER + BITS_LAST_SECTION_NUM + 16);

    bits_processed[0] += BITS_RESERVED_1;
    lmthead->iso_lang_code = RetrieveShortBitsFromSection(section, bits_processed,15);

    bits_processed[0] += BITS_RESERVED_3;
    lmthead->service_map_version = RetrieveByteBitsFromSection(section, bits_processed,5);

    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : ADAMProcessServSection
 *  Description   : For processing the service module section and updating the AZ
 *                  internal data structure.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ADAMProcessServSection (UBYTE *section)
{
    STATUS status = NOT_OK;
    UBYTE section_number = section [6];
    USHORT last_section_number = section [7];
    USHORT network_id,
           trans_stream_id,
           service_id;
    USHORT ts_loop_length;
    USHORT is_last_service_in_list,
           service_key;

    USHORT bits_processed = 0;
    SMT_HEADER smthead;
    SERVICE_REF service_ref;

    if (EVECanUpdateAZDataStructures () != OK)
    {
        return status;
    }

    ExtractSmtHeader(section, &bits_processed, &smthead);

    while (bits_processed < smthead.end_of_section)
    {
        network_id = RetrieveShortFromSection(section, &bits_processed);

        bits_processed += BITS_RESERVED_4;
        ts_loop_length = RetrieveThreeNibblesFromSection(section, &bits_processed);

        ts_loop_length = (ts_loop_length * BITS_IN_BYTE) + bits_processed;

        while (bits_processed < ts_loop_length)
        {
            trans_stream_id = RetrieveShortFromSection(section, &bits_processed);

            is_last_service_in_list = 0;

            while (!is_last_service_in_list)
            {
                is_last_service_in_list = RetrieveByteBitsFromSection(section, &bits_processed,1);
                bits_processed += BITS_RESERVED_1;
                service_key = RetrieveShortBitsFromSection(section, &bits_processed,14);
                service_id = RetrieveShortFromSection(section, &bits_processed);

                service_ref.service_id = service_id;
                service_ref.transport_stream_id = trans_stream_id;
                service_ref.original_network_id = network_id;
                status = checkServiceRefInBat(&service_ref);

                if((total_no_of_services < MAX_NO_OF_AZ_SERVICES) && (status == OK))
                {
                    /* Update the service table */
                    az_service_key_map_list[total_no_of_services].service_key = service_key;
                    az_service_key_map_list[total_no_of_services].service_ref.service_id = service_id;
                    az_service_key_map_list[total_no_of_services].service_ref.transport_stream_id = trans_stream_id;
                    az_service_key_map_list[total_no_of_services].service_ref.original_network_id = network_id;

                    total_no_of_services ++;
                }
            }
        }
    }

    /* Now enable for acquiring the AZ event table for all the characters */
    if (section_number == last_section_number)
    {
        if (service_map_version != smthead.service_map_version)
        {
            service_map_version = smthead.service_map_version;
        }
        status = ScheduleEventModuleIds();
    }
    else
    {
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ExtractSmtHeader
 *  Description   : Extract service module table header
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ExtractSmtHeader(UBYTE *section, USHORT *bits_processed, SMT_HEADER *smthead)
{
    bits_processed[0] += (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3);
    smthead->end_of_section     = (USHORT)((((RetrieveThreeNibblesFromSection(section, bits_processed)) - LEN_CRC + LEN_SEC_START) * BITS_IN_BYTE));
    bits_processed[0] += (BITS_SERVICE_ID + BITS_RESERVED_2);
    smthead->service_map_version = RetrieveByteBitsFromSection(section, bits_processed,5);
    bits_processed[0] += (BITS_CURRENT_NEXT + BITS_SECTION_NUMBER + BITS_LAST_SECTION_NUM + 16);
    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : ADAMProcessEventSection
 *  Description   : For processing the event module section and updating the AZ
 *                  internal data structure.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ADAMProcessEventSection (UBYTE *section)
{
    STATUS status = NOT_OK;
    UBYTE section_number = section [6];
    USHORT last_section_number = section [7];

    USHORT loop_length,
           main_loop_counter,
           collapsed_event_start_flag,
           collapsed_loop_counter;


    USHORT second_letter_16_bits,
           second_letter_index = 0;

    USHORT last_in_channel_flag,
           last_in_channel_group_flag,
           service_key,
           content_nibble_level,
           epg_info_bits,
           event_id,
           main_collapsed_event_ref;

    UBYTE service_counter,
          is_service_key_found;

    USHORT first_updated_event_index,
           first_updated_collapsed_index,
           no_of_events_updated;

    USHORT bits_processed = 0;
    EMT_HEADER emthead;

    UBYTE no_of_second_letters = 0;
    USHORT second_letter_index_diff = 0;
    USHORT no_of_second_letter_count = 0;
    USHORT event_not_match_count = 0;
    UBYTE second_letter_count = 0;
    UBYTE is_second_letter_available = 0;

    if ((EVECanUpdateAZDataStructures () != OK)
#ifdef AZ_MULTIPLE_BUFFER
                || (total_no_of_services == 0)
#endif /* AZ_MULTIPLE_BUFFER */
            )
    {
        return status;
    }

    ExtractEmtHeader(section, &bits_processed, &emthead);

    if(emthead.module_id != last_module_id)
    {
        last_module_id = emthead.module_id;
        if(emthead.module_id == start_module_id_buf[start_module_id_cnt])
        {
            character_acquiring_inprogress = start_module_id_cnt;
            start_module_id_cnt++;
        }
    }

    bits_processed += BITS_RESERVED_4;
    loop_length = RetrieveThreeNibblesFromSection(section, &bits_processed);

    loop_length = (loop_length * BITS_IN_BYTE) + bits_processed;

    /* Incase of special charecters module, the second letters will not be available.
       So second letter will not get updated, due to which the special character search
       cannot be done */
    if(bits_processed >= loop_length)
    {
        /* Update in the second letter map */
        letter_index_list[character_acquiring_inprogress][0] =
                                                            (0 + total_no_of_normal_events);
        is_second_letter_available = 1;
    }

    memset (second_letter_index_buf, 0xFFFF, sizeof(second_letter_index_buf));
    memset (second_character_buf, 0xFF, sizeof(second_character_buf));

    while (bits_processed < loop_length)
    {
        second_letter_16_bits = RetrieveShortFromSection(section, &bits_processed);

        bits_processed += BITS_RESERVED_6;
        second_letter_index_buf[no_of_second_letters] = RetrieveShortBitsFromSection(section, &bits_processed,10);
        second_character_buf[no_of_second_letters] = EVEGetLangSecondCharPosition (second_letter_16_bits);
        if (second_character_buf[no_of_second_letters] == 0xFF)
        {
            return NOT_OK;
        }
        no_of_second_letters++;
    }

    bits_processed += BITS_RESERVED_4;
    loop_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
    main_loop_counter = bits_processed;

    first_updated_event_index = total_no_of_normal_events;

    while (bits_processed < (main_loop_counter + (loop_length * BITS_IN_BYTE)))
    {
        last_in_channel_flag = RetrieveByteBitsFromSection(section, &bits_processed,1);
        last_in_channel_group_flag = RetrieveByteBitsFromSection(section, &bits_processed,1);
        service_key = RetrieveShortBitsFromSection(section, &bits_processed,14);
        content_nibble_level = RetrieveByteFromSection(section, &bits_processed);
        epg_info_bits = RetrieveByteFromSection(section, &bits_processed);
        event_id = RetrieveShortFromSection(section, &bits_processed);

        bits_processed += BITS_RESERVED_6;
        main_collapsed_event_ref = RetrieveShortBitsFromSection(section, &bits_processed,10);


        /* Find the service map index */
        is_service_key_found = 0;
        for (service_counter = 0; service_counter < total_no_of_services; service_counter++ )
        {
            if (az_service_key_map_list[service_counter].service_key == service_key)
            {
                is_service_key_found = 1;
                break;
            }
        }

        /* Second letter starting index will be adjusted according to the events corresponding
           to the services available in the BAT */
        if(is_second_letter_available == 0)
        {
            /* Count number of events those are not corresponding to any of the services available
               in the Bouquet */
            if ( !is_service_key_found )
            {
                event_not_match_count++;
            }

            no_of_second_letter_count++;

            if(second_letter_index_buf[second_letter_index + 1] != 0xFFFF)
            {
                second_letter_index_diff = second_letter_index_buf[second_letter_index + 1] - second_letter_index_buf[second_letter_index];
            }

            if(second_letter_index_diff == 0)
            {
                if(second_letter_index_buf[second_letter_index] != 0xFFFF)
                {
                    /* Update in the second letter map */
                    letter_index_list[character_acquiring_inprogress][second_character_buf[second_letter_index]] =
                        (second_letter_index_buf[second_letter_index] + first_updated_event_index);
                }
            }
            else if(second_letter_index_diff == no_of_second_letter_count)
            {
                /* Adjusting second letter starting index */
                for(second_letter_count=(second_letter_index + 1);second_letter_count < no_of_second_letters; second_letter_count++)
                {
                    second_letter_index_buf[second_letter_count] = second_letter_index_buf[second_letter_count] -  event_not_match_count;
                }

                if(second_letter_index_diff != event_not_match_count)
                {
                    /* Update in the second letter map */
                    letter_index_list[character_acquiring_inprogress][second_character_buf[second_letter_index]] =
                                        (second_letter_index_buf[second_letter_index] + first_updated_event_index);
                }

                second_letter_index++;
                second_letter_index_diff = 0;
                no_of_second_letter_count = 0;
                event_not_match_count = 0;
            }
        }

        if ( !is_service_key_found )
        {
            /* no service map found. so continue for the next event */
            continue;
        }
    if ( total_no_of_normal_events < MAX_NO_OF_AZ_EVENTS )
    {
            /* Update in this in main event internal table */
            main_event_list_pointer[total_no_of_normal_events].service_map_index = service_counter;
            main_event_list_pointer[total_no_of_normal_events].content_nibble_level = content_nibble_level;
            main_event_list_pointer[total_no_of_normal_events].epg_info_bits = epg_info_bits;
            main_event_list_pointer[total_no_of_normal_events].event_id = event_id;
            main_event_list_pointer[total_no_of_normal_events].collapsed_event_index = main_collapsed_event_ref;

            /* If the previous main event collapsed event index and current main event collapsed event
               index are same, then make last main event collapsed event index to INVALID_COLLAPSED_EVENT_REFERENCE */
            if(total_no_of_normal_events > 0)
            {
                if(main_event_list_pointer[total_no_of_normal_events].collapsed_event_index ==
                    main_event_list_pointer[total_no_of_normal_events - 1].collapsed_event_index)

                {
                    main_event_list_pointer[total_no_of_normal_events - 1].collapsed_event_index = INVALID_COLLAPSED_EVENT_REFERENCE;
                }
            }

            /* Will be updated in collapsed section */
            main_event_list_pointer[total_no_of_normal_events].no_of_collapsed_events = 0;

            total_no_of_normal_events++;
    }
    else
    {
        break;
    }                
    }

    no_of_events_updated = loop_length / 8;

    collapsed_event_start_flag = 0;
    collapsed_loop_counter = 0;

    first_updated_collapsed_index = total_no_of_collapsed_events;
    main_loop_counter = first_updated_event_index;
    main_collapsed_event_ref = main_loop_counter;
    while (bits_processed < emthead.end_of_section)
    {
        last_in_channel_flag = RetrieveByteBitsFromSection(section, &bits_processed,1);
        last_in_channel_group_flag = RetrieveByteBitsFromSection(section, &bits_processed,1);
        service_key = RetrieveShortBitsFromSection(section, &bits_processed,14);
        event_id = RetrieveShortFromSection(section, &bits_processed);

        /* Find the service map index */
        is_service_key_found = 0;
        for (service_counter = 0; service_counter < total_no_of_services; service_counter++ )
        {
            if (az_service_key_map_list[service_counter].service_key == service_key)
            {
                is_service_key_found = 1;
                break;
            }
        }

        if ( !is_service_key_found )
        {
            /* no service map found. so continue for the next event */
            continue;
        }

        /* Update in this in main event internal table */
        /* Updation is done in reverse order */
        ((AZ_COLLAPSED_EVENT_LIST *)(collapsed_event_list_pointer - total_no_of_collapsed_events))->service_map_index = service_counter;
        ((AZ_COLLAPSED_EVENT_LIST *)(collapsed_event_list_pointer - total_no_of_collapsed_events))->event_id = event_id;

        /* Update collapsed event references and number of collapsed events available
           for the main event */
        while(main_loop_counter < (first_updated_event_index + no_of_events_updated))
        {
            if (main_event_list_pointer[main_loop_counter].collapsed_event_index == (collapsed_loop_counter + 1))
            {
                /* This should be updated here */
                main_event_list_pointer[main_collapsed_event_ref].no_of_collapsed_events = ((collapsed_loop_counter - collapsed_event_start_flag) + 1);
                main_event_list_pointer[main_collapsed_event_ref].collapsed_event_index += first_updated_collapsed_index;
                main_collapsed_event_ref = main_loop_counter;
                main_loop_counter++;

                collapsed_event_start_flag = collapsed_loop_counter + 1;
                break;
            }
            else if(main_event_list_pointer[main_loop_counter].collapsed_event_index == 0)
            {
                /* First main event which is having collapsed event */
                main_collapsed_event_ref = main_loop_counter;
                main_loop_counter++;
            }
            else if (main_event_list_pointer[main_loop_counter].collapsed_event_index == INVALID_COLLAPSED_EVENT_REFERENCE)
            {
                main_loop_counter++;
            }
            else
            {
                break;
            }
        }

        /* Update last main event collapsed event reference */
        if(bits_processed >= emthead.end_of_section)
        {
            /* This should be updated here */
            main_event_list_pointer[main_collapsed_event_ref].collapsed_event_index  += first_updated_collapsed_index;
            main_event_list_pointer[main_collapsed_event_ref].no_of_collapsed_events = ((collapsed_loop_counter - collapsed_event_start_flag) + 1);
        }

        total_no_of_collapsed_events ++;
        collapsed_loop_counter ++;
    }

    /* Only for the last section the below work should be done */
    if (section_number == last_section_number)
    {
        /* If all subtables are received, then inform application that AZ database is ready */
        if(start_module_id_cnt == no_of_module_ids)
        {
            status = NotifyAppAZDataIsReady();
        }
    }
    else
    {
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ExtractEmtHeader
 *  Description   : Extract event module table header
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ExtractEmtHeader(UBYTE *section, USHORT *bits_processed, EMT_HEADER *emthead)
{
    bits_processed[0] += (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3);
    emthead->end_of_section     = (USHORT)((((RetrieveThreeNibblesFromSection(section, bits_processed)) - LEN_CRC + LEN_SEC_START) * BITS_IN_BYTE));
    bits_processed[0] += (BITS_SERVICE_ID + BITS_RESERVED_2 + BITS_VERSION_NUMBER +
                          BITS_CURRENT_NEXT + BITS_SECTION_NUMBER + BITS_LAST_SECTION_NUM);

    emthead->module_id = RetrieveShortFromSection(section, bits_processed);
    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : ScheduleEventModuleIds
 *  Description   : Schedule event module tables with available event module id's
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ScheduleEventModuleIds(void)
{
    STATUS status = NOT_OK;
    UBYTE counter;
    UBYTE cnt;

    if (EVECanUpdateAZDataStructures () != OK)
    {
        return status;
    }

    no_of_module_ids = 0;

    /* Update cur_char_mod_id_buf array with all available event module ids */
    for(counter = 0; counter < MAX_NO_OF_LANG_CHARS;counter++)
    {
        if(letter_index_list[counter][0] != 0xFFFF)
        {
            start_module_id_buf[counter] = letter_index_list[counter][1];
            for(cnt = 0; cnt < letter_index_list[counter][0]; cnt++)
            {
                cur_char_mod_id_buf[no_of_module_ids++] = letter_index_list[counter][1+cnt];
            }
        }
    }

    memset (letter_index_list, 0xFFFF, sizeof(letter_index_list));

    /* Schedule Event module id's */
    status = EnableAzTable (0xFFFF, EMT);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : NotifyAppAZDataIsReady
 *  Description   : Notify application that AZ data is ready, if already application
 *                    is commenced enquiry.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS NotifyAppAZDataIsReady(void)
{
    STATUS status = NOT_OK;
    UBYTE no_of_searches_to_inform;
#if defined (AZ_MULTIPLE_BUFFER) && !defined (CDB_USED)
    static BOOLEAN check_az_entry_first_time=FALSE;
#endif

    takeBackup = TRUE;
    success_in_updating_az_data = 1;

#if defined (AZ_MULTIPLE_BUFFER) && !defined (CDB_USED)

     if((GetEnquiryStatus() & OUTSIDE_AZ_SCREEN) || (check_az_entry_first_time == FALSE) )
     {
    if(check_az_entry_first_time == FALSE)
     {
            check_az_entry_first_time = TRUE;
     }

    ADAMGetBackupInAZMultiBuffer();
     }
     else
     {
        SetEnquiryStatus(UPDATE_AZ_PENDING);
     }
#endif


    /* Inform EPG if a commence started and search not returned about the data updated */
    for (no_of_searches_to_inform = 0; no_of_searches_to_inform < MAX_NO_OF_SEARCH_REQUESTS; no_of_searches_to_inform ++)
    {
        if ((az_search_tag_list[no_of_searches_to_inform].commence_status == 1)
                && (az_search_tag_list[no_of_searches_to_inform].search_status == 0))
        {
            /* Perform the commence which is not done due to table acquiring */
            status = EVESearchAZTable(no_of_searches_to_inform);
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ADAMGetCurrentLanguageCode
 *  Description   : Returns current 15 bit language code
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
USHORT ADAMGetCurrentLanguageCode(void)
{
    return cur_lang_iso_code_15_bits;
}

/*******************************************************************************
 *
 *  Function Name : ADAMGetNumberOfEmtModuleIds
 *  Description   : Returns number event module id's available
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
UBYTE ADAMGetNumberOfEmtModuleIds(void)
{
    return no_of_module_ids;
}

/*******************************************************************************
 *
 *  Function Name : ADAMGetEmtModuleId
 *  Description   : Returns required event module id
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
USHORT ADAMGetEmtModuleId(UBYTE moduleIndex)
{
    return cur_char_mod_id_buf[moduleIndex];
}

/*******************************************************************************
 *
 *  Function Name : checkServiceRefInBat
 *  Description   : This function will return the status whether the service
 *                    reference is available in the BAT or not
 *
 *  Parameters    : SERVICE_REF *service_ref
 *                        - service reference to search for
 *  Changes       :
 *  Returns       : STATUS OK/ERROR
 *
 ******************************************************************************/
static STATUS checkServiceRefInBat(SERVICE_REF *service_ref)
{
    STATUS status;
    UBYTE *section;
    DB_ACCESS_CONTROL access;

    status = InitTableAccess(&access, &section, BAT, DBM_GetBouquetId(), XCONNECTION_INVALID);
    if (status == OK)
    {
        do
        {
            status = ProcessValidServiceRef(section,service_ref);
            if (status == OK)
            {
                break;
            }
            status = LocateNextSection(&access, &section);
        } while (status == OK);
        CloseTable(&access);
    }

    return (status);
}
#endif /* AZ_MODULE */




