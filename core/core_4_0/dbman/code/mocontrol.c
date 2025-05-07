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
*  Task/Module Name    :  DBMAN/Multioffer PPV control table.
*  File Name           :  mocontrol.c
*  Author              :  Saravanan V
*  Originated          :  07/03/08
*
*  Description         :  This file contains routines that are used to parse
*                      :  MULTIPPV control sections, status updating functions and
*                      :  lock/unlock functions for reading/writing
*
******************************************************************************/
/* ANSI includes */
#include <ctype.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/*HDI Include*/
#include "hditype.h"
#include "hdisectn.h"
#include "device.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apirtc.h"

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
#include "table.h"
#include "mocontrol.h"
#include "moevent.h"

#ifdef PPV_MULTIOFFER_SUPPORT

static MO_SUBTABLE_COLLECTON_INFO f_mo_subtable_collecton_info;
extern UBYTE f_moc_previous_version_processed;

/**********************************************************************************
*
*  Function Name : ParseMocSection()
*  Description   : This function is used to parse multioffer control section.
*  Parameters    : moc_section
*  Changes       : None
*  Returns       : none.
*
************************************************************************************/
void ParseMocSection ( UBYTE* moc_section )
{
   USHORT bytes_proc = 0;
   MO_SUBTABLE_COLLECTON_INFO new_control_table_info = { 0 };
   UBYTE flag_map[32];
   UBYTE exists_flag_map[32];
   USHORT update_map_count = 0;

   const ULONG end_of_section = ((((moc_section [1] & (ULONG)SI_LOWER_NIBBLE_MASK ) *
									 (ULONG)BYTE_OFFSET) + moc_section [2]) - LEN_CRC + LEN_SEC_START);

   new_control_table_info.new_moc_version_to_be_processed = SECTION_VERSION ( moc_section [5] );

   MOC_PARSE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMocSection", "subtable_id [%d], end_of_section [%d]", (( moc_section [3] << 8 )| moc_section [4] ),
                                                                              end_of_section ));

   bytes_proc = MOC_SECTION_HEADER_SIZE;

   while ( bytes_proc < end_of_section )
   {
      switch ( moc_section [ bytes_proc ] )
      {
         case TID_MOO:
         {

            new_control_table_info.num_offer_sections =  MOC_EXTRACT_NUM_SECTIONS(moc_section[ bytes_proc + 1 ], moc_section[ bytes_proc + 2 ]);
            new_control_table_info.offer_table_update_flag = MOC_EXTRACT_UPDATE_FLAG(moc_section[ bytes_proc + 1 ]);
            MOC_PARSE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMocSection", "TID_MOO [%02X], Update Flag[%d] num_of_sections [%d]",
                                                                          moc_section[ bytes_proc ],
                                                                          new_control_table_info.offer_table_update_flag,
                                                                          new_control_table_info.num_offer_sections ));
            bytes_proc += MOC_TID_FLAG_NUM_SECTION_SIZE;
         }
         break;

         case TID_MOE:
         {
            new_control_table_info.num_event_sections =  MOC_EXTRACT_NUM_SECTIONS(moc_section[ bytes_proc + 1 ], moc_section[ bytes_proc + 2 ]);
            new_control_table_info.event_table_update_flag = MOC_EXTRACT_UPDATE_FLAG(moc_section[ bytes_proc + 1 ]);

            memcpy ( (UBYTE*) new_control_table_info.event_subtable_update_flag_map,
                     (UBYTE*) &moc_section[ bytes_proc + 3 ],
                     sizeof(UBYTE) * MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE );

            memcpy ( (UBYTE*) exists_flag_map,
                     (UBYTE*) &moc_section[ bytes_proc + 3 +MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE ],
                     sizeof(UBYTE) * MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE );

            MOC_PARSE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMocSection", "TID_MOE [%02X], Update Flag[%d] num_of_sections [%d]",
                                                                          moc_section[ bytes_proc ],
                                                                          new_control_table_info.event_table_update_flag,
                                                                          new_control_table_info.num_event_sections ));

            bytes_proc += ( MOC_TID_FLAG_NUM_SECTION_SIZE + MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE + MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE );
         }
         break;

         case TID_MOX:
         {
            MOC_PARSE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMocSection", "TID_MOX [%02X], Update Flag[%d] num_of_sections [%d]",
                                                                          moc_section[ bytes_proc ],
                                                                          MOC_EXTRACT_UPDATE_FLAG(moc_section[ bytes_proc + 1 ]),
                                                                          MOC_EXTRACT_NUM_SECTIONS(moc_section[ bytes_proc + 1 ], moc_section[ bytes_proc + 2 ])));
            bytes_proc += MOC_TID_FLAG_NUM_SECTION_SIZE;
         }
         break;

         default:
            /* Skip unknown descriptors */
            bytes_proc += MOC_TID_FLAG_NUM_SECTION_SIZE;
            break;
      }
   }

   f_mo_subtable_collecton_info.num_offer_sections      = new_control_table_info.num_offer_sections;
   f_mo_subtable_collecton_info.offer_table_update_flag = new_control_table_info.offer_table_update_flag;
   f_mo_subtable_collecton_info.num_event_sections      = new_control_table_info.num_event_sections;
   f_mo_subtable_collecton_info.event_table_update_flag = new_control_table_info.event_table_update_flag;
   f_mo_subtable_collecton_info.new_moc_version_to_be_processed = new_control_table_info.new_moc_version_to_be_processed;


   if (((f_moc_previous_version_processed + 1) != f_mo_subtable_collecton_info.new_moc_version_to_be_processed) ||
       ((f_moc_previous_version_processed ==31) && ( f_mo_subtable_collecton_info.new_moc_version_to_be_processed != 0 )))
   {
        /* Version updates can not be missed. If we miss, then database has to be created afresh */
        f_mo_subtable_collecton_info.event_table_update_flag = TRUE;
        MOEvent_DeleteAllEventRecords();
        memcpy((UBYTE*) f_mo_subtable_collecton_info.event_subtable_update_flag_map,
               (UBYTE*) exists_flag_map, sizeof(UBYTE) * MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE);
        /* Force offer database to be updated */
        f_mo_subtable_collecton_info.offer_table_update_flag = TRUE;
   }
   else
   {
       /* Don't copy the update map when we have copied whole exist map.
        * If we copy update map, we will loose sections permanently. Since this global is not protected
        * always OR with new update map */
        for (update_map_count = 0; update_map_count < MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE; ++update_map_count)
        {
            f_mo_subtable_collecton_info.event_subtable_update_flag_map[update_map_count] = f_mo_subtable_collecton_info.event_subtable_update_flag_map[update_map_count]|new_control_table_info.event_subtable_update_flag_map[update_map_count];
        }
   }

   memcpy ( (UBYTE*) f_mo_subtable_collecton_info.event_subtable_exist_flag_map,
            (UBYTE*) exists_flag_map,
            sizeof(UBYTE) * MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE );

   if (new_control_table_info.event_table_update_flag)
   {
        USHORT count;
        MOC_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMocSection", "EVENT TABLE UPDATED!"));
        memcpy ( (UBYTE*) flag_map,
                (UBYTE*) f_mo_subtable_collecton_info.event_subtable_update_flag_map,
                sizeof(UBYTE) * MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE );
        MOC_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMocSection", "** UPDATE FLAG **"));
        for (count = 0; count < MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE; count++)
        {
            MOC_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMocSection", "BYTE[%d] = 0x%x ", flag_map[count]));
        }
        MOC_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMocSection", "** EXIST FLAG **"));
        for (count = 0; count < MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE; count++)
        {
            MOC_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMocSection", "BYTE[%d] = 0x%x ", exists_flag_map[count]));
        }
   }
}


