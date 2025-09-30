/*
    Copyright (c) NDS Limited 2005-2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef ASM_EVENT_H_
#define ASM_EVENT_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
/* included the define to resolve unknown type name 'SFM_API_SESSION_HANDLE  */
#define DISABLE_SYSINIT_DEPENDENCIES

#ifndef DISABLE_SYSINIT_DEPENDENCIES
#include "sysinit_api.h"
#include "mcm_mediaconn.h"
#else
#include "asm_common.h"
#endif /* #ifndef DISABLE_SYSINIT_DEPENDENCIES */
#ifndef DISABLE_SFM_DEPENDENCY
#include "sfm_api_mpeg.h"
#endif
#include "semaphore.h"
#include "systemobject.h"

/* project include files */
#include "asm_deviceman.h"
#include "asm_common_internal.h"
#include "asmlib.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum ASM_MEDIACONN_ACTION_
{
    ASM_MEDIACONN_ACTION_UNDEF,
    ASM_MEDIACONN_ACTION_OPEN,
    ASM_MEDIACONN_ACTION_PREPARE,
    ASM_MEDIACONN_ACTION_RUN,
    ASM_MEDIACONN_ACTION_STOP,
    ASM_MEDIACONN_ACTION_FREE,
    ASM_MEDIACONN_ACTION_CLOSE,
    ASM_MEDIACONN_ACTION_REG_ACT_LISTENER,
    ASM_MEDIACONN_ACTION_UNREG_ACT_LISTENER,
    ASM_MEDIACONN_ACTION_REG_MSO_LISTENER,
    ASM_MEDIACONN_ACTION_UNREG_MSO_LISTENER,
    ASM_MEDIACONN_ACTION_UPDATE_MSO,
    ASM_MEDIACONN_ACTION_LAST_VALUE
} ASM_MEDIACONN_ACTION;

typedef struct
{
    MCM_MEDIACONN_HANDLE replace_mc_handle;
    MCM_MEDIACONN_TYPE mc_type;
    SYSTEMLOCATOR_Handle source_locator;
    SYSTEMLOCATOR_Handle destination_locator;
} ASM_MEDIACONN_OPEN_PARAMS;

typedef struct
{
    ASM_MEDIACONN_ACTION action;
    MCM_MEDIACONN_HANDLE mc_handle;
    bool post_on_completion;
	SYSTEMUTIL_THR_Mutex_t	*pCompletionMutex;
	SYSTEMUTIL_THR_Cond_t	*pCompletionCond;
    SYSTEM_STATUS * result;
    union {
        ASM_MEDIACONN_OPEN_PARAMS open_params;
        ASM_DEVICEMAN_Activity prepare_free_activity;
        ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER activity_listener;
        ASM_MSO_LISTENER mso_listener;
        SYSTEMOBJECT_HANDLE mso_handle;
    } parameter;
} ASM_ITC_PL_MEDIACONN_DEVICEMAN_EVENT;

typedef struct ASM_SYSINIT_CB_PARAMS_TAG_
{
    ASM_RUN_LEVEL_REQUEST new_run_level;
#ifndef DISABLE_SYSINIT_DEPENDENCIES
    SYSINIT_ComponentHandle handle;
#endif /* !DISABLE_SYSINIT_DEPENDENCIES */
} ASM_SYSINIT_CB_PARAMS;

typedef struct ASM_SYSINIT_COMPLETION_PARAMS_TAG_
{
    ASMLIB_RunLevelState new_run_level;
} ASM_SYSINIT_COMPLETION_PARAMS;

typedef struct _ASM_SECTION_DATA
{
    ASM_SFM_SECTION_REQUEST_HANDLE m_hRequest;
    SYSTEM_STATUS m_nStatus;
    ASM_SFM_UserTag m_nUserTag;
    ASM_SFM_SECTION_HANDLE m_hSection;
}ASM_SECTION_DATA;

typedef struct _ASM_INDEX_DATA
{
	ASM_COMMON_SESSION_HANDLE hSession;
	uint32_t eEventType;
	xint64_t nIndexTimeOffset;
	xint64_t nPacketNumber;
}ASM_INDEX_DATA;

typedef struct _ASM_STATE_CHANGE_DATA
{
	ASM_COMMON_SESSION_HANDLE m_hSession;
	SYSTEM_STATUS m_nStatus;
}ASM_STATE_CHANGE_DATA;

typedef struct _ASM_PROMO_IN_SUB_START_NOTIFY_EVENT
{
	ASM_COMMON_SESSION_HANDLE hSession;
	SYSTEMOBJECT_HANDLE mso_handle;
}ASM_PROMO_IN_SUB_START_NOTIFY_EVENT;

typedef enum ASM_EVENT_TYPE_TAG_
{
  E_ASM_EVENT_TYPE_UNDEF = 0,
  E_ASM_EVENT_TYPE_SHUTDOWN,
  E_ASM_EVENT_TYPE_RUN_LEVEL_CHANGED,
  E_ASM_EVENT_TYPE_RUN_LEVEL_COMPLETE,
  E_ASM_EVENT_TYPE_DEVICEMAN,
  E_ASM_EVENT_TYPE_SECTION_RECEIVED,
  E_ASM_EVENT_TYPE_INDEX_RECEIVED,
  E_ASM_EVENT_TYPE_STATE_CHANGE_RECEIVED,
  E_ASM_EVENT_TYPE_SESSION_FSM_INPUT,
  E_ASM_EVENT_TYPE_SESSION_SUSPENDED,
  E_ASM_EVENT_TYPE_SESSION_STOPPED,
  E_ASM_EVENT_TYPE_SESSION_RELEASE,
  E_ASM_EVENT_TYPE_ASMLIB_SESSION_DESTROYED,
  E_ASM_EVENT_TYPE_ASM_MPL_SESSION_DESTROYED,
  E_ASM_EVENT_TYPE_SUBSCRIBER_INFO_UPDATE,
  E_ASM_EVENT_TYPE_SUBSCRIBER_CONFIG_UPDATE,
  E_ASM_EVENT_TYPE_SUBSCRIPTION_STATUS_CHANGED,
  E_ASM_EVENT_TYPE_NOTIFY_PROMO_AT_SUBSTITUTION_START,
  E_ASM_EVENT_TYPE_LAST
}ASM_EVENT_TYPE;

typedef union ASM_EVENT_DATA_TAG_
{
 ASM_SYSINIT_CB_PARAMS cbParams;
 ASM_ITC_PL_MEDIACONN_DEVICEMAN_EVENT devicemanData;
 ASM_SYSINIT_COMPLETION_PARAMS completionParams;
 ASM_SECTION_DATA sectionData;
 ASM_INDEX_DATA indexData;
 ASM_STATE_CHANGE_DATA stateData;
 ASM_PROMO_IN_SUB_START_NOTIFY_EVENT promoNotifyEvent;
}ASM_EVENT_DATA;

SYSTEM_STATUS ASM_SendMessage(ASM_EVENT_TYPE eType,
							  const void* pData,
							  uint32_t nDataLength);

SYSTEM_STATUS ASM_Session_ReceiveMessage(ASM_EVENT_TYPE eEventType,
										 const uint32_t* pPayload,
										 uint32_t nPayloadSize);
#endif  /* ASM_EVENT_H_ */

