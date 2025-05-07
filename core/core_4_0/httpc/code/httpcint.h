/*****************************************************************************
*  Copyright (c) 2002 : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core Phase 3.5
*  Task/Module Name    :    httpc
*  File Name           :    httpcint.h
*  Author              :    R.Mckee
*  Creation Date       :    20/11/2002
*
*  Description         :    HTTP Client intra task function prototypes.
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.2  $$Author:   MCKEER  $$Date:   Mar 07 2003 15:59:08  $
*
******************************************************************************/

#ifndef HTTPCINT_H_INCLUDED
#define HTTPCINT_H_INCLUDED

#ifndef POLL_TICK_LENGTH
#ifdef HTTP_OPTIMIZATION
#define POLL_TICK_LENGTH    20 /* 20ms polling period */

#else/*HTTP_OPTIMIZATION*/
#define POLL_TICK_LENGTH    40 /* 40ms polling period */

#endif /*HTTP_OPTIMIZATION*/
#endif

/* Calculate number of RTC Timer ticks we require between events (round up) */
#define RTC_TIMER_TICKS ((POLL_TICK_LENGTH + (RTC_TIMER_UNITS_MS - 1)) / RTC_TIMER_UNITS_MS)

/* set the socket session idle time for 5 seconds */
#define SESSION_IDLE_TIMEOUT  ((9000 / RTC_TIMER_UNITS_MS) / RTC_TIMER_TICKS)

/* set socket read/write inactivity for 90 seconds
   should be greater than the TCP connection timeout - default 75 seconds */
#define SOCKET_RW_TIMEOUT ((90000 / RTC_TIMER_UNITS_MS) / RTC_TIMER_TICKS)
#define SECS_TO_MS (1000)
/****************** httpctsk.c ***************/

extern STATUS DispatchNextHttpRequest(BOOLEAN decrement,
                                      BOOLEAN security_used);
 extern STATUS HandleHttpUnAuthorizedAccess(HTTP_SESSION *HttpSession);
 
/****************** httpsm.c ****************/

extern void ActionAbortObject(HTTP_PL_ABORT_OBJECT *payload);
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
void ActionHttpCloseSockets(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);
extern void ActionSuspendObject(HTTP_PL_SUSPEND_OBJECT *payload);
extern void ActionHttpReadObj(HTTP_PL_READ_OBJECT *payload);
extern void InitHttpSessions(void);
extern void CloseAllSocketsOfClient(HTTP_PL_CLOSE_COMM_LINK *payload);
//extern void PollTimerExpired(void);
extern void ProcessSocketsOnTimerExpiry(void);
extern void RequestPollTimer(void);


/****************** httpresp.c ***************/
extern void ConvertTimeStampToHttpDate(HTTP_TIME_STAMP time_stamp,
                                       UBYTE *p_HttpDate);

extern HTTP_CONNECTION *GetHttpConnectionByClientId(HTTPFNCLBK client_id);

extern void HttpRequestRetry(MEMORY_TAG *req_tag);


#endif /* HTTPCINT_H_INCLUDED */

