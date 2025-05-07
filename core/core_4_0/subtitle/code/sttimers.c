/* file: sttimers.c */  
/****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  %qEnter Task/Module name:$
*  File Name           :  %-r%%-e%
*  Author              :  %qEnter Author / company:$
*  Originated          :  %date%ml2%dc2%ml6%dc3%mr3%date%ml5%dc3%mr2 %time
*
*  Description         :  sttimers.c
*                      :
*
* Changes:-
*
* |DATE    |Modified By      | Mods and Reference
* ---------------------------------------------------------------------------
* |20/01/96|R L MORGAN SSIL  |Created
* |15/02/96|R L MORGAN       |incorporated PTS_PR_Diff function
* |        |                 |PTS_PCR_Diff Created (from A Hayes)
* |14/03/96|K B Weatherhead  |crf 7515 simplified/corrected code.
* |19/03/96|K Weatherhead SSL|OBS7530 new STSetTimers return code.
* |21/03/96|K Weatherhead SSL|OBS7537 Sttimers to allow for running late.
* |25/03/96|K Weatherhead SSL|OBS7540 set default timeout if HDIGetPcr fails.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.12  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:02:18  $
*
****************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdidemux.h"

/* API includes */
#include "apitype.h" 
#include "apigui.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "subevent.h"
#include "rtc.h"
#include "coretask.h"
#include "core_cfg.h"
#include "pes.h"
#include "coredbg.h"

/* Intramodule includes */
#include "stcnst.h"
#include "sttype.h"
#include "subtitle.h"
#include "sttimers.h"
#include "stadtpg.h"
#include "stadtrg.h"
#include "stcbwrp.h"

#ifdef TRACE_OUTPUT
   /* MTH output file handle */
   extern FILE * test_results_file_handle;
#endif

extern OS_EVENT *SUB_EV_QUEUE;
extern const SUB_CB_ACTIONS sub_cb_actions;

static BOOLEAN PTS_timer_active  = FALSE;
static BOOLEAN page_timer_active = FALSE;
static ULONG PTS_timer_id;
static ULONG page_timer_id;

/* local function prototypes */

/****************************************************************************
 *
 * Function Name: STSetTimers
 *
 * Description  : Invoked when a new page segment is received, this function
 *                sets or resets the PTS and PTO timers. PTS comes from the
 *                event payload, and PTO from the page segment.
 *
 * Parameters   : PTS PTStimeout
 *
 * Returns      : OK or PTS_ALREADY_EXPIRED.
 *
 ***************************************************************************/

STATUS STSetTimers(PTS_VALUE PTStimeout)
{
    ULONG     PTS_delay;
    STATUS    status;

#ifdef TRACE_OUTPUT
    fprintf(test_results_file_handle,"STSetTimers\n");
#endif

    status = STCalculateDisplayDelay(PTStimeout,&PTS_delay);

    if (status == PTS_ALREADY_EXPIRED)
    {
        /* 
        ULive00288962, Aster, fix done for 'Duma' VOD asset,
        PTS_delay value changed from 4(160ms) to 1(40ms)
        because driver was giving PCR value ahead of PTS
        for many times(5 times outoff 20 pages), in this case
        PTS_delay = 4; will lead to subtitle page flashing
        and sometimes subtitle page missing so by making
        PTS_delay = 1; subtitle page missing will be avoided,
        but subtitle flashing will be avoided to some extent.
        */
        PTS_delay = MINIMUM_PTS_DELAY;
        status = OK;
    }

    STClearPageTimeoutTimer(); /* Clearing page timeout timer. 
   NOTE: We shouldn't be doing this, but this seems to work for the time being. */
   /* second the PTS timer */
    if (PTS_timer_active) /* ie timer set and running */
    {
         /* clear the old timer */
        TimerClearTimerEx(SUB_TASK, PTS_timer_id);
    }

    DVB_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "STSetTimers", "PTS_delay: 0x%x", PTS_delay));

    /*now set the timer */
    (void)TimerSetTimerEx(&PTS_timer_id,
                            PTS_delay,
                            SUB_EV_QUEUE,
                            SUB_TASK,
                            SUB_TASK,
                            SUB_EV_PTS_EXPIRED); /* indicate which timer is to be set */

    PTS_timer_active = TRUE; /* ie timer set and running */

    return status;
}


