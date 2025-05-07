/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :
*  Task/Module Name     : Simple Network Time Protocol Internal Header
*  File Name            : sntpcint.h
*  Author               : Arjun Kumar B.
*  Originated           : 25 January 2008
*
*  Description          : SNTPClient internal Header.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   felixj  $$Date:   Jan 21 2008 15:12:10  $
*
******************************************************************************/
#ifndef _SNTPC_INT_H /* _SNTPC_INT_H */
#define _SNTPC_INT_H
/*CQ1473876*/
#ifdef ENABLE_FAST_DEBUG_TRACES
#include "fdtlog.h"
#endif /* ENABLE_FAST_DEBUG_TRACES */

#define KEY_MD_DEFINED (0)

#define MAX_NUMBER_CUNCURRENT_SNTP_REQUESTS (10)

#define SECONDS_SINCE_1900_TO_1970 (0x83AA7E80)

#define NUM_OF_ALARM_TICKS_PER_500MS (25)

#define SNTP_PORT 123
#define SNTP_MAX_PORT_LEN 6
/* Max value of port is 65535 and one additional space for NUL character */


#ifdef ENABLE_LP64_SUPPORT
typedef struct sntp_v4_header_rfc_1305
{
    UBYTE  li_vn_mode;             /* 0 - 1 -> LI - Leap Indicator - 2 bits */
                                   /* 2 - 4 -> VN - SNTP Version Number */
                                   /* 4 - 7 -> Client Operation Mode */
    UBYTE stratum;                 /* Stratum Level of Clock */
    UBYTE poll_interval;           /* Maximum time Interval between two successive messages */
    UBYTE precision;               /* Local Clock precision */
    uint32_t root_delay;              /* Round Trip Delay */
    uint32_t root_dispersion;         /* Error relative to primary reference */
    uint32_t reference_id;            /* Reference Source */
    uint32_t reference_timestamp_0;   /* LSW of reference timestamp */
    uint32_t reference_timestamp_1;   /* MSW of reference timestamp */
    uint32_t originate_timestamp_0;   /* LSW of originate timestamp */
    uint32_t originate_timestamp_1;   /* MSW of originate timestamp */
    uint32_t receive_timestamp_0;     /* LSW of receive timestamp */
    uint32_t receive_timestamp_1;     /* LSW of receive timestamp */
    uint32_t transmit_timestamp_0;    /* LSW of receive timestamp */
    uint32_t transmit_timestamp_1;    /* LSW of receive timestamp */

#if KEY_MD_DEFINED                 /* CAREFUL !!! Enabling this makes the server irresponsive */
    uint32_t key_id;                  /* Optional */
    uint32_t msg_id_0;                /* Optional */
    uint32_t msg_id_1;                /* Optional */
    uint32_t msg_id_2;                /* Optional */
    uint32_t msg_id_3;                /* Optional */
#endif
}SNTP_V4_HEADER_RFC_2030;

#else
typedef struct sntp_v4_header_rfc_1305
{
    UBYTE  li_vn_mode;             /* 0 - 1 -> LI - Leap Indicator - 2 bits */
                                   /* 2 - 4 -> VN - SNTP Version Number */
                                   /* 4 - 7 -> Client Operation Mode */
    UBYTE stratum;                 /* Stratum Level of Clock */
    UBYTE poll_interval;           /* Maximum time Interval between two successive messages */
    UBYTE precision;               /* Local Clock precision */
    ULONG root_delay;              /* Round Trip Delay */
    ULONG root_dispersion;         /* Error relative to primary reference */
    ULONG reference_id;            /* Reference Source */
    ULONG reference_timestamp_0;   /* LSW of reference timestamp */
    ULONG reference_timestamp_1;   /* MSW of reference timestamp */
    ULONG originate_timestamp_0;   /* LSW of originate timestamp */
    ULONG originate_timestamp_1;   /* MSW of originate timestamp */
    ULONG receive_timestamp_0;     /* LSW of receive timestamp */
    ULONG receive_timestamp_1;     /* LSW of receive timestamp */
    ULONG transmit_timestamp_0;    /* LSW of receive timestamp */
    ULONG transmit_timestamp_1;    /* LSW of receive timestamp */

#if KEY_MD_DEFINED                 /* CAREFUL !!! Enabling this makes the server irresponsive */
    ULONG key_id;                  /* Optional */
    ULONG msg_id_0;                /* Optional */
    ULONG msg_id_1;                /* Optional */
    ULONG msg_id_2;                /* Optional */
    ULONG msg_id_3;                /* Optional */
#endif
}SNTP_V4_HEADER_RFC_2030;
#endif /* ENABLE_LP64_SUPPORT */

typedef enum server_status
{
    SNTPC_ACTIVE,
    SNTPC_TIME_OUT
}SERVER_STATUS;

typedef struct _pl_sntpc_start
{
    SNTPC_CONFIG sntpc_config;
    SNTPC_TIME_LISTENER_CB listener_cb;
}SNTPC_PL_START;