/**********************************************************************************
*
*  Function Name : MOControl_InitialseMoSubtableCollectionInfo()
*  Description   : This function initialise offer and event table collection status
*
*  Parameters    : None
*
*  Changes       : f_mo_subtable_collecton_info (global variable)
*  Returns       : none.
*
************************************************************************************/
void MOControl_InitialseMoSubtableCollectionInfo(void)
{
   memset( &f_mo_subtable_collecton_info, 0x00, sizeof(MO_SUBTABLE_COLLECTON_INFO));
   f_mo_subtable_collecton_info.new_moc_version_to_be_processed = MO_INVALID_VERSION;
   f_mo_subtable_collecton_info.moe_subtable_initial_collection_status = MO_TABLE_COLLECTON_NOT_STARTED;
   f_mo_subtable_collecton_info.moe_subtable_collection_status = MO_TABLE_COLLECTON_NOT_STARTED;
   f_mo_subtable_collecton_info.moo_subtable_collection_status = MO_TABLE_COLLECTON_NOT_STARTED;

}


/**********************************************************************************
*
*  Function Name : MOControl_GetSubtableCollectionInfo()
*  Description   : This function checks the number of stored sub table records
*                  with max_subtable extracted from control table and returns the subtable_id
*                  to be collectd
*  Parameters    : USHORT *subtable_id_to_collect
*                : event subtable id to be collected, if the all the table are
*                : collected, returns the MO_INVALID_SUBTABLE_ID(0xFFFF)
*
*  Changes       : USHORT *subtable_id_to_collect
*  Returns       : STATUS.
*
************************************************************************************/

