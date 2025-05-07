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
*  Task/Module Name    :  ADAM header file
*  File Name           :  adam.h
*  Author              :  Shri Ganesh S
*  Originated          :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   ramaraom  $$Date:   Dec 10 2006 11:46:08  $
*
******************************************************************************/
#ifdef AZ_MODULE
#ifndef AZ_ADAM_INCLUDED
#define AZ_ADAM_INCLUDED

/* Buffer for Tag list */
extern AZ_SEARCH_TAG_LIST az_search_tag_list [MAX_NO_OF_SEARCH_REQUESTS];

/* Buffer for Main event & collapsed event */
extern AZ_MAIN_EVENT_LIST 		*main_event_list_pointer;
extern AZ_COLLAPSED_EVENT_LIST *collapsed_event_list_pointer;
extern UBYTE event_data_buffer [MAX_NO_OF_AZ_EVENTS * sizeof(AZ_MAIN_EVENT_LIST)];

/* Buffer for first & second letter index */
extern UBYTE letter_map_list[BYTE_OFFSET];
extern USHORT letter_index_list[MAX_NO_OF_LANG_CHARS][MAX_NO_OF_LANG_CHARS];

/* Buffer for service map table */
extern AZ_SERVICE_KEY_MAP az_service_key_map_list [MAX_NO_OF_AZ_SERVICES];

extern USHORT total_no_of_normal_events,
              total_no_of_collapsed_events;

extern UBYTE success_in_updating_az_data;

STATUS ADAMInitialize (ULONG iso_lang_code);
void ADAMFlushAllAZData (void);
void ADAMFlushLetterAndEventAZData (void);
STATUS ADAMInformLanguageChanged (ULONG iso_lang_code);

STATUS ADAMProcessLangSection (UBYTE *section);
STATUS ADAMProcessServSection (UBYTE *section);
STATUS ADAMProcessEventSection (UBYTE *section);

USHORT ADAMGetCurrentLanguageCode(void);
UBYTE ADAMGetNumberOfEmtModuleIds(void);
USHORT ADAMGetEmtModuleId(UBYTE moduleIndex);
void ADAMGetBackupInAZMultiBuffer(void);

#ifdef AZ_MULTIPLE_BUFFER
extern USHORT total_no_of_normal_multi_buffer_events;
extern UBYTE letter_map_multi_buffer_list[BYTE_OFFSET];
extern USHORT letter_index_multi_buffer_list[MAX_NO_OF_LANG_CHARS][MAX_NO_OF_LANG_CHARS];
extern AZ_COLLAPSED_EVENT_LIST *collapsed_event_list_multi_buffer_pointer;
extern UBYTE event_data_multi_buffer [MAX_NO_OF_AZ_EVENTS * sizeof(AZ_MAIN_EVENT_LIST)];
extern AZ_MAIN_EVENT_LIST 		*main_event_list_multi_buffer_pointer;
extern USHORT total_no_of_collapsed_multi_buffer_events;
extern void SetEnquiryStatus(UBYTE check_enquiry_status);
extern UBYTE GetEnquiryStatus();
#endif



#endif /* AZ_ADAM_INCLUDED */
#endif /* AZ_MODULE */




