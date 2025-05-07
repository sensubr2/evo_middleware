/*****************************************************************************
*  Copyright (c) 2008       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.0
*  Task/Module Name    :  DBMAN: Multioffer event table.
*  File Name           :  moevent.c
*  Author              :  Saravanan V
*  Originated          :  11/02/08
*
*  Description         :  Functions related to multioffer event table handling - parsing,
                       :  storing, and data retrival are in this file.
*
******************************************************************************/

/* ANSI includes */
#include <ctype.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "database.h"
#include "crcommon.h"
#include "enqutils.h"
#include "xt_t048.h"
#include "sienq.h"
#include "si_nq.h"
#include "dvb.h"
#include "rtc.h"
#include "coredbg.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "moevent.h"
#include "mocontrol.h"

#ifdef PPV_MULTIOFFER_SUPPORT

static STATUS MOEvent_GetServiceIndexFromSL( const DVB_EVENT_REF  *event_reference, USHORT  *service_index );
static STATUS MOEvent_GetOfferIndexFromEventSubtable( USHORT event_id, USHORT service_index_to_search,
                                                      MOE_SUBTABLE_INFO *moe_subtable_to_search, USHORT *offer_index );
static STATUS MOEvent_StoreSubtableRecord( const MOE_SECTION_INFO *moe_section_info, const USHORT subtable_id, const UBYTE section_number );
static STATUS MOEvent_StoreServiceLocator ( const USHORT numRecordsToStore, const MOE_SERVICE_INFO *slRecordsToStore );
static BOOLEAN MOEvent_IsThisSectionStored(  UBYTE* moe_section );
static void MOEvent_FindRecordSlot(const DVB_EVENT_REF  *event_reference, USHORT *subtable_slot);

extern TAG moffer_data_partition_tag;
static MOE_EVENT_SERVICE_HEADER_INFO f_moe_event_service_header = { 0 };
static MEMORY_TAG f_mtag_event_info_buffer = NULL, f_mtag_service_locator_buffer = NULL; /* These two buffers are allocated once and used for temporary storage */

/**********************************************************************************
*
*  Function Name : ParseMoeSection
*  Description   : This function is used to parse the Multi PPV event section after
*                : it has been acquired. Event information, service information and
*                : subtable related information are cached.
*                :
*                : Storage Procedure
*                : ----------------
*                : 1. Allocate memory to store 256 events per subtable records ( Refer Spec - ASR-REQ-034 )
*                : 2. Each event subtable has unique subtable_id and each subtable record can hold
*                :    only one unique event subtable information.
*                : 3. A event subtable can have maximum of 8 sections (Refer Spec - ASR-REQ-034)
*                :
*  Parameters    : UBYTE* moe_section
*  Changes       : None.
*  Returns       : Number of MOE sections stored.
*
************************************************************************************/
USHORT ParseMoeSection ( UBYTE* moe_section )
{
    STATUS status=NOT_OK;

   if ( !MOEvent_IsThisSectionStored( moe_section))
   {
        /* This section is not processed and stored, process and store it now */
        USHORT bytes_proc, common_desc_length, common_desc_byteproc = 0, sl_desc_proc =0,event_desc_length,
                 subtable_id, numServiceLocatorsExtracted = 0, numEventInfoExtracted = 0;

        MOE_SECTION_INFO moeSectionInfo = { 0 };
        MOE_SERVICE_INFO *slBufferBase = NULL;
        MOE_EVENT_INFO *evInfoBufferBase = NULL;

        const ULONG end_of_section = ((((moe_section [1] & (ULONG)SI_LOWER_NIBBLE_MASK ) *
                                         (ULONG)BYTE_OFFSET) + moe_section [2]) - LEN_CRC + LEN_SEC_START);

        /* Extract the subtable version and subtable id and also initialize section info*/
        subtable_id = (( moe_section [3] << 8 ) | moe_section [4] );
        moeSectionInfo.NumOfEvents = 0;
        moeSectionInfo.NumofServices = 0;
        moeSectionInfo.section_number = moe_section[6];
        moeSectionInfo.mtag_event_info_list = NULL;
        moeSectionInfo.mtag_service_index_list = NULL;
        moeSectionInfo.mtag_next_section = NULL;

        /* Lock the local buffers to copy the service locator and event info used for table parsing */
        status = CMIMemoryLockInPartition( moffer_data_partition_tag, f_mtag_service_locator_buffer, (void **)&slBufferBase);
        status = CMIMemoryLockInPartition( moffer_data_partition_tag, f_mtag_event_info_buffer, (void **)&evInfoBufferBase);

        bytes_proc = MOE_SECTION_HEADER_SIZE;
        common_desc_length = (((moe_section [bytes_proc] & (ULONG)SI_LOWER_NIBBLE_MASK ) * (ULONG)BYTE_OFFSET) + moe_section [ bytes_proc+ 1]);
        MOE_PARSE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMoeSection", "subtable_id [%d], end_of_section [%d] cm_desc_len[%d]", subtable_id, end_of_section, common_desc_length ));

        bytes_proc += 2;

        /* Process PPV Service Location Descriptor (PPV_Service_Location_descriptor())*/
        while ( common_desc_byteproc < common_desc_length )
        {
            if ( moe_section [ bytes_proc + common_desc_byteproc] == DT_MOE_SERVICE_LOCATION )
            {
                UBYTE *moe_service_desc = &moe_section [ bytes_proc + common_desc_byteproc];

                while ( sl_desc_proc < moe_service_desc [1] )
                {
                    slBufferBase[ numServiceLocatorsExtracted ].service_index		 = (moe_service_desc [sl_desc_proc + 2] << 8) | moe_service_desc [sl_desc_proc + 3];
                    slBufferBase[ numServiceLocatorsExtracted ].original_network_id = (moe_service_desc [sl_desc_proc + 4] << 8) | moe_service_desc [sl_desc_proc + 5];
                    slBufferBase[ numServiceLocatorsExtracted ].transport_stream_id = (moe_service_desc [sl_desc_proc + 6] << 8) | moe_service_desc [sl_desc_proc + 7];
                    slBufferBase[ numServiceLocatorsExtracted ].service_id			 = (moe_service_desc [sl_desc_proc + 8] << 8) | moe_service_desc [sl_desc_proc + 9];

                    MOE_PARSE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMoeSection", "MOE SERVICE DESC[Tag:0x%02x Len:%d sidx:%d oid:0x%04x tsid:0x%04x sid:0x%04x]",
                                                                                                        moe_service_desc [0],
                                                                                                        moe_service_desc [1],
                                                                                                        slBufferBase[ numServiceLocatorsExtracted ].service_index,
                                                                                                        slBufferBase[ numServiceLocatorsExtracted ].original_network_id,
                                                                                                        slBufferBase[ numServiceLocatorsExtracted ].transport_stream_id,
                                                                                                        slBufferBase[ numServiceLocatorsExtracted ].service_id ));
                    ++numServiceLocatorsExtracted;
                    sl_desc_proc += sizeof (MOE_SERVICE_INFO);
                }
                common_desc_byteproc += moe_service_desc [1];
            }
            ++common_desc_byteproc;
        }

        /* common descriptor data has been processed, so add this length in processed bytes */
        bytes_proc += common_desc_length;

        /* Process */
        while ( bytes_proc < end_of_section )
        {
            evInfoBufferBase[numEventInfoExtracted].event_index = ( moe_section [ bytes_proc + 1] << 8 ) | moe_section [ bytes_proc + 2];
            event_desc_length = (((moe_section [bytes_proc + 3] & (ULONG)SI_LOWER_NIBBLE_MASK ) * (ULONG)BYTE_OFFSET) + moe_section [bytes_proc + 4]);

            if ( moe_section [ bytes_proc + EVENT_INDEX_INFO_LENGHT ] == DT_MOE_EVENT_INFO )
            {
                UBYTE *moe_event_info_desc = &moe_section [ bytes_proc + EVENT_INDEX_INFO_LENGHT ];

                evInfoBufferBase[numEventInfoExtracted].base_offer_index = ( moe_event_info_desc [9] << 8 ) | moe_event_info_desc [10];
                evInfoBufferBase[numEventInfoExtracted].service_index = ( moe_event_info_desc [11] << 8 ) | moe_event_info_desc [12];
                evInfoBufferBase[numEventInfoExtracted].event_id = ( moe_event_info_desc [13] << 8 ) | moe_event_info_desc [14];

                MOE_PARSE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMoeSection", "DT_MOE_EVENT_INFO [Tag:0x%02x Len:%d Eidx:%d boidx:%d sidx:%d eid:%d ]",
                                                                                           moe_event_info_desc [0],
                                                                                           moe_event_info_desc [1],
                                                                                           evInfoBufferBase[numEventInfoExtracted].event_index,
                                                                                           evInfoBufferBase[numEventInfoExtracted].base_offer_index,
                                                                                           evInfoBufferBase[numEventInfoExtracted].service_index,
                                                                                           evInfoBufferBase[numEventInfoExtracted].event_id ));
                ++numEventInfoExtracted;

                if ( numEventInfoExtracted >= MOE_MAX_EVENT_INFO_PER_SUBTABLE )
                {
                    /* The current stream does not follow the spec ASR-REQ-034. This condition will be removed */
                    break;
                }

            }
            bytes_proc += ( event_desc_length + EVENT_INDEX_INFO_LENGHT );
        }

        if ( numServiceLocatorsExtracted > 0 )
        {
             /* allocate memory to store the service index and update the service locator table also */
             if ( CMIMemoryRequestInPartition( moffer_data_partition_tag, &moeSectionInfo.mtag_service_index_list,
                                                             NO_DISCARD, numServiceLocatorsExtracted * sizeof( USHORT) ) == OK )
             {
                USHORT *serviceIndexBase = NULL, index_counter;
                   if ( CMIMemoryLockInPartition( moffer_data_partition_tag, moeSectionInfo.mtag_service_index_list, (void **)&serviceIndexBase) == OK )
                    {
                       /* Copy the service indexs */
                       for ( index_counter = 0; index_counter < numServiceLocatorsExtracted; ++index_counter )
                       {
                          serviceIndexBase[index_counter] = slBufferBase[index_counter].service_index;
                       }
                       CMIMemoryUnlockInPartition( moffer_data_partition_tag, moeSectionInfo.mtag_service_index_list );
                       moeSectionInfo.NumofServices = numServiceLocatorsExtracted;
                    }
             }
             MOE_PARSE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMoeSection","NumServiceLocatorsExtracted [ %d ] ", numServiceLocatorsExtracted));
             /* Also update service locator table */
             MOEvent_StoreServiceLocator( numServiceLocatorsExtracted, slBufferBase );
        }

        if ( numEventInfoExtracted > 0 )
        {
            /* allocate memory to store the event info this subtable */
            if ( CMIMemoryRequestInPartition( moffer_data_partition_tag, &moeSectionInfo.mtag_event_info_list,
                                                         NO_DISCARD, numEventInfoExtracted * sizeof( MOE_EVENT_INFO ) ) == OK )
            {
                MOE_EVENT_INFO *eventInfoBase = NULL;
                   if ( CMIMemoryLockInPartition( moffer_data_partition_tag, moeSectionInfo.mtag_event_info_list, (void **)&eventInfoBase) == OK )
                   {
                       memcpy( (MOE_EVENT_INFO*)eventInfoBase, (MOE_EVENT_INFO*)evInfoBufferBase, numEventInfoExtracted * sizeof(MOE_EVENT_INFO));
                          CMIMemoryUnlockInPartition( moffer_data_partition_tag, moeSectionInfo.mtag_event_info_list );
                          moeSectionInfo.NumOfEvents = numEventInfoExtracted;
                   }
            }

            MOE_PARSE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMoeSection","NumEventInfoExtracted [ %d ] ", numEventInfoExtracted));
        }
        /* Received a complete subtable record and store it now */
        MOEvent_StoreSubtableRecord( &moeSectionInfo,  subtable_id, moe_section [6] );

        /* Unlock the service locator and event info buffer used for table parsing */
        status = CMIMemoryUnlockInPartition( moffer_data_partition_tag, f_mtag_service_locator_buffer );
        status = CMIMemoryUnlockInPartition( moffer_data_partition_tag, f_mtag_event_info_buffer );
    }
    else
    {
      MOE_PARSE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMoeSection", "Section already stored subtable_id[%d] section_number",
                                                                           (( moe_section [3] << 8 ) | moe_section [4] ),
                                                                            moe_section [6] ));
    }
    return(f_moe_event_service_header.numMoeSectionsStored);
}


