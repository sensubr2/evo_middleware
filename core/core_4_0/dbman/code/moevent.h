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
*  Task/Module Name    :  DBManager: MULTIOFER EVENT SUB-TABLE PARSING 
*  File Name           :  moevent.h
*  Author              :  Saravanan V
*  Originated          :  19/02/2008
*
*  Description         :  PPV Multioffer event subtable parsing.
*                      :
*
******************************************************************************/

#ifndef MOEVENT_INCLUDE
#define MOEVENT_INCLUDE


#define EVENT_INDEX_LENGTH_VALUE   (2) /* Constant refer spec - ASR-REQ-034*/
#define EVENT_INDEX_INFO_LENGHT    (5) /* event_index_length (1 byte) + event_index ( 2 bytes ) + event_descriptor_length and  Reserved (2 bytes) */
#define MOE_SECTION_HEADER_SIZE    (11)

#define MOE_MAX_SERVICE_LOCATOR_PER_SUBTABLE  (248)  /* According to Spec - ASR-REQ-034 */
#define MOE_MAX_EVENT_INFO_PER_SUBTABLE       (256) /* According to Spec - ASR-REQ-034*/

#define DT_MOE_EVENT_INFO        (0xD3)
#define DT_MOE_SERVICE_LOCATION  (0xD9)

#define MAX_PPV_MO_SEVICES       (50) /* 36 services as per plan and 14 for future use, this could vary from customer to customer */
#define MO_INVALID               (0xFFFF)

#define MAX_NUM_EVENTS_PER_SUBTABLE  (256)  /* 256 events per subtable * 256 = 65536 Please refer spec for more info*/
#define MOE_MAX_EVENT_SUBTABLE       (256)
#define BITS_PER_BYTE   (8)

#define MAX_MOE_EVENTS_PER_SEARCH        (200)


typedef struct tagMoeSubtableInfo
{
   UBYTE   section_stored_mask;  /* Maximum 8 sections per subtable - refer spec - ASR-REQ-034*/
   UBYTE   reserved[3]; 

   MEMORY_TAG  mtag_section_head;
}MOE_SUBTABLE_INFO;

typedef struct tagMoeEidxSidx
{
   USHORT event_id;
   USHORT service_index;
}MOE_EID_SIDX; /* Event index service index pair */

typedef struct tagMoeSectionInfo
{
   UBYTE    NumofServices;  /* Max 248 service Locator - refer spec - ASR-REQ-034 */
   USHORT   NumOfEvents;  /* 256 events per subtable- refer spec - ASR-REQ-034 */
   UBYTE    section_number; 

   MEMORY_TAG  mtag_service_index_list;
   MEMORY_TAG  mtag_event_info_list;
   MEMORY_TAG  mtag_next_section;
}MOE_SECTION_INFO;

typedef struct tagMoeServiceInfo
{
   USHORT  service_index;
   USHORT  transport_stream_id;
   USHORT  original_network_id;  
   USHORT  service_id;
}MOE_SERVICE_INFO;

typedef struct tagMoeEventInfo
{
   USHORT  base_offer_index;
   USHORT  service_index;  
   USHORT  event_id;
   USHORT  event_index;
}MOE_EVENT_INFO;

typedef struct tagEventServiceHeaderInfo
{
   USHORT   numMoeSectionsStored;
   USHORT   maxNumOfSubTables;

   USHORT   numOfServiceLocatorsStored;
   USHORT   maxNumOfServiceLocators;

   MEMORY_TAG mtag_event_subtable;
   MEMORY_TAG mtag_service_locator;

}MOE_EVENT_SERVICE_HEADER_INFO;
typedef struct 
{
   ULONG time;
   USHORT date;
}TIME_DATE;

#define HOURS_PER_DAY (24)


USHORT ParseMoeSection( UBYTE* moe_section );
STATUS MOEvent_AllocateEventServiceDatabaseMemory ( const USHORT numOfSubtableRecordsReccords );
STATUS MOEvent_RetreiveOfferIndex ( const DVB_EVENT_REF  *event_reference, USHORT  *offer_index  );
STATUS MOEvent_DeleteEventRecord(const USHORT subtable_id );
STATUS MOEvent_DeleteAllEventRecords(void);
STATUS MOEvent_DeleteUpdatedEventRecords(void);
void MOEvent_DumpEventRecords ( void );
void MOEvent_RetreiveOfferIndex_Test_Routine ( void );
void MOEvent_DumpServiceInfo(void);
void MOEvent_GetServiceIDXAndDVBEventIDByEventIDX( USHORT event_index_to_search, MOE_EID_SIDX* sidx_DVB_eid_pair, USHORT *local_event_count);
void MOEvent_GetDistinctServices(MOE_EID_SIDX *moe_event_reference, USHORT *service_indexes_buffer,
                  USHORT event_count, USHORT *number_of_diff_services);
STATUS MOEvent_GetSerRefFromSerIndex( USHORT service_index, SERVICE_REF *service_ref );

#endif /* MOEVENT_INCLUDE */

