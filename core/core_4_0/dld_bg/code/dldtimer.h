/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Download
*  File Name           : dldtimer.h
*  Author              : Mike Ertl
*  Originated          :
*
*  Description         : Download timer functions
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   CoxD  $$Date:   Dec 18 1997 15:37:46  $
*
******************************************************************************/

#ifndef _DLDTIMER_H
#define _DLDTIMER_H

#ifndef CLOCKS_PER_SEC
#include <time.h>
#endif /* #ifndef CLOCKS_PER_SEC */

typedef struct timer_struct {
  ULONG start_ticks;
  ULONG timeout_ticks;
  BOOLEAN timer_set;
} TIMER_STRUCT;

extern void DldTimerReset(void);
extern STATUS DldTimerStart(USHORT minute_timeout);
extern STATUS DldTimerState(void);
extern STATUS DldTimerStop(void);

#endif /* ifndef _DLDTIMER_H */
