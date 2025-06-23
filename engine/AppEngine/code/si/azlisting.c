/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  SI Event Module                                     *
*  File Name           :  AZListing.c                                         *
*  Author              :  Raghu G                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with A-Z Feature listing          *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.6  $$Author:   adityaa  $$Date:   Apr 12 2007 14:48:58  $ *
*                                                                             *
******************************************************************************/

#include "type.h"

#ifdef FEATURE_AZ_SEARCH
/* HDI Includes */
#include "device.h"

#include "xtv1_037.h"

/* Core Includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apicagen.h"
#include "api_eve.h"
#include "apigui.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apicontext.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine Includes */
#include "cfg.h"
#include "appevent.h"
#include "appbase.h"
#include "corestubs.h"
#include "dvbsim.h"
#include "azlisting.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
		#define EPGE_DBG(params)   EPGE_AZLISTING_DBG(params)

#else
	#define EPGE_DBG(params)

#endif


static  eventSearchCallback     f_event_search_handler      =   NULL;
static  BOOLEAN                 f_is_current_enquiry_active =   FALSE;
static  TAG                     f_search_tag                =   0;

/****************************************/
/* Functions exposed to the application */
/****************************************/

/* Register the application with Engine to recieve az search notifications  */
STATUS
    ENGAPIAZListingRegisterHandler(_in_ eventSearchCallback handler)
    {
    	 EPGE_ENTRY_DBG((" ENGAPIAZListingRegisterHandler "));
        f_event_search_handler  =   handler;
        EPGE_EXIT_DBG((" ENGAPIAZListingRegisterHandler "));
        return OK;
    }


/* This API Starts the az event search based on the filter given  */
STATUS
    ENGAPIAZListingStartSearch(_in_ AZ_LIST_SEARCH_CRITERIA* search_criteria)
    {
        STATUS  status  =   ERROR;

   	 EPGE_ENTRY_DBG((" ENGAPIAZListingStartSearch"));
        if((search_criteria != NULL)  && (f_is_current_enquiry_active == FALSE))
        {
            f_search_tag    =   (void*)0xFFFF;
            status = APICommenceEventAZEnquiry (search_criteria, &f_search_tag);

            if((status == AZ_SEARCH_IN_PROGRESS) || (status == SUCCESS_AZ_SEARCH))
            {
                f_is_current_enquiry_active =  TRUE;
            }
			else
			{
				EPGE_DBG(("NOTICE:APICommenceEventAZEnquiry Failed"));
			}
        }
	 EPGE_EXIT_DBG((" ENGAPIAZListingStartSearch"));
        return status;
    }


/* This API gets the information of the event retrieved using the az filter  */
STATUS
    ENGAPIAZListingGetEventInfo(_in_ AZ_NAVIGATION_DIRECTION navigation_direction,
                                _in_ UBYTE number_of_events_to_skip,
                                _out_ SEARCHED_EVENT_TYPE *event_type,
                                _in_out_ LOCATOR *locator, _in_ LOCATOR *collapsed_evt_loc)
    {
        STATUS          status    =   ERROR;
        DVB_EVENT_REF   search_event_ref    =   {0};

	EPGE_ENTRY_DBG((" ENGAPIAZListingGetEventInfo "));
        if(event_type != NULL && locator != NULL)
        {
            search_event_ref = collapsed_evt_loc->loc.evt_ref;

            status = APIGetAZEvent (f_search_tag, navigation_direction,
                                    number_of_events_to_skip,
                                    event_type, &search_event_ref);


            /* Check for error condition returned by Core, which is NOT_OK */
            if(status != NOT_OK)
            {
                  locator->loc_type = LOCATOR_TYPE_DVB_EVENT;
                  locator->loc.evt_ref = search_event_ref;
                  status = OK;
            }
			else
			{
				EPGE_DBG(("NOTICE:APIGetAZEvent Failed"));
            }
        }
        EPGE_EXIT_DBG((" ENGAPIAZListingGetEventInfo"));
        return status;
    }