/**********************************************************************************
*
*  Function Name : MOEvent_IsThisSectionStored()
*  Description   : This function checks the section received bitmask of the event
*                : subtable and returns the status. If the status FALSE, then the
*                : received section will be processed, otherwise the section is already
*                : processed and stored. So just ignore that.
*
*  Parameters    : UBYTE* moe_section
*  Changes       : None.
*                :
*  Returns       : TRUE- If the section is already processed and stored.
*                : FALSE - If this section is not yet processed
************************************************************************************/
static BOOLEAN MOEvent_IsThisSectionStored( UBYTE* moe_section )
{
   BOOLEAN ret_val = FALSE;

   USHORT subtable_id = ((( moe_section [3] << 8 ) | moe_section [4] ) / MAX_NUM_EVENTS_PER_SUBTABLE );
   UBYTE  section_number = moe_section [6];

   if ( ( f_moe_event_service_header.mtag_event_subtable != NULL ) &&
        ( subtable_id < MAX_NUM_EVENTS_PER_SUBTABLE ))
   {
      MOE_SUBTABLE_INFO *moe_subtable_record_base = NULL;

      if ( CMIMemoryLockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_event_subtable, (void **)&moe_subtable_record_base )== OK  )
      {
         if ( moe_subtable_record_base )
         {
            ret_val = (( moe_subtable_record_base[ subtable_id ].section_stored_mask & ( 1 << section_number )) >> section_number );
         }
         CMIMemoryUnlockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_event_subtable );
      }
   }
   return (ret_val);
}