/****************************************************************************
 *
 * Function Name:   STSetTtxtTimer ()
 *
 * Description:
 *
 * Parameters:  PTS_VALUE PTStimeout
 *
 * Returns:     OK or PTS_ALREADY_EXPIRED.
 *
 ***************************************************************************/
STATUS STSetTtxtTimer (PTS_VALUE PTStimeout)
{
    ULONG PTS_delay;
    STATUS status;

#ifdef TRACE_OUTPUT
    fprintf(test_results_file_handle,"STSetTimers\n");
#endif

    TTXT_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"STSetTtxtTimer", "..."));
    status = STCalculateDisplayDelay(PTStimeout,&PTS_delay);

    if (status == PTS_ALREADY_EXPIRED)
    {
        OSQEasyPost(NULL,
                                0,
                                SUB_EV_QUEUE,
                                SUB_TASK,
                                SUB_TASK,
                                SUB_EV_TTXT_PTS_EXPIRED);
        status = OK;
    }
    else
    {
        if (PTS_timer_active) /* ie timer set and running */
        {
            /* clear the old timer */
            (void)TimerClearTimerEx(SUB_TASK, PTS_timer_id);
        }

        /*now set the timer */
        status = TimerSetTimerEx( &PTS_timer_id,
                                                PTS_delay,
                                                SUB_EV_QUEUE,
                                                SUB_TASK,
                                                SUB_TASK,
                                                SUB_EV_TTXT_PTS_EXPIRED); /* indicate which timer is to be set */

        if (status == OK)
        {
            PTS_timer_active = TRUE; /* ie timer set and running */
        }
    }

    if(status == OK)
    {
        STClearPageTimeoutTimer();
    }

    return status;
}

/****************************************************************************
 *
 * Function Name: STSetTtxtPageTimeoutTimer
 *
 * Description:   Sets the page timeout timer
 *
 * Parameters:    The page timeout, in secs
 *
 * Returns: none.
 *
 ***************************************************************************/
STATUS STSetTtxtPageTimeoutTimer(UBYTE page_timeout)
{
    ULONG page_delay;
    STATUS status = OK;

    if (page_timer_active)/* ie timer set */
    {
        /* clear the old timer */
        (void)TimerClearTimerEx(SUB_TASK, page_timer_id);
    }

    /* page_delay is supplied in seconds so multiply by 50 to get 20ms units */
    page_delay = (ULONG)page_timeout * TIMER_TICKS_PER_SEC;
    TTXT_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "STSetTtxtPageTimeoutTimer", "page_delay: 0x%x", page_delay));
    status = TimerSetTimerEx(  &page_timer_id,
                                page_delay,
                                SUB_EV_QUEUE,
                                SUB_TASK,
                                SUB_TASK,
                                SUB_EV_TTXT_PAGE_TIMED_OUT);

    page_timer_active = TRUE; /* ie timer set */

    return status;
}

/****************************************************************************
 *
 * Function Name: STClearPageTimeoutTimer
 *
 * Description:   Clears the page timeout timer
 *
 * Parameters:    Nothing
 *
 * Returns: none.
 * 
 ***************************************************************************/
 STATUS STClearPageTimeoutTimer(void)
{
    STATUS    status = OK;

    if (page_timer_active)/* ie timer set */
    {
        SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "STClearPageTimeoutTimer", "..."));

        /* clear the old timer */
        status = TimerClearTimerEx(SUB_TASK, page_timer_id);

        /* CQ606921-page_timer_active should be set to FALSE once timer
         * is cleared and hence page_timer_active is set to FALSE.
         */
        page_timer_active = FALSE;
    }
    return status;
}

