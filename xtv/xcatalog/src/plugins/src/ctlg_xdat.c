/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h" 
#include "catalog_common.h"
#include "xtv1_037.h"
#include "ctlg_xdat.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

struct EVENT_STATUS_
{
		XUSHORT             status_num;
		XCHAR               status_name[20];
};
typedef struct EVENT_STATUS_        EVENT_STATUS;

typedef enum _ERROR_CODE {
	NO_ERR = 0,
	XDAT_LOG_FAILED,
	GET_INTERNAL_HANDLE_FAILED,
	GET_NUM_ITEMS_FAILED,
	GET_ITEM_FAILED,
	GET_PROP_FAILED,
	IS_PROP_INITIALIZED_FAILED,
	COMPARE_LOCATOR_FAILED,
	DISPLAY_PROP_FAILED
} ERROR_CODE;


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

EVENT_STATUS        events_statuses[E_XEVENT_STAT_LAST]; // for statistics collection

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies 
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_EventsStatus(void)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_EventsStatus)

    XSTATUS             stat = X_OK;		//function status
    XCATHANDLE          catalog_handle;
    XPROGHANDLE			prog_handle;
    XULONG              num = 0;
	XULONG              i;
	XULONG				event_id;
	XULONG				event_stat;  //temporary, should be "optimized"
    XULONG              event_reason;
	XUSHORT				status_idx;
	ERROR_CODE			error_code = NO_ERR;
	
	/* initialization of event_status structure */

    for (status_idx = 0; status_idx < E_XEVENT_STAT_LAST; status_idx++)
	{
		events_statuses[status_idx].status_num = 0;
		memset (events_statuses[status_idx].status_name, 0, 20);

		switch (status_idx)
		{
		case E_XEVENT_STAT_RECORD:
            strncpy((char *)events_statuses[status_idx].status_name, "RECORD", 6);
		    break;
	    case E_XEVENT_STAT_RECORDING:
            strncpy((char *)events_statuses[status_idx].status_name, "RECORDING", 9);
		    break;
	    case E_XEVENT_STAT_PARTIAL_RECORDING:
            strncpy((char *)events_statuses[status_idx].status_name, "PARTIAL_RECORDING", 17);
			break;
		case E_XEVENT_STAT_FAILED_RECORDING:
            strncpy((char *)events_statuses[status_idx].status_name, "FAILED_RECORDING", 16);
			break;
		case E_XEVENT_STAT_RECORDED:
            strncpy((char *)events_statuses[status_idx].status_name, "RECORDED", 8);
			break;
		case E_XEVENT_STAT_PARTIAL_RECORDED:
            strncpy((char *)events_statuses[status_idx].status_name, "PARTIAL_RECORDED", 16);
			break;
		case E_XEVENT_STAT_REMIND:
            strncpy((char *)events_statuses[status_idx].status_name, "REMIND", 6);
 			break;
		case E_XEVENT_STAT_REMINDED:
            strncpy((char *)events_statuses[status_idx].status_name, "REMINDED", 8);
 			break;
		case E_XEVENT_STAT_REMINDER_SHOWN:
            strncpy((char *)events_statuses[status_idx].status_name, "REMINDER_SHOWN", 14);
 			break;
		case E_XEVENT_STAT_LIVE:
            strncpy((char *)events_statuses[status_idx].status_name, "LIVE", 4);
 			break;
        default:
            strncpy((char *)events_statuses[status_idx].status_name, "ILLEGAL", 7);
			break;
		}
    }


	stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
	                      E_XDAT_TEST_XCATALOG_EVENTS_STATUS,E_XDAT_LOG_LEVEL_TRACE,
						  " Events_Status  - Test start ");
	if (stat != X_OK)
			error_code = XDAT_LOG_FAILED;

	if (stat == X_OK) {
		stat = CATALOG_GetInternalHandle (&catalog_handle);
		if (stat != X_OK)
			error_code = GET_INTERNAL_HANDLE_FAILED;
    }

    if (stat == X_OK) {
		stat = XCATALOG_GetNumItems(catalog_handle,&num);
		if (stat != X_OK)
			error_code = GET_NUM_ITEMS_FAILED;
    }

	if (stat == X_OK) {
		XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
						E_XDAT_TEST_XCATALOG_EVENTS_STATUS,
						E_XDAT_LOG_LEVEL_TRACE,
                        " XCATALOG_GetNumItems returned stat = %d, num = %d", stat, num);

		if (stat != X_OK)
			error_code = XDAT_LOG_FAILED;
    }

	for (i=0; (i<num) && (stat == X_OK); i++) {

			if (stat == X_OK) {
				stat =  XCATALOG_GetItem(catalog_handle,
					                    &prog_handle ,
						                i);
				if (stat != X_OK)
					error_code = GET_ITEM_FAILED;
            }

			if (stat == X_OK) {
				stat = XCATALOG_GetPropNumber (catalog_handle,
					                          prog_handle,
						                      E_XCATALOG_PROP_PROGRAM_ID,
							                  (XULONG *)&event_id);
				if (stat != X_OK)
					error_code = GET_PROP_FAILED;
			}

			if (stat == X_OK) {
				stat = XCATALOG_GetPropNumber (catalog_handle,
	                                          prog_handle,
		                                      E_XCATALOG_PROP_EVENT_STATUS,
			                                 (XULONG *)&event_stat);
				if (stat != X_OK)
					error_code = GET_PROP_FAILED;
			}

			if (stat == X_OK) {
				stat = XCATALOG_GetPropNumber (catalog_handle,
						                       prog_handle,
								               E_XCATALOG_PROP_RECORD_REASON,
										       (XULONG *)&event_reason);
				if (stat != X_OK)
					error_code = GET_PROP_FAILED;
			}

			if (stat == X_OK) {
					events_statuses[event_stat].status_num ++; //collect statistic

					stat = XDAT_LOG_Store2(
									E_XDAT_COMPONENT_XCATALOG,
									E_XDAT_TEST_XCATALOG_EVENTS_STATUS,
									E_XDAT_LOG_LEVEL_TRACE,
									" Events_Status  - Event %-3d status - %16s  reason - %ld",
									event_id,
									events_statuses[event_stat].status_name,
									event_reason);

					if (stat != X_OK)
						error_code = XDAT_LOG_FAILED;
            }
		}

	if (stat == X_OK) {
		stat = XDAT_LOG_Store2(
                       E_XDAT_COMPONENT_XCATALOG,
                       E_XDAT_TEST_XCATALOG_EVENTS_STATUS,
                       E_XDAT_LOG_LEVEL_TRACE,
                       " Events_Status  - %-4d events were found in catalog", num);

		if (stat != X_OK)
			error_code = XDAT_LOG_FAILED;
    }

	for (status_idx = 0; (status_idx < E_XEVENT_STAT_LAST) && (stat == X_OK); status_idx++) {
			if (events_statuses[status_idx].status_num != 0) {

				if (stat == X_OK) {
					stat = XDAT_LOG_Store2(
										E_XDAT_COMPONENT_XCATALOG,
										E_XDAT_TEST_XCATALOG_EVENTS_STATUS,
										E_XDAT_LOG_LEVEL_TRACE,
										" Events_Status  - %-4d events %s",
										events_statuses[status_idx].status_num,
										events_statuses[status_idx].status_name);
					if (stat != X_OK)
						error_code = XDAT_LOG_FAILED;
				}
            }
		}
	
	if (stat == X_OK) {
	   stat = XDAT_LOG_Store2(
                     E_XDAT_COMPONENT_XCATALOG,
                     E_XDAT_TEST_XCATALOG_EVENTS_STATUS,
                     E_XDAT_LOG_LEVEL_TRACE,
                     " Events_Status  - Test ends ");
		if (stat != X_OK)
			error_code = XDAT_LOG_FAILED;
    }

	if (stat == X_OK) {
		stat = XDAT_LOG_SetTestResult (
			E_XDAT_TEST_XCATALOG_EVENTS_STATUS,
			XDAT_STATUS_PASS,
			(XULONG)error_code);
	} else {
		stat = XDAT_LOG_SetTestResult (
			E_XDAT_TEST_XCATALOG_EVENTS_STATUS,
			XDAT_STATUS_FAIL,
			(XULONG)error_code);
   }
	
	return  (stat);
}

