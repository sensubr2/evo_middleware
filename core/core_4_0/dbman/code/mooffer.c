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
*  Task/Module Name    :  DBVSI/Multioffer offer table handling functions.
*  File Name           :  mooffer.c
*  Author              :  Saravanan V
*  Originated          :  13/02/08
*
*  Description         :  Multioffer offer information handling functions.
*
******************************************************************************/
/* ANSI includes */
#include <ctype.h>
#include <string.h>
#include <time.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "device.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apidbm.h"
#include "apirtc.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "rtc.h"
#include "cmi_cmm.h"
#include "database.h"
#include "crcommon.h"
#include "enqutils.h"
#include "xt_t048.h"
#include "sienq.h"
#include "dvb.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "ca_core.h"
#include "coredbg.h"
#include "si_nq.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "mooffer.h"
#include "moevent.h"
#include "mocontrol.h"
#include "moextend.h"

#ifdef PPV_MULTIOFFER_SUPPORT

/* Partition related information */
TAG moffer_data_partition_tag;
#define MOFFER_PARTITION_SIZE ( 256 * MO_ONE_KILOBYTE )
static UBYTE f_moffer_data_array[ MOFFER_PARTITION_SIZE ];

extern GCA_STATUS CaLanguaugeGetCurrent(CA_ISO639 *iso639_lang);
static STATUS MOOffer_AllocateOfferDatabaseMemory( USHORT NumOffersRecords );
static STATUS MOOffer_StoreOfferRecord ( MOO_OFFER_INFO *offer_record_to_store );
static STATUS MOOffer_CopyOfferInfo ( PPV_MULTIOFFER_INFO *offer_info, MOO_OFFER_INFO *offer_record );
static STATUS MOOffer_SearchAndRetriveOfferRecord ( USHORT offer_index, MOO_OFFER_INFO *offer_record_retreived );
STATUS InitialiseMultiOffer(void);
static void MOOffer_GetEventsInService(MOE_EID_SIDX *moe_event_reference, USHORT *temporary_dvb_event_ids_buffer,
   USHORT service_index, USHORT event_count, USHORT *num_events_in_current_service);
static void MOOffer_GetEventsInProgramOffer(MOO_OFFER_INFO *offer_info, USHORT start_index,
   USHORT num_events_req, USHORT *num_events_stored_so_far, USHORT max_length, GENRE_SCH_GRID_LIST *event_info_list);
static void MOOffer_GetOfferCARef(MOO_OFFER_INFO *offer_record, UBYTE *stored_ca_reference, UBYTE *stored_ca_ref_length );


static MOO_OFFER_HEADER_INFO offer_header_info =  { 0 };
MEMORY_TAG mtag_event_indexes_buffer = NULL, mtag_offer_indexes_buffer = NULL;
UBYTE mo_currency_code[3];
extern ENQ_PREFERRED_STORAGE g_preferred_storage;

/**********************************************************************************
*
*  Function Name : ParseMooSection
*  Description   : This function is used to parse the Multi PPV offer section after
*                : it has been acquired. Offer name, offer price, ref_fecm, offer flag,
*                : offer index(ices) and event index(ices) associated with this offer
*                : are cached.
*
*  Parameters    : UBYTE* moo_section
*  Changes       : None.
*  Returns       : None.
*
************************************************************************************/