/**********************************************************************************
*
*  Function Name : MOEvent_AllocateEventServiceDatabaseMemory
*  Description   : This function is used to allocate memory for caching service information.
*
*  Parameters    : const USHORT numOfSubtableRecords - Number of service information
*                : that should be stored.
*  Changes       : f_moe_event_service_header(global variable).
*  Returns       : STATUS.
*
************************************************************************************/
STATUS MOEvent_AllocateEventServiceDatabaseMemory ( const USHORT numOfSubtableRecords )
{
   STATUS status;

   f_moe_event_service_header.numMoeSectionsStored = 0;
   f_moe_event_service_header.numOfServiceLocatorsStored = 0;
   f_moe_event_service_header.maxNumOfSubTables = 0;
   f_moe_event_service_header.maxNumOfServiceLocators = 0;

   f_moe_event_service_header.mtag_service_locator = NULL;
   f_moe_event_service_header.mtag_event_subtable = NULL;


   /* Allocate memory to cache the service locator records*/
   status = CMIMemoryRequestInPartition( moffer_data_partition_tag,
                                         &f_moe_event_service_header.mtag_service_locator,
                                         NO_DISCARD,
                                         MAX_PPV_MO_SEVICES * sizeof (MOE_SERVICE_INFO) );

   if ( status == OK )
   {
      MOE_SERVICE_INFO  *slBase = NULL;

      /* Service Locator Storage fields and the data area */
      f_moe_event_service_header.maxNumOfServiceLocators = MAX_PPV_MO_SEVICES;
      f_moe_event_service_header.numOfServiceLocatorsStored = 0;

      if ( CMIMemoryLockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_service_locator, (void **)&slBase )== OK  )
      {
         /* This FF initialization is intentionally done and used during storage */
         memset ( (MOE_SERVICE_INFO*)slBase, 0xFF,  f_moe_event_service_header.maxNumOfServiceLocators * sizeof( MOE_SERVICE_INFO ) );
         CMIMemoryUnlockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_service_locator );
      }
   }

   /* Allocate memory to cache the subtable records */
   status = CMIMemoryRequestInPartition( moffer_data_partition_tag,
                                         &f_moe_event_service_header.mtag_event_subtable,
                                         NO_DISCARD,
                                         numOfSubtableRecords * sizeof (MOE_SERVICE_INFO) );
   if ( status == OK )
   {
      MOE_SUBTABLE_INFO *moe_subtable_record_base = NULL;

      f_moe_event_service_header.maxNumOfSubTables = numOfSubtableRecords;
      f_moe_event_service_header.numMoeSectionsStored = 0;

      if ( CMIMemoryLockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_event_subtable, (void **)&moe_subtable_record_base )== OK  )
      {
         memset ( (MOE_SUBTABLE_INFO*)moe_subtable_record_base, 0x00,  MAX_NUM_EVENTS_PER_SUBTABLE * sizeof( MOE_SUBTABLE_INFO ) );
         CMIMemoryUnlockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_event_subtable );
      }
   }

   MOE_MEM_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_AllocateEventServiceDatabaseMemory", "CMIMemoryRequestInPartition status[%d]", status ));


   /* Allocate these two buffers once for temporary usage during parsing, this will be resued always */
    status = CMIMemoryRequestInPartition( moffer_data_partition_tag,
                                          &f_mtag_service_locator_buffer,
                                          NO_DISCARD,
                                          MOE_MAX_SERVICE_LOCATOR_PER_SUBTABLE * sizeof (MOE_SERVICE_INFO) );

    status = CMIMemoryRequestInPartition( moffer_data_partition_tag,
                                          &f_mtag_event_info_buffer,
                                          NO_DISCARD,
                                          MOE_MAX_EVENT_INFO_PER_SUBTABLE * sizeof (MOE_EVENT_INFO) );
    return (status);
}

/* This routine supports hour difference only if the event is in period of 2 months
from current time */
static void MOEvent_GetHourDiffBWTimes( TIME_DATE event_date, TIME_DATE current_date,
            SHORT *hour_difference)
{
   USHORT days_difference = 0;
   USHORT event_year;
   UBYTE event_month, event_day;
   USHORT current_year;
   UBYTE current_month, current_day;
   UBYTE days_in_months[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
   UBYTE days_in_current_month = 0;

   /* Get day, month and year from MJD */
   MjdToYMD(event_date.date, &event_year, &event_month, &event_day);
   MjdToYMD(current_date.date, &current_year, &current_month, &current_day);

   event_month += 1; /* Actual month values 0 - 11 */
   event_year += 1900;

   current_month += 1; /* Actual month values 0 - 11 */
   current_year += 1900 ; /* As per DVB Spec */

   MOE_STORAGE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_GetHourDiffBWTimes", "cur_date[%d-%d-%d], event_date[%d-%d-%d] Time[%u]", current_day, current_month, current_year, event_day,
                                                                                                        event_month, event_year, event_date.time ));


   /* We always assume that the event starts after 00:00. If the event starts before 00:00
      hour_difference should be 0 so that we can search in the 0th record slot as per SPEC
      ASR REQ 034 */

   /* Event can start on previous day */
   if (((event_day == (current_day -1)) && (event_month == current_month)) ||
      ((current_day == 1) && ( event_month == 12) && ( current_month == 1))||
      ((event_month < current_month) && (event_year == current_year)))
   {
      *hour_difference = 0;
   }

   /* The event can start on same day */
   else if ((event_day == current_day) && (event_month == current_month))
   {
      *hour_difference = (int)((event_date.time)/3600);
   }

   /* Event can start after few day(s) */
   else
   {
      /* events can be in same month */
      if (event_month == current_month)
      {
         days_difference = event_day - current_day;
      }
      /* events can be in different months but in same year*/
      else if((event_month < current_month))
      {
         /* Check if the current month is Feb and is it a leap year */
         if ((current_month == 2))
         {
            if ((current_year % 4) == 0) /* Check if the year is divisible by 4 */
            {
               /* If year is divisible by 100, it shouuld be divisible by 400 to become leap year */
               if ((current_year % 100) == 0)
               {
                  if ((current_year % 400) == 0)
                  {
                     days_in_current_month = 29;
                  }
                  else
                  {
                     days_in_current_month = 28;
                  }
               }
               else /* Not divisible by 100 */
               {
                  days_in_current_month = 29;
               }
            }
            else
            {
               days_in_current_month = 28;
            }
         }
         /* Current month is not February */
         else
         {
            if ((current_month >=1) && (current_month <=12))
            {
               days_in_current_month = days_in_months[current_month - 1];
            }
         }
         days_difference = days_in_current_month - current_day + event_day;
      }

      /* events are in two different years. This implies month change DEC <=> JAN */
      else
      {
         days_in_current_month = 31;
         days_difference = days_in_current_month - current_day + event_day;
      }
      *hour_difference = (days_difference * HOURS_PER_DAY) + (int)((event_date.time)/3600);
   }
}

/**********************************************************************************
*
*  Function Name : MOEvent_RetreiveOfferIndex
*  Description   : This function is used to retrieive base offer index for the given
*                : event reference.
*
*  Parameters    : const DVB_EVENT_REF  *event_reference - Holds event information.
*                : USHORT  *offer_index - Holds base offer index.
*  Changes       : *offer_index - Holds base offer index.
*  Returns       : STATUS.
*
************************************************************************************/
static void MOEvent_FindRecordSlot(const DVB_EVENT_REF  *event_reference, USHORT *subtable_slot)
{
   GENRE_SCH_GRID_EVENT event_info = { 0 };
   TIME_DATE current_date, event_date;
   SHORT hour_difference = 0;
   NDS_TIME nds_time;
   STATUS status = NOT_OK;

   /* Get the start time of the event based on the event reference */
   status = ProcessSchGetEventInfoByEventId( (DVB_EVENT_REF *)event_reference, &event_info, 0);
   if (status == OK)
   {
      /* Get current time and date */
      GetUtcNdsCurrentTime(&nds_time);

      current_date.date = nds_time.mjd;
      current_date.time = nds_time.mutc;
      event_date.date = event_info.event_start_day;
      event_date.time = event_info.event_start_time;
      MOE_STORAGE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_FindRecordSlot", "START DAY[%x] START TIME[%d]", event_date.date,event_date.time));
      MOEvent_GetHourDiffBWTimes(event_date, current_date, &hour_difference);
      if(hour_difference < 0)
      {
         *subtable_slot = 0;
      }
      else
      {
         *subtable_slot = hour_difference + 1;
      }
   }
   if ((status == NOT_OK) || (*subtable_slot > MOE_MAX_EVENT_SUBTABLE))
   {
      *subtable_slot = MOE_MAX_EVENT_SUBTABLE;
   }
   MOE_STORAGE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_FindRecordSlot", "hour_difference[ %d ]", hour_difference));
}