STATUS MOControl_GetSubtableCollectionInfo( MO_SUBTABLE_COLLECTON_INFO *mo_collecton_info )
{
   STATUS status = NOT_OK;
   if (mo_collecton_info != NULL)
   {
      memcpy ( (MO_SUBTABLE_COLLECTON_INFO*) mo_collecton_info,
               (MO_SUBTABLE_COLLECTON_INFO*) &f_mo_subtable_collecton_info,
                sizeof(MO_SUBTABLE_COLLECTON_INFO));
      status = OK;
   }
   return(status);
}


/**********************************************************************************
*
*  Function Name : MOControl_GetEventSubtableIDToCollect()
*  Description   : This function checks the update bitmap flag, calculates
*                : sub table id and returns the same
*  Parameters    : USHORT *subtable_id_to_collect
*                : event subtable id to be collected, if the all the table are
*                : collected, returns the MO_INVALID_SUBTABLE_ID(0xFFFF)
*
*  Changes       : USHORT *subtable_id_to_collect
*  Returns       : None.
*
************************************************************************************/
void MOControl_GetEventSubtableIDToCollect ( USHORT *subtable_id_to_collect )
{
   UBYTE bytecounter;
   USHORT subtable_to_be_removed;

   if ( subtable_id_to_collect != NULL )
   {
      *subtable_id_to_collect = MO_INVALID_SUBTABLE_ID;
      for( bytecounter = 0; bytecounter < MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE; ++bytecounter )
      {
         /* Traverse only if atleast one bit is set */
         if( f_mo_subtable_collecton_info.event_subtable_update_flag_map[ bytecounter ] > 0 )
         {
            UBYTE bitcounter;
            for( bitcounter = 0; bitcounter < BITS_PER_BYTE; ++bitcounter )
            {
               if( f_mo_subtable_collecton_info.event_subtable_update_flag_map[ bytecounter ] & ( 1 << bitcounter ))
               {
                  if (f_mo_subtable_collecton_info.event_subtable_exist_flag_map[ bytecounter ] & ( 1 << bitcounter ))
                  {
                      *subtable_id_to_collect = ( ( (( MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE - 1 - bytecounter ) * BITS_PER_BYTE) +
                                                                                           bitcounter ) * MAX_NUM_EVENTS_PER_SUBTABLE );
                      MOC_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOControl_GetEventSubtableIDToCollect", "subtable_id_to_collect[%d]", *subtable_id_to_collect ));
                      return; /* Break once we get the first subtable ID to collect */
                  }
                  else
                  {
                     /* This subtable have been removed. So it does not exist in exist_flag_map */
                     subtable_to_be_removed = (((( MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE - 1 - bytecounter ) * BITS_PER_BYTE) +
                                                                                           bitcounter ) * MAX_NUM_EVENTS_PER_SUBTABLE );
                     MOControl_UpdateMEventTabletableCollectionStatus( MO_TABLE_COLLECTON_STARTED, FALSE, subtable_to_be_removed);
                     MOC_TB_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOControl_GetEventSubtableIDToCollect", "Subtable updated BUT DOES NOT EXIST[%d]", subtable_to_be_removed ));
                  }
               }
            }
         }
      }
   }
}