void ParseMooSection ( UBYTE* moo_section )
{
   MOO_OFFER_INFO loc_offer_record = { 0 };
   USHORT bytes_proc = 0, operator_id, common_desc_info_length, offer_data_bytes_length,  offer_data_bytes_proc, byteCounter =0;
   UBYTE  *offer_data_bytes, *offer_name_to_store, *offer_ref_to_store, *comm_offer_ref_to_store = NULL,*offer_fecm_to_store;
   UBYTE offer_name_length = 0, offer_ref_length = 0, comm_offer_ref_length = 0, offer_fecm_length ;
   USHORT NumberOfEventIndexes, NumberOfOfferIndexes;
   USHORT *event_indexes_buffer = NULL, *offer_indexes_buffer = NULL;
   BOOLEAN first_offer_name_stored_flag = FALSE, first_offer_currency_stored_flag = FALSE;
   ISO639 section_lang;
   UBYTE section_currency[3];
   ULONG isolang;

   const ULONG end_of_section = ((((moo_section [1] & (ULONG)SI_LOWER_NIBBLE_MASK ) *
   										 (ULONG)BYTE_OFFSET) + moo_section [2]) - LEN_CRC + LEN_SEC_START);

   /* Lock the local offers to copy the event indexes and offer indexes used for table parsing */
   CMIMemoryLockInPartition( moffer_data_partition_tag, mtag_event_indexes_buffer, (void **)&event_indexes_buffer);
   CMIMemoryLockInPartition( moffer_data_partition_tag, mtag_offer_indexes_buffer, (void **)&offer_indexes_buffer);

   operator_id = ( moo_section [3] << 8 )| moo_section [4];

   bytes_proc = MOO_OFFER_SECTION_HEADER_SIZE;
   common_desc_info_length = (((moo_section [bytes_proc] & (ULONG)SI_LOWER_NIBBLE_MASK ) * (ULONG)BYTE_OFFSET) + moo_section [ bytes_proc+ 1]);

   MOO_PARSE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMooSection", "operator_id [%d], end_of_section [%d] cm_desc_len[%d]", operator_id, end_of_section, common_desc_info_length ));

   bytes_proc += 2; /* for common_desc_info */

   while ( bytes_proc < end_of_section )
   {
      /* Extract the offer_index, program_flag and offer_data_bytes_length */
      loc_offer_record.offer_index = ( moo_section [bytes_proc + 1] << 8 ) | moo_section [bytes_proc + 2] ;
      loc_offer_record.program_package_flag = ( ( moo_section [bytes_proc + 3] & 0x80 ) >> 7 );
      offer_data_bytes_length = 	(((moo_section [bytes_proc + 3] & (ULONG)SI_LOWER_NIBBLE_MASK ) * (ULONG)BYTE_OFFSET) + moo_section [ bytes_proc+ 4]);

      /* Extract the offer data bytes for processing the descriptor inside it */
      offer_data_bytes = &moo_section [bytes_proc + MOO_OFFER_DATA_INDEX_INFO_LENGTH];

      MOO_PARSE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMooSection", "offer_index[%d], offer flag[%d] len[%d] [%02x]", loc_offer_record.offer_index,
                                                                           loc_offer_record.program_package_flag,
                                                                           offer_data_bytes_length,
                                                                           offer_data_bytes[0] ));

      /* Initialise the complete offer record variables used to store a offer information */
      offer_name_to_store = NULL;
      offer_ref_to_store = NULL;
      offer_fecm_to_store = NULL;
      offer_fecm_length = 0;
      NumberOfEventIndexes = 0;
      NumberOfOfferIndexes = 0;
      loc_offer_record.mtag_name_ref_fecm = NULL;
      loc_offer_record.mtag_event_index_list = NULL;
      loc_offer_record.mtag_offer_index_list = NULL;

      first_offer_name_stored_flag = FALSE;
      first_offer_currency_stored_flag = FALSE;
      /* process all the offer table descriptors */
      offer_data_bytes_proc = 0;
      while ( offer_data_bytes_proc < offer_data_bytes_length )
      {
         switch ( offer_data_bytes [offer_data_bytes_proc] )
         {
            case DT_MOO_OFFER_NAME:
            {
               UBYTE *offer_name_desc = &offer_data_bytes [offer_data_bytes_proc];

               byteCounter =0;
               while ( byteCounter < offer_name_desc [1] )
               {
                  /*
                   * 1.Always store the first offer name as default offer name
                   * 2.If an offer language match with current language code
                   * then overwrite the first one and retain updated offer name
                   */
                   section_lang.lang[0] = (UBYTE)tolower(offer_name_desc [byteCounter + 2]);
                   section_lang.lang[1] = (UBYTE)tolower(offer_name_desc [byteCounter + 3]);
                   section_lang.lang[2] = (UBYTE)tolower(offer_name_desc [byteCounter + 4]);
                   isolang = ((section_lang.lang[0] * (ULONG)SHORT_OFFSET)
                             + (section_lang.lang[1] * (ULONG)BYTE_OFFSET)
                             + (section_lang.lang[2]));
                   if ((g_preferred_storage.language == isolang ) ||
                                      (isAlternateLanguageMatched(g_preferred_storage.language,isolang) == TRUE))
                   {
                      offer_name_length = offer_name_desc [byteCounter + 5];
                      offer_name_to_store = &offer_name_desc [byteCounter + 6];
                      break;
                   }
                   if ( first_offer_name_stored_flag == FALSE )
                   {
                      offer_name_length = offer_name_desc [byteCounter + 5];
                      offer_name_to_store = &offer_name_desc [byteCounter + 6];
                      first_offer_name_stored_flag = TRUE;
                   }
                   byteCounter += ( LANGCODE_LENGHT_IN_BYTES + offer_name_desc [byteCounter + 5] + 1 /* offer name length */);
               }
               offer_data_bytes_proc += ( offer_name_desc [1] + DT_TAG_AND_LENGTH_SIZE );
            }
            break;

            case DT_MOO_OFFER_INFO:
            {
               UBYTE *offer_info_desc = &offer_data_bytes [offer_data_bytes_proc];
               UBYTE  *offer_price_data, offer_price_length;
               UBYTE  currency_byteproc = 0;
               USHORT offer_flag;

               byteCounter = 0;
               while ( byteCounter < offer_info_desc [1] )
               {
                  loc_offer_record.genre_code = offer_info_desc [2];
                  loc_offer_record.morality_code = offer_info_desc [3];
                  offer_flag = ( offer_info_desc [4] << 8 ) | offer_info_desc [5];

                  /* 1..15 are reserved */
                  loc_offer_record.copy_protect_flag = ( offer_flag & 0x01 );

                  byteCounter += 6; /* Tag(1 byte) + len(1 byte) + Genre(1 byte) + Morality(1 byte) + copy_protection(2 bytes) */

                  /* Extract Offer ref char */
                  offer_ref_length = offer_info_desc[ byteCounter ];
                  offer_ref_to_store = &offer_info_desc[byteCounter + 1];
                  byteCounter += ( offer_info_desc[ byteCounter] + 1 ); /* data Length + 1 byte for length byte */

                  /* Extract Commercial ref char */
                  comm_offer_ref_length = offer_info_desc[ byteCounter ];
                  comm_offer_ref_to_store = &offer_info_desc[byteCounter + 1];
                  byteCounter += ( offer_info_desc [byteCounter] + 1 ); /* data Length + 1 byte for length byte */

                  /* Extract offer price information */
                  offer_price_length = offer_info_desc [byteCounter];
                  offer_price_data = &offer_info_desc [byteCounter + 1];
                  byteCounter += ( offer_price_length + 1 ); /* data Length + 1 byte for length byte */

                  MOO_PARSE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMooSection", "Tag[%02x],Len[%d] Genre[%d] Morality[%d] Copy_potec[%d] offer_price_len[%d]",
                                                                        offer_info_desc [0],
                                                                        offer_info_desc [1],
                                                                        offer_info_desc [2],
                                                                        offer_info_desc [3],
                                                                         loc_offer_record.copy_protect_flag,
                                                                        offer_price_length ));
                  while ( currency_byteproc < offer_price_length )
                  {
                     /*
                      * 1.Always store the first offer price as default offer price
                         * 2.If an offer currency code match with current currency
                      * code then overwrite the first one and retain updated offer price
                      */
                      section_currency[0] = (UBYTE)toupper(offer_price_data[currency_byteproc]);
                      section_currency[1] = (UBYTE)toupper(offer_price_data[currency_byteproc + 1]);
                      section_currency[2] = (UBYTE)toupper(offer_price_data[currency_byteproc + 2]);
                      if ( ( mo_currency_code[0] == section_currency[0] ) &&
                           ( mo_currency_code[1] == section_currency[1] ) &&
                           ( mo_currency_code[2] == section_currency[2] ))
                      {
                         loc_offer_record.offer_price = ( ( offer_price_data[currency_byteproc + CURRENCY_CODE_SIZE ] << 24 ) |
                                                         ( offer_price_data[currency_byteproc + CURRENCY_CODE_SIZE + 1 ] << 16 ) |
                                                         ( offer_price_data[currency_byteproc + CURRENCY_CODE_SIZE + 2 ] << 8 ) |
                                                         ( offer_price_data[currency_byteproc + CURRENCY_CODE_SIZE + 3 ] ) );
                         break;
                      }
                      if ( first_offer_currency_stored_flag == FALSE )
                      {
                         loc_offer_record.offer_price = ( ( offer_price_data[currency_byteproc + CURRENCY_CODE_SIZE ] << 24 ) |
                                                         ( offer_price_data[currency_byteproc + CURRENCY_CODE_SIZE + 1 ] << 16 ) |
                                                         ( offer_price_data[currency_byteproc + CURRENCY_CODE_SIZE + 2 ] << 8 ) |
                                                         ( offer_price_data[currency_byteproc + CURRENCY_CODE_SIZE + 3 ] ) );

                         first_offer_currency_stored_flag = TRUE;
                      }
                      currency_byteproc += 7; /* 3 bytes currency_code + 4 bytes price */
                  }
                  loc_offer_record.first_broadcast_day = (USHORT)(((offer_info_desc[ byteCounter ] * BYTE_OFFSET) + offer_info_desc [byteCounter + 1]));
                  loc_offer_record.first_broadcast_time= (USHORT)(BcdTimeToBinary((ULONG)((offer_info_desc [byteCounter + 2] * (ULONG)SHORT_OFFSET)
                                                                  + (offer_info_desc [byteCounter + 3] * (ULONG)BYTE_OFFSET)
                                                                  + (offer_info_desc [byteCounter + 4]))) / MO_TIME_STORAGE_DIVIDE_OFFSET );
                  byteCounter += 5; /* first_broadcast_time (5 bytes) */

                  loc_offer_record.last_broadcast_day = (USHORT)(((offer_info_desc[ byteCounter ] * BYTE_OFFSET) + offer_info_desc [byteCounter + 1]));
                  loc_offer_record.last_broadcast_time = (USHORT)(BcdTimeToBinary((ULONG)((offer_info_desc [byteCounter + 2] * (ULONG)SHORT_OFFSET)
                                                                  + (offer_info_desc [byteCounter + 3] * (ULONG)BYTE_OFFSET)
                                                                  + (offer_info_desc [byteCounter + 4]))) / MO_TIME_STORAGE_DIVIDE_OFFSET );

                  byteCounter += 5; /* last_broadcast_time(5 bytes)*/
               }

               offer_data_bytes_proc += ( offer_info_desc [1] + DT_TAG_AND_LENGTH_SIZE );
            }
            break;

            case DT_MOO_EVENT_INDEX_LIST:
            {
               UBYTE *event_index_list_desc = &offer_data_bytes [offer_data_bytes_proc];
               USHORT num_new_event_indexes = event_index_list_desc[1] / sizeof (USHORT);

               MOO_PARSE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMooSection","Tag[%02x] Len[%d] num_evt_indexs[%d]", event_index_list_desc[0], event_index_list_desc[1], num_new_event_indexes ));

               /* Extract the offer information and store it in temporary index buffer */
               if ( ( NumberOfEventIndexes + num_new_event_indexes ) < MAX_EVENT_INDEXES_PER_PROGRAM_OFFER )
               {
                  USHORT LocCounter;
                  for ( LocCounter = 0; LocCounter < num_new_event_indexes ; ++LocCounter )
                  {
                     event_indexes_buffer[ NumberOfEventIndexes + LocCounter ] = ( ( event_index_list_desc[ 2 + ( LocCounter * 2 )] << 8 ) |
                                                                                     event_index_list_desc[ 2 + (( LocCounter * 2 ) + 1 )] );
                  }
                  NumberOfEventIndexes += num_new_event_indexes;
               }

               offer_data_bytes_proc += ( event_index_list_desc [1] + DT_TAG_AND_LENGTH_SIZE );
            }
            break;

            case DT_MOO_OFFER_INDEX_LIST:
            {
               UBYTE *offer_index_list_desc = &offer_data_bytes [offer_data_bytes_proc];
               USHORT num_new_offer_indexes = offer_index_list_desc[1] / sizeof (USHORT);
               MOO_PARSE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMooSection", "Tag[%02x] Len[%d]", offer_index_list_desc[0], offer_index_list_desc[1] ));

               if ( ( NumberOfOfferIndexes +  num_new_offer_indexes ) < MAX_OFFER_INDEXES_PER_PACKAGE_OFFER )
               {
                  USHORT LocCounter;
                  for ( LocCounter = 0; LocCounter < num_new_offer_indexes; ++LocCounter )
                  {
                     offer_indexes_buffer[ NumberOfOfferIndexes + LocCounter ] = ( ( offer_index_list_desc[ 2 + ( LocCounter * 2 )] << 8 ) |
                                                                                     offer_index_list_desc[ 2 + (( LocCounter * 2 ) + 1 )] );
                  }
                  NumberOfOfferIndexes += num_new_offer_indexes;
               }
               offer_data_bytes_proc += ( offer_index_list_desc[1] + DT_TAG_AND_LENGTH_SIZE );
            }
            break;

            case DT_MOO_FECM_CONTEXT:
            {
               UBYTE *fecm_context_desc = &offer_data_bytes [offer_data_bytes_proc];
               UBYTE no_CASIDs, casid_proc=0;

               byteCounter = 0;
               no_CASIDs = ( fecm_context_desc[byteCounter + 3] & 0x0F );
               MOO_PARSE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMooSection", "Tag[%02x] Len[%d] no_CASIDs[%d]", fecm_context_desc[byteCounter], fecm_context_desc[byteCounter + 1], no_CASIDs ));

               byteCounter = 4; /* Tag + Length + event_com_id(2 bytes)*/

               for ( casid_proc = 0; casid_proc < no_CASIDs; ++casid_proc )
               {
                  MOO_PARSE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMooSection", "CASIDs[%04x]", (fecm_context_desc[ byteCounter + ( casid_proc * 2 )] << 8)|
                                                      fecm_context_desc[ byteCounter + ( ( casid_proc * 2 ) + 1 )] ));
               }

               byteCounter += ( no_CASIDs * sizeof (USHORT) );

               offer_fecm_to_store = &fecm_context_desc[ byteCounter ];
               offer_fecm_length = fecm_context_desc[1] - ( ( no_CASIDs * sizeof (USHORT) )+ 2 );

               offer_data_bytes_proc += ( fecm_context_desc[1] + DT_TAG_AND_LENGTH_SIZE );
            }
            break;

            default:
               offer_data_bytes_proc += offer_data_bytes [offer_data_bytes_proc + 1] + DT_TAG_AND_LENGTH_SIZE;
               break;
         }
      }
      bytes_proc += ( offer_data_bytes_length + MOO_OFFER_DATA_INDEX_INFO_LENGTH);

      /* One offer record has been received, we can allocate and
       * store offer_name_ref_recm, event_index_list, offer_index_list
       */

      MOO_PARSE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMooSection", "offer name Len[%d] ref len[%d] comm_ref len[%d] fecm len[%d] NumOffferIndexes [%d]  NumEventIndexes[%d]", offer_name_length,
                                                                                                                   offer_ref_length,
                                                                                                                   comm_offer_ref_length,
                                                                                                                   offer_fecm_length,
                                                                                                                   NumberOfOfferIndexes,
                                                                                                                   NumberOfEventIndexes ));

      if( ( offer_name_length > 0 ) || ( offer_ref_length > 0 ) || ( comm_offer_ref_length > 0 ) || ( offer_fecm_length > 0 ) )
      {
         /* offer_name, ref and fecm will be stored like this
          * 0xD6(Name Tag) + Len + Data + 0xD5[Info Tag] + len + data + 0xD7[Comm Tag] + len + data + 0xC5[fecm Tag] + Length + data + One Byte for Terminator [0xFF]
          * Additional 9 Bytes ( 8 bytes for tag and length and one byte for terminator )
          *
          *   1.Allocate memory to store offer name, offer_ref and fecm
          *   2.Lock and get the base pointer by passing the allocated tag
          *   3.Copy the required data and set terminator value
          *   4.Unlock the base pointer and Don't release the memory
          */
         if ( CMIMemoryRequestInPartition( moffer_data_partition_tag,
                                           &loc_offer_record.mtag_name_ref_fecm,
                                           NO_DISCARD,
                                           sizeof (UBYTE) * ( offer_name_length + offer_ref_length + comm_offer_ref_length + offer_fecm_length + 9 )) == OK )
         {

            UBYTE *name_ref_fecm_base;
            if (  CMIMemoryLockInPartition(moffer_data_partition_tag, loc_offer_record.mtag_name_ref_fecm, (void **)&name_ref_fecm_base) == OK )
            {
               USHORT name_ref_fecm_bytestored = 0;
               if ( ( offer_name_length > 0 ) && ( offer_name_to_store != NULL ) )
               {
                  /* Copy the Offer Name */
                  name_ref_fecm_base [ name_ref_fecm_bytestored + 0 ] = MO_NAME_TAG;
                  name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] = offer_name_length;
                  memcpy ( (UBYTE*) &name_ref_fecm_base [ name_ref_fecm_bytestored + 2], offer_name_to_store, sizeof(UBYTE) * offer_name_length );
                  name_ref_fecm_bytestored += ( offer_name_length  + 2 );
               }

               /* Copy the offer ref data */
               if ( ( offer_ref_length  > 0 ) && ( offer_ref_to_store != NULL ) )
               {
                  name_ref_fecm_base [ name_ref_fecm_bytestored + 0 ] = MO_INFO_TAG;
                  name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] = offer_ref_length;
                  memcpy ( (UBYTE*) &name_ref_fecm_base [ name_ref_fecm_bytestored + 2], offer_ref_to_store, sizeof(UBYTE) * offer_ref_length );
                  name_ref_fecm_bytestored += ( offer_ref_length  + 2 );
               }

               /* Copy the commercial offer ref data */
               if ( ( comm_offer_ref_length  > 0 ) && ( comm_offer_ref_to_store != NULL ) )
               {
                  name_ref_fecm_base [ name_ref_fecm_bytestored + 0 ] = MO_COMM_TAG;
                  name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] = comm_offer_ref_length;
                  memcpy ( (UBYTE*) &name_ref_fecm_base [ name_ref_fecm_bytestored + 2], comm_offer_ref_to_store, sizeof(UBYTE) * comm_offer_ref_length );
                  name_ref_fecm_bytestored += ( comm_offer_ref_length  + 2 );
               }

               /* Copy the offer fecm  data */
               if ( ( offer_fecm_length > 0 ) && ( offer_fecm_to_store != NULL ) )
               {
                  name_ref_fecm_base [ name_ref_fecm_bytestored + 0 ] = MO_FECM_TAG;
                  name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] = offer_fecm_length;
                  memcpy ( (UBYTE*) &name_ref_fecm_base [ name_ref_fecm_bytestored + 2], offer_fecm_to_store, sizeof(UBYTE) * offer_fecm_length );
                  name_ref_fecm_bytestored += ( offer_fecm_length  + 2 );
               }
               name_ref_fecm_base[ name_ref_fecm_bytestored ] = 0xFF; /* Terminator */

               CMIMemoryUnlockInPartition( moffer_data_partition_tag, loc_offer_record.mtag_name_ref_fecm );
            }
         }
      }

      /* Allocate and store event_indexes, event_index will be stored in this format ( Length + data ) */
      if ( NumberOfEventIndexes > 0 )
      {
         if ( CMIMemoryRequestInPartition( moffer_data_partition_tag,
                                           &loc_offer_record.mtag_event_index_list,
                                           NO_DISCARD,
                                           sizeof (USHORT) * ( NumberOfEventIndexes + 1 )) == OK )
         {
            USHORT *event_index_base;
            if ( CMIMemoryLockInPartition( moffer_data_partition_tag, loc_offer_record.mtag_event_index_list, (void **)&event_index_base) == OK )
            {
               event_index_base[0] = NumberOfEventIndexes;
               memcpy ( (UBYTE*) &event_index_base[1], (UBYTE*)event_indexes_buffer, sizeof (USHORT) * NumberOfEventIndexes );
               CMIMemoryUnlockInPartition( moffer_data_partition_tag, loc_offer_record.mtag_event_index_list );
            }

         }
      }

      /* Allocate and store offer_indexes, offer_index will be stored in this format ( Length + data ) */
      if ( NumberOfOfferIndexes > 0 )
      {
         if ( CMIMemoryRequestInPartition( moffer_data_partition_tag,
                                           &loc_offer_record.mtag_offer_index_list,
                                           NO_DISCARD,
                                           sizeof (USHORT) * ( NumberOfOfferIndexes + 1 )) == OK )
         {
            USHORT *offer_index_base;
            if ( CMIMemoryLockInPartition( moffer_data_partition_tag, loc_offer_record.mtag_offer_index_list, (void **)&offer_index_base) == OK )
            {
               offer_index_base[0] = NumberOfOfferIndexes;
               memcpy ( (UBYTE*) &offer_index_base[1], (UBYTE*)offer_indexes_buffer, sizeof (USHORT) * NumberOfOfferIndexes );
               CMIMemoryUnlockInPartition( moffer_data_partition_tag, loc_offer_record.mtag_offer_index_list);
            }
          }
      }

      MOOffer_StoreOfferRecord( &loc_offer_record );
   }
   CMIMemoryUnlockInPartition( moffer_data_partition_tag, mtag_offer_indexes_buffer );
   CMIMemoryUnlockInPartition( moffer_data_partition_tag, mtag_event_indexes_buffer );
}


