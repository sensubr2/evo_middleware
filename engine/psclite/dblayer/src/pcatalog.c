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
*  Project Name        :  PSCLITE                                           *
*  Task/Module Name    :  Booking module for Zapper Box                *
*  File Name           :  Pcatalog.c                                            *
*  Author              :  Rajesh Jain                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This Module provides the XTV Booking functionality for zapper boxes.      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. ClearCase for Modification History)                     *
*  -------------------------------------------------------                    *
*  $Revision:   1.30.1.15  $$Author:   rajeshJ  $$Date:   May 25 2009 14:26:02  $ *
*                                                                             *
******************************************************************************/

#include <string.h>

/* Core includes */
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xt_t048.h"
#include "xtvtypes.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apinvram.h"
#include "apimodem.h"
#include "apievent.h"
#include "apirtc.h"
#include "apicaprv.h"

/* App Engine specific headers */
#include "memcfg.h"

/*PSC Lite specific headers*/
#include "psclite_nvram.h"
#include "pcatalog.h"
#include "pscadapterinterface.h"
#include "p37_ctlg.h"
#include "p37_setup.h"
#include "p37_client.h"
#ifdef FEATURE_LIVE_DB_SUPPORT
#include "psiapi.h"
#endif
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
#include "ucos.h"
#endif
#include "debuglog.h"


/****************FILTER MASK***************************/
/*
	These defines are for masking.It means these are used to find out whether a entry in a
	main catalog belongs to a view or not.

	In future, when new mask will be added; those will be added in multipal of 2.

*/

#define CATALOG_FILTER_MASK_ILLIGAL (-1)
#define CATALOG_FILTER_UNCOMMIT_MASK (0x1)
#define CATALOG_FILTER_COMMIT_MASK (0x2)
#define CATALOG_FILTER_ALL_MASK		(0x0)

/****************FILTER MASK***************************/


#define XSORT_TYPE_ILLEGAL (-1)
#define XTV_PRIORITY (5)
#define MAX_SYNOPSIS_SIZE	(255)

#define CA_SERV_DATA_LENGTH                     (8)
#define IPPV_RECORD_HANDLE_DESCRIPTOR_LENGTH    (6)
#define IPPV_RECORD_HANDLE_DESCRIPTOR_TAG       (0x21)

#define FIRST_NVRAM_PPV_SLOT              (EPGE_NV_NUM_ALLOWED_BOOKINGS - EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)

typedef void* CATALOG_VIEW_P;

typedef struct
_PROGRAM_HANDLE
{
	BYTE  attributes; /*filter type for an entry */
	UBYTE nvram_slot;/* nvram slot*/
	ULONG  ProgramRef; /*its a uniquie entry in a catalog.(XPROGRAM_ID of xtv)*/
}PROGRAM_HANDLE;


/* Fuctions attached with catalog views for finding the first,next,previous,elementAt, and clearing the view */
typedef USHORT (*fpFindFirst)(CATALOG_VIEW_P CV);
typedef USHORT (*fpFindNext)(CATALOG_VIEW_P CV);
typedef USHORT (*fpFindPrev)(CATALOG_VIEW_P CV);
typedef USHORT (*fpFindElementAt)(CATALOG_VIEW_P CV, USHORT catalogindex);
typedef USHORT (*fpClear)(CATALOG_VIEW_P CV);



typedef struct
_CATALOG_VIEW_ITERATOR
{
	USHORT *nevigationAssistant; /*This is for the future use.If when the sorting type is of type say alphabatically or any other.
									As of now for zapper projects we need start time (so its not needed).It will point to an array that will hold indexes.
									We need to write algorithum to sort it and save it in the list.It can be different for different views*/
	USHORT currentIndex;		/* It is for current index where view is pointing */
	fpFindFirst FindFirst;		/* find first in the list */
	fpFindNext FindNext;		/* find Next in the list */
	fpFindPrev FindPrev;		/* find previous in the list */
	fpFindElementAt FindElementAt;/* find "element at" in list */
	fpClear Clear;				  /* clear the list */
}CATALOG_VIEW_ITERATOR;

typedef struct
_CATALOG_VIEW
{
	XCATHANDLE catalog_handle;	/*  Catalog Handle */
	BYTE filterMask;	/* what is the filter type of that catalog view..it can be something like Commited items,uncommited items. */
	SHORT sortType;		/* sorting type..start time,reverse start time,alphabetically */
	USHORT size;		/* size of the catalog view */
	CATALOG_VIEW_ITERATOR iterator; /* it defines iterator expained above.*/
}CATALOG_VIEW;


typedef struct
_CATALOG
{
	PROGRAM_HANDLE progHandle[EPGE_NV_NUM_ALLOWED_BOOKINGS];   /*  It is a program Handle.Its equal to Nvram slot number */
	SHORT sortType;	/*sort type of main catalog..it can be start time,reverse start time,alphabetically etc.*/
	USHORT numOfCataEntries;	/*total number of enteries in catalog */
	USHORT numOfCommitedItems;	/* commited in catalog */
	BOOLEAN isUpDated;			/*its being used at a bootup time when main catalog being created for the first time.the significance of this to know whether catalog has been created*/
	BOOLEAN isCleaned;			/*its to know whether all expired items has been cleaned from catalog or not*/
}CATALOG;

/*NEXT_EXPIRING_EVENT keeps information about next event needs to be deleted.*/
typedef struct
_NEXT_EXPIRING_EVENT
{
	NDS_TIME eventEndTime;	/*finding the experied time of event.*/
	USHORT expiringProgHandle;/* program handle(nvram slot) of expiring event */
	BOOLEAN isPPV;			/* is event PPV then delete it from catalog but dont delete it from NVRAM as that will be used in PPV historty. */
}NEXT_EXPIRING_EVENT;

typedef enum
{
		BOOKED_PROGRAM_REMINDER_NOT_SENT			= 0,
		BOOKED_PROGRAM_REMINDER_SENT				= 2,
		BOOKED_PROGRAM_REMINDER_ACCEPTED			= 3,
		BOOKED_ILLEGAL_BOOKING_STATUS				= 0xFFFE
}BOOKED_PROGRAM_REMINDER_STATUS;


typedef enum
_REMIND_OPTION
{
	REMIND,     /* Show alert banner and wait for user action, remains in the same service on timeout */
	AUTO_TUNE  /* Auto tune to the service to view the booked event */
} REMIND_OPTION;

/*SLOT_STATUS signifies the type of data present at a specified NVRAM Slot*/
typedef enum
_SLOT_STATUS
{
	SLOT_STATUS_INVALID					= 0,		/*NVRAM Slot contains invalid data */
	SLOT_STATUS_COMMITTED_EVENT			= 1,		/*NVRAM Slot contains a commited Event Booking */
	SLOT_STATUS_NON_COMMITTED_EVENT	= 2  	/*NVRAM Slot contains a non commited Event Booking*/
} SLOT_STATUS;

/*BOOKING_TYPE_LEGACY_VOD is defined for identifying VOD bookings done with legacy code.
Please see the enumeration XTV_BOOKING_TYPE in xtvsim.h for more details*/
typedef enum
_PSC_BOOKING_TYPE
{
	BOOKING_TYPE_LEGACY_VOD                    = 0,
	BOOKING_TYPE_SCHEDULE_RECORD            = 1,
	BOOKING_TYPE_MANUAL_RECORD           	= 2,
	BOOKING_TYPE_SCHEDULE_REMIND            = 3,
	BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND  = 4,
	BOOKING_TYPE_LIVE                       = 5,
	BOOKING_TYPE_SERIES                     = 6,
	BOOKING_TYPE_XPUSH                      = 7,
	BOOKING_TYPE_CONTENT_DOWNLOAD			= 8,
	BOOK_FOR_HISTORY            = 9,
	BOOKING_TYPE_REMOTE_BOOK_RECORD            = 10,
	BOOKING_TYPE_VOD			= 11,
	BOOKING_TYPE_REMOTE_BOOK_REMIND         = 12,
	BOOKING_TYPE_UNKNOWN	= 0xFFFF
} PSC_BOOKING_TYPE;

/*Its for catalog view.it can be maximum Six */
static CATALOG_VIEW f_catalogview[CATALOG_MAX_ID];

/* its a main catalog catalog view access main catalog for its values. */
static CATALOG f_main_catalog = {{{0}},0,0,0,XFALSE,XFALSE};

/******************************************All callback functions needed for accessing NVRAM*****************/

static PSC_NvramReadService f_nvramGetData = NULL;

static PSC_NvramWriteService f_nvramPutData = NULL;

/**********************************************For getting the pseudochannel from service locator*****************/

static PSC_SrvcNameFrmPsChNo f_getServiceNameFromPseudoChannel = NULL;

static PSC_SrvcTypeFrmSrvcRef f_getServTypeFromServRef = NULL;

static PSC_GetPriceString f_getPriceString = NULL;

/*
	To enhance performance, caching is being used as same event will be used during booking,canceling etc.(application is single single threaded).
*/

static NVRAM_BOOKED_PROGRAM f_out_bookprog_cache = {0,0,{0},{0},0,{0},0,0,0,0,0,0,0,0,0,XPROGHANDLE_ILLEGAL,0};

/*
	This is for getting the next reminder to be notified  to EPG.
*/

static NVRAM_BOOKED_PROGRAM f_next_remind_event = {0,0,{0},{0},0,{0},0,0,0,0,0,0,0,0,0,XPROGHANDLE_ILLEGAL,0};

/*
Find out next expiry event

*/
static NEXT_EXPIRING_EVENT f_nextExpiringEvent = {{0},XPROGHANDLE_ILLEGAL,XFALSE};


/*its being used to calculate XPROGRAM_ID*/
static ULONG f_xtvProgrID = 0;

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
/*semaphore guard implementation variables*/

#define ILLEGAL_THREAD_ID 0xFFFF

#define MUTEX_LOCK_TIMEOUT 0

static USHORT f_lock_count = 0;

static OS_EVENT *f_semaphore = NULL;

static USHORT  f_holding_thread = ILLEGAL_THREAD_ID;
#endif

XUCHAR f_catalogName[CATALOG_MAX_ID][20] = {"GENERAL",
											"FILTER",
											"HIDDEN",
											"BOOKED PROGRAMS",
											"RCM",
											"PCDB_CATALOG"};


/*****************************************STATIC FUNCTIONS PROTOTYPE**********************************************************/

/*
	Different functions for finding the next,previous items in catalog.
*/
static USHORT StartTimeReverseClear(CATALOG_VIEW_P CV);

static USHORT StartTimeReverseFindElementAt(CATALOG_VIEW_P CV, USHORT item_index);

static USHORT StartTimeReverseFindPrev(CATALOG_VIEW_P CV);

static USHORT StartTimeReverseFindNext(CATALOG_VIEW_P CV);

static USHORT StartTimeReverseFindFirst(CATALOG_VIEW_P CV);

static USHORT StartTimeClear(CATALOG_VIEW_P CV);

static USHORT StartTimeFindElementAt(CATALOG_VIEW_P CV, USHORT item_index);

static USHORT StartTimeFindPrev(CATALOG_VIEW_P CV);

static USHORT StartTimeFindNext(CATALOG_VIEW_P CV);

static USHORT StartTimeFindFirst(CATALOG_VIEW_P CV);
#ifdef FEATURE_LIVE_DB_SUPPORT
static void NotifyPropertyUpdateToClients(_in_ USHORT nvram_slot,
                                _in_ XCATALOG_PROP prop_num);
#endif /*FEATURE_LIVE_DB_SUPPORT*/
/******************************ALL catalog related functions********************************/


/*	It is for creating Main catalog */
static XSTATUS CreateMainCatalog(XSORT_FUNC_TYPE   sort_type);

/* Its a function that access NVRAM and craetes catalog*/
static XSTATUS PopulateCatalogItems(void);

/*This functin cleans expired events during bootup*/
static XSTATUS CleanUpCatalog(void);

static void UpdateCatalogViewSize(USHORT catalogId);

static STATUS GetFreeNvramSlot(UBYTE  *nvram_slot_num);

static void InitializeCatalog(USHORT catalog_id);

static BOOLEAN FindNvramSlotInCatalog( _in_ USHORT catalog_id,_in_ UBYTE nvram_slot );

static USHORT FindIndexInCatalog(_in_ USHORT catalog_id,_in_ XPROGHANDLE nvram_slot);

static void GetCatalogID(_in_ XCATHANDLE Pcat_handle,_out_ USHORT *catalog_id  );

static XSTATUS InitializeBookedProgramDataToDefault(NVRAM_BOOKED_PROGRAM *booked_program);

static XSTATUS ResetBookedProgram(USHORT nvram_slot);

/*Sort By time.*/
static void SortCatalogByStartTime(void);

/******************************ALL catalog related functions********************************/


/* Its a caching function for getting booked program information from programHandle.*/
static XSTATUS GetBookedProgram(NVRAM_BOOKED_PROGRAM* booked_Prog, USHORT	Pprog_handle);


/*************************************Utility Functions******************************/
static STATUS PC_XLocatorEventRead(const XLOCATOR_EVENT *p_xloc_event,XBOOL *p_valid_event_id,DVB_EVENT_REF *p_dvb_event_ref);

static void PSCAddTime(NDS_TIME *date_time, LONG secs);



static void PC_EventRefToDvbEventRef(const MW_EVENT_REF *p_mw_event_ref,DVB_EVENT_REF *p_dvb_event_ref);

static STATUS PC_XLocatorEventMake(XBOOL valid_event_id,const DVB_EVENT_REF *p_dvb_event_ref,XLOCATOR_EVENT *p_xloc_event);

static void PC_DvbEventRefToMwEventRef(const DVB_EVENT_REF *p_dvb_event_ref,MW_EVENT_REF *p_mw_event_ref);

static LONG CalculateTimeDiff(_in_ NDS_TIME ref_time, _in_ NDS_TIME act_time);


/*************************************Utility Functions******************************/
static BYTE getFilterMaskFromFilterType(_in_ XFILTER_FUNC_TYPE filter_type);

static BOOLEAN isSetPropertyStubbed(_in_ XCATALOG_PROP prop_num);

static BOOLEAN isGetPropertyStubbed(_in_ XCATALOG_PROP prop_num);

static BOOLEAN IsValidPurchaseSlot(_in_ UBYTE ppv_slot);

/*Functions related with calculating expired event and next reminding event.*/
static XSTATUS EventExpiryHandler(void);

static XSTATUS ReminderHandler(void);

static void UpdateNextExpiringEvent(void);

static void UpdateNextRemindEvent(void);

static XSTATUS DeleteItem(USHORT nvram_slot);

static SLOT_STATUS GetNvramSlotStatus(USHORT nvram_slot_number);

/*********************************START GLOBAL CALLBACK FUNCTIONS****************************/


XSTATUS PSCLITE_TableUpdateHandler(_in_ ULONG event, _in_ void *payload)
{

	XSTATUS xstatus = XSTATUS_ERROR;


	if(event == EV_NEW_TDT_SUB_TABLE)
	{
		PSC_DEBUG_DBG(("  TableUpdate_Handler f_main_catalog.isCleaned = %d ",f_main_catalog.isCleaned));
		if((!f_main_catalog.isCleaned) && f_main_catalog.isUpDated )
		{
			xstatus= CleanUpCatalog();
			if(xstatus == XSTATUS_OK)
			{
				f_main_catalog.isCleaned = XTRUE;
				UpdateNextRemindEvent();
				UpdateNextExpiringEvent();
			}
		}

    }

    return STATUS_CONTINUE;
}

XSTATUS PSCLITE_RegisterNvramReadServices(PSC_NvramReadService nvramGetFunction)
{

	XSTATUS xstatus = XSTATUS_ERROR;

	if(nvramGetFunction != NULL)
	{
		f_nvramGetData = nvramGetFunction;
		xstatus = XSTATUS_OK;
	}

	return xstatus;
}

XSTATUS PSCLITE_RegisterNvramWriteServices(PSC_NvramWriteService nvramPutFunction)
{

	XSTATUS xstatus = XSTATUS_ERROR;

	if(nvramPutFunction != NULL)
	{
		f_nvramPutData = nvramPutFunction;
		xstatus = XSTATUS_OK;
	}

	return xstatus;
}

XSTATUS PSCLITE_RegisterGetServiceNameFromPseudoChannelNumber(PSC_SrvcNameFrmPsChNo registerFunction)
{

	XSTATUS xstatus = XSTATUS_ERROR;

	if(registerFunction != NULL)
	{
		f_getServiceNameFromPseudoChannel = registerFunction;
		xstatus = XSTATUS_OK;
	}

	return xstatus;
}

XSTATUS PSCLITE_RegisterGetServTypeFromServRef(PSC_SrvcTypeFrmSrvcRef registerFunc)
{
	XSTATUS xstatus = XSTATUS_ERROR;

	if (registerFunc != NULL)
	{
		f_getServTypeFromServRef = registerFunc;
		xstatus = XSTATUS_OK;
#ifdef FEATURE_LIVE_DB_SUPPORT
        PSCLITE_SI_INFO_RegisterServiceTypeClbk(registerFunc);
#endif
	}

	return xstatus;

}

XSTATUS PSCLITE_RegisterGetPriceString(PSC_GetPriceString registerFunction)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    if (registerFunction != NULL)
    {
        f_getPriceString = registerFunction;
        xstatus = XSTATUS_OK;
    }
    return xstatus;
}

/*********************************END GLOBAL CALLBACK FUNCTIONS****************************/




/*******************************************************************************
 *
 *  Function Name : PCATALOG_Open
 *  Description   : Opens a new catalog.
 *
 *  Parameters    :param[out] pCat_handle  The handle for the new catalog.
 			    :param[in] cat_name  The name for the new catalog
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/
XSTATUS PCATALOG_Open( _in_out_ XCATHANDLE *pCat_handle,_in_ const XUCHAR *cat_name)
{
	XSTATUS status = XSTATUS_ERROR;
	UBYTE catalog_index = 0;

	PSC_ENTRY_DBG((" ENTRY PCATALOG_Open "));

	for( catalog_index = 0;catalog_index < CATALOG_MAX_ID;catalog_index++ )
	{
		if(strcmp((const char *)cat_name,(const char *)&f_catalogName[catalog_index]) == 0)
		{
			*pCat_handle = (XCATHANDLE) &f_catalogName[catalog_index];
			InitializeCatalog(catalog_index);
			status = XSTATUS_OK;
			break;
		}
	}

	PSC_EXIT_DBG((" EXITING PCATALOG_Open status = %d ",status));

	return status;
}







/*******************************************************************************
 *
 *  Function Name : PCATALOG_FilterSortType
 *  Description   : Filters the items in XTV Services to create a smaller catalog, and sorts its contents.
 *
 *  Parameters    :param[in] cat_handle    The handle for the catalog.
 			    :param[in] filter_type   The criteria used to filter XTV Services items.  #E_XFILTER_NONE if there is no change to the current filter.
 			    :param[out]sort_type     The criteria to use to sort the catalog items.  #E_XSORT_NONE if there is no change to the current sort.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_FilterSortType(_in_ XCATHANDLE Xcat_handle, _in_ XFILTER_FUNC_TYPE filter_type,_in_ XSORT_FUNC_TYPE   sort_type)
{
	XSTATUS xstatus = XSTATUS_OK;
	USHORT catalog_view_id = PSC_ILLEGAL_CATALOG_ID;

	BYTE filter_mask = CATALOG_FILTER_MASK_ILLIGAL;

	if(Xcat_handle != XCATHANDLE_ILLEGAL)
	{
		PSC_ENTRY_DBG((" ENTERING Pcatalog PCATALOG_FilterSortType "));

		PSC_DEBUG_DBG((" PCATALOG_FilterSortType cat_handle = %d",Xcat_handle));

		GetCatalogID(Xcat_handle,&catalog_view_id);

		PSC_DEBUG_DBG((" PCATALOG_FilterSortType catalog_view_id = %d ",catalog_view_id));

		if(!f_main_catalog.isUpDated)
		{
			xstatus = CreateMainCatalog(sort_type);
			if(xstatus == XSTATUS_OK)
			{
				f_main_catalog.isUpDated = TRUE;
				UpdateNextRemindEvent();
			}
		}

		/*Now set all the Catalog Views */
		/*Need to check the different cases here*/

		/*
			Need to handle a case when user has applied E_XFILTER_NONE followed by some other filter.New filter should be set as the catalog view is created again.Now
			if suppose user again set E_XFILTER_NONE then Psclite should not set this filter as there is already one filter is being set.(its a behaviour of XTV)

			This case need to be handled but it does not have any use case in case of EPGEngine.
		*/


		if((catalog_view_id != PSC_ILLEGAL_CATALOG_ID) && ( xstatus == XSTATUS_OK ))
		{
			filter_mask = getFilterMaskFromFilterType(filter_type);

			/* Updating for the ULive00796854 */
			if (CATALOG_FILTER_MASK_ILLIGAL != filter_mask )
			{
				PSC_DEBUG_DBG((" PCATALOG_FilterSortType filter_mask = %d ",filter_mask));

				if(f_catalogview[catalog_view_id].filterMask != filter_mask)
				{
					f_catalogview[catalog_view_id].filterMask = filter_mask;

					switch(f_catalogview[catalog_view_id].filterMask)
					{
					case CATALOG_FILTER_COMMIT_MASK:
						f_catalogview[catalog_view_id].size = f_main_catalog.numOfCommitedItems;
						break;
					case CATALOG_FILTER_ALL_MASK:
						f_catalogview[catalog_view_id].size = f_main_catalog.numOfCataEntries;
						break;
					case CATALOG_FILTER_UNCOMMIT_MASK:
						f_catalogview[catalog_view_id].size = (f_main_catalog.numOfCataEntries - f_main_catalog.numOfCommitedItems);
						break;
					default:
						/*if filter is not supported then return ERROR*/
						xstatus = XSTATUS_ERROR;
						break;
					}

				}
			}
			else
			{
				xstatus = XSTATUS_ERROR;
			}

			/*set all the values*/

			PSC_DEBUG_DBG((" PCATALOG_FilterSortType sort_type = %d ",sort_type));

			if(f_catalogview[catalog_view_id].sortType != sort_type)
			{
				f_catalogview[catalog_view_id].sortType = sort_type;

				switch(sort_type)
				{
				case E_XSORT_NONE:
				case E_XSORT_TIME:
					f_catalogview[catalog_view_id].iterator.nevigationAssistant = NULL;
					f_catalogview[catalog_view_id].iterator.currentIndex = 0;
					f_catalogview[catalog_view_id].iterator.FindFirst = StartTimeFindFirst;
					f_catalogview[catalog_view_id].iterator.FindNext = StartTimeFindNext;
					f_catalogview[catalog_view_id].iterator.FindPrev = StartTimeFindPrev;
					f_catalogview[catalog_view_id].iterator.FindElementAt = StartTimeFindElementAt;
					f_catalogview[catalog_view_id].iterator.Clear = StartTimeClear;
					break;
				case E_XSORT_TIME_REVERSE:
					f_catalogview[catalog_view_id].iterator.nevigationAssistant = NULL;
					f_catalogview[catalog_view_id].iterator.currentIndex = (f_main_catalog.numOfCataEntries - 1) ;
					f_catalogview[catalog_view_id].iterator.FindFirst = StartTimeReverseFindFirst;
					f_catalogview[catalog_view_id].iterator.FindNext = StartTimeReverseFindNext;
					f_catalogview[catalog_view_id].iterator.FindPrev = StartTimeReverseFindPrev;
					f_catalogview[catalog_view_id].iterator.FindElementAt = StartTimeReverseFindElementAt;
					f_catalogview[catalog_view_id].iterator.Clear = StartTimeReverseClear;
					break;
				default:
					/*if sorting is not supported then return ERROR*/
					xstatus = XSTATUS_ERROR;
					break;
				}
			}
		}


	}
	else
	{
		xstatus = XSTATUS_ERROR;
	}

	PSC_EXIT_DBG((" PCATALOG_FilterSortType "));

	return xstatus;

}