/**********************************************************************************
*
*  Function Name : MOEvent_RetreiveOfferIndex
*  Description   : This function is used to retrieive base offer index for the given
*                : event reference.
*
*  Parameters    : const DVB_EVENT_REF  *event_reference - Holds event information.
*                : USHORT  *offer_index - Holds base offer index.
*  Changes       : *offer_index - Holds base offer index.
*  Returns       : STATUS.
*
************************************************************************************/
STATUS MOEvent_RetreiveOfferIndex ( const DVB_EVENT_REF  *event_reference, USHORT  *offer_index  )
{
   USHORT service_index;
   STATUS status = NOT_OK;

   if ((event_reference != NULL) && (offer_index != NULL))
   {
      *offer_index = MO_INVALID_INDEX;
      /*
       * 1.Search in service locator table to get the service index
       * 2.After getting valid service index, get event time for the event
       *    and identify the moe subtable based the event time.
       *    eg: event is 00.45 means first subtable
       * 3.Serach the service_index the in all moe section of this subtable,
       *   once the service index is found, search for the event ID in all
       *   moe section of this subtable which has this service index
       *
       */
      MOEvent_GetServiceIndexFromSL ( event_reference, &service_index );
      MOE_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_RetreiveOfferIndex","Event ID[%d] service_index: [ %u ]",
                        event_reference->event_id, service_index));
      if ( service_index != MO_INVALID_INDEX )
      {
         /* Service exists in the SL list, now search for the given event_id in the subtable */
         if ( f_moe_event_service_header.mtag_event_subtable != NULL )
         {
            MOE_SUBTABLE_INFO *moe_subtable_record_base = NULL;
            if ( CMIMemoryLockInPartition( moffer_data_partition_tag,
                                           f_moe_event_service_header.mtag_event_subtable,
                                           (void **)&moe_subtable_record_base )== OK  )
            {
               USHORT subtable_slot = MOE_MAX_EVENT_SUBTABLE;

               MOEvent_FindRecordSlot(event_reference, &subtable_slot);
               MOE_STORAGE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_RetreiveOfferIndex", "subtable_slot[ %d ]", subtable_slot));


               if ( subtable_slot < MOE_MAX_EVENT_SUBTABLE ) /* 0 to 255 subtable is the max */
               {
                  if( moe_subtable_record_base[ subtable_slot ].mtag_section_head != NULL )
                  {
                     MOEvent_GetOfferIndexFromEventSubtable( event_reference->event_id,
                                                             service_index,
                                                             &moe_subtable_record_base[ subtable_slot ],
                                                             offer_index );
                  MOE_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_RetreiveOfferIndex","Base offer index[ %d ]", *offer_index));
                     status = OK;
                  }
               }
               CMIMemoryUnlockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_event_subtable );
            }
         }
      }
   }
   return (status);
}

/**********************************************************************************
*
*  Function Name : MOEvent_GetServiceIDXAndDVBEventIDByEventIDX
*  Description   : This function is used to retrieive service index and DVB event ID
*                : based on event index.
*                :
*  Parameters    : USHORT event_index_to_search - event index to be searched.
*                : USHORT* sidx_DVB_eid_pair - This pair holds .
*  Changes       : *offer_index - Holds base offer index.
*  Returns       : STATUS.
*
************************************************************************************/
void MOEvent_GetServiceIDXAndDVBEventIDByEventIDX( USHORT event_index_to_search, MOE_EID_SIDX* sidx_dvb_eid_pair, USHORT *local_event_count)
{
   USHORT index_counter;
   USHORT service_index_found = MO_INVALID_INDEX, dvb_event_id_found = MO_INVALID;
   BOOLEAN event_index_details_found = FALSE;

   if ( f_moe_event_service_header.mtag_event_subtable != NULL )
   {
      MOE_SUBTABLE_INFO *moe_subtable_record_base = NULL;
      if ( CMIMemoryLockInPartition( moffer_data_partition_tag,
                                     f_moe_event_service_header.mtag_event_subtable,
                                     (void **)&moe_subtable_record_base )== OK  )
      {
         USHORT subtable_slot = event_index_to_search >> 8;
         MOE_SUBTABLE_INFO moe_subtable_to_search = moe_subtable_record_base[subtable_slot];
         if ( moe_subtable_to_search.mtag_section_head != NULL )
         {
            MEMORY_TAG  next_section_tag = NULL;
            MOE_SECTION_INFO *moe_loc_section_info = NULL; /* used only for traversing */
            next_section_tag = moe_subtable_to_search.mtag_section_head;
            while(( next_section_tag != NULL ) && (event_index_details_found == FALSE))
            {
               if ( CMIMemoryLockInPartition( moffer_data_partition_tag,
                                              next_section_tag,
                                              (void **)&moe_loc_section_info )== OK  )
               {
                  /* update the next section tag and unlock this current one*/
                  MEMORY_TAG  mtag_old_to_unlock = NULL;
                  MOE_EVENT_INFO *eventInfoBase = NULL;
                  if ( moe_loc_section_info->mtag_event_info_list != NULL )
                  {
                     if ( CMIMemoryLockInPartition( moffer_data_partition_tag,
                          moe_loc_section_info->mtag_event_info_list,
                          (void **)&eventInfoBase) == OK )
                     {
                         for ( index_counter = 0; index_counter < moe_loc_section_info->NumOfEvents; ++index_counter )
                         {
                            if ( event_index_to_search == eventInfoBase[index_counter].event_index )
                            {
                               /* Store the service index and the dvb event id */
                               service_index_found = eventInfoBase[index_counter].service_index;
                               dvb_event_id_found = eventInfoBase[index_counter].event_id;
                               event_index_details_found = TRUE;
                               break;
                            }
                         }
                         CMIMemoryUnlockInPartition( moffer_data_partition_tag, moe_loc_section_info->mtag_event_info_list );
                     }
                  }

                  mtag_old_to_unlock = next_section_tag;
                  next_section_tag = moe_loc_section_info->mtag_next_section;
                  CMIMemoryUnlockInPartition( moffer_data_partition_tag, mtag_old_to_unlock );
                  moe_loc_section_info = NULL;
               }
            }
         }
         CMIMemoryUnlockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_event_subtable );
      }
   }
   if ((sidx_dvb_eid_pair != NULL) && (event_index_details_found == TRUE))
   {
      sidx_dvb_eid_pair->service_index = service_index_found;
      sidx_dvb_eid_pair->event_id = dvb_event_id_found;
      (*local_event_count)++;
      MOE_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "MOEvent_GetServiceIDXAndDVBEventIDByEventIDX","Event Index[%d] Service Index[%d] DVB event ID[%d] local_event_count[%d]", event_index_to_search,
         sidx_dvb_eid_pair->service_index, sidx_dvb_eid_pair->event_id, (*local_event_count)));
   }
}