/****************************************************************************
 *
 * Function Name: STSetPageTimeoutTimer
 *
 * Description:   Sets the page timeout timer
 *
 * Parameters:    The page timeout, in secs
 *
 * Returns: none.
 *
 ***************************************************************************/
STATUS STSetPageTimeoutTimer(UBYTE page_timeout)
{
    ULONG     page_delay;
    STATUS status = OK;

    if (page_timer_active)/* ie timer set */
    { 
        /* clear the old timer */         
        (void)TimerClearTimerEx(SUB_TASK, page_timer_id);
    }

    /* page_delay is supplied in seconds so multiply by 50 to get 20ms units */
    page_delay = (ULONG)page_timeout * TIMER_TICKS_PER_SEC;

    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "STSetPageTimeoutTimer", "page_delay: 0x%x", page_delay));

    status = TimerSetTimerEx(  &page_timer_id,
                    page_delay,
                    SUB_EV_QUEUE,
                    SUB_TASK,
                    SUB_TASK,
                    SUB_EV_PAGE_TIMED_OUT);

    page_timer_active = TRUE; /* ie timer set */

    return status;
}
/****************************************************************************
 *
 * Function Name: STClearTimers
 *
 * Description:   Clears the PTS and PTO timers and their ids
 *
 * Parameters: none.
 *
 * Returns: none.
 *
 ***************************************************************************/

void STClearTimers(void)
{
#ifdef TRACE_OUTPUT                               
   fprintf(test_results_file_handle,"STClearTimers\n");
#endif   

   if (PTS_timer_active) /* ie timer set and running */
   {  
      /* clear the old timer */         
      (void)TimerClearTimerEx(SUB_TASK, PTS_timer_id);
      PTS_timer_active  = FALSE;
   }

   if (page_timer_active) /* ie timer set and running */
   {  
      /* clear the old timer */         
      (void)TimerClearTimerEx(SUB_TASK, page_timer_id);
      page_timer_active = FALSE;
   }
}

/****************************************************************************
 *
 * Function Name: STClearPTSTimer
 *
 * Description:   Clears the PTS timer.
 *
 * Parameters: none.
 *
 * Returns: none.
 *
 ***************************************************************************/

void STClearPTSTimer(void)
{
#ifdef TRACE_OUTPUT                               
   fprintf(test_results_file_handle,"STClearPTSTimer\n");
#endif   

   if (PTS_timer_active) /* ie timer set and running */
   {  
      (void)TimerClearTimerEx(SUB_TASK, PTS_timer_id);
      PTS_timer_active  = FALSE;
   }
}
 
/****************************************************************************
 *
 * Function Name: STCalculateDisplayDelay
 *
 * Description: calculates the difference in system timer ticks between the 
 *              presentation time stamp (PTS) of the subtitles and the 
 *              current time (the PCR).  This routine allows for wrap around
 *              of the timer values.  If the PTS a long way behind the PCR then a 
 *              return status will indicate this. If the PTS is only a small amount behind the
            PCR it is the returned delay time is made slightly positive.
 *
 * Parameters: PTS_data 5 Bytes(33 bits) of timer value
 *
 * Returns: the difference in system timer ticks between the two values OR
 *          status = PTS_ALREADY_EXPIRED if the time has alread passed.
 *
 ***************************************************************************/