PUBFUNC XSTATUS XCATALOG_LegalProgramID(_out_ XDAT_STATUS * xdat_stat, _out_ XULONG *data)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_LegalProgramID)

	XSTATUS             stat = X_OK;
	ERROR_CODE			error_code = NO_ERR;
	XCATHANDLE          catalog_handle;
	XPROGHANDLE		    prog_handle;
	XULONG				event_id;
	XUCHAR              event_name[MW_MAX_EVENT_NAME+1];
	XULONG              num = 0;
	XULONG              i;
	XULONG              counter = 0;
	
	if (stat == X_OK) {
	stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
	                      E_XDAT_TEST_XCATALOG_LEGAL_VALUES,
						  E_XDAT_LOG_LEVEL_TRACE,
						  " LegalProgramID  - Test start ");
	if (stat != X_OK)
			error_code = XDAT_LOG_FAILED;
	}

	if (stat == X_OK) {
		stat = CATALOG_GetInternalHandle (&catalog_handle);
		if (stat != X_OK)
			error_code = GET_INTERNAL_HANDLE_FAILED;
    }

    if (stat == X_OK) {
		stat = XCATALOG_GetNumItems(catalog_handle,&num );
		if (stat != X_OK)
			error_code = GET_NUM_ITEMS_FAILED;
    }

	if (stat == X_OK) {
		stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
							   E_XDAT_TEST_XCATALOG_LEGAL_VALUES,
							   E_XDAT_LOG_LEVEL_TRACE,
                               " XCATALOG_GetNumItems returned stat = %d, num = %d", stat, num);
	if (stat != X_OK)
			error_code = XDAT_LOG_FAILED;
    }
	
	for (i=0; (i<num) && (stat == X_OK); i++) {

		if (stat == X_OK) {
			stat =  XCATALOG_GetItem(catalog_handle, &prog_handle, i);
			
		if (stat != X_OK)
				error_code = GET_ITEM_FAILED;
        }

		if (stat == X_OK) {
			stat = XCATALOG_GetPropNumber (catalog_handle,
					                       prog_handle,
						                   E_XCATALOG_PROP_PROGRAM_ID,
							               (XULONG *)&event_id);
			if (stat != X_OK)
				error_code = GET_PROP_FAILED;
		}
			
		/* check if E_XCATALOG_PROP_PROGRAM_ID is legal */
		if ((stat == X_OK) && (event_id == XPROGHANDLE_ILLEGAL)) {
			stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
								   E_XDAT_TEST_XCATALOG_LEGAL_VALUES,
								   E_XDAT_LOG_LEVEL_TRACE,
								   "Prog ID of proghandle %d is illegal", prog_handle);
			if (stat != X_OK)
				error_code = XDAT_LOG_FAILED;
				
			/* For debugging purposes, get event name if Prog ID is illegal & print */
			if (stat == X_OK) {
				stat = XCATALOG_GetPropString (catalog_handle,
											   prog_handle,
						                       E_XCATALOG_PROP_EVENT_NAME,
							                   (XUCHAR *)&event_name);
				if (stat != X_OK)
					error_code = GET_PROP_FAILED;
			}
				
			if (stat == X_OK) {
				stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
									   E_XDAT_TEST_XCATALOG_LEGAL_VALUES,
									   E_XDAT_LOG_LEVEL_TRACE,
									   "Prog handle = %d, Event name = %s", prog_handle, event_name);
				if (stat != X_OK)
					error_code = XDAT_LOG_FAILED;
			}
			
			/* increment counter */
			counter++;
		} 
	} /* for loop */
	
	/*  Print number of programs with illegal ID */
	
	if (stat == X_OK) {
		if (counter > 0) {
			stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
								   E_XDAT_TEST_XCATALOG_LEGAL_VALUES,
							       E_XDAT_LOG_LEVEL_TRACE,
							       "Num of programs with illegal Prog ID = %d ", counter);
		} 
		else {
			stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
								   E_XDAT_TEST_XCATALOG_LEGAL_VALUES,
								   E_XDAT_LOG_LEVEL_TRACE,
								   "No programs with illegal Prog ID found ");
	   }			
	   if (stat != X_OK)
		   error_code = XDAT_LOG_FAILED;
	}
	
	
	if (stat == X_OK) {
		stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
	                           E_XDAT_TEST_XCATALOG_LEGAL_VALUES,
						       E_XDAT_LOG_LEVEL_TRACE,
						      " LegalProgramID  - Test ends ");
		
		if (stat != X_OK)
			error_code = XDAT_LOG_FAILED;
	}
	
	/* Set test results */
	if (stat == X_OK) {
		stat = XDAT_LOG_SetTestResult (E_XDAT_TEST_XCATALOG_LEGAL_VALUES,
									   XDAT_STATUS_PASS,
									  (XULONG)error_code);
		*xdat_stat = XDAT_STATUS_PASS;
	} else {
		stat = XDAT_LOG_SetTestResult (E_XDAT_TEST_XCATALOG_LEGAL_VALUES,
									   XDAT_STATUS_FAIL,
			                           (XULONG)error_code);
		*xdat_stat = XDAT_STATUS_FAIL;
									   
   }
   
   return  (stat);
}

