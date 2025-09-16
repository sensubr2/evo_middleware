/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	Catalog debug module
							
  ===========================================================================
  VSS file:    $Workfile: ctlg_debug.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 6/09/07 17:18 $    $Modtime: 6/09/07 17:18 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h" 
#include "catalog_common.h"
#include "series.h"
#include "type2str.h"
#include "xca.h"
#include "pvr.h"
#include "ppvman.h"
#include "event.h"
#include "pvr_type2str.h"
#include "xsignup.h"
#include "x37_rcm.h"
#include "ctlg_debug.h"
#include "xutils_low.h"
#include "xinit_int.h"
#include "transcode.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

#define XCATALOG_MAX_DEBUG_STRING_LENGTH    80         /*maximum size of string for use on Catalog debug functions*/
#define XCATALOG_TIME_STR_LENGTH            20         /*length of time strings*/

#define MAX_JOURNAL_ENTRIES                 50
#define MAX_DISPLAY_ITEMS                   30

#define CATALOG_DISPLAY_PERIOD              (4)    		/*Short display in 2 minutes*/  
#define CATALOG_FULL_DISPLAY_PERIOD			10			/*Display all events in catalog -in 5 minutes*/
#define CATALOG_JOURNAL_DISPLAY_PERIOD      30000       /*Display journal contents in 30 seconds*/


/*location in array for printing boolean properties*/
typedef enum _BOOL_PROPS {
    BOOL_PROP_IS_FAILED  = 0,
    BOOL_PROP_IS_HIDDEN  = 2,
    BOOL_PROP_IS_TEMP    = 4,
    BOOL_PROP_IS_DEL     = 6,
    BOOL_PROP_LAST       = 8
}BOOL_PROPS;

/*location in array for printing boolean properties - extended*/
typedef enum _BOOL_PROPS_EXT {
    BOOL_PROPS_EXT_IS_PLAYING = 0,
    BOOL_PROPS_EXT_IS_DISAPPEARED = 2,
    BOOL_PROPS_EXT_COPIED = 4,
    BOOL_PROPS_EXT_VIEWED = 6,
    BOOL_PROPS_EXT_KEEP = 8,
    BOOL_PROPS_EXT_TAPING_ALLOWED = 10,
    BOOL_PROPS_EXT_SCHEDULE_CHANGED = 12,
    BOOL_PROPS_EXT_IS_IPPV = 14,
    BOOL_PROPS_EXT_IS_OPPV = 16,
    BOOL_PROPS_EXT_CONFLICT_MARKED_DELETED = 18,
    BOOL_PROPS_EXT_LAST = 20
}BOOL_PROPS_EXT;

/* Structure for saving string per property */
typedef struct _PROP_STRING
{
	XCATALOG_PROP prop_num;
	XUCHAR*		  string;			
} PROP_STRING;

typedef struct _JOURNAL_ENTRY
{
	XPROGRAM_ID m_nProgramId;
	XCATHANDLE m_hBookingCatalog;
	XULONG m_nBookingTime;
	XCATHANDLE m_hDeleteCatalog;
	XULONG m_nDeletionTime;
	XCATHANDLE m_hModificationCatalog;
	XCATALOG_PROP m_nLastChangedPropertyId;
	XULONG m_nLastModificationTime;

}JOURNAL_ENTRY;

typedef struct _JOURNAL
{
	JOURNAL_ENTRY Entries[MAX_JOURNAL_ENTRIES];
	XBOOL m_bRunning;
	XBOOL m_bOverflowed;
}JOURNAL;

/* Stores last program id and type of display (full or short) if display was not completed*/
typedef struct _CATALOG_DEBUG_DATA
{
	XPROGRAM_ID m_nProgramID;
	XBOOL m_bFull;
}CATALOG_DEBUG_DATA;

typedef enum _DEBUG_TYPE
{
    LONG_DEBUG = 0,
    SHORT_DEBUG,
    JOURNAL_DEBUG
    
} DEBUG_TYPE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/


#ifdef XDEBUG_LEVEL_FATAL_ENABLED

static JOURNAL Journal;

XCATHANDLE HDebugCatalog = XCATHANDLE_ILLEGAL;

static ALARM_REL CatalogDebugAlarm;

CATALOG_DEBUG_DATA CatalogDebugData;

XBOOL DebugTimeIsAvailable = XFALSE;

/*array for strategy properties strings */
static PROP_STRING PropStrategyStrings[]= {
	{E_XCATALOG_PROP_STRATEGY_RECORD,			(XUCHAR*)"RECORD"},
	{E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD,(XUCHAR*)"SDWNLOAD"},
	{E_XCATALOG_PROP_STRATEGY_BACKGROUND,		(XUCHAR*)"BG"},
	{E_XCATALOG_PROP_STRATEGY_FOREGROUND,		(XUCHAR*)"FG"},
	{E_XCATALOG_PROP_STRATEGY_LINK,				(XUCHAR*)"LINK"},
	{E_XCATALOG_PROP_STRATEGY_SERIES,			(XUCHAR*)"SERIES"},
	{E_XCATALOG_PROP_STRATEGY_RESUME,			(XUCHAR*)"RESUME"},
	{E_XCATALOG_PROP_STRATEGY_REMIND,			(XUCHAR*)"REMIND"},
	{E_XCATALOG_PROP_STRATEGY_PULL_VOD,			(XUCHAR*)"PULLVOD"},
	{E_XCATALOG_PROP_STRATEGY_CIMP,				(XUCHAR*)"CIMP"},
	{XCATALOG_PROP_ILLEGAL,						(XUCHAR*)"\0"}
};

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
static int   long_Counter = 0; 
static int  short_counter =0;
#endif

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/* Journaling debug functions */
PRVFUNC void CATALOG_InitJournal(void);
PRVFUNC void CATALOG_RunJournal(void);
PRVFUNC void CATALOG_StopJournal(void);
PRVFUNC void CATALOG_Journal_CleanEntry(JOURNAL_ENTRY* pEntry);
PRVFUNC XSTATUS CATALOG_Journal_FindProgram(XPROGRAM_ID nProgramId, JOURNAL_ENTRY** ppEntry);
PRVFUNC XSTATUS CATALOG_Journal_FindFreeEntry(JOURNAL_ENTRY** ppEntry);
PRVFUNC void CATALOG_Journal_PrintItem(JOURNAL_ENTRY* pEntry);
PRVFUNC void CATALOG_Journal_Display();
PRVFUNC XSTATUS CATALOG_DEBUG_NotifyFunc(ALARM_REL *timer);
PRVFUNC XCATHANDLE CATALOG_DEBUG_GetHandle(void);
PRVFUNC XSTATUS CATALOG_DEBUG_Display (XCATHANDLE cat_handle, DEBUG_TYPE disp_type,XPROGRAM_ID last_program_id);
PRVFUNC void CATALOG_DEBUG_ScheduleNextDisplay(XPROGRAM_ID program_id, XBOOL is_full, XDURATION time_out);
PRVFUNC void CATALOG_DEBUG_OnTimer(XPROGRAM_ID nProgramID, XBOOL bFull);

/* Debug-output functions */
PRVFUNC XSTATUS CTLG_DEBUG_GeneralStaticInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS CTLG_DEBUG_GeneralStaticExtInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS CTLG_DEBUG_GeneralDynamicInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS CTLG_DEBUG_GeneralDynamicExtInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS CTLG_DEBUG_ManualRecInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS CTLG_DEBUG_PPVInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS CTLG_DEBUG_PurchaseFromDiskInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS CTLG_DEBUG_XpushInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS CTLG_DEBUG_SeriesInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS CATALOG_GetEventStrategyString(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _out_ XUCHAR* strategy_str);
PRVFUNC XSTATUS CATALOG_GetBookingStatusString(_in_ XCATHANDLE cat_handle, _in_  XPROGHANDLE prog_handle, _out_ char** booking_status_str);
char *TYPE2STR_ContentState(_in_ int value );
PRVFUNC void PrintDebugLegend(void);
PRVFUNC XSTATUS CATALOG_GetInternalRecStatStr(_in_  XCATHANDLE cat_handle, _in_  XPROGHANDLE prog_handle, _out_ char** int_rec_stat);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

PUBFUNC XSTATUS CATALOG_DisplayInternal (XCATHANDLE cat_handle,
										 XBOOL is_full)
{
    /* Stubbed function, because other components call it
    TBD - remove from all components*/
    return X_OK;
}

/*===========================================================================*/
PUBFUNC void CATALOG_DEBUG_Init(void)
{

	HDebugCatalog = XCATHANDLE_ILLEGAL;

	CatalogDebugData.m_nProgramID = XPROGRAM_ID_ILLEGAL;
	CatalogDebugData.m_bFull = XFALSE;

	DebugTimeIsAvailable = XFALSE;

	CATALOG_InitJournal();
}

/*===========================================================================*/
PUBFUNC void CATALOG_DEBUG_Run(void)
{
    sortFUNC byIDSort = XNULL;
	XBOOL isTimeAvailable = XFALSE;
	XSTATUS lock_stat = X_ERROR;
	static XBOOL printDebugLegend = XFALSE;
    XDEBUG_DEFINE_FUNC(CATALOG_DEBUG_Run)
        filterFUNC  jopaOnly = XNULL;

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
       long_Counter = 0; 
       short_counter =0;
#endif


	if(printDebugLegend == XFALSE)
	{
		PrintDebugLegend();
		printDebugLegend = XTRUE;
	}


	if(HDebugCatalog == XCATHANDLE_ILLEGAL)
	{
        APPFUNC_GetSortByType(E_XSORT_PROGRAM_ID, &byIDSort);

        APPFUNC_GetFilterByType(E_XFILTER_JOPA_NONE, &jopaOnly);

		if((byIDSort != XNULL) && (CATALOG_OpenInternalCatalog (&HDebugCatalog, 
			jopaOnly, byIDSort, (XUCHAR *) "DEBUG_CATALOG")!=X_OK))
		{
			/* if catalog creation did not succeed, set the handle as illegal */
			HDebugCatalog = XCATHANDLE_ILLEGAL;
		}
	}

	if(HDebugCatalog != XCATHANDLE_ILLEGAL)
	{
		if(XUTIL_IsTimeAvailable (&isTimeAvailable)==X_OK)
		{
			if(isTimeAvailable == XTRUE)
			{
				lock_stat = XCATALOG_Lock (HDebugCatalog);

				if(lock_stat == X_OK)
				{
					if(DebugTimeIsAvailable == XFALSE)
					{
						/* We want to start catalog printouts only once */
						DebugTimeIsAvailable = XTRUE;
						CatalogDebugData.m_nProgramID = XPROGRAM_ID_ILLEGAL;
						CatalogDebugData.m_bFull = XFALSE;

						CATALOG_DEBUG_OnTimer(XPROGRAM_ID_ILLEGAL, XFALSE);

						CATALOG_RunJournal();
					}

					XCATALOG_Unlock(HDebugCatalog);
				}
			}
		}

		if(DebugTimeIsAvailable == XFALSE)
		{
			/* First time (if there is not time available in the system yet) we want 
			to print the whole catalog before it was updated by DeleteCleanup function */
			CATALOG_DEBUG_OnTimer(XPROGRAM_ID_ILLEGAL, XFALSE);
		}
	}
}