/**********************************************************************************
*
*  Function Name : MOEvent_GetDistinctServices
*  Description   : Given the array of MOE_EID_SIDX, this function stores distinct
*                : service indexes that appear in the MOE_EID_SIDX array.
*  Parameters    : MOE_EID_SIDX *moe_event_reference - array of DVB event id and
*                :   service index pairs.
*                : USHORT *service_indexes_buffer - Buffer to store distinct
*                :   service indexes alone.
*                : USHORT event_count - Number of events in MOE_EID_SIDX array
*                : USHORT *number_of_diff_services - Number of different services
*                :   found in the MOE_EID_SIDX array.
*  Changes       : service_indexes_buffer, number_of_diff_services
*  Returns       : STATUS.
*
************************************************************************************/
void MOEvent_GetDistinctServices(MOE_EID_SIDX *moe_event_reference, USHORT *service_indexes_buffer,
                  USHORT event_count, USHORT *number_of_diff_services)
{
   USHORT event_loop_count;
   USHORT service_index_loop_count;
   BOOLEAN new_service_index_found;

   if ((number_of_diff_services != NULL) && (moe_event_reference != NULL) && (service_indexes_buffer != NULL))
   {
      *number_of_diff_services = 0; /* Right now this is done in caller too. There has to be atleast one service */
      for (event_loop_count = 0; event_loop_count < event_count; ++event_loop_count)
      {
         new_service_index_found = TRUE;
         for (service_index_loop_count = 0; service_index_loop_count < *number_of_diff_services; ++service_index_loop_count)
         {
            if (service_indexes_buffer[service_index_loop_count] == moe_event_reference[event_loop_count].service_index)
            {
               new_service_index_found = FALSE;
               break;
            }
         }
         if (new_service_index_found == TRUE)
         {
            /* We have a new service index */
            service_indexes_buffer[(*number_of_diff_services)] = moe_event_reference[event_loop_count].service_index;
            (*number_of_diff_services)++;
         }
      }
   }
}


/**********************************************************************************
*
*  Function Name : MOEvent_GetSerRefFromSerIndex
*  Description   : This function is used to retrieve service reference based in service index.
*
*  Parameters    : USHORT service_index - Service index
*                : DVB_SERVICE_REF *service_ref - service reference
*  Changes       : *service_ref - Holds the service index.
*  Returns       : STATUS.
*
************************************************************************************/
STATUS MOEvent_GetSerRefFromSerIndex( USHORT service_index, SERVICE_REF *service_ref )
{
   MOE_SERVICE_INFO  *slBase = NULL;
   UBYTE record_count;
   STATUS status = NOT_OK;
   if (service_ref != NULL)
   {
      if ( f_moe_event_service_header.mtag_service_locator != NULL )
      {
         if ( CMIMemoryLockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_service_locator, (void **)&slBase )== OK  )
         {
             for ( record_count = 0; record_count < f_moe_event_service_header.numOfServiceLocatorsStored; ++record_count )
             {
                if ( slBase[ record_count ].service_index == service_index )
                {
                   service_ref->service_id = slBase[ record_count ].service_id;
                   service_ref->transport_stream_id = slBase[ record_count ].transport_stream_id;
                   service_ref->original_network_id = slBase[ record_count ].original_network_id;
                   status = OK;
                   break;
                }
             }
             CMIMemoryUnlockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_service_locator );
         }
      }
   }
   return (status);
}

