/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    XTV Core
*  Task/Module Name    :    DVBSI: DSMCC
*  File Name           :    (atvef) dsm_trg.c
*  Author              :    Chris Power
*  Originated          :
*
*  Description         :    This file contains SI trigger table enquiry
*                           functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.7  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:08:12  $
*
******************************************************************************/
#include <string.h>
#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "apiofs.h"
#include "enqutils.h"
#include "database.h"
#include "cmi_cmm.h"
#ifdef CORE_DSMCC_OPEN_FILTER
#include "dsm_pu_of.h"
#include "dsm_nq_of.h"
#include "dsm_util_of.h"
#else
#include "dsm_pu.h"
#include "dsm_nq.h"
#include "dsm_util.h"
#endif /* CORE_DSMCC_OPEN_FILTER */
#include "dsm_trg.h"

/*******************************************************************************
 *
 *  Function Name : SIENQGetAtvefTriggerTableDetails
 *  Description   : Retrieves Trigger Table version info from new trigger table
 *
 *  Parameters    : USHORT trg_pid
 *                : USHORT table_id_ext
 *                : ULONG *p_trigger_loop_version
 *                : ULONG *p_highest_trigger_id
 *                : USHORT *p_number_of_triggers
 *                : USHORT nq_timeout
 *
 *  Changes       : ULONG *p_trigger_loop_version
 *                : ULONG *p_highest_trigger_id
 *                : USHORT *p_number_of_triggers
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SIENQGetAtvefTriggerTableDetails(USHORT trg_pid,
                                        USHORT table_id_ext,
                                        ULONG *p_trigger_loop_version,
                                        ULONG *p_highest_trigger_id,
                                        USHORT *p_number_of_triggers,
                                        USHORT nq_timeout)
{
  DB_ACCESS_CONTROL access = {NULL,NULL,NULL,0,0};
  DSMCC_SEC_HDR section_header;
  ULONG bits_processed = 0;
  ULONG compare_id;
  ULONG trigger_loop_version;
  USHORT j = 0;
  USHORT num_of_maps;
  USHORT number_of_atvef_triggers = 0;
  USHORT triggers_in_section;
  STATUS status = OK;
  UBYTE *section;
  UBYTE trigger_id_len;
  UBYTE payload_len;
  UBYTE trigger_type;
  UBYTE i = 0;

  if (InitDsmccAccess(&access,
                      &section,
                      trg_pid,
                      NDS_TRIGGER_MSG,
                      table_id_ext,
                      nq_timeout) == OK)
  {
      ProcessSectionHeader(section, &bits_processed, &section_header);

      do
      {
        if(section_header.section_num != i)
        {
          bits_processed = 0;
          LocateSection(&access, i, &section);
          ProcessSectionHeader(section, &bits_processed, &section_header);
        }

        /* Skip over the Map Loop */
        bits_processed += NDS_TRIG_TABLE_MAP_LOOP_VERSION_LEN;

        num_of_maps = ULRetrieveShortFromSection(section,
                                                 &bits_processed);

        bits_processed += (ULONG)(num_of_maps * NDS_TRIG_TABLE_MAP_LOOP_LEN);

        /* Now for the triggers */
        trigger_loop_version = ULRetrieveLongFromSection(section,
                                                         &bits_processed);

        if(trigger_loop_version < *p_trigger_loop_version)
        {
          *p_highest_trigger_id = 0;
        }

        *p_trigger_loop_version = trigger_loop_version;

        triggers_in_section = ULRetrieveShortFromSection(section,
                                                         &bits_processed);

        for(j=0;j<triggers_in_section;j++)
        {
          compare_id = ULRetrieveLongFromSection(section,
                                                 &bits_processed);

          bits_processed += NDS_TRIG_TABLE_ONE_RESERVED_BIT_LEN +
                            NDS_TRIG_TABLE_CONTENT_ID_LEN +
                            NDS_TRIG_TABLE_TRIGGER_QUALIFIER_LEN;

          trigger_id_len = ULRetrieveByteFromSection(section,
                                                     &bits_processed);

          bits_processed += (ULONG)(trigger_id_len *
                            NDS_TRIG_TABLE_TRIGGER_NAME_CHAR_LEN);

          /* retrieve a byte for the 7 bits needed */
          trigger_type = ULRetrieveByteFromSection(section,
                                                   &bits_processed);

          trigger_type &= NDS_TRIG_TABLE_TRIGGER_TYPE_MASK;

          trigger_type = trigger_type >> NDS_TRIG_TABLE_TRIGGER_TYPE_ROTATE;

          /* Now check if the trigger version is correct */
          if((compare_id >= *p_highest_trigger_id) &&
             (trigger_type == ATVEF))
          {
            *p_highest_trigger_id = compare_id;
             number_of_atvef_triggers++;
          }

          bits_processed += NDS_TRIG_TABLE_TRIGGER_NPT_VALUE_LEN - 1;

          payload_len = ULRetrieveByteFromSection(section,
                                                  &bits_processed);

          bits_processed += (ULONG)(NDS_TRIG_TABLE_TRIGGER_PAYLOAD_BYTE_LEN *
                            payload_len);

          *p_number_of_triggers = number_of_atvef_triggers;

        }
        i++;
      }
      while(i<=section_header.last_section_num);
      CloseTable(&access);
  }
  else
  {
    status = DSM_FAILED_TO_ACCESS_DATA;
  }

  return(status);
}