/*===========================================================================*/
PUBFUNC void CATALOG_DEBUG_Term(void)
{
	CATALOG_StopJournal();

	ALARM_ClearREL(&CatalogDebugAlarm);

	CatalogDebugData.m_nProgramID = XPROGRAM_ID_ILLEGAL;
	CatalogDebugData.m_bFull = XFALSE;

	XCATALOG_Close(HDebugCatalog);

	DebugTimeIsAvailable = XFALSE;

	HDebugCatalog=XCATHANDLE_ILLEGAL;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_DEBUG_ReceiveMessage(XMSG *msg, XBOOL *b_used)
{
    XDEBUG_DEFINE_FUNC(CATALOG_DEBUG_ReceiveMessage)

	if(msg != XNULL)
	{
		switch (msg->XTYPE) 
		{
		case E_PSC_NOTIFY_INTERNAL_CATALOG_DEBUG_TIMER :
			CATALOG_DEBUG_OnTimer((XPROGRAM_ID)(msg->info.l[0]), (XBOOL)(msg->info.l[1]));
			break;
		default:
			break;
		}
	}
    return X_OK;
}

/*===========================================================================*/
PUBFUNC void CATALOG_DEBUG_SaveAction(XPROGRAM_ID nProgramId,
									  XCATHANDLE hCatalog,
									  XCATALOG_JOURNAL_ACTION eAction,
									  XULONG nData)
{
    XDEBUG_DEFINE_FUNC(CATALOG_DEBUG_SaveAction)
	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	XTIME currentTime = XTIME_NULL;
	JOURNAL_ENTRY* pEntry = XNULL;

	if((nProgramId == XPROGRAM_ID_ILLEGAL) || (hCatalog == XCATHANDLE_ILLEGAL) ||
		(eAction >= E_XCATALOG_JOURNAL_ACTION_LAST) || (Journal.m_bRunning == XFALSE))
	{
		return;
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (hCatalog);
        stat = cat_lock_stat;
    }
	XERR_OK_GO(stat);

	stat = CATALOG_Journal_FindProgram(nProgramId, &pEntry);
	if(stat == XSTATUS_NO_MATCH)
	{
		stat = CATALOG_Journal_FindFreeEntry(&pEntry);
		if(stat == XSTATUS_NO_MATCH)
		{
			Journal.m_bOverflowed = XTRUE;
			stat = X_OK;
		}
	}
	XERR_OK_GO(stat);

	if(Journal.m_bOverflowed == XFALSE)
	{
		if(pEntry == XNULL)
		{
			XERR_RAISE(stat, XSTATUS_NO_MATCH);
		}

		stat = TDATE_GetCurrent(&currentTime);
		XERR_OK_GO(stat);

		pEntry->m_nProgramId = nProgramId;

		switch (eAction)
		{
		case E_XCATALOG_JOURNAL_ACTION_BOOK:
			pEntry->m_hBookingCatalog = hCatalog;
			pEntry->m_nBookingTime = currentTime.time;
			break;
		case E_XCATALOG_JOURNAL_ACTION_DELETE:
			pEntry->m_hDeleteCatalog = hCatalog;
			pEntry->m_nDeletionTime = currentTime.time;
			break;
		case E_XCATALOG_JOURNAL_ACTION_MODIFY:
			pEntry->m_hModificationCatalog=hCatalog;
			pEntry->m_nLastChangedPropertyId = (XCATALOG_PROP)nData;
			pEntry->m_nLastModificationTime = currentTime.time;
			break;
		default:
			break;
		}
	}

	XDEBUG_EXIT_POINT;
	/* do not want to cause failures due to debug functions */
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (hCatalog);
	return;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_DisplayProg (XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(CATALOG_DisplayProg)
    
    XSTATUS stat = X_OK;						                        /*function status*/

    stat = CTLG_DEBUG_GeneralStaticInfo(cat_handle, prog_handle);
    XERR_GO(stat == XSTATUS_OK);

    stat = CTLG_DEBUG_GeneralStaticExtInfo(cat_handle, prog_handle);
    XERR_GO(stat == XSTATUS_OK);

    stat = CTLG_DEBUG_GeneralDynamicInfo(cat_handle, prog_handle);
    XERR_GO(stat == XSTATUS_OK);
    
    stat = CTLG_DEBUG_GeneralDynamicExtInfo(cat_handle, prog_handle);
    XERR_GO(stat == XSTATUS_OK);

    stat = CTLG_DEBUG_ManualRecInfo(cat_handle, prog_handle);
    XERR_GO(stat == XSTATUS_OK);

    stat = CTLG_DEBUG_PPVInfo(cat_handle, prog_handle);
    XERR_GO(stat == XSTATUS_OK);
    
    stat = CTLG_DEBUG_PurchaseFromDiskInfo(cat_handle, prog_handle);
    XERR_GO(stat == XSTATUS_OK);
    
    stat = CTLG_DEBUG_XpushInfo(cat_handle, prog_handle);
    XERR_GO(stat == XSTATUS_OK);

    stat = CTLG_DEBUG_SeriesInfo(cat_handle, prog_handle);
    XERR_GO(stat == XSTATUS_OK);
    
    /*plugin debug*/
    stat = CTLG_PLUGINS_PrintDebug(cat_handle, prog_handle);
    XERR_GO(stat == XSTATUS_OK);

    XDEBUG_EXIT_POINT
	return (stat);

}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_ShortDisplayProg (XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(CATALOG_ShortDisplayProg)
	
    XSTATUS stat = X_OK;						                        /*function status*/

    stat = CTLG_DEBUG_GeneralStaticInfo(cat_handle, prog_handle);
    XERR_GO(stat == XSTATUS_OK);

    stat = CTLG_DEBUG_GeneralDynamicInfo(cat_handle, prog_handle);
    XERR_GO(stat == XSTATUS_OK);
    
    stat = CTLG_DEBUG_ManualRecInfo(cat_handle, prog_handle);
    XERR_GO(stat == XSTATUS_OK);

    stat = CTLG_DEBUG_PPVInfo(cat_handle, prog_handle);
    XERR_GO(stat == XSTATUS_OK);
    
    stat = CTLG_DEBUG_PurchaseFromDiskInfo(cat_handle, prog_handle);
    XERR_GO(stat == XSTATUS_OK);
    
    stat = CTLG_DEBUG_XpushInfo(cat_handle, prog_handle);
    XERR_GO(stat == XSTATUS_OK);

    stat = CTLG_DEBUG_SeriesInfo(cat_handle, prog_handle);
    XERR_GO(stat == XSTATUS_OK);
    



    
    XDEBUG_EXIT_POINT
	return (stat);

}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_PrintCatalogInfo(XCATHANDLE cat_handle, XBOOL is_warn)
{
	XDEBUG_DEFINE_FUNC(CATALOG_PrintCatalogInfo)

	XUCHAR		cat_name[CATALOG_MAX_NAME_SIZE];
	XCLIENT_ID	client_id = XCLIENT_ILLEGAL_ID;
	filterFUNC	view_filter_func = XNULL;
	sortFUNC	view_sort_func = XNULL;
#ifdef ENABLE_LP64_SUPPORT
	XFILTER_FUNC_TYPE view_filter_type =  E_XFILTER_NONE;
	XSORT_FUNC_TYPE view_sort_type = E_XSORT_NONE;
#else
	XFILTER_FUNC_TYPE view_filter_type = (XFILTER_FUNC_TYPE)XNULL;
	XSORT_FUNC_TYPE view_sort_type = (XSORT_FUNC_TYPE)XNULL;
#endif

	XUCHAR client_name[XCLIENT_MAX_NAME_LEN];

	cat_name[0] = '\0'; 
	client_name[0] = '\0'; 

	CATALOG_GetCatalogName(cat_handle,cat_name);

	XCATALOG_GetClient(cat_handle,&client_id);
    if (client_id != XCLIENT_ILLEGAL_ID)
    {
        XCLIENT_GetPropString(client_id,E_XCLIENT_PROP_NAME,(XUCHAR*)client_name);
    }

	CATALOG_GetFilterSort(cat_handle,&view_filter_func,&view_sort_func);
	APPFUNC_GetTypeByFilter(view_filter_func,&view_filter_type);
	APPFUNC_GetTypeBySort(view_sort_func,&view_sort_type);

	if(is_warn == XTRUE)
    {
        XDEBUG_WARNING_6(0u, 
		    "CATALOG handle:0x%x,name:%s,client_id:%d,client_name:%s,filter:%d,sort:%d",
             cat_handle,cat_name,client_id,client_name,view_filter_type,view_sort_type);
	}
	else
    {
        XDEBUG_LOW_REPORT_6(0u, 
		    "CATALOG handle:0x%x,name:%s,client_id:%d,client_name:%s,filter:%d,sort:%d",
		     cat_handle,cat_name,client_id,client_name,view_filter_type,view_sort_type);
	}

	return XSTATUS_OK;
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_PrintEventStrategyString(_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_PrintEventStrategyString)

	XSTATUS stat = X_OK;
	XUCHAR	strategy_str[XCATALOG_MAX_DEBUG_STRING_LENGTH]; /* strategy string */

	if (stat == X_OK) {
		stat = CATALOG_GetEventStrategyString(cat_handle,prog_handle,strategy_str);
	}

	XDEBUG_LOW_REPORT_1(0u, 
		"Strategy: %s",strategy_str);

	return XSTATUS_OK;
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_return (_in_ XSTATUS stat, _in_ int lineNum)
{
	XDEBUG_DEFINE_FUNC(CATALOG_return)

	if (stat != X_OK) {
		XDEBUG_HIGH_REPORT_3(0u,"stat= %d =0x%x, in line= %d.",stat, stat, lineNum);
	}

	return (stat);
}
/*===========================================================================================
                  PRIVATE FUNCTIONS
===========================================================================================*/

PRVFUNC void CATALOG_InitJournal(void)
{
    XDEBUG_DEFINE_FUNC(CATALOG_InitJournal)
	int i = 0;

	for(i=0; i<MAX_JOURNAL_ENTRIES; i++)
	{
		CATALOG_Journal_CleanEntry(Journal.Entries+i);
	}

	Journal.m_bRunning = XFALSE;
	Journal.m_bOverflowed = XFALSE;
}

/*===========================================================================*/
PRVFUNC void CATALOG_RunJournal(void)
{
    XDEBUG_DEFINE_FUNC(CATALOG_RunJournal)

	if(Journal.m_bRunning == XFALSE)
	{
		Journal.m_bRunning=XTRUE;	
	}
}

/*===========================================================================*/
PRVFUNC void CATALOG_StopJournal(void)
{
	Journal.m_bRunning = XFALSE;
}

/*===========================================================================*/
PRVFUNC void CATALOG_Journal_CleanEntry(JOURNAL_ENTRY* pEntry)
{
	pEntry->m_nProgramId = XPROGRAM_ID_ILLEGAL;
	pEntry->m_hBookingCatalog = XCATHANDLE_ILLEGAL;
	pEntry->m_nBookingTime = 0;
	pEntry->m_hDeleteCatalog = XCATHANDLE_ILLEGAL;
	pEntry->m_nDeletionTime = 0;
	pEntry->m_hModificationCatalog = XCATHANDLE_ILLEGAL;
	pEntry->m_nLastChangedPropertyId = XCATALOG_PROP_ILLEGAL;
	pEntry->m_nLastModificationTime = 0;
}

/*===========================================================================*/
PRVFUNC XSTATUS CATALOG_Journal_FindProgram(XPROGRAM_ID nProgramId, 
											JOURNAL_ENTRY** ppEntry)
{
	int i = 0;

	if(ppEntry != XNULL)
	{
		*ppEntry = XNULL;
		for(i=0; i<MAX_JOURNAL_ENTRIES; i++)
		{
			if(Journal.Entries[i].m_nProgramId == nProgramId)
			{
				*ppEntry = Journal.Entries+i;
				return X_OK;
			}
		}
	}

	return XSTATUS_NO_MATCH;
}

/*===========================================================================*/
PRVFUNC XSTATUS CATALOG_Journal_FindFreeEntry(JOURNAL_ENTRY** ppEntry)
{
	int i=0;

	if(ppEntry != XNULL)
	{
		*ppEntry = XNULL;
		for(i=0; i<MAX_JOURNAL_ENTRIES; i++)
		{
			if(Journal.Entries[i].m_nProgramId == XPROGRAM_ID_ILLEGAL)
			{
				*ppEntry = Journal.Entries+i;
				return X_OK;
			}
		}
	}
	return XSTATUS_NO_MATCH;
}

/*===========================================================================*/
PRVFUNC void CATALOG_Journal_PrintItem(JOURNAL_ENTRY* pEntry)
{
    XDEBUG_DEFINE_FUNC(CATALOG_Journal_PrintItem)

	XSTATUS stat = X_OK;
	XCLIENT_ID nClientId = XCLIENT_ILLEGAL_ID;
    XCHAR pcClientName[XCLIENT_MAX_NAME_LEN] = "";
	XTIME print_time = XTIME_NULL;
    XUCHAR pcTime[40];
	XCATHANDLE hCatalog = XCATHANDLE_ILLEGAL;
	XPROGHANDLE hProgram = XPROGHANDLE_ILLEGAL;

	if((pEntry == XNULL) || (pEntry->m_nProgramId == XPROGRAM_ID_ILLEGAL))
	{
		return;
	}

    XDEBUG_LOW_REPORT_1( 0u ,
		"Display for ProgramId=%d \n", pEntry->m_nProgramId);
	if(pEntry->m_hBookingCatalog != XCATHANDLE_ILLEGAL)
	{
		stat = XCATALOG_GetClient(pEntry->m_hBookingCatalog, &nClientId);
		if(nClientId == XCLIENT_ILLEGAL_ID)
		{
			stat = X_ERROR;
		}

		if(stat == X_OK)
		{
			stat = XCLIENT_GetPropString(nClientId, E_XCLIENT_PROP_NAME, (XUCHAR*)pcClientName);
		}

		if(stat == X_OK)
		{
			print_time.time = pEntry->m_nBookingTime;
			print_time.milli = 0;
			stat = TYPE2STR_Xtime (print_time, pcTime);
			if(stat == XSTATUS_TIME_NOT_AVAILABLE) {
				strcpy((char *)pcTime,"XX:XX:XX");
				pcTime[strlen((char *)pcTime)] = '\0';
				stat = X_OK;
			}
		}

		if(stat == X_OK)
		{
			XDEBUG_LOW_REPORT_3( 0u ,
				"Client requested booking = [%s], Catalog handle = 0x%x, Booking time = %s \n", 
				pcClientName, pEntry->m_hBookingCatalog, pcTime);
		}
		stat = X_OK;
	}

	if(pEntry->m_hDeleteCatalog != XCATHANDLE_ILLEGAL)
	{
		stat = XCATALOG_GetClient(pEntry->m_hDeleteCatalog, &nClientId);
		if(nClientId == XCLIENT_ILLEGAL_ID)
		{
			stat = X_ERROR;
		}

		if(stat == X_OK)
		{
			stat = XCLIENT_GetPropString(nClientId, E_XCLIENT_PROP_NAME, (XUCHAR*)pcClientName);
		}

		if(stat == X_OK)
		{
			print_time.time = pEntry->m_nDeletionTime;
			print_time.milli = 0;
			stat = TYPE2STR_Xtime (print_time, pcTime);
			if(stat == XSTATUS_TIME_NOT_AVAILABLE) {
				strcpy((char *)pcTime,"XX:XX:XX");
				pcTime[strlen((char *)pcTime)] = '\0';
				stat = X_OK;
			}
		}

		if(stat == X_OK)
		{
			XDEBUG_LOW_REPORT_3( 0u ,
				"Client requested deletion = [%s], Catalog handle = 0x%x, Deletion time = %s \n", 
				pcClientName, pEntry->m_hDeleteCatalog, pcTime);
		}
		stat = X_OK;
	}

	if(pEntry->m_hModificationCatalog != XCATHANDLE_ILLEGAL)
	{
		stat = XCATALOG_GetClient(pEntry->m_hModificationCatalog, &nClientId);
		if(nClientId == XCLIENT_ILLEGAL_ID)
		{
			stat = X_ERROR;
		}

		if(stat == X_OK)
		{
			stat = XCLIENT_GetPropString(nClientId, E_XCLIENT_PROP_NAME, (XUCHAR*)pcClientName);
		}

		if(stat == X_OK)
		{
			print_time.time = pEntry->m_nLastModificationTime;
			print_time.milli = 0;
			stat = TYPE2STR_Xtime (print_time, pcTime);
			if(stat == XSTATUS_TIME_NOT_AVAILABLE) {
				strcpy((char *)pcTime,"XX:XX:XX");
				pcTime[strlen((char *)pcTime)] = '\0';
				stat = X_OK;
			}
		}

		if(stat == X_OK)
		{
			XDEBUG_LOW_REPORT_4( 0u ,
				"Client requested modification:[%s],Cat handle:[0x%x],Last modified property:[%d],Modification time:[%s]", 
				pcClientName, pEntry->m_hModificationCatalog, pEntry->m_nLastChangedPropertyId, pcTime);
		}
		stat = X_OK;
	}

	hCatalog = CATALOG_DEBUG_GetHandle();
	XERR_GO(hCatalog != XCATHANDLE_ILLEGAL);

	stat = XCATALOG_FindById(hCatalog, &hProgram, pEntry->m_nProgramId);

	if(stat == X_OK)
	{
		stat = CATALOG_ShortDisplayProg(hCatalog, hProgram);
	}

	XDEBUG_EXIT_POINT;
	return;
}

/*===========================================================================*/
PRVFUNC void CATALOG_Journal_Display()
{
    XDEBUG_DEFINE_FUNC(CATALOG_Journal_Display)

	int i = 0;

	if(Journal.m_bRunning && !Journal.m_bOverflowed)
	{
		for(i=0; i<MAX_JOURNAL_ENTRIES; i++)
		{
			if(Journal.Entries[i].m_nProgramId != XPROGRAM_ID_ILLEGAL)
			{
				CATALOG_Journal_PrintItem(Journal.Entries+i);
			}
		}
	}

	return;
}

/*===========================================================================*/
PRVFUNC void CATALOG_Journal_Clear()
{
    XDEBUG_DEFINE_FUNC(CATALOG_Journal_Clear)

	int i = 0;

	for(i=0; i<MAX_JOURNAL_ENTRIES; i++)
	{
		if(Journal.Entries[i].m_nProgramId != XPROGRAM_ID_ILLEGAL)
		{
			CATALOG_Journal_CleanEntry(Journal.Entries+i);
		}
	}
	Journal.m_bOverflowed = XFALSE;
}

/*===========================================================================*/
PRVFUNC XSTATUS CATALOG_DEBUG_NotifyFunc(ALARM_REL *timer)
{

    XDEBUG_DEFINE_FUNC(CATALOG_DEBUG_NotifyFunc)

    XMSG msg;

    msg.XCLASS = PSC_MSG_CLASS;
    msg.XTYPE = E_PSC_NOTIFY_INTERNAL_CATALOG_DEBUG_TIMER;
	msg.info.l[0] = ((CATALOG_DEBUG_DATA*)(timer->userdata))->m_nProgramID;
	msg.info.l[1] = (XLONG)(((CATALOG_DEBUG_DATA*)(timer->userdata))->m_bFull);
    XTV_SendMessage(&msg);

    return X_OK;
}

/*===========================================================================*/
PRVFUNC XCATHANDLE CATALOG_DEBUG_GetHandle(void)
{
	return HDebugCatalog;
}

/*===========================================================================*/
PRVFUNC XSTATUS CATALOG_DEBUG_Display (XCATHANDLE cat_handle,
									   DEBUG_TYPE is_type,
									   XPROGRAM_ID last_program_id)
{

    XDEBUG_DEFINE_FUNC(CATALOG_DEBUG_Display)

    XSTATUS stat = X_OK;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XULONG size = 0;
    XULONG i = 0;
	XULONG indx = 0; /* actual index of entry to dislpay */
    XTIME current_time = XTIME_NULL;
    XUCHAR time_str [40];
    XUCHAR handle_str[CATALOG_MAX_NAME_SIZE];
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

	time_str[0] = '\0'; /* clear time string */
	handle_str[0] = '\0'; /* clear handle string */

    /*FOR QC*/
    XDEBUG_LOW_REPORT_0( 0u ,
					"QC:Catalog Content\n");

	/*get time*/
    if (stat == X_OK)
        stat = TDATE_GetCurrent (&current_time);
    if (stat == X_OK) {
		stat = TYPE2STR_Xtime (current_time, time_str);
		if(stat == XSTATUS_TIME_NOT_AVAILABLE) {
			strcpy((char *)time_str,"XX:XX:XX");
			time_str[strlen((char *)time_str)] = '\0';
			stat = X_OK;
		}
    }
    else {
        strcpy ((char*)time_str, "time unavailable");
        stat = X_OK;
    }

	if (stat == X_OK)
		stat = CATALOG_GetCatalogName(cat_handle,handle_str);

    /*scan the catalog and display programs*/
    if (stat == X_OK){
        stat = XCATALOG_GetNumItems (cat_handle, &size);
		
    	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	/* We want to print the whole catalog if there is the Full display is requested or
	it is continue of the previous display or Journal is overflowed or Journal is not running */
	if((stat == X_OK ) &&((is_type == LONG_DEBUG) || (last_program_id != XPROGRAM_ID_ILLEGAL) || 
		(Journal.m_bOverflowed) || (!Journal.m_bRunning))) 
	{

		if (stat == X_OK) 
		{
					
			if (is_type != LONG_DEBUG) 

			{
      			XDEBUG_LOW_REPORT_2( 0u ,"=======Begin:CATALOG_SHORT_DISPLAY==handle:%s,size:%d======\n",handle_str, size);
				
			}else
			{
			
				XDEBUG_LOW_REPORT_2( 0u ,"=======Begin:CATALOG_DISPLAY==handle:%s,size:%d======\n",
						handle_str, size);
			}

			
			XDEBUG_LOW_REPORT_1( 0u ,"=======TIME:%s========\n", time_str);
			
			for (i = 0;(i < size) && (stat == X_OK);i++)
			{ 
	
				
			/*get program*/
				if (stat == X_OK) 
				{
					stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
				}
				/*display event*/
				if (stat == X_OK) 
				{
					if (is_type == LONG_DEBUG) 
					{
						CATALOG_DisplayProg (cat_handle,prog_handle);
					}
					else 
					{
					
						
						CATALOG_ShortDisplayProg (cat_handle, prog_handle);
					}
				}
				else
				{
					XDEBUG_ERROR_2 (0u, "item:%d,stat:0x%x\n", indx, stat);
				}
				
			} /*if  for */
			
		
			if (is_type != LONG_DEBUG) 
			{
				XDEBUG_LOW_REPORT_2( 0u ,"=======End:CATALOG_SHORT_DISPLAY==handle:%s,size:%d======\n",handle_str, size);
			
			}else
			{
			
				 XDEBUG_LOW_REPORT_2( 0u ,"=======End:CATALOG_DISPLAY==handle:%s,size:%d======\n",handle_str, size);

			}
			XDEBUG_LOW_REPORT_1( 0u ,"=======END:TIME :%s========\n", time_str);

			if(Journal.m_bOverflowed)
			{
				CATALOG_Journal_Clear();
			}
		}
	}
	else if ((is_type == SHORT_DEBUG) && (stat == X_OK))
	{


	
		XDEBUG_LOW_REPORT_2( 0u ,"=======Begin:CATALOG_SHORT_DISPLAY==handle:%s,size:%d======\n",handle_str, size);
		
		XDEBUG_LOW_REPORT_1( 0u ,"=======TIME:%s========\n", time_str);
		
		for (i = 0;(i < size) &&  (stat == X_OK);i++) 

		{
			
			stat = XCATALOG_GetItem (cat_handle, &prog_handle, i );

			if (stat == X_OK)
					stat = CATALOG_ShortDisplayProg (cat_handle, prog_handle);
		}

		XDEBUG_LOW_REPORT_2( 0u ,"=======End:CATALOG_SHORT_DISPLAY==handle:%s,size:%d======\n",
			handle_str, size);

		
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 

		XDEBUG_LOW_REPORT_0( 0u ,"=======Begin:TRANSCODE_SHORT_DISPLAY========\n");

        TRANSCODE_Display();
		XDEBUG_LOW_REPORT_0( 0u ,"=======End:TRANSCODE_SHORT_DISPLAY============\n");
#endif
		
		XDEBUG_LOW_REPORT_1( 0u ,"=======END:TIME :%s========\n", time_str);

	}else if( (is_type == JOURNAL_DEBUG) && (stat == X_OK)){
	
	

 
		XDEBUG_LOW_REPORT_2( 0u ,"=======Begin:CATALOG_JOURNAL_DISPLAY==handle:%s,Total Record Size:%d======\n",handle_str, size);
			
		XDEBUG_LOW_REPORT_1( 0u ,"=======TIME:%s========\n", time_str);
				

		CATALOG_Journal_Display();
		CATALOG_Journal_Clear();
 		
		XDEBUG_LOW_REPORT_2( 0u ,
			"=======End:CATALOG_JOURNAL_DISPLAY==handle:%s,size:%d======\n",handle_str, size);

		
		XDEBUG_LOW_REPORT_1( 0u ,"=======END:TIME :%s========\n", time_str);


	}

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;



    return CATALOG_DEBUG_RETURN (stat);

   
}


/*===========================================================================*/
PRVFUNC void CATALOG_DEBUG_ScheduleNextDisplay(XPROGRAM_ID program_id, 
										 XBOOL is_full,
										 XDURATION time_out)
{
	if(DebugTimeIsAvailable == XTRUE)
	{
		ALARM_ClearREL(&CatalogDebugAlarm);

		CatalogDebugData.m_nProgramID = program_id;
		CatalogDebugData.m_bFull = is_full;

		CatalogDebugAlarm.timer_proc = CATALOG_DEBUG_NotifyFunc;
		CatalogDebugAlarm.userdata = &CatalogDebugData;
		CatalogDebugAlarm.repeat = XFALSE; 
		CatalogDebugAlarm.milli = time_out;
		ALARM_SetREL(&CatalogDebugAlarm);
	}
}

/*===========================================================================*/
PRVFUNC void CATALOG_DEBUG_OnTimer(XPROGRAM_ID nProgramID, XBOOL bFull)
{
    XDEBUG_DEFINE_FUNC(CATALOG_DEBUG_OnTimer)

    XSTATUS stat = X_OK;
	XCATHANDLE hCatalog = XCATHANDLE_ILLEGAL;
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
      static int	long_Counter = 0;
      static int  short_counter =0;
#endif
	
	ALARM_ClearREL(&CatalogDebugAlarm);

	hCatalog = CATALOG_DEBUG_GetHandle();

	if(hCatalog == XCATHANDLE_ILLEGAL)
	{
		stat = XCATALOG_ERR_INVALID_PARAMS;
	}
	XERR_OK_GO(stat);

	/* If it is the next display part, then just display it */

	/* otherwise define which of the displays is required and start it */
	long_Counter++;
	short_counter++;
	if (long_Counter == CATALOG_FULL_DISPLAY_PERIOD) 
	{
			long_Counter = 0;
			short_counter = 0;
		
			stat = CATALOG_DEBUG_Display(hCatalog, LONG_DEBUG, XPROGRAM_ID_ILLEGAL); /* Show full debug every 5 minutes */
	}else if (short_counter == CATALOG_DISPLAY_PERIOD)
	{
			short_counter =0;
			stat = CATALOG_DEBUG_Display(hCatalog, SHORT_DEBUG, XPROGRAM_ID_ILLEGAL); 

	}
	else 
	{

			if (Journal.m_bOverflowed ){
				short_counter =0;
			}
			stat = CATALOG_DEBUG_Display(hCatalog, JOURNAL_DEBUG, XPROGRAM_ID_ILLEGAL); 
    }
	
	
	XDEBUG_EXIT_POINT;

	/* We do not want to stop CATALOG debug printouts in any case */
	CATALOG_DEBUG_ScheduleNextDisplay(XPROGRAM_ID_ILLEGAL, XFALSE, CATALOG_JOURNAL_DISPLAY_PERIOD);

	return;
}
/*===========================================================================*/
PRVFUNC XSTATUS CTLG_DEBUG_GeneralStaticInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(G1_GS)
	
    XSTATUS stat = X_OK;						                        /*function status*/
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;	                        /*program id*/
    XBOOL is_init = XFALSE;						                        /*is property initialized*/
    XUCHAR event_name [MW_MAX_EVENT_NAME];		                        /*name of program*/
    XUCHAR channel_name [MW_MAX_EVENT_NAME];                            /*channel name*/
    XLOCATOR_EVENT event_ref;                                           /*event ref*/
    XUCHAR event_ref_str [PSCTYPE_MAX_LOCATOR_STRING_LEN];				/*event ref str*/
    XDATA data;
    XTIME start_time = XTIME_NULL;					                    /*program start time*/
    XUCHAR start_time_str [XCATALOG_TIME_STR_LENGTH];		            /*time str*/
    XDURATION duration = XDURATION_NULL;		                        /*program duration*/
    XCLIENT_ID client_id = XCLIENT_ILLEGAL_ID;                          /*client id*/
	XCHAR client_name[XCLIENT_MAX_NAME_LEN] = "";                       /*client name*/
    XRCM_JOB_HANDLE	rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;           /*rcm job handle*/
    XCATALOG_CONTENT_MOVE_STATE content_move_state = E_XCATALOG_CONTENT_MOVE_STATE_UNDEF;
    XBOOL isAvailable = XTRUE;

    XCONTENT_ENCRYPTION_TYPE encryption_type = XCONTENT_ENCRYPTION_TYPE_UNDEF;

    /*program id*/
    stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);
    XERR_GO(stat == XSTATUS_OK);

    /*event name*/
    stat = XCATALOG_IsPropInitialized (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_NAME, &is_init);
    XERR_GO(stat == XSTATUS_OK);

    if (is_init == XTRUE)
    {
        stat = XCATALOG_GetPropString (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_NAME, event_name);
        XERR_GO(stat == XSTATUS_OK);
    }
    else
    {
        strcpy((char *)event_name, "none");
    }

    /*channel name*/
    stat = XCATALOG_IsPropInitialized (cat_handle, prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, &is_init);
    XERR_GO(stat == XSTATUS_OK);

    if (is_init == XTRUE)
    {
        stat = XCATALOG_GetPropString (cat_handle, prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, channel_name);
        XERR_GO(stat == XSTATUS_OK);
    }
    else 
    {
            strcpy ((char*)channel_name, "none");
    }

    /*locator event*/
    data.data=(XUCHAR*)&event_ref;
	data.length=sizeof(event_ref);

    stat = XCATALOG_GetPropData (cat_handle,prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &data);
    XERR_GO(stat == XSTATUS_OK);
	
    /*event locator string*/
   	stat = TYPE2STR_XlocatorEvent(&event_ref, event_ref_str);
    XERR_GO(stat == XSTATUS_OK);

    /*start time*/
    start_time.milli = 0;
    stat = XCATALOG_GetPropNumber (cat_handle,prog_handle, E_XCATALOG_PROP_START_TIME, (XULONG *) &(start_time.time));
    XERR_GO(stat == XSTATUS_OK);

    stat = TYPE2STR_Xtime (start_time, start_time_str);
	if(stat == XSTATUS_TIME_NOT_AVAILABLE) {
		strcpy((char *)start_time_str,"XX:XX:XX");
		start_time_str[strlen((char *)start_time_str)] = '\0';
		stat = XSTATUS_OK;
	}	
     XERR_GO(stat == XSTATUS_OK);
    
    /*duration*/
    stat = XCATALOG_GetPropNumber (cat_handle,prog_handle, E_XCATALOG_PROP_DURATION, (XULONG *) &duration);
    XERR_GO(stat == XSTATUS_OK);

    /*booking client*/
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID, &client_id);
    XERR_GO(stat == XSTATUS_OK);
	
	stat = XCLIENT_GetPropString(client_id, E_XCLIENT_PROP_NAME, (XUCHAR*)client_name);
    XERR_GO(stat == XSTATUS_OK);

    stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_MOVE_STATE,(XULONG *)&content_move_state);
    XERR_GO(stat == XSTATUS_OK);

    stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
    XERR_GO(stat == XSTATUS_OK);
    /*rcm job handle*/
    XRCM_GetRecordJobByProgId(prog_id, &rcm_job_handle);

    stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE,&encryption_type);

    /*print debug*/
    XDEBUG_LOW_REPORT_5(0u,
                        "QC:id:%d,prog:[%d],name:[%s],channel:[%s],locator:[%s]",
                         prog_id, prog_handle, event_name, channel_name, event_ref_str);
     
    XDEBUG_LOW_REPORT_6(0u,
                        "start_time:[%s],duration:[%d],client:[%s],rcm_job:[0x%x],Content_Move_State:[%d],isAvailable:[%d]",
                        start_time_str, duration, client_name, rcm_job_handle,content_move_state,isAvailable);

                       
     XDEBUG_LOW_REPORT_1(0u,
                        "content_encryption_type:[%d]",
                         encryption_type);

	XDEBUG_EXIT_POINT
	return (stat);

}
/*===========================================================================*/
PRVFUNC XSTATUS CTLG_DEBUG_GeneralStaticExtInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(G2_ES)
	
    XSTATUS stat = X_OK;                                    /*function status*/
    XBOOL is_sec_prop_available = XFALSE;                   /*are secondary properties available*/
    XBOOL is_prim_prop_available = XFALSE;                  /*dummy*/
    XBOOL is_init;                                          /*is property initialized*/
    XUCHAR desc[XTVSER_CONFIG_MAX_SYNOPSIS_SIZE];		    /*description of program (synopsis)*/
    XTIME booking_time = XTIME_NULL;                        /*booking time*/   
    XUCHAR booking_time_str[XCATALOG_TIME_STR_LENGTH];    


    /*synopsis is a secondary property - if disk is down - do not wake it up*/
    stat = XINFO_IsRecordAvailable(cat_handle, prog_handle, &is_prim_prop_available, &is_sec_prop_available);
	XERR_GO(stat == XSTATUS_OK);							        
                                     
    /*description of program (synopsis)*/
    /*is secondary property available*/
    if (is_sec_prop_available == XTRUE)
    {
    stat = XCATALOG_IsPropInitialized (cat_handle,prog_handle, E_XCATALOG_PROP_EXT_EVENT_DESCR, &is_init);
    XERR_GO(stat == XSTATUS_OK);

    if (is_init == XTRUE)
    {
        stat = XCATALOG_GetPropString (cat_handle,prog_handle, E_XCATALOG_PROP_EXT_EVENT_DESCR, desc);
        XERR_GO(stat == XSTATUS_OK);
    }
    else
    {
        strcpy ((char*)desc, "none");
    }
    }
    else
    {
         strcpy ((char*)desc, "--unavailable--");
    }
    
    /*booking time*/
    booking_time.milli = 0;
    stat = XCATALOG_GetPropNumber (cat_handle,prog_handle, E_XCATALOG_PROP_BOOKING_TIME, (XULONG *) &(booking_time.time));
    XERR_GO(stat == XSTATUS_OK);

    stat = TYPE2STR_Xtime (booking_time, booking_time_str);
	if(stat == XSTATUS_TIME_NOT_AVAILABLE) {
		strcpy((char *)booking_time_str,"XX:XX:XX");
		booking_time_str[strlen((char *)booking_time_str)] = '\0';
		stat = XSTATUS_OK;
	}
    XERR_GO(stat == XSTATUS_OK);
    
    /*print debug*/
    XDEBUG_LOW_REPORT_2(0u,
                        "desc:[%s],book_time:[%s]",
                         desc, booking_time_str);

    XDEBUG_EXIT_POINT
	return (stat);   
}
/*===========================================================================*/
PRVFUNC XSTATUS CTLG_DEBUG_GeneralDynamicInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(G3_GD)

    XSTATUS stat = X_OK;						                        /*function status*/
    XEVENT_STATUS event_status = E_XEVENT_STAT_ILLEGAL;                 /*program status*/
    char *event_status_str;		
    char *booking_status_str = "";                                      /*record/remind booking status*/
    XULONG content_status = E_XCONTENT_STATUS_ILLEGAL;                  /*content status*/
    char *content_status_str = ""; 
    XBOOL is_cancelled = XFALSE;                                        /*is cancelled*/
    XUCHAR record_state = E_RECORD_STATE_UNDEF;                         /*record status*/
    char *record_status_str = "";   
    XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;              /*history state*/
    XBOOL is_failed = XFALSE;                                           /*is failed*/
    XBOOL is_hidden = XFALSE;                                           /*is hidden*/
    XBOOL is_temp = XFALSE;                                             /*is temp*/
    XBOOL is_deleted = XFALSE;                                          /*is deleted*/
    XBOOL is_to_del = XFALSE;                                           /*is to be deleted*/
    XUCHAR bool_prop_str[BOOL_PROP_LAST+1]= "";
    XUCHAR strategy_str[XCATALOG_MAX_DEBUG_STRING_LENGTH];              /*strategy string*/
    XUCHAR file_name_str[XFILE_NAME_MAX_LEN];                           /*file name*/
    XQUOTA_ID quota_id = XQUOTA_ID_ILLEGAL;
    XPRIORITY priority = E_XPRIORITY_NULL;                              /*priority*/
    XTIME expiration_time;                                              /*expiration time*/
    XUCHAR expiration_time_str[XCATALOG_TIME_STR_LENGTH] = "";
    XULONG expiration_policy = 0;                                       /*expiration policy*/
    XBOOL is_review_buffer = XFALSE;                                    /*is review buffer*/
    XBOOL is_sfrb = XFALSE;                                             /*is save from rb*/
    char *rb_str = "";
	char *rec_status_str ="";
	XRECORD_REASON  record_reason=E_XREC_ERR_REASON_OK;
	char *record_reason_str = "";

      
     /*event status*/ 
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *) &event_status);
    XERR_GO(stat == XSTATUS_OK);
    
    /*cancelled*/
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_CANCELLED, &is_cancelled);
    XERR_GO(stat == XSTATUS_OK);

    if (event_status != E_XEVENT_STAT_ILLEGAL)
    {
        event_status_str = TYPE2STR_XeventStatus(event_status);
    }
	else if (is_cancelled == XTRUE)
    {
		event_status_str = "CANCELLED";
    }
    else 
    {
        event_status_str = "none";
    }
    
    /*record/remind booking status*/
    stat = CATALOG_GetBookingStatusString(cat_handle, prog_handle, &booking_status_str);
    XERR_GO(stat == XSTATUS_OK);
    
    /*content status*/
    stat = XCATALOG_GetPropNumber (cat_handle,prog_handle, E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, &content_status);
    XERR_GO(stat == XSTATUS_OK);
    
    content_status_str = TYPE2STR_ContentState(content_status);

    /*record status*/
    stat = XCATALOG_GetPropNumber (cat_handle,prog_handle, E_XCATALOG_PROP_RECORD_STATE, (XULONG *) &record_state);
    XERR_GO(stat == XSTATUS_OK);
   
	record_status_str = TYPE2STR_RecordState(record_state);
    
    /*remove "E_RECORD_STATE_"*/
    record_status_str = record_status_str + 15;

    /*history state*/
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_HISTORY_STATE, (XULONG*) &history_state);
    //TODO: print history state

    /*is failed*/
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_IS_FAILED, &is_failed);
    XERR_GO(stat == XSTATUS_OK);
    
        bool_prop_str[BOOL_PROP_IS_FAILED]='F';
        if (is_failed == XTRUE)
            bool_prop_str[BOOL_PROP_IS_FAILED+1]='+';
        else
            bool_prop_str[BOOL_PROP_IS_FAILED+1]='-';


    /*hidden*/
    stat = CATALOG_IsHiddenItem (cat_handle, prog_handle, &is_hidden);
    XERR_GO(stat == XSTATUS_OK);
    
        bool_prop_str[BOOL_PROP_IS_HIDDEN]='H';
        if (is_hidden == XTRUE)
            bool_prop_str[BOOL_PROP_IS_HIDDEN+1]='+';        
        else
            bool_prop_str[BOOL_PROP_IS_HIDDEN+1]='-'; 
    

    /*temp*/
    stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_temp);
    XERR_GO(stat == XSTATUS_OK);

        bool_prop_str[BOOL_PROP_IS_TEMP]='T';
        if (is_temp == XTRUE)
            bool_prop_str[BOOL_PROP_IS_TEMP+1]='+';        
        else
            bool_prop_str[BOOL_PROP_IS_TEMP+1]='-'; 

    /*deleted or to be deleted*/
    stat = CATALOG_IsDeletedItem (cat_handle, prog_handle, &is_deleted);
    XERR_GO(stat == XSTATUS_OK);

    stat=CATALOG_IsToBeDeletedItem (cat_handle,prog_handle, &is_to_del);
    XERR_GO(stat == XSTATUS_OK);
   
        bool_prop_str[BOOL_PROP_IS_DEL]='D';
        if ((is_deleted == XTRUE) || (is_to_del == XTRUE))
            bool_prop_str[BOOL_PROP_IS_DEL+1]='+';        
        else
            bool_prop_str[BOOL_PROP_IS_DEL+1]='-'; 
    
    bool_prop_str[BOOL_PROP_LAST]= '\0';

    /*booking strategy*/
    stat = CATALOG_GetEventStrategyString(cat_handle,prog_handle,strategy_str);
    XERR_GO(stat == XSTATUS_OK);

    /*file name*/
    file_name_str[0]='\0';
    stat = XCATALOG_GetPropString (cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, file_name_str);
    XERR_GO(stat == XSTATUS_OK);

    /*quota*/
   	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID, (XULONG*) &quota_id);
    XERR_GO(stat == XSTATUS_OK);

    /*priority*/
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_PRIORITY, (XULONG*) &priority);
    XERR_GO(stat == XSTATUS_OK);

    /*expiration time*/
    expiration_time.milli = 0;
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EXPIRATION_TIME, &expiration_time.time);
    XERR_GO(stat == XSTATUS_OK);
    
    stat = TYPE2STR_Xtime (expiration_time,expiration_time_str);
	if(stat == XSTATUS_TIME_NOT_AVAILABLE) {
		strcpy((char *)expiration_time_str,"XX:XX:XX");
		expiration_time_str[strlen((char *)expiration_time_str)] = '\0';
		stat = XSTATUS_OK;
	}
    XERR_GO(stat == XSTATUS_OK);
    
    /*expiration policy*/
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EXPIRATION_POLICY, &expiration_policy);
    XERR_GO(stat == XSTATUS_OK);
    
    /*is review buffer*/
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_REVIEW_BUFFER, &is_review_buffer);
    XERR_GO(stat == XSTATUS_OK);
    
    /*is save from rb*/
    stat = CATALOG_IsSavedOrSaveingItemFromRB (cat_handle, prog_handle, &is_sfrb);
    XERR_GO(stat == XSTATUS_OK);


    if ((is_review_buffer == XTRUE) && (is_sfrb == XTRUE))
    {
        rb_str = "SFRB";
    }
    else if ((is_review_buffer == XFALSE) && (is_sfrb == XTRUE))
    {
        rb_str = "SF";
    }
    else if ((is_review_buffer == XTRUE) && (is_sfrb == XFALSE))
    {
		 rb_str = "RB";       
    }
	else
	{
		 rb_str = "none";
	}


	stat = CATALOG_GetInternalRecStatStr(cat_handle,prog_handle,&rec_status_str);
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_REASON, (XULONG*) &record_reason);
	XERR_GO(stat == XSTATUS_OK);

	record_reason_str = TYPE2STR_XrecordReason(record_reason);

    /*print debug*/
    XDEBUG_LOW_REPORT_8(0u,
        "event_stat:[%s],book_stat:[%s],content_stat:[%s],record_stat:[%s],history_stat:[%d],bool:[%s],internal_rec_stat:[%s],rec_reason:[%s]",
            event_status_str, booking_status_str, content_status_str, record_status_str, history_state, bool_prop_str,rec_status_str,record_reason_str);


    XDEBUG_LOW_REPORT_7(0u,
        "strategy:[%s],file_name:[%s],quota:[%d],priority:[%d],exp_time:[%s],exp_policy:[%d],rb:[%s]",
         strategy_str, file_name_str, quota_id, priority, expiration_time_str, expiration_policy, rb_str);

    XDEBUG_EXIT_POINT
	return (stat);
}