/**********************************************************************************
*
*  Function Name : InitialiseMultiOffer
*  Description   : This function is used to allocate a default minimum memory to store
*                : offer data and event data, set MO subtable collection info and set the
*                : default currency.
*
*  Parameters    : None.
*  Changes       : None.
*  Returns       : STATUS.
*
************************************************************************************/

STATUS InitialiseMultiOffer(void)
{
   STATUS status = NOT_OK;
   status = CMIPartitionRequest( &moffer_data_partition_tag, sizeof(f_moffer_data_array), f_moffer_data_array );
   if ( status != OK )
   {
      MOO_MEM_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitialiseMultiOffer", "CMIPartitionRequest Failed" ));
      status = NOT_OK;
   }
   else
   {
      MOO_MEM_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"InitialiseMultiOffer", "CMIPartitionRequest Success" ));
      MOControl_InitialseMoSubtableCollectionInfo();
      MOOffer_AllocateOfferDatabaseMemory( MO_MAX_OFFERS );
      MOEvent_AllocateEventServiceDatabaseMemory ( MAX_NUM_EVENTS_PER_SUBTABLE );
      MOExtend_AllocateExtendedInfoMemory ( );
      status = OK;
   }
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOOffer_GetNumberOfOffers
*  Description   : This function is used to get the number of offers that are
*                : associated with given event_reference.
*
*  Parameters    : DVB_EVENT_REF  *event_reference - Holds event information.
*                  USHORT  *num_of_offers - Acts as input/output parameter.
*  Changes       : num_of_offers - Includes number of offers associated with the event.
*  Returns       : STATUS.
*
************************************************************************************/
STATUS MOOffer_GetNumberOfOffers( const DVB_EVENT_REF  *event_reference, USHORT  *num_of_offers )
{
   STATUS status = NOT_OK;
   MOO_OFFER_INFO base_offer = {0};
   STATUS internal_status;
   DB_ACCESS_CONTROL mo_offer_table_access, mo_event_table_access;

   if( MOControl_LockMoDataCache(&mo_offer_table_access, &mo_event_table_access) == OK )
   {
      USHORT base_offer_index = 0;

      *num_of_offers = 0;
      /* Get the base offer index for the given event_id by searching the event table */
      if ( MOEvent_RetreiveOfferIndex( event_reference, &base_offer_index ) == OK )
      {
         MOO_CALL_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_GetNumberOfOffers", "EVENT_ID[%d] BASE_OFFER_INDEX[%d]",
                                             event_reference->event_id,base_offer_index));
         *num_of_offers = 1;
         /* Got the base offer index , Now search for base offer data in the offer database */
         internal_status = MOOffer_SearchAndRetriveOfferRecord ( base_offer_index, &base_offer );
         MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOfferGetOffers",  "MOOffer_GetNumberOfOffers internal_status[%d]",  internal_status));
         if ( internal_status == OK)
         {
            if ( base_offer.mtag_offer_index_list != NULL )
            {
               /* Yes this program offer exists in some packages */
               USHORT *offer_index_base;
               if ( CMIMemoryLockInPartition( moffer_data_partition_tag, base_offer.mtag_offer_index_list,
                                             (void **)&offer_index_base) == OK )
               {
                  *num_of_offers += offer_index_base [ 0 ];
                  CMIMemoryUnlockInPartition( moffer_data_partition_tag, base_offer.mtag_offer_index_list);
               }
            }
            status = OK;
         }
      }
      MOControl_UnLockMoDataCache(&mo_offer_table_access, &mo_event_table_access);
   }
   else
   {
      status = DATA_NOT_AVAILABLE;
   }
   MOO_CALL_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_GetNumberOfOffers","Return status[%d]\n", status));
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOfferGetOffers
*  Description   : This function is used to get the offers that are
*                : associated with given event id.
*
*  Parameters    : DVB_EVENT_REF  *event_reference - Holds event information.
*                : USHORT  *num_of_offers - Acts as input/output parameter.
*                : PPV_MULTIOFFER_INFO *offer_info_list - This is the actual offer
*                : information that is retrieved.
*  Changes       : num_of_offers - Includes number of offers associated with the event.
*                : offer_info_list - Holds the offer information assocoated with
*                : event_reference
*  Returns       : STATUS.
*
************************************************************************************/