PUBFUNC XSTATUS XCATALOG_DuplicateEntryCheck(_out_ XDAT_STATUS * xdat_stat, _out_ XULONG *data)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_DuplicateEntryCheck)

    XSTATUS             stat = X_OK;		//function status
    XCATHANDLE          catalog_handle;
    XPROGHANDLE			prog_handle1, prog_handle2;
	XTIME				start_time1=XTIME_NULL, start_time2=XTIME_NULL;
    XULONG              num = 0;
	XULONG              i,j;
	ERROR_CODE			error_code = NO_ERR;
	XLOCATOR_EVENT 		event_locator1, event_locator2;
	XBOOL				is_event_locator_initialized_1 = XFALSE, is_event_locator_initialized_2 = XFALSE;
	XBOOL 				is_ip_prog_locator_initialized_1 = XFALSE, is_ip_prog_locator_initialized_2 = XFALSE;
	XBOOL				is_event_locator_same = XFALSE, is_IP_program_locator_same = XFALSE;
	XULONG				counter = 0;
	XDATA				xdata_ip_vod_loc1, xdata_ip_vod_loc2;
	XLOCATOR_IP_PROGRAM ip_vod_loc1, ip_vod_loc2;
	


	if (stat == X_OK) {
	stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
	                      E_XDAT_TEST_XCATALOG_DUPLICATE_CHECK ,
						  E_XDAT_LOG_LEVEL_TRACE,
						  " DuplicateEntryCheck - Test start ");
	if (stat != X_OK)
			error_code = XDAT_LOG_FAILED;
	}

	if (stat == X_OK) {
		stat = CATALOG_GetInternalHandle (&catalog_handle);
		if (stat != X_OK)
			error_code = GET_INTERNAL_HANDLE_FAILED;
    }

    if (stat == X_OK) {
		stat = XCATALOG_GetNumItems(catalog_handle, &num);
		if (stat != X_OK)
			error_code = GET_NUM_ITEMS_FAILED;
    }

	if (stat == X_OK) {
		stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
							   E_XDAT_TEST_XCATALOG_DUPLICATE_CHECK,
							   E_XDAT_LOG_LEVEL_TRACE,
                               " XCATALOG_GetNumItems returned stat = %d, num = %d", stat, num);
	if (stat != X_OK)
			error_code = XDAT_LOG_FAILED;
    }

	for (i=0; (i<num) && (stat==X_OK); i++) {
		for (j=i+1; j<num; j++) {
			
			/* Get items */
			if (stat == X_OK) {
				stat =  XCATALOG_GetItem(catalog_handle,
					                    &prog_handle1 ,
						                i);
				if (stat != X_OK)
					error_code = GET_ITEM_FAILED;
            }
			
			if (stat == X_OK) {
				stat =  XCATALOG_GetItem(catalog_handle,
					                    &prog_handle2 ,
						                j);
				if (stat != X_OK)
					error_code = GET_ITEM_FAILED;
            }
			
			/* There are 2 types of events : DSAT or IPVOD. If there are additional types - need to add */
			
			/** DSAT events **/
			
			if (stat == X_OK) {
				stat = XCATALOG_IsPropInitialized(catalog_handle,
										   prog_handle1,
										   E_XCATALOG_PROP_LOCATOR_EVENT,
										   &is_event_locator_initialized_1);
				if (stat != X_OK)
					error_code = IS_PROP_INITIALIZED_FAILED;
			}
			
			if ((stat == X_OK) && (is_event_locator_initialized_1 == XTRUE)) {
				XCATALOG_IsPropInitialized(catalog_handle,
										   prog_handle2,
										   E_XCATALOG_PROP_LOCATOR_EVENT,
										   &is_event_locator_initialized_2);
				if (stat != X_OK)
					error_code = IS_PROP_INITIALIZED_FAILED;
			}
			
			if ((stat == X_OK) && (is_event_locator_initialized_1 == XTRUE) && (is_event_locator_initialized_2 ==XTRUE)) {
				
				stat = CATALOG_GetEventRef(catalog_handle,
										   prog_handle1, 
										   &event_locator1);
				if (stat != X_OK)
					error_code = GET_PROP_FAILED;
			
				if (stat == X_OK) {
					stat = CATALOG_GetEventRef(catalog_handle,
											   prog_handle1, 
											   &event_locator2);
					if (stat != X_OK)
						error_code = GET_PROP_FAILED;
				}
				
				/* Compare event locator of the 2 entries */
				if (stat == X_OK) {
					stat = XMW_LOCATOR_EVENT_IsSame (&event_locator1, &event_locator2, &is_event_locator_same);
					if (stat != X_OK)
						error_code = COMPARE_LOCATOR_FAILED;
				}
						
				/* If event locators are identical, compare start time*/				
				if ((stat == X_OK) && (is_event_locator_same == XTRUE)) {
					stat = XCATALOG_GetPropNumber (catalog_handle,
												   prog_handle1,
						                           E_XCATALOG_PROP_START_TIME,
												   (XULONG *)&start_time1.time);
					if (stat != X_OK)
						error_code = GET_PROP_FAILED;
								
					if (stat == X_OK) {
						stat = XCATALOG_GetPropNumber (catalog_handle,
					                                   prog_handle2,
						                               E_XCATALOG_PROP_START_TIME,
							                           (XULONG *)&start_time2.time);
						if (stat != X_OK)
							error_code = GET_PROP_FAILED;
					}
				
					/* If start times of the two events are identical - double entry */
					if ((stat == X_OK) && (start_time1.time == start_time2.time)) {
						stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
										 E_XDAT_TEST_XCATALOG_DUPLICATE_CHECK,
										 E_XDAT_LOG_LEVEL_TRACE,
										 "Found double (DSAT) entry: 1st entry: %d, 2nd entry: %d", prog_handle1, prog_handle2);
						if (stat != X_OK)
							error_code = XDAT_LOG_FAILED;
					
						/* increment counter */
						counter++;
					
						/* Display first event*/
						if (stat == X_OK) {
							stat = CATALOG_DEBUG_DISPLAY_PROG(catalog_handle, prog_handle1);
							if (stat != X_OK) 
							error_code = DISPLAY_PROP_FAILED;
						}
				
						/* Display second event*/
				
						if (stat == X_OK) {
							stat = CATALOG_DEBUG_DISPLAY_PROG(catalog_handle, prog_handle2);
							if (stat != X_OK) 
								error_code = DISPLAY_PROP_FAILED;
						}
					} /* end if (start_time1.time == start_time2.time) statement */
				} /* end if (is_event_locator_same==XTRUE) statement */
			} /* end if event locators are initialized */
			
			/** IP program events **/
			
			if (stat == X_OK) {
				XCATALOG_IsPropInitialized(catalog_handle,
										   prog_handle1,
										   E_XCATALOG_PROP_LOCATOR_IP_PROGRAM,
										   &is_ip_prog_locator_initialized_1);
				if (stat != X_OK)
					error_code = IS_PROP_INITIALIZED_FAILED;
			}
			
			if ((stat == X_OK) && (is_ip_prog_locator_initialized_1 == XTRUE)) {
				XCATALOG_IsPropInitialized(catalog_handle,
										   prog_handle2,
										   E_XCATALOG_PROP_LOCATOR_IP_PROGRAM,
										   &is_ip_prog_locator_initialized_2);
				if (stat != X_OK)
					error_code = IS_PROP_INITIALIZED_FAILED;
			}
			
			/* Assert if both event locator & IP program locator are initialized , per event*/
			XDEBUG_ASSERT(!((is_event_locator_initialized_1 == XTRUE) && (is_ip_prog_locator_initialized_1 == XTRUE)));
			XDEBUG_ASSERT(!((is_event_locator_initialized_2 == XTRUE) && (is_ip_prog_locator_initialized_2 == XTRUE)));
			
			if ((stat == X_OK) && (is_ip_prog_locator_initialized_1 == XTRUE) && (is_ip_prog_locator_initialized_2 == XTRUE)) {
				
				xdata_ip_vod_loc1.data = (XUCHAR*)&ip_vod_loc1;
				xdata_ip_vod_loc1.length = sizeof(ip_vod_loc1);
				
				stat = XCATALOG_GetPropData(catalog_handle,
											prog_handle1,
											E_XCATALOG_PROP_LOCATOR_IP_PROGRAM,
											&xdata_ip_vod_loc1);
				if (stat != X_OK)
						error_code = GET_PROP_FAILED;
				
				if (stat == X_OK) {
				
					xdata_ip_vod_loc2.data = (XUCHAR*)&ip_vod_loc2;
					xdata_ip_vod_loc2.length = sizeof(ip_vod_loc2);
					
					stat = XCATALOG_GetPropData(catalog_handle,
												prog_handle2,
												E_XCATALOG_PROP_LOCATOR_IP_PROGRAM,
												&xdata_ip_vod_loc2);
					if (stat != X_OK)
						error_code = GET_PROP_FAILED;
				}
				
				/* Compare IP program locators*/
				if (stat == X_OK) {
					stat = XMW_LOCATOR_IP_PROGRAM_IsSame (&ip_vod_loc1, 
														  &ip_vod_loc2, 
												          &is_IP_program_locator_same);
					if (stat != X_OK)
						error_code = COMPARE_LOCATOR_FAILED;
				}
				if ((stat == X_OK) && (is_IP_program_locator_same == XTRUE)) {	
					stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
										 E_XDAT_TEST_XCATALOG_DUPLICATE_CHECK,
										 E_XDAT_LOG_LEVEL_TRACE,
										 " Found double (IP Program) entry: 1st entry: %d, 2nd entry: %d", prog_handle1, prog_handle2);
					if (stat != X_OK)
							error_code = XDAT_LOG_FAILED;
					
					/* increment counter */
					counter++;
					
					/*TODO - display IP program entries*/
				}
			} /* end if IP locators are initialized */
		} /* end for j loop */
	} /* end for i loop */
	
	if (stat == X_OK) {
		if (counter > 0) {
			stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
								   E_XDAT_TEST_XCATALOG_DUPLICATE_CHECK,
							       E_XDAT_LOG_LEVEL_TRACE,
							       " Num of duplicated entries = %d ", counter);
		} 
		else {
			stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
								   E_XDAT_TEST_XCATALOG_DUPLICATE_CHECK,
								   E_XDAT_LOG_LEVEL_TRACE,
								   " No duplicated entries have been detected");
	   }			
	   if (stat != X_OK)
		   error_code = XDAT_LOG_FAILED;
	}
		
	if (stat == X_OK) {
		stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
	                      E_XDAT_TEST_XCATALOG_DUPLICATE_CHECK ,
						  E_XDAT_LOG_LEVEL_TRACE,
						  " DuplicateEntryCheck  - Test ends ");
		if (stat != X_OK)
			error_code = XDAT_LOG_FAILED;
	}
	
	/* Set test results */
	if (stat == X_OK) {
		stat = XDAT_LOG_SetTestResult (E_XDAT_TEST_XCATALOG_DUPLICATE_CHECK,
									   XDAT_STATUS_PASS,
									   (XULONG)error_code);
		*xdat_stat = XDAT_STATUS_PASS;
	} else {
		stat = XDAT_LOG_SetTestResult (E_XDAT_TEST_XCATALOG_DUPLICATE_CHECK,
									   XDAT_STATUS_FAIL,
			                           (XULONG)error_code);
		*xdat_stat = XDAT_STATUS_FAIL;
									   
   }
   
   return  (stat);
}

