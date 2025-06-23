/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Booking Reminders
*  File Name           :  booking.c
*  Author              :  Chris Jones
*  Originated          :
*
*  Description         :  Functions to deal with receiving and storing booking
*                      :  reminders. Note that this is incoming reminders from
*					   :  the EPG, not related to startEPGBookingProcess()
*
******************************************************************************/

#include <string.h>
#include "type.h"
#include "apitype.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apigui.h" /* apisienq.h, apisvm.h, apigui.h and device.h  are only here because */
#include "device.h" /* it's impossible to include appmgr.h otherwise */
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "api_cmm.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define APPMGR_DBG(params)   APPMGR_BOOK_REM_DBG(params)
#else
    #define APPMGR_DBG(params)
#endif

#define TICKS_IN_A_MINUTE		(6000)

typedef struct BOOKING_REMINDER_LIST_ENTRY{
	struct BOOKING_REMINDER_LIST_ENTRY	    *next;
	struct BOOKING_REMINDER_LIST_ENTRY	    *prev;
	APPMGR_CB_BOOK_SIGNALITVREMINDER_DATA	data;
	ULONG								    storedTime;
} BOOKING_REMINDER_LIST_ENTRY;

/* The booking reminder list contains all the reminders that we have received but not
 * yet sent to the interactive application */
static BOOKING_REMINDER_LIST_ENTRY * f_booking_reminder_list_head = NULL;
static BOOKING_REMINDER_LIST_ENTRY * f_booking_reminder_list_tail = NULL;

/* The processed list contains all the booking reminders that we have sent to the
 * iApp. We maintain this to avoid sending multiple instances of the same booking
 * reminder to the app (the EPG will send us each booking reminder once per second
 * until it is accepted, rejected or started) */
static BOOKING_REMINDER_LIST_ENTRY * f_booking_reminder_processed_list_head = NULL;

/*******************************************************************************
 *
 *  Function Name : BrowserBooking_HandleBookingReminderSignal
 *
 *  Description   :	Sends a booking reminder to Interactive.
 *					This consists of
 *					1) Storing the details of the booking reminder
 *					2) Posting a marker event
 *
 *					The EPG will send us one event per second for each outstanding
 *					reminder but the iApp only wants to receive a single event for each
 *					so we maintain a list of the reminders we've received and check
 *					each event we receive isn't in that list before storing it.
 *					In this function we also walk the list of sent reminders and clear out
 *					those which haven't had an event in the last minute.
 *
 *  Arguments     : ULONG interface_identifier      These arguments are as for an app manager
 *					void *params                    callback function. params is really pointing
 *                                                  to an APPMGR_CB_BOOK_SIGNALITVREMINDER_DATA
 *
 *  Modifies      : f_booking_reminder_list and f_booking_reminder_processed_list
 *
 *  Returns       :	status
 *
 ******************************************************************************/