/**********************************************************************************
*
*  Function Name : MOControl_UpdateMEventTabletableCollectionStatus ()
*  Description   : This function updates event table collection status
*                : and updates data access state in case of collection completion
*  Parameters    : UBYTE collection_status
*                : BOOLEAN initial_flag
*                :   - apllicable only for event table initial acquisition case
*                : USHORT update_subtable_id
*                :   - apllicable only for event table update case
*  Changes       : f_mo_subtable_collecton_info (global variable)
*  Returns       : None.
*
************************************************************************************/
void MOControl_UpdateMEventTabletableCollectionStatus ( UBYTE collection_status, BOOLEAN initial_flag, USHORT update_subtable_id )
{
   if ( initial_flag == TRUE )
   {
      f_mo_subtable_collecton_info.moe_subtable_initial_collection_status = collection_status;
   }
   else
   {
      f_mo_subtable_collecton_info.moe_subtable_collection_status = collection_status;
      if( update_subtable_id != MO_INVALID_SUBTABLE_ID )
      {
         UBYTE bittoclear, bytetoaccess;

         bittoclear = (( update_subtable_id / MAX_NUM_EVENTS_PER_SUBTABLE ) % BITS_PER_BYTE );
         bytetoaccess = ( MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE - 1 ) - (( update_subtable_id / MAX_NUM_EVENTS_PER_SUBTABLE ) / BITS_PER_BYTE);
         CLEAR_BIT(f_mo_subtable_collecton_info.event_subtable_update_flag_map[bytetoaccess], bittoclear );
         MOC_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOControl_UpdateMEventTabletableCollectionStatus", "update_subtable_id[%d] bytetoaccess[%d], bittoclear[%d]", update_subtable_id, bytetoaccess, bittoclear ));
      }
   }

   MOC_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOControl_UpdateMEventTabletableCollectionStatus", "UpdateEventSubtable initail_moe_status[%d] moe_update_status[%d] offer status [%d]",
                                                                                f_mo_subtable_collecton_info.moe_subtable_initial_collection_status,
                                                                                f_mo_subtable_collecton_info.moe_subtable_collection_status,
                                                                                f_mo_subtable_collecton_info.moo_subtable_collection_status));
}


/**********************************************************************************
*
*  Function Name : MOControl_UpdateMOfferTableCollectionStatus()
*  Description   : This function updates offer collection status and updates
*                : data access state in case of collection completion
*  Parameters    :
*                : UBYTE collection_status
*                :
*  Changes       : f_mo_subtable_collecton_info (global variable)
*  Returns       : None.
*
************************************************************************************/
void MOControl_UpdateMOfferTableCollectionStatus ( UBYTE collection_status )
{
   f_mo_subtable_collecton_info.moo_subtable_collection_status = collection_status;
   MOC_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOControl_UpdateMOfferTableCollectionStatus", "UpdateOfferSubtable initail_moe_status[%d] moe_update_status[%d] offer status [%d]",
                                                                                f_mo_subtable_collecton_info.moe_subtable_initial_collection_status,
                                                                                f_mo_subtable_collecton_info.moe_subtable_collection_status,
                                                                                f_mo_subtable_collecton_info.moo_subtable_collection_status));
}