/*******************************************************************************
 *
 *  Function Name : PCATALOG_AddItem
 *  Description   : Adds a new item to the supplied catalog handle.
 *
 *  Parameters    :param[in] Xcat_handle     The handle for the catalog.
 			    :param[in]pEvent_ref     Pointer to an identifier for the event within the schedule.
 			    :param[in]pTime          Pointer to the scheduled start time for the event.
 			    :param[in] duration       The duration of the event.
 			    :param[in] strategy       The booking strategy.
 			    :param[out] pProg_handle  Pointer to the handle for the new item.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_AddItem(_in_ XCATHANDLE Xcat_handle, _out_ XPROGHANDLE* xProg_handle, _in_ XLOCATOR_EVENT* pEvent_ref, _in_ XTIME* pTime, _in_  XDURATION duration,_in_ XBOOKING_STRATEGY strategy,_in_ UBYTE ppv_nvram_slot_num)
{
    XBOOL                  valid_event_id = FALSE;
    DVB_EVENT_REF          dvb_event_ref = {0};
    UBYTE 				   nvram_slot_num = 0;
    NVRAM_BOOKED_PROGRAM   book_program = {0};
    NVRAM_BOOKED_PROGRAM   book_ppv_data = {0};
    NDS_TIME 			   evt_time = {0};
    USHORT 				   catalogId = 0;

	XSTATUS	status = XSTATUS_ERROR;

	PSC_ENTRY_DBG((" ENTRING PCATALOG_AddItem "));

	/*
		Just a support for Reminders.
	*/
	if((Xcat_handle != XCATHANDLE_ILLEGAL)&&(strategy == F_XBOOKING_STRATEGY_REMIND))
	{
		if(f_nvramPutData == NULL)
		{
			PSC_DEBUG_DBG((" PCATALOG_AddItem AppEngine Need to Register for Booking Services "));
		}
		else
		{
			if(f_main_catalog.numOfCataEntries < EPGE_NV_NUM_ALLOWED_BOOKINGS)
			{

				status = PC_XLocatorEventRead(pEvent_ref,&valid_event_id,&dvb_event_ref);

				PSC_DEBUG_DBG((" PCatalog PCATALOG_AddItem status = %d ",status));

				/* If ppv_nvram_slot_num has a valid value (lies in slot numbers booked for PPV events), then this is a ppv event
				and ppv_nvram_slot_num contains the NVRAM slot number which AppEngine has alredy booked for this event */
				if ((ppv_nvram_slot_num != PSC_ILLEGAL_NVRAM_SLOT) && (ppv_nvram_slot_num >= FIRST_NVRAM_PPV_SLOT)
					&& ((ppv_nvram_slot_num - FIRST_NVRAM_PPV_SLOT) < EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS))
				{
					PSC_DEBUG_DBG((" PCatalog PCATALOG_AddItem ppv_nvram_slot_num = %d ",ppv_nvram_slot_num));
					nvram_slot_num = ppv_nvram_slot_num;
				}
				else
				{
					status = GetFreeNvramSlot(&nvram_slot_num);
				}


				/*
					If there is no NVRAM slot available then return XCATALOG_ERR_DB_FULL.
				*/
				if((status == XSTATUS_ERROR) && (nvram_slot_num == PSC_ILLEGAL_NVRAM_SLOT))
				{
					status = XCATALOG_ERR_DB_FULL;
				}

				PSC_DEBUG_DBG((" PCatalog PCATALOG_AddItem nvram_slot_num = %d status = %d ",nvram_slot_num,status));
				if(status == XSTATUS_OK)
				{
					if(nvram_slot_num != PSC_ILLEGAL_NVRAM_SLOT)
					{
						/*Initialise Booked program data to expected default values originally set in NVRAM*/
						InitializeBookedProgramDataToDefault(&book_program);
                        if(nvram_slot_num >= FIRST_NVRAM_PPV_SLOT)
						{
							status = f_nvramGetData(BOOKED_PROGRAM,(USHORT)nvram_slot_num,(void *)&book_ppv_data);
							if(status == XSTATUS_OK)
							{
								/*The Event has been already bought...so use that data.We need this for avoiding data to override the
								existing information.*/
								book_program.currency_format_num = book_ppv_data.currency_format_num;
								book_program.price_value = book_ppv_data.price_value;
								memcpy(book_program.extra_data, book_ppv_data.extra_data, EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE);
							}
						}

						/*As AppEngine does not accept nvram_slot as ZERO so need to increment nvram_slot by 1 while giving it to
						AppEngine and when AppEngine query back then convert it into PCatalog understandable form that means reduce it by 1.*/

						*xProg_handle = NVRAM_SLOT_TO_PROG_HANDLE(nvram_slot_num);
						PSC_DEBUG_DBG((" PCatalog PCATALOG_AddItem pTime->time = %lu ",pTime->time));

						APIAnsiTimeTypeToNdsTime(&(pTime->time),&evt_time);

						PSC_DEBUG_DBG((" PCatalog PCATALOG_AddItem evt_time.mjd = %d ",evt_time.mjd));
						PSC_DEBUG_DBG((" PCatalog PCATALOG_AddItem evt_time.mutc = %d ",evt_time.mutc));

						book_program.event_ref = dvb_event_ref;

						PSC_DEBUG_DBG((" PCatalog PCATALOG_AddItem dvb_event_ref.event_id = %d ",dvb_event_ref.event_id));
						PSC_DEBUG_DBG((" PCatalog PCATALOG_AddItem dvb_event_ref.original_network_id = %d ",dvb_event_ref.original_network_id));
						PSC_DEBUG_DBG((" PCatalog PCATALOG_AddItem dvb_event_ref.service_id = %d ",dvb_event_ref.service_id));
						PSC_DEBUG_DBG((" PCatalog PCATALOG_AddItem dvb_event_ref.transport_stream_id = %d ",dvb_event_ref.transport_stream_id));

						book_program.commited = FALSE;
						duration = (duration/1000);
						book_program.duration = (USHORT)duration;
						PSC_DEBUG_DBG((" PCatalog PCATALOG_AddItem duration = %d ",duration));

						book_program.start_date = evt_time.mjd;
						book_program.start_time = evt_time.mutc;
						book_program.prog_handle = nvram_slot_num;

						book_program.booking_flags = BOOKING_TYPE_SCHEDULE_REMIND;

						PSC_DEBUG_DBG((" PCatalog PCATALOG_AddItem f_nvramPutData nvram_slot_num = %d ",nvram_slot_num));
						status = f_nvramPutData(BOOKED_PROGRAM,nvram_slot_num,(void *)&book_program);
						PSC_DEBUG_DBG((" PCatalog PCATALOG_AddItem f_nvramPutData status = %d ",status));

						if(status == XSTATUS_OK)
						{
							PSC_DEBUG_DBG((" PCATALOG_AddItem f_main_catalog.numOfCataEntries = %d ",f_main_catalog.numOfCataEntries));

							f_main_catalog.progHandle[f_main_catalog.numOfCataEntries].nvram_slot = nvram_slot_num;
							f_main_catalog.progHandle[f_main_catalog.numOfCataEntries].attributes = CATALOG_FILTER_UNCOMMIT_MASK;
							f_main_catalog.progHandle[f_main_catalog.numOfCataEntries].ProgramRef = ++f_xtvProgrID;

							PSC_DEBUG_DBG((" PCATALOG_AddItem f_xtvProgrID = %d ",f_xtvProgrID));

							f_main_catalog.numOfCataEntries++;

							PSC_DEBUG_DBG((" PCATALOG_AddItem f_main_catalog.numOfCataEntries = %u ",f_main_catalog.numOfCataEntries));
							/*Sort catalog again*/
							/*As of now for zapper box it just support START TIME. but when in future it will be needed
							we can add it here.*/
							if(f_main_catalog.sortType == E_XSORT_TIME)
							{
								SortCatalogByStartTime();
							}

							/*Update all the catalog views*/
							for(catalogId = 0;(catalogId < CATALOG_MAX_ID); catalogId++ )
							{
								UpdateCatalogViewSize( catalogId );
								if(f_catalogview[catalogId].sortType == E_XSORT_TIME)
								{
									f_catalogview[catalogId].iterator.currentIndex = 0;
								}
								else if(f_catalogview[catalogId].sortType == E_XSORT_TIME_REVERSE)
								{
									f_catalogview[catalogId].iterator.currentIndex = (f_main_catalog.numOfCataEntries - 1);
								}
							}
						}
					}
				}
			}
		}

	}


	PSC_EXIT_DBG((" EXITING XCATALOG_AddItem status = %d",status));

	return status;

}



/*******************************************************************************
 *
 *  Function Name : PCATALOG_Close
 *  Description   : Closes a catalog.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_Close ( _in_ XCATHANDLE Xcat_handle)
{

	XSTATUS xstatus = XSTATUS_ERROR;
	USHORT catalogId = PSC_ILLEGAL_CATALOG_ID;

	PSC_ENTRY_DBG((" ENTERING PCATALOG_Close "));

	if(Xcat_handle != XCATHANDLE_ILLEGAL)
	{
		GetCatalogID(Xcat_handle,&catalogId);

		if(catalogId != PSC_ILLEGAL_CATALOG_ID)
		{
			f_catalogview[catalogId].catalog_handle = XCATHANDLE_ILLEGAL;
			f_catalogview[catalogId].filterMask = CATALOG_FILTER_MASK_ILLIGAL;
			f_catalogview[catalogId].sortType = XSORT_TYPE_ILLEGAL;
			f_catalogview[catalogId].size = 0;
			f_catalogview[catalogId].iterator.nevigationAssistant = NULL;
			f_catalogview[catalogId].iterator.currentIndex = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
			f_catalogview[catalogId].iterator.FindFirst = NULL;
			f_catalogview[catalogId].iterator.FindNext = NULL;
			f_catalogview[catalogId].iterator.FindPrev = NULL;
			f_catalogview[catalogId].iterator.FindElementAt = NULL;
			f_catalogview[catalogId].iterator.Clear = NULL;
			xstatus = XSTATUS_OK;
		}

	}


	PSC_EXIT_DBG((" EXITING PCATALOG_Close "));

	return xstatus;
}


#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
XSTATUS PSCLITE_InitLock( void )
{
	f_semaphore = OSSemCreate(1); /*Create a semaphore*/

	return XSTATUS_OK;
}
#endif

XSTATUS PCATALOG_Lock ( _in_ XCATHANDLE Xcat_handle)
{
	XSTATUS xstatus = XSTATUS_OK;
	
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
	USHORT 	tid = 0;
	UBYTE		err = OS_NO_ERR;

	if(NULL != f_semaphore)
	{
		tid = (USHORT)OSGetTaskID();

		if(tid != f_holding_thread)/*Check if the current task has the lock*/
		{
			OSSemPend(f_semaphore,MUTEX_LOCK_TIMEOUT,&err); /*Pend for the semphore*/
			
			if(OS_NO_ERR != err)
			{
				xstatus = XSTATUS_ERROR;
			}
			else
			{
				f_holding_thread = tid; /*Update the holding thread*/
			}
		}

		if(xstatus == XSTATUS_OK)
		{
			f_lock_count++; /*Increment the count*/
		}
	}
	else
	{
		xstatus = XSTATUS_ERROR;
	}
#endif	

	return xstatus;
}

XSTATUS PCATALOG_DeleteAll (_in_ XCATHANDLE Xcat_handle)
{
	XSTATUS xstatus = XSTATUS_ERROR;
	UBYTE index_iterator = 0;
	USHORT catalogId = PSC_ILLEGAL_CATALOG_ID;
	USHORT num_cat_entries = 0;
	UBYTE item_index = 0;
	NVRAM_BOOKED_PROGRAM booked_prog ={0};

	PSC_ENTRY_DBG((" ENTERING PCATALOG_DeleteAll \n"));

	if(Xcat_handle != XCATHANDLE_ILLEGAL)
	{
		GetCatalogID(Xcat_handle,&catalogId);

		if(catalogId != PSC_ILLEGAL_CATALOG_ID)
		{
			item_index = f_catalogview[catalogId].iterator.FindFirst((CATALOG_VIEW_P )&f_catalogview[catalogId]);

			num_cat_entries =  f_catalogview[catalogId].size;
			PSC_DEBUG_DBG(("PCATALOG_DeleteAll catalogId = %u , num_cat_entries = %d",catalogId, num_cat_entries));

			for(index_iterator = 0; index_iterator < num_cat_entries; index_iterator++ )
			{
				xstatus = f_nvramGetData(BOOKED_PROGRAM,(USHORT)f_main_catalog.progHandle[item_index].nvram_slot,(void *)&booked_prog);
				PSC_DEBUG_DBG(("PCATALOG_DeleteAll index_iterator = %d , xstatus = %d",index_iterator, xstatus));
				if(xstatus == XSTATUS_OK)
				{
					if(IsValidPurchaseSlot(booked_prog.ppv_slot) == TRUE)
					{
						/* PPV Event - Remove from catalog but Keep in NVRAM from History */
						xstatus = PSCLITE_RemoveItemFromCatalog(f_main_catalog.progHandle[item_index].nvram_slot);
						PSC_DEBUG_DBG(("PCATALOG_DeleteAll : PSCLITE_RemoveItemFromCatalog xstatus = %d",xstatus));
					}
					else
					{
						/* Non PPV Event - Remove from catalog as well as NVRAM */
						xstatus = DeleteItem(f_main_catalog.progHandle[item_index].nvram_slot);
						PSC_DEBUG_DBG(("PCATALOG_DeleteAll : DeleteItem xstatus = %d",xstatus));
					}
					item_index = f_catalogview[catalogId].iterator.FindFirst((CATALOG_VIEW_P )&f_catalogview[catalogId]);
				}
				else
				{
					xstatus = XSTATUS_ERROR;
					PSC_DEBUG_DBG((" NVRAM Read Failed while Deleting Slot No %d ",f_main_catalog.progHandle[item_index].nvram_slot));
					break;
				}
			}
		}
	}

	PSC_ENTRY_DBG((" EXITING PCATALOG_DeleteAll "));

	return xstatus;
}




/*******************************************************************************
 *
 *  Function Name : PCATALOG_GetNumItems
 *  Description   : Retrieves the number of entries in the given catalog.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[out] pNumEntries     The number of entries in the given catalog.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_GetNumItems( _in_  XCATHANDLE Xcat_handle,_out_ XULONG     *pNumEntries )
{
	XSTATUS xstatus = XSTATUS_ERROR;
	USHORT catalogId = PSC_ILLEGAL_CATALOG_ID;

	PSC_ENTRY_DBG((" ENTERING PCATALOG_GetNumItems "));

	if((Xcat_handle != XCATHANDLE_ILLEGAL) && (pNumEntries != NULL))
	{
		GetCatalogID(Xcat_handle,&catalogId);

		if(catalogId != PSC_ILLEGAL_CATALOG_ID)
		{
			*pNumEntries = f_catalogview[catalogId].size;
			PSC_DEBUG_DBG((" PCATALOG_GetNumItems f_catalogview[validCatalogIndex].size = %u ",f_catalogview[catalogId].size));
			xstatus = XSTATUS_OK;
		}
	}

	PSC_EXIT_DBG((" EXITING PCATALOG_GetNumItems "));
	return xstatus;
}


/*******************************************************************************
 *
 *  Function Name : PCATALOG_FindFirstType
 *  Description   :  Searches the items in the catalog and finds the first item that would appear if the catalog was sorted according
		  	      to the given sort.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[in] sort_type      The criteria used to sort the catalog items, #E_XSORT_NONE in order to use the
  						 		     catalog sort.
  			    :param[in] pProg_handle  Pointer to the first item in the catalog according to the sort type given.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_FindFirstType (_in_  XCATHANDLE Xcat_handle,_in_  XSORT_FUNC_TYPE sort_type,_out_ XPROGHANDLE   *xProg_handle )
{
	XUSHORT catalog_item_index = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
	USHORT catalogId = PSC_ILLEGAL_CATALOG_ID;
	XSTATUS xstatus = XSTATUS_ERROR;

	PSC_ENTRY_DBG((" ENTERING PCATALOG_FindFirstType "));

	if((Xcat_handle != XCATHANDLE_ILLEGAL)&&(xProg_handle != NULL))
	{
		*xProg_handle = XPROGHANDLE_ILLEGAL;
		xstatus  = XINFO_ERR_NO_SUCH_PROG;

		PSC_DEBUG_DBG((" PCATALOG_FindFirstType "));
		/*If sorting type is same as being set before of sorting type being sent as NONE then use the existing sorted catalog view to get a next item.*/

		/*******************Its implementation is incomplete in a sense if sorting type passed other then NONE or sorting type being set earlier.
		But this does not have any use case of zapper boxes.(its always START TIME)************************/

		GetCatalogID(Xcat_handle,&catalogId);

		if(catalogId != PSC_ILLEGAL_CATALOG_ID)
		{
			if(((sort_type == E_XSORT_NONE) && (f_main_catalog.numOfCataEntries > 0))||
				((sort_type == f_catalogview[catalogId].sortType) && (f_catalogview[catalogId].size > 0)))
			{
				catalog_item_index = f_catalogview[catalogId].iterator.FindFirst((CATALOG_VIEW_P )&f_catalogview[catalogId]);
				if(catalog_item_index != PSC_ILLEGAL_CATALOG_ITEM_INDEX)
				{
					*xProg_handle = NVRAM_SLOT_TO_PROG_HANDLE(f_main_catalog.progHandle[catalog_item_index].nvram_slot);
					PSC_DEBUG_DBG((" PCatalog PCATALOG_FindFirstType *xProg_handle = %d ",*xProg_handle));
					xstatus = XSTATUS_OK;
				}
			}
		}
	}

	PSC_EXIT_DBG((" EXITING PCATALOG_FindFirstType xstatus = %d ",xstatus));

	return xstatus;
}


/*******************************************************************************
 *
 *  Function Name : PCATALOG_FindNextType
 *  Description   :  Searches through the items in the catalog and finds the next item that would appear if the catalog was sorted according to the given sort.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[in] sort_type      How to sort the catalog items, #E_XSORT_NONE in order to use the
		       						catalog sort.
		           :param[in] prog_old     The previous item in the sort order.
  			    :param[out] pProg_new   The next item in the sort order.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/


XSTATUS PCATALOG_FindNextType (_in_  XCATHANDLE Xcat_handle,_in_  XSORT_FUNC_TYPE sort_type,_in_  XPROGHANDLE   xProg_old,_out_ XPROGHANDLE   *xProg_new)
{
	USHORT catalogId = PSC_ILLEGAL_CATALOG_ID;
	XSTATUS xstatus = XSTATUS_ERROR;
	USHORT i = 0;
	USHORT catalog_item_inex = 0;
	USHORT next_item_index = PSC_ILLEGAL_PROG_HANDLE;
	BOOLEAN found = FALSE;
	USHORT nvram_slot = 0;

	PSC_ENTRY_DBG((" ENTERING PCATALOG_FindNextType "));

	if((Xcat_handle != XCATHANDLE_ILLEGAL) && (xProg_old != XPROGHANDLE_ILLEGAL) && (xProg_new != NULL))
	{
		*xProg_new = XPROGHANDLE_ILLEGAL;
		xstatus = XINFO_ERR_NO_SUCH_PROG;

		GetCatalogID(Xcat_handle,&catalogId);

		PSC_DEBUG_DBG((" catalogImpl PCATALOG_FindNextType f_catalogview[catalogId].sortType = %d,f_catalogview[catalogId].size = %d ",f_catalogview[catalogId].sortType,f_catalogview[catalogId].size));
		/*
			if Xsort type is NONE or if the sort type passed is same as being applied then use the existing catalog for getting the next item.
		*/

		/*******************Its implementation is incomplete in a sense if sorting type passed other then NONE or sorting type being set earlier.
		But this does not have any use case of zapper boxes.(its always START TIME)************************/

		if(catalogId != PSC_ILLEGAL_CATALOG_ID)
		{
			if(((sort_type == E_XSORT_NONE) && (f_main_catalog.numOfCataEntries > 0))||
				((sort_type == f_catalogview[catalogId].sortType) && (f_catalogview[catalogId].size > 0)))
			{
				nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_old);
				PSC_DEBUG_DBG((" PCATALOG_FindNextType::nvram_slot = %d ",nvram_slot));

				if(nvram_slot == f_main_catalog.progHandle[f_catalogview[catalogId].iterator.currentIndex].nvram_slot)
				{
					found = TRUE;
					catalog_item_inex = f_catalogview[catalogId].iterator.currentIndex;
				}
				else
				{
					for(i = 0; i < f_main_catalog.numOfCataEntries; i++)
					{
						PSC_DEBUG_DBG((" PCATALOG_FindNextType::f_catalog.progHandle[i].nvram_slot = %d ",f_main_catalog.progHandle[i].nvram_slot));
						if(nvram_slot == f_main_catalog.progHandle[i].nvram_slot)
						{
							PSC_DEBUG_DBG((" PCATALOG_FindNextType::i = %d ",i));
							catalog_item_inex = i;
							found = TRUE;
							break;
						}
					}
				}

				/*As the the Number of entries in the catalog is always more then one of the index value so need to check that current pointer should be less then 1*/

				if((found) && (catalog_item_inex < (f_main_catalog.numOfCataEntries - 1)))
				{
					f_catalogview[catalogId].iterator.currentIndex = catalog_item_inex;

					/*If this event comes in the proper filter type.*/

					PSC_DEBUG_DBG((" PCATALOG_FindNextType::next_item_index = %d ",next_item_index));

					next_item_index = f_catalogview[catalogId].iterator.FindNext((CATALOG_VIEW_P )&f_catalogview[catalogId]);

					if(next_item_index != PSC_ILLEGAL_CATALOG_ITEM_INDEX)
					{
						*xProg_new = NVRAM_SLOT_TO_PROG_HANDLE(f_main_catalog.progHandle[next_item_index].nvram_slot);
						PSC_DEBUG_DBG((" PCATALOG_FindNextType::*xProg_new = %d ",*xProg_new));
						xstatus = XSTATUS_OK;
					}
				}
			}
		}
	}



	PSC_EXIT_DBG((" EXITING PCATALOG_FindNextType xstatus = %d ",xstatus));

	return xstatus;

}

/*******************************************************************************
 *
 *  Function Name : PCATALOG_FindPrevType
 *  Description   :  Searches through the items in the catalog and finds the previous item that would appear if the catalog was sorted according to the given sort.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[in] sort_type      How to sort the catalog items, #E_XSORT_NONE in order to use the
		       						catalog sort.
		           :param[in] xProg_old     The previous item in the sort order.
  			    :param[out] xProg_new   The next item in the sort order.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_FindPrevType (XCATHANDLE Xcat_handle,XSORT_FUNC_TYPE sort_type,XPROGHANDLE xProg_old,XPROGHANDLE *xProg_new /* \XRPC OUT */ )
{
	USHORT catalogId = PSC_ILLEGAL_CATALOG_ID;
	XSTATUS xstatus = XSTATUS_ERROR;
	USHORT i = 0;
	USHORT catalog_item_inex = 0;
	USHORT prev_item_index = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
	BOOLEAN found = FALSE;
	USHORT nvram_slot = 0;

	PSC_ENTRY_DBG((" ENTERING PCATALOG_FindPrevType  "));

	if((Xcat_handle != XCATHANDLE_ILLEGAL) && (xProg_old != XPROGHANDLE_ILLEGAL) && (xProg_new != NULL))
	{
			*xProg_new = XPROGHANDLE_ILLEGAL;
			xstatus = XINFO_ERR_NO_SUCH_PROG;

			GetCatalogID(Xcat_handle,&catalogId);

			/*******************Its implementation is incomplete in a sense if sorting type passed other then NONE or sorting type being set earlier.
			But this does not have any use case of zapper boxes.(its always START TIME)************************/
			if(catalogId != PSC_ILLEGAL_CATALOG_ID)
			{
				if(((sort_type == E_XSORT_NONE) && (f_main_catalog.numOfCataEntries > 0))|| ((sort_type == f_catalogview[catalogId].sortType) && (f_catalogview[catalogId].size > 0)))
				{
					nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_old);

					if(nvram_slot == f_main_catalog.progHandle[f_catalogview[catalogId].iterator.currentIndex].nvram_slot)
					{
						found = TRUE;
						catalog_item_inex = f_catalogview[catalogId].iterator.currentIndex;
						PSC_DEBUG_DBG((" Pcatalog PCATALOG_FindPrevType catalog_item_inex = %d found = %d ",catalog_item_inex,found));
					}
					else
					{
						for(i = f_catalogview[catalogId].iterator.currentIndex; i > 0; i-- )
						{
							if(nvram_slot == f_main_catalog.progHandle[i].nvram_slot)
							{
								found = TRUE;
								catalog_item_inex = i;
								PSC_DEBUG_DBG((" Pcatalog PCATALOG_FindPrevType catalog_item_inex = %d found = %d ",catalog_item_inex,found));
								break;
							}
						}
					}


					if((found)&&(i >  0))
					{
						f_catalogview[catalogId].iterator.currentIndex = i;
						prev_item_index = f_catalogview[catalogId].iterator.FindPrev(&f_catalogview[catalogId]);
						if(prev_item_index != PSC_ILLEGAL_CATALOG_ITEM_INDEX)
						{
							*xProg_new = NVRAM_SLOT_TO_PROG_HANDLE(f_main_catalog.progHandle[prev_item_index].nvram_slot);
							PSC_DEBUG_DBG((" PCATALOG_FindPrevType *xProg_new = %d ",*xProg_new));
							xstatus = XSTATUS_OK;
						}
					}
				}
			}
	}

	PSC_EXIT_DBG((" EXITING PCATALOG_FindPrevType xstatus = %d ",xstatus));
	return xstatus;
}