STATUS APPMGRHandleBookingReminderSignal(ULONG interface_identifier, void *params)
{
	STATUS status = OK;
    APPMGR_CB_BOOK_SIGNALITVREMINDER_DATA* pReceived = (APPMGR_CB_BOOK_SIGNALITVREMINDER_DATA *)params;
	BOOKING_REMINDER_LIST_ENTRY *pProcessed = f_booking_reminder_processed_list_head;
	BOOKING_REMINDER_LIST_ENTRY *pNew;
	ULONG now;
    APPMGR_ENTRY_DBG(("APPMGRHandleBookingReminderSignal"));
    if(pReceived != NULL)
    {
        APPMGR_DBG(("APPMGRHandleBookingReminderSignal => Booking Data start"));
        APPMGR_DBG(("APPMGRHandleBookingReminderSignal pReceived->service_ref.service_id = %d", pReceived->service_ref.service_id));
        APPMGR_DBG(("APPMGRHandleBookingReminderSignal pReceived->service_ref.transport_stream_id = %d", pReceived->service_ref.transport_stream_id));
        APPMGR_DBG(("APPMGRHandleBookingReminderSignal pReceived->service_ref.original_network_id = %d", pReceived->service_ref.original_network_id));
        APPMGR_DBG(("APPMGRHandleBookingReminderSignal pReceived->event.event_start_day = %d", pReceived->event.event_start_day));
        APPMGR_DBG(("APPMGRHandleBookingReminderSignal pReceived->event.event_start_time = %d", pReceived->event.event_start_time));
        APPMGR_DBG(("APPMGRHandleBookingReminderSignal pReceived->event.event_duration = %d", pReceived->event.event_duration));
        APPMGR_DBG(("APPMGRHandleBookingReminderSignal pReceived->event.event_id = %d", pReceived->event.event_id));
        APPMGR_DBG(("APPMGRHandleBookingReminderSignal pReceived->event.event_genre = %d", pReceived->event.event_genre));
        APPMGR_DBG(("APPMGRHandleBookingReminderSignal pReceived->event.event_content = %d", pReceived->event.event_content));
        APPMGR_DBG(("APPMGRHandleBookingReminderSignal pReceived->event.event_rating = %d", pReceived->event.event_rating));
        APPMGR_DBG(("APPMGRHandleBookingReminderSignal pReceived->event.event_name = %s", pReceived->event.event_name));
        APPMGR_DBG(("APPMGRHandleBookingReminderSignal pReceived->flags = %d", pReceived->flags));
        APPMGR_DBG(("APPMGRHandleBookingReminderSignal => Booking Data end"));
    }
    else
    {
        APPMGR_DBG(("REMINDER DATA is NULL\n"));
    }

	APIGetOSTime(&now);

	/* Check whether we've already sent this reminder to the iApp */
	while (pProcessed != NULL)
	{
		/* Cache the next reminder to check. We have to do this now because we
		 * might free the current processed list entry if it has expired */
		BOOKING_REMINDER_LIST_ENTRY *next = pProcessed->next;

		if ((pReceived != NULL) &&
            (pProcessed->data.event.event_id == pReceived->event.event_id) &&
            (pProcessed->data.service_ref.service_id == pReceived->service_ref.service_id))
		{
            APPMGR_DBG(("APPMGRHandleBookingReminderSignal => found a matching event"));
			pProcessed->storedTime = now;
			pReceived = NULL;
			/* We've found a matching event so we're not going to be storing this
			 * one. Don't break just yet though, keep looping through the rest of
			 * the proceessed list looking for expired entries */
		}

		/* Check whether this entry has expired. */
		if ((now - pProcessed->storedTime) > TICKS_IN_A_MINUTE)
		{
			/* Relink the list and remove this entry */
			if (pProcessed->prev == NULL)
			{
				/* This used to be the first entry */
				f_booking_reminder_processed_list_head = pProcessed->next;
			}
			else
			{
				((BOOKING_REMINDER_LIST_ENTRY*)(pProcessed->prev))->next = pProcessed->next;
			}

			if (pProcessed->next != NULL)
			{
				((BOOKING_REMINDER_LIST_ENTRY*)(pProcessed->next))->prev = pProcessed->prev;
			}
			APIFree(pProcessed);
		}
		pProcessed = next;
	}

	if (pReceived != NULL)
	{
		/* We didn't find a matching reminder, store this one */
        APPMGR_DBG(("APPMGRHandleBookingReminderSignal => no matching reminder in the list"));

	    pNew = APIMalloc(sizeof(BOOKING_REMINDER_LIST_ENTRY));
	    if (pNew != NULL)
	    {
	        pNew->data = *pReceived;
	        /* A GENRE_SCH_GRID_EVENT just includes a pointer to the name
	         * not an actual name. Copy the name in to the newly allocated structure. */
	        strncpy((char *)(pNew->data.event_name), (char *)(pNew->data.event.event_name), APPMGR_MAX_EVENT_NAME_LEN);
	        pNew->storedTime = now;

	        /* Add this new entry to the head and sort out all the pointers */
	        pNew->prev = NULL;
	        pNew->next = f_booking_reminder_list_head;
	        if (f_booking_reminder_list_head != NULL)
	        {
		        f_booking_reminder_list_head->prev = pNew;
	        }
	        f_booking_reminder_list_head = pNew;
	        if (pNew->next == NULL)
	        {
		        /* The list was previously empty */
		        f_booking_reminder_list_tail = pNew;
	        }
        }
        else
        {
            status = ERROR;
        }
    }
    APPMGR_EXIT_DBG(("APPMGRHandleBookingReminderSignal"));
	return status;
}