PRVFUNC XSTATUS CATALOG_GetInternalRecStatStr(_in_  XCATHANDLE cat_handle,
											   _in_  XPROGHANDLE prog_handle, 
											   _out_ char** rec_status_str)
{


	XDEBUG_DEFINE_FUNC(CATALOG_GetInternalRecStatStr)

	XSTATUS stat = X_OK;
	XULONG record_stat = E_INTERNAL_REC_NONE;		/*record booking stat*/

	stat = XCATALOG_GetPropNumber(
		cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,(XULONG *) & record_stat);


	if (stat == XSTATUS_OK){

			switch(record_stat){

				case E_INTERNAL_REC_NONE:      *rec_status_str ="REC_NONE";
											   break;


				case E_INTERNAL_REC_TO_RECORD:	*rec_status_str ="TO_RECORD";
												break;


				case E_INTERNAL_REC_START_REQ:
			
												*rec_status_str ="START_REQ";
												break;

				case E_INTERNAL_REC_RECORDING:
					
												*rec_status_str ="RECORDING";
												 break;

					 
				case E_INTERNAL_REC_STOP_REQ:
								
												*rec_status_str ="STOP_REQ";
						 						break;

				case E_INTERNAL_REC_RECORDED:
									
												*rec_status_str ="RECORDED";
						 						 break;

				case E_INTERNAL_LIVE_CHANNEL:
									
											 *rec_status_str ="LIVE CHANNEL";
											  break;

				}

	}


	return stat;


}