/* Get Event Information at the given index */
STATUS
    ENGAPIAZListingGetEventInfoAtIndex(_in_ AZ_NAVIGATION_DIRECTION navigation_direction,
                                       _in_ UBYTE number_of_events_to_skip,
                                       _out_ SEARCHED_EVENT_TYPE *event_type,
                                       _in_out_ LOCATOR *locator, _in_ LOCATOR *collapsed_evt_loc)
    {
        STATUS  status        =   ERROR;
        LOCATOR dummy_locator =   {0};

	 EPGE_ENTRY_DBG((" ENGAPIAZListingGetEventInfoAtIndex"));
        if(event_type != NULL && locator != NULL)
        {
            /* Get the element At index, by skipping to that location */
            status = ENGAPIAZListingGetEventInfo(navigation_direction,
                                             number_of_events_to_skip,
                                             event_type,
                                             locator,
                                             collapsed_evt_loc);


            if(status == OK)
            {

                if(navigation_direction == NAVIGATE_FORWARD)
                {
                    navigation_direction =  NAVIGATE_BACKWARD;
                }
                else
                {
                    navigation_direction =  NAVIGATE_FORWARD;
                }

                /* Restore the current index by jumping back to that location */
                status = APIGetAZEvent (f_search_tag, navigation_direction,
                                    number_of_events_to_skip,
                                    event_type, &(dummy_locator.loc.evt_ref));

				if(status == NOT_OK)
				{
					EPGE_DBG(("NOTICE:APIGetAZEvent Failed"));
            }

        }
			else
			{
				EPGE_DBG(("NOTICE:ENGAPIAZListingGetEventInfo Failed"));
			}
        }
		EPGE_EXIT_DBG((" ENGAPIAZListingGetEventInfoAtIndex status = %d",status));
        return status;
    }

/* This API closes the search and the list is no longer used to
   retrieve the data. */
STATUS
    ENGAPIAZListingStopSearch()
    {
        STATUS  status = ERROR;

	EPGE_ENTRY_DBG((" ENGAPIAZListingStopSearch "));
        if(f_is_current_enquiry_active == TRUE)
        {
            status = APIFinishEventAZEnquiry (f_search_tag);

            if(status == OK)
            {
                f_is_current_enquiry_active     =   FALSE;
            }
        }
		EPGE_EXIT_DBG((" ENGAPIAZListingStopSearch status = %d",status));
        return status;
    }

STATUS
    ENGAPIAZListingGetNumNormalEvents(_out_ USHORT* number_of_events)
    {
        STATUS  status = ERROR;

	EPGE_ENTRY_DBG((" ENGAPIAZListingGetNumNormalEvents "));
        if(number_of_events != NULL)
        {
            status = APIGetAZEventCount(f_search_tag, NORMAL_EVENT, number_of_events);
        }
		EPGE_EXIT_DBG((" ENGAPIAZListingGetNumNormalEvents status = %d",status));
        return status;
    }

/* Returns the number of collapsed events */
STATUS
    ENGAPIAZListingGetNumCollapsedEvents(_in_ LOCATOR* locator,
                                         _out_ USHORT* number_of_events)
    {
        STATUS                  status                      =   ERROR;
        SEARCHED_EVENT_TYPE     curr_event_type             =   NORMAL_EVENT;
        LOCATOR                 curr_event_loc              =   {0};
        BOOLEAN                 is_equal                    =   FALSE;

	  EPGE_ENTRY_DBG((" ENGAPIAZListingGetNumCollapsedEvents "));
        if(locator != NULL && number_of_events != NULL)
        {
            status = ENGAPIAZListingGetEventInfo(NAVIGATE_FORWARD,
                                        0,
                                        &curr_event_type,
                                        &curr_event_loc,
                                        locator);

            if(status == OK)
            {
                status = ENGAPIAppBaseEqualLocator(locator, &curr_event_loc, &is_equal);
            }
			else
			{
				EPGE_DBG(("NOTICE:ENGAPIAZListingGetEventInfo Failed"));
			}

            if((status == OK) && (is_equal == TRUE)
                && (curr_event_type == MAIN_COLLAPSED_EVENT))
            {
                status = APIGetAZEventCount(f_search_tag, curr_event_type, number_of_events);
            }
        }
	 	EPGE_EXIT_DBG((" ENGAPIAZListingGetNumCollapsedEvents status = %d",status));
        return status;
    }

/* Returns the index of the event, match with the jump string */
STATUS
    ENGAPIAZListingGetEventIndexFromList(_in_ UBYTE* jump_string,
                                         _out_ ULONG* event_index)
    {
        STATUS                  ret_status          =   ERROR;

		/*Functionality need to implement for MHCore based code*/

        return ret_status;
	}

/****************************************/
/* Internal functions */
/****************************************/

/* Notifies the application that the AZ Event search is succesful */
STATUS
    AZLISTING_Handler(_in_ ULONG  event,_in_ void *payload)
    {
        STATUS  status  =   ERROR;

        if(f_event_search_handler != NULL)
        {
            f_event_search_handler((UBYTE)0);
            status = OK;
        }
        return status;
    }

#endif /* FEATURE_AZ_SEARCH */