PUBFUNC XSTATUS XCATALOG_ConsistentValues(_out_ XDAT_STATUS * xdat_stat, _out_ XULONG *data)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_ConsistentValues)

	XSTATUS             		stat = X_OK;
	ERROR_CODE					error_code = NO_ERR;
	XCATHANDLE          		catalog_handle;
	XPROGHANDLE					prog_handle;
	XBOOL						prop_strategy_record = XFALSE, prop_strategy_reminder=XFALSE; 
	XBOOL						is_temp = XFALSE;
	XEVENT_STATUS				event_status = E_XEVENT_STAT_ILLEGAL;
	XULONG              		num = 0;
	XULONG              		i;
			
	if (stat == X_OK) {
		stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
	                           E_XDAT_TEST_XCATALOG_CONSISTENT_VALUES ,
						       E_XDAT_LOG_LEVEL_TRACE,
						       " ConsistentValues  - Test start ");
	if (stat != X_OK)
			error_code = XDAT_LOG_FAILED;
	}

	if (stat == X_OK) {
		stat = CATALOG_GetInternalHandle (&catalog_handle);
		if (stat != X_OK)
			error_code = GET_INTERNAL_HANDLE_FAILED;
    }

    if (stat == X_OK) {
		stat = XCATALOG_GetNumItems(catalog_handle,&num );
		if (stat != X_OK)
			error_code = GET_NUM_ITEMS_FAILED;
    }

	if (stat == X_OK) {
		stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
							   E_XDAT_TEST_XCATALOG_CONSISTENT_VALUES,
							   E_XDAT_LOG_LEVEL_TRACE,
                               " XCATALOG_GetNumItems returned stat = %d, num = %d", stat, num);
							   
		if (stat != X_OK)
			error_code = XDAT_LOG_FAILED;
    }
	
	
	for (i=0; (i<num) && (stat == X_OK); i++) {
			
			if (stat == X_OK) {
				stat =  XCATALOG_GetItem(catalog_handle,
					                    &prog_handle ,
						                i);
				if (stat != X_OK)
					error_code = GET_ITEM_FAILED;
            }
			
			/* Strategy record */
			if (stat == X_OK) {
				stat = XCATALOG_GetPropBool (catalog_handle,
					                          prog_handle,
						                      E_XCATALOG_PROP_STRATEGY_RECORD,
							                  &prop_strategy_record);
				if (stat != X_OK)
					error_code = GET_PROP_FAILED;
			}
			
			/* Strategy reminder */
			if (stat == X_OK) {
				stat = XCATALOG_GetPropBool (catalog_handle,
					                          prog_handle,
						                      E_XCATALOG_PROP_STRATEGY_REMIND,
							                  &prop_strategy_reminder);
				if (stat != X_OK)
					error_code = GET_PROP_FAILED;
			}
			
			/* Check whether both strategy reminder and strategy record are true  = CONFLICT */
			if ((stat == X_OK) && (prop_strategy_reminder == XTRUE) && (prop_strategy_record == XTRUE)) {
				
				stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
	                           E_XDAT_TEST_XCATALOG_CONSISTENT_VALUES,
						       E_XDAT_LOG_LEVEL_TRACE,
						      "Conflict: Strategy reminder and strategy record in entry: %d", prog_handle);
				if (stat != X_OK)
					error_code = XDAT_LOG_FAILED;
				
				/* If there is a conflict of this type, no need to continue checking other conflicts */
				continue;
			}
			
			/* Check whether strategy reminder & event status is not one of the reminder options = CONFLICT */
			if (stat == X_OK) {
				stat = XCATALOG_GetPropNumber (catalog_handle,
					                          prog_handle,
						                      E_XCATALOG_PROP_EVENT_STATUS ,
							                  (XULONG *)&event_status);
				if (stat != X_OK)
					error_code = GET_PROP_FAILED;
			}
			
			/* Check whether strategy remind & event status is not one of the record options = CONFLICT */
			if ((stat == X_OK) && (prop_strategy_reminder == XTRUE) && 
				(event_status != E_XEVENT_STAT_REMIND) && 
				(event_status != E_XEVENT_STAT_REMINDED)) {
				
				stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
	                           E_XDAT_TEST_XCATALOG_CONSISTENT_VALUES,
						       E_XDAT_LOG_LEVEL_TRACE,
						      "Conflict: Strategy is reminder but event status is not, in entry: %d, event_status = %d", prog_handle, event_status);
				if (stat != X_OK)
					error_code = XDAT_LOG_FAILED;
			}
			
			/* Check whether strategy record & event status is not one of the record options = CONFLICT */
			if ((stat == X_OK) && (prop_strategy_record == XTRUE) && 
			   (event_status != E_XEVENT_STAT_RECORD) &&
				(event_status != E_XEVENT_STAT_RECORDING) &&
				(event_status != E_XEVENT_STAT_PARTIAL_RECORDING) &&
				(event_status != E_XEVENT_STAT_FAILED_RECORDING) &&
				(event_status != E_XEVENT_STAT_RECORDED) &&
				(event_status != E_XEVENT_STAT_PARTIAL_RECORDED)) {
				
				stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
									   E_XDAT_TEST_XCATALOG_CONSISTENT_VALUES,
						               E_XDAT_LOG_LEVEL_TRACE,
						               "Conflict: Strategy is record but event status is not, in entry: %d, event_status = %d", prog_handle, event_status);
				if (stat != X_OK)
					error_code = XDAT_LOG_FAILED;
					
				/* If there is a conflict of this type, no need to continue checking other conflicts */
				continue;
			}
			
			/* Check whether event is temporary & event status is not one of the record options = CONFLICT */
			if (stat == X_OK) {
				stat = XCATALOG_GetPropBool (catalog_handle,
					                         prog_handle,
						                     E_XCATALOG_PROP_TEMP,
							                 &is_temp);
				if (stat != X_OK)
					error_code = GET_PROP_FAILED;
			}
			
			if ((stat == X_OK) && 
				(prop_strategy_record == XTRUE) &&
				(is_temp == XTRUE) && 
				(event_status != E_XEVENT_STAT_RECORDING) &&
				(event_status != E_XEVENT_STAT_PARTIAL_RECORDING) &&
				(event_status != E_XEVENT_STAT_FAILED_RECORDING) &&
				(event_status != E_XEVENT_STAT_RECORDED) &&
				(event_status != E_XEVENT_STAT_PARTIAL_RECORDED)) {
				
				stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
									   E_XDAT_TEST_XCATALOG_CONSISTENT_VALUES,
						               E_XDAT_LOG_LEVEL_TRACE,
						               "Conflict: Event is TEMP, strategy=RECORD,  but event status is not one of the RECORDs in entry: %d, event_status = %d", prog_handle, event_status);
				if (stat != X_OK)
					error_code = XDAT_LOG_FAILED;
			}
		}
		
	
		if (stat == X_OK) {
			stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XCATALOG,
	                           E_XDAT_TEST_XCATALOG_CONSISTENT_VALUES,
						       E_XDAT_LOG_LEVEL_TRACE,
						      " ConsistentValues  - Test ends ");
		
			if (stat != X_OK)
				error_code = XDAT_LOG_FAILED;
		}
	
		/* Set test results */
		if (stat == X_OK) {
			stat = XDAT_LOG_SetTestResult (E_XDAT_TEST_XCATALOG_CONSISTENT_VALUES,
										   XDAT_STATUS_PASS,
									      (XULONG)error_code);
			*xdat_stat = XDAT_STATUS_PASS;
		} else {
			stat = XDAT_LOG_SetTestResult (E_XDAT_TEST_XCATALOG_CONSISTENT_VALUES,
									       XDAT_STATUS_FAIL,
			                              (XULONG)error_code);
			*xdat_stat = XDAT_STATUS_FAIL;
									   
		}
	
		return  (stat);
}

/*PUBFUNC XSTATUS XCATALOG_CorrespondingEntry(_out_ XDAT_STATUS * xdat_stat, _out_ XULONG *data)
{
	return  (stat);
}*/






	






















