/**********************************************************************************
*
*  Function Name : MOControl_LockMoDataCache()
*  Description   : The updates state from IDLE to READING/WRITING, used for offer
*                : database read and write synchronization
*  Parameters    : None
*                :
*  Changes       : None
*  Returns       : STATUS.
*
************************************************************************************/
STATUS MOControl_LockMoDataCache( DB_ACCESS_CONTROL *MOO_access,  DB_ACCESS_CONTROL *MOE_access)
{
   STATUS status = NOT_OK;

   status = OpenTable(MOO_access, MOO, MO_TIMEOUT, XCONNECTION_INVALID);
   if ( status == OK )
   {
      status = OpenTable(MOE_access, MOE, MO_TIMEOUT, XCONNECTION_INVALID);
      if ( status != OK )
      {
         /* Both tables are interlinked, both has to open successfully, otherwise close opened one also */
         CloseTable(MOO_access);
         status = NOT_OK;
      }
   }
   else
   {
      status = NOT_OK;
   }

   MOC_LOCK_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOControl_LockMoDataCache","status[%d]", status));
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOControl_UnLockMoDataCache()
*  Description   : The updates state READING to IDLE, used for offer database
*                : read and write synchronization
*  Parameters    : None
*                :
*  Changes       : None
*  Returns       : STATUS.
*
************************************************************************************/
STATUS MOControl_UnLockMoDataCache( DB_ACCESS_CONTROL *MOO_access,  DB_ACCESS_CONTROL *MOE_access)
{
   STATUS status = NOT_OK;

   /* Note: This function shoudl be invoked only when MOControl_LockMoDataCache() returns OK*/

   status = CloseTable(MOO_access);
   status |= CloseTable(MOE_access);

   MOC_LOCK_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOControl_UnLockMoDataCache","status[%d]", status));
   return (status);
}


#ifdef PPV_MULTIOFFER_TEST_DUMP
/**********************************************************************************
*
*  Function Name : MOControl_DumpControlRecord()
*  Description   : This is a test routine to dump control records stored. This routine
*                : can be included with PPV_MULTIOFFER_TEST_DUMP switch.
*  Parameters    : None
*  Changes       : None
*  Returns       : None.
*
************************************************************************************/
void MOControl_DumpControlRecord(void)
{
   int map_count=0;
   MO_SUBTABLE_COLLECTON_INFO f_mo_subtable_collecton_info_dump = { 0 };
   MOControl_GetSubtableCollectionInfo( &f_mo_subtable_collecton_info_dump);
   MOC_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOControl_DumpControlRecord","MOOffer_DumpVersionRecord: num_offer_sections[%d] num_event_sections[%d]",
   f_mo_subtable_collecton_info_dump.num_offer_sections,
   f_mo_subtable_collecton_info_dump.num_event_sections));
   for(map_count = 0; map_count < 8; map_count++)
   {
      MOC_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOControl_DumpControlRecord","0x%x", f_mo_subtable_collecton_info_dump.event_subtable_update_flag_map[map_count]));
   }
   MOC_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOControl_DumpControlRecord","MOOffer_DumpVersionRecord: New version TBP[%d]",
                        f_mo_subtable_collecton_info_dump.new_moc_version_to_be_processed));
   MOC_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOControl_DumpControlRecord","MOOffer_DumpVersionRecord: eve_sub_col_count[%d] event_st_col_status[%d] offer_st_col_status[%d]",
   f_mo_subtable_collecton_info_dump.moe_subtable_initial_collection_status,
   f_mo_subtable_collecton_info_dump.moe_subtable_collection_status,
   f_mo_subtable_collecton_info_dump.moo_subtable_collection_status));
}

#endif /* PPV_MULTIOFFER_TEST_DUMP */

#endif /* PPV_MULTIOFFER_SUPPORT */