STATUS MOOffer_GetOffers ( const DVB_EVENT_REF *event_reference, USHORT *num_of_offers, PPV_MULTIOFFER_INFO *offer_info_list)
{
   USHORT base_offer_index = 0, offer_retreived = 0; /* base_offer_index is dummy data */
   STATUS status = NOT_OK;
   MOO_OFFER_INFO offer_record_retreived = { 0 };
   DB_ACCESS_CONTROL mo_offer_table_access, mo_event_table_access;

   if( MOControl_LockMoDataCache(&mo_offer_table_access, &mo_event_table_access) == OK )
   {
      if ( *num_of_offers > 0)
      {
          USHORT *offer_index_base;
          /* Get the base offer index for the given event_id by searching the event table */
          MOEvent_RetreiveOfferIndex( event_reference, &base_offer_index );
          if ( base_offer_index != MO_INVALID_INDEX &&
               MOOffer_SearchAndRetriveOfferRecord ( base_offer_index, &offer_record_retreived ) == OK )
          {
             /* Expose the base offer information */
             status = MOOffer_CopyOfferInfo( &offer_info_list[offer_retreived], &offer_record_retreived );
             offer_retreived++;
             if ( offer_record_retreived.mtag_offer_index_list != NULL )
             {
                status |= CMIMemoryLockInPartition( moffer_data_partition_tag, offer_record_retreived.mtag_offer_index_list,
                                              (void **)&offer_index_base);
                *num_of_offers = (*num_of_offers > (offer_index_base[0]+ 1))? (offer_index_base[0]+ 1):*num_of_offers;
                if ( status == OK )
                {
                   USHORT LocCounter;
                   for ( LocCounter = 0; LocCounter < (*num_of_offers -1 ); ++LocCounter )
                   {
                      if ( MOOffer_SearchAndRetriveOfferRecord ( offer_index_base[ 1 + LocCounter ], &offer_record_retreived ) == OK )
                      {
                           /* Expose the base offer information */
                           MOOffer_CopyOfferInfo( &offer_info_list[offer_retreived], &offer_record_retreived );
                           offer_retreived++;
                      }
                   }
                   status |= CMIMemoryUnlockInPartition( moffer_data_partition_tag, offer_record_retreived.mtag_offer_index_list);
                }
             }
             MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOfferGetOffers",  "MOfferGetOffers() [%d] status[%d]",  *num_of_offers, status ));
          }

          if ( status != OK)
          {
             status = NOT_OK;
          }
      }

      MOControl_UnLockMoDataCache(&mo_offer_table_access, &mo_event_table_access);
   }
   else
   {
       status = DATA_NOT_AVAILABLE;
   }
   *num_of_offers = offer_retreived;
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOOffer_GetProgramOffersInPackage
*  Description   : This function is used to get the program offers that are
*                  associated with given package offer.
*
*  Parameters    : USHORT offer_index - Holds the offer index. Based on offer index(of package),
*                : the program offers in it are retrieved from cache.
*                : USHORT  *num_of_offers - Acts as input/output parameter.
*                : PPV_MULTIOFFER_INFO *offer_info_list - This is the actual offer information.
*  Changes       : num_of_offers - Holds number of program offers associated with the event.
*                : offer_info_list - Holds the program offer information assocoated with
*                : offer index.
*  Returns       : STATUS.
*
************************************************************************************/

STATUS MOOffer_GetProgramOffersInPackage ( const USHORT package_offer_index, USHORT *num_of_offers, PPV_MULTIOFFER_INFO *offer_info_list )
{
   STATUS status = NOT_OK;
   MOO_OFFER_INFO offer_record_retreived = { 0 };
   USHORT offer_retreived = 0;
   DB_ACCESS_CONTROL mo_offer_table_access, mo_event_table_access;

   if( MOControl_LockMoDataCache(&mo_offer_table_access, &mo_event_table_access) == OK )
   {
      if ( MOOffer_SearchAndRetriveOfferRecord ( package_offer_index, &offer_record_retreived ) == OK )
      {
         if ( offer_record_retreived.mtag_offer_index_list != NULL )
         {
            USHORT *offer_index_base;
            status = CMIMemoryLockInPartition( moffer_data_partition_tag, offer_record_retreived.mtag_offer_index_list,
                                             (void **)&offer_index_base);
            if ( status == OK )
            {
               USHORT LocCounter;
               *num_of_offers =  (( offer_index_base[0] > *num_of_offers )? *num_of_offers : offer_index_base[0] );
               for ( LocCounter = 0; LocCounter < *num_of_offers; ++LocCounter )
               {
                  if ( MOOffer_SearchAndRetriveOfferRecord ( offer_index_base[ 1 + LocCounter ], &offer_record_retreived ) == OK )
                  {
                        /* Expose the base offer information */
                        MOOffer_CopyOfferInfo( &offer_info_list[offer_retreived], &offer_record_retreived );
                        offer_retreived++;
                  }
               }
               status = CMIMemoryUnlockInPartition( moffer_data_partition_tag, offer_record_retreived.mtag_offer_index_list);
            }
         }
      }
      MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOfferGetProgramOffersInPackage",  "[%d]",  *num_of_offers ));
      if ( status != OK)
      {
         status = NOT_OK;
      }
      MOControl_UnLockMoDataCache(&mo_offer_table_access, &mo_event_table_access);
   }
   else
   {
      status = DATA_NOT_AVAILABLE;
   }
   *num_of_offers = offer_retreived;
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOOffer_DeleteAllOfferRecords()
*  Description   : This function deletes all the offer records stored
*                :
*  Parameters    : None
*
*  Changes       :
*  Returns       : OK - if deletion is success
*                : NOT_OK - Othewise
************************************************************************************/
STATUS MOOffer_DeleteAllOfferRecords(void)
{
   STATUS status = NOT_OK;
   MOO_OFFER_INFO *offer_database_records = NULL;
   USHORT rec_count;

   status = CMIMemoryLockInPartition( moffer_data_partition_tag,
                                      offer_header_info.offer_memory_tag,
                                      (void **)&offer_database_records);

   if ( status == OK )
   {
      for ( rec_count = 0; rec_count < offer_header_info.NumOffersStored; ++rec_count )
      {
         if ( offer_database_records[ rec_count ].mtag_name_ref_fecm != NULL )
         {
            CMIMemoryReleaseInPartition( moffer_data_partition_tag, &offer_database_records[ rec_count ].mtag_name_ref_fecm );
         }

         if ( offer_database_records[ rec_count ].mtag_event_index_list != NULL )
         {
            CMIMemoryReleaseInPartition( moffer_data_partition_tag, &offer_database_records[ rec_count ].mtag_event_index_list );
         }

         if ( offer_database_records[ rec_count ].mtag_offer_index_list != NULL )
         {
            CMIMemoryReleaseInPartition( moffer_data_partition_tag, &offer_database_records[ rec_count ].mtag_offer_index_list );
         }
         offer_database_records[ rec_count ].offer_index = MO_INVALID_INDEX;
      }
      MOO_MEM_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_DeleteAllOfferRecords",  "Stored[%d] Deleted[%d]", offer_header_info.NumOffersStored,
                                                                                  rec_count ));
      offer_header_info.NumOffersStored = 0;
      status = CMIMemoryUnlockInPartition( moffer_data_partition_tag, offer_header_info.offer_memory_tag );
   }
   return status;
}


/* Private APIs */
/**********************************************************************************
*
*  Function Name : MOOffer_AllocateOfferDatabaseMemory
*  Description   : This function is used to allocate memory to hold offer information.
*
*  Parameters    : USHORT NumOffersRecords - Holds the number of offers records. Core
*                  allocates memory to store these many number of offer records.
*  Changes       :
*  Returns       : STATUS.
*
************************************************************************************/

static STATUS MOOffer_AllocateOfferDatabaseMemory( USHORT NumOffersRecords )
{
   STATUS status;
   offer_header_info.MaxNumOffers = 0;
   offer_header_info.NumOffersStored = 0;
   offer_header_info.offer_memory_tag = NULL;

   if ( CMIMemoryRequestInPartition( moffer_data_partition_tag,
                                     &offer_header_info.offer_memory_tag,
                                     NO_DISCARD,
                                     NumOffersRecords * sizeof (MOO_OFFER_INFO ) ) == OK )
   {

      offer_header_info.MaxNumOffers = NumOffersRecords;
      offer_header_info.NumOffersStored = 0;
      MOO_MEM_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_AllocateOfferDatabaseMemory", "CMIMemoryRequestInPartition Success [Records %d]", NumOffersRecords ));

      /* Once allocate these two buffers for temporary usage during parsing, this will be reused always */
      status = CMIMemoryRequestInPartition( moffer_data_partition_tag,
                                             &mtag_event_indexes_buffer,
                                             NO_DISCARD,
                                             MAX_EVENT_INDEXES_PER_PROGRAM_OFFER * sizeof (USHORT) );

      status = CMIMemoryRequestInPartition( moffer_data_partition_tag,
                                             &mtag_offer_indexes_buffer,
                                             NO_DISCARD,
                                             MAX_OFFER_INDEXES_PER_PACKAGE_OFFER * sizeof (USHORT) );
      return (status);
   }
   MOO_MEM_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_AllocateOfferDatabaseMemory", "CMIMemoryRequestInPartition Failed [Records %d]", NumOffersRecords ));
   return (NOT_OK);
}


/**********************************************************************************
*
*  Function Name : MOOffer_StoreOfferRecord
*  Description   : This function is used to store an offer record in allotted
*                : portion of memory.
*
*  Parameters    : MOO_OFFER_INFO *offer_record_to_store - Holds information of the
*                : offer record to be stored.
*  Changes       :
*  Returns       : STATUS.
*
************************************************************************************/

static STATUS MOOffer_StoreOfferRecord ( MOO_OFFER_INFO *offer_record_to_store )
{
   STATUS status = OK;
   MOO_OFFER_INFO *offer_database_records = NULL;

   /* Get the offer record base pointer and update the record information */
   status = CMIMemoryLockInPartition( moffer_data_partition_tag, offer_header_info.offer_memory_tag, (void **)&offer_database_records);

   if ( status == OK )
   {
      offer_database_records[ offer_header_info.NumOffersStored ].offer_index           = offer_record_to_store->offer_index;
      offer_database_records[ offer_header_info.NumOffersStored ].program_package_flag  = offer_record_to_store->program_package_flag;
      offer_database_records[ offer_header_info.NumOffersStored ].offer_price           = offer_record_to_store->offer_price;
      offer_database_records[ offer_header_info.NumOffersStored ].genre_code            = offer_record_to_store->genre_code;
      offer_database_records[ offer_header_info.NumOffersStored ].morality_code         = offer_record_to_store->morality_code;
      offer_database_records[ offer_header_info.NumOffersStored ].first_broadcast_day   = offer_record_to_store->first_broadcast_day;
      offer_database_records[ offer_header_info.NumOffersStored ].first_broadcast_time  = offer_record_to_store->first_broadcast_time;
      offer_database_records[ offer_header_info.NumOffersStored ].last_broadcast_day    = offer_record_to_store->last_broadcast_day;
      offer_database_records[ offer_header_info.NumOffersStored ].last_broadcast_time   = offer_record_to_store->last_broadcast_time;
      offer_database_records[ offer_header_info.NumOffersStored ].mtag_name_ref_fecm    = offer_record_to_store->mtag_name_ref_fecm;
      offer_database_records[ offer_header_info.NumOffersStored ].mtag_event_index_list = offer_record_to_store->mtag_event_index_list;
      offer_database_records[ offer_header_info.NumOffersStored ].mtag_offer_index_list = offer_record_to_store->mtag_offer_index_list;

      offer_header_info.NumOffersStored++;
      MOO_STORAGE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_StoreOfferRecord", "Offers Stored[%d]", offer_header_info.NumOffersStored ));

      /* Release the base offer record base pointer to do the compaction */
      status = CMIMemoryUnlockInPartition( moffer_data_partition_tag, offer_header_info.offer_memory_tag );
   }
   return status;
}