STATUS STCalculateDisplayDelay(UBYTE *PTS_data, ULONG *diff)
{
    PCR PCR_data_structure;
    UBYTE *PCR_data = PCR_data_structure.pcr_value;
    STATUS return_status = OK;
    HDI_STATUS hdi_status;
    long   pts;
    long   pcr;
    long   signed_diff;

    hdi_status = PesGetPcr(&PCR_data_structure);

    SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "STCalculateDisplayDelay", "PesGetPcr().. hdi_status: %d", hdi_status));

    if (hdi_status != OK) /* failure of PCR timer */
    {
            *diff = PCR_FAIL_DRAW_TIME;
    }
    else
    {     
                /* First lose four bits to allow storage in long */
                pts = ((long)PTS_data[0]>>4)|((long)PTS_data[1]<<4)|
                      ((long)PTS_data[2]<<12)|((long)PTS_data[3]<<20)|
                      ((long)(PTS_data[4]&0x01)<<28);
                pcr = ((long)PCR_data[0]>>4)|((long)PCR_data[1]<<4)|
                      ((long)PCR_data[2]<<12)|((long)PCR_data[3]<<20)|
                      ((long)(PCR_data[4]&0x01)<<28);

                SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "STCalculateDisplayDelay", "PTS: 0x%02x%02x%02x%02x%02x, PCR: 0x%02x%02x%02x%02x%x",
                            PTS_data[4], PTS_data[3], PTS_data[2], PTS_data[1], PTS_data[0],
                            PCR_data[4], PCR_data[3], PCR_data[2], PCR_data[1], PCR_data[0]));

                if((0 == pts) || (0 == pcr))
                {
                    *diff = PCR_FAIL_DRAW_TIME;
                }
                else
                {
                  /* take the difference, note 29-bit result */
                  signed_diff = pts - pcr; 

                  SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "STCalculateDisplayDelay", "signed_diff(pts - pcr): 0x%x", signed_diff));

                  /* Compensate for wrap-around of either of the values */
                  if(signed_diff < -0xfffffffL)
                  {
                      signed_diff += 0x1fffffffL;
                  }
                  else if (signed_diff > 0xfffffffL)
                  {
                      signed_diff -= 0x1fffffffL;
                  }


                  /* diff is in units of 0.178 msec, so need to convert */

                  /* ULive00470681: The diff has to be converted in ticks.
                   * using 20/0.178 instead of 20/0.18. Diff will be in 
                   * terms of 90khz and first four bits already neglected
                   * to fit in long.
                   * PTS_TICKS_PER_SEC = 90000>>4 = 5625
                   * RTC TIMER_TICKS_PER_SEC = 50 */
                  signed_diff = (long)(signed_diff/PTS_TICKS_PER_TIMER_TICK); /* 112.5 = 5625/50 i.e 20/0.178 */

                  /* add the fixed delay to the presentation time */
                  /* No need of null checking, Because this function pointer always will have valid address */
                  (void)sub_cb_actions.SubCbActionCalcDelay(&signed_diff);

                    if(signed_diff > MINIMUM_DRAW_TIME)
                    {  
                      /* We should have enough time to draw the subtitle */
                      *diff = (ULONG)signed_diff;
                    }
                    else
                    {
                        if (signed_diff < 0)
                        {
                           *diff = 0;
                          return_status = PTS_ALREADY_EXPIRED;
                        }
                        else
                        {
                           /* 
                          Enough time to flash subtitle onto screen if getting to far behind 
                          If far to far behind buffer will corrupt and we will start afresh
                          */
                          *diff = MINIMUM_DRAW_TIME;
                        }
                    }
                }
    }

    SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "STCalculateDisplayDelay", "*diff: 0x%X, return_status: 0x%X", *diff, return_status));

    return(return_status);
}

/****************************************************************************
 *
 * Function Name: STSetPageTimerInactive()
 *
 * Description: Clears the page timer active flag
 *
 * Parameters: None
 *
 * Returns: OK
 *
 ***************************************************************************/

STATUS STSetPageTimerInactive(void)
{
   page_timer_active = FALSE;

   return(OK);
}

