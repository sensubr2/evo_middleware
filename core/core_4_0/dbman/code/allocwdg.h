/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DBManager: Allocation Watchdog
*  File Name           :  allocwdg.h
*  Author              :  J L Cunningham
*  Originated          :  10/01/96
*
*  Description         :  Watchdog task to time the acquisition of PSI-SI tables.
*                         Object ALLOCATION_WATCHDOG and its internal methods.
*                         This is a multistreaming Core so we can have WD timers
*                         to monitor tables from different xconnections (demux).
*                         All are managed in the same way and xconnection is one
*                         of the fields in the structure WATCHDOG.
*                         The access to the WDT date is done through the methods
*                         in WATCHDOG.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.15  $$Author:   rameshbabup  $$Date:   Jun 22 2007 17:26:04  $
*
******************************************************************************/

#ifndef ALLOCWDG_INCLUDED
#define ALLOCWDG_INCLUDED


/* define here so as to keep HDI clean */
/* only valid for NTL Dchip V1 */
/* need to check for other versions of DCHIP */

#define MAX_NUM_OF_PSI_FILTERS      (64)

#define AWD_ONE_SECOND  (10)  /* i.e. 100ms resolution */

#define AWD_LARGE_OVERRUN   (5 * AWD_ONE_SECOND)    /* 5 seconds  */
#define AWD_MED_OVERRUN     (2 * AWD_ONE_SECOND)    /* 2 seconds  */
#define AWD_SMALL_OVERRUN   (4)                     /* 0.4 seconds */

/* Increased all timesouts ( except PSI) to allow for longer cycle times of SI */
/* This will only affect the STB if there is a problem with the transport stream */

#define AWD_PSI_TIMEOUT             (5)                                                 /* 0.5 seconds */
#define AWD_FREQUENT_SI_TIMEOUT     ((2 * (2 * AWD_ONE_SECOND)) + AWD_SMALL_OVERRUN)    /* 4.4 seconds */
#define AWD_STANDARD_SI_TIMEOUT     ((2 * (10 * AWD_ONE_SECOND)) + AWD_MED_OVERRUN)     /* 22  seconds */
#define AWD_EXTENDED_SI_TIMEOUT     ((2 * (30 * AWD_ONE_SECOND)) + AWD_LARGE_OVERRUN)   /* 65  seconds */
/*#define AWD_EIT_SCHED_TIMEOUT              ((8 * (30 * AWD_ONE_SECOND)) + AWD_LARGE_OVERRUN) */ /* 245 seconds */
#define AWD_EIT_SCHED_TIMEOUT              ((2 * (30 * AWD_ONE_SECOND)) + AWD_LARGE_OVERRUN) /* making 65 seconds */

/* Use DVB rates with an allowance except for EITSC where STAR times are used */
/* All have an overunn added to them */

