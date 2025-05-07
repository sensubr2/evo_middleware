/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DirecTV XTV
*  Task/Module Name    :  CRID Resolver Database Search task
*  File Name           :  CRsmain.h
*  Author              :  Marjorie Jones
*  Originated          :  22/03/40
*
*  Description         :  Header file containing prototypes for entry points in
*                      :  CRID Resolver database search task
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   pramodm  $$Date:   Nov 24 2005 15:21:50  $
*
******************************************************************************/

#ifndef CRS_MAIN_HEADER
#define CRS_MAIN_HEADER

/* Some default values for timers, measured in system delay timer ticks (1 tick = 20ms)
   Note that the underlying OS ticks seem to be every 10ms */
#define STARTUP_CHECK_DELAY       (50)   /* Time to wait before trying to start again */


/******************************************************************************
* EXTERNALLY VISIBLE FUNCTIONS
******************************************************************************/

extern void CrsMainInitialise (ULONG * ticks_to_first_search);
#if defined (ENABLE_MHSI_SUPPORT)
extern STATUS DoImmediateSearchSlice( CR_SEARCH_ID search_id);
extern STATUS GetEventInfoFromCridSearchId(CR_SEARCH_ID search_id, ULONG end_time, ULONG search_mask);
extern STATUS CrsActionImmediateSearch (CR_SEARCH_ID search_id); /*removed time pointer*/
extern void CrsActionPeriodicSearch(void);
#else
extern STATUS CrsActionImmediateSearch (CR_SEARCH_ID search_id, ULONG * ticks_to_next_search_ptr);
extern STATUS CrsActionPeriodicSearch(ULONG * ticks_to_next_search);
#endif
extern STATUS CrsActionRemoveSearch (CR_SEARCH_ID search_id);
extern void CrsNotify_EIT_SC_Subtable_Complete(void);
extern STATUS SetQuickSearchInterval(ULONG search_interval);
extern STATUS SetJITWindow(ULONG jit_search_window);
#ifdef XPUSH_USED
STATUS CheckPushCrid(UBYTE *extended_info,CR_EVENT_DATA event_data,USHORT length );
void CheckForPushCrid(CR_PUSH_EVENT_DATA event_data, CR_SEARCH_TYPE   search_type);
#endif


#endif /* CRS_MAIN_HEADER */
