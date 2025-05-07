/*****************************************************************************
*  Copyright (c) 2008  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.0
*  Task/Module Name    :  DBManager: MULTIOFER CONTROL SUB-TABLE PARSING 
*  File Name           :  mocontrol.h
*  Author              :  Saravanan V
*  Originated          :  07/03/2008
*
*  Description         :  PPV Multioffer control table.
*                      :
*
******************************************************************************/

#ifndef MOCONTROL_INCLUDE 
#define MOCONTROL_INCLUDE

/* The following states are stored in only 3 bits */
#define MO_TABLE_COLLECTON_NOT_STARTED  (0x01)
#define MO_TABLE_COLLECTON_STARTED      (0x02)
#define MO_TABLE_COLLECTON_COMPLETED    (0x03)

#define MO_INVALID_SUBTABLE_ID          (0xFFFF)
#define MO_INVALID_INDEX                (0xFFFF) /* This is used in comparison with service index 
                                                  * and offer index only. It is reasonable to assume that 
                                                  * number of services or offers will not cross 65535 */
#define MO_INVALID_VERSION              (0xFF)

#define SECTION_VERSION(data) (((data & 0x3E )>>1))

#define CLEAR_BIT(value, i) (value &= ~(1 << i))


#define MOC_EXTRACT_UPDATE_FLAG(data) (((data & 0x80 )>>7))
#define MOC_EXTRACT_NUM_SECTIONS(MSB, LSB) (((MSB & 0x3E )>>1)|LSB)

#define MOC_SECTION_HEADER_SIZE           (8)
#define MOC_TID_FLAG_NUM_SECTION_SIZE     (3) /* 1 byte for table id, 2 bytes for update flag and number of sections*/
#define MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE  (32) /* in bytes Please refer the spec - ASR-REQ-034 */ 

typedef struct tagMoSubtableCollectionInfo
{
   USHORT num_offer_sections;
   USHORT offer_table_update_flag;
   USHORT num_event_sections;
   USHORT event_table_update_flag;

   UBYTE  event_subtable_update_flag_map[MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE];

   UBYTE  new_moc_version_to_be_processed;
   UBYTE  moe_subtable_initial_collection_status;    /* Updates can be handled only when the initial acquisition is completed successfully*/
   UBYTE  moe_subtable_collection_status;
   UBYTE  moo_subtable_collection_status;
   UBYTE  event_subtable_exist_flag_map[MOC_EVENT_SUBTABLE_UPDATE_FLAG_SIZE];
}MO_SUBTABLE_COLLECTON_INFO;

void ParseMocSection ( UBYTE* moc_section );
void   MOControl_InitialseMoSubtableCollectionInfo(void);
STATUS MOControl_GetSubtableCollectionInfo(MO_SUBTABLE_COLLECTON_INFO *mo_collecton_info );
void   MOControl_GetEventSubtableIDToCollect ( USHORT *subtable_id_to_collect );
void MOControl_UpdateMEventTabletableCollectionStatus (  UBYTE collection_status, BOOLEAN initial_flag, USHORT update_subtable_id );
void MOControl_UpdateMOfferTableCollectionStatus ( UBYTE collection_status );

BOOLEAN MOControl_IsOfferAndEventTableCollectionCompleted (void);

STATUS MOControl_LockMoDataCache( DB_ACCESS_CONTROL *MOO_access,  DB_ACCESS_CONTROL *MOE_access);
STATUS MOControl_UnLockMoDataCache( DB_ACCESS_CONTROL *MOO_access,  DB_ACCESS_CONTROL *MOE_access);

void MOControl_DumpControlRecord(void);

#endif /* MOCONTROL_INCLUDE */

