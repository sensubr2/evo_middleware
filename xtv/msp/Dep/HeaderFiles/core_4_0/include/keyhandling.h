/*****************************************************************************
*  Copyright (c) 1996-99  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :
*  File Name           : initcore.h
*  Author              : David Cox
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.30  $$Author:   prakashk  $$Date:   Apr 25 2007 15:00:32  $
*
******************************************************************************/

/**************************************************************************/
/* stacks sizes */
/****************************************************************************/

#ifndef KEYHANDLING_H
#define KEYHANDLING_H

#define MAX_KQ_ENTRIES_SUPPORTED	15

typedef enum key_handling_status
{
	KEY_HANDLING_STATUS_NONE = 0,
	KEY_HANDLING_STATUS_CONTINUE = 1,
	KEY_HANDLING_STATUS_STOP = 2,
	KEY_HANDLING_STATUS_MAX = 3

}KEY_HANDLING_STATUS;

typedef enum key_status
{
	KEY_STATUS_NONE = 0,
	KEY_STATUS_COMPLETE = 1,
	KEY_STATUS_UP_PENDING = 2,
	KEY_STATUS_MAX = 3

}KEY_STATUS;

typedef enum key_handling_internal_state
{
	KEY_HANDLING_INTERNAL_STATE_NONE = 0,
	KEY_HANDLING_INTERNAL_STATE_TRANSITION_TO_COLLAPSED = 1,
	KEY_HANDLING_INTERNAL_STATE_TRANSITION_TO_UNCOLLAPSED = 2,
	KEY_HANDLING_INTERNAL_STATE_COLLAPSED = 3,
	KEY_HANDLING_INTERNAL_STATE_UNCOLLAPSED = 4,
	KEY_HANDLING_INTERNAL_STATE_MAX = 5

}KEY_HANDLING_INTERNAL_STATE;



#ifdef ADVANCE_KEY_EVENT

#ifndef CORE_CONFIG_MAX_KQ_ENTRIES
#define MAX_KQ_ENTRIES 10

#elif CORE_CONFIG_MAX_KQ_ENTRIES > MAX_KQ_ENTRIES_SUPPORTED
#error "Current configuration supportes the max entries as 15"

#else
#define MAX_KQ_ENTRIES	CORE_CONFIG_MAX_KQ_ENTRIES
#endif


#if defined (PRINT_KEYS) || defined (CORE_IEX_DBG)
typedef struct _key_to_keyprint_mapper
{
    ULONG api_key;
    char* key_print;

}KEY_TO_PRINT_KEY_MAPPER;

#endif

#define KH_KQDBINDX_MASK    (0xFFFFFFF0)
#define KH_KQUNIQUENUM_MASK (0x0000000F)

#define KH_KQUNIQUENUM_SHIFT (4)
#define KH_KQDBINDX_SHIFT (0)

typedef struct _hdi_to_api_key_mapper
{
    ULONG hdi_key;
    ULONG api_key;
}HDI_TO_API_MAPPER;


typedef struct _key_qualifier_db_entry
{
	BOOLEAN is_slot_used;
	BOOLEAN is_slot_read_pending;
	ULONG handle;
	KEY_QUALIFIER key_qual;

}KEY_QUALIFIER_DB_ENTRY;

typedef STATUS (*KeyHandlerFP)(ULONG event, void *payload, USHORT payload_size);

typedef struct _hci_event_handler_
{
	/*key state actually corresponds to button state in hdievent.h; 
	To eliminate any dependencies on the inclusion of header files, ULONG is put instead of Button state enum*/
    ULONG     key_state;
    KeyHandlerFP  handlerFunc;
}HCI_EVENT_HANDLER;

STATUS KH_GetKeyInfoFromHandle (
						ULONG key_handle,
						KEY_QUALIFIER* pkey_info);

KEY_HANDLING_MODE KH_GetCurrentKeyHandlingMode(void);

STATUS KH_ChangekeyHandlingMode(KEY_HANDLING_MODE new_mode);

#endif

typedef void (*DebugKeyFP)(ULONG actual_key_event, KEY_STATUS key_status);

typedef KEY_HANDLING_STATUS (*KeyActorsFP)(ULONG actual_key_event, KEY_STATUS key_status);

void GetTicksSinceLastKeyPress(ULONG *ticks);

KEY_STATUS KH_GetKeyStatus(ULONG event, void *payload, USHORT payload_size);

BOOLEAN IskeyEvent(ULONG event);

STATUS KH_HandleKey(ULONG event, void *payload, USHORT payload_size);

#endif

