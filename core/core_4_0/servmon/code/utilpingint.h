/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  Core
*  File Name           :  utilpingint.h
*  Author              :  Madhusudhan D N
*
*  Description         : this file has definitions which are used internally for ping
*                      :
*                      :
*
******************************************************************************/
#ifndef _UTILPINGINT_H_
#define _UTILPINGINT_H_

#define ICMP_ECHO (8)
#define ICMP_ECHOREPLY (0)
#define ICMP_PORT (0)

#define ICMP_MIN (8)              /* Minimum 8 byte icmp packet (just header) */
#define IP_HDR_MIN (20)           /* Minimum length of IP header */

#define DEF_PACKET_SIZE (32)
#define MAX_PACKET_SIZE (256)



/* ICMP header */


struct icmphdr
{
    UBYTE i_type;     /* icmp_type */
    UBYTE i_code;     /* type sub code*/
    USHORT i_cksum;   /* checksum */
    USHORT i_id;      /* message identifier */
    USHORT i_seq;     /* sequence-number */

    /* This is not the std header, but we reserve space for time */
    ULONG timestamp;
};

#define ICMP_PKTSIZE (sizeof(struct icmphdr) + MAX_PACKET_SIZE)

/*CQ 997762 - Ping support using Asynchronous DNS */
typedef struct util_ping_entry
{
     char remote_hostname[MAX_HOSTNAME_LEN]; /* array to hold the hostname */
     LONG socketentry;                       /* socket descriptor used for this request */
     ULONG timerid;                          /* timer-id associated with this request */
     BOOLEAN in_use;                         /* to check whether this entry is being used or not */
     USHORT curr_seq_no;                     /* holds the current sequence number of the request */
     PINGFNCLBK UserCBFunc;                  /* holds the callback function associated with this request */
     ULONG ICMPdatalength;                   /* holds the length id ICMP data to be sent */
     USHORT max_retries;                     /* holds the number of retries to be done */
     USHORT retries_done;                    /* holds the number of retries done so far */
     ULONG ping_handle;                      /* holds the client-handle associated with this request */
     ULONG timeout;                          /* holds the timeout associated with this request */
     struct sockaddr_in addr;                /* holds the destination server address */
     ULONG async_dns_handle;                 /* cq 997762 holds the dns handle returned by gethostbyname async */         
     ASYNC_DNS_STATUS dns_response_status;   /* cq 997762 holds the return status of hostname resolution */
     NW_DEV_TYPE network_device_type;        /* holds the interface type(either wifi, ethernet etc) which will be used to ping*/
}UTIL_PING_ENTRY;

#ifdef ENABLE_PING_UTIL
void InitPing(void);
void ActionStartPing(UTIL_PL_PING_REQUEST *req_payload);
void ActionHandlePingResponse(UTIL_PL_PING_RESPONSE* payload);
void ActionHandlePingTimeout(UTIL_PING_TIMEOUT_RESPONSE* payload);
void ActionContinuePing(PING_ASYNC_DNS_HANDLE *req_payload);
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
STATUS ActionHandlePingCloseSockets(void);

STATUS UtilStartPing(ULONG handle,PING_ERROR_CODE *err_code);
STATUS UtilPingSendPacket(ULONG handle,PING_ERROR_CODE *err_code);
#endif /*ENABLE_PING_UTIL */

#endif