/*===========================================================================*/
PRVFUNC XSTATUS CTLG_DEBUG_GeneralDynamicExtInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(G4_ED)

    XSTATUS stat = X_OK;						                        /*function status*/
    XUSHORT parent_rating = 0;                                          /*parent rating*/
    XTIME record_time = XTIME_NULL;				                        /*record time*/
    XUCHAR record_time_str[XCATALOG_TIME_STR_LENGTH] = "";
    XDURATION real_duration = XDURATION_NULL;	                        /*real duration*/
    XRECORD_REASON record_reason = E_XREC_ERR_REASON_OK;                /*record reason*/
    char *record_reason_str = "";
    XBOOL is_past = XFALSE;                                             /*past*/
    XBOOL is_future = XFALSE;                                           /*future*/
    char *pcf_str = "";                                                 /*past/current/future string*/
    XULONG program_size = 0;                                            /*program size*/
    XULONG program_real_size = 0;                                       /*program real size*/
    XULONG program_approx_size = 0;                                     /*program approx size*/
    XUCHAR size_in_percentage = 0;                                      /*size in percentage*/
    XBOOL is_playing = XFALSE;                                          /*playing*/
    XBOOL is_disappeared = XFALSE;                                      /*disappeared*/
    XBOOL is_copied = XFALSE;                                           /*copied*/
    XBOOL is_viewed = XFALSE;                                           /*viewed*/
    XBOOL is_keep = XFALSE;                                             /*keep*/
    XBOOL is_taping_allowed = XFALSE;                                   /*taping allowed*/
    XBOOL is_schedule_changed = XFALSE;                                 /*schedule has changed*/
    XBOOL conflict_marked_del = XFALSE;                                 /*marked by rcm to be deleted because of conflict*/
    XBOOL is_ippv = XFALSE;                                             /*is ippv*/
    XBOOL is_oppv = XFALSE;                                             /*is ippv*/
    XUCHAR bool_prop_ext_str[BOOL_PROPS_EXT_LAST+1];
    XUCHAR stream_encoding_type = XSTREAM_ENCODING_TYPE_UNDEF;          /*stream encoding type*/
    XUCHAR stream_definition_type = XSTREAM_DEFINITION_TYPE_UNDEF;      /*stream definition type*/
    char *stream_definition_type_str = "";
    XULONG planner_flags = F_XPLANNER_FLAGS_UNDEF;                      /*planner flags*/
        
    /*parent rating*/
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_RATING, (XULONG*) &parent_rating);
    XERR_GO(stat == XSTATUS_OK);

    /*record time*/
    record_time.milli = 0;
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_TIME, (XULONG*) &record_time.time);
    XERR_GO(stat == XSTATUS_OK);
   
    stat = TYPE2STR_Xtime (record_time, record_time_str);
	if(stat == XSTATUS_TIME_NOT_AVAILABLE) {
		strcpy((char *)record_time_str,"XX:XX:XX");
		record_time_str[strlen((char *)record_time_str)] = '\0';
		stat = XSTATUS_OK;
	}
    XERR_GO(stat == XSTATUS_OK);
    
    /*duration*/
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION_REAL, (XULONG*) &real_duration);
    XERR_GO(stat == XSTATUS_OK);

    /*record reason*/
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_REASON, (XULONG*) &record_reason);
    XERR_GO(stat == XSTATUS_OK);
    
    record_reason_str = TYPE2STR_XrecordReason(record_reason);
    
    /*past/current/future*/
    is_past = EVENT_IsPast (cat_handle, prog_handle);
    is_future = EVENT_IsFuture(cat_handle, prog_handle);
      
    if (is_past == XTRUE) 
    {
        pcf_str = "PAST";
    }
    else if (is_future == XTRUE) 
    {
        pcf_str = "FUTURE";
    }
    else 
    {
        pcf_str = "CURRENT";
    }

    /*program sizes*/
    stat = XCATALOG_GetProgramSize (cat_handle, prog_handle, &program_size);
    XERR_GO(stat == XSTATUS_OK);

    stat = CATALOG_GetProgramRealSize (cat_handle, prog_handle, &program_real_size);
    XERR_GO(stat == XSTATUS_OK);

    stat = CATALOG_GetProgramApproxSize (cat_handle, prog_handle, &program_approx_size);
    XERR_GO(stat == XSTATUS_OK);

    stat = XCATALOG_GetProgramSizeInPercentage (cat_handle, prog_handle, &size_in_percentage);
    XERR_GO(stat == XSTATUS_OK);
    
    /*playing*/
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING,  &is_playing);
    XERR_GO(stat == XSTATUS_OK);
        
        bool_prop_ext_str[BOOL_PROPS_EXT_IS_PLAYING]='P';
        if (is_playing == XTRUE)
            bool_prop_ext_str[BOOL_PROPS_EXT_IS_PLAYING+1]='+';        
        else
            bool_prop_ext_str[BOOL_PROPS_EXT_IS_PLAYING+1]='-'; 

    /*disappeared*/
	stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_DISAPPEARED, &is_disappeared);
    XERR_GO(stat == XSTATUS_OK);

        bool_prop_ext_str[BOOL_PROPS_EXT_IS_DISAPPEARED]='D';
        if (is_disappeared == XTRUE)
            bool_prop_ext_str[BOOL_PROPS_EXT_IS_DISAPPEARED+1]='+';        
        else
            bool_prop_ext_str[BOOL_PROPS_EXT_IS_DISAPPEARED+1]='-';

    /*copied*/
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_COPIED, &is_copied);
    XERR_GO(stat == XSTATUS_OK);
    
        bool_prop_ext_str[BOOL_PROPS_EXT_COPIED]='C';
        if (is_copied == XTRUE)
            bool_prop_ext_str[BOOL_PROPS_EXT_COPIED+1]='+';        
        else
            bool_prop_ext_str[BOOL_PROPS_EXT_COPIED+1]='-';


    /*viewed*/
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_VIEWED, &is_viewed);
    XERR_GO(stat == XSTATUS_OK);

        bool_prop_ext_str[BOOL_PROPS_EXT_VIEWED]='V';
        if (is_viewed == XTRUE)
            bool_prop_ext_str[BOOL_PROPS_EXT_VIEWED+1]='+';        
        else
            bool_prop_ext_str[BOOL_PROPS_EXT_VIEWED+1]='-';
   
    /*keep*/ 
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_KEEP, &is_keep);
    XERR_GO(stat == XSTATUS_OK);

        bool_prop_ext_str[BOOL_PROPS_EXT_KEEP]='K';
        if (is_keep == XTRUE)
            bool_prop_ext_str[BOOL_PROPS_EXT_KEEP+1]='+';        
        else
            bool_prop_ext_str[BOOL_PROPS_EXT_KEEP+1]='-';
        
    /*taping allowed*/
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_TAPING_ALLOWED, &is_taping_allowed);
    XERR_GO(stat == XSTATUS_OK);
     
        bool_prop_ext_str[BOOL_PROPS_EXT_TAPING_ALLOWED]='T';
        if (is_taping_allowed == XTRUE)
            bool_prop_ext_str[BOOL_PROPS_EXT_TAPING_ALLOWED+1]='+';        
        else
            bool_prop_ext_str[BOOL_PROPS_EXT_TAPING_ALLOWED+1]='-';
   
    /*schedule changed*/
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULE_CHANGED, &is_schedule_changed);
    XERR_GO(stat == XSTATUS_OK);
     
        bool_prop_ext_str[BOOL_PROPS_EXT_SCHEDULE_CHANGED]='S';
        if (is_schedule_changed == XTRUE)
            bool_prop_ext_str[BOOL_PROPS_EXT_SCHEDULE_CHANGED+1]='+';        
        else
            bool_prop_ext_str[BOOL_PROPS_EXT_SCHEDULE_CHANGED+1]='-';
        
    /*is ippv*/
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_IPPV, &is_ippv);
    XERR_GO(stat == XSTATUS_OK);
    
        bool_prop_ext_str[BOOL_PROPS_EXT_IS_IPPV]='I';
        if (is_ippv == XTRUE)
            bool_prop_ext_str[BOOL_PROPS_EXT_IS_IPPV+1]='+';        
        else
            bool_prop_ext_str[BOOL_PROPS_EXT_IS_IPPV+1]='-';

    /*is oppv*/
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_OPPV, &is_oppv);
    XERR_GO(stat == XSTATUS_OK);
    
        bool_prop_ext_str[BOOL_PROPS_EXT_IS_OPPV]='O';
        if (is_oppv == XTRUE)
            bool_prop_ext_str[BOOL_PROPS_EXT_IS_OPPV+1]='+';        
        else
            bool_prop_ext_str[BOOL_PROPS_EXT_IS_OPPV+1]='-';


    /*conflict marked deleted*/
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_CONFLICT_MARKED_DELETED, &conflict_marked_del);
    XERR_GO(stat == XSTATUS_OK);
    
        bool_prop_ext_str[BOOL_PROPS_EXT_CONFLICT_MARKED_DELETED]='M';
        if (conflict_marked_del == XTRUE)
            bool_prop_ext_str[BOOL_PROPS_EXT_CONFLICT_MARKED_DELETED+1]='+';        
        else
            bool_prop_ext_str[BOOL_PROPS_EXT_CONFLICT_MARKED_DELETED+1]='-';

    bool_prop_ext_str[BOOL_PROPS_EXT_LAST]='\0';

    /*stream encoding type*/
    stat = XCATALOG_GetPropChar(cat_handle, prog_handle, E_XCATALOG_PROP_STREAM_ENCODING_TYPE, &stream_encoding_type);
    XERR_GO(stat == XSTATUS_OK);

    /*stream definition type*/
    stat = XCATALOG_GetPropChar(cat_handle, prog_handle, E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, &stream_definition_type);
    XERR_GO(stat == XSTATUS_OK);
       
    switch(stream_definition_type)
    {
       case XSTREAM_DEFINITION_TYPE_VIDEO_SD:
           stream_definition_type_str = "SD";
           break;
       case XSTREAM_DEFINITION_TYPE_VIDEO_HD:
           stream_definition_type_str = "HD";
           break;
       default:
           stream_definition_type_str = "none";
           break;
    }

    /*planner flags*/   
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);
    XERR_GO(stat == XSTATUS_OK);
   

    /*print debug*/
    XDEBUG_LOW_REPORT_6(0u,
        "rec_time:[%s],rec_reason:[%s],real_duration:[%d],p-c-f:[%s],stream_encod:[%u],stream def:[%s]",      
         record_time_str, record_reason_str, real_duration, pcf_str, stream_encoding_type, stream_definition_type_str);

    XDEBUG_LOW_REPORT_4(0u,
        "prog_size:[%d],prog_size_r:[%d],prog_size_a:[%d],prog_size_p:[%d]",
         program_size, program_real_size, program_approx_size, size_in_percentage);

    XDEBUG_LOW_REPORT_3(0u,
        "bool_ext:[%s],parent:[%d],planner_f:[%u]",
         bool_prop_ext_str, parent_rating, planner_flags);
   
    XDEBUG_EXIT_POINT
	return (stat);
}

