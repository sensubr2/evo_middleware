/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : CAL
*  File Name        : api_event_property_internal.h
*  Author           : Rohit Ballurgi
*  Originated       : 11/2/2012
*
*  Description      : only api_event_property.c source file is supposed
*                     to include this header file
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "coredbg.h"

/* Intra module includes */
#include "event_property.h"

#ifdef ENABLE_EVENT_PROPERTY_SUPPORT
/********************************** Macros ********************************/
#define MAX_EVENT_PROPERTY_SESSIONS (1)
#define MAX_EVENT_PROPERTY_HANDLERS (3)

/************************ Global Veriale declarations *********************/
OS_EVENT *f_event_property_sem;

EVENT_PROPERTY_SESSION f_session_obj[MAX_EVENT_PROPERTY_SESSIONS];

#define MAX_REQ_IDENTIFIER_VALUE (32767)


EventPropertyHandler f_EventPropertyHandler[MAX_EVENT_PROPERTY_HANDLERS];


/************************ Static Function declarations *********************/
static void InitEventPropertySessionObj(void);

static EVENT_PROPERTY_SESSION *FindFreeSession(void);

static ULONG RequestEventPropertySession(const EVENT_PROPERTY_REQUEST *req, EVENT_PROPERTY_RESPONSE *resp);

static STATUS DestroyEventPropertySession(ULONG session_id);

static EventPropertyCallback GetEventPropertyCallbackFunction(ULONG session_id);

static ULONG GetUniqueReqId(void);

static void RegisterObjectHandlers(void);

static void RegisterCalHandler(void);

static void RegisterDvbHandler(void);

static void RegisterAggregator(void);

static void CalHandler(ULONG session_id, UBYTE next_handler_indx, EventPropertyHandler callback);

static void DvbHandler(ULONG session_id, UBYTE next_handler_indx, EventPropertyHandler callback);

static void Aggregator(ULONG session_id, UBYTE next_handler_indx, EventPropertyHandler callback);

static void EventPropertyHandlerCB(ULONG session_id,
                                       UBYTE next_handler_indx,
                                       EventPropertyHandler callback);

static STATUS ValidateParamters(const EVENT_PROPERTY_REQUEST *request,
                                EVENT_PROPERTY_RESPONSE *response,
                                ULONG *request_handle);
#endif /* ENABLE_EVENT_PROPERTY_SUPPORT*/

extern STATUS IsServiceAvailableInCAL(const SERVICE_REF *this_service_ref);
