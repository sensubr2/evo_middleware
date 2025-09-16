/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  UtilTask
*  File Name           :  utilevent.h
*  Author              :  Madhusudhan D N
*  Originated          :
*
*  Description         :  Header file for all the events and payload for utility
*                         task
*
******************************************************************************/
#ifndef UTILPING_HEADER
#define UTILPING_HEADER

#define UTIL_EV_INT_BASE                (0x00240000UL)

#define UTIL_EV_SYNC_RETURN             (UTIL_EV_INT_BASE)

#define UTIL_EV_START_PING              (UTIL_EV_INT_BASE + 1)
#define UTIL_EV_HANDLE_PING_RESPONSE    (UTIL_EV_INT_BASE + 2)
#define UTIL_EV_HANDLE_PING_TIMEOUT     (UTIL_EV_INT_BASE + 3)
#define UTIL_EV_RESOLVE_SRV_REQUEST     (UTIL_EV_INT_BASE + 4)

#define UTIL_EV_RESOLVE_DNS_REQUEST     (UTIL_EV_INT_BASE + 5)

#define UTIL_EV_POLL_ON_DNS_SOCKETS     (UTIL_EV_INT_BASE + 6)
#define UTIL_EV_ADD_TO_DNS_CACHE        (UTIL_EV_INT_BASE + 7)
#define UTIL_EV_FIND_IN_DNS_CACHE       (UTIL_EV_INT_BASE + 8)
#define UTIL_EV_SET_HOST_BY_NAME        (UTIL_EV_INT_BASE + 9)
#define UTIL_EV_UPDATE_TO_DNS_CACHE     (UTIL_EV_INT_BASE + 10)
#define UTIL_EV_CONTINUE_PING           (UTIL_EV_INT_BASE + 11)
#define UTIL_EV_DELETE_FROM_CACHE       (UTIL_EV_INT_BASE + 12)

/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
#define UTIL_EV_CLOSE_PING_SOCKETS      (UTIL_EV_INT_BASE + 13)
#define UTIL_EV_CLOSE_DNS_SOCKETS       (UTIL_EV_INT_BASE + 14)

/* Number of concurrent Ping requets possible
   should modify TMR_PING in rtc.h also if this is modified */
#define MAX_NO_PING_ENTRIES (4)

#define MAX_HOSTNAME_LEN (100)

#define TICKS_TO_MS (10)

typedef struct util_pl_ping_request
{
    MEMORY_TAG remote_host_tag;
    USHORT  timeout;
    USHORT max_retries;
    PINGFNCLBK ping_callback_fn;
    PING_HANDLE ping_handle;
}UTIL_PL_PING_REQUEST;

typedef struct util_pl_ping_response
{
    LONG socketentry;
}UTIL_PL_PING_RESPONSE;

typedef struct util_ping_timeout_response
{
   ULONG timerid;
}UTIL_PING_TIMEOUT_RESPONSE;

/*CQ 997762 - Ping support using Asynchronous DNS */
typedef struct util_ping_sync_return
{
    STATUS status;
}UTIL_PING_SYNC_RETURN;

typedef struct ping_async_dns_handle
{
    ULONG ping_dns_handle;
}PING_ASYNC_DNS_HANDLE;

#endif
