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
*  Task/Module Name    :  AZ Event Listing
*  File Name           :  eve.h
*  Author              :  Shri Ganesh S
*  Originated          :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   ramaraom  $$Date:   Dec 10 2006 11:47:00  $
*
******************************************************************************/
#ifdef AZ_MODULE
#ifndef AZ_EVE_INCLUDED
#define AZ_EVE_INCLUDED

#define ENGLISH_15_BIT_CODE				0x11A6

#define MAX_NO_OF_SEARCH_REQUESTS		(1)

#define NUMERIC_CHAR_COUNT 				(10)
#define SPECIAL_CHAR_COUNT 				(04) /* 4 chars "- _ , ." */

/* This set of values are for ENGLISH language only */
/*  We should have seperate details for other languages*/
#define ENGLISH_LANG_CHAR_COUNT 		(26)
#define MAX_NO_OF_ENGLISH_LANG_CHARS 	(ENGLISH_LANG_CHAR_COUNT + NUMERIC_CHAR_COUNT + SPECIAL_CHAR_COUNT)
#define MAX_MODULES_PER_ENGLISH_CHAR 	30

#define MAX_NO_OF_LANG_CHARS 		 	MAX_NO_OF_ENGLISH_LANG_CHARS

/*
 * The order of storing is
 * <-- Alphabets ---> <--- Numbers ---> <--- Special Character --->
 *
 */

#define MAX_NO_OF_AZ_SERVICES		(200)

#ifndef AZ_MULTIPLE_BUFFER
#define MAX_NO_OF_AZ_HOURS			(36)
#else
#define MAX_NO_OF_AZ_HOURS			(2)
#endif

#define NO_OF_AZ_EVENTS_PER_HOUR	(2)
#define MAX_NO_OF_AZ_EVENTS			(MAX_NO_OF_AZ_SERVICES * \
									MAX_NO_OF_AZ_HOURS * \
									NO_OF_AZ_EVENTS_PER_HOUR)

#ifdef AZ_MULTIPLE_BUFFER
typedef enum {

	OUTSIDE_AZ_SCREEN   = 0x01,
	INSIDE_AZ_SCREEN    = 0x02,
	UPDATE_AZ_PENDING   = 0x04

}AZ_ENQUIRY_STATUS;
#endif


typedef struct az_service_key_map
{
    USHORT service_key;
    SERVICE_REF service_ref;
}AZ_SERVICE_KEY_MAP;

typedef struct az_main_event_list
{
    USHORT event_id;
    UBYTE content_nibble_level;
    UBYTE epg_info_bits;
    USHORT collapsed_event_index;
    UBYTE service_map_index;
    UBYTE no_of_collapsed_events;
}AZ_MAIN_EVENT_LIST;

typedef struct az_collapsed_event_list
{
    USHORT event_id;
    UBYTE service_map_index;
    UBYTE Reserved;
}AZ_COLLAPSED_EVENT_LIST;

typedef struct az_search_tag_list
{
	AZ_LIST_SEARCH_CRITERIA search_criteria;
	USHORT 	main_event_current_index;
	USHORT 	collapsed_event_current_index;
	UBYTE   commence_status;
	UBYTE   search_status;
}AZ_SEARCH_TAG_LIST;

STATUS EVEGetFreeTag (TAG *search_result_tag);
STATUS EVEGetTagStatus (TAG search_result_tag);
STATUS EVEFreeTagStatus (TAG search_result_tag);
STATUS EVECanUpdateAZDataStructures (void);

STATUS EVECommenceEventAZEnquiry (AZ_LIST_SEARCH_CRITERIA *search_criteria, TAG search_result_tag);

STATUS EVEGetAZEvent (TAG search_result_tag,
                     AZ_NAVIGATION_DIRECTION navigation_direction,
					 UBYTE number_of_events_to_skip,
					 SEARCHED_EVENT_TYPE *event_type,
					 DVB_EVENT_REF *search_event);
STATUS EVEGetAZEventCount (USHORT search_list_index, SEARCHED_EVENT_TYPE event_type, USHORT *number_of_events);

STATUS EVEGetNextNormalEvent (USHORT search_list_index);
STATUS EVEGetPrevNormalEvent (USHORT search_list_index);
STATUS EVEGetNextCollapsedEvent (USHORT search_list_index);
STATUS EVEGetPrevCollapsedEvent (USHORT search_list_index);
STATUS EVESearchAZTable(USHORT search_list_index);

UBYTE EVEGetLangFirstCharPosition (USHORT lang_letter);
UBYTE EVEGetNextLetterMapListIndex (USHORT lang_letter);

UBYTE EVEGetLangSecondCharPosition (USHORT lang_letter);
UBYTE EVEGetEngLangSecondCharPosition (USHORT eng_lang_letter);


#ifdef AZ_MULTIPLE_BUFFER
void SetEnquiryStatus(UBYTE enquiry_status);
UBYTE GetEnquiryStatus(void);
void ResetEnquiryStatus(UBYTE check_enquiry_status);
#endif


#endif /* AZ_EVE_INCLUDED */
#endif /* AZ_MODULE */