/*******************************************************************************
 *
 *  Function Name : BrowserBooking_RetrieveBookingReminder
 *
 *  Description   :	Retrieves a booking Reminder from the list.
 *					Does not free the entry in the linked list, moves it to the
 *					processed list.
 *                  NB: Don't pass this function reminder data that might be
 *                  NULL, it doesn't check.
 *
 *  Arguments     : reminder_data to be filled in
 *
 *  Modifies      : reminder_data plus the globals
 *					booking_reminder_list and booking_reminder_processed_list
 *
 *  Returns       :	status
 *
 ******************************************************************************/
STATUS APPMGRRetrieveBookingReminder(APPMGR_CB_BOOK_SIGNALITVREMINDER_DATA* reminder_data)
{
	BOOKING_REMINDER_LIST_ENTRY* pFirst = f_booking_reminder_list_tail;
    APPMGR_ENTRY_DBG(("APPMGRRetrieveBookingReminder"));

	if ((f_booking_reminder_list_head != NULL) &&
		(f_booking_reminder_list_tail != NULL))
	{
		/* The list isn't empty */

	    *reminder_data = pFirst->data;
	    /* event_name in GENRE_SCH_GRID_EVENT is just a pointer, not an array.
	     * Since we just copied the actual name to a new location we now have
	     * to point it at the newly copied name */
	    reminder_data->event.event_name = (UBYTE *)reminder_data->event_name;

	    f_booking_reminder_list_tail = f_booking_reminder_list_tail->prev;

	    if (f_booking_reminder_list_tail == NULL)
	    {
		    f_booking_reminder_list_head = NULL;
	    }
	    else
	    {
		    f_booking_reminder_list_tail->next = NULL;
	    }


	    /* Move this entry to the processed list */
	    pFirst->prev = NULL;
	    pFirst->next = f_booking_reminder_processed_list_head;
	    if (f_booking_reminder_processed_list_head != NULL)
	    {
		    f_booking_reminder_processed_list_head->prev = pFirst;
	    }
	    f_booking_reminder_processed_list_head = pFirst;

        APPMGR_DBG(("APPMGRRetrieveBookingReminder return status = %d", OK));
        APPMGR_EXIT_DBG(("APPMGRRetrieveBookingReminder"));
    	return OK;
    }
    APPMGR_DBG(("BOOKING REMINDER LIST EMPTY"));
    APPMGR_DBG(("APPMGRRetrieveBookingReminder return status = %d", ERROR));
    APPMGR_EXIT_DBG(("APPMGRRetrieveBookingReminder"));
    return ERROR;
}

/*******************************************************************************
 *
 *  Function Name : APPMGRCleanupBookingReminders
 *
 *  Description   :	Walks the reminder and processed lists freeing everything.
 *                  Then disables reminders from the EPG.
 *
 *
 *  Arguments     : None
 *
 *  Modifies      : booking_reminder_list and booking_reminder_processed_list
 *
 *  Returns       :	Nothing
 *
 ******************************************************************************/
void APPMGRCleanupBookingReminders(void)
{
	BOOKING_REMINDER_LIST_ENTRY* pCurrent = f_booking_reminder_list_head;
	BOOKING_REMINDER_LIST_ENTRY* pNext;
	BOOLEAN enable = FALSE;
    APPMGR_ENTRY_DBG(("APPMGRCleanupBookingReminders"));

	while (pCurrent != NULL)
	{
		pNext = pCurrent->next;
		APIFree(pCurrent);
		pCurrent = pNext;
	}

    f_booking_reminder_list_head = NULL;
    f_booking_reminder_list_tail = NULL;

	pCurrent = f_booking_reminder_processed_list_head;
	while (pCurrent != NULL)
	{
		pNext = pCurrent->next;
		APIFree(pCurrent);
		pCurrent = pNext;
	}

    f_booking_reminder_processed_list_head = NULL;

	APPMGRInvokeOperation(APPMGR_CB_BOOK_ENABLEREMINDERS, (void*)&enable);
    APPMGR_EXIT_DBG(("APPMGRCleanupBookingReminders"));
}