/*******************************************************************************
 *
 *  Function Name : PCATALOG_FindById
 *  Description   :  Returns the handle associated with the ProgramID specified.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[out] xProg_handle  Pointer to the handle for the item specified.
		           :param[in] id             The ProgramID to find.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_FindById ( _in_  XCATHANDLE     Xcat_handle,_out_ XPROGHANDLE *xProg_handle,_in_  XPROGRAM_ID program_id)
{

	USHORT i = 0;
	XSTATUS xstatus = XSTATUS_ERROR;

	PSC_ENTRY_DBG((" ENTRING XCATALOG_FindById "));

	if((program_id != XPROGRAM_ID_ILLEGAL) && (Xcat_handle != XCATHANDLE_ILLEGAL))
	{
		*xProg_handle = XPROGHANDLE_ILLEGAL;

			PSC_DEBUG_DBG((" XCATALOG_FindById program_id = %lu ",program_id));
			for(i = 0; i < f_main_catalog.numOfCataEntries; i++)
			{
				if(program_id == f_main_catalog.progHandle[i].ProgramRef)
				{

					*xProg_handle = NVRAM_SLOT_TO_PROG_HANDLE(f_main_catalog.progHandle[i].nvram_slot);
					PSC_DEBUG_DBG((" XCATALOG_FindById *xProg_handle  = %d ",*xProg_handle));
					xstatus = XSTATUS_OK;
					break;
				}
			}
	}


	PSC_EXIT_DBG((" EXITING XCATALOG_FindById "));

	return xstatus;
}

/*******************************************************************************
 *
 *  Function Name : PCATALOG_FindByRef
 *  Description   :  Retrieves the handle of the first event found with the specified pEvent_ref.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[out] xProg_handle  Pointer to the handle for the specified item.
		           :param[in] pEvent_ref     Pointer to the reference of the event to find.
		           :param[in] pTime          Pointer to the approximate broadcast time for the event.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_FindByRef (_in_  XCATHANDLE Xcat_handle,_out_ XPROGHANDLE *xProg_handle,_in_  XLOCATOR_EVENT *pEvent_ref,_in_  XTIME *pTime)
{
	USHORT i = 0;
	XSTATUS xstatus = XSTATUS_ERROR;
	XBOOL valid_event_id = FALSE;
	NVRAM_BOOKED_PROGRAM  existing_booking = {0};
	DVB_EVENT_REF dvb_event_ref = {0};
	BOOLEAN is_ref_found = FALSE;

	PSC_ENTRY_DBG((" ENTERING PCATALOG_FindByRef "));

	if((Xcat_handle != XCATHANDLE_ILLEGAL)&&(pEvent_ref != NULL)&& (pTime != NULL))
	{

		if(f_nvramGetData == NULL)
		{
			PSC_DEBUG_DBG((" Pcatalog PCATALOG_FindByRef AppEngine Need to Register for Booking Services "));
		}
		else
		{
			PSC_DEBUG_DBG((" Pcatalog PCATALOG_FindByRef::cat_handle = %d ",Xcat_handle));

			PC_XLocatorEventRead(pEvent_ref,&valid_event_id,&dvb_event_ref);

			PSC_DEBUG_DBG((" Pcatalog PCATALOG_FindByRef::PC_XLocatorEventRead::dvb_event_ref.event_id = %d ",dvb_event_ref.event_id));
			PSC_DEBUG_DBG((" Pcatalog PCATALOG_FindByRef::PC_XLocatorEventRead::dvb_event_ref.original_network_id = %d ",dvb_event_ref.original_network_id));
			PSC_DEBUG_DBG((" Pcatalog PCATALOG_FindByRef::PC_XLocatorEventRead::dvb_event_ref.service_id = %d ",dvb_event_ref.service_id));
			PSC_DEBUG_DBG((" Pcatalog PCATALOG_FindByRef::PC_XLocatorEventRead::dvb_event_ref.transport_stream_id = %d ",dvb_event_ref.transport_stream_id));

			for( i = 0; i < f_main_catalog.numOfCataEntries; i++ )
			{
				if(f_nvramGetData != NULL)
				{
					xstatus  = f_nvramGetData(BOOKED_PROGRAM,(USHORT)f_main_catalog.progHandle[i].nvram_slot,(void *)&existing_booking);
				}

				PSC_DEBUG_DBG((" Pcatalog PCATALOG_FindByRef::xstatus = %d,f_main_catalog.progHandle[i].nvram_slot = %d ",xstatus,f_main_catalog.progHandle[i].nvram_slot));
				if (xstatus == XSTATUS_OK)
				{
					PSC_DEBUG_DBG((" Pcatalog PCATALOG_FindByRef::PC_XLocatorEventRead::existing_booking.event_ref.event_id = %d ",existing_booking.event_ref.event_id));
					PSC_DEBUG_DBG((" Pcatalog PCATALOG_FindByRef::PC_XLocatorEventRead::existing_booking.event_ref.original_network_id = %d ",existing_booking.event_ref.original_network_id));
					PSC_DEBUG_DBG((" Pcatalog PCATALOG_FindByRef::PC_XLocatorEventRead::existing_booking.event_ref.service_id = %d ",existing_booking.event_ref.service_id));
					PSC_DEBUG_DBG((" Pcatalog PCATALOG_FindByRef::PC_XLocatorEventRead::existing_booking.event_ref.transport_stream_id = %d ",existing_booking.event_ref.transport_stream_id));
					PSC_DEBUG_DBG((" Pcatalog PCATALOG_FindByRef::PC_XLocatorEventRead::existing_booking.commited = %d ",existing_booking.commited));

					if((memcmp(&(existing_booking.event_ref),&(dvb_event_ref),sizeof(DVB_EVENT_REF)) == 0) && (existing_booking.commited == XTRUE))
					{
						*xProg_handle = NVRAM_SLOT_TO_PROG_HANDLE(f_main_catalog.progHandle[i].nvram_slot);
						is_ref_found = TRUE;
						PSC_DEBUG_DBG((" Pcatalog PCATALOG_FindByRef::*xProg_handle = %d,is_ref_found = %d ",*xProg_handle,is_ref_found));
						break;
					}
				}
			}

			/*In case we dont find any refrence in NVRAM or there is no item in NVRAM*/
			if((f_main_catalog.numOfCataEntries == 0) || (is_ref_found == FALSE))
			{
				xstatus = XCATALOG_WARN_DIDNT_FIND_BY_REF;
			}
		}
	}


	PSC_EXIT_DBG((" EXITING PCATALOG_FindByRef "));

	return xstatus;
}


/*******************************************************************************
 *
 *  Function Name : PCATALOG_FindByRefAll
 *  Description   :  Retrieves an array of program handles whose event reference matches the event locator given.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[in] pEvent_ref  Pointer to the event reference to find.
		           :param[in] pTime       Pointer to the approximate broadcast time for the event.
		           :param[out] pNum_items_found Number of handles found, which shall not exceed #XCATALOG_MAX_SAME_REF_ITEMS.
		           :param[out] xProg_handle   Pointer to the search results array, which contains program handles of events that matches the criteria. {SIZEPARAM(pNum_items_found) SIZECONST(XCATALOG_MAX_SAME_REF_ITEMS)}
								@note The array is allocated by the caller, and its size must be at least #XCATALOG_MAX_SAME_REF_ITEMS.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_FindByRefAll(_in_  XCATHANDLE Xcat_handle,_in_  XLOCATOR_EVENT *pEvent_ref,_in_  XTIME *pTime,_out_ int *pNum_items_found,_out_ XPROGHANDLE *xProg_handle)
{
	DVB_EVENT_REF dvb_event_ref = {0};
	XBOOL valid_event_id = FALSE;
	UBYTE total_num_items = 0;
	XSTATUS xstatus = XSTATUS_ERROR;
	USHORT catalogId = PSC_ILLEGAL_CATALOG_ID;
	USHORT catalog_item_index = 0;
	NVRAM_BOOKED_PROGRAM  existing_booking = {0};


	PSC_ENTRY_DBG((" ENTERING PCATALOG_FindByRefAll "));

	if((Xcat_handle != XCATHANDLE_ILLEGAL)&&(pEvent_ref != NULL)&& (pTime != NULL))
	{
		if(f_nvramGetData == NULL)
		{
			PSC_DEBUG_DBG((" Pcatalog PCATALOG_FindByRefAll AppEngine Need to Register for Booking Services "));
		}
		else
		{
			if((Xcat_handle != XCATHANDLE_ILLEGAL) && (f_main_catalog.numOfCataEntries > 0))
			{
				GetCatalogID(Xcat_handle,&catalogId);

				if(catalogId != PSC_ILLEGAL_CATALOG_ID)
				{
					PC_XLocatorEventRead(pEvent_ref,&valid_event_id,&dvb_event_ref);

					catalog_item_index = f_catalogview[catalogId].iterator.FindFirst((CATALOG_VIEW_P )&f_catalogview[catalogId]);

					if(catalog_item_index != PSC_ILLEGAL_CATALOG_ITEM_INDEX)
					{
						PSC_DEBUG_DBG((" PCatalog PCATALOG_FindByRefAll f_main_catalog.progHandle[catalog_item_index].nvram_slot = %d ",f_main_catalog.progHandle[catalog_item_index].nvram_slot));
						xstatus  = f_nvramGetData(BOOKED_PROGRAM,(USHORT)f_main_catalog.progHandle[catalog_item_index].nvram_slot,(void *)&existing_booking);
						PSC_DEBUG_DBG((" PCatalog PCATALOG_FindByRefAll xstatus = %d ",xstatus));

						/*If its a valid program handle then compare the refrence and put it in to array.*/
						if((memcmp(&(existing_booking.event_ref),&(dvb_event_ref),sizeof(DVB_EVENT_REF)) == 0) && (existing_booking.commited == XTRUE))
						{
							xProg_handle[total_num_items] = NVRAM_SLOT_TO_PROG_HANDLE(f_main_catalog.progHandle[catalog_item_index].nvram_slot);
							PSC_DEBUG_DBG((" PCatalog PCATALOG_FindByRefAll xProg_handle[total_num_items] = %d ",xProg_handle[total_num_items]));
							total_num_items++;
							xstatus = XSTATUS_OK;
						}
					}


					while(catalog_item_index != PSC_ILLEGAL_CATALOG_ITEM_INDEX)
					{
						catalog_item_index = f_catalogview[catalogId].iterator.FindNext((CATALOG_VIEW_P )&f_catalogview[catalogId]);

						if(catalog_item_index != PSC_ILLEGAL_CATALOG_ITEM_INDEX)
						{
							PSC_DEBUG_DBG((" PCatalog PCATALOG_FindByRefAll f_main_catalog.progHandle[catalog_item_index].nvram_slot = %d ",f_main_catalog.progHandle[catalog_item_index].nvram_slot));

							xstatus  = f_nvramGetData(BOOKED_PROGRAM,(USHORT)f_main_catalog.progHandle[catalog_item_index].nvram_slot,(void *)&existing_booking);

							PSC_DEBUG_DBG(("  PCatalog PCATALOG_FindByRefAll xstatus = %d ",xstatus));

							/*If its a valid program handle then compare the refrence and put it in to array.*/
							if((memcmp(&(existing_booking.event_ref),&(dvb_event_ref),sizeof(DVB_EVENT_REF)) == 0) && (existing_booking.commited == XTRUE))
							{
								xProg_handle[total_num_items] =  NVRAM_SLOT_TO_PROG_HANDLE(f_main_catalog.progHandle[catalog_item_index].nvram_slot);
								total_num_items++;
								xstatus = XSTATUS_OK;
							}
						}

					}
				}
			}

			if(xstatus == XSTATUS_OK)
			{
				*pNum_items_found = total_num_items;
			}
		}
	}

	PSC_EXIT_DBG((" EXITING PCATALOG_FindByRefAll "));

	return xstatus;

}


/*******************************************************************************
 *
 *  Function Name : PCATALOG_FinishProcess
 *  Description   :  Finishes processing the changes that have been made to a program since XCATALOG_StartProcess() has been called.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[in] prog_handle      The handle for the item that was added or changed.
		           :param[in] do_commit        Whether changes should be committed (for add - event added) or undone (for add - event removed).
		           :param[out] pNum_items_found Number of handles found, which shall not exceed #XCATALOG_MAX_SAME_REF_ITEMS.
		           :param[out] xProg_handle   Pointer to the search results array, which contains program handles of events that matches the criteria. {SIZEPARAM(pNum_items_found) SIZECONST(XCATALOG_MAX_SAME_REF_ITEMS)}
								@note The array is allocated by the caller, and its size must be at least #XCATALOG_MAX_SAME_REF_ITEMS.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_FinishProcess (_in_ XCATHANDLE     Xcat_handle,_in_ XPROGHANDLE xProg_handle,_in_ XBOOL do_commit)
{
	XSTATUS xstatus = XSTATUS_ERROR;

	NVRAM_BOOKED_PROGRAM booked_prog = {0};

	USHORT catalogId = PSC_ILLEGAL_CATALOG_ID;
	BOOLEAN is_found = FALSE;
	USHORT catalog_item_inex = 0;
	NDS_TIME                current_time            = {0};
	NDS_TIME                start_time            = {0};
	LONG                    reminder_notify_time    = 0;
	LONG                    diff_in_sec             = 0;
	USHORT	nvram_slot = 0;


	PSC_ENTRY_DBG((" ENTER PCATALOG_FinishProcess "));

	if((Xcat_handle != XCATHANDLE_ILLEGAL)&&(xProg_handle != XPROGHANDLE_ILLEGAL))
	{
		if((f_nvramGetData == NULL)||(f_nvramPutData == NULL))
		{
			PSC_DEBUG_DBG((" PCatalog PCATALOG_FinishProcess AppEngine Need to Register for Booking Services "));
		}
		else
		{
			GetCatalogID(Xcat_handle,&catalogId);

			if(catalogId != PSC_ILLEGAL_CATALOG_ID)
			{
				nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_handle);

				PSC_DEBUG_DBG((" PCatalog PCATALOG_FinishProcess::FindNvramSlotInCatalog::nvram_slot = %d ",nvram_slot));
				is_found  = FindNvramSlotInCatalog( catalogId,nvram_slot );

				if(is_found)
				{
					PSC_DEBUG_DBG((" PCatalog PCATALOG_FinishProcess::do_commit = %d ",do_commit));
					if(!do_commit)
					{
						xstatus = PCATALOG_CommitDeleteItem(Xcat_handle,NVRAM_SLOT_TO_PROG_HANDLE(nvram_slot));
					}
					else
					{
						PSC_DEBUG_DBG((" PCatalog PCATALOG_FinishProcess f_nvramGetData nvram_slot = %d ",nvram_slot));

						xstatus  = f_nvramGetData(BOOKED_PROGRAM,(USHORT)nvram_slot,(void *)&booked_prog);

						PSC_DEBUG_DBG((" PCatalog PCATALOG_FinishProcess f_nvramGetData xstatus = %d ",xstatus));

						/*There can be case when application tries to store the already commited item.*/
						if((booked_prog.commited != XTRUE) && (xstatus == XSTATUS_OK))
						{
							booked_prog.commited = XTRUE;

							PSC_DEBUG_DBG((" PCatalog PCATALOG_FinishProcess f_nvramPutData nvram_slot = %d ",nvram_slot));

							xstatus = f_nvramPutData(BOOKED_PROGRAM,nvram_slot,(void *)&booked_prog);

							PSC_DEBUG_DBG((" PCATALOG_FinishProcess f_nvramPutData xstatus = %d ",xstatus));
							if(xstatus == XSTATUS_OK)
							{
								/*Update f_out_bookprog_cache if the cached slot being committed */
								if(f_out_bookprog_cache.prog_handle == nvram_slot)
								{
									f_out_bookprog_cache.commited = XTRUE;
								}

								/*
									If the Booking has been done just now..just check the reminder which needs to be sent again.
									it might be possible that this is the reminder which PSCLITE needs to send.It means if this is the reminder
									which needs to be sent before any other reminder then calculate it.
								*/

								xstatus = APIGetUtcNdsCurrentTime(&current_time);

								start_time.mjd = booked_prog.start_date;
								start_time.mutc = booked_prog.start_time;

								xstatus = PSETUP_GetTimeBeforeReminder(&reminder_notify_time);

								PSC_DEBUG_DBG(("UpdateNextRemindEvent reminder_notify_time = %ld\n",reminder_notify_time));

								if(xstatus == XSTATUS_OK)
								{
									reminder_notify_time = (reminder_notify_time + 1)/1000;
									xstatus = APIAddSecondsToNdsTime(&start_time, -reminder_notify_time);
								}

								if(xstatus == XSTATUS_OK)
								{
									diff_in_sec = CalculateTimeDiff(current_time, start_time);
									if(diff_in_sec <= 0)
									{
										UpdateNextRemindEvent();
									}
								}

								UpdateNextExpiringEvent();
								catalog_item_inex = FindIndexInCatalog(catalogId,nvram_slot);

								if(catalog_item_inex !=  PSC_ILLEGAL_CATALOG_ITEM_INDEX)
								{
									PSC_DEBUG_DBG((" PCATALOG_FinishProcess::catalog_item_inex = %d ",catalog_item_inex));

									f_main_catalog.progHandle[catalog_item_inex].attributes = CATALOG_FILTER_COMMIT_MASK;
									f_main_catalog.numOfCommitedItems++;

									PSC_DEBUG_DBG((" PCATALOG_FinishProcess::f_catalog.progHandle[catalog_item_inex].attributes = %d ",f_main_catalog.progHandle[catalog_item_inex].attributes));
									PSC_DEBUG_DBG((" PCATALOG_FinishProcess::f_catalog.numOfCommitedItems = %d ",f_main_catalog.numOfCommitedItems));

									PCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_ADDED, (f_main_catalog.progHandle[catalog_item_inex].ProgramRef), XTRUE, XCLIENT_ILLEGAL_ID);

								}


							}
						}
						else
						{
							/*Booking is already commited...application is trying to commit it again..so pass an error.*/
							xstatus = XSTATUS_ERROR;

						}
					}

					for(catalogId = 0;(catalogId < CATALOG_MAX_ID); catalogId++ )
					{
						UpdateCatalogViewSize(catalogId);
					}

				}
			}
		}
	}


	PSC_EXIT_DBG((" EXIT PCATALOG_FinishProcess xstatus = %d ",xstatus));

	return xstatus;
}


/*******************************************************************************
 *
 *  Function Name : PCATALOG_CommitDeleteItem
 *  Description   :  Deletes a program from XTV Services. This function removes the catalog entry and deletes the video file.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[in] xProg_handle   The handle for the item to be deleted.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_CommitDeleteItem(_in_ XCATHANDLE     Xcat_handle,_in_ XPROGHANDLE xProg_handle)
{
	USHORT catalogId = PSC_ILLEGAL_CATALOG_ID;
	XSTATUS status = XSTATUS_ERROR;
	USHORT index_del_item = 0;
	USHORT nvram_slot = 0;
	BOOLEAN is_found = FALSE;
	ULONG deleted_prog_ref = 0;


	PSC_ENTRY_DBG((" ENTRY ::XCATALOG_CommitDeleteItem "));

	if((Xcat_handle != XCATHANDLE_ILLEGAL)&&(xProg_handle != XPROGHANDLE_ILLEGAL))
	{

		if(f_nvramGetData == NULL)
		{
			PSC_DEBUG_DBG((" PCATALOG_CommitDeleteItem AppEngine Need to Register for Booking Services "));
		}
		else
		{
			GetCatalogID(Xcat_handle,&catalogId);

			if(catalogId != PSC_ILLEGAL_CATALOG_ID)
			{
				PSC_DEBUG_DBG((" PCATALOG_CommitDeleteItem catalogId = %d ",catalogId));

				nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_handle);

				is_found  = FindNvramSlotInCatalog( catalogId,nvram_slot );
				PSC_DEBUG_DBG((" PCATALOG_CommitDeleteItem is_found = %d ",is_found));

				if(is_found)
				{
					/* Find out the index in catalog */
					index_del_item = FindIndexInCatalog(catalogId,nvram_slot);
					/*Save the Program_ref as we have to notify this to Application */
					deleted_prog_ref = f_main_catalog.progHandle[index_del_item].ProgramRef;

					/*According X37 interface doc: when A program has been deleted from the catalog.
					@id The program that was deleted from the catalog.
					@payload #XBOOL - Whether the program data has been deleted from the catalog.
					XFALSE - The deleted program was not deleted yet, and can be accessed via the client's callback function*/

					/*ULive00695374 : Engine should be notified after deleted_prog_ref is obtained */
					PCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_DELETED, deleted_prog_ref, XFALSE, XCLIENT_ILLEGAL_ID);
					status = DeleteItem(nvram_slot);
					PSC_DEBUG_DBG((" PCATALOG_CommitDeleteItem DeleteItem status = %d,deleted_prog_ref = %u ",status,deleted_prog_ref));
				}

				if(status == XSTATUS_OK)
				{
					/*event has been deleted from the catalog successfully;so updated next remind event and notify deleted event to Appengine*/
					UpdateNextRemindEvent();
					PCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_DELETED, deleted_prog_ref, XTRUE, XCLIENT_ILLEGAL_ID);
				}
			}
		}
	}



	PSC_DEBUG_DBG((" EXIT XCATALOG_CommitDeleteItem "));

	return status;

}


static XSTATUS DeleteItem(USHORT nvram_slot)
{
	XSTATUS xstatus = XSTATUS_ERROR;
    UBYTE ppv_viewed_flag = 0;
    BOOLEAN reset_in_nvram = TRUE;

    /*Remove Item from Catalog*/
    xstatus = PSCLITE_RemoveItemFromCatalog(nvram_slot);
    /* Remove item from History only if the event is not viewed*/
    if ((xstatus == XSTATUS_OK) && (nvram_slot >= FIRST_NVRAM_PPV_SLOT) && (nvram_slot < EPGE_NV_NUM_ALLOWED_BOOKINGS))
    {
        if (f_nvramGetData != NULL)
        {
            xstatus = f_nvramGetData(PPV_VIEWED_FLAG,(nvram_slot - FIRST_NVRAM_PPV_SLOT), (void*)&ppv_viewed_flag );
            if (ppv_viewed_flag != 0)
            {
                reset_in_nvram = FALSE;
            }
        }
    }
    if ((reset_in_nvram == TRUE) && (xstatus == XSTATUS_OK))
    {
        /*Delete it from NVRAM as well*/
        xstatus = ResetBookedProgram(nvram_slot);
    }
    return xstatus;
}




/************************************RJ - Need to implement these functions later***************************************/
/*pseudo index concept , i will introduce later*/

/*******************************************************************************
 *
 *  Function Name : PCATALOG_GetItem
 *  Description   :  Retrieves an item at a given index in the catalog handle.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[out] xProg_handle     The handle for the item at the given 'index'.
	 		    :param[in] item_index             The index of the item in this catalog handle.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_GetItem( _in_  XCATHANDLE Xcat_handle,_out_ XPROGHANDLE *xProg_handle, _in_  XULONG item_index)
{

	/*************************************************************/
	/*Have to re write this function as this is not being used anywhere so i can :)*/
	/*************************************************************/
	/*
	XSTATUS xstatus = XSTATUS_ERROR;
	USHORT catalogId = 0;
	USHORT catalog_index = 0;

	  PSC_ENTRY_DBG((" PCATALOG_GetItem "));


		  for(catalogId = 0;(catalogId < CATALOG_MAX_ID); catalogId++ )
		  {
		  if(Xcat_handle == (void *)(catalogId + 1))
		  {
		  catalog_index = f_catalogview[catalogId].iterator.FindElementAt((CATALOG_VIEW_P )&f_catalogview[catalogId],item_index);
		  *xProg_handle = f_main_catalog.progHandle[catalogId].progHandle;
		  break;
		  }
		  }

			PSC_EXIT_DBG((" PCATALOG_GetItem "));

	*/
	return XSTATUS_OK;

}


/*******************************************************************************
 *
 *  Function Name : PCATALOG_GetIndex
 *  Description   :  Retrieves the index of a given item within the catalog.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[in] xProg_handle      The handle for the item at the 'index'.
	 		    :param[out] pIndex          The index of the item in this catalog handle.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_GetIndex( _in_  XCATHANDLE Xcat_handle,_in_  XPROGHANDLE xProg_handle,_out_ XULONG *pIndex)
{

	/*************************************************************/
	/*Have to re write this function as this is not being used anywhere so i can :)*/
	/*************************************************************/

	/*
	XSTATUS status = XSTATUS_ERROR;
	USHORT catalogId = 0;
	USHORT i = 0;
	USHORT catalog_index = 0;

	  xProg_handle--;
	  for(catalogId = 0;(catalogId < CATALOG_MAX_ID); catalogId++ )
	  {
	  if(Xcat_handle == (void *)(catalogId + 1))
	  {
	  for(i = 0; i < f_main_catalog.numOfCataEntries; i++)
	  {
	  if(xProg_handle == f_main_catalog.progHandle[catalog_index].progHandle)
	  {
	  *pIndex = i;
	  }
	  }


		  break;
		  }
		  }

	*/

	return XSTATUS_OK;

}

/************************************RJ - Need to implement these functions later***************************************/


XSTATUS PSCLITE_SetPropData(_in_ XCATHANDLE     Xcat_handle,_in_ XPROGHANDLE xProg_handle,_in_ XCATALOG_PROP prop_num,_in_out_ XDATA         *pData)
{
	XSTATUS status = XSTATUS_ERROR;


	if(isSetPropertyStubbed(prop_num))
	{
		status= XSTATUS_OK;
	}
	else
	{
		PSC_DEBUG_DBG((" PSCLITE_SetPropData : Property Not Supported : prop_num = %d",prop_num));
	}

	PSC_EXIT_DBG((" ENTERING PSCLITE_SetPropData status = %d ",status));

	return status;
}



/*******************************************************************************
 *
 *  Function Name : PCATALOG_SetPropData
 *  Description   :  Sets a data property for the specified program handle.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[in] xProg_handle   The handle for the item to be updated
	 		    :param[in] prop_num      The property to set.
	 		    param[in,out] pData     The new data for that property.
         				The length field of the XDATA* parameter that is passed in is the length of pData -> data,
 					it should not exceed maximum length of the property.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_SetPropData(_in_ XCATHANDLE     Xcat_handle,_in_ XPROGHANDLE xProg_handle,_in_ XCATALOG_PROP prop_num,_in_out_ XDATA *pData)
{

	XSTATUS status = XSTATUS_ERROR;
	USHORT catalogId = PSC_ILLEGAL_CATALOG_ID;
	BOOLEAN is_found = FALSE;
	XUSHORT nvram_slot = 0;

	PSC_ENTRY_DBG((" ENTERING PCATALOG_SetPropData "));

	if((Xcat_handle != XCATHANDLE_ILLEGAL)&&(xProg_handle != XPROGHANDLE_ILLEGAL))
	{
		GetCatalogID(Xcat_handle,&catalogId);

		if(catalogId != PSC_ILLEGAL_CATALOG_ID)
		{
			nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_handle);

			PSC_DEBUG_DBG((" PCATALOG_SetPropData FindNvramSlotInCatalog nvram_slot = %d ",nvram_slot));

			is_found  = FindNvramSlotInCatalog( catalogId,nvram_slot );
			if(is_found)
			{
				status = PSCLITE_SetPropData(Xcat_handle,NVRAM_SLOT_TO_PROG_HANDLE(nvram_slot),prop_num,pData);
			}
		}
	}

	PSC_EXIT_DBG((" EXITING PCATALOG_SetPropData status = %d",status));

	return status;
}

XSTATUS PSCLITE_SetPropString(_in_ XCATHANDLE     Xcat_handle,_in_ XPROGHANDLE xProg_handle,_in_ XCATALOG_PROP prop_num,_in_ XUCHAR *str)
{

	XSTATUS status = XSTATUS_OK;
	NVRAM_BOOKED_PROGRAM booked_prog = {0};
	USHORT nvram_slot = 0;

	PSC_DEBUG_DBG((" ENTERING PSCLITE_SetPropString "));


	if(f_nvramPutData == NULL)
	{
		status = XSTATUS_ERROR;
		PSC_DEBUG_DBG((" PCATALOG_FindByRefAll AppEngine Need to Register for Booking Services "));
	}
	else
	{
		/*If property is not supported that means it should be done taken care here in switch case. */
		if(!isSetPropertyStubbed(prop_num))
		{
			nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_handle);

			status = GetBookedProgram(&booked_prog, nvram_slot);

			if(status == XSTATUS_OK)
			{
				switch(prop_num)
				{
					case E_XCATALOG_PROP_EVENT_NAME:
						memcpy(booked_prog.event_name, str, EPGE_NV_MAX_EVENT_NAME_SIZE);
						status = f_nvramPutData(BOOKED_PROGRAM,nvram_slot,(void *)&booked_prog);

						/*
							If we updating something at a same slot which we have in cache then it's essential to update cache as well
							as there should be syncronization between NVRAM and cache.
						*/
						if(f_out_bookprog_cache.prog_handle == nvram_slot)
						{
							memcpy(f_out_bookprog_cache.event_name,booked_prog.event_name,EPGE_NV_MAX_EVENT_NAME_SIZE);
						}
						break;

					default:
						PSC_DEBUG_DBG(("PSCLITE_SetPropString : Property Not Supported : prop_num = %d",prop_num));
						/*user has asked for some invalid parameter...so return OK just dont hinder in to flow.*/
						status = XSTATUS_OK;
						break;
				}
			}
		}
		else
		{
			/*Property is dummy so just return OK*/
			status = XSTATUS_OK;
		}
	}

	PSC_EXIT_DBG((" EXITING PSCLITE_SetPropString status = %d",status));

	return status;

}