#define AWD_PMT_TIMEOUT                 (AWD_FREQUENT_SI_TIMEOUT)
/*PAT timeout is changed to 1 second to be in safer side to get the PAT always,although the standard is 500ms*/
#define AWD_PAT_TIMEOUT                 (AWD_PSI_TIMEOUT * 2)
#define AWD_CAT_TIMEOUT                 (AWD_FREQUENT_SI_TIMEOUT)
#define AWD_NIT_ACTUAL_TIMEOUT          (AWD_STANDARD_SI_TIMEOUT)
#ifndef BAT_CYCLE_TIME
#define AWD_BAT_TIMEOUT                 (AWD_STANDARD_SI_TIMEOUT)
#else
#define AWD_BAT_TIMEOUT                 ((2 * (BAT_CYCLE_TIME * AWD_ONE_SECOND)) + AWD_MED_OVERRUN)
#endif
#define AWD_SDT_ACTUAL_TIMEOUT          (AWD_FREQUENT_SI_TIMEOUT)
#define AWD_SDT_OTHER_TIMEOUT           (AWD_STANDARD_SI_TIMEOUT)
#define AWD_EIT_PF_ACTUAL_TIMEOUT       (AWD_FREQUENT_SI_TIMEOUT)
#define AWD_EIT_REF_ACTUAL_TIMEOUT      (AWD_STANDARD_SI_TIMEOUT)
#define AWD_EIT_REF_OTHER_TIMEOUT       (AWD_STANDARD_SI_TIMEOUT)
#ifndef EITSC_CYCLE_TIME
#define AWD_EIT_SC_DAYS_0_7_TIMEOUT     (AWD_EIT_SCHED_TIMEOUT)
#else
#define AWD_EIT_SC_DAYS_0_7_TIMEOUT     ( EITSC_CYCLE_TIME * AWD_ONE_SECOND )
#endif
#ifndef CORE_EITPFO_CYCLE_TIME
#define AWD_EIT_PF_OTHER_TIMEOUT        (AWD_STANDARD_SI_TIMEOUT)
#else
#define AWD_EIT_PF_OTHER_TIMEOUT        (CORE_EITPFO_CYCLE_TIME * AWD_ONE_SECOND)
#endif

#define AWD_TDT_TIMEOUT                 (AWD_STANDARD_SI_TIMEOUT + (10 * AWD_ONE_SECOND))

#define AWD_PDT_TIMEOUT                 (AWD_EXTENDED_SI_TIMEOUT)

#define AWD_TOT_TIMEOUT                 (AWD_STANDARD_SI_TIMEOUT)
#define AWD_DEA_TIMEOUT                 (USHORT)(0xFFFF) /*Should be no timeout, always on filters */

#define AWD_LMT_TIMEOUT                 (AWD_EXTENDED_SI_TIMEOUT)
#define AWD_SMT_TIMEOUT                 (AWD_EXTENDED_SI_TIMEOUT)
#define AWD_EMT_TIMEOUT                 (AWD_EXTENDED_SI_TIMEOUT)

#define AWD_MOE_TIMEOUT                 (AWD_STANDARD_SI_TIMEOUT + (8 * AWD_ONE_SECOND)) /* 30 seconds */
#define AWD_MOX_TIMEOUT                 (AWD_STANDARD_SI_TIMEOUT)
#define AWD_MOO_TIMEOUT                 (AWD_STANDARD_SI_TIMEOUT)
#define AWD_MOC_TIMEOUT                 (AWD_STANDARD_SI_TIMEOUT)

#define AWD_OCT_TIMEOUT                 (5 * AWD_ONE_SECOND) /*5 seconds*/

#define AWD_AIT_TIMEOUT                 (10 * AWD_EXTENDED_SI_TIMEOUT)

/*TVCT timeout is changed to 1 second to be in safer side,although the standard is 400ms*/
#define AWD_TVCT_TIMEOUT                (AWD_PSI_TIMEOUT * 2)

/*SKEVTB Schedule timeout as of now considering as AWD_STANDARD_SI_TIMEOUT.
  Later we will define AWD_SKEVTB_SCHED_TIMEOUT */
#define AWD_SKEVTB_TIMEOUT              (AWD_STANDARD_SI_TIMEOUT)

#define AWD_INVALID_TIMEOUT  0xFFFF
#define AWD_INFINITE_TIMEOUT 0x0

/* watchdog class */

typedef struct watchdog
{
    BOOLEAN active;
    USHORT timeout_count;
    USHORT event_qualifier;
    TAG allocation_tag;
} WATCHDOG;

/* allocation watchdog class */

typedef struct allocation_watchdog
{
    void (*SetTimeout)(USHORT timeout, USHORT event_qualifier,
        TAG allocation_tag, TAG *timeout_tag);
    void (*ResetTimeout)(TAG timeout_tag);

    WATCHDOG *watchdog;
} ALLOCATION_WATCHDOG;

extern ALLOCATION_WATCHDOG allocation_watchdog;

#endif