/*===========================================================================*/
PRVFUNC XSTATUS CTLG_DEBUG_ManualRecInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(G5_MR)

    XSTATUS stat = X_OK;						                        /*function status*/
    XBOOL is_man_rec = XFALSE;                                          /*is manual recording*/
    E_XRECORD_MAN_FREQUENCY frequency = E_XRECORD_MAN_FREQUENCY_ONCE;   /*man rec frequency*/
    char *frequency_str = "";

    /*is manual recording*/
    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_MANUAL_RECORD, &is_man_rec);
    XERR_GO(stat == XSTATUS_OK);

    if(is_man_rec == XFALSE)
        return X_OK;

    /*man rec frequency*/
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY, (XULONG*) &frequency);
    XERR_GO(stat == XSTATUS_OK);

    switch (frequency)
    {
    case E_XRECORD_MAN_FREQUENCY_ONCE:
        frequency_str = "ONCE";
        break;
    case E_XRECORD_MAN_FREQUENCY_DAILY:
        frequency_str = "DAILY";
        break;
    case E_XRECORD_MAN_FREQUENCY_WEEKLY:
        frequency_str = "WEEKLY";
        break;
    case E_XRECORD_MAN_FREQUENCY_MON_FRI:
        frequency_str = "MON_FRI";
        break;
    case E_XRECORD_MAN_FREQUENCY_SUN_THUR:
        frequency_str = "SUN_THUR";
        break;
    default:
        frequency_str = "none";
    }


    /*print debug*/
    XDEBUG_LOW_REPORT_1(0u,
        "mr_frequency:[%s]",
         frequency_str);

    XDEBUG_EXIT_POINT
	return (stat);
}

/*===========================================================================*/
PRVFUNC XSTATUS CTLG_DEBUG_XpushInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
     XDEBUG_DEFINE_FUNC(G6_XP)

    XSTATUS stat = X_OK;						                        /*function status*/
    XSIGNUP_ID signup_id = 0;                                           /*signup id*/
    F_XBOOKING_TYPE  booking_type = F_XBOOKING_TYPE_UNDEF;              /*booking type*/
    XUSHORT signup_row = 0;                                             /*signup row*/
    XULONG ucrid = 0;                                                   /*ucrid*/
    XTIME planner_visibility_time;                                      /*planner visibility time*/
    XUCHAR planner_visibility_time_str[XCATALOG_TIME_STR_LENGTH] = "";
    XULONG xpush_priority = 0;                                          /*xpush priority*/
    XTIME pvod_exp_time;                                                /*pvod expiration time*/
    XUCHAR pvod_exp_time_str[XCATALOG_TIME_STR_LENGTH] = "";
    XULONG xpush_bits = 0; 	/*xpush bits*/
	
    #if defined (XTVSER_FEATURE_BDL)	
	XBOOL is_bdl=XFALSE ;
	XBOOL is_data = XFALSE;
    XULONG ce_pos_in_te =0;
	XULONG prog_exp_LB = 0;
	XULONG bdl_mngr_sts =0;
	XULONG last_tras_time = 0;
	XULONG asset_exp_time = 0;
	XULONG partial_chnk =0;
	#endif
    
    /*signup id*/
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_SIGNUP_HANDLE_ID, (XULONG*) &signup_id);
    XERR_GO(stat == XSTATUS_OK);

    if (signup_id == XSIGNUP_ILLEGAL_ID)
        return X_OK;
	
    /*booking type*/
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, (XULONG*)&booking_type);
    XERR_GO(stat == XSTATUS_OK);

    /*signup row*/
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_SIGNUP_HANDLE_ROW, (XULONG*)&signup_row);
    XERR_GO(stat == XSTATUS_OK);
    
    /*ucrid*/
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_UCRID, &ucrid);
    XERR_GO(stat == XSTATUS_OK);

    /*planner visibility time*/
    planner_visibility_time.milli = 0;
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &planner_visibility_time.time);
    XERR_GO(stat == XSTATUS_OK);
    
    stat = TYPE2STR_Xtime (planner_visibility_time,planner_visibility_time_str);
	if(stat == XSTATUS_TIME_NOT_AVAILABLE) {
		strcpy((char *)planner_visibility_time_str,"XX:XX:XX");
		planner_visibility_time_str[strlen((char *)planner_visibility_time_str)] = '\0';
		stat = XSTATUS_OK;
	}
    XERR_GO(stat == XSTATUS_OK);

    /*xpush priority*/
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_XPUSH_PRIORITY, &xpush_priority);
    XERR_GO(stat == XSTATUS_OK);

    /*pvod expiration time*/
    pvod_exp_time.milli = 0;
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PVOD_EXPIRATION_TIME, &pvod_exp_time.time);
    XERR_GO(stat == XSTATUS_OK);
    
    stat = TYPE2STR_Xtime (pvod_exp_time,pvod_exp_time_str);
	if(stat == XSTATUS_TIME_NOT_AVAILABLE) {
		strcpy((char *)pvod_exp_time_str,"XX:XX:XX");
		pvod_exp_time_str[strlen((char *)pvod_exp_time_str)] = '\0';
		stat = XSTATUS_OK;
	}
    XERR_GO(stat == XSTATUS_OK);
   
    /*xpush_bits*/
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_XPUSH_BITS, &xpush_bits);

    /*print debug*/
    XDEBUG_LOW_REPORT_8(0u,
        "signup_id:[%d],booking_type:[%d],signup_row:[%d],ucrid:[%d],planner_vis_time:[%s],xpush_priority:[%d],pvod_exp_time:[%s],xpush_bits:[%d]",
         signup_id, booking_type, signup_row, ucrid, planner_visibility_time_str, xpush_priority, pvod_exp_time_str, xpush_bits);

	#if defined (XTVSER_FEATURE_BDL)	
	stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_BDL,&is_bdl);
	XERR_GO(stat == XSTATUS_OK);
	stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_IS_DATA_CONTENT,&is_data);
	XERR_GO(stat == XSTATUS_OK);
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_CE_POSITION_IN_TE, (XULONG*) &ce_pos_in_te);
    XERR_GO(stat == XSTATUS_OK);
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_EXPECTED_LOW_BYTE, (XULONG*) &prog_exp_LB);
    XERR_GO(stat == XSTATUS_OK);
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_BDL_MGR_STATUS, (XULONG*) &bdl_mngr_sts);
    XERR_GO(stat == XSTATUS_OK);
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_LAST_TRANMISSION_TIME, (XULONG*) &last_tras_time);
    XERR_GO(stat == XSTATUS_OK);
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_FED, (XULONG*) &asset_exp_time);
    XERR_GO(stat == XSTATUS_OK);
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PARTIAL_CHUNK_POLICY, (XULONG*) &partial_chnk);
    XERR_GO(stat == XSTATUS_OK);
	XDEBUG_LOW_REPORT_8(0u,
			"id_bdl:[%d],is_data_content:[%d],ce_pos_in_te:[%d],expctd_low_byte:[%d],bdl_mngr_sts:[%d],last_tras_time:[%d],asset_exp_time:[%d],partial_chnk:[%d]",
			 is_bdl, is_data, ce_pos_in_te, prog_exp_LB, bdl_mngr_sts, last_tras_time, asset_exp_time,partial_chnk);	
	#endif

    XDEBUG_EXIT_POINT
	return (stat);
}

