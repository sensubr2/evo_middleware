/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without    whose
*  prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE X
*  Task/Module Name    :  CA Interface
*  File Name           :  sub_mon.h
*  Author              :  Srinivasa Raghavan
*  Originated          :  January 25 2010
*
*  Description         :  Declarations of data types required for subscription
*                         Monitoring
*
*
*
******************************************************************************/

#ifndef __SUB_MON_H__
#define __SUB_MON_H__

#define CASM_SECONDS_IN_MINUTE       (60)

#define CASM_MINUTES_IN_HOUR         (60)

#define CASM_HOURS_IN_DAY            (24)

/*Alarm time in hours of day*/

#ifndef SUB_MON_ALARM_TIME_IN_HOURS
/*Alarm time of the day is by default 3 am*/
#define SUB_MON_ALARM_TIME_IN_HOURS  (3)

#endif

#ifdef CI_BCM7325_SUPPORT
BOOLEAN GetSlotStateForSubscription(void);
void SetSlotStateForSubscription(BOOLEAN state);
#endif /*CI_BCM7325_SUPPORT*/
CA_STREAM_OPERATION GetXconnOperation(TAG connection);

#endif