/**********************************************************************************
*
*  Function Name : MOOffer_CopyOfferInfo
*  Description   : This function is used to copy information in o
*                : portion of memory.
*
*  Parameters    : MOO_OFFER_INFO *offer_record_to_store - Holds information of the
*                : offer record to be stored.
*  Changes       : *offer_info - Holds the information copied from offer_record.
*  Returns       : STATUS.
*
************************************************************************************/

static STATUS MOOffer_CopyOfferInfo ( PPV_MULTIOFFER_INFO *offer_info, MOO_OFFER_INFO *offer_record )
{
   UBYTE *name_ref_fecm_base;
   STATUS status = NOT_OK;
   NDS_TIME broadcast_time_info;
   struct tm broadcast_ansi_time;

   if ( offer_info != NULL && offer_record != NULL )
   {

      offer_info->offer_id    = offer_record->offer_index;
      CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_CopyOfferInfo","Offer ID[%d] Offer Price[%d]",
                     offer_record->offer_index, offer_record->offer_price));
      CA_GetFormattedPriceString( offer_record->offer_price, offer_info->offer_price, &offer_info->offer_price_length );
      if (offer_info->offer_price_length < MAX_OFFER_PRICE_LENGTH)
      {
         offer_info->offer_price[offer_info->offer_price_length] = '\0';
         CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_CopyOfferInfo","Formatted Offer Price[%s]",
                        offer_info->offer_price));
      }
      else
      {
         /* This is not required. But in case the price length returned by CA_GetFormattedPriceString is more than
          * MAX_OFFER_PRICE_LENGTH, set the price length to MAX_OFFER_PRICE_LENGTH - 1 */
         offer_info->offer_price_length = MAX_OFFER_PRICE_LENGTH - 1;
      }
      offer_info->genre_code = offer_record->genre_code;
      offer_info->morality_code = offer_record->morality_code;
      offer_info->program_package_flag = offer_record->program_package_flag;
      offer_info->copy_protection_flag = offer_record->copy_protect_flag;

      /* This is not required current implementation and to reduce the storage size */
      offer_info->first_broadcast_day = offer_record->first_broadcast_day;
      offer_info->first_broadcast_time = ( offer_record->first_broadcast_time * MO_TIME_STORAGE_DIVIDE_OFFSET );
      broadcast_time_info.mjd = offer_info->first_broadcast_day;
      broadcast_time_info.mutc = offer_info->first_broadcast_time;

      CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_CopyOfferInfo","FIRST BROADCAST DAY HEX[%x]", offer_info->first_broadcast_day));
      ConvertUtcTimeToLocalTime(&broadcast_time_info);
      ConvertNdsTimeToAnsiTime(&broadcast_time_info, &broadcast_ansi_time);
      CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_CopyOfferInfo","FIRST BROADCAST INFO: Date[%d/%d/%d] Time[%d:%d:%d]",
                   broadcast_ansi_time.tm_mday,
                   broadcast_ansi_time.tm_mon+1,
                   broadcast_ansi_time.tm_year+1900,
                   broadcast_ansi_time.tm_hour,
                   broadcast_ansi_time.tm_min,
                   broadcast_ansi_time.tm_sec));

      offer_info->last_broadcast_day = offer_record->last_broadcast_day;
      offer_info->last_broadcast_time = ( offer_record->last_broadcast_time * MO_TIME_STORAGE_DIVIDE_OFFSET );
      broadcast_time_info.mjd = offer_info->last_broadcast_day;
      broadcast_time_info.mutc = offer_info->last_broadcast_time;

      CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_CopyOfferInfo","LAST BROADCAST DAY HEX[%x]", offer_record->last_broadcast_day));
      ConvertUtcTimeToLocalTime(&broadcast_time_info);
      ConvertNdsTimeToAnsiTime(&broadcast_time_info, &broadcast_ansi_time);
      CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_CopyOfferInfo","LAST BROADCAST INFO: Date[%d/%d/%d] Time[%d:%d:%d]",
                   broadcast_ansi_time.tm_mday,
                   broadcast_ansi_time.tm_mon+1,
                   broadcast_ansi_time.tm_year+1900,
                   broadcast_ansi_time.tm_hour,
                   broadcast_ansi_time.tm_min,
                   broadcast_ansi_time.tm_sec));

      if ( offer_record->mtag_offer_index_list != NULL )
      {
         USHORT *offer_index_base;
         if ( CMIMemoryLockInPartition( moffer_data_partition_tag, offer_record->mtag_offer_index_list, (void **)&offer_index_base) == OK )
         {
            offer_info->NumOfItemsInThisOffer = offer_index_base [0];
            CMIMemoryUnlockInPartition( moffer_data_partition_tag, offer_record->mtag_offer_index_list);
         }
      }
      else
      {
         offer_info->NumOfItemsInThisOffer = 0;
      }

      /* Initilise all length as zero */
      offer_info->offer_name[0] =0;
      offer_info->offer_reference[0] = 0;
      offer_info->ca_offer_reference[0] = 0;
      offer_info->purchase_bundle[0] = 0;

      if ( offer_record->mtag_name_ref_fecm != NULL )
      {
         if (  CMIMemoryLockInPartition(moffer_data_partition_tag, offer_record->mtag_name_ref_fecm, (void **)&name_ref_fecm_base) == OK )
         {
            USHORT name_ref_fecm_bytestored = 0;
            if ( name_ref_fecm_base [ name_ref_fecm_bytestored + 0 ] == MO_NAME_TAG )
            {
                offer_info->offer_name[0] = CopyDvbStringToBuffer((UBYTE*)&offer_info->offer_name[1],
                                      (UBYTE*) &name_ref_fecm_base [ name_ref_fecm_bytestored + 2],
                                      sizeof(UBYTE) * name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ],
                                      MAX_OFFER_NAME_LENGTH);
                name_ref_fecm_bytestored += ( name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] + 2 );
            }

            /* Copy the offer ref data */
            if ( name_ref_fecm_base [ name_ref_fecm_bytestored + 0 ] == MO_INFO_TAG )
            {
               offer_info->ca_offer_reference[0] = name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ];
               memcpy ( (UBYTE*) &offer_info->ca_offer_reference[1], (UBYTE*) &name_ref_fecm_base [ name_ref_fecm_bytestored + 2],
                                                      sizeof(UBYTE) * name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] );
               offer_info->ca_offer_reference[ offer_info->ca_offer_reference[0] + 1 ] = '\0';
               name_ref_fecm_bytestored += ( name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] + 2 );
            }

            /* Copy the commercial offer ref data */
            if ( name_ref_fecm_base [ name_ref_fecm_bytestored + 0 ] == MO_COMM_TAG )
            {

               offer_info->offer_reference[0] = name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ];
               memcpy ( (UBYTE*) &offer_info->offer_reference[1], (UBYTE*) &name_ref_fecm_base [ name_ref_fecm_bytestored + 2],
                                                      sizeof(UBYTE) * name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] );
               offer_info->offer_reference[ offer_info->offer_reference[0] + 1 ] = '\0';
               name_ref_fecm_bytestored += ( name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] + 2 );
            }

            /* Copy the FECM data */
            if ( name_ref_fecm_base [ name_ref_fecm_bytestored + 0 ] == MO_FECM_TAG )
            {
               offer_info->purchase_bundle[0] = name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ];
               memcpy ( (UBYTE*)&offer_info->purchase_bundle[1], (UBYTE*)&name_ref_fecm_base [ name_ref_fecm_bytestored + 2],
                        sizeof(UBYTE) * name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] );
               name_ref_fecm_bytestored += ( name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] + 2 );
            }
            CMIMemoryUnlockInPartition( moffer_data_partition_tag, offer_record->mtag_name_ref_fecm );
         }
      }

      MOO_OFFERDB_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_CopyOfferInfo", "OfferID[%d] Flag[%d] Price[%u] NumItems[%d] Offer Name[ %d %s], Ref [%d %s], CA Ref [%d %s]",
                                                                                                        offer_info->offer_id,
                                                                                                        offer_info->program_package_flag,
                                                                                                        offer_info->offer_price,
                                                                                                        offer_info->NumOfItemsInThisOffer,
                                                                                                        offer_info->offer_name[0],
                                                                                                        &(offer_info->offer_name[1]),
                                                                                                        offer_info->offer_reference[0],
                                                                                                        &(offer_info->offer_reference[1]),
                                                                                                        offer_info->ca_offer_reference[0],
                                                                                                        &(offer_info->ca_offer_reference[1]) ));

      status = OK;
   }
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOOffer_SearchAndRetriveOfferRecord
*  Description   : This function is used to search for a offer record stored in cache
*                :  based on offer index and the record is returned if it is found.
*
*  Parameters    : USHORT offer_index - Holds the offer index of the offer to be
*                : retrieved.
*                : MOO_OFFER_INFO *offer_record_retreived - If a matching record is
*                : found, then the record informaion is stored in this.
*  Changes       : *offer_record_retreived - The retrieved offer information is stored
*                : here.
*  Returns       : STATUS.
*
************************************************************************************/

static STATUS MOOffer_SearchAndRetriveOfferRecord ( USHORT offer_index, MOO_OFFER_INFO *offer_record_retrieved )
{
   MOO_OFFER_INFO *offer_database_records = NULL;
   USHORT offer_record_count;
   STATUS status = NOT_OK;

   if ( CMIMemoryLockInPartition( moffer_data_partition_tag, offer_header_info.offer_memory_tag, (void **)&offer_database_records) == OK )
   {
      for ( offer_record_count = 0; offer_record_count < offer_header_info.NumOffersStored; ++offer_record_count )
      {
         if ( offer_index == offer_database_records [offer_record_count].offer_index )
         {
            memcpy ( ( MOO_OFFER_INFO* )offer_record_retrieved, ( MOO_OFFER_INFO* )&offer_database_records [offer_record_count], sizeof (MOO_OFFER_INFO));
            status = OK;
            break;
         }
      }
      CMIMemoryUnlockInPartition( moffer_data_partition_tag, offer_header_info.offer_memory_tag );
   }
   return status;
}