/*===========================================================================*/
PRVFUNC XSTATUS CTLG_DEBUG_SeriesInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(G7_SL)

    XSTATUS stat = X_OK;						                        /*function status*/
    XBOOL is_series = XFALSE;                                           /*is series*/
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
    XDATA series_id;                                                    /*series id - data*/
    XUCHAR series_id_char[MW_MAX_SERIES_ID_SIZE];                       
#else
    XULONG series_id = SER_DEF_ID_NUMBER;                               /*series id - long*/
#endif
    XBOOL is_event_tracked = XFALSE;                                    /*is event tracked*/

    /*is series*/
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_SERIES, &is_series);
    XERR_GO(stat == XSTATUS_OK);

    if (is_series == XFALSE)
        return X_OK;

#ifdef	XTVSER_CONFIG_PROJECT_DIRECTV	
    series_id.data = series_id_char;
	series_id.length = MW_MAX_SERIES_ID_SIZE;
	stat = XCATALOG_GetPropData (cat_handle,prog_handle, E_XCATALOG_PROP_SERIES_ID, &series_id);
    XERR_GO(stat == XSTATUS_OK);
   
#else
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_SERIES_ID, &series_id);
    XERR_GO(stat == XSTATUS_OK);
#endif


    /*is event tracked*/
    stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_IS_EVENT_TRACKED, &is_event_tracked);
    XERR_GO(stat == XSTATUS_OK);

    /*print debug*/
#ifdef	XTVSER_CONFIG_PROJECT_DIRECTV
    XDEBUG_LOW_REPORT_2(0u,
        "series_id:[%s],event_tracked:[%d]",
         series_id, is_event_tracked);
#else
    XDEBUG_LOW_REPORT_2(0u,
        "series_id:[%d],event_tracked:[%d]",
         series_id, is_event_tracked);
#endif

    XDEBUG_EXIT_POINT
	return (stat);
}



/*===========================================================================*/
PRVFUNC XSTATUS CTLG_DEBUG_PPVInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
     XDEBUG_DEFINE_FUNC(G8_PP)
     
     XSTATUS stat = X_OK;						                        /*function status*/
     PPVMAN_ID ppv_man_id = PPVMAN_ILLEGAL_ID;                          /*id in ppv manager*/
     XUSHORT ca_data_length = 0;                                        /*ca data length*/
     XDATA	ca_handle;                                                  /*ca data*/
     XUCHAR	ca_handle_data[MAX_STRING_PROPERTY_SIZE];
     char ca_handle_str[MAX_STRING_PROPERTY_SIZE];
     int ca_handle_str_count = 0;
     int i;
     XTIME eed_time;                                                    /*eed time*/
     XUCHAR eed_time_str[XCATALOG_TIME_STR_LENGTH] = "";
     XBOOL is_multi_part = XFALSE;                                      /*is multi part*/    
     XBOOL is_ca_viewed = XFALSE;                                       /*is ca viewed*/
    
     stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_PPVMAN_ID, &ppv_man_id);
     XERR_GO(stat == XSTATUS_OK);

     if (ppv_man_id == PPVMAN_ILLEGAL_ID)
         return X_OK;

     /*ca service data*/
     stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, (XULONG *) &ca_data_length);
     XERR_GO(stat == XSTATUS_OK);

     /*reset ca handle buffer*/
     memset (ca_handle_str, 0, sizeof (ca_handle_str));

     if (ca_data_length > 0)
     {
         ca_handle.data = (XUCHAR*)ca_handle_data;
         ca_handle.length = ca_data_length;

         stat = XCATALOG_GetPropData (cat_handle,prog_handle, E_XCATALOG_PROP_CA_SERV_DATA, &ca_handle);
         XERR_GO(stat == XSTATUS_OK);

         for(i=0; (i<ca_data_length) && (ca_handle_str_count<MAX_STRING_PROPERTY_SIZE); i++)
         {
             sprintf (ca_handle_str + ca_handle_str_count, "%2x_", ca_handle.data[i]);
		     ca_handle_str_count += 3;
         }
         if (ca_handle_str_count < MAX_STRING_PROPERTY_SIZE)
            ca_handle_str[ca_handle_str_count]='\0';
     
     }/*if (ca_data_length > 0)*/

     /*eed time*/
     eed_time.milli = 0;
     stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,	E_XCATALOG_PROP_DELETION_TIME_ENDED, &(eed_time.time));
     XERR_GO(stat == XSTATUS_OK);
      
     stat = TYPE2STR_Xtime (eed_time,eed_time_str);
	 if(stat == XSTATUS_TIME_NOT_AVAILABLE) {
		strcpy((char *)eed_time_str,"XX:XX:XX");
		eed_time_str[strlen((char *)eed_time_str)] = '\0';
	 	stat = XSTATUS_OK;
	 }
     XERR_GO(stat == XSTATUS_OK);

     /*is multi part*/
     stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_MULTI_PART, &is_multi_part);
     XERR_GO(stat == XSTATUS_OK);
        
     /*is ca viewed*/
     stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_CA_VIEWED, &is_ca_viewed);
     XERR_GO(stat == XSTATUS_OK); 
     
     /*print debug*/     
     XDEBUG_LOW_REPORT_5(0u,
         "ppv_id:[%d],ca_data:[%s],eed_time:[%s],multi:[%d],ca_view:[%d]",
          ppv_man_id, ca_handle_str, eed_time_str, is_multi_part, is_ca_viewed);
     
     XDEBUG_EXIT_POINT
	 return (stat);

}

/*===========================================================================*/
PRVFUNC XSTATUS CTLG_DEBUG_PurchaseFromDiskInfo(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(G9_PD)
     
    XSTATUS stat = X_OK;						                        /*function status*/
    XBOOL is_pp_valid = XFALSE;                                         /*is purchase packet valid*/
    XBOOL is_re_purchasable = XFALSE;                                   /*is re-purchasable*/
    XTIME med_time;                                                     /*med time*/
    XUCHAR med_time_str[XCATALOG_TIME_STR_LENGTH] = "";
    XTIME fed_time;                                                     /*fed time*/
    XUCHAR fed_time_str[XCATALOG_TIME_STR_LENGTH] = "";


    /*is purchase packet valid*/
    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_PURCHASE_PACKET_VALID, &is_pp_valid);
    XERR_GO(stat == XSTATUS_OK);

    if (is_pp_valid == XFALSE)
        return X_OK;

    /*is re-purchasable*/
    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_RE_PURCHASABLE, &is_re_purchasable);
    XERR_GO(stat == XSTATUS_OK);

    /*med time*/
    med_time.milli = 0;
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,	E_XCATALOG_PROP_MED, &(med_time.time));
    XERR_GO(stat == XSTATUS_OK);
      
    stat = TYPE2STR_Xtime (med_time, med_time_str);
	if(stat == XSTATUS_TIME_NOT_AVAILABLE) {
		strcpy((char *)med_time_str,"XX:XX:XX");
		med_time_str[strlen((char *)med_time_str)] = '\0';
	 	stat = XSTATUS_OK;
	}
    XERR_GO(stat == XSTATUS_OK);

    /*fed time*/
    fed_time.milli = 0;
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,	E_XCATALOG_PROP_FED, &(fed_time.time));
    XERR_GO(stat == XSTATUS_OK);
      
    stat = TYPE2STR_Xtime (fed_time, fed_time_str);
	if(stat == XSTATUS_TIME_NOT_AVAILABLE) {
		strcpy((char *)fed_time_str,"XX:XX:XX");
		fed_time_str[strlen((char *)fed_time_str)] = '\0';
	 	stat = XSTATUS_OK;
	}
    XERR_GO(stat == XSTATUS_OK);
   
  
    /*print debug*/     
     XDEBUG_LOW_REPORT_4(0u,
         "pp_valid:[%d],re_purch:[%d],med_time:[%s],fed_time:[%s]",
          is_pp_valid, is_re_purchasable, med_time_str, fed_time_str);
     
    XDEBUG_EXIT_POINT
    return (stat);
}

/*===========================================================================*/
PRVFUNC XSTATUS CATALOG_GetEventStrategyString(_in_  XCATHANDLE cat_handle,
											   _in_  XPROGHANDLE prog_handle, 
											   _out_ XUCHAR* strategy_str)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetEventStrategyString)

	XSTATUS stat = X_OK;
	int		indx = 0;
	int		total_length = 0;
	XBOOL	isStrategyOn = XFALSE;
	XBOOL	is_first = XTRUE;

	strategy_str[0] = '\0';

	/* Print the information to string */
	while((PropStrategyStrings[indx].prop_num != XCATALOG_PROP_ILLEGAL)){
		
		/* get strategy value */
		isStrategyOn = XFALSE;
		if(stat == X_OK){
			stat = XCATALOG_GetPropBool (cat_handle, prog_handle,PropStrategyStrings[indx].prop_num, &isStrategyOn);
		}
		/* if strategy is ON append it to string */
		if((stat == X_OK) && (isStrategyOn == XTRUE)){
			/* make sure the string allocated is long enough for writing*/
			total_length = total_length + strlen((char*)PropStrategyStrings[indx].string) + 1;
			if(total_length >= XCATALOG_MAX_DEBUG_STRING_LENGTH){
				XDEBUG_WARNING_3(0u, 
				"total_length [%d] exceed XCATALOG_MAX_DEBUG_STRING_LENGTH [%d], on index %d",
				total_length,XCATALOG_MAX_DEBUG_STRING_LENGTH,indx);		
				break;
			}
			/* add comma except for the first value in the list */
			if(is_first == XFALSE){
				strcat((char*)strategy_str, ",");
			}
			else{
				is_first = XFALSE;
			}
			strcat((char*)strategy_str, (char*)PropStrategyStrings[indx].string);			
		}
		indx++;
	}

	return stat;
}
/*===========================================================================*/
PRVFUNC XSTATUS CATALOG_GetBookingStatusString(_in_  XCATHANDLE cat_handle,
											   _in_  XPROGHANDLE prog_handle, 
											   _out_ char** booking_status_str)
{
    XDEBUG_DEFINE_FUNC(CATALOG_GetBookingStatusString)

	XSTATUS stat = X_OK;
    XULONG record_booking_stat = E_XRECORD_BOOKING_STATUS_ILLEGAL;      /*record booking stat*/
	XULONG remind_booking_stat = E_XREMINDER_BOOKING_STATUS_ILLEGAL;    /*reminder booking stat*/
    
    /*record booking status*/
    stat = XCATALOG_GetPropNumber (cat_handle,prog_handle, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, &record_booking_stat);
    XERR_GO(stat == XSTATUS_OK);

    /*reminder booking status*/
    stat = XCATALOG_GetPropNumber (cat_handle,prog_handle, E_XCATALOG_PROP_REMINDER_BOOKING_STATUS, &remind_booking_stat);
    XERR_GO(stat == XSTATUS_OK);

    if (record_booking_stat != E_XRECORD_BOOKING_STATUS_ILLEGAL)
    {
        switch (record_booking_stat)
        {
        case E_XRECORD_BOOKING_STATUS_TO_RECORD:
           *booking_status_str = "TO_REC";
           break;
        case E_XRECORD_BOOKING_STATUS_STARTING_RECORD:
            *booking_status_str = "START_REC";
           break;
        case E_XRECORD_BOOKING_STATUS_RECORDING:
            *booking_status_str = "RECORDING";
           break;
        case E_XRECORD_BOOKING_STATUS_ENDING_RECORD:
            *booking_status_str = "ENDING_REC";
            break;
        case E_XRECORD_BOOKING_STATUS_ENDED:
            *booking_status_str = "ENDED_REC";
           break;
        case E_XRECORD_BOOKING_STATUS_SUSPENDED:
            *booking_status_str = "SUSPND_REC";
           break;
        default:
            *booking_status_str = "no_REC";
           break;
        }
    }
    
    if (remind_booking_stat != E_XREMINDER_BOOKING_STATUS_ILLEGAL)
    {
        switch(remind_booking_stat)
        {
        case E_XREMINDER_BOOKING_STATUS_TO_REMIND:
            *booking_status_str = "TO_REM";
            break;
        case E_XREMINDER_BOOKING_STATUS_REMINDED:
            *booking_status_str = "REMINDED";
            break;
        default:
            *booking_status_str = "no_REM";
            break;
        }
    }
    
    if ((remind_booking_stat == E_XREMINDER_BOOKING_STATUS_ILLEGAL) && (record_booking_stat == E_XRECORD_BOOKING_STATUS_ILLEGAL))
    {
        *booking_status_str = "no_REC_no_REM";
    }
    
    if ((remind_booking_stat != E_XREMINDER_BOOKING_STATUS_ILLEGAL) && (record_booking_stat != E_XRECORD_BOOKING_STATUS_ILLEGAL))
    {
        *booking_status_str = "illegal";
    }
 
    XDEBUG_EXIT_POINT
    return (stat);                 
}
/*===========================================================================*/
PRVFUNC void PrintDebugLegend(void)
{
	 XDEBUG_DEFINE_FUNC(PrintDebugLegend)

     XDEBUG_LOW_REPORT_0(XDEBUG_RAW_MSG_FLAG,
         "\tCatalog Debug Legend\n");

	 XDEBUG_LOW_REPORT_0(XDEBUG_RAW_MSG_FLAG,
         "\t--------------------\n\t*** Boolean properties ***\n");
	 
	 XDEBUG_LOW_REPORT_0(XDEBUG_RAW_MSG_FLAG,
         "\tbool:[F-H-T-D-]\n\tF = failed, H = hidden, T = temp, D = deleted\n");

	 XDEBUG_LOW_REPORT_0(XDEBUG_RAW_MSG_FLAG,
         "\tbool_ext:[P-D-C-V-K-T-S-I-O-M-]\n\tP = playing, D = disappeared, C = copied, V = viewed,\n");
	
	 XDEBUG_LOW_REPORT_0(XDEBUG_RAW_MSG_FLAG,
         "\tK = keep, T = taping allowed, S = schedule changed,\n");

	 XDEBUG_LOW_REPORT_0(XDEBUG_RAW_MSG_FLAG,
         "\tI = IPPV, O = OPPV, M = marked conflict deleted\n");

	 XDEBUG_LOW_REPORT_0(XDEBUG_RAW_MSG_FLAG,
         "\t'+' = TRUE, '-' = FALSE\n");
	 
	 XDEBUG_LOW_REPORT_0(XDEBUG_RAW_MSG_FLAG,
		 "\t*** RB properties ***\n\tSRFB = save + RB, SF = save only, RB = RB only\n");
}
/*===========================================================================*/
#ifdef TYPE_TO_STRING_ON

