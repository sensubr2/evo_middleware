/* file: sttimers.h */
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
*  Description         :  sttimers.h
*                      :
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |18/03/96|K Weatherhead SSL|OBS7516 tidy headers etc.
* |19/03/96|K Weatherhead SSL|OBS7530 new STSetTimers return code.
* |21/03/96|K Weatherhead SSL|OBS7537 Sttimers to allow for running late.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   prakashk  $$Date:   Feb 22 2007 15:09:52  $
*
****************************************************************************/

#ifndef STTIMERS_INCLUDED
#define STTIMERS_INCLUDED

#define SUB_DISPLAY_OFFSET          (4) /* 4 system timer ticks - 80ms, 2 video frames */
#define EXTENDED_OFFSET             (10) /* compensate for extra delay induced by java epg */
#define PTS_TICKS_PER_SEC        (5625)
#define TIMER_TICKS_PER_SEC        (50)
#define PTS_TICKS_PER_TIMER_TICK  (112.5) /* PTS_TICKS_PER_SEC/TIMER_TICKS_PER_SEC = 5625/50 ie 112.5*/
#define MINIMUM_DRAW_TIME           (4) /* 4 system timer ticks, 160ms */
#define PCR_FAIL_DRAW_TIME         (50) /* 50 system timer ticks, 1s */
#define MINIMUM_PTS_DELAY           (1) /* 1 system timer ticks, 40ms */

STATUS STSetTimers(PTS_VALUE  PTStimeout);
STATUS STSetTtxtTimer(PTS_VALUE PTStimeout);
STATUS STSetPageTimeoutTimer(UBYTE page_timeout);
STATUS STSetTtxtPageTimeoutTimer(UBYTE page_timeout);

void STClearTimers(void);
void STClearPTSTimer(void);

void CheckTimers(ULONG task_event);

STATUS STSetPageTimerInactive(void);
STATUS STSetPTSTimerInactive(void);
STATUS STClearPageTimeoutTimer(void);

STATUS STSetPageTimerState(BOOLEAN new_state);
STATUS STSetPageTimerValue(ULONG timer_value);
BOOLEAN IsPageTimerActive(void);
ULONG STGetPageTimeLeft(void);
STATUS STSetPTSTimerState(BOOLEAN new_state);
STATUS STSetPTSTimerValue(ULONG timer_value);
BOOLEAN IsPTSTimerActive(void);
ULONG STGetPTSTimeLeft(void);
STATUS STCalculateDisplayDelay(UBYTE *PTS_data,ULONG *diff);

#endif