/*******************************************************************************
 *
 *  Function Name : SIENQGetAtvefTriggersFromTriggerTable
 *  Description   : This function retrieves triggers from the trigger table
 *
 *  Parameters    : USHORT trg_pid
 *                : USHORT table_id_ext
 *                : ATVEF_TRIGGER_DATA *p_trigger_data
 *                : USHORT *p_num_of_triggers_to_get
 *                : ULONG first_id_to_get
 *                : USHORT nq_timeout
 *
 *  Changes       : ATVEF_TRIGGER_DATA *p_trigger_data
 *                  USHORT *p_num_of_triggers_to_get,
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SIENQGetAtvefTriggersFromTriggerTable(USHORT trg_pid,
                                             USHORT table_id_ext,
                                             ATVEF_TRIGGER_DATA *p_trigger_data,
                                             USHORT *p_num_of_triggers_to_get,
                                             ULONG first_id_to_get,
                                             USHORT nq_timeout)
{
  DB_ACCESS_CONTROL access;
  DSMCC_SEC_HDR section_header;
  ULONG bits_processed = 0;
  ULONG compare_id;
  USHORT triggers_in_section;
  USHORT j = 0;
  USHORT num_of_maps;
  USHORT triggers_written = 0;
  STATUS status = OK;
  UBYTE trigger_id_len;
  UBYTE payload_len;
  UBYTE trigger_type;
  UBYTE i = 0;
  UBYTE *section;

  if (InitDsmccAccess(&access,
                      &section,
                      trg_pid,
                      NDS_TRIGGER_MSG,
                      table_id_ext,
                      nq_timeout) == OK)
  {
      ProcessSectionHeader(section, &bits_processed, &section_header);

      do
      {
        if(section_header.section_num != i)
        {
          bits_processed = 0;
          LocateSection(&access, i, &section);
          ProcessSectionHeader(section, &bits_processed, &section_header);
        }

        /* Skip over the Map Loop */
        bits_processed += NDS_TRIG_TABLE_MAP_LOOP_VERSION_LEN;

        num_of_maps = ULRetrieveShortFromSection(section,
                                                 &bits_processed);

        bits_processed += (ULONG)(num_of_maps * NDS_TRIG_TABLE_MAP_LOOP_LEN);

        /* Now for the triggers */
        bits_processed += NDS_TRIG_TABLE_TRIGGER_LOOP_VERSION_LEN;

        triggers_in_section = ULRetrieveShortFromSection(section,
                                                         &bits_processed);

        for(j=0;j<triggers_in_section;j++)
        {
          compare_id = ULRetrieveLongFromSection(section,
                                                 &bits_processed);

          bits_processed += NDS_TRIG_TABLE_ONE_RESERVED_BIT_LEN +
                            NDS_TRIG_TABLE_CONTENT_ID_LEN +
                            NDS_TRIG_TABLE_TRIGGER_QUALIFIER_LEN;

          trigger_id_len = ULRetrieveByteFromSection(section,
                                                     &bits_processed);

          bits_processed += (ULONG)(trigger_id_len *
                            NDS_TRIG_TABLE_TRIGGER_NAME_CHAR_LEN);

          /* retrieve a byte for the 7 bits needed */
          trigger_type = ULRetrieveByteFromSection(section,
                                                   &bits_processed);

          trigger_type &= NDS_TRIG_TABLE_TRIGGER_TYPE_MASK;

          trigger_type = trigger_type >> NDS_TRIG_TABLE_TRIGGER_TYPE_ROTATE;

          bits_processed += NDS_TRIG_TABLE_TRIGGER_NPT_VALUE_LEN - 1;

          payload_len = ULRetrieveByteFromSection(section,
                                                  &bits_processed);

          bits_processed += (ULONG)(NDS_TRIG_TABLE_TRIGGER_PAYLOAD_BYTE_LEN *
                            payload_len);

          /* Now if this is an ATVEF trigger of the correct version copy */
          if((compare_id >= first_id_to_get) &&
             (triggers_written < *p_num_of_triggers_to_get) &&
             (trigger_type == ATVEF))
          {
            p_trigger_data->version = compare_id;
            p_trigger_data->payload_len = payload_len;

            p_trigger_data++;
            triggers_written++;
          }
        }
        i++;
      }
      while(i<=section_header.last_section_num);

    /*Return the actual number of triggers discovered*/
    *p_num_of_triggers_to_get = triggers_written;
  }
  else
  {
    status = DSM_FAILED_TO_ACCESS_DATA;
  }

  CloseTable(&access);

  return(status);
}