/**********************************************************************************
*
*  Function Name : MOEvent_GetServiceIndexFromSL
*  Description   : This function is used to retrieve service index based on service
*                : information available in event_reference.
*
*  Parameters    : const DVB_EVENT_REF  *event_reference - Holds event information.
*                : USHORT  *service_index - Holds service index.
*  Changes       : *service_index - Holds the service index.
*  Returns       : STATUS.
*
************************************************************************************/
static STATUS MOEvent_GetServiceIndexFromSL( const DVB_EVENT_REF  *event_reference, USHORT  *service_index  )
{
   MOE_SERVICE_INFO  *slBase = NULL;
   USHORT record_count;
   STATUS status = NOT_OK;
   if ( (event_reference != NULL) && (service_index != NULL ))
   {
      *service_index = MO_INVALID_INDEX;

      if ( f_moe_event_service_header.mtag_service_locator != NULL )
      {
         if ( CMIMemoryLockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_service_locator, (void **)&slBase )== OK  )
         {
             for ( record_count = 0; record_count < f_moe_event_service_header.numOfServiceLocatorsStored; ++record_count )
             {
                if ( ( slBase[ record_count ].service_id == event_reference->service_id ) &&
                     ( slBase[ record_count ].transport_stream_id == event_reference->transport_stream_id ) &&
                     ( slBase[ record_count ].original_network_id == event_reference->original_network_id ))
                {
                     *service_index = slBase[ record_count ].service_index;
                     status = OK;
                     break;
                }
             }
             CMIMemoryUnlockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_service_locator );
         }
      }
   }
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOEvent_GetOfferIndexFromEventSubtable
*  Description   : This function is used to retrieve base offer index based on event_id.
*
*  Parameters    : USHORT event_id - Event id of the event whose base offer has to be fetched.
*                : USHORT service_index_to_search - Service index to be searched.
*                : MOE_SUBTABLE_INFO *moe_subtable_to_search - Event subtable to be searched.
*                : USHORT *offer_index - Base offer index to be retrieved.
*  Changes       : *offer_index - Holds the base offer index.
*  Returns       : STATUS.
*
************************************************************************************/
static STATUS MOEvent_GetOfferIndexFromEventSubtable( USHORT event_id, USHORT service_index_to_search,
                                                      MOE_SUBTABLE_INFO *moe_subtable_to_search, USHORT *offer_index  )
{
   USHORT index_counter, service_index_found = MO_INVALID_INDEX;
   STATUS status = NOT_OK;
   if (moe_subtable_to_search != NULL && offer_index != NULL)
   {
      /* Search only the first section for service index availablity, Refer PPV multioffer Spec for more details */
      if ( moe_subtable_to_search->mtag_section_head != NULL )
      {
         MEMORY_TAG  next_section_tag = NULL;           /* used only for traversing */
         MOE_SECTION_INFO *moe_loc_section_info = NULL; /* used only for traversing */

         next_section_tag = moe_subtable_to_search->mtag_section_head;
         while( next_section_tag != NULL )
         {
            if ( CMIMemoryLockInPartition( moffer_data_partition_tag,
                                           next_section_tag,
                                           (void **)&moe_loc_section_info )== OK  )
            {
               /* update the next section tag and unlock this current one*/
               MEMORY_TAG  mtag_old_to_unlock = NULL;

               if ( ( moe_loc_section_info->mtag_service_index_list != NULL ) && ( moe_loc_section_info->section_number == 0 ) )
               {
                  USHORT *serviceIndexBase = NULL;
                  if ( CMIMemoryLockInPartition( moffer_data_partition_tag,
                       moe_loc_section_info->mtag_service_index_list,
                       (void **)&serviceIndexBase) == OK )
                  {
                      for ( index_counter = 0; index_counter < moe_loc_section_info->NumofServices; ++index_counter )
                      {
                         if ( service_index_to_search == serviceIndexBase[ index_counter ] )
                         {
                            /* This subtable has this service index, now search the event_id in subtable event_info */
                            service_index_found = service_index_to_search;
                            break;
                         }
                      }
                      CMIMemoryUnlockInPartition( moffer_data_partition_tag, moe_loc_section_info->mtag_service_index_list );
                  }
               }

               mtag_old_to_unlock = next_section_tag;
               next_section_tag = moe_loc_section_info->mtag_next_section;
               CMIMemoryUnlockInPartition( moffer_data_partition_tag, mtag_old_to_unlock );
               moe_loc_section_info = NULL;
            }
         }
      }

      /* Search the given event_id in all sections os this subtable, refer spec for more details */
      *offer_index = MO_INVALID_INDEX;
      if ( ( moe_subtable_to_search->mtag_section_head != NULL ) && ( service_index_found != MO_INVALID_INDEX ) )
      {
         MEMORY_TAG  next_section_tag = NULL;           /* used only for traversing */
         MOE_SECTION_INFO *moe_loc_section_info = NULL; /* used only for traversing */

         next_section_tag = moe_subtable_to_search->mtag_section_head;
         while( next_section_tag != NULL )
         {
            if ( CMIMemoryLockInPartition( moffer_data_partition_tag,
                                           next_section_tag,
                                           (void **)&moe_loc_section_info )== OK  )
            {
               /* update the next section tag and unlock this current one*/
               MEMORY_TAG  mtag_old_to_unlock = NULL;

               if ( ( service_index_found == service_index_to_search ) && ( moe_loc_section_info->mtag_event_info_list != NULL ))
               {
                   MOE_EVENT_INFO *eventInfoBase = NULL;
                   if ( CMIMemoryLockInPartition( moffer_data_partition_tag,
                                                 moe_loc_section_info->mtag_event_info_list,
                                                 (void **)&eventInfoBase) == OK )
                   {
                              /* Search for the event ID */
                      for ( index_counter = 0; index_counter < moe_loc_section_info->NumOfEvents; ++index_counter )
                      {
                         if ( ( event_id == eventInfoBase[ index_counter ].event_id ) &&
                              ( service_index_found == eventInfoBase[ index_counter ].service_index ))
                         {
                            *offer_index =  eventInfoBase[ index_counter ].base_offer_index;
                            status = OK;
                            break;
                         }
                      }
                      CMIMemoryUnlockInPartition( moffer_data_partition_tag, moe_loc_section_info->mtag_event_info_list );
                   }
               }

               mtag_old_to_unlock = next_section_tag;
               next_section_tag = moe_loc_section_info->mtag_next_section;
               CMIMemoryUnlockInPartition( moffer_data_partition_tag, mtag_old_to_unlock );
               moe_loc_section_info = NULL;

               if ( *offer_index != MO_INVALID_INDEX )
               {
                 /* found the base offer index, break from the loop*/
                  break;
               }
            }
         }
      }
   }
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOEvent_StoreSubtableRecord
*  Description   : This function is used to store the event subtable information.
*                :
*  Parameters    : const MOE_SUBTABLE_INFO *moe_subtable
*                :     - Event subtable to be stored.
*                : const USHORT subtable_id
*                :   - Subtable ID to access subtable slot
*                : const UBYTE section_number
*                :   - section number of the section to be stored
*                :
*  Changes       : None.
*  Returns       : STATUS.
*
************************************************************************************/
static STATUS MOEvent_StoreSubtableRecord( const MOE_SECTION_INFO *moe_section_info, const USHORT subtable_id, const UBYTE section_number )
{
   STATUS status = NOT_OK;
   if (moe_section_info != NULL)
   {
      if ( f_moe_event_service_header.mtag_event_subtable != NULL )
      {
         MEMORY_TAG  mtag_new_moe_section = NULL;
         MOE_SECTION_INFO *moe_new_section_info= NULL;
         MOE_SUBTABLE_INFO *moe_subtable_record_base = NULL;
         USHORT record_slot = ( subtable_id / MAX_NUM_EVENTS_PER_SUBTABLE );

         if ( CMIMemoryLockInPartition( moffer_data_partition_tag,
                         f_moe_event_service_header.mtag_event_subtable,
                         (void **)&moe_subtable_record_base )== OK  )
         {
            /*
            * 1.Allocate memory to store the moe_section_info and copy the content
            *   to the allocated memory
            *.2.Since the order of sections in record slot is of no importance, store any new
            *   section at the beginnning of record.
            * 3.Update the event subtable stored bitmask
            */
            if( CMIMemoryRequestInPartition( moffer_data_partition_tag,
                                  &mtag_new_moe_section ,
                                  NO_DISCARD,
                                  sizeof(MOE_SECTION_INFO)) == OK )
            {
               if ( CMIMemoryLockInPartition( moffer_data_partition_tag,
                                   mtag_new_moe_section,
                                   (void **)&moe_new_section_info ) == OK )
               {
                  memcpy ( moe_new_section_info, moe_section_info, sizeof(MOE_SECTION_INFO));
                  moe_new_section_info->mtag_next_section = moe_subtable_record_base[record_slot].mtag_section_head;
                  moe_subtable_record_base[record_slot].mtag_section_head = mtag_new_moe_section;
                  moe_subtable_record_base[record_slot].section_stored_mask |= (1 << section_number);
                  f_moe_event_service_header.numMoeSectionsStored += 1;
                  CMIMemoryUnlockInPartition( moffer_data_partition_tag, mtag_new_moe_section );
               }
            }
            CMIMemoryUnlockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_event_subtable );
         }
      }
   }
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOEvent_StoreServiceLocator
*  Description   : This function is used to store the service locator information.
*
*  Parameters    : const USHORT numRecordsToStore - Contains the number of service
*                : locators to be stored.
*                : const MOE_SERVICE_INFO *slRecordsToStore - Holds the service locator
*                : information which needs to be cached.
*  Changes       : None.
*  Returns       : STATUS.
*
************************************************************************************/
static STATUS MOEvent_StoreServiceLocator ( const USHORT numRecordsToStore, const MOE_SERVICE_INFO *slRecordsToStore )
{
   MOE_SERVICE_INFO  *slBase = NULL;
   USHORT record_count, search_count;
   STATUS status = NOT_OK;
   BOOLEAN bServiceLocatorAvilable = FALSE;

   if (slRecordsToStore != NULL)
   {
      /*
       * 1.Check whether given Service Locator records are already stored or not.
       * 2.If not, store this as a new entry otherwise ignore this entry
       */

      if ( CMIMemoryLockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_service_locator, (void **)&slBase )== OK  )
      {
          for ( record_count = 0; record_count < numRecordsToStore; ++record_count )
          {
             bServiceLocatorAvilable = FALSE;
             for ( search_count = 0; search_count < f_moe_event_service_header.numOfServiceLocatorsStored; ++search_count )
             {
                if ( slBase[ search_count ].service_index == slRecordsToStore[record_count].service_index )
                {
                    slBase[ search_count ].service_id = slRecordsToStore[record_count].service_id;
                    slBase[ search_count ].transport_stream_id = slRecordsToStore[record_count].transport_stream_id;
                    slBase[ search_count ].original_network_id = slRecordsToStore[record_count].original_network_id;
                    bServiceLocatorAvilable = TRUE;
                    break;
                }
                else if (( slBase[ search_count ].service_id == slRecordsToStore[record_count].service_id ) &&
                         ( slBase[ search_count ].transport_stream_id == slRecordsToStore[record_count].transport_stream_id ) &&
                         ( slBase[ search_count ].original_network_id == slRecordsToStore[record_count].original_network_id ))
                {
                     slBase[ search_count ].service_index = slRecordsToStore[record_count].service_index;
                     bServiceLocatorAvilable = TRUE;
                     break;
                }
                }

             if ( ( f_moe_event_service_header.numOfServiceLocatorsStored < f_moe_event_service_header.maxNumOfServiceLocators ) &&
                  ( bServiceLocatorAvilable == FALSE))
             {
                /* This is new record, so increase the record count by 1 and store the required data */
                memcpy ( (MOE_SERVICE_INFO*) &slBase[f_moe_event_service_header.numOfServiceLocatorsStored],
                         (MOE_SERVICE_INFO*) &slRecordsToStore[record_count], sizeof(MOE_SERVICE_INFO) );

                f_moe_event_service_header.numOfServiceLocatorsStored += 1;
                status = OK;
             }
          }
          CMIMemoryUnlockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_service_locator );
      }
   }
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOEvent_DeleteEventRecord
*  Description   : This function is used to delete a specific event record based on
*                : record number
*
*  Parameters    : const USHORT subtable_id - subtable id to get record slot.
*  Changes       : None.
*  Returns       : STATUS.
*
************************************************************************************/
STATUS MOEvent_DeleteEventRecord(const USHORT subtable_id )
{
   STATUS status = NOT_OK;
   USHORT num_section_deleted = 0;
   if ( subtable_id != MO_INVALID_SUBTABLE_ID )
   {
      MOE_SUBTABLE_INFO *moe_subtable_record_base = NULL;
      USHORT record_slot = ( subtable_id / MAX_NUM_EVENTS_PER_SUBTABLE );

      MOE_STORAGE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_DeleteEventRecord",  "1.Record Slot[%d]Sections Stored[%d]", record_slot,
                           f_moe_event_service_header.numMoeSectionsStored ));
      status = CMIMemoryLockInPartition( moffer_data_partition_tag,
               f_moe_event_service_header.mtag_event_subtable, (void**)&moe_subtable_record_base);
      if( (status == OK) && ( record_slot < MAX_NUM_EVENTS_PER_SUBTABLE ))
      {
         if( moe_subtable_record_base[record_slot].mtag_section_head != NULL )
         {

            MEMORY_TAG  next_section_tag = NULL;           /* used only for traversing */
            MOE_SECTION_INFO *moe_loc_section_info = NULL; /* used only for traversing */
            MEMORY_TAG  mtag_section_delete = NULL;

            next_section_tag = moe_subtable_record_base[record_slot].mtag_section_head;
            while( next_section_tag != NULL )
            {
               if ( CMIMemoryLockInPartition( moffer_data_partition_tag,
                                             next_section_tag,
                                             (void **)&moe_loc_section_info )== OK  )
               {
                  mtag_section_delete = NULL;
                  if( moe_loc_section_info->mtag_event_info_list != NULL )
                  {
                     status+= CMIMemoryReleaseInPartition( moffer_data_partition_tag, &moe_loc_section_info->mtag_event_info_list);
                  }

                  if( moe_loc_section_info->mtag_service_index_list != NULL )
                  {
                     status+= CMIMemoryReleaseInPartition( moffer_data_partition_tag, &moe_loc_section_info->mtag_service_index_list );
                  }

                  /* update the next section tag and release previous one*/
                  mtag_section_delete  =  next_section_tag;
                  next_section_tag =  moe_loc_section_info->mtag_next_section;

                  status+= CMIMemoryUnlockInPartition( moffer_data_partition_tag, mtag_section_delete );
                  status+= CMIMemoryReleaseInPartition( moffer_data_partition_tag, &mtag_section_delete );

                  moe_loc_section_info = NULL;
                  f_moe_event_service_header.numMoeSectionsStored -= 1; /* Decrement the section count by 1 */
                  num_section_deleted++;
               }
            }
            moe_subtable_record_base[record_slot].mtag_section_head = NULL;
            moe_subtable_record_base[record_slot].section_stored_mask = 0;
         }
         MOE_STORAGE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_DeleteEventRecord", "Sections Stored[%d] Sections Deleted In Current Subtable[%d]", f_moe_event_service_header.numMoeSectionsStored, num_section_deleted ));
         CMIMemoryUnlockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_event_subtable );
      }
   }
   if (status != OK)
   {
      status = NOT_OK;
   }
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOEvent_DeleteAllEventRecords
*  Description   : This function is used to delete all event records
*
*  Parameters    : None.
*  Changes       : None.
*  Returns       : STATUS.
*
************************************************************************************/
STATUS MOEvent_DeleteAllEventRecords(void)
{
   USHORT record_count;
   STATUS status = OK;
   if (f_moe_event_service_header.numMoeSectionsStored > 0)
   {
       for(record_count = 0; record_count < MAX_NUM_EVENTS_PER_SUBTABLE; ++record_count)
       {
          if ( MOEvent_DeleteEventRecord( record_count * MAX_NUM_EVENTS_PER_SUBTABLE ) != OK)
          {
             status = NOT_OK;
          }
       }
   }
   MOE_STORAGE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_DeleteAllEventRecords",  "Sections Stored[%d]", f_moe_event_service_header.numMoeSectionsStored ));
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOEvent_DeleteUpdatedEventRecords
*  Description   : This function is used to delete all updated records
*
*  Parameters    : None.
*  Changes       : None.
*  Returns       : STATUS.
*
************************************************************************************/
STATUS MOEvent_DeleteUpdatedEventRecords(void)
{
   USHORT bytecounter;
   USHORT subtable_id = MO_INVALID_SUBTABLE_ID;
   MO_SUBTABLE_COLLECTON_INFO mo_loc_collecton_info;
   STATUS status = OK;

   if (f_moe_event_service_header.numMoeSectionsStored > 0)
   {
       MOControl_GetSubtableCollectionInfo( &mo_loc_collecton_info );

       for( bytecounter = 0; bytecounter < MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE; ++bytecounter )
       {
          /* Traverse only if atleast one bit is set */
          if( mo_loc_collecton_info.event_subtable_update_flag_map[ bytecounter ] > 0 )
          {
             UBYTE bitcounter;
             for( bitcounter = 0; bitcounter < BITS_PER_BYTE; ++bitcounter )
             {
                if( mo_loc_collecton_info.event_subtable_update_flag_map[ bytecounter ] & ( 1 << bitcounter ))
                {
                   subtable_id = ( ( (( MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE - 1 - bytecounter ) * BITS_PER_BYTE) +
                                                                                        bitcounter ) * MAX_NUM_EVENTS_PER_SUBTABLE );

                   if ( MOEvent_DeleteEventRecord( subtable_id ) != OK)
                   {
                           status = NOT_OK;
                   }
                   MOE_STORAGE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_DeleteUpdatedEventRecords", "subtable_id[%d]", subtable_id ));
                }
             }
          }
       }
   }

   MOE_STORAGE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_DeleteUpdatedEventRecords",  "Sections Stored[%d]", f_moe_event_service_header.numMoeSectionsStored ));
   return (status);
}


#ifdef PPV_MULTIOFFER_TEST_DUMP
/**********************************************************************************
*
*  Function Name : MOEvent_DumpEventRecords
*  Description   : This function dumps the event records viz. service locators, event
*                : subtables, and events in each subtable that is cached.
*
*  Parameters    : None.
*  Changes       : None.
*  Returns       : STATUS.
*
************************************************************************************/
/* Only for Debugging purpose */
void MOEvent_DumpEventRecords ( void )
{
   /* Dump the service locator first */
   MOE_SERVICE_INFO  *slBase = NULL;
   USHORT record_count, record_number=0;
   static USHORT static_record_count = 0;
   USHORT event_count;
   MOE_SUBTABLE_INFO *moe_subtable_record_base = NULL;
   MOE_EVENT_INFO *eventInfoBase = NULL;
   USHORT *serviceIndexBase = NULL, index_coutner;

   if (f_moe_event_service_header.mtag_service_locator != NULL)
   {
       if ( CMIMemoryLockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_service_locator, (void **)&slBase )== OK  )
       {
          MOE_DUMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_DumpEventRecords", " "));
          MOE_DUMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_DumpEventRecords", "Number of Service Locators[%d]",
                               f_moe_event_service_header.numOfServiceLocatorsStored));
          for ( record_count = 0; record_count < f_moe_event_service_header.numOfServiceLocatorsStored; ++record_count )
          {
             MOE_DUMP_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_DumpEventRecords",  "MOE SERVICE DESC[sidx:%d oid:0x%04x tsid:0x%04x sid:0x%04x]",
                                                                       slBase[record_count].service_index,
                                                                       slBase[record_count].original_network_id,
                                                                       slBase[record_count].transport_stream_id,
                                                                       slBase[record_count].service_id ));
          }
          CMIMemoryUnlockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_service_locator );
       }
   }


   /*Dump the subtable data */
   if ( f_moe_event_service_header.mtag_event_subtable != NULL )
   {
      if ( CMIMemoryLockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_event_subtable, (void **)&moe_subtable_record_base )== OK  )
      {
         MOE_DUMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_DumpEventRecords", " "));
         MOE_DUMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_DumpEventRecords", "Number of Event Section Stored[%d]",
                           f_moe_event_service_header.numMoeSectionsStored));
         for ( record_count = static_record_count; record_count < MAX_NUM_EVENTS_PER_SUBTABLE; ++record_count )
         {
            if ( moe_subtable_record_base[record_count].mtag_section_head != NULL )
            {
                MEMORY_TAG  next_section_tag = NULL;           /* used only for traversing */
                MOE_SECTION_INFO *moe_loc_section_info = NULL; /* used only for traversing */

                next_section_tag = moe_subtable_record_base[record_count].mtag_section_head;
                while( next_section_tag != NULL )
                {
                     if ( CMIMemoryLockInPartition( moffer_data_partition_tag,
                                                     next_section_tag,
                                                     (void **)&moe_loc_section_info )== OK  )
                      {

                             /* update the next section tag and unlock this current one*/
                             MEMORY_TAG  mtag_old_to_unlock = NULL;
                             ++record_number;
                             MOE_DUMP_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_DumpEventRecords", "MOE_SUBTABLE[%d, %d][nos:%d noe:%d] RECORD_NUMBER[%d]",
                                                                              record_count, record_count * 256,
                                                                                        moe_loc_section_info->NumofServices,
                                                                                            moe_loc_section_info->NumOfEvents,
                                                                                            record_number,
                                                                                            moe_loc_section_info->section_number ));
                          if (moe_loc_section_info->mtag_service_index_list != NULL)
                          {
                              if ( CMIMemoryLockInPartition( moffer_data_partition_tag,
                                                           moe_loc_section_info->mtag_service_index_list,
                                                           (void **)&serviceIndexBase) == OK )
                              {
                                 /* Copy the service indices */
                                 for ( index_coutner = 0; index_coutner < moe_loc_section_info->NumofServices; ++index_coutner )
                                 {
                                    MOE_DUMP_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_DumpEventRecords",  "MOE SERVICE DESC[sidx:%d]", serviceIndexBase[index_coutner]));
                                 }
                                 CMIMemoryUnlockInPartition( moffer_data_partition_tag, moe_loc_section_info->mtag_service_index_list );
                              }
                          }
                          if (moe_loc_section_info->mtag_event_info_list != NULL)
                          {
                              if ( CMIMemoryLockInPartition( moffer_data_partition_tag,
                                                            moe_loc_section_info->mtag_event_info_list,
                                                            (void **)&eventInfoBase) == OK )
                              {
                                 for ( event_count = 0; event_count < moe_loc_section_info->NumOfEvents; ++event_count )
                                 {
                                        MOE_DUMP_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_DumpEventRecords",  "MOE_EVENT_INFO [Eidx:%d boidx:%d sidx:%d eid:%d ]",
                                                                                                  eventInfoBase[ event_count ].event_index,
                                                                                                  eventInfoBase[ event_count ].base_offer_index,
                                                                                                  eventInfoBase[ event_count ].service_index,
                                                                                                  eventInfoBase[ event_count ].event_id ));
                                 }
                                 CMIMemoryUnlockInPartition( moffer_data_partition_tag, moe_loc_section_info->mtag_event_info_list );
                              }
                          }
                          mtag_old_to_unlock  =  next_section_tag;
                          next_section_tag =  moe_loc_section_info->mtag_next_section;
                          CMIMemoryUnlockInPartition( moffer_data_partition_tag, mtag_old_to_unlock );
                          moe_loc_section_info = NULL;
                     }
                }
            }
            static_record_count++;
            if ( (static_record_count)%30==0)
            {
                MOE_DUMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_DumpEventRecords", "Breaking Here: %d", static_record_count));
                break;
            }
            CMIMemoryUnlockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_event_subtable );
         }
         if (record_count == MAX_NUM_EVENTS_PER_SUBTABLE)
         {
               static_record_count = 0;
               MOE_DUMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_DumpEventRecords", "End of Subtables reached. Startting with static_record_count = %d", static_record_count));
         }
      }
   }
}


