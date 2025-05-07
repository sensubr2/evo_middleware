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
*  Task/Module Name    :  DBManager: MULTIOFER OFFER SUB-TABLE PARSING 
*  File Name           :  mooffer.h
*  Author              :  Saravanan V
*  Originated          :  08/02/2007
*
*  Description         :  PPV Multioffer offer subtable parsing.
*                      :
*
******************************************************************************/

#ifndef MOOFFER_INCLUDE
#define MOOFFER_INCLUDE

#define DT_MOO_OFFER_INFO        (0xD7)
#define DT_MOO_OFFER_NAME        (0xD8)

#define DT_MOO_EVENT_INDEX_LIST  (0xD2)
#define DT_MOO_OFFER_INDEX_LIST  (0xD6)

#define DT_MOO_FECM_CONTEXT      (0xC5)

#define MOO_OFFER_SECTION_HEADER_SIZE     (11)
#define MOO_OFFER_DATA_INDEX_INFO_LENGTH	 (5) /* offer_index_length (1 byte)+ offer_index(2bytes)+length (2 bytes)*/

#define LANGCODE_LENGHT_IN_BYTES    (3)  /* 1 byte for offer Name Length */
#define DT_TAG_AND_LENGTH_SIZE      (2)  /* 2 bytes */
#define CURRENCY_CODE_SIZE          (3)

#define MAX_EVENT_INDEXES_PER_PROGRAM_OFFER  (512) /* Not in the spec - ASR-REQ-034 */ 
#define MAX_OFFER_INDEXES_PER_PACKAGE_OFFER  (127) /* According to Spec - ASR-REQ-034 */

#define MO_TIME_STORAGE_DIVIDE_OFFSET  (2)
#define MO_MAX_OFFERS               (100)

#define MO_NAME_TAG     (0xD6)
#define MO_INFO_TAG     (0xD5)
#define MO_COMM_TAG     (0xD7)
#define MO_FECM_TAG     (0xC5)

typedef struct tagOfferInfo
{
	USHORT offer_index;
	UBYTE  genre_code;
	UBYTE  morality_code;

	UBYTE  program_package_flag;
	UBYTE  copy_protect_flag;
	USHORT  reserved; 

	USHORT first_broadcast_day;
	USHORT last_broadcast_day;

	ULONG first_broadcast_time;
	ULONG last_broadcast_time;

	ULONG  offer_price;

	MEMORY_TAG  mtag_name_ref_fecm;
	MEMORY_TAG  mtag_offer_index_list;
	MEMORY_TAG  mtag_event_index_list;

}MOO_OFFER_INFO;

typedef struct tagOfferHeaderInfo
{
   USHORT   NumOffersStored;   
   USHORT   MaxNumOffers;

   MEMORY_TAG offer_memory_tag;

}MOO_OFFER_HEADER_INFO;

void ParseMooSection ( UBYTE* moe_section );

STATUS MOOffer_GetEventsInOffer (USHORT offer_id, 
                                   USHORT idx, 
                                   USHORT *num_of_events, 
                                   USHORT max_length, 
                                   GENRE_SCH_GRID_LIST *event_info_list);

STATUS MOOffer_DeleteAllOfferRecords(void);

void MOOffer_DumpOfferRecord( void );

#endif /* MOOFFER_INCLUDE */