/*******************************************************************************
 *
 *  Function Name : SIENQGetAtvefTriggerPayload
 *  Description   : This function will read a specific trigger from the trigger table
 *
 *  Parameters    : USHORT trg_pid
 *                : USHORT table_id_ext
 *                : ULONG trigger_id
 *                : UBYTE *ptr
 *                : UBYTE ptr_len
 *                : USHORT nq_timeout
 *
 *  Changes       : UBYTE *p_payload
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SIENQGetAtvefTriggerPayload(USHORT trg_pid,
                                   USHORT table_id_ext,
                                   ULONG trigger_id,
                                   UBYTE *ptr,
                                   UBYTE ptr_len,
                                   USHORT nq_timeout)
{
  DB_ACCESS_CONTROL access;
  DSMCC_SEC_HDR section_header;
  ULONG actual_offset;
  ULONG bits_processed = 0;
  ULONG compare_id;
  USHORT triggers_in_section;
  USHORT j = 0;
  USHORT num_of_maps;
  STATUS status = OK;
  UBYTE trigger_id_len;
  UBYTE payload_len;
  UBYTE trigger_type;
  UBYTE i = 0;
  UBYTE *section;
  UBYTE *too;
  UBYTE *from;

  if (InitDsmccAccess(&access,
                      &section,
                      trg_pid,
                      NDS_TRIGGER_MSG,
                      table_id_ext,
                      nq_timeout) == OK)
  {
      ProcessSectionHeader(section, &bits_processed, &section_header);

      do
      {
        if(section_header.section_num != i)
        {
          bits_processed = 0;
          LocateSection(&access, i, &section);
          ProcessSectionHeader(section, &bits_processed, &section_header);
        }

        /* Skip over the Map Loop */
        bits_processed += NDS_TRIG_TABLE_MAP_LOOP_VERSION_LEN;

        num_of_maps = ULRetrieveShortFromSection(section,
                                                 &bits_processed);

        bits_processed += (ULONG)(num_of_maps * NDS_TRIG_TABLE_MAP_LOOP_LEN);

        /* Now for the triggers */
        bits_processed += NDS_TRIG_TABLE_TRIGGER_LOOP_VERSION_LEN;

        triggers_in_section = ULRetrieveShortFromSection(section,
                                                         &bits_processed);

        for(j=0;j<triggers_in_section;j++)
        {
          compare_id = ULRetrieveLongFromSection(section,
                                                 &bits_processed);

          bits_processed += NDS_TRIG_TABLE_ONE_RESERVED_BIT_LEN +
                            NDS_TRIG_TABLE_CONTENT_ID_LEN +
                            NDS_TRIG_TABLE_TRIGGER_QUALIFIER_LEN;

          trigger_id_len = ULRetrieveByteFromSection(section,
                                                     &bits_processed);

          bits_processed += (ULONG)(trigger_id_len *
                            NDS_TRIG_TABLE_TRIGGER_NAME_CHAR_LEN);

          /* retrieve a byte for the 7 bits needed */
          trigger_type = ULRetrieveByteFromSection(section,
                                                   &bits_processed);

          trigger_type &= NDS_TRIG_TABLE_TRIGGER_TYPE_MASK;

          trigger_type = trigger_type >> NDS_TRIG_TABLE_TRIGGER_TYPE_ROTATE;

          bits_processed += NDS_TRIG_TABLE_TRIGGER_NPT_VALUE_LEN - 1;

          payload_len = ULRetrieveByteFromSection(section,
                                                  &bits_processed);

          if((trigger_id == compare_id) &&
             (trigger_type == ATVEF))
          {
            actual_offset = bits_processed >> BITS_TO_BYTES;
            too = ptr;
            from = &section[actual_offset];

            memcpy((void *)too,
                   (void *)from,
                   ptr_len);

            /* set i to break the do-while loop */
            i = section_header.last_section_num;
            /* break the for loop */
            break;
          }

          bits_processed += (ULONG)(NDS_TRIG_TABLE_TRIGGER_PAYLOAD_BYTE_LEN *
                             payload_len);
        }
        i++;
      }
      while(i<=section_header.last_section_num);
  }
  else
  {
    status = DSM_FAILED_TO_ACCESS_DATA;
  }

  CloseTable(&access);

  return(status);
}