/*******************************************************************************
 *
 *  Function Name : PCATALOG_SetPropString
 *  Description   :  Sets a null-terminated string property for the specified program handle.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[in] xProg_handle   The handle for the item to be updated.
	 		    :param[in] prop_num      The property to set.
	 		    param[in] str           The new data for that property.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_SetPropString( _in_ XCATHANDLE     Xcat_handle,_in_ XPROGHANDLE xProg_handle,_in_ XCATALOG_PROP  prop_num,_in_ XUCHAR *str)
{
	XSTATUS status = XSTATUS_ERROR;
	USHORT catalogId = PSC_ILLEGAL_CATALOG_ID;
	BOOLEAN is_found = FALSE;
	XUSHORT nvram_slot = 0;
	XUSHORT progHandle = 0;

	PSC_ENTRY_DBG((" ENTERING PCATALOG_SetPropString "));

	if((Xcat_handle != XCATHANDLE_ILLEGAL)&&(xProg_handle != XPROGHANDLE_ILLEGAL))
	{
		GetCatalogID(Xcat_handle,&catalogId);

		if(catalogId != PSC_ILLEGAL_CATALOG_ID)
		{
			nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_handle);

			PSC_DEBUG_DBG((" PCATALOG_SetPropString::FindNvramSlotInCatalog::nvram_slot = %d ",nvram_slot));

			is_found = FindNvramSlotInCatalog( catalogId,nvram_slot );

			if(is_found)
			{
				progHandle = NVRAM_SLOT_TO_PROG_HANDLE(nvram_slot);
				status = PSCLITE_SetPropString(Xcat_handle,progHandle,prop_num,str);
			}
		}
	}

	PSC_EXIT_DBG((" EXITING PCATALOG_SetPropString status  = %d ",status));

	return status;

}


XSTATUS PSCLITE_SetPropNumber(_in_ XCATHANDLE     Xcat_handle,_in_ XPROGHANDLE xProg_handle,_in_ XCATALOG_PROP prop_num,XULONG val)
{
	XSTATUS status = XSTATUS_OK;
	NVRAM_BOOKED_PROGRAM booked_prog = {0};
	XUSHORT nvram_slot= 0;
#ifdef FEATURE_LIVE_DB_SUPPORT
    XCATALOG_PROP updated_prop = XCATALOG_PROP_ILLEGAL;
    XBOOL is_notify_required = XFALSE;
#endif /*FEATURE_LIVE_DB_SUPPORT*/

	PSC_ENTRY_DBG((" ENTERING PSCLITE_SetPropNumber "));

	if(f_nvramPutData == NULL)
	{
		status = XSTATUS_ERROR;
		PSC_DEBUG_DBG((" PCATALOG_FindByRefAll AppEngine Need to Register for Booking Services "));
	}
	else
	{
		if(!isSetPropertyStubbed(prop_num))
		{
			nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_handle);

			status = GetBookedProgram(&booked_prog, nvram_slot);

			if(status == XSTATUS_OK)
			{

				switch(prop_num)
				{

					case E_XCATALOG_PROP_DURATION:
						booked_prog.duration = (USHORT)(val / 1000);
						status = f_nvramPutData(BOOKED_PROGRAM,nvram_slot,(void *)&booked_prog);

						if(f_out_bookprog_cache.prog_handle == nvram_slot)
						{
							f_out_bookprog_cache.duration = booked_prog.duration;
						}
						break;

					case E_XCATALOG_PROP_LOGICAL_CHANNEL:
						booked_prog.pseudo_ch = (USHORT)val;

						status = f_nvramPutData(BOOKED_PROGRAM,nvram_slot,(void *)&booked_prog);

						if(f_out_bookprog_cache.prog_handle == nvram_slot)
						{
							f_out_bookprog_cache.pseudo_ch = booked_prog.pseudo_ch;
						}
						break;

					case E_XCATALOG_PROP_RATING:
						/*Check for the parental rating event*/
						booked_prog.rating = (USHORT)val;

						PSC_DEBUG_DBG((" PCATALOG_SetPropNumber booked_prog.rating = %d ",booked_prog.rating));
						status = f_nvramPutData(BOOKED_PROGRAM,nvram_slot,(void *)&booked_prog);
						PSC_DEBUG_DBG((" PCATALOG_SetPropNumber nvram_slot = %d,status = %d ",nvram_slot,status));

						if(f_out_bookprog_cache.prog_handle == nvram_slot)
						{
							f_out_bookprog_cache.rating = booked_prog.rating;
						}
						break;

					case E_XCATALOG_PROP_FLAGS:
						/*Check for content*/
						booked_prog.content= (USHORT)val;

						PSC_DEBUG_DBG((" PCATALOG_SetPropNumber booked_prog.content = %d ",booked_prog.content));
						status = f_nvramPutData(BOOKED_PROGRAM,nvram_slot,(void *)&booked_prog);
						PSC_DEBUG_DBG((" PCATALOG_SetPropNumber status = %d ",status));

						if(f_out_bookprog_cache.prog_handle == nvram_slot)
						{
							f_out_bookprog_cache.content = booked_prog.content;
						}
						break;

						/* E_XCATALOG_PROP_BOOKING_TYPE is always returned as F_XBOOKING_TYPE_EXPLICIT */
						/* Also booking_flags are used to store Remind and Auto Tune Properties */
					case E_XCATALOG_PROP_BOOKING_TYPE:
						if((val & F_XBOOKING_TYPE_REMBOOK) == F_XBOOKING_TYPE_REMBOOK)
						{
							booked_prog.booking_flags = (USHORT) BOOKING_TYPE_REMOTE_BOOK_REMIND;
							status = f_nvramPutData(BOOKED_PROGRAM,nvram_slot,(void *)&booked_prog);

							if(f_out_bookprog_cache.prog_handle == nvram_slot)
							{
								f_out_bookprog_cache.booking_flags = booked_prog.booking_flags;
							}
						}
						break;

					case E_XCATALOG_PROP_REMINDER_SHOWN:
						if(val == XTRUE)
						{
							booked_prog.booking_status = BOOKED_PROGRAM_REMINDER_ACCEPTED;
							status = f_nvramPutData(BOOKED_PROGRAM,nvram_slot,(void *)&booked_prog);

							if(f_out_bookprog_cache.prog_handle == nvram_slot)
							{
								f_out_bookprog_cache.booking_status = booked_prog.booking_status;
							}
#ifdef FEATURE_LIVE_DB_SUPPORT
                            is_notify_required = XTRUE;
                            updated_prop = E_XCATALOG_PROP_REMINDER_BOOKING_STATUS;
#endif /*FEATURE_LIVE_DB_SUPPORT*/
						}
						else if(val == XFALSE)
						{
							booked_prog.booking_status = BOOKED_PROGRAM_REMINDER_NOT_SENT;

							status = f_nvramPutData(BOOKED_PROGRAM,nvram_slot,(void *)&booked_prog);
							if(f_out_bookprog_cache.prog_handle == nvram_slot)
							{
								f_out_bookprog_cache.booking_status = booked_prog.booking_status;
							}
						}
						break;

					case E_XCATALOG_PROP_PURCHASE_TAG:

						booked_prog.ppv_slot = (UBYTE) val;
						status = f_nvramPutData(BOOKED_PROGRAM,nvram_slot,(void *)&booked_prog);

						if(f_out_bookprog_cache.prog_handle == nvram_slot)
						{
							f_out_bookprog_cache.ppv_slot = booked_prog.ppv_slot;
						}
						break;

					default:
						PSC_DEBUG_DBG((" PSCLITE_SetPropNumber : Property Not Supported : prop_num = %d",prop_num));
						/*user has asked for some invalid parameter...so return OK just dont hinder in to flow.*/
						status = XSTATUS_OK;
						break;

				}
			}
		}
		else
		{
			/*Property is dummy so just return OK*/
			status = XSTATUS_OK;
		}
	}

#ifdef FEATURE_LIVE_DB_SUPPORT
        if ((status == XSTATUS_OK) && (is_notify_required == XTRUE) &&
            (updated_prop != XCATALOG_PROP_ILLEGAL))
        {
            NotifyPropertyUpdateToClients(nvram_slot,updated_prop);
        }
#endif /*FEATURE_LIVE_DB_SUPPORT*/


	PSC_EXIT_DBG((" EXITING PSCLITE_SetPropNumber status = %d",status));

	return status;

}


/*******************************************************************************
 *
 *  Function Name : PCATALOG_SetPropNumber
 *  Description   :   Sets a numeric property for the specified program handle.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[in] xProg_handle   The handle for the item to be updated.
	 		    :param[in] prop_num      The property to set.
	 		    param[in] val           The new data for that property.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_SetPropNumber(_in_ XCATHANDLE     Xcat_handle,_in_ XPROGHANDLE xProg_handle,_in_ XCATALOG_PROP prop_num,_in_ XULONG val)
{
	XSTATUS status = XSTATUS_ERROR;
	USHORT catalogId = PSC_ILLEGAL_CATALOG_ID;
	BOOLEAN is_found = FALSE;
	XUSHORT nvram_slot = 0;


	PSC_ENTRY_DBG((" ENTER PCATALOG_SetPropNumber\n"));

	if((Xcat_handle != XCATHANDLE_ILLEGAL)&&(xProg_handle != XPROGHANDLE_ILLEGAL))
	{
		GetCatalogID(Xcat_handle,&catalogId);

		if(catalogId != PSC_ILLEGAL_CATALOG_ID)
		{
			nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_handle);

			PSC_DEBUG_DBG((" PCATALOG_SetPropNumber FindNvramSlotInCatalog::nvram_slot = %d ",nvram_slot));

			is_found = FindNvramSlotInCatalog( catalogId,nvram_slot );
			if(is_found)
			{
				status = PSCLITE_SetPropNumber(Xcat_handle,NVRAM_SLOT_TO_PROG_HANDLE(nvram_slot),prop_num,val);
			}
		}
	}

	PSC_EXIT_DBG((" EXITING PCATALOG_SetPropNumber status = %d ",status));

	return status;
}


XSTATUS PSCLITE_SetPropBool(_in_ XCATHANDLE     Xcat_handle,_in_ XPROGHANDLE xProg_handle,_in_ XCATALOG_PROP prop_num,XBOOL val)
{

	XSTATUS status = XSTATUS_OK;
	NVRAM_BOOKED_PROGRAM booked_prog = {0};
	USHORT nvram_slot = 0;

	PSC_ENTRY_DBG((" ENTRY PSCLITE_SetPropBool "));

	if(f_nvramPutData == NULL)
	{
		status = XSTATUS_ERROR;
		PSC_DEBUG_DBG((" PSCLITE_SetPropBool AppEngine Need to Register for Booking Services "));
	}
	else
	{
		if(!isSetPropertyStubbed(prop_num))
		{
			if(Xcat_handle != XCATHANDLE_ILLEGAL)
			{
				nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_handle);
				status = GetBookedProgram(&booked_prog, nvram_slot);

				if(status == XSTATUS_OK)
				{

					switch(prop_num)
					{

					case E_XCATALOG_PROP_STRATEGY_REMIND:
						/* Can use booking_flag for this in the get function*/
						PSC_DEBUG_DBG((" Setting the value based on booked_prog.booking_status = %d,val = %d ",booked_prog.booking_status,val));
						if(val)
						{
							booked_prog.booking_flags = BOOKING_TYPE_SCHEDULE_REMIND;
							PSC_DEBUG_DBG((" Setting the value based on booked_prog.booking_status = %d ",booked_prog.booking_status));

							status = f_nvramPutData(BOOKED_PROGRAM,nvram_slot,(void *)&booked_prog);

							if(f_out_bookprog_cache.prog_handle == nvram_slot)
							{
								f_out_bookprog_cache.booking_flags = booked_prog.booking_flags;
							}
							PSC_DEBUG_DBG((" Setting the value based on status = %d ",status));
						}


						break;

					case E_XCATALOG_PROP_TEMP:
						PSC_DEBUG_DBG((" PSCLITE_SetPropBool booked_prog.commited = %d ",booked_prog.commited));
						booked_prog.commited = (UBYTE)val;

						status = f_nvramPutData(BOOKED_PROGRAM,nvram_slot,(void *)&booked_prog);

						if(f_out_bookprog_cache.prog_handle == nvram_slot)
						{
							f_out_bookprog_cache.commited = booked_prog.commited;
						}
						break;

					case E_XCATALOG_PROP_CANCELLED:
						if(val == XTRUE)
						{
							booked_prog.booking_status = BOOKED_ILLEGAL_BOOKING_STATUS;
							status = f_nvramPutData(BOOKED_PROGRAM,nvram_slot,(void *)&booked_prog);

							if(f_out_bookprog_cache.prog_handle == nvram_slot)
							{
								f_out_bookprog_cache.booking_status = booked_prog.booking_status;
							}
						}
						break;
					case E_XCATALOG_PROP_AUTO_TUNE:

						if(val == XTRUE)
						{
							booked_prog.booking_flags = BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND;

							status = f_nvramPutData(BOOKED_PROGRAM,nvram_slot,(void *)&booked_prog);

							if(f_out_bookprog_cache.prog_handle == nvram_slot)
							{
								f_out_bookprog_cache.booking_flags = booked_prog.booking_flags;
							}
						}

						break;

					default:
						PSC_DEBUG_DBG((" PSCLITE_SetPropBool : Property Not Supported : prop_num = %d",prop_num));
						/*user has asked for some invalid parameter...so return OK just dont hinder in to flow.*/
						status = XSTATUS_OK;
						break;
					}
				}
			}
		}
		else
		{
			/*Property is dummy so just return OK*/
			status = XSTATUS_OK;
		}

	}

	PSC_EXIT_DBG((" EXITING PSCLITE_SetPropBool status = %d ",status));

	return status;

}

/*******************************************************************************
 *
 *  Function Name : PCATALOG_SetPropBool
 *  Description   :   Sets a numeric property for the specified program handle.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[in] xProg_handle   The handle for the item to be updated.
	 		    :param[in] prop_num      The property to set.
	 		    param[in] val           The new data for that property.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_SetPropBool (_in_  XCATHANDLE Xcat_handle,_in_ XPROGHANDLE xProg_handle,_in_  XCATALOG_PROP prop_num,_in_  XBOOL val)
{

	XSTATUS status = XSTATUS_ERROR;
	USHORT catalogId = PSC_ILLEGAL_CATALOG_ID;
	BOOLEAN is_found = FALSE;
	XUSHORT nvram_slot = 0;

	PSC_ENTRY_DBG((" ENTER::PCATALOG_SetPropBool Xcat_handle = %d ",Xcat_handle));

	if((Xcat_handle != XCATHANDLE_ILLEGAL)&&(xProg_handle != XPROGHANDLE_ILLEGAL))
	{
		GetCatalogID(Xcat_handle,&catalogId);

		if(catalogId != PSC_ILLEGAL_CATALOG_ID)
		{
			nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_handle);

			PSC_DEBUG_DBG((" PCATALOG_SetPropBool::FindNvramSlotInCatalog::nvram_slot = %d ",nvram_slot));

			is_found  = FindNvramSlotInCatalog( catalogId,nvram_slot );
			if(is_found)
			{
				status = PSCLITE_SetPropBool(Xcat_handle,NVRAM_SLOT_TO_PROG_HANDLE(nvram_slot),prop_num,val);
			}
		}
	}

	PSC_EXIT_DBG((" EXITING PCATALOG_SetPropBool status = %d ",status));

	return status;

}



/**************************************************SET FUNCTION****************************************************/

/**************************************************GET FUNCTION****************************************************/

XSTATUS PSCLITE_GetPropData(_in_  XCATHANDLE     Xcat_handle,_in_  XPROGHANDLE xProg_handle,_in_  XCATALOG_PROP prop_num,_in_out_ XDATA *pData)
{
    XSTATUS status = XSTATUS_ERROR;
    STATUS ret_status = ERROR;
    NVRAM_BOOKED_PROGRAM booked_prog = {0};
    UBYTE slotNumber = 0;
    CA_IPPV_ACCOUNT_SLOT_DATA ippv_acc_data;
    CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID purchase_id_extra_data;
    DVB_EVENT_REF dvb_event_ref = {0};
    NDS_TIME  date_time = {0};
    USHORT nvram_slot = 0;
    SERVICE_REF service_ref =   {0};
    CONTENT_IDENTIFIER  content_id = {{0}};

	PSC_ENTRY_DBG((" ENTERINGY PSCLITE_SetPropBool "));

	if(!isGetPropertyStubbed(prop_num))
	{
		if(Xcat_handle != XCATHANDLE_ILLEGAL)
		{
			nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_handle);

			switch(prop_num)
			{
				case E_XCATALOG_PROP_LOCATOR_EVENT:
					status = GetBookedProgram(&booked_prog, nvram_slot);
					if(status == XSTATUS_OK)
					{
						dvb_event_ref = booked_prog.event_ref;
						PC_XLocatorEventMake(XTRUE,(const DVB_EVENT_REF*)&dvb_event_ref,(XLOCATOR_EVENT *)(pData->data));
					}
					break;
				case E_XCATALOG_PROP_EXTENDED_EVENT_INFO:
					status = GetBookedProgram(&booked_prog, nvram_slot);
			                   PSC_DEBUG_DBG((" GetBookedProgram: status[%d] prg[%x] slot[%d]",status,xProg_handle,nvram_slot));
			                   if(status == XSTATUS_OK)
			                   {
			                         dvb_event_ref = booked_prog.event_ref;
			                         date_time.mjd    = booked_prog.start_date;
			                         date_time.mutc   = booked_prog.start_time;
			                         status = APIRetrieveExtendedEventInfo((const DVB_EVENT_REF*)&dvb_event_ref,&date_time,pData->data,(USHORT *)&pData->length,TRUE);
			                      	 PSC_DEBUG_DBG((" APIRetrieveExtendedEventInfo: status[%d] str[0x%x] lgt[%d]", status,pData->data,pData->length));
			                   }
			                   break;

				case E_XCATALOG_PROP_CA_SERV_DATA:

					if(nvram_slot >= FIRST_NVRAM_PPV_SLOT)
					{
						status = f_nvramGetData(PPV_CARD_SLOT_NUM,(nvram_slot - FIRST_NVRAM_PPV_SLOT),(void*)&slotNumber);

						if((slotNumber != PSC_CARD_SLOT_INVALID)&&(slotNumber != PSC_ILLEGAL_PPV_SLOT) && (status == XSTATUS_OK))
						{
                            status = APICaReadCardSlot(CA_ACCOUNT_SLOT_PPV,
                            (TAG)(ULONG)slotNumber,
                            (void *)(&ippv_acc_data),
                            TYPE_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID,
                            (void *)&(purchase_id_extra_data));

                            PSC_DEBUG_DBG((" PSCLITE_GetPropData: APICaReadCardSlot : slotNumber = %d, purchase_id_extra_data.ca_service_id = %d",slotNumber,purchase_id_extra_data.ca_service_id));

    						if(status ==XSTATUS_OK)
    						{
                                pData->data[0] = IPPV_RECORD_HANDLE_DESCRIPTOR_TAG;
                                pData->data[1] = IPPV_RECORD_HANDLE_DESCRIPTOR_LENGTH;

                                pData->data[2] = 0;
                                pData->data[3] = slotNumber;
#ifndef CPU_BIG_ENDIAN
                                pData->data[4] = (purchase_id_extra_data.ca_service_id >> 24) & 0x000000FFUL;
                                pData->data[5] = (purchase_id_extra_data.ca_service_id >> 16) & 0x000000FFUL;
                                pData->data[6] = (purchase_id_extra_data.ca_service_id >> 8) & 0x000000FFUL;
                                pData->data[7] = (purchase_id_extra_data.ca_service_id) & 0x000000FFUL;
#else
                                memcpy(&(pData->data[4]),&(purchase_id_extra_data.ca_service_id),sizeof(ULONG));
#endif
                                pData->length = CA_SERV_DATA_LENGTH;
    						}
						}
					}

					break;

                    case E_XCATALOG_PROP_OPPV_OPCODE:
                        status = GetBookedProgram(&booked_prog, nvram_slot);
                        if(status == XSTATUS_OK)
                        {
                            service_ref.original_network_id = booked_prog.event_ref.original_network_id;
                            service_ref.service_id          = booked_prog.event_ref.service_id;
                            service_ref.transport_stream_id = booked_prog.event_ref.transport_stream_id;

                            ret_status = APISchGetContentIdentifier(booked_prog.event_ref.event_id,
                                            service_ref, OPPV_CONTENT_IDENTIFIER, &content_id);
                            if (ret_status == OK)
                            {
                                memcpy(pData->data,content_id.oppv_content_identifier,pData->length);
                            }
                        }
                        break;

                    case E_XCATALOG_PROP_EPG_PRIVATE_DATA:
                        status = GetBookedProgram(&booked_prog, nvram_slot);
                        if(status == XSTATUS_OK)
                        {
                          service_ref.service_id          = booked_prog.event_ref.service_id;
                          service_ref.original_network_id = booked_prog.event_ref.original_network_id;
                          service_ref.transport_stream_id = booked_prog.event_ref.transport_stream_id;
                          ret_status = APIGetSchEpgInformation(service_ref, booked_prog.event_ref.event_id, (UBYTE *)pData->data,(UBYTE)pData->length);
                          status = ((ret_status == OK)? XSTATUS_OK : XSTATUS_ERROR);
                        }
                        break;

				default:
					PSC_DEBUG_DBG((" PSCLITE_GetPropData : Property Not Supported : prop_num = %d",prop_num));
					/*user has asked for some invalid parameter...so return OK just dont hinder in to flow.*/
					status = XSTATUS_OK;
					break;
			}
		}
	}
	else
	{
		/*Property is dummy so just return OK*/
		status = XSTATUS_OK;
	}

	PSC_EXIT_DBG((" EXITING PSCLITE_GetPropData status = %d ",status));

	return status;
}

/*******************************************************************************
 *
 *  Function Name : PCATALOG_GetPropData
 *  Description   :    Retrieves a data property for the specified program.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[in] xProg_handle   The handle for the item to be updated.
	 		    :param[in] prop_num      The property to get.
	 		    param[in,out] pData     The current data for that property.
          				The length field of the XDATA* parameter that is passed in by the caller is the available space for data as
 						allocated by the caller and should not exceed the maximum length of the property.
  						The value returned is the maximum length of the property and not the length of the actual content.
						XCATALOG is responsible for not using more than the available
						space as specified by that field.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_GetPropData(
							 _in_  XCATHANDLE     Xcat_handle,
							 _in_  XPROGHANDLE xProg_handle,
							 _in_  XCATALOG_PROP prop_num,
							 _in_out_ XDATA          *pData)
{
	XSTATUS status = XSTATUS_ERROR;
	USHORT catalogId = PSC_ILLEGAL_CATALOG_ID;
	BOOLEAN is_found = FALSE;
	XUSHORT nvram_slot = 0;


	PSC_ENTRY_DBG((" ENTERING PCATALOG_GetPropData "));
	if((Xcat_handle != XCATHANDLE_ILLEGAL)&&(xProg_handle != XPROGHANDLE_ILLEGAL))
	{
		GetCatalogID(Xcat_handle,&catalogId);

		if(catalogId != PSC_ILLEGAL_CATALOG_ID)
		{
			nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_handle);

			PSC_DEBUG_DBG((" PCATALOG_GetPropData::FindNvramSlotInCatalog::nvram_slot = %d ",nvram_slot));

			is_found = FindNvramSlotInCatalog( catalogId,nvram_slot );
			if(is_found)
			{
				status = PSCLITE_GetPropData(Xcat_handle,NVRAM_SLOT_TO_PROG_HANDLE(nvram_slot) ,prop_num,(XDATA *)pData);
			}
		}
	}


	PSC_EXIT_DBG((" EXITING PCATALOG_GetPropData status= %d",status));

	return status;

}


XSTATUS PSCLITE_GetPropString(_in_  XCATHANDLE     Xcat_handle,_in_  XPROGHANDLE xProg_handle,_in_  XCATALOG_PROP prop_num,_in_out_ XUCHAR *str)
{
	XSTATUS status = XSTATUS_ERROR;
	NVRAM_BOOKED_PROGRAM booked_prog = {0};
	USHORT length  = MAX_DVB_TITLE;
	UBYTE   service_title[MAX_DVB_TITLE + 1]= {0};
	UBYTE   event_synposis[MAX_SYNOPSIS_SIZE + 1] = {0};
	UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0}   ;
	SERVICE_REF serv_ref = {0};
	EXTENDED_EVENT_INFO event_extended_info = {0};
	XUSHORT nvram_slot = 0;

	PSC_ENTRY_DBG((" ENTERING PSCLITE_GetPropString "));

    if((!isGetPropertyStubbed(prop_num)) && (str != NULL))
	{
		if(Xcat_handle != XCATHANDLE_ILLEGAL)
		{
			nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_handle);

			switch(prop_num)
			{
			case E_XCATALOG_PROP_CHANNEL_NAME:
				status = GetBookedProgram(&booked_prog, nvram_slot);
				if(status == XSTATUS_OK)
				{
					status = f_getServiceNameFromPseudoChannel(booked_prog.pseudo_ch,service_title,&length);
					if(status == XSTATUS_OK)
					{
						status |= APIStrLen(service_title, &length);
						if(length > MAX_DVB_TITLE)
						{
							length = MAX_DVB_TITLE;
						}
						memcpy(str,&service_title,length);
					}
				}
				break;
			case E_XCATALOG_PROP_EVENT_NAME:
				status = GetBookedProgram(&booked_prog, nvram_slot);
				if(status == XSTATUS_OK)
				{
					length  = MAX_DVB_TITLE;
					APIStrLen((UBYTE *)&(booked_prog.event_name),(USHORT *)&length);
					if(length > EPGE_NV_MAX_EVENT_NAME_SIZE)
					{
						length = EPGE_NV_MAX_EVENT_NAME_SIZE;
					}
					memcpy(str,&(booked_prog.event_name),length);
				}

				break;
			case E_XCATALOG_PROP_EXT_EVENT_DESCR:



			/***************************
			Need to consider VOD case.
				******************************/

				length = MAX_SYNOPSIS_SIZE;
				status = GetBookedProgram(&booked_prog, nvram_slot);

				if(status == XSTATUS_OK)
				{
					serv_ref.original_network_id = booked_prog.event_ref.original_network_id;
					serv_ref.transport_stream_id = booked_prog.event_ref.transport_stream_id;
					serv_ref.service_id = booked_prog.event_ref.service_id;


					event_extended_info.event_synopsis = event_synposis;
					event_extended_info.event_title = event_title;
					event_extended_info.event_title_length = EPGE_NV_MAX_EVENT_NAME_SIZE + 1;
					event_extended_info.event_synopsis_length = MAX_SYNOPSIS_SIZE;

					APIPfCommenceEventPFEnquiry();
					status = APIPfEventDescription(&(booked_prog.event_ref), event_synposis, MAX_SYNOPSIS_SIZE);
					APIPfFinishEventPFEnquiry();

					if(status != XSTATUS_OK)
					{
						status = APIGetExtendedEventInfo(&serv_ref, booked_prog.event_ref.event_id, &event_extended_info);
					}


					if(status == XSTATUS_OK)
					{
						APIStrLen(event_synposis, &(length));
						if(length > MAX_SYNOPSIS_SIZE)
						{
							length = MAX_SYNOPSIS_SIZE;
						}
						memcpy(str,&(event_synposis),length);
					}

				}
				break;

            case E_XCATALOG_PROP_PRICE_STR:
                status = GetBookedProgram(&booked_prog, nvram_slot);
                if ((f_getPriceString != NULL) && (status == XSTATUS_OK))
                {
                    if (booked_prog.price_value > 0)
                    {
                        f_getPriceString(booked_prog.price_value, booked_prog.currency_format_num, str);
                        PSC_DEBUG_DBG(("PSCLITE_GetPropString: f_getPriceString : price_string[%s]", str));
                    }
                    else
                    {
                        PSC_DEBUG_DBG(("PSCLITE_GetPropString: price value is invalid,\
                                copy 0x00 to price string"));
                        APIStrCpy(str, (const UBYTE *)"0x00");
                    }
                }
                break;

			default:
				PSC_DEBUG_DBG((" PSCLITE_GetPropString : Property Not Supported : prop_num = %d",prop_num));
				/*user has asked for some invalid parameter...so return OK just dont hinder in to flow.*/
				status = XSTATUS_OK;
				break;

			}
		}
	}
	else
	{
		/*Property is dummy so just return OK*/
		status = XSTATUS_OK;
	}


	PSC_EXIT_DBG((" EXITING PSCLITE_GetPropString status= %d",status));

	return status;
}