/**********************************************************************************
*
*  Function Name : MOOffer_GetPackageOffers
*  Description   : This function is used to get package offers associated with a
*                : given program offer.
*
*  Parameters    : const USHORT program_offer_id - program offer index.
*                : USHORT *num_of_offers - Number of offers associted with this
*                : PPV_MULTIOFFER_INFO *offer_info_list - The offer info is stored here.
*  Changes       : USHORT *num_offers_retrieved,PPV_MULTIOFFER_INFO *offer_info_list
*  Returns       : STATUS
*
************************************************************************************/
STATUS MOOffer_GetPackageOffers (const USHORT program_offer_id,USHORT *num_of_offers,
 								PPV_MULTIOFFER_INFO *offer_info_list)
{
   USHORT status = NOT_OK;
   MOO_OFFER_INFO offer_record_retrieved = { 0 };
   USHORT offer_retrieved = 0;
   DB_ACCESS_CONTROL mo_offer_table_access, mo_event_table_access;

   if( MOControl_LockMoDataCache(&mo_offer_table_access, &mo_event_table_access) == OK )
   {
     if ( MOOffer_SearchAndRetriveOfferRecord ( program_offer_id, &offer_record_retrieved ) == OK )
     {
        MOO_CALL_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOffer_GetPackageOffers", "MOOffer_SearchAndRetriveOfferRecord == OK"));
        status = MOOffer_CopyOfferInfo( &offer_info_list[offer_retrieved], &offer_record_retrieved );
        offer_retrieved++;
        if ( offer_record_retrieved.mtag_offer_index_list != NULL )
        {
           USHORT *offer_index_base;
           if ( CMIMemoryLockInPartition( moffer_data_partition_tag, offer_record_retrieved.mtag_offer_index_list,
                                            (void **)&offer_index_base) == OK )
           {
              USHORT LocCounter;
              *num_of_offers =  ( ( offer_index_base[0] > *num_of_offers )? *num_of_offers : offer_index_base[0] );
              for ( LocCounter = 0; LocCounter < *num_of_offers; ++LocCounter )
              {
                 if ( MOOffer_SearchAndRetriveOfferRecord ( offer_index_base[ 1 + LocCounter ], &offer_record_retrieved ) == OK )
                 {
                       /* Expose the base offer information */
                       MOOffer_CopyOfferInfo( &offer_info_list[offer_retrieved], &offer_record_retrieved );
                       offer_retrieved++;
                 }
              }
              CMIMemoryUnlockInPartition( moffer_data_partition_tag, offer_record_retrieved.mtag_offer_index_list);
           }
        }
     }
     if ( status != OK)
     {
        status = NOT_OK;
     }
     MOControl_UnLockMoDataCache(&mo_offer_table_access, &mo_event_table_access);
   }
   else
   {
      status = DATA_NOT_AVAILABLE;
   }
   *num_of_offers = offer_retrieved;
   MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOffer_GetPackageOffers",  " *num_of_offers = [%d]",  *num_of_offers ));
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOOffer_GetProgramOffers
*  Description   : This function is used to get program offers in a given page for a
*                : given page size
*
*  Parameters    : USHORT page_size - Starts from 1,2,3...
*                : USHORT page_num - Starts from 0,1,2..
*                : UBYTE genre - Genre of offer.
*                : USHORT *num_offers_retrieved - Number of offers retrieved
*                : PPV_MULTIOFFER_INFO *offer_info_list - The offer info is stored here.
*  Changes       : USHORT *num_offers_retrieved,PPV_MULTIOFFER_INFO *offer_info_list
*  Returns       : STATUS
*
************************************************************************************/
STATUS MOOffer_GetProgramOffers(USHORT page_size, USHORT page_num, UBYTE genre, USHORT *num_offers_retrieved,PPV_MULTIOFFER_INFO *offer_info_list)
{
   USHORT status = NOT_OK;
   USHORT starting_count, end_count;
   USHORT offer_count, program_offer_count;
   MOO_OFFER_INFO *offer_database_records = NULL;
   USHORT offers_retrieved = 0;
   DB_ACCESS_CONTROL mo_offer_table_access, mo_event_table_access;

   if( MOControl_LockMoDataCache(&mo_offer_table_access, &mo_event_table_access) == OK )
   {
      status = CMIMemoryLockInPartition( moffer_data_partition_tag, offer_header_info.offer_memory_tag, (void **)&offer_database_records);
      if (status == OK)
      {
         if ( page_size == 0 )
         {
            page_size = *num_offers_retrieved;
            page_num = 0;
         }
         program_offer_count = -1;
         starting_count = page_size * page_num;
         end_count = starting_count + ( page_size - 1 );
         MOO_CALL_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOffer_GetProgramOffers", " Page Size[%d]Page No[%d]", page_size, page_num));

         for ( offer_count = 0; offer_count < offer_header_info.NumOffersStored; ++offer_count)
         {
            if (( offer_database_records[offer_count].program_package_flag == PROGRAM_OFFER ) &&
                ((offer_database_records[offer_count].genre_code == genre) || (genre == PPV_ALL_GENRE)))
            {
               ++program_offer_count;
               if ((program_offer_count >= starting_count) && (program_offer_count <= end_count))
               {
                  /*  MOO_STORAGE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "MOffer_GetProgramOffers", "Offer Index[%d]", offer_database_records[offer_count].offer_index)); */
                  status |= MOOffer_CopyOfferInfo( &offer_info_list[offers_retrieved], &offer_database_records[offer_count] );
                  ++offers_retrieved;
                  if ( program_offer_count == end_count )
                  {
                     break;
                  }
               }
            }
         }

         status |= CMIMemoryUnlockInPartition(moffer_data_partition_tag, offer_header_info.offer_memory_tag);
      }
      if ( status != OK)
      {
         status = NOT_OK;
      }

      MOControl_UnLockMoDataCache(&mo_offer_table_access, &mo_event_table_access);
   }
   else
   {
      status = DATA_NOT_AVAILABLE;
   }
   *num_offers_retrieved = offers_retrieved;
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOOffer_GetEventsInService
*  Description   : From the given set of services and event ids in the passed array,
*                : the function stores only those event IDs in the temporary buffer
*                : which falls under the given service.
*  Parameters    : MOE_EID_SIDX *moe_event_reference  - Array of service index and
                     event ID pairs
*                : USHORT *temporary_dvb_event_ids_buffer - Array for storing DVB
                     event IDs that belong the given service.
*                : USHORT service_index - Service index used for search
*                : USHORT event_count - Number of event ID and service pairs
*                : USHORT *num_events_in_current_service - This tells how many
*                :   event IDs belong to the passed service index.
*  Changes       : num_events_in_current_service, PPV_MULTIOFFER_INFO *offer_info_list
*  Returns       : STATUS
************************************************************************************/
static void MOOffer_GetEventsInService(MOE_EID_SIDX *moe_event_reference, USHORT *temporary_dvb_event_ids_buffer,
   USHORT service_index, USHORT event_count, USHORT *num_events_in_current_service)
{
   USHORT loop_count;

   if ((moe_event_reference != NULL) && (temporary_dvb_event_ids_buffer!= NULL))
   {
      *num_events_in_current_service = 0;
      for (loop_count = 0; loop_count < event_count; ++loop_count)
      {
         if (moe_event_reference[loop_count].service_index == service_index)
         {
            /* Store the events that belong to a particular service in temporary buffer */
            temporary_dvb_event_ids_buffer[*num_events_in_current_service] = moe_event_reference[loop_count].event_id;
            /* +1 is done to store the event ID */
            (*num_events_in_current_service)++;
         }
      }
   }
}

/**********************************************************************************
*
*  Function Name : MOOffer_GetEventsInProgramOffer
*  Description   : This function retrieves event information for the required events that
*                : belong to a given program offer. All the DVB event IDs starting
*                : from start_index till start_index+num_events_req (both ends inclusive)
*                : are cached temporarily along with respective service indexes of each event ID.
*                : Later for every distinct service in the cached in MOE_EID_SIDX array,
*                : dvb_event_id that belongs to that service is cached in a separate array.
*                : ProcessSchGetEventInfoForEventIdList is called on this array of DVB_event_ID
*                : list and individual service references.
*  Parameters    : MOO_OFFER_INFO *offer_info - Offer info structure of the program offer
*                : USHORT start_index - Start index for this offer.
*                : USHORT num_events_req - Number of events required in this offer.
*                : USHORT *num_events_stored_so_far - Number of events for which the actual
*                :   schedule information is stored so far.
*                : USHORT max_length - Maximum event name length
*                : GENRE_SCH_GRID_EVENT *event_info_list - Event information.
*  Changes       : USHORT *num_events_stored_so_far - Total number fo events that are stored
*                : so far for the given program/package offer.
*                : GENRE_SCH_GRID_EVENT *event_info_list - Event information
*  Returns       : void
************************************************************************************/
static void MOOffer_GetEventsInProgramOffer(MOO_OFFER_INFO *offer_info, USHORT start_index,
   USHORT num_events_req, USHORT *num_events_stored_so_far, USHORT max_length, GENRE_SCH_GRID_LIST *event_info_list)
{
   USHORT event_index_count;
   USHORT *event_index_list;
   MOE_EID_SIDX moe_event_reference[MAX_MOE_EVENTS_PER_SEARCH];
   USHORT temporary_dvb_event_ids_buffer[MAX_MOE_EVENTS_PER_SEARCH];
   USHORT temporary_service_indexes_buffer[MAX_MOE_EVENTS_PER_SEARCH];
   USHORT number_of_diff_services = 0;
   USHORT local_event_count = 0, local_service_count;

   if ((offer_info->mtag_event_index_list != NULL) && (num_events_req <= MAX_MOE_EVENTS_PER_SEARCH))
   {
      if (CMIMemoryLockInPartition(moffer_data_partition_tag, offer_info->mtag_event_index_list,
            (void**)&event_index_list) == OK)
      {
         start_index = start_index + 1; /* Because the actual event index starts from 1 */
         for (event_index_count = start_index; event_index_count < (start_index + num_events_req); ++event_index_count )
         {
            /* Get DVB Event ID and service index for all the event indexes starting
             * from start index till (start_index + num_events_req) in the program offer */
            MOEvent_GetServiceIDXAndDVBEventIDByEventIDX(event_index_list[event_index_count], &moe_event_reference[local_event_count],
               &local_event_count);
         }
         if (local_event_count > 0)
         {
            /* Check how many different services exist in the array of moe_event_reference */
            MOEvent_GetDistinctServices(moe_event_reference, temporary_service_indexes_buffer,
                     local_event_count, &number_of_diff_services);
            if ( number_of_diff_services > 0)
            {
               MOO_CALL_DEBUG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MOOffer_GetEventsInProgramOffer","Distinct Services[%d]", number_of_diff_services));
               for(local_service_count = 0; local_service_count < number_of_diff_services; ++local_service_count)
               {
                  /* For each distinct service run the following code */
                  USHORT cur_service_events = 0;
                  SERVICE_REF current_service_ref;
                  /* Separate out the DVB event IDS of those events which belong to each service */
                  MOOffer_GetEventsInService(moe_event_reference, temporary_dvb_event_ids_buffer,
                  temporary_service_indexes_buffer[local_service_count], local_event_count, &cur_service_events);
                  /* Obtain DVB SERVICE_REF from service index. */
                  if (MOEvent_GetSerRefFromSerIndex(temporary_service_indexes_buffer[local_service_count],&current_service_ref) == OK)
                  {
                        MOO_CALL_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MOOffer_GetEventsInProgramOffer","SIDX[%d] SID[%d] TSID[%d] ONID[%d]", temporary_service_indexes_buffer[local_service_count],
                        current_service_ref.service_id,
                        current_service_ref.transport_stream_id,
                        current_service_ref.original_network_id));
                         /* At this point we have one service and a list of DVB Event IDs, which belong to this service */
                         if (ProcessSchGetEventInfoForEventIdList(temporary_dvb_event_ids_buffer, &cur_service_events,
                               &current_service_ref, max_length, &event_info_list[*num_events_stored_so_far]) == OK)
                         {
                            (*num_events_stored_so_far) += cur_service_events;
                         }
                  }
               }
            }
         }
         CMIMemoryUnlockInPartition(moffer_data_partition_tag, offer_info->mtag_event_index_list);
      }
   }
}