typedef struct _sntpc_global_data
{
#ifdef ENABLE_LP64_SUPPORT
    int32_t sntpc_data_fd;
    int32_t server_in_use; /* Index of the currently used TimeServer */
#else
    LONG sntpc_data_fd;
    LONG server_in_use; /* Index of the currently used TimeServer */
#endif /* ENABLE_LP64_SUPPORT */
    SNTPC_CONFIG sntpc_config;
    SNTPC_TIME_LISTENER_CB listener_cb;
    void *time_update_sem;
    void *poll_alarm_tag;
    void *time_update_alarm;
    struct tm current_time;
    SERVER_STATUS status[MAX_NUM_UNICAST_SNTP_SERVERS];
}SNTPC_GLOBAL_DATA;

typedef enum _sntpc_event
{
    SNTPC_EV_START = 0,
    SNTPC_EV_GET_TIME,
    SNTPC_EV_ALARM_EXPIRED,
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
    SNTPC_EV_CLOSE_SOCKETS,
/* ULive01937724*/
    SNTPC_EV_DATA_ARRIVED,
    SNTPC_EV_STOP,
    SNTPC_EV_CLOSE_SOCKETS_RESPONSE
}SNTPC_EVENT;



typedef struct _sntpc_pl_get_time
{
    GENERIC_SNTP_SERVER_DETAILS server_details;
    SNTPC_TIME_LISTENER_CB callback;
    SNTP_SERVER_OP_MODE mode;
}SNTPC_PL_GET_TIME;

typedef struct _sntpc_pl_timeout
{
    void *session_id;
}SNTPC_PL_TIMEOUT;


typedef enum _sntpc_session_state
{
    SNTPC_SESSION_STATE_REQUEST_SENT = 0,
    SNTPC_SESSION_STATE_RESPONSE_RECEIVED,
    SNTPC_SESSION_STATE_TIMEDOUT,
    SNTPC_SESSION_STATE_RETRYING,
    SNTPC_SESSION_STATE_ERROR
}SNTPC_SESSION_STATE;

/* ULive01937724*/
typedef union _sntpc_msg_pld
{
    SNTPC_PL_GET_TIME get_time_pl;
    SNTPC_PL_START start_pl;
    void *alarm_tag;

}SNTPC_MSG_PLD;


#ifdef ENABLE_IPV6_SUPPORT
typedef struct _sntp_resolved_address
{
	USHORT type;
	union
	{
		struct sal_in6_addr v6_addr;
		struct sal_in_addr v4_addr;
	}addr;
}SNTP_RESOLVED_ADDRESS;
#endif

typedef struct _sntpc_session_data
{
    GENERIC_SNTP_SERVER_DETAILS server_details;
    SNTPC_TIME_LISTENER_CB callback;
    void *alarm_id;
    SNTPC_SESSION_STATE state;
    BOOLEAN in_use;
	#ifdef ENABLE_IPV6_SUPPORT
	SNTP_RESOLVED_ADDRESS resolved_addr;
	#endif
} SNTPC_SESSION_DATA;

LONG SelectBestSntpServer(GENERIC_SNTP_SERVER_DETAILS *server_details,
                                  UBYTE num_of_servers,
                                  SNTP_SERVER_SELECTION_ALGORITHM ssa);

SNTPC_STATUS IntSntpTimeCallback(ULONG event, struct tm *curr_time, SNTPC_STATUS status);

SNTPC_STATUS ProcessSNTPCEvGetTime(SNTPC_MSG_PLD *msg);

SNTPC_STATUS ProcessSNTPCEvStart(SNTPC_PL_START *sntpc_config);

SNTPC_STATUS ProcessSNTPCEvStop(void);

SNTPC_STATUS ProcessSNTPCEvAlarmExpired(void *tag);

void AlarmCallback(void *alarm_id);

SNTPC_SESSION_DATA *GetSessionFromServerIp(BYTE *server_ip);

SNTPC_SESSION_DATA *GrabSNTPSession(void);

#ifdef ENABLE_LP64_SUPPORT
SNTPC_STATUS ProcessSntpcResponse(int32_t data_fd);
#else
SNTPC_STATUS ProcessSntpcResponse(LONG  data_fd);
#endif /* ENABLE_LP64_SUPPORT */

void ProcessSntpcError(void);

SNTPC_STATUS ExtractTimeFromSntpPacket(SNTP_V4_HEADER_RFC_2030 *packet,
                                              struct tm *t);

SNTPC_STATUS CreateSntpPacket(SNTPC_SESSION_DATA *payload,
                                     SNTP_V4_HEADER_RFC_2030 *packet);

void FreeSntpcSession(SNTPC_SESSION_DATA *session_handle);

void SntpClientTask(void *payload);

void IntSntpAlarmCallback(void *tag);

void UpdateInternalSntpTime(struct tm *curr_time);

void GetInternalSntpTime(struct tm *curr_time);

SNTPC_SESSION_DATA *GetSessionFromAlarmId(void *alarm_id);

#ifdef ENABLE_LP64_SUPPORT
uint32_t ConvertPollIntervalToAlarmTicks(SNTP_SERVER_POLL_INTERVAL interval_in_sec);
#else
ULONG ConvertPollIntervalToAlarmTicks(SNTP_SERVER_POLL_INTERVAL interval_in_sec);
#endif /* ENABLE_LP64_SUPPORT */

extern SNTPC_GLOBAL_DATA sntpc_data;

#endif /* _SNTPC_INT_H */