/*******************************************************************************
 *
 *  Function Name : PCATALOG_GetPropString
 *  Description   :    Retrieves a null-terminated string property for the specified program.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[in] xProg_handle   The handle for the program
	 		    :param[in] prop_num      The property to get.
	 		    :param[in,out] pData     The string contained in the property.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_GetPropString(
							   _in_ XCATHANDLE     Xcat_handle,
							   _in_ XPROGHANDLE xProg_handle,
							   _in_ XCATALOG_PROP prop_num,
							   _out_ XUCHAR         *str  )
{

	XSTATUS status = XSTATUS_ERROR;
	USHORT catalogId = PSC_ILLEGAL_CATALOG_ID;
	BOOLEAN is_found = FALSE;
	XUSHORT nvram_slot = 0;

	PSC_ENTRY_DBG((" ENTERING PCATALOG_GetPropString "));

	if((Xcat_handle != XCATHANDLE_ILLEGAL)&&(xProg_handle != XPROGHANDLE_ILLEGAL))
	{
		GetCatalogID(Xcat_handle,&catalogId);

		if(catalogId != PSC_ILLEGAL_CATALOG_ID)
		{
			nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_handle);

			PSC_DEBUG_DBG((" PCATALOG_GetPropString::FindNvramSlotInCatalog::nvram_slot = %d ",nvram_slot));

			is_found = FindNvramSlotInCatalog( catalogId,nvram_slot );
			if(is_found)
			{
				status = PSCLITE_GetPropString(Xcat_handle,NVRAM_SLOT_TO_PROG_HANDLE(nvram_slot),prop_num,str);
			}
		}
	}

	PSC_EXIT_DBG((" EXITING PCATALOG_GetPropString status = %d ",status));

	return status;

}

XSTATUS PSCLITE_GetPropNumber(_in_ XCATHANDLE Xcat_handle,_in_ XPROGHANDLE xProg_handle,_in_ XCATALOG_PROP prop_num,_in_out_ XULONG *pVal)
{
	XSTATUS status = XSTATUS_ERROR;
	NVRAM_BOOKED_PROGRAM booked_prog = {0};
	NDS_TIME evt_start_time = {0};
	ULONG start_time = 0;
	ULONG expiration_date = 0;

	UBYTE event_synposis[MAX_SYNOPSIS_SIZE + 1] = {0};
	UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0}   ;
	UBYTE count = 0;

	UBYTE ev_content = 0;
	UBYTE ev_nibbles = 0;

	SERVICE_REF serv_ref = {0};
	EXTENDED_EVENT_INFO event_extended_info = {0};

	CA_IPPV_ACCOUNT_SLOT_DATA		ippv_acc_data;
	CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID	purchase_id_extra_data;

	UBYTE slot_number = 0;
	XUSHORT nvram_slot = 0;
	UBYTE serv_type =0;

	PSC_ENTRY_DBG((" ENTERING PSCLITE_GetPropNumber "));

    /* '*pVal' is casted to respecitve data type while accessing it, w.r.t. the
    property being fetched. This function takes XULONG* as parameter for data for
    providing a generic way to retrieve number property. Caller of this function
    will cast the variable to XULONG*.
    */

	if(!isGetPropertyStubbed(prop_num))
	{
		if(Xcat_handle != XCATHANDLE_ILLEGAL)
		{
			nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_handle);

			switch(prop_num)
			{

			case E_XCATALOG_PROP_PROGRAM_ID:
				/*This is for getting the XTV Program ID..In case of zapper it will be same as program handle*/

				for( count = 0;count < f_main_catalog.numOfCataEntries;count++ )
				{

					if(f_main_catalog.progHandle[count].nvram_slot == nvram_slot)
					{
						*pVal = f_main_catalog.progHandle[count].ProgramRef;

					}
				}

				status = XSTATUS_OK;
				break;

			case E_XCATALOG_PROP_START_TIME:
				status = GetBookedProgram(&booked_prog, nvram_slot);
				if(status == XSTATUS_OK)
				{
					evt_start_time.mjd = booked_prog.start_date;
					evt_start_time.mutc = booked_prog.start_time;
					status = APINdsTimeToAnsiTimeType((const NDS_TIME *)&evt_start_time,&start_time);
					/*start_time = ConvertNdsTimeToTimeStamp((const NDS_TIME *)&evt_start_time);*/
					if(status == XSTATUS_OK)
					{
						*pVal = (XULONG)start_time;
					}

				}
				break;

			case E_XCATALOG_PROP_DURATION:
				status = GetBookedProgram(&booked_prog, nvram_slot);
				if(status == XSTATUS_OK)
				{
					*pVal = (XULONG)booked_prog.duration;
					*pVal *= 1000;
				}
				break;

			case E_XCATALOG_PROP_LOGICAL_CHANNEL:
				status = GetBookedProgram(&booked_prog, nvram_slot);
				if(status == XSTATUS_OK)
				{
				    /* Casted to XUSHORT*, as E_XCATALOG_PROP_LOGICAL_CHANNEL is of size XUSHORT.
                       Ref - ULive00671919.*/
					*((XUSHORT*)pVal) = booked_prog.pseudo_ch;
				}
				break;


			case E_XCATALOG_PROP_EVENT_STATUS:
				status = GetBookedProgram(&booked_prog, nvram_slot);
				if(status == XSTATUS_OK)
				{
					if(booked_prog.booking_status == BOOKED_PROGRAM_REMINDER_NOT_SENT)
					{
						*pVal = E_XEVENT_STAT_REMIND;
					}
					else if((booked_prog.booking_status == BOOKED_PROGRAM_REMINDER_SENT)||(booked_prog.booking_status == BOOKED_PROGRAM_REMINDER_ACCEPTED))
					{
						*pVal = E_XEVENT_STAT_REMINDED;
					}
					else
					{
						*pVal = E_XEVENT_STAT_ILLEGAL;
					}
				}
				break;

			case E_XCATALOG_PROP_RATING:
				status = GetBookedProgram(&booked_prog, nvram_slot);
				PSC_DEBUG_DBG((" PCATALOG_SetPropNumber nvram_slot= %d,booked_prog.rating = %d,status = %d ",nvram_slot,booked_prog.rating,status));
				if(status == XSTATUS_OK)
				{
				    /* Casted to XUCHAR*, as E_XCATALOG_PROP_RATING is of size XUCHAR. Ref - ULive00671919.*/
					*((XUCHAR*)pVal)  = booked_prog.rating;
				}
				break;

			case E_XCATALOG_PROP_GENRE:

			/********************
			VOD needs to be considered

				*********************/
				status = GetBookedProgram(&booked_prog, nvram_slot);
				if(status == XSTATUS_OK)
				{

					serv_ref.original_network_id = booked_prog.event_ref.original_network_id;
					serv_ref.transport_stream_id = booked_prog.event_ref.transport_stream_id;
					serv_ref.service_id = booked_prog.event_ref.service_id;

					event_extended_info.event_synopsis = event_synposis;
					event_extended_info.event_title = event_title;
					event_extended_info.event_title_length = EPGE_NV_MAX_EVENT_NAME_SIZE + 1;
					event_extended_info.event_synopsis_length = MAX_SYNOPSIS_SIZE;


					APIPfCommenceEventPFEnquiry();
					status = APIPfEventContent(&(booked_prog.event_ref), &ev_content, &ev_nibbles);

					if(status == XSTATUS_OK)
					{
						event_extended_info.event_genre = ev_content;
					}

					APIPfFinishEventPFEnquiry();

					PSC_DEBUG_DBG((" PSCLITE_GetPropNumber::APIPfEventContent::ev_content = %d status = %d ",ev_content,status));
					PSC_DEBUG_DBG((" PSCLITE_GetPropNumber::APIPfEventContent::ev_nibbles = %d ",ev_nibbles));

					if(status != XSTATUS_OK)
					{
						/* Considering only normal case,fetching it from core..  */
						status = APIGetExtendedEventInfo(&serv_ref, booked_prog.event_ref.event_id, &event_extended_info);
					}

					/* Sometimes during bootup, status other than XSTATUS_OK is recieved and so is returned, which leaves parental rating missing.
					In order to fix this problem we should pass XSTATUS_OK with pVal = 0*/
					if(status == XSTATUS_OK)
					{
					    /* Casted to XUCHAR*, as E_XCATALOG_PROP_GENRE is of size XUCHAR. Ref - ULive00671919.*/
						*((XUCHAR*)pVal)  = event_extended_info.event_genre;
					}
					else
					{
						status = XSTATUS_OK;
						*((XUCHAR*)pVal) = 0;
					}

				}
				break;

			case E_XCATALOG_PROP_FLAGS:
				status = GetBookedProgram(&booked_prog, nvram_slot);
				PSC_DEBUG_DBG((" PCATALOG_SetPropNumber nvram_slot= %d,booked_prog.content = %d,status = %d ",nvram_slot,booked_prog.content,status));
				if(status == XSTATUS_OK)
				{
					*pVal = booked_prog.content;
				}


				break;


			case E_XCATALOG_PROP_PRIORITY:
				/*Hard code it as it is the value in case of XTV interfaces*/

				/*--------------------Need to relook the priority value of this -----------------------*/
				*pVal = XTV_PRIORITY;
				status = XSTATUS_OK;
				break;


			case E_XCATALOG_PROP_BOOKING_TYPE:
				status = GetBookedProgram(&booked_prog, nvram_slot);
				if((status == XSTATUS_OK) && (booked_prog.booking_flags == BOOKING_TYPE_REMOTE_BOOK_REMIND))
				{
					*pVal = (XULONG)F_XBOOKING_TYPE_REMBOOK;
				}
				else
				{
					*pVal = F_XBOOKING_TYPE_EXPLICIT;
				}
				status = XSTATUS_OK;
				break;


			case E_XCATALOG_PROP_EXPIRATION_TIME:
				if(nvram_slot >= FIRST_NVRAM_PPV_SLOT)
				{
					status = f_nvramGetData(PPV_CARD_SLOT_NUM,(nvram_slot - FIRST_NVRAM_PPV_SLOT),(void*)&slot_number);
					if(( slot_number!= PSC_CARD_SLOT_INVALID ) && (slot_number!= PSC_ILLEGAL_PPV_SLOT) && (status == XSTATUS_OK))
					{
						status = APICaReadCardSlot(CA_ACCOUNT_SLOT_PPV,
								(TAG)(ULONG)slot_number,
							(void *)(&ippv_acc_data),
							TYPE_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID,
							(void *)&(purchase_id_extra_data));
						status |= APICaEventReadAccountSlotByTag(CA_ACCOUNT_SLOT_PPV,
							(TAG)(ULONG)booked_prog.ppv_slot,
							(void *)&ippv_acc_data,
							(void *)&purchase_id_extra_data);

						if(status ==XSTATUS_OK)
						{
							*pVal = ippv_acc_data.expiration_date;
						}
						else if (status == GCA_CARD_ERROR)
						{
						    status = f_nvramGetData(PPV_EXPIRATION_DATE,(nvram_slot - FIRST_NVRAM_PPV_SLOT),(void*)&expiration_date);
						    if (status == XSTATUS_OK)
						    {
						        *pVal = expiration_date;
						    }
						    else
						    {
						        *pVal = 0;
						        status = XSTATUS_OK;
						    }
						}
					}
				}
				else
				{
				    /* Always it should return status OK for Non-PPV event*/
                    *pVal = 0;
                    status = XSTATUS_OK;
				}
				break;

			case E_XCATALOG_PROP_PURCHASE_TAG:
				status = GetBookedProgram(&booked_prog, nvram_slot);
				if(status == XSTATUS_OK)
				{
					*pVal = (XULONG)booked_prog.ppv_slot;
				}
				break;

			case E_XCATALOG_PROP_REMINDER_SHOWN:
				status = GetBookedProgram(&booked_prog, nvram_slot);
				if(status == XSTATUS_OK)
				{
					/* If the reminder has been accepted, return TRUE else return FALSE */
					if(booked_prog.booking_status == BOOKED_PROGRAM_REMINDER_ACCEPTED)
					{
						*pVal = XTRUE;
					}
					else if((booked_prog.booking_status == BOOKED_PROGRAM_REMINDER_SENT)||(booked_prog.booking_status == BOOKED_PROGRAM_REMINDER_NOT_SENT))
					{
						*pVal = XFALSE;
					}

				}

				break;
			case E_XCATALOG_PROP_STREAM_DEFINITION_TYPE:
				status = GetBookedProgram(&booked_prog, nvram_slot);
				if (status == XSTATUS_OK)
				{
					serv_ref.original_network_id = booked_prog.event_ref.original_network_id;
					serv_ref.transport_stream_id = booked_prog.event_ref.transport_stream_id;
					serv_ref.service_id = booked_prog.event_ref.service_id;
					status = f_getServTypeFromServRef(&serv_ref, &serv_type);
					if (status == XSTATUS_OK)
					{
						if (serv_type == SRVC_TYPE_AVC_HD_DIGITAL_TV)
						{
							*pVal = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
						}
                        else if (serv_type ==  SRVC_TYPE_3D_HD_DIGITAL_TV)
                        {
                            *pVal = XSTREAM_DEFINITION_TYPE_VIDEO_3D;
                        }
						else
						{
							*pVal = XSTREAM_DEFINITION_TYPE_VIDEO_SD;
						}
					}
				}
				break;

            case E_XCATALOG_PROP_SERVICE_TYPE:
                status = GetBookedProgram(&booked_prog, nvram_slot);
                if (status == XSTATUS_OK)
                {
                    serv_ref.original_network_id = booked_prog.event_ref.original_network_id;
                    serv_ref.transport_stream_id = booked_prog.event_ref.transport_stream_id;
                    serv_ref.service_id = booked_prog.event_ref.service_id;
                    status = f_getServTypeFromServRef(&serv_ref, &serv_type);
                    if (status == XSTATUS_OK)
                    {
                        *pVal = (XULONG)serv_type;
                    }
                }
                break;

                /*ULive01728156*/
            case E_XCATALOG_PROP_REMINDER_BOOKING_STATUS:
                status = GetBookedProgram(&booked_prog, nvram_slot);
                if(status == XSTATUS_OK)
                {
                    if(booked_prog.booking_status == BOOKED_PROGRAM_REMINDER_NOT_SENT)
                    {
                        *pVal = E_XREMINDER_BOOKING_STATUS_TO_REMIND;
                    }
                    else if((booked_prog.booking_status == BOOKED_PROGRAM_REMINDER_SENT)
                        ||(booked_prog.booking_status == BOOKED_PROGRAM_REMINDER_ACCEPTED))
                    {
                        *pVal = E_XREMINDER_BOOKING_STATUS_REMINDED;
                    }
                    else
                    {
                        *pVal = E_XREMINDER_BOOKING_STATUS_ILLEGAL;
                    }
                }
                break;

            default:
                PSC_DEBUG_DBG((" PSCLITE_GetPropNumber : Property Not Supported : prop_num = %d",prop_num));
                /*user has asked for some invalid parameter...so return OK just dont hinder in to flow.*/
                status = XSTATUS_OK;
                break;
            }
        }
	}
	else
	{
		/*Property is dummy so just return OK*/
		status = XSTATUS_OK;
	}

	PSC_EXIT_DBG(("EXITING PSCLITE_GetPropNumber status = %d ",status));

	return status;
}



/*******************************************************************************
 *
 *  Function Name : PCATALOG_GetPropNumber
 *  Description   :    Retrieves a numeric property for the specified program.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[in] xProg_handle   The handle for the program
	 		    :param[in] prop_num      The property to get.
	 		    :param[out] pVal         The value of the given property.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_GetPropNumber(
							   _in_  XCATHANDLE     Xcat_handle,
							   _in_  XPROGHANDLE xProg_handle,
							   _in_  XCATALOG_PROP prop_num,
							   _out_ XULONG         *pVal)
{

	XSTATUS status = XSTATUS_ERROR;
	USHORT catalogId = PSC_ILLEGAL_CATALOG_ID;
	BOOLEAN is_found = FALSE;
	USHORT nvram_slot = 0;

	PSC_ENTRY_DBG((" PCATALOG_GetPropNumber "));

	if((Xcat_handle != XCATHANDLE_ILLEGAL)&&(xProg_handle != XPROGHANDLE_ILLEGAL))
	{
		GetCatalogID(Xcat_handle,&catalogId);

		if(catalogId != PSC_ILLEGAL_CATALOG_ID)
		{
			nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_handle);

			PSC_DEBUG_DBG((" PCATALOG_GetPropNumber::FindNvramSlotInCatalog::nvram_slot = %d ",nvram_slot));

			is_found = FindNvramSlotInCatalog( catalogId,nvram_slot );
			if(is_found)
			{
				status = PSCLITE_GetPropNumber(Xcat_handle,NVRAM_SLOT_TO_PROG_HANDLE(nvram_slot),prop_num,pVal);
			}
		}
	}

	PSC_EXIT_DBG(("EXITING PCATALOG_GetPropNumber status = %d ",status));

	return status;

}



XSTATUS PSCLITE_GetPropBool(_in_ XCATHANDLE Xcat_handle,_in_ XPROGHANDLE xProg_handle,_in_ XCATALOG_PROP prop_num,XBOOL *pVal)
{
	XSTATUS status = XSTATUS_ERROR;
	NVRAM_BOOKED_PROGRAM booked_prog = {0};
	USHORT nvram_slot = 0;
	CA_IPPV_ACCOUNT_SLOT_DATA		ippv_acc_data;
	CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID	purchase_id_extra_data;
	UBYTE slot_number = 0;
	SERVICE_REF serv_ref = {0};
	UBYTE serv_type =0;

	PSC_ENTRY_DBG((" PSCLITE_GetPropBool "));

	if(!isGetPropertyStubbed(prop_num))
	{
		if(Xcat_handle != XCATHANDLE_ILLEGAL)
		{
			nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_handle);

			switch(prop_num)
			{

			case E_XCATALOG_PROP_CANCELLED:
				status = GetBookedProgram(&booked_prog, nvram_slot);
				if(status == XSTATUS_OK)
				{
					if(booked_prog.booking_status == BOOKED_ILLEGAL_BOOKING_STATUS)
					{
						*pVal = XTRUE;
					}
					else
					{
						*pVal = XFALSE;
					}

				}

				break;

			case E_XCATALOG_PROP_DISAPPEARED:
				*pVal = XFALSE;
				status = XSTATUS_OK;

				break;


			case E_XCATALOG_PROP_STRATEGY_RECORD:
				*pVal = XFALSE;
				status = XSTATUS_OK;
				break;

			case E_XCATALOG_PROP_STRATEGY_REMIND:
				status = GetBookedProgram(&booked_prog, nvram_slot);

				/*Check whether the reminder is being set as autotune that means there is a reminder being set so even in case
				of BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND return true*/

				PSC_DEBUG_DBG((" PSCLITE_GetPropBool::booked_prog.booking_flags = %d ",booked_prog.booking_flags));

				if((status == XSTATUS_OK)&&((booked_prog.booking_flags == BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND)||(booked_prog.booking_flags == BOOKING_TYPE_SCHEDULE_REMIND)
				    ||(booked_prog.booking_flags == BOOKING_TYPE_REMOTE_BOOK_REMIND)))
				{
					*pVal = XTRUE;
				}
				else
				{
					*pVal = XFALSE;
				}
				PSC_DEBUG_DBG((" PSCLITE_GetPropBool::*pVal = %d ",*pVal));
				break;

			case E_XCATALOG_PROP_MANUAL_RECORD:
				*pVal = XFALSE;
				status = XSTATUS_OK;
				break;

			case E_XCATALOG_PROP_AUTO_TUNE:
				status = GetBookedProgram(&booked_prog,nvram_slot);
				if(status == XSTATUS_OK)
				{
					if(booked_prog.booking_flags == BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND)
					{
						*pVal = XTRUE;
					}
					else
					{
						*pVal = XFALSE;
					}
				}
				break;

			case E_XCATALOG_PROP_TEMP:
				status = GetBookedProgram(&booked_prog,nvram_slot);
				if(status == XSTATUS_OK)
				{
					*pVal = booked_prog.commited;
				}
				break;

			case E_XCATALOG_PROP_CA_VIEWED:
				if(nvram_slot >= FIRST_NVRAM_PPV_SLOT)
				{
					/* Get the ppv slot from NVRAM*/
					status = f_nvramGetData(PPV_CARD_SLOT_NUM,(nvram_slot - FIRST_NVRAM_PPV_SLOT),(void*)&slot_number);
					if((slot_number!= PSC_CARD_SLOT_INVALID)&&(slot_number!= PSC_ILLEGAL_PPV_SLOT) && (status == XSTATUS_OK))
					{
					/*Get the viewed status from CA */
					status = APICaReadCardSlot(CA_ACCOUNT_SLOT_PPV,
							(TAG)(ULONG)slot_number,
						(void *)(&ippv_acc_data),
						TYPE_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID,
						(void *)&(purchase_id_extra_data));
					status |= APICaEventReadAccountSlotByTag(CA_ACCOUNT_SLOT_PPV,
						(TAG)(ULONG)booked_prog.ppv_slot,
						(void *)&ippv_acc_data,
						(void *)&purchase_id_extra_data);

					if(status ==XSTATUS_OK)
					{
						*pVal = ippv_acc_data.viewed;
						}
					}
				}
				break;
			case E_XCATALOG_PROP_RADIO_SERVICE:
				status = GetBookedProgram(&booked_prog, nvram_slot);
				if (status == XSTATUS_OK)
				{
					serv_ref.original_network_id = booked_prog.event_ref.original_network_id;
					serv_ref.transport_stream_id = booked_prog.event_ref.transport_stream_id;
					serv_ref.service_id = booked_prog.event_ref.service_id;
					status = f_getServTypeFromServRef(&serv_ref, &serv_type);
					if (status == XSTATUS_OK)
					{
						if (serv_type == SRVC_TYPE_DIGITAL_RADIO ||
							serv_type == SRVC_TYPE_FM_RADIO)
						{
							*pVal = XTRUE;
						}
						else
						{
							*pVal = XFALSE;
						}
					}
				}
				break;

			/*ULive00636515 always return true for this catelog property in case of reminder booking*/
			case E_XCATALOG_PROP_IS_EPG_PROPS_UPDATED:
					*pVal = XTRUE;
					status = XSTATUS_OK;
				break;

            case E_XCATALOG_PROP_IPPV:
                status = GetBookedProgram(&booked_prog, nvram_slot);
                if (status == XSTATUS_OK)
                {
                    if(IsValidPurchaseSlot(booked_prog.ppv_slot)== TRUE)
                    {
                        *pVal = XTRUE;
                    }
                    else
                    {
                        *pVal = XFALSE;
                    }
                }
                break;

			default:
				PSC_DEBUG_DBG((" PSCLITE_GetPropBool : Property Not Supported : prop_num = %d",prop_num));
				/*user has asked for some invalid parameter...so return OK just dont hinder in to flow.*/
				status = XSTATUS_OK;
				break;

			}
		}
	}
	else
	{
		/*Property is dummy so just return OK*/
		status = XSTATUS_OK;
	}

	PSC_EXIT_DBG(("EXITING PSCLITE_GetPropBool status = %d ",status));
	return status;
}