#if defined(ENABLE_NWFILE_PLAYBACK) || defined(DVB_SUBTITLE_PAUSE_SUPPORT) /* CQ960162 */
/*******************************************************************************
 *
 *  Function Name : STSetPageTimerState
 *  Description   : Sets page_timer_active to TRUE/FALSE. 
 *  Parameters    : new_state
 *  Changes       : page_timer_active
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS STSetPageTimerState(BOOLEAN new_state)
{
   page_timer_active = new_state;

   return(OK);
}


/*******************************************************************************
 *
 *  Function Name : STSetPageTimerValue
 *  Description   : Sets page timer with left over time for page. 
 *  Parameters    : timer_value
 *  Changes       : page_timer_id
 *  Returns       : status
 *
 ******************************************************************************/
STATUS STSetPageTimerValue(ULONG timer_value)
{
    STATUS status = TimerSetTimerEx(  &page_timer_id,
                                    timer_value,
                                    SUB_EV_QUEUE,
                                    SUB_TASK,
                                    SUB_TASK,
                                    SUB_EV_PAGE_TIMED_OUT);
   return(status);
}


/*******************************************************************************
 *
 *  Function Name : IsPageTimerActive
 *  Description   : Gets page timer active status.  
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN IsPageTimerActive(void)
{
   return page_timer_active;
}


/*******************************************************************************
 *
 *  Function Name : STGetPageTimeLeft
 *  Description   : Gets left over time for page. Is it assumed that caller checks 
                  : for timer active condition before calling this function
 *  Parameters    : timer_value
 *  Changes       : page_timer_id
 *  Returns       : status
 *
 ******************************************************************************/
ULONG STGetPageTimeLeft(void)
{
    ULONG time_left = 0;

    TimerRequestTimeLeft(SUB_TASK, page_timer_id, &time_left);
    return time_left;
}

/*******************************************************************************
 *
 *  Function Name : STSetPTSTimerState
 *  Description   : Sets PTS_timer_active to TRUE/FALSE. 
 *  Parameters    : new_state
 *  Changes       : PTS_timer_active
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS STSetPTSTimerState(BOOLEAN new_state)
{
   PTS_timer_active = new_state;

   return(OK);
}


/*******************************************************************************
 *
 *  Function Name : STSetPTSTimerValue
 *  Description   : Sets PTS timer value to left over PTS time. 
 *  Parameters    : timer_value
 *  Changes       : 
 *  Returns       : status
 *
 ******************************************************************************/
STATUS STSetPTSTimerValue(ULONG timer_value)
{
   STATUS status = TimerSetTimerEx(  &PTS_timer_id,
                                   timer_value,
                                   SUB_EV_QUEUE,
                                   SUB_TASK,
                                   SUB_TASK,
                                   SUB_EV_PTS_EXPIRED);
   return(status);
}


/*******************************************************************************
 *
 *  Function Name : IsPTSTimerActive
 *  Description   : Returns current PTS timer state. 
 *  Parameters    : None
 *  Changes       : 
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN IsPTSTimerActive(void)
{
   return PTS_timer_active;
}


/*******************************************************************************
 *
 *  Function Name : STGetPTSTimeLeft
 *  Description   : returns the timeout period remaining on PTS_timer_id. Is it 
                  : assumed that caller checks for timer active condition 
                  : before calling this function . 
 *  Parameters    : None
 *  Changes       : 
 *  Returns       : time left
 *
 ******************************************************************************/
ULONG STGetPTSTimeLeft(void)
{
    ULONG time_left = 0;
    TimerRequestTimeLeft(SUB_TASK, PTS_timer_id, &time_left);
    return time_left;
}
#endif /* ENABLE_NWFILE_PLAYBACK / DVB_SUBTITLE_PAUSE_SUPPORT */

/****************************************************************************
 *
 * Function Name: STSetPTSTimerInactive()
 *
 * Description: Clears the PTS timer active flag
 *
 * Parameters: None
 *
 * Returns: OK
 *
 ***************************************************************************/

STATUS STSetPTSTimerInactive(void)
{
   PTS_timer_active = FALSE;

   return(OK);
}