PUBFUNC char *TYPE2STR_Xprop( _in_ const int prop_num )
{
    XDEBUG_DEFINE_FUNC(TYPE2STR_Xprop)

	char* ret;

	switch( prop_num )
	{
	case E_XCATALOG_PROP_PROGRAM_ID:                     ret = "E_XCATALOG_PROP_PROGRAM_ID";                   break;
	case E_XCATALOG_PROP_LOCATOR_EVENT:                  ret = "E_XCATALOG_PROP_LOCATOR_EVENT";                break;
	case E_XCATALOG_PROP_START_TIME:                     ret = "E_XCATALOG_PROP_START_TIME";                   break;
	case E_XCATALOG_PROP_DURATION:                       ret = "E_XCATALOG_PROP_DURATION";                     break;
#ifdef RECORD_EXTENSIONS
	case E_XCATALOG_PROP_START_TIME_EXTENSION:           ret = "E_XCATALOG_PROP_START_TIME_EXTENSION";         break;
	case E_XCATALOG_PROP_END_TIME_EXTENSION:             ret = "E_XCATALOG_PROP_END_TIME_EXTENSION";           break;
#endif
	case E_XCATALOG_PROP_RECORD_TIME:                    ret = "E_XCATALOG_PROP_RECORD_TIME";                  break;
	case E_XCATALOG_PROP_DURATION_REAL:                  ret = "E_XCATALOG_PROP_DURATION_REAL";                break;
	case E_XCATALOG_PROP_LOCAL_START_TIME:               ret = "E_XCATALOG_PROP_LOCAL_START_TIME";             break;
	case E_XCATALOG_PROP_LOCAL_RECORD_TIME:              ret = "E_XCATALOG_PROP_LOCAL_RECORD_TIME";            break;
	case E_XCATALOG_PROP_EVENT_STATUS:                   ret = "E_XCATALOG_PROP_EVENT_STATUS";                 break;
	case E_XCATALOG_PROP_RECORD_REASON:                  ret = "E_XCATALOG_PROP_RECORD_REASON";                break;
	case E_XCATALOG_PROP_PRIORITY:                       ret = "E_XCATALOG_PROP_PRIORITY";                     break;
	case E_XCATALOG_PROP_BOOKING_CLIENT_ID:              ret = "E_XCATALOG_PROP_BOOKING_CLIENT_ID";            break;
	case E_XCATALOG_PROP_CLIENT_BITS:                    ret = "E_XCATALOG_PROP_CLIENT_BITS";                  break;
	case E_XCATALOG_PROP_PROGRAM_SIZE_KB:                ret = "E_XCATALOG_PROP_PROGRAM_SIZE_KB";              break;
	case E_XCATALOG_PROP_COPY:                           ret = "E_XCATALOG_PROP_COPY";                         break;
	case E_XCATALOG_PROP_COPY_INDEX:                     ret = "E_XCATALOG_PROP_COPY_INDEX";                   break;
	case E_XCATALOG_PROP_COPIED:                         ret = "E_XCATALOG_PROP_COPIED";                       break;
	case E_XCATALOG_PROP_VIEWED:                         ret = "E_XCATALOG_PROP_VIEWED";                       break;
	case E_XCATALOG_PROP_KEEP:                           ret = "E_XCATALOG_PROP_KEEP";                         break;
	case E_XCATALOG_PROP_IS_EIT_ARRIVED:                 ret = "E_XCATALOG_PROP_IS_EIT_ARRIVED";               break;
	case E_XCATALOG_PROP_CONFLICT_MARKED_DELETED :       ret = "E_XCATALOG_PROP_CONFLICT_MARKED_DELETED";      break;
	case E_XCATALOG_PROP_TAPING_ALLOWED:                 ret = "E_XCATALOG_PROP_TAPING_ALLOWED";               break;
	case E_XCATALOG_PROP_CA_VIEWED:                      ret = "E_XCATALOG_PROP_CA_VIEWED";                    break;
	case E_XCATALOG_PROP_SCHEDULE_CHANGED:               ret = "E_XCATALOG_PROP_SCHEDULE_CHANGED";             break;
	case E_XCATALOG_PROP_STRATEGY_RECORD:                ret = "E_XCATALOG_PROP_STRATEGY_RECORD";              break;
	case E_XCATALOG_PROP_STRATEGY_REMIND:                ret = "E_XCATALOG_PROP_STRATEGY_REMIND";              break;
	case E_XCATALOG_PROP_STRATEGY_LINK:                  ret = "E_XCATALOG_PROP_STRATEGY_LINK";                break;
	case E_XCATALOG_PROP_STRATEGY_RESUME:                ret = "E_XCATALOG_PROP_STRATEGY_RESUME";              break;
	case E_XCATALOG_PROP_EVENT_NAME:                     ret = "E_XCATALOG_PROP_EVENT_NAME";                   break;
	case E_XCATALOG_PROP_EXT_EVENT_DESCR:                ret = "E_XCATALOG_PROP_EXT_EVENT_DESCR";              break;
	case E_XCATALOG_PROP_LOGICAL_CHANNEL:                ret = "E_XCATALOG_PROP_LOGICAL_CHANNEL";              break;
	case E_XCATALOG_PROP_CHANNEL_NAME:                   ret = "E_XCATALOG_PROP_CHANNEL_NAME";                 break;
	case E_XCATALOG_PROP_SHOW_ITEM:                      ret = "E_XCATALOG_PROP_SHOW_ITEM";                    break;
	case E_XCATALOG_PROP_INFO_NAME:                      ret = "E_XCATALOG_PROP_INFO_NAME";                    break;
	case E_XCATALOG_PROP_LAST_POSITION:                  ret = "E_XCATALOG_PROP_LAST_POSITION";                break;
	case E_XCATALOG_PROP_STRATEGY_FOREGROUND:            ret = "E_XCATALOG_PROP_STRATEGY_FOREGROUND";          break;
	case E_XCATALOG_PROP_REMINDER_SHOWN:                 ret = "E_XCATALOG_PROP_REMINDER_SHOWN";               break;
	case E_XCATALOG_PROP_IPPV:                           ret = "E_XCATALOG_PROP_IPPV";                         break;
	case E_XCATALOG_PROP_OPPV:                           ret = "E_XCATALOG_PROP_OPPV";                         break;
	case E_XCATALOG_PROP_CA_SERV_DATA:                   ret = "E_XCATALOG_PROP_CA_SERV_DATA";                 break;
	case E_XCATALOG_PROP_CA_SERV_DATA_LENGTH:            ret = "E_XCATALOG_PROP_CA_SERV_DATA_LENGTH";          break;
	case E_XCATALOG_PROP_RENTAL_PERIOD:                  ret = "E_XCATALOG_PROP_RENTAL_PERIOD";                break;
	case E_XCATALOG_PROP_EXPIRATION_TIME:                ret = "E_XCATALOG_PROP_EXPIRATION_TIME";              break;
	case E_XCATALOG_PROP_TEMP:                           ret = "E_XCATALOG_PROP_TEMP";                         break;
	case E_XCATALOG_PROP_MANUAL_RECORD:                  ret = "E_XCATALOG_PROP_MANUAL_RECORD";                break;
	case E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY:        ret = "E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY";      break;
	case E_XCATALOG_PROP_REVIEW_BUFFER:                  ret = "E_XCATALOG_PROP_REVIEW_BUFFER";                break;
	case E_XCATALOG_PROP_SAVE_FROM_RB:                   ret = "E_XCATALOG_PROP_SAVE_FROM_RB";                 break;
	case E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE:        ret = "E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE";      break;
	case E_XCATALOG_PROP_PURCHASE_PACKET_VALID:          ret = "E_XCATALOG_PROP_PURCHASE_PACKET_VALID";        break;
	case E_XCATALOG_PROP_PURCHASE_PACKETS:               ret = "E_XCATALOG_PROP_PURCHASE_PACKETS";             break;
	case E_XCATALOG_PROP_MED:                            ret = "E_XCATALOG_PROP_MED";                          break;
	case E_XCATALOG_PROP_PED:                            ret = "E_XCATALOG_PROP_PED";                          break;
	case E_XCATALOG_PROP_FED:                            ret = "E_XCATALOG_PROP_FED";                          break;
	case E_XCATALOG_PROP_MULTI_PART :                    ret = "E_XCATALOG_PROP_MULTI_PART";                   break;
	case E_XCATALOG_PROP_GP_CORRECTION:                  ret = "E_XCATALOG_PROP_GP_CORRECTION";                break;

#ifdef XCATALOG_CONFIG_USE_BITMASK_PROPS
	case E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY:     ret = "E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY";   break;
	case E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY:            ret = "E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY";          break;
	case E_XCATALOG_PROP_UPDATES_TEMPORARY:              ret = "E_XCATALOG_PROP_UPDATES_TEMPORARY";            break;
	case E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY:        ret = "E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY";      break;
#endif
	/* project-specific properties */
	/* TBD do we need to convert these ? */
#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
	case E_XCATALOG_PROP_RATING:                         ret = "E_XCATALOG_PROP_RATING";                       break;
	case E_XCATALOG_PROP_GENRE:                          ret = "E_XCATALOG_PROP_GENRE";                        break;
	case E_XCATALOG_PROP_ADDED_AS_LINKED:                ret = "E_XCATALOG_PROP_ADDED_AS_LINKED";              break;
	case E_XCATALOG_PROP_LINK_ID:                        ret = "E_XCATALOG_PROP_LINK_ID";                      break;
	case E_XCATALOG_PROP_BUY_WIN_START:                  ret = "E_XCATALOG_PROP_BUY_WIN_START";                break;
	case E_XCATALOG_PROP_BUY_WIN_END:                    ret = "E_XCATALOG_PROP_BUY_WIN_END";                  break;
	case E_XCATALOG_PROP_WIN_PRICE:                      ret = "E_XCATALOG_PROP_WIN_PRICE";                    break;
	case E_XCATALOG_PROP_FECM_ID:                        ret = "E_XCATALOG_PROP_FECM_ID";                      break;
	case E_XCATALOG_PROP_FLAGS:                          ret = "E_XCATALOG_PROP_FLAGS";                        break;
	case E_XCATALOG_PROP_CA_FLAGS:                       ret = "E_XCATALOG_PROP_CA_FLAGS";                     break;
#ifdef SKY_TEMPORARY_PROPERTIES
	case E_XCATALOG_PROP_NETWORK_ID_TEMPORARY:           ret = "E_XCATALOG_PROP_NETWORK_ID_TEMPORARY";         break;
	case E_XCATALOG_PROP_TRANSPORT_ID_TEMPORARY:         ret = "E_XCATALOG_PROP_TRANSPORT_ID_TEMPORARY";       break;
	case E_XCATALOG_PROP_SERVICE_ID_TEMPORARY:           ret = "E_XCATALOG_PROP_SERVICE_ID_TEMPORARY";         break;
#endif
#endif
	/* internal properties */
	case E_XCATALOG_PROP_INTERNAL_RECORD_STATUS:         ret = "E_XCATALOG_PROP_INTERNAL_RECORD_STATUS";       break;
	case E_XCATALOG_PROP_CONFLICT_EXISTS:                ret = "E_XCATALOG_PROP_CONFLICT_EXISTS";              break;
	case E_XCATALOG_PROP_LANG_NAME:                      ret = "E_XCATALOG_PROP_LANG_NAME";                    break;
	case E_XCATALOG_PROP_DELETION_TIME_ENDED:            ret = "E_XCATALOG_PROP_DELETION_TIME_ENDED";          break;
#ifdef RECORD_EXTENSIONS
	case E_XCATALOG_PROP_START_TIME_EXTENDED:            ret = "E_XCATALOG_PROP_START_TIME_EXTENDED";          break;
	case E_XCATALOG_PROP_DURATION_EXTENDED:              ret = "E_XCATALOG_PROP_DURATION_EXTENDED";            break;
#endif
	case E_XCATALOG_PROP_RB_ID:                          ret = "E_XCATALOG_PROP_RB_ID";                        break;
	case E_XCATALOG_PROP_RECORD_STATE:                   ret = "E_XCATALOG_PROP_RECORD_STATE";                 break;
	case E_XCATALOG_PROP_FG_DEST_ID:                     ret = "E_XCATALOG_PROP_FG_DEST_ID";                   break;
	case E_XCATALOG_PROP_TEMP_CLIENT_ID:                 ret = "E_XCATALOG_PROP_TEMP_CLIENT_ID";               break;
	case E_XCATALOG_PROP_IS_TEMP_BACKGROUND:             ret = "E_XCATALOG_PROP_IS_TEMP_BACKGROUND";           break;
	case E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED:        ret = "E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED";      break;
	case E_XCATALOG_PROP_PLAYING:                        ret = "E_XCATALOG_PROP_PLAYING";                      break;
	case E_XCATALOG_PROP_RECORD_START_GT_OFFSET:         ret = "E_XCATALOG_PROP_RECORD_START_GT_OFFSET";       break;
	case E_XCATALOG_PROP_RECORD_END_GT_OFFSET:           ret = "E_XCATALOG_PROP_RECORD_END_GT_OFFSET";         break;
	case E_XCATALOG_PROP_RECORD_START_REX_OFFSET:        ret = "E_XCATALOG_PROP_RECORD_START_REX_OFFSET";      break;
	case E_XCATALOG_PROP_RECORD_END_REX_OFFSET:          ret = "E_XCATALOG_PROP_RECORD_END_REX_OFFSET";        break;
	case E_XCATALOG_PROP_IS_EVENT_TRACKED:               ret = "E_XCATALOG_PROP_IS_EVENT_TRACKED";             break;
	case E_XCATALOG_PROP_PECM_STATE :                    ret = "E_XCATALOG_PROP_PECM_STATE";                   break;
	case E_XCATALOG_PROP_RETRY_TIME :                    ret = "E_XCATALOG_PROP_RETRY_TIME";                   break;
	case E_XCATALOG_PROP_HISTORY_STATE :                 ret = "E_XCATALOG_PROP_HISTORY_STATE";                break;
    case E_XCATALOG_PROP_STREAM_ENCODING_TYPE:           ret = "E_XCATALOG_PROP_STREAM_ENCODING_TYPE";         break;
    case E_XCATALOG_PROP_STREAM_DEFINITION_TYPE:         ret =  "E_XCATALOG_PROP_STREAM_DEFINITION_TYPE";      break;
    case E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE:        ret =  "E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE";     break;
	case E_XCATALOG_PROP_IS_RE_PURCHASABLE:              ret =  "E_XCATALOG_PROP_IS_RE_PURCHASABLE";           break;
	case E_XCATALOG_PROP_RECALC_EXPIRATION_TIME:         ret =  "E_XCATALOG_PROP_RECALC_EXPIRATION_TIME";      break;
	case E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME:  ret =  "E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME"; break;
	case E_XCATALOG_PROP_TRAILER_DURATION:               ret =  "E_XCATALOG_PROP_TRAILER_DURATION";            break;
	case E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW:       ret =  "E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW";    break;
	case E_XCATALOG_PROP_SPECIAL_MSG:                    ret =  "E_XCATALOG_PROP_SPECIAL_MSG";                 break;
	case E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME :       ret =  "E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME";     break;
	case E_XCATALOG_PROP_UCRID :                         ret =  "E_XCATALOG_PROP_UCRID";                       break;
	case E_XCATALOG_PROP_PLANNER_FLAGS :                 ret =  "E_XCATALOG_PROP_PLANNER_FLAGS";               break;
	case E_XCATALOG_PROP_SIGNUP_HANDLE_ID :              ret =  "E_XCATALOG_PROP_SIGNUP_HANDLE_ID";            break;
	case E_XCATALOG_PROP_SIGNUP_HANDLE_ROW :             ret =  "E_XCATALOG_PROP_SIGNUP_HANDLE_ROW";           break;
	case E_XCATALOG_PROP_BOOKING_TYPE :                  ret =  "E_XCATALOG_PROP_BOOKING_TYPE";                break;
	case E_XCATALOG_PROP_DISK_QUOTA_ID :                 ret =  "E_XCATALOG_PROP_DISK_QUOTA_ID";               break;
	case E_XCATALOG_PROP_XPUSH_BITS :                    ret =  "E_XCATALOG_PROP_XPUSH_BITS";                  break;
	case E_XCATALOG_PROP_PVOD_EXPIRATION_TIME :          ret =  "E_XCATALOG_PROP_PVOD_EXPIRATION_TIME";        break;
	case E_XCATALOG_PROP_EXPIRATION_POLICY :             ret =  "E_XCATALOG_PROP_EXPIRATION_POLICY";           break;
	case E_XCATALOG_PROP_IS_RECORD_LED_ON :              ret =  "E_XCATALOG_PROP_IS_RECORD_LED_ON";            break;
	case E_XCATALOG_PROP_IS_ENABLE_GT_USE :              ret =  "E_XCATALOG_PROP_IS_ENABLE_GT_USE";            break;
	case E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE :       ret =  "E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE";     break;
	case E_XCATALOG_PROP_IS_TO_BE_REMOVED :              ret =  "E_XCATALOG_PROP_IS_TO_BE_REMOVED";            break;
	case E_XCATALOG_PROP_SCHEDULED_START_OFFSET :        ret =  "E_XCATALOG_PROP_SCHEDULED_START_OFFSET";      break;
	case E_XCATALOG_PROP_SCHEDULED_END_OFFSET :          ret =  "E_XCATALOG_PROP_SCHEDULED_END_OFFSET";        break;
	case E_XCATALOG_PROP_IS_DELETED :                    ret =  "E_XCATALOG_PROP_IS_DELETED";                  break;
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL_GP
	case E_XCATALOG_PROP_RENTAL_GRACE_PERIOD :           ret = "E_XCATALOG_PROP_RENTAL_GRACE_PERIOD";          break;
#endif
	case E_XCATALOG_PROP_LOCATOR_IP_PROGRAM :            ret = "E_XCATALOG_PROP_LOCATOR_IP_PROGRAM";           break;
	case E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET :           ret = "E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET";          break;
#ifdef		E_XCATALOG_PROP_IPVOD_ASSET_TYPE
	case E_XCATALOG_PROP_IPVOD_ASSET_TYPE :		         ret = "E_XCATALOG_PROP_IPVOD_ASSET_TYPE";             break;
#endif	/*	E_XCATALOG_PROP_IPVOD_ASSET_TYPE */

#ifdef		E_XCATALOG_PROP_IS_PRIMARY_VIEWED
	case E_XCATALOG_PROP_IS_PRIMARY_VIEWED :	         ret = "E_XCATALOG_PROP_IS_PRIMARY_VIEWED";            break;
#endif /*	E_XCATALOG_PROP_IS_PRIMARY_VIEWED */

#ifdef		E_XCATALOG_PROP_IS_TRAILER_EXISTS
	case E_XCATALOG_PROP_IS_TRAILER_EXISTS :	         ret = "E_XCATALOG_PROP_IS_TRAILER_EXISTS";            break;
#endif /*	E_XCATALOG_PROP_IS_TRAILER_EXISTS */

#ifdef		E_XCATALOG_PROP_OFFER_NUMBER 
	case E_XCATALOG_PROP_OFFER_NUMBER:			         ret = "E_XCATALOG_PROP_OFFER_NUMBER";                 break;
#endif /*	E_XCATALOG_PROP_OFFER_NUMBER */

#ifdef		E_XCATALOG_PROP_MEMBERS_NUM	
	case E_XCATALOG_PROP_MEMBERS_NUM:			         ret = "E_XCATALOG_PROP_MEMBERS_NUM";                  break;
#endif /*	E_XCATALOG_PROP_MEMBERS_NUM */

#ifdef		E_XCATALOG_PROP_MEMBERS_NOT_VIEWED
	case E_XCATALOG_PROP_MEMBERS_NOT_VIEWED:	         ret = "E_XCATALOG_PROP_MEMBERS_NOT_VIEWED";           break;
#endif /*	E_XCATALOG_PROP_MEMBERS_NOT_VIEWED */

#ifdef		E_XCATALOG_PROP_IS_EPG_VIEWED
	case E_XCATALOG_PROP_IS_EPG_VIEWED:		             ret = "E_XCATALOG_PROP_IS_EPG_VIEWED";		           break;	
#endif /*	E_XCATALOG_PROP_IS_EPG_VIEWED */

	case E_XCATALOG_PROP_IPVOD_EXPIRY_DATE :	         ret = "E_XCATALOG_PROP_IPVOD_EXPIRY_DATE";            break;
	case E_XCATALOG_PROP_GROUP_PROGRAM_ID:		         ret = "E_XCATALOG_PROP_GROUP_PROGRAM_ID";	           break;
	case E_XCATALOG_PROP_BOOKING_TIME:			         ret = "E_XCATALOG_PROP_BOOKING_TIME";		           break;

	case E_XCATALOG_PROP_STRATEGY_PULL_VOD :             ret = "E_XCATALOG_PROP_STRATEGY_PULL_VOD";            break;
	case E_XCATALOG_PROP_STRATEGY_CIMP:                  ret = "E_XCATALOG_PROP_STRATEGY_CIMP";                break;
	case E_XCATALOG_PROP_CONTENT_SRC_URL:                ret = "E_XCATALOG_PROP_CONTENT_SRC_URL";		       break;
	case E_XCATALOG_PROP_RECORD_BOOKING_STATUS:          ret = "E_XCATALOG_PROP_RECORD_BOOKING_STATUS";        break;
	case E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS:	     ret = "E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS";      break;
	case E_XCATALOG_PROP_REMINDER_BOOKING_STATUS:        ret = "E_XCATALOG_PROP_REMINDER_BOOKING_STATUS";      break;
	case E_XCATALOG_PROP_AUTOTUNE_BOOKING_STATUS:        ret = "E_XCATALOG_PROP_AUTOTUNE_BOOKING_STATUS";      break;
	case E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS:         ret = "E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS";	   break;
	case E_XCATALOG_PROP_IS_FAILED:					     ret = "E_XCATALOG_PROP_IS_FAILED";					   break;
	case E_XCATALOG_PROP_IS_PROGRESSIVE_VIEW_ALLOWED:    ret = "E_XCATALOG_PROP_IS_PROGRESSIVE_VIEW_ALLOWED";  break;
	case E_XCATALOG_PROP_XTV_S_ASSET_ID:                 ret = "E_XCATALOG_PROP_XTV_S_ASSET_ID";               break;

#ifdef E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES
	case E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES:  ret = "E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES"; break;
#endif /* E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES*/

    case E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS:     ret = "E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS";  break;   
    case E_XCATALOG_PROP_END_TIME:                       ret = "E_XCATALOG_PROP_END_TIME";                    break;             
    case E_XCATALOG_PROP_CIMP_DURATION:                  ret = "E_XCATALOG_PROP_CIMP_DURATION ";              break;       
    case E_XCATALOG_PROP_IS_DOWNLOAD_EVENT:              ret = "E_XCATALOG_PROP_IS_DOWNLOAD_EVENT ";          break;   

#ifdef E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER
    case E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER:       ret = "E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER";     break;
#endif /* E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER */

#ifdef E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED
    case E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED:   ret = "E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED"; break;
#endif /* E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED */

#ifdef E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR
    case E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR:         ret = "E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR";       break;
#endif /* E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR */

#ifdef E_XCATALOG_PROP_MSP_SESSION_RETRY_ATTEMPT
		case E_XCATALOG_PROP_MSP_SESSION_RETRY_ATTEMPT:		 ret = "E_XCATALOG_PROP_MSP_SESSION_RETRY_ATTEMPT";	   break;
#endif /* E_XCATALOG_PROP_MSP_SESSION_RETRY_ATTEMPT */

#ifdef E_XCATALOG_PROP_READY_FOR_PLAYBACK
		case E_XCATALOG_PROP_READY_FOR_PLAYBACK:		 ret = "E_XCATALOG_PROP_READY_FOR_PLAYBACK";	   break;		
#endif /* E_XCATALOG_PROP_READY_FOR_PLAYBACK */



#ifdef XTVSER_FEATURE_DYNAMICAL_SUBSCRIPTION_UPDATE
    case E_XCATALOG_PROP_SUBS_UPGRADE_CHANNEL_KEY:       ret = "E_XCATALOG_PROP_SUBS_UPGRADE_CHANNEL_KEY";     break;
    case E_XCATALOG_PROP_SUBS_UPGRADE_TRACK_TAG:         ret = "E_XCATALOG_PROP_SUBS_UPGRADE_TRACK_TAG";       break;    
#endif /* XTVSER_FEATURE_DYNAMICAL_SUBSCRIPTION_UPDATE */


#ifdef XTVSER_FEATURE_PVOD_CONTROL
    case E_XCATALOG_PROP_HEADEND_PVOD_EXPIRATION_TIME:   ret = "E_XCATALOG_PROP_HEADEND_PVOD_EXPIRATION_TIME"; break;
    case E_XCATALOG_PROP_REMOVED_FROM_ANYTIME:           ret = "E_XCATALOG_PROP_REMOVED_FROM_ANYTIME";         break;
    case E_XCATALOG_PROP_SAVE_TO_PLANNER_ALLOWED:        ret = "E_XCATALOG_PROP_SAVE_TO_PLANNER_ALLOWED";      break;
    case E_XCATALOG_PROP_EXPIRE_AFTER_SAVE:              ret = "E_XCATALOG_PROP_EXPIRE_AFTER_SAVE";            break;
#endif /* XTVSER_FEATURE_PVOD_CONTROL */

#ifdef E_XCATALOG_PROP_CGMS_A_DATA
    case E_XCATALOG_PROP_CGMS_A_DATA:                    ret = "E_XCATALOG_PROP_CGMS_A_DATA";                  break;
#endif /* E_XCATALOG_PROP_CGMS_A_DATA */
#ifdef  E_XCATALOG_PROP_DISAPPEARED
    case E_XCATALOG_PROP_DISAPPEARED:                    ret = "E_XCATALOG_PROP_DISAPPEARED";                  break;
#endif
#ifdef  E_XCATALOG_PROP_STRATEGY_SERIES
    case E_XCATALOG_PROP_STRATEGY_SERIES:                ret = "E_XCATALOG_PROP_STRATEGY_SERIES";              break;
#endif
#ifdef  E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT
    case E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT:       ret = "E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT";     break;
#endif
#ifdef  E_XCATALOG_PROP_FG_DEST_XLOCATOR
    case E_XCATALOG_PROP_FG_DEST_XLOCATOR:               ret = "E_XCATALOG_PROP_FG_DEST_XLOCATOR";             break;
#endif
#ifdef E_XCATALOG_PROP_XPUSH_PRIORITY
    case E_XCATALOG_PROP_XPUSH_PRIORITY:                 ret = "E_XCATALOG_PROP_XPUSH_PRIORITY";               break;
#endif
#ifdef  E_XCATALOG_PROP_INTERNAL_REMIND_STATUS
    case  E_XCATALOG_PROP_INTERNAL_REMIND_STATUS:        ret = "E_XCATALOG_PROP_INTERNAL_REMIND_STATUS";       break;
#endif
#ifdef  E_XCATALOG_PROP_DISK_LABEL
    case  E_XCATALOG_PROP_DISK_LABEL:                    ret = "E_XCATALOG_PROP_DISK_LABEL";                   break;
#endif
#ifdef  E_XCATALOG_PROP_ARCHIVE_CONTENT
    case  E_XCATALOG_PROP_ARCHIVE_CONTENT:               ret = "E_XCATALOG_PROP_ARCHIVE_CONTENT";              break;
#endif

        default:
		ret = "XCATALOG_PROP UNKNOWN";                                                                         break;
	} /*switch*/

    return ret;	
}