/*******************************************************************************
 *
 *  Function Name : PCATALOG_GetPropBool
 *  Description   :    Retrieves a Boolean property for the specified program.
 *
 *  Parameters    :param[in] Xcat_handle       The handle for the catalog.
 			    :param[in] xProg_handle   The handle for the program
	 		    :param[in] prop_num      The property to get.
	 		    :param[out]pVal         The value of the given property.
 *  Changes       :
 *  Returns       : XSTATUS_OK             Upon successful completion.
 * 			  :Other #XSTATUS value if an error occurred.
 *
 ******************************************************************************/

XSTATUS PCATALOG_GetPropBool (
							  _in_  XCATHANDLE     Xcat_handle,
							  _in_  XPROGHANDLE xProg_handle,
							  _in_  XCATALOG_PROP prop_num,
							  _out_ XBOOL          *pVal)
{
	XSTATUS status = XSTATUS_ERROR;
	USHORT catalogId = PSC_ILLEGAL_CATALOG_ID;
	BOOLEAN is_found = FALSE;
	USHORT nvram_slot = 0;

	PSC_ENTRY_DBG((" PCATALOG_GetPropBool "));

	if((Xcat_handle != XCATHANDLE_ILLEGAL)&&(xProg_handle != XPROGHANDLE_ILLEGAL))
	{
		GetCatalogID(Xcat_handle,&catalogId);

		if(catalogId != PSC_ILLEGAL_CATALOG_ID)
		{
			nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(xProg_handle);

			PSC_DEBUG_DBG((" PCATALOG_GetPropBool::FindNvramSlotInCatalog::nvram_slot = %d ",nvram_slot));

			is_found  = FindNvramSlotInCatalog( catalogId,nvram_slot );
			if(is_found)
			{
				status = PSCLITE_GetPropBool( Xcat_handle,NVRAM_SLOT_TO_PROG_HANDLE(nvram_slot),prop_num,pVal);
			}
		}
	}



	PSC_EXIT_DBG(("EXITING PCATALOG_GetPropBool status = %d ",status));

	return status;

}


XSTATUS PCATALOG_Unlock (_in_ XCATHANDLE Xcat_handle)
{
	XSTATUS xstatus = XSTATUS_OK;
	
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
	OS_STATUS   os_stat = OS_NO_ERR;
	USHORT 	tid = 0;

	if(NULL != f_semaphore)
	{
		tid = (USHORT)OSGetTaskID();

		if(tid == f_holding_thread)/*Check if the current task has the lock*/
		{
			f_lock_count--; /*Decrement the count*/

			if(f_lock_count == 0)
			{
				f_holding_thread = ILLEGAL_THREAD_ID; /*Reset the holding thread*/
				os_stat = OSSemPost(f_semaphore); /*Post the semphore*/
				
				if(OS_NO_ERR != os_stat)
				{
					xstatus = XSTATUS_ERROR;
				}
			}
		}
		else
		{
			xstatus = XSTATUS_ERROR;
		}
	}
	else
	{
		xstatus = XSTATUS_ERROR;
	}
#endif

	return xstatus;
}

XSTATUS PCATALOG_SetClient(_in_ XCATHANDLE catHandle, _in_ XCLIENT_ID clientId)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_GetClient(_in_ XCATHANDLE catHandle ,_out_ XCLIENT_ID *pClientId)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_AddManualItem (_in_  XCATHANDLE        Xcat_handle,_out_ XPROGHANDLE    *xProg_handle ,_in_  XLOCATOR_EVENT    *pEvent_ref ,_in_  XTIME *pTime ,_in_  XDURATION duration,_in_  XBOOKING_STRATEGY strategy,_in_  XRECORD_MAN_FREQUENCY Frequency)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_AddItemFromRB (_in_ XCATHANDLE Xcat_handle,_in_ XPROGHANDLE xProg_handle,	_out_ XPROGHANDLE *pNew_prog_handle)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_AddIpProgramItem (_in_  XCATHANDLE			Xcat_handle,_out_ XPROGHANDLE		*xProg_handle,_in_  XLOCATOR_IP_PROGRAM    *pIp_program,_in_  XIP_PROGRAM_BOOKING_PARAMS *pBooking_params )
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_StartProcess ( _in_ XCATHANDLE     Xcat_handle,_in_ XPROGHANDLE xProg_handle)
{
	return XSTATUS_OK;
}



XSTATUS PCATALOG_FinishProcessAll (_in_ XCATHANDLE Xcat_handle, _in_ XBOOL do_commit)
{
	return XSTATUS_OK;
}

XSTATUS PCATALOG_FreeProgramHandle (_in_ XCATHANDLE     Xcat_handle,_in_ XPROGHANDLE xProg_handle )
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_SetFilterData ( _in_ XCATHANDLE Xcat_handle,_in_ XULONG data)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_GetFilterData ( _in_  XCATHANDLE  Xcat_handle,_out_ XULONG *pData)
{
	return XSTATUS_OK;
}

XSTATUS PCATALOG_VIEW_AddFilterParamString( _in_ XCATHANDLE Xcat_handle,_in_ XCATALOG_FILTER_PARAM filter_param,_in_ const XUCHAR*  filter_param_str ,_in_ XBOOL is_last)
{
	return XSTATUS_OK;
}



XSTATUS PCATALOG_VIEW_AddFilterParamUlong(	_in_ XCATHANDLE Xcat_handle,_in_ XCATALOG_FILTER_PARAM filter_param,_in_ XULONG  filter_param_ulong,_in_ XBOOL is_last)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_VIEW_AddFilterParamBool(	_in_ XCATHANDLE Xcat_handle,_in_ XCATALOG_FILTER_PARAM filter_param,_in_ XBOOL filter_param_bool,_in_ XBOOL is_last)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_VIEW_RemoveFilterParam(_in_ XCATHANDLE Xcat_handle,_in_ XCATALOG_FILTER_PARAM filter_param,_in_ XBOOL is_last)
{
	return XSTATUS_OK;
}




XSTATUS PCATALOG_FindByIpProgramLoc(_in_  XCATHANDLE		Xcat_handle,_in_  XLOCATOR_IP_PROGRAM	*pIp_program,_out_ int				*pNum_items_found,_out_ XPROGHANDLE		*xProg_handle)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_FindByPropSubstring(_in_ XCATHANDLE		Xcat_handle,
									 _out_ XPROGHANDLE	*xProg_handle,
									 _in_ XCATALOG_PROP	prop_num,
									 _in_ XUCHAR			*pSub_string,
									 _in_ XPROGHANDLE	prev_prog_handle,
									 _in_ XCATALOG_SUBSTRING_SEARCH_FLAGS	flags)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_FindByPropMatchString(_in_ XCATHANDLE		Xcat_handle,
									   _out_ XPROGHANDLE	*xProg_handle,
									   _out_ XCATALOG_STRING_SEARCH_RESULT *match ,
									   _in_ XCATALOG_PROP	prop_num,
									   _in_ XUCHAR			*pMatch_string,
									   _in_ XPROGHANDLE	prev_prog_handle,
									   _in_ XCATALOG_SUBSTRING_SEARCH_FLAGS	flags)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_FindRecordingByDest(
									 _in_  XCATHANDLE     Xcat_handle,
									 _in_  XLOCATOR 		 *pDest,
									 _out_ int            *pNum_items_found,
									 _out_ XPROGHANDLE    *xProg_handle)
{
	return XSTATUS_OK;
}

XSTATUS PCATALOG_FindByFileNameAll(
                                    _in_  XCATHANDLE     cat_handle,
                                    _in_  XUCHAR*        pFileName,
                                    _out_ XULONG         *pNum_items_found,
                                    _out_ XPROGHANDLE    *pProg_handle)
{
    return XSTATUS_OK;
}

XSTATUS PCATALOG_GetPropertyInfo (
								  _in_  XCATHANDLE             Xcat_handle,
								  _in_ XCATALOG_PROP prop_num,
								  _out_ XUSHORT *pNum_items,
								  _out_ XPROP_TYPE *pProp_type)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_SetPropChar(
							 _in_ XCATHANDLE     Xcat_handle,
							 _in_ XPROGHANDLE xProg_handle,
							 _in_ XCATALOG_PROP prop_num,
							 _in_ XUCHAR         val)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_SetPropShort(
							  _in_ XCATHANDLE     Xcat_handle,
							  _in_ XPROGHANDLE xProg_handle,
							  _in_ XCATALOG_PROP prop_num,
							  _in_ XUSHORT         val)
{
	return XSTATUS_OK;
}

XSTATUS PCATALOG_SetPropLong(
							 _in_ XCATHANDLE     Xcat_handle,
							 _in_ XPROGHANDLE xProg_handle,
							 _in_ XCATALOG_PROP prop_num,
							 _in_ XULONG         val)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_SetPropXI64(
							 _in_ XCATHANDLE     Xcat_handle,
							 _in_ XPROGHANDLE xProg_handle,
							 _in_ XCATALOG_PROP  prop_num,
							 _in_ XI64* pVal)
{
	return XSTATUS_OK;
}

XSTATUS PCATALOG_GetPropChar(
							 _in_  XCATHANDLE     Xcat_handle,
							 _in_  XPROGHANDLE xProg_handle,
							 _in_  XCATALOG_PROP prop_num,
							 _out_ XUCHAR         *pVal)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_GetPropShort(
							  _in_  XCATHANDLE     Xcat_handle,
							  _in_  XPROGHANDLE xProg_handle,
							  _in_  XCATALOG_PROP prop_num,
							  _out_ XUSHORT         *pVal)
{
	return XSTATUS_OK;
}

XSTATUS PCATALOG_GetPropLong(
							 _in_  XCATHANDLE		Xcat_handle,
							 _in_  XPROGHANDLE		xProg_handle,
							 _in_  XCATALOG_PROP	prop_num,
							 _out_ XULONG			*pVal)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_GetPropXI64 (
							  _in_ XCATHANDLE Xcat_handle,
							  _in_ XPROGHANDLE xProg_handle,
							  _in_ XCATALOG_PROP prop_num,
							  _out_ XI64 *pVal)
{
	return XSTATUS_OK;
}

XSTATUS PCATALOG_IsPropInitialized(
								   _in_  XCATHANDLE     Xcat_handle,
								   _in_  XPROGHANDLE xProg_handle,
								   _in_  XCATALOG_PROP prop_num,
								   _out_ XBOOL          *pVal)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_CopyProperties(XCATHANDLE Xcat_handle,
								XPROGHANDLE from_prog_handle,
								XPROGHANDLE to_prog_handle,
								XCATALOG_COPY_PROP_OPTIONS options)
{
	return XSTATUS_OK;
}

XSTATUS PCATALOG_RegisterConfirmDeletion(_in_ XCATALOG_CONFIRM_DELETION_FUNCTION  callback,  _in_ const XUCHAR * cb_name  , _out_ DELETE_CONFIRMATION_CB_HANDLE * cb_handle)
{
	return XSTATUS_OK;
}

XSTATUS PCATALOG_UnregisterConfirmDeletion(_in_ DELETE_CONFIRMATION_CB_HANDLE cb_handle)
{
	return XSTATUS_OK;
}

XSTATUS PCATALOG_ContinueDeletion(_in_ XCATHANDLE  Xcat_handle,
								  _in_ XPROGHANDLE xProg_handle)
{
	return XSTATUS_OK;
}

XSTATUS PCATALOG_GetProgramSizeInPercentage (
											 _in_  XCATHANDLE     Xcat_handle,
											 _in_  XPROGHANDLE xProg_handle,
											 _out_ XUCHAR         *pSize)
{
	return XSTATUS_OK;
}

XSTATUS PCATALOG_GetProgramSize (_in_  XCATHANDLE     Xcat_handle,
								 _in_  XPROGHANDLE xProg_handle,
								 _out_ XULONG         *pSize)
{
	return XSTATUS_OK;
}

XSTATUS PCATALOG_GetRealDuration(
								 _in_  XCATHANDLE     Xcat_handle,
								 _in_  XPROGHANDLE xProg_handle,
								 _out_ XDURATION      *pReal_duration)
{
	return XSTATUS_OK;
}

XSTATUS PCATALOG_GetNumSamePPVItems (
									 _in_ 	XCATHANDLE Xcat_handle,
									 _in_ 	XPROGHANDLE xProg_handle,
									 _out_ 	XULONG *pNum_items)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_SetMultiEventPPV (XCATHANDLE Xcat_handle _in_,
								   XPROGHANDLE xProg_handle _in_,
								   XDURATION corrected_grace_period _in_)
{
	return XSTATUS_OK;
}

XSTATUS PCATALOG_GetGuardTimeState (
									_in_ XCATHANDLE Xcat_handle,
									_in_ XPROGHANDLE xProg_handle,
									_out_ XCATALOG_GUARD_TIME *pProgram_guard_time)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_GetSubtotalSizeinKB (
									  _in_ XCATHANDLE     Xcat_handle,
									  _in_ XPROGHANDLE xProg_handle,
									  _out_ XULONG        *pAggregate_capacity)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_ApproxedFreeDisk (
								   _in_  XCATHANDLE Xcat_handle,
								   _in_  XBOOL      addDeleted,
								   _in_  XBOOL      removeBooked,
								   _out_ XULONG     *pSize)
{
	return XSTATUS_OK;

}


XSTATUS PCATALOG_GetLastCopyIndex (
								   _in_  XCATHANDLE Xcat_handle,
								   _out_ XUCHAR     *pLastIndex)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_CreateTestRecordings(XCATHANDLE Xcat_handle,
									  XUCHAR *event_prefix ,
									  XUCHAR *file_prefix  ,
									  XULONG *num_records  ,
									  XULONG *recording_size,
									  XULONG quota_type,
									  XULONG file_type,
									  XEVENT_STATUS event_status)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_SkipPointGetNum(
								 _in_  XCATHANDLE     Xcat_handle,
								 _in_  XPROGHANDLE xProg_handle,
								 _out_ XULONG         *pNumPoints)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_SkipPointGet(
							  _in_ XCATHANDLE     Xcat_handle,
							  _in_ XPROGHANDLE xProg_handle,
							  _in_ XULONG         item_index,
							  _out_ XDURATION     *pDuration )
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_SkipPointRemove(_in_ XCATHANDLE     Xcat_handle,
								 _in_ XPROGHANDLE xProg_handle,
								 _in_ XULONG         item_index)
{
	return XSTATUS_OK;
}

XSTATUS PCATALOG_SkipPointAdd(
							  _in_ XCATHANDLE     Xcat_handle,
							  _in_ XPROGHANDLE xProg_handle,
							  _in_ XDURATION      current)
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_SkipPointGetNext(
								  _in_ XCATHANDLE      Xcat_handle,
								  _in_  XPROGHANDLE xProg_handle,
								  _in_  XDURATION      current,
								  _out_ XDURATION      *pOffset ,
								  _out_ XLONG          *pPoint_index )
{
	return XSTATUS_OK;
}


XSTATUS PCATALOG_SkipPointGetPrevious(
									  _in_  XCATHANDLE     Xcat_handle,
									  _in_  XPROGHANDLE xProg_handle,
									  _in_  XDURATION      current,
									  _out_ XDURATION      *pOffset,
									  _out_ XLONG          *pPoint_index)
{
	return XSTATUS_OK;
}

XSTATUS PCATALOG_IsCACompatible(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XBOOL          *is_compatible )
{
	*is_compatible = FALSE;
	return XSTATUS_OK;
}

XSTATUS PCATALOG_FindAllTranscodeBookings(
    _in_  XCATHANDLE  cat_handle,
    _in_  XPROGHANDLE prog_handle,
    _out_ int         *pNum_items_found,
    _out_ XPROGHANDLE *pProg_handle)
{
    *pNum_items_found = 0;
    return XSTATUS_OK;
}

/*
This Function is registered with the default handler; Now for every tick second it will be called and next reminder will be sent if its time;next expired event will be removed from the
catalog.In case of PPV it will be just removed from the catalog (not from NVRAM).so that it can be used for PPV_HIOSTORY.

  In case of normal events we will remove it from catalog as well from Nvram.
*/


XSTATUS PSCLITE_SecondHandler(void)
{
	ReminderHandler();
	EventExpiryHandler();
	return STATUS_CONTINUE;
}


/*********************************************END REMINDER AND EVENT EXPIRY HANDLING*************************************/


static void
PC_EventRefToDvbEventRef(const MW_EVENT_REF      *p_mw_event_ref,
						DVB_EVENT_REF     *p_dvb_event_ref)
{
	p_dvb_event_ref->service_id             = p_mw_event_ref->service_id;
	p_dvb_event_ref->transport_stream_id    = p_mw_event_ref->transport_stream_id;
	p_dvb_event_ref->original_network_id    = p_mw_event_ref->original_network_id;
	p_dvb_event_ref->event_id               = p_mw_event_ref->event_id;
}



static STATUS
PC_XLocatorEventRead(const XLOCATOR_EVENT   *p_xloc_event,
				  XBOOL             *p_valid_event_id,
				  DVB_EVENT_REF     *p_dvb_event_ref)
{
	XSTATUS xstatus = XSTATUS_PARAM_ERROR;
	MW_EVENT_REF mw_event_ref;

	if (p_dvb_event_ref != NULL)
	{
		xstatus = XMW_LOCATOR_EVENT_Read(p_xloc_event,
			p_valid_event_id,
			&mw_event_ref);

		if (xstatus == XSTATUS_OK)
		{
			PC_EventRefToDvbEventRef(&mw_event_ref, p_dvb_event_ref);
		}
	}

	return xstatus;

}

static void
PC_DvbEventRefToMwEventRef(const DVB_EVENT_REF     *p_dvb_event_ref,
						MW_EVENT_REF     *p_mw_event_ref)
{
	p_mw_event_ref->event_id            = p_dvb_event_ref->event_id;
	p_mw_event_ref->original_network_id = p_dvb_event_ref->original_network_id;
	p_mw_event_ref->transport_stream_id = p_dvb_event_ref->transport_stream_id;
	p_mw_event_ref->service_id          = p_dvb_event_ref->service_id;
}

static STATUS
PC_XLocatorEventMake(XBOOL                valid_event_id,
				  const DVB_EVENT_REF     *p_dvb_event_ref,
				  XLOCATOR_EVENT          *p_xloc_event)
{
	XSTATUS xstatus = XSTATUS_PARAM_ERROR;
	MW_EVENT_REF mw_event_ref;

	if (p_dvb_event_ref != NULL)
	{
		PC_DvbEventRefToMwEventRef(p_dvb_event_ref, &mw_event_ref);

		xstatus = XMW_LOCATOR_EVENT_Make(valid_event_id,
			mw_event_ref,
			p_xloc_event);
	}

	return (xstatus);
}

static void	PSCAddTime(_in_out_ NDS_TIME *date_time, LONG secs)
{

	PSC_DEBUG_DBG(("Pcatalog PSCAddTime date_time->mjd = %d",date_time->mjd));
	PSC_DEBUG_DBG((" Pcatalog PSCAddTime date_time->mutc = %lu ",date_time->mutc));
	PSC_DEBUG_DBG((" Pcatalog PSCAddTime date_time->mutc = %ld ",secs));

	APIAddSecondsToNdsTime(date_time, secs);


}

/**************************************************GET FUNCTION****************************************************/


static XSTATUS GetBookedProgram(NVRAM_BOOKED_PROGRAM* booked_prog, USHORT	nvram_slot)
{
	XSTATUS status = XSTATUS_ERROR;


	if(f_out_bookprog_cache.prog_handle != nvram_slot)
	{
		status = f_nvramGetData(BOOKED_PROGRAM,nvram_slot,(void *)&f_out_bookprog_cache);

		PSC_DEBUG_DBG((" Pcatalog GetBookedProgram status = %d ",status));

		if(status != XSTATUS_OK)
		{
			f_out_bookprog_cache.prog_handle = XPROGHANDLE_ILLEGAL;
		}
	}
	else
	{
		PSC_DEBUG_DBG(("*************************USING CACHE***************************"));
		status = XSTATUS_OK;
	}
	memcpy(booked_prog, &f_out_bookprog_cache, sizeof(NVRAM_BOOKED_PROGRAM));


	return status;
}




static LONG CalculateTimeDiff(_in_ NDS_TIME ref_time, _in_ NDS_TIME act_time)
{
    LONG            difference          = 0             ;
    ULONG           time_ansi_1         = 0             ;
    ULONG           time_ansi_2         = 0             ;

    APINdsTimeToAnsiTimeType(&ref_time, &time_ansi_1);
    APINdsTimeToAnsiTimeType(&act_time, &time_ansi_2);

    /*  calculation of difference done in two steps to force conversion from */
    /*  unsigned to signed */
    difference = (LONG)time_ansi_1 - (LONG)time_ansi_2;

    return difference;

}




static void UpdateNextExpiringEvent()
{
	XSTATUS xstatus = XSTATUS_ERROR;
	NVRAM_BOOKED_PROGRAM booked_program = {0};
	USHORT catalog_item_index = 0;
	/*NDS_TIME currentTime = {0};*/
	NDS_TIME eve_end_time = {0};

	LONG time_diff = 0;

	PSC_DEBUG_DBG(("UpdateNextExpiringEvent"));

	if(f_main_catalog.numOfCataEntries > 0)
	{
		for( catalog_item_index = 0;catalog_item_index < f_main_catalog.numOfCataEntries;catalog_item_index++ )
		{
			PSC_DEBUG_DBG((" Pcatalog UpdateNextExpiringEvent f_main_catalog.progHandle[catalog_item_index].nvram_slot = %d ",f_main_catalog.progHandle[catalog_item_index].nvram_slot));
			xstatus = f_nvramGetData(BOOKED_PROGRAM,f_main_catalog.progHandle[catalog_item_index].nvram_slot,(void *)&booked_program);
			PSC_DEBUG_DBG((" Pcatalog UpdateNextExpiringEvent xstatus = %d ",xstatus));

			if(xstatus == XSTATUS_OK)
			{
				eve_end_time.mjd = booked_program.start_date;
				eve_end_time.mutc = booked_program.start_time;
				PSCAddTime(&eve_end_time, (LONG)booked_program.duration);

				if( f_nextExpiringEvent.expiringProgHandle != XPROGHANDLE_ILLEGAL)
				{
					time_diff = CalculateTimeDiff((f_nextExpiringEvent.eventEndTime),eve_end_time);

					PSC_DEBUG_DBG((" Pcatalog UpdateNextExpiringEvent time_diff = %d ",time_diff));

					if(time_diff > 0)
					{
						f_nextExpiringEvent.expiringProgHandle = f_main_catalog.progHandle[catalog_item_index].nvram_slot;
						f_nextExpiringEvent.eventEndTime.mjd = eve_end_time.mjd;
						f_nextExpiringEvent.eventEndTime.mutc = eve_end_time.mutc;
						if(IsValidPurchaseSlot(booked_program.ppv_slot) == TRUE)
						{
							f_nextExpiringEvent.isPPV = XTRUE;
						}
						else
						{
							f_nextExpiringEvent.isPPV = XFALSE;
						}
					}
				}
				else
				{
					f_nextExpiringEvent.expiringProgHandle = f_main_catalog.progHandle[catalog_item_index].nvram_slot;
					f_nextExpiringEvent.eventEndTime.mjd = eve_end_time.mjd;
					f_nextExpiringEvent.eventEndTime.mutc = eve_end_time.mutc;
					if(IsValidPurchaseSlot(booked_program.ppv_slot) == TRUE )
					{
						f_nextExpiringEvent.isPPV = XTRUE;
					}
					else
					{
						f_nextExpiringEvent.isPPV = XFALSE;
					}
				}
			}
		}
	}
	else
	{
		f_nextExpiringEvent.expiringProgHandle = XPROGHANDLE_ILLEGAL;
	}
}

/*	It is for getting the latest next reminder which needs to be sent to application on any update,like new event added,event deleted or if any reminder being sent.*/
static void UpdateNextRemindEvent()
{
	XSTATUS xstatus = XSTATUS_ERROR;
	USHORT catalog_item_index = 0;
	NVRAM_BOOKED_PROGRAM booked_program = {0};

	for(catalog_item_index=0,f_next_remind_event.prog_handle = XPROGHANDLE_ILLEGAL;(catalog_item_index<f_main_catalog.numOfCataEntries);catalog_item_index++)
	{
		PSC_DEBUG_DBG((" Pcatalog UpdateNextRemindEvent f_main_catalog.progHandle[catalog_item_index].nvram_slot = %d ",f_main_catalog.progHandle[catalog_item_index].nvram_slot));
		xstatus = f_nvramGetData(BOOKED_PROGRAM,f_main_catalog.progHandle[catalog_item_index].nvram_slot,(void *)&booked_program);
		PSC_DEBUG_DBG((" Pcatalog UpdateNextRemindEvent xstatus = %d,booked_program.commited = %d,booked_program.booking_status = %d ",xstatus,booked_program.commited,booked_program.booking_status));

		if(xstatus == XSTATUS_OK && booked_program.commited == XTRUE && booked_program.booking_status == BOOKED_PROGRAM_REMINDER_NOT_SENT)
		{
			memcpy(&f_next_remind_event, &booked_program, sizeof(NVRAM_BOOKED_PROGRAM));
			PSC_DEBUG_DBG((" Pcatalog UpdateNextRemindEvent f_main_catalog.progHandle[catalog_item_index].nvram_slot[%d] is updated the reminder  ",f_main_catalog.progHandle[catalog_item_index].nvram_slot));
			break;
		}
	}
}