/**********************************************************************************
*
*  Function Name : MOEvent_RetreiveOfferIndex_Test_Routine
*  Description   : This function is a test routine to test MOEvent_RetreiveOfferIndex.
*
*  Parameters    : None.
*  Changes       : None.
*  Returns       : STATUS.
*
************************************************************************************/
/* Test the MOEvent_RetreiveOfferIndex API */
void MOEvent_RetreiveOfferIndex_Test_Routine ( void )
{

   DVB_EVENT_REF  event_reference;
   USHORT offer_index;
   USHORT event_id_counter;
   USHORT event_id_counter_max = 3;
   USHORT event_id_in_service_0[10] = {0,6,19};

   event_reference.service_id = 0x051b;
   event_reference.transport_stream_id = 0x0003;
   event_reference.original_network_id = 0x0056;
   for ( event_id_counter = 0; event_id_counter < event_id_counter_max; ++event_id_counter)
   {
      event_reference.event_id = event_id_in_service_0[ event_id_counter ];
      MOEvent_RetreiveOfferIndex( &event_reference, &offer_index );
      MOE_STORAGE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_RetreiveOfferIndex_Test_Routine", "Event ID:[%d] OFFER INDEX: [ %u ]",
                           event_reference.event_id, offer_index));
   }
}

void MOEvent_DumpServiceInfo(void)
{
   MOE_SERVICE_INFO  *slBase = NULL;
   USHORT record_count;
   SERVICE_REF service_ref;
   USHORT ch_no;

   if (f_moe_event_service_header.mtag_service_locator != NULL)
   {
       if ( CMIMemoryLockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_service_locator, (void **)&slBase )== OK  )
       {
          MOE_DUMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_DumpServiceInfo","Number of Service Locators[%d]", f_moe_event_service_header.numOfServiceLocatorsStored));
          for ( record_count = 0; record_count < f_moe_event_service_header.numOfServiceLocatorsStored; ++record_count )
          {
             ch_no = 0xFFFF;
             service_ref.service_id = slBase[record_count].service_id;
             service_ref.transport_stream_id = slBase[record_count].transport_stream_id;
             service_ref.original_network_id = slBase[record_count].original_network_id;
             APIServiceRefToPseudoCh(&service_ref, &ch_no, BAT);
             MOE_DUMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOEvent_DumpServiceInfo","MOE SERVICE DESC[sidx:%d] EPG_CHANNEL_NO[%d]", slBase[record_count].service_index, ch_no));
          }
          CMIMemoryUnlockInPartition( moffer_data_partition_tag, f_moe_event_service_header.mtag_service_locator );
       }
   }
}

#endif /* PPV_MULTIOFFER_TEST_DUMP */

#endif /* PPV_MULTIOFFER_SUPPORT */