#endif /*TYPE_TO_STRING_ON*/

char *TYPE2STR_ContentState( _in_ int value )
{
   XDEBUG_DEFINE_FUNC(TYPE2STR_ContentState)
       
   switch(value)
   {
    case E_XCONTENT_STATUS_ILLEGAL:
        return "ILLEGAL";
	case E_XCONTENT_STATUS_NO_CONTENT:
		return "NONE";
	case E_XCONTENT_STATUS_PARTIAL:
		return "PARTIAL";
	case E_XCONTENT_STATUS_ALL:
		return "ALL";
	case E_XCONTENT_STATUS_CORRUPTED:
		return "CORRUPT";
   }
	return "INVALID";
}


/* nondebug */
#else 

PUBFUNC void CATALOG_DEBUG_Init()
{
}
PUBFUNC void CATALOG_DEBUG_Run()
{
}
PUBFUNC void CATALOG_DEBUG_Term()
{
}
PUBFUNC XSTATUS CATALOG_DEBUG_ReceiveMessage(XMSG *msg, XBOOL *b_used)
{
    return X_OK;
}
PUBFUNC void CATALOG_DEBUG_SaveAction(XPROGRAM_ID nProgramId,
									  XCATHANDLE hCatalog,
									  XCATALOG_JOURNAL_ACTION eAction,
									  XULONG nData)
{
}
PUBFUNC XSTATUS CATALOG_DisplayInternal (XCATHANDLE cat_handle,
										 XBOOL is_full)
{
    return (X_OK);
}


PUBFUNC XSTATUS CATALOG_DisplayProg (XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle)
{
    return (X_OK);
}

PUBFUNC XSTATUS CATALOG_ShortDisplayProg (XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle)
{
    return (X_OK);
}

PUBFUNC XSTATUS CATALOG_PrintCatalogInfo(XCATHANDLE cat_handle,XBOOL is_warn)
{
    return (X_OK);
}

PUBFUNC char *TYPE2STR_Xprop( _in_ /* E_XCATALOG_PROP &
									E_XCATALOG_PROP_INTERNAL*/
							  const int prop_num )
{
	return "";
}

#endif /* (XDEBUG_LEVEL_FATAL_ENABLED) */

/* EOF */