static XSTATUS InitializeBookedProgramDataToDefault(NVRAM_BOOKED_PROGRAM *booked_program)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(booked_program != NULL)
    {
		booked_program->_inuse_and_checksum 				= (UBYTE)0;
        booked_program->booking_status						= PSC_ILLEGAL_BOOKING_STATUS;
        booked_program->event_ref.event_id					= PSC_ILLEGAL_EVENT_ID;
        booked_program->event_ref.service_id				= PSC_ILLEGAL_SERVICE_ID;
        booked_program->event_ref.transport_stream_id		= PSC_ILLEGAL_TRANSPORT_STREAM_ID;
        booked_program->event_ref.original_network_id		= PSC_ILLEGAL_ORIGINAL_NETWORK_ID;
        memset(booked_program->extra_data,0,EPGE_NV_MAX_EXTRA_DATA_NVRAM_BOOKED_PROGRAM);
        booked_program->pseudo_ch							= PSC_ILLEGAL_PSEUDO_CHANNEL;
        memset(booked_program->event_name,0,EPGE_NV_MAX_EVENT_NAME_SIZE);
        booked_program->content								= PSC_ILLEGAL_CONTENT;
        booked_program->rating								= PSC_ILLEGAL_RATING;
        booked_program->booking_flags						= PSC_ILLEGAL_BOOKING_FLAG;
        booked_program->start_date							= PSC_ILLEGAL_START_DATE;
        booked_program->start_time							= PSC_ILLEGAL_START_TIME;
        booked_program->duration							= PSC_ILLEGAL_DURATION;
        booked_program->ppv_slot							= PSC_ILLEGAL_PPV_SLOT;
        booked_program->currency_format_num					= PSC_ILLEGAL_CURRENCY_FORMAT_NUM;
        booked_program->price_value							= PSC_ILLEGAL_PRICE_VALUE;
        booked_program->prog_handle							= PSC_ILLEGAL_PROG_HANDLE;
        booked_program->commited							= (UBYTE)FALSE;
        xstatus = XSTATUS_OK;
    }

    return (xstatus);
}

static XSTATUS ResetBookedProgram(USHORT nvram_slot)
{
	XSTATUS xstatus = XSTATUS_ERROR;
	NVRAM_BOOKED_PROGRAM booked_program = {0};

	if(f_nvramPutData == NULL)
	{
		PSC_DEBUG_DBG(("ResetBookedProgram AppEngine Need to Register for Booking Services "));
	}
	else
	{
		InitializeBookedProgramDataToDefault(&booked_program);

		PSC_DEBUG_DBG((" Pcatalog ResetBookedProgram f_nvramPutData nvram_slot = %d  ",nvram_slot));

		xstatus = f_nvramPutData(BOOKED_PROGRAM,nvram_slot,(void *)&booked_program);
	}

	return xstatus;
}


static BYTE getFilterMaskFromFilterType(_in_ XFILTER_FUNC_TYPE filter_type)
{
	BYTE filter_mask = CATALOG_FILTER_MASK_ILLIGAL;

	switch(filter_type)
	{
	case E_XFILTER_NONE:
		filter_mask = CATALOG_FILTER_ALL_MASK;
		break;

	case E_XFILTER_REMIND:
	case E_XFILTER_BOOKED_CURR_RECORDING:
	case E_XFILTER_HIDDEN:
		filter_mask = CATALOG_FILTER_COMMIT_MASK;
		break;

	default:
		break;
	}


	return filter_mask;
}

/*
This function iterates through the catalog and finds out whether the event (if any) booked on this Nvram Slot, is a part of the Catalog corrsponding to the catalog_id passed as input.
*/
static BOOLEAN FindNvramSlotInCatalog( _in_ USHORT catalog_id,_in_ UBYTE nvram_slot )
{
	XUSHORT catalog_item_index = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
	BOOLEAN found = FALSE;

	if((catalog_id != PSC_ILLEGAL_CATALOG_ID) && (nvram_slot != PSC_ILLEGAL_NVRAM_SLOT))
	{
		catalog_item_index = f_catalogview[catalog_id].iterator.FindFirst((CATALOG_VIEW_P )&f_catalogview[catalog_id]);

		PSC_DEBUG_DBG(("Pcatalog FindNvramSlotInCatalog nvram_slot = %d , catalog_item_index = %d,f_main_catalog.progHandle[catalog_item_index].nvram_slot = %d ",nvram_slot,catalog_item_index,f_main_catalog.progHandle[catalog_item_index].nvram_slot));

		/*Iterate through the catalog and check if any nvram slot matches the nvram slot given as input */
		while(catalog_item_index != PSC_ILLEGAL_CATALOG_ITEM_INDEX)
		{
			if(f_main_catalog.progHandle[catalog_item_index].nvram_slot == nvram_slot)
			{
				found = TRUE;
				break;
			}
			catalog_item_index = f_catalogview[catalog_id].iterator.FindNext((CATALOG_VIEW_P )&f_catalogview[catalog_id]);
			PSC_DEBUG_DBG((" Pcatalog FindNvramSlotInCatalog catalog_item_index = %d ",catalog_item_index));
		}
	}
	return found;

}

static USHORT FindIndexInCatalog(_in_ USHORT catalog_id,_in_ XPROGHANDLE pProgHandle)
{

	XUSHORT catalog_item_index = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
	BOOLEAN is_prog_handle_found = FALSE;

	catalog_item_index = f_catalogview[catalog_id].iterator.FindFirst((CATALOG_VIEW_P )&f_catalogview[catalog_id]);

	PSC_DEBUG_DBG((" Pcatalog FindIndexInCatalog catalog_item_index = %d ",catalog_item_index));
	if(f_main_catalog.progHandle[catalog_item_index].nvram_slot == pProgHandle )
	{
		is_prog_handle_found = TRUE;
	}
	else
	{
		while((f_main_catalog.progHandle[catalog_item_index].nvram_slot != PSC_ILLEGAL_NVRAM_SLOT) && (pProgHandle != f_main_catalog.progHandle[catalog_item_index].nvram_slot))
		{
			catalog_item_index = f_catalogview[catalog_id].iterator.FindNext((CATALOG_VIEW_P )&f_catalogview[catalog_id]);

			PSC_DEBUG_DBG((" Pcatalog FindIndexInCatalog catalog_item_index = %d ",catalog_item_index));
			if(catalog_item_index == PSC_ILLEGAL_CATALOG_ITEM_INDEX)
			{
				break;
			}
			else if(f_main_catalog.progHandle[catalog_item_index].nvram_slot == pProgHandle)
			{
				is_prog_handle_found = TRUE;
				PSC_DEBUG_DBG((" Pcatalog FindIndexInCatalog nvram_slot = %d ",pProgHandle));
				break;
			}
		}
	}


	if(!is_prog_handle_found)
	{
		catalog_item_index = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
	}

	return catalog_item_index;

}

/*It updates the catalog view size,This function should be called whenever event is being added,deleted,commited etc.*/
static void UpdateCatalogViewSize(USHORT catalogId)
{

	if(catalogId < CATALOG_MAX_ID)
	{

		switch(f_catalogview[catalogId].filterMask)
		{
			case CATALOG_FILTER_UNCOMMIT_MASK:
				f_catalogview[catalogId].size = (f_main_catalog.numOfCataEntries - f_main_catalog.numOfCommitedItems);
				break;
			case CATALOG_FILTER_COMMIT_MASK:
				f_catalogview[catalogId].size = f_main_catalog.numOfCommitedItems;
				break;
			case CATALOG_FILTER_ALL_MASK:
				f_catalogview[catalogId].size = f_main_catalog.numOfCataEntries;
				break;
			default:
				break;
		}
	}


}

/*
Finds a free NON-PPV NVRAM slot.
returns XSTATUS_ERROR and
nvram_slot_num as PSC_ILLEGAL_NVRAM_SLOT if not found
*/
static STATUS GetFreeNvramSlot(_out_ UBYTE  *nvram_slot_num)
{
    STATUS               status = XSTATUS_ERROR;
    STATUS               booked_status           = XSTATUS_ERROR;
    NVRAM_BOOKED_PROGRAM booked_prog = { 0 };
    UBYTE                nvram_slot_to_use = 0;

	PSC_ENTRY_DBG(("\nPcatalog GetFreeNvramSlot "));

	if(nvram_slot_num!= NULL)
	{
		*nvram_slot_num= PSC_ILLEGAL_NVRAM_SLOT;

		/* Iterate through NON-PPV Slots and check if there is any free slot */
		for (nvram_slot_to_use = 0; nvram_slot_to_use < FIRST_NVRAM_PPV_SLOT; nvram_slot_to_use++)
		{
			booked_status = f_nvramGetData(BOOKED_PROGRAM,(USHORT)nvram_slot_to_use,(void *)&booked_prog);
			PSC_DEBUG_DBG((" Pcatalog : GetFreeNvramSlot : f_nvramGetData : nvram_slot_to_use = %d booked_status = %d ",nvram_slot_to_use,booked_status));

			if((booked_prog.prog_handle == PSC_ILLEGAL_PROG_HANDLE) || (XSTATUS_OK != booked_status))
			{
				*nvram_slot_num = nvram_slot_to_use;
				status = XSTATUS_OK;
				PSC_DEBUG_DBG((" Pcatalog : GetFreeNvramSlot : FREE SLOT FOUND : nvram_slot_to_use = %d ",nvram_slot_to_use));
				break;
			}
		}
	}

    PSC_EXIT_DBG(("Pcatalog GetFreeNvramSlot *nvram_slot_num = %d ",*nvram_slot_num));

    return (status);
}




/*****************************************START TIME************************************************************/


static USHORT StartTimeFindFirst(CATALOG_VIEW_P CV)
{
	USHORT catalog_item_index = 0;
	CATALOG_VIEW *catalog_view = NULL;
	BOOLEAN found = FALSE;


	if(CV != NULL)
	{
		catalog_view = (CATALOG_VIEW *)CV;
		for(catalog_item_index = 0;catalog_item_index < f_main_catalog.numOfCataEntries; catalog_item_index++)
		{
			PSC_DEBUG_DBG((" Pcatalog StartTimeFindFirst catalog_view->filterMask  = %d,f_main_catalog.progHandle[catalog_item_index].attributes = %d,f_main_catalog.progHandle[catalog_item_index].nvram_slot = %d",catalog_view->filterMask,f_main_catalog.progHandle[catalog_item_index].attributes,f_main_catalog.progHandle[catalog_item_index].nvram_slot));
			if((catalog_view->filterMask & f_main_catalog.progHandle[catalog_item_index].attributes) == catalog_view->filterMask)
			{
				found = TRUE;
				PSC_DEBUG_DBG((" Pcatalog StartTimeFindFirst::catalog_item_index = %d ",catalog_item_index));
				catalog_view->iterator.currentIndex = catalog_item_index;
				break;
			}
		}
	}


	if(!found)
	{
		catalog_item_index = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
	}

	return catalog_item_index;

}

static USHORT StartTimeFindNext(CATALOG_VIEW_P CV)
{
	USHORT next_item_index = 0;
	BOOLEAN found = FALSE;
	CATALOG_VIEW *catalog_view = NULL;


	if(CV != NULL)
	{
		catalog_view = (CATALOG_VIEW *)CV;
		for(next_item_index = (catalog_view->iterator.currentIndex + 1);next_item_index < f_main_catalog.numOfCataEntries; next_item_index++)
		{
			PSC_DEBUG_DBG((" Pcatalog StartTimeFindNext catalog_view->filterMask  = %d,f_main_catalog.progHandle[next_item_index].attributes = %d",catalog_view->filterMask,f_main_catalog.progHandle[next_item_index].attributes));
			if((catalog_view->filterMask & f_main_catalog.progHandle[next_item_index].attributes) == catalog_view->filterMask)
			{
				found = TRUE;
				catalog_view->iterator.currentIndex = next_item_index;
				PSC_DEBUG_DBG((" Pcatalog StartTimeFindNext catalog_view->iterator.currentIndex = %d ",catalog_view->iterator.currentIndex));
				break;
			}
		}
	}


	if(!found)
	{
		next_item_index = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
	}

	return next_item_index;
}

static USHORT StartTimeFindPrev(CATALOG_VIEW_P CV)
{
	USHORT catalog_item_index = 0;
	BOOLEAN found = FALSE;
	CATALOG_VIEW *catalog_view = NULL;

	if(CV != NULL)
	{
		catalog_view = (CATALOG_VIEW *)CV;
		for(catalog_item_index = catalog_view->iterator.currentIndex;catalog_item_index > 0; catalog_item_index--)
		{
			if((catalog_view->filterMask & f_main_catalog.progHandle[catalog_item_index-1].attributes)== catalog_view->filterMask)
			{
				found = TRUE;
				catalog_view->iterator.currentIndex = catalog_item_index-1;
				PSC_DEBUG_DBG((" Pcatalog StartTimeFindPrev::catalog_view->iterator.currentIndex = %d ",catalog_view->iterator.currentIndex));
				break;
			}
		}
	}

	if(!found)
	{
		catalog_item_index = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
	}



	return catalog_item_index;

}

static USHORT StartTimeFindElementAt(CATALOG_VIEW_P CV, USHORT catalog_item_index)
{
	USHORT main_catalog_item_index = 0;
	BOOLEAN found = FALSE;
	UBYTE index_in_catalog_view = 0;

	CATALOG_VIEW *catalog_view = NULL;

	if(CV != NULL)
	{
		catalog_view = (CATALOG_VIEW *)CV;
		if(catalog_item_index < f_main_catalog.numOfCataEntries)
		{
			for(main_catalog_item_index = 0; main_catalog_item_index<f_main_catalog.numOfCataEntries;main_catalog_item_index++)
			{
				PSC_DEBUG_DBG((" Pcatalog StartTimeFindElementAt catalog_view->filterMask  = %d,f_main_catalog.progHandle[main_catalog_item_index].attributes = %d",catalog_view->filterMask,f_main_catalog.progHandle[main_catalog_item_index].attributes));
				if((catalog_view->filterMask & f_main_catalog.progHandle[main_catalog_item_index].attributes) == catalog_view->filterMask)
				{
					/*Check if this is the index that is being searched in this view*/
					if(index_in_catalog_view == catalog_item_index)
					{
						found = TRUE;
						catalog_view->iterator.currentIndex = main_catalog_item_index;
						PSC_DEBUG_DBG((" Pcatalog StartTimeFindElementAt catalog_view->iterator.currentIndex = %d ",catalog_view->iterator.currentIndex));
						break;
					}

					/*Update next index to search*/
					index_in_catalog_view++;
				}
			}
		}
	}

	if(!found)
	{
		main_catalog_item_index = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
	}


	return main_catalog_item_index;

}

static USHORT StartTimeClear(CATALOG_VIEW_P CV)
{
	CATALOG_VIEW *catalog_view = NULL;


	if(CV != NULL)
	{
		catalog_view = (CATALOG_VIEW *)CV;
		if(f_main_catalog.numOfCataEntries > 0 )
		{
			catalog_view->iterator.currentIndex = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
		}
	}

	return catalog_view->iterator.currentIndex;
}

/************START TIME REVERSE****************************************************************************************************/

static USHORT StartTimeReverseFindFirst(CATALOG_VIEW_P CV)
{
	SHORT catalog_item_index = 0;
	CATALOG_VIEW *catalog_view = NULL;
	BOOLEAN found = FALSE;


	if(CV != NULL)
	{
		catalog_view = (CATALOG_VIEW *)CV;
		for(catalog_item_index = (f_main_catalog.numOfCataEntries - 1);catalog_item_index >= 0; catalog_item_index--)
		{
			if((catalog_view->filterMask & f_main_catalog.progHandle[catalog_item_index].attributes) == catalog_view->filterMask)
			{
				found = TRUE;
				catalog_view->iterator.currentIndex = catalog_item_index;
				PSC_DEBUG_DBG((" Pcatalog StartTimeReverseFindFirst catalog_view->iterator.currentIndex = %d ",catalog_view->iterator.currentIndex));
				break;
			}
		}

	}

	if(!found)
	{
		catalog_item_index = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
	}

	return catalog_item_index;

}

static USHORT StartTimeReverseFindNext(CATALOG_VIEW_P CV)
{
	SHORT next_item_index = 0;
	CATALOG_VIEW *catalog_view = NULL;
	BOOLEAN found = FALSE;

	if(CV != NULL)
	{
		catalog_view = (CATALOG_VIEW *)CV;
		for(next_item_index = (catalog_view->iterator.currentIndex - 1);next_item_index >= 0; next_item_index--)
		{
			if((catalog_view->filterMask & f_main_catalog.progHandle[next_item_index].attributes) == catalog_view->filterMask)
			{
				found = TRUE;
				catalog_view->iterator.currentIndex = next_item_index;
				PSC_DEBUG_DBG((" Pcatalog StartTimeReverseFindNext catalog_view->iterator.currentIndex = %d ",catalog_view->iterator.currentIndex));
				break;
			}
		}
	}

	if(!found)
	{
		next_item_index = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
	}

	return next_item_index;
}

static USHORT StartTimeReverseFindPrev(CATALOG_VIEW_P CV)
{
	USHORT prev_item_index = 0;
	CATALOG_VIEW *catalog_view = NULL;
	BOOLEAN found = FALSE;


	if(CV != NULL)
	{
		catalog_view = (CATALOG_VIEW *)CV;
		for(prev_item_index = (catalog_view->iterator.currentIndex + 1);prev_item_index < f_main_catalog.numOfCataEntries; prev_item_index++)
		{
			if((catalog_view->filterMask & f_main_catalog.progHandle[prev_item_index].attributes) == catalog_view->filterMask)
			{
				found = TRUE;
				catalog_view->iterator.currentIndex = prev_item_index;
				PSC_DEBUG_DBG((" Pcatalog StartTimeReverseFindPrev catalog_view->iterator.currentIndex = %d ",catalog_view->iterator.currentIndex));
				break;
			}
		}

	}


	if(!found)
	{
		prev_item_index = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
	}


	return prev_item_index;

}

static USHORT StartTimeReverseFindElementAt(CATALOG_VIEW_P CV, USHORT catalog_item_index)
{
	SHORT main_catalog_item_index = 0;
	BOOLEAN found = FALSE;
	UBYTE index_in_catalog_view = 0;

	CATALOG_VIEW *catalog_view = NULL;

	if(CV != NULL)
	{
		catalog_view = (CATALOG_VIEW *)CV;
		if(catalog_item_index < f_main_catalog.numOfCataEntries)
		{
			for(main_catalog_item_index = (f_main_catalog.numOfCataEntries - 1); main_catalog_item_index >= 0; main_catalog_item_index--)
			{
				PSC_DEBUG_DBG((" Pcatalog StartTimeFindElementAt catalog_view->filterMask  = %d,f_main_catalog.progHandle[main_catalog_item_index].attributes = %d",catalog_view->filterMask,f_main_catalog.progHandle[main_catalog_item_index].attributes));
				if((catalog_view->filterMask & f_main_catalog.progHandle[main_catalog_item_index].attributes) == catalog_view->filterMask)
				{
					/*Check if this is the index that is being searched in this view*/
					if(index_in_catalog_view == catalog_item_index)
					{
						found = TRUE;
						catalog_view->iterator.currentIndex = main_catalog_item_index;
						PSC_DEBUG_DBG((" Pcatalog StartTimeFindElementAt catalog_view->iterator.currentIndex = %d ",catalog_view->iterator.currentIndex));
						break;
					}

					/*Update next index to search*/
					index_in_catalog_view++;
				}
			}
		}
	}

	if(!found)
	{
		main_catalog_item_index = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
	}


	return main_catalog_item_index;

}

static USHORT StartTimeReverseClear(CATALOG_VIEW_P CV)
{
	CATALOG_VIEW *catalog_view = (CATALOG_VIEW *)CV;

	if(CV != NULL)
	{
		catalog_view = (CATALOG_VIEW *)CV;
		if(f_main_catalog.numOfCataEntries > 0 )
		{
			catalog_view->iterator.currentIndex = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
		}
	}

	return catalog_view->iterator.currentIndex;
}


/*
Checks if the booking on the given nvram slot is valid for being added to Pcatalog.
VOD events or Record / PDL Events (in case of DVRLite boxes) shall be in NVRAM for maintining History
but should not be added to the Pcatalog since History is maintained by AppEngine.
*/
static SLOT_STATUS GetNvramSlotStatus(USHORT nvram_slot_number)
{
	NVRAM_BOOKED_PROGRAM booked_prog = {0};
	XSTATUS xstatus = XSTATUS_ERROR;
	SLOT_STATUS slot_status = SLOT_STATUS_INVALID;

	PSC_DEBUG_DBG(("GetNvramSlotStatus"));

	xstatus  = f_nvramGetData(BOOKED_PROGRAM,(USHORT)nvram_slot_number,(void *)&booked_prog);

	PSC_DEBUG_DBG((" Pcatalog GetNvramSlotStatus xstatus = %d ",xstatus));

	if(( xstatus == XSTATUS_OK ) && (booked_prog.prog_handle != PSC_ILLEGAL_PROG_HANDLE))
	{
		/*Only remind bookings should be added to PCATALOG */
		if((booked_prog.booking_flags ==BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND)||
			(booked_prog.booking_flags == BOOKING_TYPE_SCHEDULE_REMIND)||
			(booked_prog.booking_flags == BOOKING_TYPE_REMOTE_BOOK_REMIND))
		{
			if(booked_prog.commited == XTRUE)
			{
				slot_status = SLOT_STATUS_COMMITTED_EVENT;
				PSC_DEBUG_DBG((" Pcatalog GetNvramSlotStatus COMMITTED booked_prog.prog_handle = %d ",booked_prog.prog_handle));
			}
			else
			{
				slot_status = SLOT_STATUS_NON_COMMITTED_EVENT;
				PSC_DEBUG_DBG((" Pcatalog GetNvramSlotStatus NON_COMMITTED booked_prog.prog_handle = %d ",booked_prog.prog_handle));
			}
		}
	}

	return slot_status;
}


static void GetCatalogID(_in_ XCATHANDLE cat_handle,_out_ USHORT *catalog_id)
{
	USHORT catIndex = 0;
	BOOLEAN is_valid_catalog = FALSE;

	for(catIndex = 0; catIndex < CATALOG_MAX_ID; catIndex++)
	{
		PSC_DEBUG_DBG(("GetCatalogID cat_handle = %u, &f_catalogName[catIndex] = %u",cat_handle,&f_catalogName[catIndex]));

		if(cat_handle == &f_catalogName[catIndex])
		{
			is_valid_catalog = TRUE;
			*catalog_id = catIndex;
			PSC_DEBUG_DBG(("GetCatalogID is_valid_catalog = %d",is_valid_catalog));
			break;
		}
	}

	if(!is_valid_catalog)
	{
		*catalog_id = PSC_ILLEGAL_CATALOG_ID;
		PSC_DEBUG_DBG((" Illegal Catalog Handle Found "));
	}
	PSC_DEBUG_DBG((" GetCatalogID *catalog_id = %u ",*catalog_id));

}


static XSTATUS PopulateCatalogItems(void)
{
	USHORT nvram_slot = 0;
	SLOT_STATUS slot_status = SLOT_STATUS_INVALID;

	for( nvram_slot = 0; nvram_slot < (UBYTE)EPGE_NV_NUM_ALLOWED_BOOKINGS; nvram_slot++ )
	{
		/*At bootup time just take the items which are commited other then those just remove them from NVRAM*/
		slot_status = GetNvramSlotStatus(nvram_slot);
		PSC_DEBUG_DBG((" PopulateCatalogItems nvram_slot = %d",nvram_slot));

		if(slot_status != SLOT_STATUS_INVALID)
		{

			f_main_catalog.progHandle[f_main_catalog.numOfCataEntries].nvram_slot = nvram_slot;
			f_main_catalog.progHandle[f_main_catalog.numOfCataEntries].attributes = CATALOG_FILTER_COMMIT_MASK;
			/*Resetting the XTV Program ID*/
			f_main_catalog.progHandle[f_main_catalog.numOfCataEntries].ProgramRef = ++f_xtvProgrID;
			f_main_catalog.numOfCataEntries++;
			if(slot_status == SLOT_STATUS_COMMITTED_EVENT)
			{
				f_main_catalog.numOfCommitedItems++;
			}
			PSC_DEBUG_DBG((" PopulateCatalogItems::f_catalog.numOfCataEntries = %d,f_main_catalog.numOfCommitedItems = %d ",f_main_catalog.numOfCataEntries,f_main_catalog.numOfCommitedItems));
		}
	}

	return XSTATUS_OK;
}



/*****************************************STATIC FUNCTIONS**********************************************************/

static void SortCatalogByStartTime()
{
	XSTATUS	xstatus = XSTATUS_ERROR;
	USHORT start_index = 0;
	USHORT ev_index = 0;

	NVRAM_BOOKED_PROGRAM existing_booked_prog = {0};
	NVRAM_BOOKED_PROGRAM next_booked_prog = {0};
	NDS_TIME existing_evt_nds_time = {0};
	NDS_TIME next_evt_nds_time = {0};

	ULONG existing_evt_ansi_time = 0;
	ULONG next_evt_ansi_time = 0;
	PROGRAM_HANDLE temp_handle = {0};


	for( start_index = 0; start_index < (f_main_catalog.numOfCataEntries -1);start_index++ )
	{
		for( ev_index = 0; ev_index < (f_main_catalog.numOfCataEntries -1);ev_index++ )
		{
			PSC_DEBUG_DBG((" Pcatalog SortCatalogByStartTime f_main_catalog.progHandle[ev_index].nvram_slot = %d ",f_main_catalog.progHandle[ev_index].nvram_slot));
			xstatus  = f_nvramGetData(BOOKED_PROGRAM,(USHORT)f_main_catalog.progHandle[ev_index].nvram_slot,(void *)&existing_booked_prog);
			PSC_DEBUG_DBG((" Pcatalog SortCatalogByStartTime f_nvramGetData xstatus = %d ",xstatus));

			PSC_DEBUG_DBG((" SortCatalogByStartTime existing f_main_catalog.progHandle[ev_index+1].nvram_slot = %d ",f_main_catalog.progHandle[ev_index+1].nvram_slot));

			xstatus  = f_nvramGetData(BOOKED_PROGRAM,(USHORT)f_main_catalog.progHandle[ev_index+1].nvram_slot,(void *)&next_booked_prog);
			PSC_DEBUG_DBG((" Pcatalog SortCatalogByStartTime f_nvramGetData xstatus = %d ",xstatus));


			if(xstatus == XSTATUS_OK)
			{
				existing_evt_nds_time.mjd = existing_booked_prog.start_date;
				existing_evt_nds_time.mutc = existing_booked_prog.start_time;

				next_evt_nds_time.mjd = next_booked_prog.start_date;
				next_evt_nds_time.mutc = next_booked_prog.start_time;

				PSC_DEBUG_DBG((" Pcatalog SortCatalogByStartTime existing_evt_nds_time.mjd = %d ",existing_evt_nds_time.mjd));
				PSC_DEBUG_DBG((" Pcatalog SortCatalogByStartTime existing_evt_nds_time.mutc = %d ",existing_evt_nds_time.mutc));
				PSC_DEBUG_DBG((" Pcatalog SortCatalogByStartTime existing_evt_ansi_time = %d ",existing_evt_ansi_time));

				APINdsTimeToAnsiTimeType(&existing_evt_nds_time,&existing_evt_ansi_time);

				PSC_DEBUG_DBG((" Pcatalog SortCatalogByStartTime next_evt_nds_time.mjd = %d ",next_evt_nds_time.mjd));
				PSC_DEBUG_DBG((" Pcatalog SortCatalogByStartTime next_evt_nds_time.mutc = %d ",next_evt_nds_time.mutc));
				PSC_DEBUG_DBG((" Pcatalog SortCatalogByStartTime next_evt_ansi_time = %d ",next_evt_ansi_time));
				APINdsTimeToAnsiTimeType(&next_evt_nds_time,&next_evt_ansi_time);


				if(existing_evt_ansi_time > next_evt_ansi_time )
				{
					temp_handle = f_main_catalog.progHandle[ev_index];
					f_main_catalog.progHandle[ev_index] = f_main_catalog.progHandle[ev_index + 1];
					f_main_catalog.progHandle[ev_index + 1] = temp_handle;
				}
				PSC_DEBUG_DBG((" SortCatalogByStartTime f_main_catalog.progHandle[ev_index].nvram_slot = %d ",f_main_catalog.progHandle[ev_index].nvram_slot));
				PSC_DEBUG_DBG((" SortCatalogByStartTime f_main_catalog.progHandle[ev_index + 1].nvram_slot = %d ",f_main_catalog.progHandle[ev_index + 1].nvram_slot));


			}

		}
	}

}