/**********************************************************************************
*
*  Function Name : MOOffer_GetEventsInOffer
*  Description   : This function retrieves the event information of all the events that
*                : belong to the given offer starting from event index at "index" till
*                : "index + *num_of_events"
*  Parameters    : USHORT offer_id - Program/Package offer ID
*                : USHORT index - start index of events under this offer
*                : USHORT *num_of_events - Number of events required after start index.
*                : USHORT max_length - Maximum event name length
*                : GENRE_SCH_GRID_EVENT *event_info_list - Event information.
*  Changes       : USHORT *num_of_events - Total number fo events that are stored
*                : so far for the given program/package offer.
*                : GENRE_SCH_GRID_EVENT *event_info_list - Event information
*  Returns       : STATUS
************************************************************************************/
STATUS MOOffer_GetEventsInOffer (USHORT offer_id,
                                   USHORT idx, USHORT *num_of_events,
                                   USHORT max_length,
                                   GENRE_SCH_GRID_LIST *event_info_list)
{
   STATUS status = NOT_OK;
   MOO_OFFER_INFO offer_record, program_offer_record;
   USHORT *offer_index_list;
   USHORT offer_count;
   USHORT num_events_stored_so_far = 0;
   USHORT num_events_so_far = 0;
   USHORT num_events_in_current_program_offer, num_events_left_in_current_offer;
   USHORT num_more_events_required_totally, num_events_required_in_current_offer;
   USHORT start_index;
   BOOLEAN first_start_index_found = FALSE;
   USHORT *event_index_list;
   DB_ACCESS_CONTROL mo_offer_table_access, mo_event_table_access;


   start_index = idx;
   MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "MOOffer_GetEventsInOffer","MOOffer_GetEventsInOffer offer_id[%d] start_index[%d] *num_of_events[%d]",offer_id, idx, *num_of_events));

   if( MOControl_LockMoDataCache(&mo_offer_table_access, &mo_event_table_access) == OK )
   {
      if (MOOffer_SearchAndRetriveOfferRecord ( offer_id, &offer_record ) == OK)
      {
         /* A record exists with the given offer id */
         MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "MOOffer_GetEventsInOffer","Offer type[%d]", offer_record.program_package_flag));
         if (offer_record.program_package_flag == PACKAGE_OFFER )
         {
            /* The passed offer id is a package offer id*/
            if (offer_record.mtag_offer_index_list != NULL)
            {
               if (CMIMemoryLockInPartition(moffer_data_partition_tag, offer_record.mtag_offer_index_list,
                     (void**)&offer_index_list) == OK)
               {
                  /* The 0th index stores program offer count */
                  for (offer_count = 1; offer_count <= offer_index_list[0]; ++offer_count)
                  {
                     /* Find the number of events for each program offer under the given package offer */
                     num_events_in_current_program_offer = 0;
                     if (MOOffer_SearchAndRetriveOfferRecord ( offer_index_list[offer_count], &program_offer_record ) == OK)
                     {
                        if(program_offer_record.mtag_event_index_list != NULL)
                        {
                           if (CMIMemoryLockInPartition(moffer_data_partition_tag, program_offer_record.mtag_event_index_list,
                              (void**)&event_index_list) == OK)
                           {
                              num_events_in_current_program_offer = event_index_list[0]; /*0th index contains number of events*/
                              CMIMemoryUnlockInPartition(moffer_data_partition_tag, program_offer_record.mtag_event_index_list);
                           }
                        }
                     }
                     MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "MOOffer_GetEventsInOffer","Number of events in current program offer[%d]", num_events_in_current_program_offer));
                     num_events_so_far += num_events_in_current_program_offer;
                     MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "MOOffer_GetEventsInOffer","Number of events so far[%d]", num_events_so_far));
                     if ((first_start_index_found == FALSE) && ((num_events_so_far - 1) >= start_index))
                     {
                        /* Start index should be calculated only for first program offer. For the remainig program offers,
                         * the start index starts from 0 */
                        start_index = (num_events_in_current_program_offer - (num_events_so_far - 1 - idx) - 1);
                        /* The first -1 is done to find difference between
                         * num_events_so_far variable which starts from 1 with index which starts from 0.
                         * Similar comment holds good for second -1 where num_events_in_current_program_offer
                         * is used to derive start_index*/
                        first_start_index_found = TRUE;
                     }

                     if (first_start_index_found == TRUE)
                     {
                        /* Get the number of events left after start index. This should include the event pointed by start index */
                        num_events_left_in_current_offer = num_events_in_current_program_offer - start_index;

                        /* Get how many more events are required by application */
                        num_more_events_required_totally = (*num_of_events - num_events_stored_so_far);
                        MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "MOOffer_GetEventsInOffer","For entire package offer more events required is[%d]",num_more_events_required_totally));
                        /* From the nuber of events that are required from the entire package offer and the number of events that
                         * available in the current program offer(of course we have to start from start index), calculate the number
                         * of events required in the current offer */
                        if (num_more_events_required_totally >= num_events_left_in_current_offer)
                        {
                           num_events_required_in_current_offer = num_events_left_in_current_offer;
                        }
                        else
                        {
                           num_events_required_in_current_offer = num_more_events_required_totally;
                        }
                        MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "MOOffer_GetEventsInOffer","Num events required in Offer[%d] is [%d] start_index[%d]", program_offer_record.offer_index,
                                       num_events_required_in_current_offer, start_index));
                        MOOffer_GetEventsInProgramOffer(&program_offer_record, start_index,
                        num_events_required_in_current_offer, &num_events_stored_so_far, max_length, &event_info_list[num_events_stored_so_far]);
                        MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "MOOffer_GetEventsInOffer","Number of events stored so far[%d]", num_events_stored_so_far));
                        if (num_events_stored_so_far == *num_of_events)
                        {
                           /* We got the required number of events */
                           break;
                        }
                        start_index = 0; /* Start index for subsequent offers starts from 0 */
                     }

                  }
                  CMIMemoryUnlockInPartition(moffer_data_partition_tag, offer_record.mtag_offer_index_list);
               }
            }
         }
         else
         {
            start_index = idx;
            num_events_in_current_program_offer = 0;
            if(offer_record.mtag_event_index_list != NULL)
            {
               if (CMIMemoryLockInPartition(moffer_data_partition_tag, offer_record.mtag_event_index_list,
                  (void**)&event_index_list) == OK)
               {
                  num_events_in_current_program_offer = event_index_list[0]; /*0th index contains number of events*/
                  CMIMemoryUnlockInPartition(moffer_data_partition_tag, offer_record.mtag_event_index_list);
               }
            }
            num_events_left_in_current_offer = num_events_in_current_program_offer - start_index;
            MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "MOOffer_GetEventsInOffer","num_events_left_in_current_offer [%d] = num_events_in_current_program_offer[%d] - start_index[%d]",
               num_events_left_in_current_offer,
               num_events_in_current_program_offer,
               start_index));
            num_events_required_in_current_offer = (num_events_left_in_current_offer < *num_of_events) ?
               num_events_left_in_current_offer : *num_of_events;
            MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "MOOffer_GetEventsInOffer","num_events_required_in_current_offer[%d]", num_events_required_in_current_offer));
            /* The passed offer id is a program offer id */
            MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "MOOffer_GetEventsInOffer","Current Program Offer ID[%d] Start Index[%d] REQ[%d]", offer_record.offer_index,start_index,
               num_events_required_in_current_offer));
            MOOffer_GetEventsInProgramOffer(&offer_record, start_index,
            num_events_required_in_current_offer, &num_events_stored_so_far, max_length, event_info_list);
            MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "MOOffer_GetEventsInOffer","Number of events stored so far[%d]", num_events_stored_so_far));
         }
      }
      else
      {
         MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "MOOffer_GetEventsInOffer","Search and Retrieve offer record failed"));
      }
      MOControl_UnLockMoDataCache(&mo_offer_table_access, &mo_event_table_access);
   }
   else
   {
       status = DATA_NOT_AVAILABLE;
   }
   *num_of_events = num_events_stored_so_far;
   if ((num_events_stored_so_far > 0) && (status == NOT_OK))
   {
      status = OK;
   }
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOOffer_GetOfferCARef
*  Description   : This function gives CA_Reference code stored for the given offer.
*  Parameters    : MOO_OFFER_INFO *offer_record - Given offer record
*                : UBYTE *stored_ca_reference - CA Reference string
*                : UBYTE *stored_ca_ref_length - CA Reference string length
*  Changes       : stored_ca_reference - Stores the actual string
*                : stored_ca_ref_length - Stores the length of the string
*  Returns       : Nothing
************************************************************************************/
static void MOOffer_GetOfferCARef(MOO_OFFER_INFO *offer_record, UBYTE *stored_ca_reference, UBYTE *stored_ca_ref_length )
{
   UBYTE *name_ref_fecm_base;

   *stored_ca_ref_length = 0;
   if (offer_record->mtag_name_ref_fecm != NULL)
   {
      if (  CMIMemoryLockInPartition(moffer_data_partition_tag, offer_record->mtag_name_ref_fecm, (void **)&name_ref_fecm_base) == OK )
      {
         USHORT name_ref_fecm_bytestored = 0;
         if ( name_ref_fecm_base [ name_ref_fecm_bytestored + 0 ] == MO_NAME_TAG )
         {
             name_ref_fecm_bytestored += ( name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] + 2 );
         }

         /* Copy the offer ref data */
         if ( name_ref_fecm_base [ name_ref_fecm_bytestored + 0 ] == MO_INFO_TAG )
         {
            *stored_ca_ref_length = name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ];
            memcpy ( (UBYTE*) stored_ca_reference, (UBYTE*) &name_ref_fecm_base [ name_ref_fecm_bytestored + 2],
                                                   sizeof(UBYTE) * name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] );
         }
         CMIMemoryUnlockInPartition( moffer_data_partition_tag, offer_record->mtag_name_ref_fecm );
      }
   }
}