static void InitializeCatalog(USHORT catalog_id)
{

	static BOOLEAN is_catalog_initiatized = FALSE;
	int i = 0;

	memset(&(f_catalogview[catalog_id]),XPROGHANDLE_ILLEGAL,sizeof(CATALOG_VIEW));

	/*f_catalogview[catalog_id].catalogID = (catalog_id + 1);*/
	f_catalogview[catalog_id].catalog_handle = (XCATHANDLE)&f_catalogName[catalog_id];
	f_catalogview[catalog_id].filterMask = CATALOG_FILTER_MASK_ILLIGAL;
	f_catalogview[catalog_id].sortType = XSORT_TYPE_ILLEGAL;
	f_catalogview[catalog_id].size = 0;
	f_catalogview[catalog_id].iterator.nevigationAssistant = NULL;
	f_catalogview[catalog_id].iterator.currentIndex = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
	f_catalogview[catalog_id].iterator.FindFirst = NULL;
	f_catalogview[catalog_id].iterator.FindNext = NULL;
	f_catalogview[catalog_id].iterator.FindPrev = NULL;
	f_catalogview[catalog_id].iterator.FindElementAt = NULL;
	f_catalogview[catalog_id].iterator.Clear = NULL;

	/*Intialize the Catalog Now*/
	if(!is_catalog_initiatized)
	{
		for(i=0;i<EPGE_NV_NUM_ALLOWED_BOOKINGS;i++)
		{
			f_main_catalog.progHandle[i].attributes = CATALOG_FILTER_MASK_ILLIGAL;
			f_main_catalog.progHandle[i].nvram_slot = PSC_ILLEGAL_NVRAM_SLOT;
			f_main_catalog.progHandle[i].ProgramRef = XPROGRAM_ID_ILLEGAL;
		}
		f_main_catalog.sortType = XSORT_TYPE_ILLEGAL;
		f_main_catalog.numOfCataEntries = 0;
		f_main_catalog.numOfCommitedItems = 0;
		f_main_catalog.isUpDated = FALSE;
		f_main_catalog.isCleaned = FALSE;
		is_catalog_initiatized = TRUE;
	}



}


static XSTATUS CreateMainCatalog(XSORT_FUNC_TYPE   sort_type)
{
	XSTATUS xstatus = XSTATUS_ERROR;

	/*First create catalog*/

	xstatus = PopulateCatalogItems();

	PSC_DEBUG_DBG((" CreateMainCatalog xstatus = %d,sort_type = %d,f_main_catalog.sortType = %d ",xstatus,sort_type,f_main_catalog.sortType));

	if((xstatus == XSTATUS_OK)&&(f_main_catalog.sortType != sort_type))
	{

		if( sort_type == E_XSORT_TIME )
		{
			/*Apply the sorting algorithum on the catalog..later when new sorting type is added then new algo will be added here under condition check.*/
			if(f_main_catalog.numOfCataEntries > 0)
			{
				SortCatalogByStartTime();
			}
			f_main_catalog.sortType = E_XSORT_TIME;
		}
		xstatus = XSTATUS_OK;
	}

	return xstatus;
}



/*********************************************START REMINDER AND EVENT EXPIRY HANDLING*************************************/

static XSTATUS EventExpiryHandler()
{
	XSTATUS xstatus = XSTATUS_ERROR;
	NDS_TIME                current_time            = {0};
	NDS_TIME                expiry_time            = {0};
	LONG                    diff_in_sec             = 0;
    USHORT                  catalog_item_index      = 0;
    ULONG                   program_ref             = 0;


	if(f_main_catalog.numOfCataEntries > 0)
	{
		if(f_nextExpiringEvent.expiringProgHandle != XPROGHANDLE_ILLEGAL)
		{
			expiry_time.mjd = f_nextExpiringEvent.eventEndTime.mjd;
			expiry_time.mutc = f_nextExpiringEvent.eventEndTime.mutc;
			xstatus = APIGetUtcNdsCurrentTime(&current_time);
			if(xstatus == XSTATUS_OK)
			{
				diff_in_sec = CalculateTimeDiff(current_time, expiry_time);
				PSC_DEBUG_DBG((" EventExpiryHandler : expiringProgHandle = %d: diff_in_sec = %ld\n",f_nextExpiringEvent.expiringProgHandle,diff_in_sec));
				if(diff_in_sec >= 0 )
				{
				    catalog_item_index = FindIndexInCatalog(CATALOG_GENERAL_ID,f_nextExpiringEvent.expiringProgHandle);
					if (catalog_item_index != PSC_ILLEGAL_CATALOG_ITEM_INDEX)
					{
						program_ref = f_main_catalog.progHandle[catalog_item_index].ProgramRef;

						PCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_DELETED, program_ref , XFALSE, XCLIENT_ILLEGAL_ID);

					    /*delete the event*/
					    if(f_nextExpiringEvent.isPPV == XTRUE)
					    {
						    /*PPV Event -Just delete from the catalog not from NVRAM*/
						    PSC_DEBUG_DBG((" EventExpiryHandler : expiringProgHandle = %d REMOVED from CATALOG\n",f_nextExpiringEvent.expiringProgHandle));
						    xstatus = PSCLITE_RemoveItemFromCatalog(f_nextExpiringEvent.expiringProgHandle);
					    }
					    else
					    {
						    /*Non PPV Event - Remove it from catalog and from NVRAM*/
						    PSC_DEBUG_DBG(("EventExpiryHandler : expiringProgHandle = %d DELETed\n",f_nextExpiringEvent.expiringProgHandle));
						    xstatus = DeleteItem(f_nextExpiringEvent.expiringProgHandle);
					    }
					    if(xstatus == XSTATUS_OK)
					    {
						    PCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_DELETED, program_ref, XTRUE, XCLIENT_ILLEGAL_ID);
					    }
					}
					else
					{
						PSC_DEBUG_DBG(("EventExpiryHandler : catalog_item_index is PSC_ILLEGAL_CATALOG_ITEM_INDEX"));
					}
				}
			}
		}
	}
	return xstatus;
}


static XSTATUS ReminderHandler()
{
	XSTATUS xstatus = XSTATUS_ERROR;
	NDS_TIME                current_time            = {0};
	NDS_TIME                start_time            = {0};
	LONG                    reminder_notify_time    = 0;
	LONG                    diff_in_sec             = 0;
	USHORT 					catalog_item_inex = 0;


	if(f_next_remind_event.prog_handle != XPROGHANDLE_ILLEGAL)
	{
		start_time.mjd = f_next_remind_event.start_date;
		start_time.mutc = f_next_remind_event.start_time;
		xstatus = APIGetUtcNdsCurrentTime(&current_time);
		PSC_DEBUG_DBG((" ReminderHandler : f_next_remind_event.prog_handle = %d,xstatus = %d\n",f_next_remind_event.prog_handle,xstatus));
		PSC_DEBUG_DBG((" ReminderHandler : current_time.mjd = %d\n",current_time.mjd));
		PSC_DEBUG_DBG((" ReminderHandler : current_time.mutc = %d\n",current_time.mutc));
		if(xstatus == XSTATUS_OK)
		{
			xstatus = PSETUP_GetTimeBeforeReminder(&reminder_notify_time);
			PSC_DEBUG_DBG((" ReminderHandler : reminder_notify_time = %ld\n",reminder_notify_time));
			if(xstatus == XSTATUS_OK)
			{
				/* Calculate the time when reminder notification needs to be sent */
				reminder_notify_time = (reminder_notify_time + 1)/1000;
				xstatus = APIAddSecondsToNdsTime(&start_time, -reminder_notify_time);
				if(xstatus == XSTATUS_OK)
				{
					/* Calculate the difference between time to notify and the cureent time */
					diff_in_sec = CalculateTimeDiff(current_time, start_time);
					PSC_DEBUG_DBG((" ReminderHandler : f_next_remind_event.prog_handle = %d : diff_in_sec = %ld\n",f_next_remind_event.prog_handle,diff_in_sec));
					/* Check, if its time to send the reminder notification for this event (if the difference in seconds becomes positive)*/
					if(diff_in_sec >= 0 )
					{
						catalog_item_inex = FindIndexInCatalog(CATALOG_GENERAL_ID,f_next_remind_event.prog_handle);
						PSC_DEBUG_DBG((" ReminderHandler : f_main_catalog.progHandle[catalog_item_inex].ProgramRef = %ld, catalog_item_inex = %d \n",f_main_catalog.progHandle[catalog_item_inex].ProgramRef,catalog_item_inex));
						PCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_REMINDER, (f_main_catalog.progHandle[catalog_item_inex].ProgramRef), XTRUE, XCLIENT_ILLEGAL_ID);

						/*Set Booking Status to Reminder Sent*/
						f_next_remind_event.booking_status = BOOKED_PROGRAM_REMINDER_SENT;
						f_nvramPutData(BOOKED_PROGRAM,f_main_catalog.progHandle[catalog_item_inex].nvram_slot,(void *)&f_next_remind_event);

						/*Refresh Next Remind Event*/
						f_next_remind_event.prog_handle = XPROGHANDLE_ILLEGAL;
						UpdateNextRemindEvent();
					}
				}
			}
		}
	}
	return XSTATUS_OK;
}


/*Perform Catalog Clean up.
Catalog will be created at the time of boot up.
As soon as TDT is acuired this function should be called in order to remove insignificant events from catalog*/
static XSTATUS CleanUpCatalog()
{
	USHORT catalog_item_index = 0;
	NVRAM_BOOKED_PROGRAM existing_booked_prog = { 0 };
	NDS_TIME  existing_booking_end_time = {0};
	NDS_TIME  current_time = {0};

	XSTATUS xstatus = XSTATUS_OK;
	LONG time_diff = 0;
	ULONG deleted_prog_ref = 0;


	PSC_DEBUG_DBG(("CleanUpCatalog"));

	for( catalog_item_index = 0;catalog_item_index < f_main_catalog.numOfCataEntries;)
	{
		/*As catalog will be updated eachtime we will be deleting items from the catalog so always take items from the first position of the catalog*/
		PSC_DEBUG_DBG((" CleanUpCatalog::f_main_catalog.progHandle[catalog_item_index].nvram_slot = %d ",f_main_catalog.progHandle[catalog_item_index].nvram_slot));

		xstatus = f_nvramGetData(BOOKED_PROGRAM,(USHORT)f_main_catalog.progHandle[catalog_item_index].nvram_slot,(void *)&existing_booked_prog);

		if(xstatus == XSTATUS_OK)
		{
			existing_booking_end_time.mjd  = existing_booked_prog.start_date;
			existing_booking_end_time.mutc = existing_booked_prog.start_time;
			PSCAddTime(&existing_booking_end_time, (LONG)existing_booked_prog.duration);

			PSC_DEBUG_DBG((" CleanUpCatalog::existing_booking_end_time.mjd = %d ",existing_booking_end_time.mjd));
			PSC_DEBUG_DBG((" CleanUpCatalog::existing_booking_end_time.mutc = %d ",existing_booking_end_time.mutc));

			APIGetUtcNdsCurrentTime(&current_time);

			PSC_DEBUG_DBG((" CleanUpCatalog::current_time.mjd = %d ",current_time.mjd));
			PSC_DEBUG_DBG((" CleanUpCatalog::current_time.mutc = %d ",current_time.mutc));

			time_diff = CalculateTimeDiff(existing_booking_end_time,current_time);

			PSC_DEBUG_DBG((" CleanUpCatalog::time_diff = %d ",time_diff));

			if(time_diff < 0)
			{
				PSC_DEBUG_DBG((" CleanUpCatalog::existing_booked_prog.ppv_slot = %d ",existing_booked_prog.ppv_slot));

				if(IsValidPurchaseSlot(existing_booked_prog.ppv_slot) == TRUE)
				{
					/*PPV Event -Just delete from the catalog not from NVRAM*/
					PSCLITE_RemoveItemFromCatalog(f_main_catalog.progHandle[catalog_item_index].nvram_slot);
				}
				else
				{
                    deleted_prog_ref = f_main_catalog.progHandle[catalog_item_index].ProgramRef;

					/*NON PPV - Remove from catalog as well as NVRAM*/
					DeleteItem(f_main_catalog.progHandle[catalog_item_index].nvram_slot);

                    PCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_DELETED, deleted_prog_ref, XTRUE, XCLIENT_ILLEGAL_ID);
				}
			}
			else
			{
				/*Check for Non Commited events and delete them*/
				if(existing_booked_prog.commited != (UBYTE)TRUE)
				{
					DeleteItem(f_main_catalog.progHandle[catalog_item_index].nvram_slot);
				}
				else
				{
					catalog_item_index++;
				}
			}
		}
	}


	return xstatus;
}


/*
These functions are to find out whether any property is dummy or not(means just supported )
*/
static BOOLEAN isSetPropertyStubbed(_in_ XCATALOG_PROP prop_num)
{
    BOOLEAN is_stubbed = FALSE;

    switch(prop_num)
    {

        case E_XCATALOG_PROP_CA_SERV_DATA:
        case E_XCATALOG_PROP_EXTENDED_EVENT_INFO:
        case E_XCATALOG_PROP_XTV_S_ASSET_ID:
        case E_XCATALOG_PROP_PURCHASE_PACKETS:
        case E_XCATALOG_PROP_EPG_PRIVATE_DATA:
        case E_XCATALOG_PROP_MULTI_OFFER_METADATA:
        case E_XCATALOG_PROP_CHANNEL_NAME:
        case E_XCATALOG_PROP_EXT_EVENT_DESCR:
        case E_XCATALOG_PROP_INFO_NAME:
        case E_XCATALOG_PROP_SIGNUP_HANDLE_ID:
        case E_XCATALOG_PROP_SIGNUP_HANDLE_ROW:
        case E_XCATALOG_PROP_UCRID:
        case E_XCATALOG_PROP_UCRID_EXPIRY_DATE:
        case E_XCATALOG_PROP_SERIES_ID:
        case E_XCATALOG_PROP_STREAM_DEFINITION_TYPE:
        case E_XCATALOG_PROP_PRIORITY:
        case E_XCATALOG_PROP_DISK_QUOTA_ID:
        case E_XCATALOG_PROP_RECORD_REASON:
        case E_XCATALOG_PROP_MED:
        case E_XCATALOG_PROP_XTV_S_ASSET_ID_LENGTH:
        case E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB:
        case E_XCATALOG_PROP_CA_SERV_DATA_LENGTH:
        case E_XCATALOG_PROP_EXPIRATION_TIME:
        case E_XCATALOG_PROP_GENRE:
        case E_XCATALOG_PROP_KEEP:
        case E_XCATALOG_PROP_VIEWED:
        case E_XCATALOG_PROP_STRATEGY_RECORD:
        case E_XCATALOG_PROP_STRATEGY_RESUME:
        case E_XCATALOG_PROP_COPY:
        case E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE:
        case E_XCATALOG_PROP_PURCHASE_PACKET_VALID:
        case E_XCATALOG_PROP_IS_PROGRESSIVE_VIEW_ALLOWED:
        case E_XCATALOG_PROP_IPPV:
        case E_XCATALOG_PROP_OPPV:
        case E_XCATALOG_PROP_CA_VIEWED:
        case E_XCATALOG_PROP_RADIO_SERVICE:
        case E_XCATALOG_PROP_SERVICE_TYPE:
        case E_XCATALOG_PROP_CONTENT_OECM_URL:
        case E_XCATALOG_PROP_OPPV_OPCODE:
        case E_XCATALOG_PROP_HEP_PURCHASED:
        case E_XCATALOG_PROP_VIEWED_STATUS:
        case E_XCATALOG_PROP_OFFER_ID:
		case E_XCATALOG_PROP_SERVICE_GENRE:
            is_stubbed = TRUE;
            PSC_DEBUG_DBG(("isSetPropertyStubbed : Property Stubbed : prop_num = %d",prop_num));
            break;
    }

    return is_stubbed;
}



/*
These functions are to find out whether any property is dummy or not(means just supported )
*/
static BOOLEAN isGetPropertyStubbed(_in_ XCATALOG_PROP prop_num)
{
    BOOLEAN is_stubbed = FALSE;

    switch(prop_num)
    {

        case E_XCATALOG_PROP_CONTENT_SRC_URL:
        case E_XCATALOG_PROP_INFO_NAME:
            /*It will be stored in NVRAM but need to check the format being stored in NVRAM*/
        case E_XCATALOG_PROP_SIGNUP_HANDLE_ID:
        case E_XCATALOG_PROP_SIGNUP_HANDLE_ROW:
        case E_XCATALOG_PROP_UCRID:
        case E_XCATALOG_PROP_UCRID_EXPIRY_DATE:
        case E_XCATALOG_PROP_SERIES_ID:
        case E_XCATALOG_PROP_RECORD_BOOKING_STATUS:
        case E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS:
        case E_XCATALOG_PROP_RECORD_REASON:
        case E_XCATALOG_PROP_RECORD_TIME:
        case E_XCATALOG_PROP_DURATION_REAL:
        case E_XCATALOG_PROP_DISK_QUOTA_ID:
        case E_XCATALOG_PROP_PROGRAM_SIZE_KB:
        case E_XCATALOG_PROP_LAST_POSITION:
        case E_XCATALOG_PROP_EIT_START_OFFSET:
        case E_XCATALOG_PROP_EIT_END_OFFSET:
        case E_XCATALOG_PROP_SAVE_FROM_RB_EXTENT:
        case E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS:
        case E_XCATALOG_PROP_CA_SERV_DATA_LENGTH:
            /*Need to see ????? */
        case E_XCATALOG_PROP_SAVE_FROM_RB:
        case E_XCATALOG_PROP_IS_FAILED:
        case E_XCATALOG_PROP_KEEP:
        case E_XCATALOG_PROP_VIEWED:
        case E_XCATALOG_PROP_PLAYING:
        case E_XCATALOG_PROP_IS_DOWNLOAD_EVENT:
        case E_XCATALOG_PROP_STRATEGY_RESUME:
        case E_XCATALOG_PROP_COPY:
        case E_XCATALOG_PROP_COPIED:
        case E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE:
        case E_XCATALOG_PROP_REVIEW_BUFFER:
        case E_XCATALOG_PROP_PURCHASE_PACKET_VALID:
        case E_XCATALOG_PROP_IS_PROGRESSIVE_VIEW_ALLOWED:
        case E_XCATALOG_PROP_MULTI_PART:
        case E_XCATALOG_PROP_HEP_PURCHASED:
        case E_XCATALOG_PROP_VIEWED_STATUS:
        case E_XCATALOG_PROP_OFFER_ID:
            is_stubbed = TRUE;
            break;
    }

    return is_stubbed;
}

static BOOLEAN IsValidPurchaseSlot(_in_ UBYTE ppv_slot)
{
    BOOLEAN is_valid = FALSE;

    if ((ppv_slot!= PSC_ILLEGAL_PPV_SLOT) && (ppv_slot != PSC_PURCHASE_SLOT_INVALID))
    {
        is_valid = TRUE;
    }
    return is_valid;
}

XCATHANDLE PSCLITE_GetCatalogHandle(CATALOG_ID Catalog_id)
{
	return (XCATHANDLE)(&f_catalogName[Catalog_id]);

}

XSTATUS PSCLITE_GetNVRAMSlot(_in_ XCATHANDLE x_cat_handle, _in_ XPROGHANDLE x_prog_handle, _out_ USHORT *nvram_slot)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT catalog_id = PSC_ILLEGAL_CATALOG_ID;

    if((x_cat_handle != XCATHANDLE_ILLEGAL)&&(x_prog_handle != XPROGHANDLE_ILLEGAL) && (nvram_slot != NULL))
	{
        PSC_DEBUG_DBG((" PSCLITE_GetNVRAMSlot: xProg_handle = %u", x_prog_handle));

        GetCatalogID(x_cat_handle,&catalog_id);

        if(catalog_id != PSC_ILLEGAL_CATALOG_ID)
        {
            *nvram_slot = PROG_HANDLE_TO_NVRAM_SLOT(x_prog_handle);
            PSC_DEBUG_DBG((" PSCLITE_GetNVRAMSlot: nvram_slot = %u", *nvram_slot));

            if(FindNvramSlotInCatalog( catalog_id, *nvram_slot ) == TRUE)
            {
                xstatus = XSTATUS_OK;
                PSC_DEBUG_DBG((" PSCLITE_GetNVRAMSlot NVRAM SLOT FOUND"));
            }
        }
    }
    return xstatus;
}

/*
This function is specially for deleting item from the catalog only(not from NVRAM).
*/

XSTATUS PSCLITE_RemoveItemFromCatalog(_in_ USHORT nvram_slot)
{
    NVRAM_BOOKED_PROGRAM booked_program = {0};
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT i = 0,j = 0;
    USHORT catalog_index = 0;

    PSC_DEBUG_DBG(("PSCLITE_RemoveItemFromCatalog: nvram_slot = %u", nvram_slot));

	xstatus = f_nvramGetData(BOOKED_PROGRAM,(USHORT)nvram_slot,(void *)&booked_program);
	if(xstatus == XSTATUS_OK)
	{
		for(i = 0;i < f_main_catalog.numOfCataEntries;i++ )
		{
			if(f_main_catalog.progHandle[i].nvram_slot == nvram_slot)
			{
				/*If the event is deleted then reset the program handle*/
				f_main_catalog.progHandle[i].nvram_slot = PSC_ILLEGAL_NVRAM_SLOT;
				f_main_catalog.progHandle[i].attributes = CATALOG_FILTER_MASK_ILLIGAL;
				f_main_catalog.progHandle[i].ProgramRef = XPROGRAM_ID_ILLEGAL;

				/*Reset f_out_bookprog_cache if the cached slot is deleted */
				if(f_out_bookprog_cache.prog_handle == nvram_slot)
				{
					InitializeBookedProgramDataToDefault(&f_out_bookprog_cache);
				}

				break;
			}
		}

		if(i < (f_main_catalog.numOfCataEntries - 1))
		{
			for( j = i; j < (f_main_catalog.numOfCataEntries - 1)  ; j++ )
			{
				f_main_catalog.progHandle[j].nvram_slot =  f_main_catalog.progHandle[j + 1].nvram_slot;
				f_main_catalog.progHandle[j].attributes =  f_main_catalog.progHandle[j + 1].attributes;
				f_main_catalog.progHandle[j].ProgramRef = f_main_catalog.progHandle[j + 1].ProgramRef;
			}
			f_main_catalog.progHandle[j].nvram_slot = PSC_ILLEGAL_NVRAM_SLOT;
			f_main_catalog.progHandle[j].attributes = CATALOG_FILTER_MASK_ILLIGAL;
			f_main_catalog.progHandle[j].ProgramRef = XPROGRAM_ID_ILLEGAL;
		}
		f_main_catalog.numOfCataEntries--;

		if(booked_program.commited == XTRUE)
		{
			f_main_catalog.numOfCommitedItems--;
		}

		/*Update Catalog Views*/
		for(catalog_index = 0;(catalog_index < CATALOG_MAX_ID); catalog_index++ )
		{
			f_catalogview[catalog_index].iterator.currentIndex = PSC_ILLEGAL_CATALOG_ITEM_INDEX;
			UpdateCatalogViewSize(catalog_index);
		}

		/*Check if this was the next expiring event, and if so update the new expiring event*/
		if(nvram_slot == f_nextExpiringEvent.expiringProgHandle)
		{
			f_nextExpiringEvent.expiringProgHandle = XPROGHANDLE_ILLEGAL;
			UpdateNextExpiringEvent();
		}
	}

	return xstatus;
}

#ifdef FEATURE_LIVE_DB_SUPPORT
static void NotifyPropertyUpdateToClients(_in_ USHORT nvram_slot,
                                _in_ XCATALOG_PROP prop_num)
{
    USHORT updated_index = 0;

    XBOOL is_client_open = XFALSE;
    XCLIENT_ID client_id = 0;
    XSTATUS xstatus = XSTATUS_ERROR;

    /*Notify to PCDB if it is open*/
    xstatus = PCLIENT_FindByName((XUCHAR *)"PCDB_LIVE_CLIENT", &client_id);

    if (xstatus == XSTATUS_OK)
    {
        xstatus = PCLIENT_IsOpen(client_id,&is_client_open);
        if ((xstatus == XSTATUS_OK)&&(is_client_open))
        {
            updated_index = FindIndexInCatalog(CATALOG_PCDB_ID, nvram_slot);
            if (updated_index != PSC_ILLEGAL_CATALOG_ITEM_INDEX)
            {
                PCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_UPDATED,
                   f_main_catalog.progHandle[updated_index].ProgramRef,
                   prop_num,XCLIENT_ILLEGAL_ID);
            }
        }
    }
}
#endif /*FEATURE_LIVE_DB_SUPPORT*/