/**********************************************************************************
*
*  Function Name : MOOffer_GetOffersByCAReferenceCode
*  Description   : This function gives offer information of all those offers which
*                : have the same CA reference as the passed parameter.
*  Parameters    : UBYTE *ca_reference - Given CA reference string
*                : UBYTE ca_ref_length - CA Reference string length
*                : USHORT *num_of_offers - Number of offers expected/returned
*                : PPV_MULTIOFFER_INFO *offer_info_list - Offer information
*  Changes       : num_of_offers
*                : offer_info_list
*  Returns       : Status
************************************************************************************/
STATUS MOOffer_GetOffersByCAReferenceCode(UBYTE *ca_reference,  UBYTE ca_ref_length,
                     USHORT *num_of_offers, PPV_MULTIOFFER_INFO *offer_info_list)
{
   MOO_OFFER_INFO *offer_database_records = NULL;
   UBYTE stored_ca_reference[MAX_OFFER_REF_LENGTH], stored_ca_ref_length;
   USHORT offer_record_count;
   USHORT num_of_matching_ca_ref_offers = 0;
   STATUS status = NOT_OK;
   USHORT matching_offer_id = 0;
   BOOLEAN matching_offer_found = FALSE;
   UBYTE matching_offer_id_program_package_flag = 0;

   if ( CMIMemoryLockInPartition( moffer_data_partition_tag, offer_header_info.offer_memory_tag, (void **)&offer_database_records) == OK )
   {
      for ( offer_record_count = 0; offer_record_count < offer_header_info.NumOffersStored; ++offer_record_count )
      {
         MOOffer_GetOfferCARef(&offer_database_records [offer_record_count], stored_ca_reference, &stored_ca_ref_length);
         stored_ca_reference[stored_ca_ref_length] = '\0';
         MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "MOOffer_GetOffersByCAReferenceCode","Offer ID[%d] CA_Ref[%s]", offer_database_records [offer_record_count].offer_index,
            stored_ca_reference));
         /* Dont proceed with string comparison when the length of the strings dont match */
         if (stored_ca_ref_length == ca_ref_length)
         {
            if (memcmp(stored_ca_reference, ca_reference, stored_ca_ref_length) == 0)
            {
                /* Store the first matching offer. It can be program or package offer */
                MOO_CALL_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "MOOffer_GetOffersByCAReferenceCode","Matchiing CA Reference found for offer[%d]", offer_database_records [offer_record_count].offer_index));
                matching_offer_id = offer_database_records [offer_record_count].offer_index;
                matching_offer_id_program_package_flag = offer_database_records [offer_record_count].program_package_flag;
                matching_offer_found = TRUE;
                break;
            }
         }
      }

      if ( (matching_offer_found == TRUE) && (*num_of_offers != 0))
      {
         /* An offer with matching CA reference has been found */
         if (matching_offer_id_program_package_flag == PROGRAM_OFFER)
         {
            num_of_matching_ca_ref_offers = *num_of_offers;
            /* If it is a program offer retrieve all the package offer associated with it */
            MOOffer_GetPackageOffers(matching_offer_id, &num_of_matching_ca_ref_offers, offer_info_list);
         }
         else
         {
            MOOffer_CopyOfferInfo((PPV_MULTIOFFER_INFO*)offer_info_list, ( MOO_OFFER_INFO* )&offer_database_records[offer_record_count]);
            num_of_matching_ca_ref_offers = 1;
         }
      }
      status = OK;
      CMIMemoryUnlockInPartition( moffer_data_partition_tag, offer_header_info.offer_memory_tag );
   }
   /* Before returning from this function store the number of offers stored */
   *num_of_offers = num_of_matching_ca_ref_offers;
   return status;
}

#ifdef PPV_MULTIOFFER_TEST_DUMP
/**********************************************************************************
*
*  Function Name : MOOffer_DumpOfferRecord
*  Description   : This function is used to only for debugging purpose. This function
*                : dumps offer records that are stored in cache.
*
*  Parameters    : None.
*  Changes       : None.
*  Returns       : None.
*
************************************************************************************/

/* APIs for only Debugging */
void MOOffer_DumpOfferRecord( void )
{
   UBYTE OfferName[253], offer_ref[21];
   USHORT rec_count;
   UBYTE *name_ref_fecm_base;
   MOO_OFFER_INFO *offer_record_base;

   if ( CMIMemoryLockInPartition( moffer_data_partition_tag, offer_header_info.offer_memory_tag, (void **)&offer_record_base) == OK )
   {
      MOO_OFFERDB_DBG  ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_DumpOfferRecord", "    " ));
      MOO_OFFERDB_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_DumpOfferRecord"," NumOffersStored:[%d]", offer_header_info.NumOffersStored));
      for ( rec_count = 0; rec_count < offer_header_info.NumOffersStored; ++rec_count )
      {
         MOO_OFFERDB_DBG  ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_DumpOfferRecord", "    " ));
         MOO_OFFERDB_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_DumpOfferRecord", "offer_index[%d] flag[%d] Price[%u] Genre[0x%02x]", offer_record_base[rec_count].offer_index,
                                                                   offer_record_base[rec_count].program_package_flag,
                                                                   offer_record_base[rec_count].offer_price,
                                                                   offer_record_base[rec_count].genre_code));
          if (offer_record_base[rec_count].mtag_name_ref_fecm != NULL)
          {
             if (  CMIMemoryLockInPartition(moffer_data_partition_tag, offer_record_base[rec_count].mtag_name_ref_fecm, (void **)&name_ref_fecm_base) == OK )
             {
                USHORT name_ref_fecm_bytestored = 0;
                if ( name_ref_fecm_base [ name_ref_fecm_bytestored + 0 ] == MO_NAME_TAG )
                {
                   memcpy ( OfferName, (UBYTE*) &name_ref_fecm_base [ name_ref_fecm_bytestored + 2], sizeof(UBYTE) * name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] );
                   OfferName[name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ]] = '\0';

                   MOO_OFFERDB_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_DumpOfferRecord", "Name[ %d, %s]", name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ], OfferName ));
                   name_ref_fecm_bytestored += ( name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] + 2 );
                }

                /* Copy the offer ref data */
                if ( name_ref_fecm_base [ name_ref_fecm_bytestored + 0 ] == MO_INFO_TAG )
                {
                   memcpy ( offer_ref, (UBYTE*) &name_ref_fecm_base [ name_ref_fecm_bytestored + 2], sizeof(UBYTE) * name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] );
                   offer_ref[ name_ref_fecm_base[ name_ref_fecm_bytestored + 1 ] ] = '\0';

                   MOO_OFFERDB_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_DumpOfferRecord", "Ref[ %d, %s]", name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ], offer_ref ));
                   name_ref_fecm_bytestored += ( name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] + 2 );
                }

                /* Copy the commercial offer ref data */
                if ( name_ref_fecm_base [ name_ref_fecm_bytestored + 0 ] == MO_COMM_TAG )
                {
                   memcpy ( offer_ref, (UBYTE*) &name_ref_fecm_base [ name_ref_fecm_bytestored + 2], sizeof(UBYTE) * name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] );
                   offer_ref[ name_ref_fecm_base[ name_ref_fecm_bytestored + 1 ] ] = '\0';

                   MOO_OFFERDB_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_DumpOfferRecord", "Comm Ref[ %d, %s]", name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ], offer_ref ));
                   name_ref_fecm_bytestored += ( name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] + 2 );
                }

                /* Copy the FECM data */
                if ( name_ref_fecm_base [ name_ref_fecm_bytestored + 0 ] == MO_FECM_TAG )
                {
                   name_ref_fecm_bytestored += ( name_ref_fecm_base [ name_ref_fecm_bytestored + 1 ] + 2 );
                }

                CMIMemoryUnlockInPartition( moffer_data_partition_tag, offer_record_base[rec_count].mtag_name_ref_fecm );
             }
          }

         if ( offer_record_base[rec_count].mtag_offer_index_list != NULL )
         {
            USHORT *offer_index_base;
            if ( CMIMemoryLockInPartition( moffer_data_partition_tag, offer_record_base[rec_count].mtag_offer_index_list, (void **)&offer_index_base) == OK )
            {
               USHORT LocCounter; /* Only for debugging */
               MOO_OFFERDB_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_DumpOfferRecord", "NumberOfOfferIndexes[%d]", offer_index_base[0] ));
               for ( LocCounter = 0; LocCounter < offer_index_base[0]; ++LocCounter )
               {
                  MOO_OFFERDB_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_DumpOfferRecord", "offer_id[%d]", offer_index_base[ LocCounter + 1] ));
               }
               CMIMemoryUnlockInPartition( moffer_data_partition_tag, offer_record_base[rec_count].mtag_offer_index_list);
            }
         }

         if ( offer_record_base[rec_count].mtag_event_index_list != NULL )
         {
            USHORT *event_index_base;
            if ( CMIMemoryLockInPartition( moffer_data_partition_tag, offer_record_base[rec_count].mtag_event_index_list, (void **)&event_index_base) == OK )
            {
               USHORT min_val;
               USHORT LocCounter; /* Only for debugging */
               MOO_OFFERDB_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_DumpOfferRecord", "NumberOfEventIndexes[%d]", event_index_base[0] ));
               min_val = (event_index_base[0]>3)?3:event_index_base[0];
               for ( LocCounter = 0; LocCounter < min_val; ++LocCounter )
               {
                   MOO_OFFERDB_DBG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOOffer_DumpOfferRecord", "event_idx[%d]", event_index_base[ LocCounter + 1] ));
               }

               CMIMemoryUnlockInPartition( moffer_data_partition_tag, offer_record_base[rec_count].mtag_event_index_list );
            }
         }

      }
      CMIMemoryUnlockInPartition( moffer_data_partition_tag, offer_header_info.offer_memory_tag );
   }
}

#endif /* PPV_MULTIOFFER_TEST_DUMP */

#endif /* PPV_MULTIOFFER_SUPPORT */

