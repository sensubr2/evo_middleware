/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */

/**************************/
/*        Include         */
/**************************/

#include <unistd.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <poll.h>
#include <nds/xstd.h>

#include <systemutil_tbx.h>
#include <systemutil_tbx_net.h>
#include <systemtime.h>

#include <ncm.h>
#include <ncm_log.h>
#include <ncm_server_util.h>
#include <ncm_server_scheduler.h>
#include <ncm_server_main.h>    /* For the scheduler. */

#include <ncm_server_ntp.h>

/* Memman stuff */
#include <ncm_server_memory.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/

#define NTP_PORT                (123U)          /*<! @brief  the NTP port */

#define SEC_1900_TO_1970        (2208988800UL)  /*<! @brief  nb of seconds from jan 1970 to jan 1900 */

#define NTP_CLOCK_PRECISION     -9              /*<! @brief  clock precision is 1000Hz (1ms), rounded to 2^-9 (1.95ms) */

/* leap second indicator */
#define NTP_LEAP_NOWARN     (0x00000000U)   /*<! @brief  normal, no leap second warning */
#define NTP_LEAP_ADDSEC     (0x00000001U)   /*<! @brief  last minute of day has 61 seconds */
#define NTP_LEAP_DELSEC     (0x00000002U)   /*<! @brief  last minute of day has 59 seconds */
#define NTP_LEAP_NOTSYNC    (0x00000003U)   /*<! @brief  clock is not synchronized */

/*
 * Values for peer mode and packet mode. Only the modes through
 * MODE_BROADCAST and MODE_BCLIENT appear in the transition
 * function. MODE_CONTROL and MODE_PRIVATE can appear in packets,
 * but those never survive to the transition function.
 */
#define NTP_MODE_UNSPEC     (0U)    /*<! @brief  unspecified (old version) */
#define NTP_MODE_ACTIVE     (1U)    /*<! @brief  symmetric active mode */
#define NTP_MODE_PASSIVE    (2U)    /*<! @brief  symmetric passive mode */
#define NTP_MODE_CLIENT     (3U)    /*<! @brief  client mode */
#define NTP_MODE_SERVER     (4U)    /*<! @brief  server mode */
#define NTP_MODE_BROADCAST  (5U)    /*<! @brief  broadcast mode */
/*
 * These can appear in packets
 */
#define MODE_CONTROL        (6U)    /*<! @brief  control mode */
#define MODE_PRIVATE        (7U)    /*<! @brief  private mode */
/*
 * This is a madeup mode for broadcast client.
 */
#define MODE_BCLIENT        (6U)   /*<! @brief  broadcast client mode */


/*! @brief  NTP timestamp definition */
/*
 * If the most significant bit (MSB) on the seconds field is set we use
 * a different time base. The following text is a quote from RFC-2030 (SNTP v4):
 *
 * If bit 0 is set, the UTC time is in the range 1968-2036 and UTC time
 * is reckoned from 0h 0m 0s UTC on 1 January 1900. If bit 0 is not set,
 * the time is in the range 2036-2104 and UTC time is reckoned from
 * 6h 28m 16s UTC on 7 February 2036.
 */
typedef struct _NTP_TimeStamp {
    uint32_t sec;       /*<! @brief  number of seconds */
    uint32_t frac;      /*<! @brief  fractions */
} NTP_TimeStamp_t;

/* bytes order conversion */
#define NTP_TimeStamp_hton(h, n)  do { (n)->sec = htonl((h)->sec); \
                                 (n)->frac = htonl((h)->frac); } while (0)
#define NTP_TimeStamp_ntoh(n, h)  do { (h)->sec = ntohl((n)->sec); \
                                 (h)->frac = ntohl((n)->frac); } while (0)

#define TS_TO_U64(ts, u64)  do { u64 = u32_to_xuint64_t(ts->sec, ts->frac); } while(0)
#define U64_TO_TS(u64, ts)  do { ts->sec = xuint64_t_high(&u64); ts->frac = xuint64_t_low(&u64); } while(0)
#define TS_TO_I64(ts, i64)  do { i64 = i32_to_xint64_t((int32_t )ts->sec, ts->frac); } while(0)
#define I64_TO_TS(i64, ts)  do { ts->sec = (uint32_t)xint64_t_high(&i64); ts->frac = xint64_t_low(&i64); } while(0)
#define U64_TO_I64(u64, i64) do { i64 = i32_to_xint64_t( (int32_t)xuint64_t_high(&u64), xuint64_t_low(&u64) ); } while(0)
#define I64_TO_U64(i64, u64) do { u64 = u32_to_xuint64_t( (uint32_t)xint64_t_high(&i64), xint64_t_low(&i64) ); } while(0)


#define NTP_PKT_LEAP(pkt)       ((uint32_t)((((pkt)->li_vn_mode)>>6U) & 0x03U))
#define NTP_PKT_VERSION(pkt)    ((uint32_t)((((pkt)->li_vn_mode)>>3U) & 0x07U))
#define NTP_PKT_MODE(pkt)       ((uint32_t)((((pkt)->li_vn_mode) & 0x07U)))

#define NTP_PKT_LEN         (12U * sizeof(uint32_t))    /*<! @brief  standard NTP packet length */
#define NTP_PKT_MD5_LEN     (NTP_PKT_LEN + 12U)         /*<! @brief  NTP packet length with MD5 digest */



/***************************************************************************
 *          Enums
 ***************************************************************************/

typedef enum _NTP_SyncStatus {
    NTP_SYNC_STATUS_UNDEF = 0,   /*!< @brief  Undefined. */
    NTP_SYNC_STATUS_SUCCESS,     /*!< @brief  Last synchronization succeeded. */
    NTP_SYNC_STATUS_FAILURE,     /*!< @brief  Last synchronization failed. */
    NTP_SYNC_STATUS_LASTVALUE    /*!< @brief  Last value. */
} NTP_SyncStatus_t;


/*! @brief  NTP synchronization client state. */
typedef enum _NTP_SyncState {
    NTP_SYNC_STATE_UNDEF = 0,   /*!< @brief  Undefined. */
    NTP_SYNC_STATE_REQ_SENT,    /*!< @brief  Request has been sent. Waiting for server response. */
    NTP_SYNC_STATE_RESP_REC,    /*!< @brief  Response has been sent and is currently processed. */
    NTP_SYNC_STATE_TIMEOUT,     /*!< @brief  No server answer received. Will retry in a few time. */
    NTP_SYNC_STATE_SUCCESS,     /*!< @brief  Last synchronization succeeded. Will retry after a period. */
    NTP_SYNC_STATE_LASTVALUE    /*!< @brief  Last value. */
} NTP_SyncState_t;


#ifndef DIAG_RELEASE
/*! @brief  NTP synchronization client state strings. */
static char *s_ncm_sync_state_str_list[] =
{
    "NTP_SYNC_STATE_UNDEF",
    "NTP_SYNC_STATE_REQ_SENT",
    "NTP_SYNC_STATE_RESP_REC",
    "NTP_SYNC_STATE_TIMEOUT",
    "NTP_SYNC_STATE_SUCCESS"
};
#endif  /* !DIAG_RELEASE */


/***************************************************************************
 *          Structures
 ***************************************************************************/

/*! @brief  NTP packet definition. Timestamps must be in network byte order. */
typedef /*__packed */struct _NTP_Packet {
    uint8_t         li_vn_mode;         /*<! @brief  peer leap indicator */
    uint8_t         stratum;            /*<! @brief  peer stratum */
    uint8_t         poll;               /*<! @brief  peer poll interval */
    uint8_t         precision;          /*<! @brief  peer clock precision */
    uint32_t        rootdelay;          /*<! @brief  roundtrip delay to primary source */
    uint32_t        rootdisp;           /*<! @brief  dispersion to primary source*/
    uint32_t        refid;              /*<! @brief  reference id */
    NTP_TimeStamp_t reftime;            /*<! @brief  last update time */
    NTP_TimeStamp_t originate;          /*<! @brief  originate time stamp */
    NTP_TimeStamp_t receive;            /*<! @brief  receive time stamp */
    NTP_TimeStamp_t transmit;           /*<! @brief  transmit time stamp */
    uint32_t        authenticator[3];   /*<! @brief  MD5 digest */
} NTP_Packet_t;


/*! @brief  NTP server definition */
typedef struct _NTP_Server {
    NCM_URL_t               url;        /*<! @brief  server URL */
    struct sockaddr_storage addr;       /*<! @brief  server address */
    bool                    is_auth;    /*<! @brief  whether the server must be authenticated */
    uint32_t                auth_key;   /*<! @brief  authentication key nb */
    uint32_t                nb_fails;   /*<! @brief  number of failures on this server */
} NTP_Server_t;


/*! @brief  NTP system configuration */
typedef struct _NTP_SysConf {
    uint32_t        version;    /*<! @brief  NTP protocol version */
    uint32_t        stratum;    /*<! @brief  current stratum */
    uint32_t        leap;       /*<! @brief  leap indicator */
    NTP_TimeStamp_t reftime;    /*<! @brief  last clock update time */
    int32_t         precision;  /*<! @brief  clock precision */
} NTP_SysConf_t;


/*! @brief  NTP synchronization client configuration */
typedef struct _NTP_SyncConf {
    bool        is_enabled;     /*<! @brief  whether the synchronization client mode is activated */
    bool        is_autodetect;  /*<! @brief  whether the server auto-detection is activated */
    uint32_t    timeout_ms;     /*<! @brief  timeout in ms for server response */
    uint32_t    retry_ms;       /*<! @brief  time in ms to wait before retry */
    uint32_t    retry_nb;       /*<! @brief  number of retries in case of error */
    uint32_t    period_s;       /*<! @brief  synchronization period in sec */
    uint32_t    max_offset_ms;  /*<! @brief  maximum acceptable offset in ms */

#define NTP_SYNC_MAX_SERVERS    (3U)
    uint32_t        curr_server_idx;                 /*<! @brief  index of current active server in the pool */
    uint32_t        nb_servers;                     /*<! @brief  number of servers in the pool */
    NTP_Server_t    server[NTP_SYNC_MAX_SERVERS];   /*<! @brief  servers pool */

    NTP_SyncState_t     state;      /*<! @brief  current state of the synchronization */
    NTP_SyncStatus_t    status;     /*<! @brief  current status of the synchronization */

    ncm_server_scheduler_alarm_id   alarm_id;   /*<! @brief  scheduler alarm id for the synch callback */
    int         sock;           /*<! @brief  socket used for synchronization */
} NTP_SyncConf_t;


/*! @brief  NTP server configuration */
typedef struct _NTP_ServerConf {
    bool        is_enabled;     /*<! @brief  whether the server mode is activated */
    uint32_t    auth_policy;    /*<! @brief  policy to apply for authenticated packets */
    int    sock;    /*<! @brief  socket used for NTP requests */
} NTP_ServerConf_t;




/***************************************************************************
 *          Global variables
 ***************************************************************************/


/*! @brief  NTP system current configuration */
static NTP_SysConf_t gNTPSysConf;


/*! @brief  NTP synch current configuration */
static NTP_SyncConf_t gNTPSyncConf = {  false,
                                        false,
                                        0U,
                                        0U,
                                        0U,
                                        0U,
                                        0U,
                                        0U,
                                        0U,
                                        { { "", { 0 }, false,  0U, 0U }, { "", { 0 }, false,  0U, 0U }, { "", { 0 }, false,  0U, 0U } },
                                        NTP_SYNC_STATE_UNDEF,
                                        NTP_SYNC_STATUS_UNDEF,
                                        NCM_SERVER_SCHEDULER_INVALID_ALARM_ID,
                                        -1 };


/*! @brief  NTP server current configuration */
static NTP_ServerConf_t gNTPServerConf = {false, 0U, -1};


#if 0   /* Reactivate this code when moving to WP405-2. */
static NCM_SESSION_Event_t sNTPLServerLinkupEvent = {
        .events = NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET,
        .ncm_event_u = { .interface = "" } };

static NCM_SESSION_Event_t sNTPLServerLinkdownEvent = {
        .events =  NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET,
        .ncm_event_u = { .interface = "" } };

#else
static NCM_SESSION_Event_t sNTPLServerLinkupEvent = {
        .events = NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET
    };
static NCM_SESSION_Event_t sNTPLServerLinkdownEvent = {
        .events =  NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET,
    };
#endif



/***************************************************************************
 *          Private functions prototypes
 ***************************************************************************/

static void ncm_server_ntp_sync_packet_received_cb(ncm_scheduler_handle_t *sched_hdl, void *user_ctx, int fd);

static void ncm_server_ntp_server_packet_received_cb(ncm_scheduler_handle_t *sched_hdl, void *user_ctx, int fd);


/***************************************************************************
 *          Private functions - NTP tools
 ***************************************************************************/

#ifndef DIAG_RELEASE
/*! @brief  For debug purpose */
static char *ncm_ntp_print_date(SYSTEMTIME_TIMEDATE date)
{
    static char buffer[SYSTEMTIME_MIN_STRING_BUFFER_SIZE];
    int32_t size = SYSTEMTIME_MIN_STRING_BUFFER_SIZE;

//    (void)SYSTEMTIME_DebugString(date, buffer, &size);
    return buffer;
}

static char *ncm_ntp_print_ts(const NTP_TimeStamp_t *ts)
{
    static char buffer_ts[17+1];
    (void)snprintf(buffer_ts, sizeof(buffer_ts), "%.8x:%.8x", ts->sec, ts->frac);
    return buffer_ts;
}
#endif  /* !DIAG_RELEASE */


/*! @brief Wait given time */
static void ncm_ntp_wait(uint32_t sec, uint32_t ms)
{
    struct timeval period;
    period.tv_sec = sec;
    period.tv_usec = (ms * 1000U);
    (void)select(0, NULL, NULL, NULL, &period);
}


/*! @brief Convert fractions into a timevalue in milliseconds */
static uint32_t ncm_ntp_frac_to_ms(uint32_t frac)
{
    xuint64_t mult, tmp;
    mult = u32_to_xuint64_t(0U, 1000U);
    tmp = u32_to_xuint64_t(0U, frac);
    tmp = xuint64_t_mult(&tmp, &mult);      /* ms to sec */
    return xuint64_t_high(&tmp);            /* 2^32 div */
}


/*! @brief Convert a timevalue in milliseconds into fractions */
static uint32_t ncm_ntp_ms_to_frac(uint32_t ms)
{
    xuint64_t divr, tmp;
    divr = u32_to_xuint64_t(0U, 1000U);
    tmp = u32_to_xuint64_t(ms, 0U);
    tmp = xuint64_t_div(&tmp, &divr);
    return xuint64_t_low(&tmp);
}


/*! @brief Get the absolute value of an offset timestamp */
#define NTP_OFFSET_IS_NEGATIVE(ofs)  ((ofs->sec|0x80000000) ? true : false)
static void ncm_ntp_offset_get_abs(const NTP_TimeStamp_t *ofs, NTP_TimeStamp_t *abs_ofs)
{
    xint64_t tmp;
    if (NTP_OFFSET_IS_NEGATIVE(ofs))
    {
        tmp = i32_to_xint64_t((int32_t)ofs->sec, ofs->frac);
        tmp = xint64_t_sub(&i64zero, &tmp);
        abs_ofs->sec = (uint32_t)xint64_t_high(&tmp);
        abs_ofs->frac = xint64_t_low(&tmp);
    }
    else
    {
        abs_ofs->sec = ofs->sec;
        abs_ofs->frac = ofs->frac;
    }
}


/*! @brief Read the clock in a timestamp format (host bytes order) */
static SYSTEM_STATUS ncm_ntp_get_clock_timestamp(NTP_TimeStamp_t *ts)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMTIME_TIMEDATE currtime_s = 0U;
    uint32_t currtime_ms = 0U;

    NCM_LOG_FN_ENTRY("ncm_ntp_get_clock_timestamp");

    l_status = SYSTEMTIME_GetTimeMillis(&currtime_s, &currtime_ms);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get system time: %#x.", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }
    ts->sec = currtime_s + SEC_1900_TO_1970;
    ts->frac = ncm_ntp_ms_to_frac(currtime_ms);

    /* debug */
    NCM_LOG_INFO(("ncm_ntp_get_clock_timestamp: %s", ncm_ntp_print_date(currtime_s)));
Error:
    return l_status;
}


/*! @brief Set the clock with the given offset (host bytes order) */
static SYSTEM_STATUS ncm_ntp_set_clock_offset(const NTP_TimeStamp_t *offset)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMTIME_TIMEDATE currtime_s = 0U;
    SYSTEMTIME_CLOCK_CALENDAR utc_time;

    NCM_LOG_FN_ENTRY("ncm_ntp_set_clock_offset");
    NCM_LOG_INFO(("Add time offset to clock: %s", ncm_ntp_print_ts(offset)));


    l_status = SYSTEMTIME_GetTime(&currtime_s);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("SYSTEMTIME_GetTime failed: %#x", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    NCM_LOG_INFO(("old time: %s", ncm_ntp_print_date(currtime_s)));

    l_status = SYSTEMTIME_AddSeconds(&currtime_s, (int32_t)offset->sec);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("SYSTEMTIME_AddSeconds failed: %#x", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    NCM_LOG_INFO(("new time: %s", ncm_ntp_print_date(currtime_s)));

    /* Apply the new time to the clock. */

    /* As we cannot set the ms, we wait for the next second before setting the new date. */
    if (NTP_OFFSET_IS_NEGATIVE(offset)) {
        NTP_TimeStamp_t abs_offset;
        ncm_ntp_offset_get_abs(offset, &abs_offset);
        ncm_ntp_wait(0U, ncm_ntp_frac_to_ms(abs_offset.frac));
        currtime_s += 1U;
    }
    else {
        ncm_ntp_wait(0U, (1000U - ncm_ntp_frac_to_ms(offset->frac)));
        currtime_s += 1U;
    }

    l_status = SYSTEMTIME_ConvertTimeDateToClockCalendar(currtime_s, &utc_time);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("SYSTEMTIME_ConvertTimeDateToClockCalendar failed: %#x", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

#if 0
    l_status = SYSTEMTIME_SetTime(&utc_time, SYSTEMTIME_INVALID_LOCAL_OFFSET);
#endif
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("SYSTEMTIME_SetTime failed: %#x", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(0U);
    return SYSTEMUTIL_STATUS_OK;
}


/*! @brief Refresh the NTP system leap indicator */
static void ncm_ntp_sys_refresh_leap(uint32_t leap)
{
    gNTPSysConf.leap = leap;
}


/*! @brief Refresh the NTP system reference time */
static void ncm_ntp_sys_refresh_reftime(const NTP_TimeStamp_t *reftime)
{
    gNTPSysConf.reftime.sec = reftime->sec;
    gNTPSysConf.reftime.frac = reftime->frac;
}


/*! @brief Fill the NTP packet with the system infos */
static void ncm_ntp_packet_fill_sys(NTP_Packet_t *pkt, uint32_t mode)
{
    pkt->li_vn_mode = (uint8_t)(((gNTPSysConf.leap & 0x00000003U) <<6U)
                              | ((gNTPSysConf.version & 0x00000007U) <<3U)
                              | (mode & 0x00000007U));
    pkt->stratum = (uint8_t)gNTPSysConf.stratum;
    pkt->poll = 0U;
    pkt->precision = ((uint8_t)gNTPSysConf.precision & 0xFFU);
    pkt->rootdisp = htonl(0U);
    pkt->rootdelay = htonl(0U);
    pkt->refid = htonl(0U);
    NTP_TimeStamp_hton(&gNTPSysConf.reftime, &pkt->reftime);

    /*NTP_TimeStamp_hton(0U, pkt->originate);
    NTP_TimeStamp_hton(0U, pkt->receive);*/

    /*xpkt.li_vn_mode = PKT_LI_VN_MODE(LEAP_NOTINSYNC,
                     sys_version, MODE_CLIENT);
    xpkt.stratum = STRATUM_TO_PKT(STRATUM_UNSPEC);
    xpkt.ppoll = NTP_MINPOLL;
    xpkt.precision = NTPDATE_PRECISION;
    xpkt.rootdelay = htonl(NTPDATE_DISTANCE);
    xpkt.rootdisp = htonl(NTPDATE_DISP);
    xpkt.refid = htonl(NTPDATE_REFID);*/
}


/*! @brief Create a NTP packet filled with system infos and mode */
static NTP_Packet_t *ncm_ntp_packet_create(uint32_t mode)
{
    NTP_TimeStamp_t curr_time;
    NTP_Packet_t *pkt = NCM_SERVER_ALLOC(sizeof(NTP_Packet_t));

    NCM_LOG_DECLARE_FUNCTION("ncm_ntp_packet_create");

    if (NULL == pkt) {
        goto Error;
    }

#ifdef NCM_DEBUG_MEMORY
    NCM_LOG_INFO(("Allocated NTP packet (sizeof(NTP_Packet_t)=%u) at address %#x.",
            sizeof(NTP_Packet_t), pkt));
#endif

    memset(pkt, 0, sizeof(NTP_Packet_t));

    /* fill NTP packet fields */
    ncm_ntp_packet_fill_sys(pkt, mode);

    /* get the current time and fill transmit timestamp */
    (void)ncm_ntp_get_clock_timestamp(&curr_time);
    NTP_TimeStamp_hton(&curr_time, &pkt->transmit);

Error:
    return pkt;
}


static void ncm_ntp_packet_free(NTP_Packet_t **pkt)
{
    NCM_LOG_DECLARE_FUNCTION("ncm_ntp_packet_free");
    NCM_COMMON_ASSERT( NULL != pkt );

    if (NULL != *pkt)
    {
#ifdef NCM_DEBUG_MEMORY
        NCM_LOG_INFO(("Freeing NTP packet at address %#x.", *pkt));
#endif

        NCM_SERVER_FREE(*pkt);
        *pkt = NULL;
    }
}


/*! @brief Compute the roundtrip and the offset using the given timestamps */
static void ncm_ntp_compute_roundtrip_offset(NTP_TimeStamp_t *roundtrip, NTP_TimeStamp_t *offset,
                                    const NTP_TimeStamp_t *curr_time, const NTP_TimeStamp_t *originate,
                                    const NTP_TimeStamp_t *receive, const NTP_TimeStamp_t *transmit)
{
    xuint64_t curr, org, rec, xmt, rt;
    xint64_t s_curr, s_org, s_rec, s_xmt, s_ofs;
    xuint64_t divr = u32_to_xuint64_t(0U, 2U);
#ifndef DIAG_RELEASE
    char buf[256];
    char buf2[256];
#endif  /* !DIAG_RELEASE */

    NCM_LOG_FN_ENTRY("ncm_ntp_compute_roundtrip_offset");

    TS_TO_U64(curr_time, curr);
    TS_TO_U64(originate, org);
    TS_TO_U64(receive, rec);
    TS_TO_U64(transmit, xmt);

    /*
     * roundtrip = (curr - org) - (xmt - rec)
     */
    rt = xuint64_t_sub(&curr, &org);
    rt = xuint64_t_sub(&rt, &xmt);
    rt = xuint64_t_add(&rt, &rec);
    U64_TO_TS(rt, roundtrip);

#ifndef DIAG_RELEASE
    sprintf(buf, "Computed round trip %s", ncm_ntp_print_ts(roundtrip));
    sprintf(buf2, " = (%s", ncm_ntp_print_ts(curr_time)); strcat(buf, buf2);
    sprintf(buf2, " - %s)", ncm_ntp_print_ts(originate)); strcat(buf, buf2);
    sprintf(buf2, " - (%s", ncm_ntp_print_ts(transmit)); strcat(buf, buf2);
    sprintf(buf2, " - %s)", ncm_ntp_print_ts(receive)); strcat(buf, buf2);
    NCM_LOG_INFO(("%s", buf));
#endif  /* !DIAG_RELEASE */

    /*
     * offset = ((rec - org) + (xmt - curr)) / 2
     */

    /* Start by dividing per 2, to avoid offset overflow. */
    curr = xuint64_t_div(&curr, &divr);
    org = xuint64_t_div(&org, &divr);
    rec = xuint64_t_div(&rec, &divr);
    xmt = xuint64_t_div(&xmt, &divr);
    U64_TO_I64(curr, s_curr);
    U64_TO_I64(org, s_org);
    U64_TO_I64(rec, s_rec);
    U64_TO_I64(xmt, s_xmt);

    s_ofs = xint64_t_sub(&s_rec, &s_org);
    s_ofs = xint64_t_add(&s_ofs, &s_xmt);
    s_ofs = xint64_t_sub(&s_ofs, &s_curr);

    I64_TO_TS(s_ofs, offset);

#ifndef DIAG_RELEASE
    sprintf(buf, "Computed time offset %s", ncm_ntp_print_ts(offset));
    sprintf(buf2, " = ((%s", ncm_ntp_print_ts(receive)); strcat(buf, buf2);
    sprintf(buf2, " - %s)", ncm_ntp_print_ts(originate)); strcat(buf, buf2);
    sprintf(buf2, " + (%s", ncm_ntp_print_ts(transmit)); strcat(buf, buf2);
    sprintf(buf2, " - %s))/2", ncm_ntp_print_ts(curr_time)); strcat(buf, buf2);
    NCM_LOG_INFO(("%s", buf));
#endif  /* !DIAG_RELEASE */
}


/***************************************************************************
 *          Private functions
 ***************************************************************************/

/*! @brief  Remove the socket listener, close the socket if needed and reinit it to -1. */
static SYSTEM_STATUS ncm_server_ntp_close_sock(int * sock)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int l_ret = 0;

    NCM_LOG_FN_ENTRY("ncm_server_ntp_close_sock");

    if (*sock != -1)
    {
        NCM_LOG_INFO(("Removing listener for socket %d.", *sock));

        /* Remove the queue from the scheduler. */
        l_status = ncm_server_main_scheduler_del_fd_to_monitor(*sock);
        if (!SYSTEM_STATUS_IS_OK(l_status)) {
            NCM_LOG_ERROR(("Failed to unregister listener for socket %d: %#x.", l_status));
            goto Error;
        }

        NCM_LOG_INFO(("Closing socket %d.", *sock));

        l_ret = close(*sock);
        if (l_ret < 0) {
            NCM_LOG_ERROR(("Failed to close socket %d: %d.",
                                *sock, l_ret));
            NCM_COMMON_PRINT_ERRNO();
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
        *sock = -1;
    }

Error:

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Create a socket and add a listener (if not NULL). */
static SYSTEM_STATUS ncm_server_ntp_socket(
        int * sock,
        ncm_scheduler_fd_to_monitor_cb sock_cb,
        void * userctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int l_sock = -1;

    NCM_LOG_FN_ENTRY("ncm_server_ntp_socket");

    /* init a socket */
    if ((l_sock = socket (AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        NCM_LOG_ERROR(("Cannot create ntp client socket"));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    NCM_LOG_INFO(("Created socket %d.", l_sock));

    /* set socket to reuse address */
    /*if (setsockopt(*sock, SOL_SOCKET, SO_REUSEADDR, (void*) &optval, sizeof(optval)) < 0) {
        NCM_LOG_ERROR(("setsockopt error"));
        goto Error;
    }*/

    if (NULL != sock_cb)
    {
        /* Add a listener on this socket. */
        l_status = ncm_server_main_scheduler_add_fd_to_monitor(
                l_sock,
                sock_cb,
                userctx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to register listener for socket %d: %#x."
                    " Closing the socket %d.",
                    l_sock, l_status, l_sock));

            /* Close the socket. */
            close(l_sock);
            l_sock = -1;

            goto Error;
        }

        NCM_LOG_INFO(("Added a listener for socket %d.", l_sock));
    }

Error:
    /* Return the socket. */
    *sock = l_sock;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Set the port number in the sockaddr_storage depending on the family. */
static void ncm_server_ntp_sockaddr_fill_port(
        struct sockaddr_storage   * sa,
        uint16_t                    port)
{
    switch(sa->ss_family)
    {
        case AF_INET:
        {
            struct sockaddr_in *sin =
                    (struct sockaddr_in *)(void *)sa;
            sin->sin_port = htons(port);
            break;
        }
        case AF_INET6:
        {
            struct sockaddr_in6 *sin6 =
                    (struct sockaddr_in6 *)(void *)sa;
            sin6->sin6_port = htons(port);
            break;
        }
        default:
        {
            break;
        }
    }
}


/*! @brief  Resolve the hostname to a single socket address. */
static SYSTEM_STATUS ncm_server_ntp_resolve(
        const NCM_URL_t             name,
        struct sockaddr_storage   * addr)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_nbAddrReturned = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_ntp_resolve");

    l_status = SYSTEMUTIL_TBX_NET_GetAddrInfo(
            (uint8_t *)name,
            AF_UNSPEC,
            addr,
            1U, &l_nbAddrReturned);
    if ((!SYSTEM_STATUS_IS_OK(l_status)
            && (SYSTEMUTIL_STATUS_NO_SPACE != l_status))
        ||(l_nbAddrReturned == 0U))
    {
        NCM_LOG_ERROR(("Failed to resolve name \"%s\": %#x.",
                name,
                l_status));

        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }
    else {
        l_status = NCM_STATUS_OK;
    }

    /* Set the NTP destination port. */
    ncm_server_ntp_sockaddr_fill_port(addr, NTP_PORT);

    NCM_LOG_INFO(("NTP server name \"%s\" has been resolved to address:", name));
    NCM_COMMON_DISPLAY_SOCKADDR_STORAGE( addr, 0U, INFO );

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ntp_receive_packet(
        int                 sock,
        NTP_Packet_t      * pkt,
        struct sockaddr   * from,
        bool              * is_auth)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_len = sizeof(*pkt), l_flen = sizeof(*from);
    ssize_t l_result = 0;

    NCM_LOG_FN_ENTRY("ncm_server_ntp_receive_packet");

    l_result = recvfrom(sock, (char *)pkt, l_len, 0, from, &l_flen);
    if (l_result <= 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        NCM_LOG_ERROR(("Error in NTP packet reception: %d.", l_result));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Check the packet size. */
    if ((l_result != (ssize_t)NTP_PKT_LEN) && (l_result != (ssize_t)NTP_PKT_MD5_LEN))
    {
        NCM_LOG_ERROR(("Wrong NTP packet length %u (max %u).", l_result, l_len));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    *is_auth = (l_result == (ssize_t)NTP_PKT_MD5_LEN);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ntp_send_packet(
        int                     sock,
        const NTP_Packet_t    * pkt,
        const struct sockaddr * addr,
        bool                    is_auth)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    size_t l_len = (is_auth ? NTP_PKT_MD5_LEN : NTP_PKT_LEN);
    ssize_t l_result = 0;

    NCM_LOG_FN_ENTRY("ncm_server_ntp_send_packet");

    l_result = sendto(sock, (char*)pkt, l_len, 0, addr, (socklen_t)sizeof(struct sockaddr));
    if (l_result != (ssize_t)l_len) {
        NCM_COMMON_PRINT_ERRNO();
        NCM_LOG_ERROR(("Error sending the NTP packet to socket %d: %d.",
                sock, l_result));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Initialize the NTP system configuration. */
static void ncm_server_ntp_sysconf_init(void)
{
    memset(&gNTPSysConf, 0, sizeof(gNTPSysConf));

    /* Set the default values. */

    gNTPSysConf.version = 3U;
    gNTPSysConf.stratum = 2U;               /* current stratum */
    gNTPSysConf.leap = NTP_LEAP_NOTSYNC;    /* leap indicator */
    gNTPSysConf.reftime.sec = 0U;           /* last update time */
    gNTPSysConf.reftime.frac = 0U;          /* last update time */
    gNTPSysConf.precision = NTP_CLOCK_PRECISION;
}


/*! @brief  Initialize the NTP synchronization configuration. */
static void ncm_server_ntp_syncconf_init(void)
{
    memset(&gNTPSyncConf, 0, sizeof(gNTPSysConf));

    /* Set the default values. */

    gNTPSyncConf.is_enabled = false;
    gNTPSyncConf.is_autodetect = false;
    gNTPSyncConf.timeout_ms = 3000U;
    gNTPSyncConf.retry_ms = 3000U;
    gNTPSyncConf.period_s = 3600U;
    gNTPSyncConf.max_offset_ms = 0U;
    gNTPSyncConf.retry_nb = 0U;

    /* servers pool */
    gNTPSyncConf.curr_server_idx = 0U;

    /* Scheduler. */
    gNTPSyncConf.alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
    gNTPSyncConf.sock = -1;
}


/*! @brief  Add a server in the NTP synchronization configuration. */
static void ncm_server_ntp_syncconf_add_server(
        const NCM_URL_t url)
{
    NTP_Server_t  * l_server = &gNTPSyncConf.server[gNTPSyncConf.nb_servers];
    strncpy(l_server->url, url, sizeof(NCM_URL_t));

    gNTPSyncConf.nb_servers = (gNTPSyncConf.nb_servers + 1U) % NTP_SYNC_MAX_SERVERS;
}


#if 0
/*! @brief  Initialize the NTP server configuration. */
static void ncm_server_ntp_serverconf_init(void)
{
    /* Set the default values. */
    gNTPServerConf.is_enabled = false;
    gNTPServerConf.auth_policy = 0U;
    gNTPServerConf.sock = -1;
}
#endif


/***************************************************************************
 *          Private functions - NTP client
 ***************************************************************************/

#ifndef DIAG_RELEASE
static char *ncm_server_ntp_sync_state_itos(
        NTP_SyncState_t state)
{
    static char l_default_str[64];  /* Keep 10+1 char for Hexa value. */
    char *l_str = NULL;

    if (state < NTP_SYNC_STATE_LASTVALUE) {
        l_str = s_ncm_sync_state_str_list[state];
    }
    else {
        snprintf(l_default_str, sizeof(l_default_str), "<unkown sync state %#x>", state);
        l_str = l_default_str;
    }
    return l_str;
}
#endif  /* !DIAG_RELEASE */


static void ncm_server_ntp_sync_set_status(
        NTP_SyncStatus_t status)
{
    NCM_LOG_DECLARE_FUNCTION("ncm_server_ntp_sync_set_status");

    if (gNTPSyncConf.status != status)
    {
        NCM_SESSION_Event_t l_event;
        memset(&l_event, 0, sizeof(l_event));

        if (status == NTP_SYNC_STATUS_SUCCESS)
        {
            NCM_LOG_INFO(("New NTP sync status \"NTP_SYNC_STATUS_SUCCESS\"."));

            l_event.events = NCM_SESSION_EVENT_TYPE_TIME_SYNC_SUCCESS;
            (void)ncm_server_event_send_notifications2(&l_event);
        }
        else if (status == NTP_SYNC_STATUS_FAILURE)
        {
            NCM_LOG_INFO(("New NTP sync status \"NTP_SYNC_STATUS_FAILURE\"."));

            l_event.events = NCM_SESSION_EVENT_TYPE_TIME_SYNC_FAILURE;
            (void)ncm_server_event_send_notifications2(&l_event);
        }
        else {
            /* MISRA */
        }

        gNTPSyncConf.status = status;
    }
}


static void ncm_server_ntp_sync_set_state(
        NTP_SyncState_t state)
{
    NCM_LOG_DECLARE_FUNCTION("ncm_server_ntp_sync_set_state");

    gNTPSyncConf.state = state;

    NCM_LOG_INFO(("New NTP sync state %s",
            ncm_server_ntp_sync_state_itos(gNTPSyncConf.state)));
}


/*! @brief Process the received NTP packet */
static SYSTEM_STATUS ncm_server_ntp_sync_receive(int sock, NTP_Packet_t *pkt)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    struct sockaddr from;
    bool l_is_auth = false;
    /* timestamps in host bytes order */
    NTP_TimeStamp_t curr_time, originate, receive, transmit;
    NTP_TimeStamp_t roundtrip, offset;


    NCM_LOG_FN_ENTRY("ncm_server_ntp_sync_receive");

    NCM_LOG_INFO(("Received a NTP packet from the server!"));

    /* timestamp immediately the packet */
    (void)ncm_ntp_get_clock_timestamp(&curr_time);

    /* a packet has been received, process the response! */
    l_status = ncm_server_ntp_receive_packet(sock, pkt, &from, &l_is_auth);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to receive NTP packet from server: %#x.", l_status));
        goto Error;
    }

    /* check the NTP version, the leap indicator */
    /*if (NTP_PKT_VERSION(pkt) != gNTPSysConf.version) {
        goto Error;
    }*/
    if (NTP_PKT_LEAP(pkt) == NTP_LEAP_NOTSYNC) {
        NCM_LOG_ERROR(("NTP server is not synchronized: discard the packet."));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }
    if (NTP_PKT_MODE(pkt) != NTP_MODE_SERVER) {
        NCM_LOG_ERROR(("NTP packet should be in server mode."));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* authenticate the packet if needed */

    /* get the timestamps in host bytes order */
    NTP_TimeStamp_ntoh(&pkt->originate, &originate);
    NTP_TimeStamp_ntoh(&pkt->receive, &receive);
    NTP_TimeStamp_ntoh(&pkt->transmit, &transmit);

    /* compute the roundtrip and the offset */
    ncm_ntp_compute_roundtrip_offset(&roundtrip, &offset, &curr_time, &originate,
                                                      &receive, &transmit);

    /* set the clock and update the reference time and the leap indicator */
    (void)ncm_ntp_set_clock_offset(&offset);
    /*(void)ncm_ntp_get_clock_timestamp(&gNTPSysConf.reftime);*/
    ncm_ntp_sys_refresh_reftime(&curr_time);
    ncm_ntp_sys_refresh_leap(NTP_PKT_LEAP(pkt));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Point to server next to the current one. */
static NTP_Server_t * ncm_server_ntp_sync_server_get_next(void)
{
    NTP_Server_t  * l_server = NULL;

    gNTPSyncConf.curr_server_idx = (gNTPSyncConf.curr_server_idx+1U) % gNTPSyncConf.nb_servers;

    if ((gNTPSyncConf.curr_server_idx >= gNTPSyncConf.nb_servers)) {
        gNTPSyncConf.curr_server_idx = 0U;
    }
    l_server = &gNTPSyncConf.server[ gNTPSyncConf.curr_server_idx ];

    return l_server;
}


/*! @brief  Send the NTP requests to the current server. */
static NTP_Server_t * ncm_server_ntp_sync_select_server(void)
{
    NTP_Server_t  * l_server = NULL;

    /* '+1' as we want to round up to the current server. */
    uint32_t l_nb_servers = gNTPSyncConf.nb_servers +1U;

    l_server = &gNTPSyncConf.server[ gNTPSyncConf.curr_server_idx ];

    /* If the current server is in failure, select another one. */
    while ((l_server->nb_fails > gNTPSyncConf.retry_nb) &&
            (l_nb_servers > 0U))
    {
        l_server->nb_fails = 0U;  /* Reset it's failure counter. */

        l_server = ncm_server_ntp_sync_server_get_next();
        l_nb_servers--;
    }

    return l_server;
}


/*! @brief  Send the NTP requests to the current server. */
static SYSTEM_STATUS ncm_server_ntp_sync_send_req(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NTP_Packet_t *pkt = NULL;
    NTP_Server_t *server = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ntp_sync_send_req");


    /* if servers are available, start the synchronization process */

    server = ncm_server_ntp_sync_select_server();

    /* If needed, resolve the DNS name of the server. */
    if (0U != strlen(server->url))
    {
        l_status = ncm_server_ntp_resolve(
                server->url,
                &server->addr);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to resolve NTP server name \"%s\": %#x.",
                    server->url,
                    l_status));
            goto Error;
        }
    }

    /* Create a socket. */
    l_status = ncm_server_ntp_socket(
            &gNTPSyncConf.sock,
            ncm_server_ntp_sync_packet_received_cb,
            NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create socket for NTP responses: %#x.",
                l_status));
        goto Error;
    }

    /* create the NTP packet */
    if (NULL == (pkt = ncm_ntp_packet_create(NTP_MODE_CLIENT))) {
        NCM_LOG_ERROR(("Cannot create NTP packet"));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Authenticate the packet if needed. */

    NCM_LOG_INFO(("Sending NTP request to address:"));
    NCM_COMMON_DISPLAY_SOCKADDR_STORAGE( (&server->addr), 0U, INFO );


    /* Send the packet */
    l_status = ncm_server_ntp_send_packet(
            gNTPSyncConf.sock,
            pkt,
            (struct sockaddr *)&server->addr,
            server->is_auth);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to send NTP packet to server: %#x.", l_status));
        goto Error;
    }

Error:
    if (NULL != pkt) {
        ncm_ntp_packet_free(&pkt);
    }

    if (!SYSTEM_STATUS_IS_OK(l_status) && (gNTPSyncConf.sock != -1))
    {
        NCM_LOG_INFO(("Closing NTP synchronization client socket %d.", gNTPSyncConf.sock));
        (void)ncm_server_ntp_close_sock(&gNTPSyncConf.sock);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  NTP responses callback. */
static void ncm_server_ntp_sync_packet_received_cb(ncm_scheduler_handle_t *sched_hdl, void *user_ctx, int fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NTP_Packet_t rec_pkt;

    NCM_LOG_FN_ENTRY("ncm_server_ntp_sync_packet_received_cb");

    NCM_COMMON_UNUSED_PARAM(sched_hdl);
    NCM_COMMON_UNUSED_PARAM(user_ctx);

    if (fd != gNTPSyncConf.sock)
    {
        NCM_LOG_ERROR(("Managing the wrong fd %d whereas the callback is for the fd %d.",
                    gNTPSyncConf.sock, fd));
    }
    if (gNTPSyncConf.state != NTP_SYNC_STATE_REQ_SENT)
    {
        NCM_LOG_ERROR(("Received NTP server answer, but no request sent! (state=%s)", ncm_server_ntp_sync_state_itos(gNTPSyncConf.state)));
    }

    l_status = ncm_server_ntp_sync_receive(gNTPSyncConf.sock, &rec_pkt);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve response of NTP server: %#x", l_status));
        goto Error;
    }

    /* The response has been successfully handled.
     * Move to "response received" state, and let the timeout task happen. */
    ncm_server_ntp_sync_set_state(NTP_SYNC_STATE_RESP_REC);

Error:
    /* Close the socket in any case. Error case will be handled at timeout. */
    if (gNTPSyncConf.sock != -1)
    {
        NCM_LOG_INFO(("Closing NTP synchronization client socket %d.", gNTPSyncConf.sock));
        (void)ncm_server_ntp_close_sock(&gNTPSyncConf.sock);
    }

    NCM_LOG_FN_EXIT(l_status);
}


/*! @brief  NTP synchronization task. */
static void ncm_server_ntp_sync_alarm_cb(
        ncm_scheduler_handle_t * sched_hdl,
        void * user_ctx,
        ncm_server_scheduler_alarm_id intern_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_timeout_ms = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_ntp_sync_alarm_cb");

    NCM_COMMON_UNUSED_PARAM(sched_hdl);
    NCM_COMMON_UNUSED_PARAM(user_ctx);
    NCM_COMMON_UNUSED_PARAM(intern_id);

    NCM_LOG_INFO(("NTP Alarm ID: %#x.", gNTPSyncConf.alarm_id));
    /* Start by reseting the alarm id. */
    gNTPSyncConf.alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;

    switch (gNTPSyncConf.state)
    {
        /* Fall through... */
        case NTP_SYNC_STATE_UNDEF:
        case NTP_SYNC_STATE_SUCCESS:
        case NTP_SYNC_STATE_TIMEOUT:
        {
            /* Send request on current server. */
            l_status = ncm_server_ntp_sync_send_req();
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                l_timeout_ms = gNTPSyncConf.retry_ms;   /* Delay before next retry. */

                NCM_LOG_ERROR(("Failed to send NTP request: %#x. Will retry in %umsec.",
                        l_status, l_timeout_ms));

                /* Consider the request is sent, this error will be treated as a timeout. */
                /*goto Error;*/
            }

            /* Move to state "request sent". */
            ncm_server_ntp_sync_set_state(NTP_SYNC_STATE_REQ_SENT);

            l_timeout_ms = gNTPSyncConf.timeout_ms; /* Timeout delay. */
            break;
        }
        case NTP_SYNC_STATE_REQ_SENT:
        {
            NCM_LOG_ERROR(("No response has been received from the NTP server!"));

            /* No response has been received from the server!
             * Close the socket, remove its listener, and reschedule a synch task.
             */
            if (gNTPSyncConf.sock != -1)
            {
                NCM_LOG_INFO(("Closing NTP synchronization client socket %d.", gNTPSyncConf.sock));
                (void)ncm_server_ntp_close_sock(&gNTPSyncConf.sock);
            }

            /* Increase the failure counter of the server. */
            gNTPSyncConf.server[ gNTPSyncConf.curr_server_idx ].nb_fails++;

            /* Move to state "timeout". */
            ncm_server_ntp_sync_set_state(NTP_SYNC_STATE_TIMEOUT);

            /* Set the failure status. */
            ncm_server_ntp_sync_set_status(NTP_SYNC_STATUS_FAILURE);

            l_timeout_ms = gNTPSyncConf.retry_ms;   /* Delay before next retry. */
            break;
        }
        case NTP_SYNC_STATE_RESP_REC:
        {
            /* Server has answered. Nothing else to do here.
             * Move to state "success" and wait the period before next request. */
            ncm_server_ntp_sync_set_state(NTP_SYNC_STATE_SUCCESS);

            /* Set the success status. */
            ncm_server_ntp_sync_set_status(NTP_SYNC_STATUS_SUCCESS);

            l_timeout_ms = (gNTPSyncConf.period_s * 1000U);
            break;
        }
        default:
        {
            /* Should not happen. */
            break;
        }
    }

    /* Re-schedule the synch task, even in case of error. */
    l_status = ncm_server_main_scheduler_add_alarm(
            (int)l_timeout_ms,
            ncm_server_ntp_sync_alarm_cb,
            0U,
            (void *)NULL,
            &gNTPSyncConf.alarm_id);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Unable to schedule NTP synchronization task: %#x.", l_status));
        /*goto Error;*/
    }

    NCM_LOG_INFO(("Scheduled NTP synchronization task in %umsec with alarm id: %#x.",
            l_timeout_ms, gNTPSyncConf.alarm_id));

    NCM_LOG_FN_EXIT(l_status);
}


/***************************************************************************
 *          Private functions - NTP server
 ***************************************************************************/

/*! @brief  NTP packet receive callback : handles the NTP request . */
static void ncm_server_ntp_server_packet_received_cb(ncm_scheduler_handle_t *sched_hdl, void *user_ctx, int fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NTP_Packet_t l_pkt;
    struct sockaddr from;
    bool l_is_auth = false;
    /* timestamps in host bytes order */
    NTP_TimeStamp_t receive, transmit;


    NCM_LOG_FN_ENTRY("ncm_server_ntp_server_packet_received_cb");

    NCM_COMMON_UNUSED_PARAM(sched_hdl);
    NCM_COMMON_UNUSED_PARAM(user_ctx);

    NCM_LOG_INFO(("Received a NTP packet from a client."));

    /* a packet has been received, process the response! */
    l_status = ncm_server_ntp_receive_packet(
            gNTPServerConf.sock,
            &l_pkt,
            &from,
            &l_is_auth);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to receive NTP packet from client: %#x.", l_status));
        goto Error;
    }

    /* get the current timestamp */
    l_status = ncm_ntp_get_clock_timestamp(&receive);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Getting clock timestamp (receive) error: %#x", l_status));
        goto Error;
    }

    /* Check the NTP version, the leap indicator. */
    /*if (NTP_PKT_VERSION(l_pkt) != gNTPSysConf.version) {
        NCM_LOG_ERROR(("NTP packet should be v%u\n", gNTPSysConf.version));
        goto Error;
    }*/
    if (NTP_PKT_MODE(&l_pkt) != NTP_MODE_CLIENT) {
        NCM_LOG_ERROR(("NTP packet should be in client mode"));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Authenticate the received packet if needed. */

    /* copy the transmit ts to the originate ts */
    memcpy(&l_pkt.originate, &l_pkt.transmit, sizeof(NTP_TimeStamp_t));

    /* fill the receive ts */
    NTP_TimeStamp_hton(&receive, &(l_pkt.receive));

    /* fill the packet with sys infos */
    ncm_ntp_sys_refresh_leap(NTP_LEAP_NOWARN);
    ncm_ntp_packet_fill_sys(&l_pkt, NTP_MODE_SERVER);

    /* fill with current date */
    l_status = ncm_ntp_get_clock_timestamp(&transmit);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("getting clock timestamp (transmit) error"));
        goto Error;
    }
    NTP_TimeStamp_hton(&transmit, &(l_pkt.transmit));

    /* Authenticate the packet to send if needed. */

    /* Send the respons.e */
    l_status = ncm_server_ntp_send_packet(
            gNTPServerConf.sock,
            &l_pkt,
            &from,
            false);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to send NTP packet to client: %#x.", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
}


static SYSTEM_STATUS ncm_server_ntp_server_start(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    struct sockaddr_in srv_adr;

    NCM_LOG_FN_ENTRY("ncm_server_ntp_server_start");

    if (gNTPServerConf.is_enabled) {
        NCM_LOG_ERROR(("NTP Server is already started."));
        /* Exit with success. */
        goto Error;
    }

    if (gNTPServerConf.sock == -1)
    {
        /* Create a socket. */
        l_status = ncm_server_ntp_socket(
                &gNTPServerConf.sock,
                ncm_server_ntp_server_packet_received_cb,
                NULL);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to create socket for NTP requests: %#x.", l_status));
            goto Error;
        }

        /* bind the socket to the NTP port */
        memset(&srv_adr, 0, sizeof(srv_adr));
        /* Set up the address we're going to bind to. */
        srv_adr.sin_family = (sa_family_t)AF_INET;
        srv_adr.sin_port = htons(NTP_PORT);
        srv_adr.sin_addr.s_addr = htonl(INADDR_ANY);

        if (bind(gNTPServerConf.sock, (struct sockaddr *)&srv_adr, (socklen_t)sizeof(srv_adr)) < 0)
        {
            NCM_COMMON_PRINT_ERRNO();
            NCM_LOG_ERROR(("Bind error."));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
    }

    gNTPServerConf.is_enabled = true;

Error:
    if (!SYSTEM_STATUS_IS_OK(l_status) && (gNTPServerConf.sock != -1))
    {
        NCM_LOG_INFO(("Closing NTP server socket %d.", gNTPServerConf.sock));
        (void)ncm_server_ntp_close_sock(&gNTPServerConf.sock);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ntp_server_stop(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_ntp_server_stop");

    if (!gNTPServerConf.is_enabled) {
        NCM_LOG_ERROR(("NTP Server is already stopped."));
        /* Exit with success. */
        goto Error;
    }

    if (gNTPServerConf.sock != -1)
    {
        NCM_LOG_INFO(("Closing NTP server socket %d.", gNTPServerConf.sock));
        l_status = ncm_server_ntp_close_sock(&gNTPServerConf.sock);
        if (!SYSTEM_STATUS_IS_OK(l_status)) {
            NCM_LOG_ERROR(("Failed to close socket: %#x.", l_status));
        }
    }

    gNTPServerConf.is_enabled = false;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static void ncm_server_ntp_server_linkup_event_cb(
        const NCM_SESSION_Event_t * event,
        void * user_ctx)
{
    NCM_LOG_FN_ENTRY("ncm_server_ntp_server_linkup_event_cb");

    NCM_COMMON_UNUSED_PARAM(user_ctx);

    (void)ncm_server_ntp_server_start();
}


static void ncm_server_ntp_server_linkdown_event_cb(
        const NCM_SESSION_Event_t * event,
        void * user_ctx)
{
    NCM_LOG_FN_ENTRY("ncm_server_ntp_server_linkdown_event_cb");

    NCM_COMMON_UNUSED_PARAM(user_ctx);

    (void)ncm_server_ntp_server_stop();
}


/***************************************************************************
 *          Public functions - NTP client
 ***************************************************************************/

SYSTEM_STATUS ncm_server_ntp_init(
        const ncm_server_ntp_params_t * params)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_ntp_init");

    NCM_COMMON_ASSERT( NULL != params );

    if (gNTPSyncConf.is_enabled)
    {
        NCM_LOG_INFO(("NTP CLIENT IS ALREADY INITIALIZED: IT SHOULD OCCUR ONLY DURING A FALL BACK."));
        goto Error;
    }

    /* Init SYSTEMUTIL_TBX_Init lib. */
    l_status = SYSTEMUTIL_TBX_Init();
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to init SYSTEMUTIL_TBX_Init: %#x.",
                    l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }
    /* Init SYSTEMUTIL_TBX_NET lib. */
    l_status = SYSTEMUTIL_TBX_NET_Init();
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to init SYSTEMUTIL_TBX_NET: %#x.",
                    l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    l_status = SYSTEMTIME_Init();
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to init SYSTEMTIME_Init: %#x.",
                    l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* sys conf init */
    ncm_server_ntp_sysconf_init();

    /* sync conf init */
    ncm_server_ntp_syncconf_init();
    gNTPSyncConf.is_enabled = params->isEnabled;
    ncm_server_ntp_syncconf_add_server(params->primaryServerURL);
    ncm_server_ntp_syncconf_add_server(params->secondaryServerURL);
    gNTPSyncConf.period_s = params->period;
    gNTPSyncConf.timeout_ms = params->reqTimeout * 1000U;
    gNTPSyncConf.retry_ms = params->retryDelay * 1000U;

    NCM_LOG_INFO(("NTP synchronization parameters:"));
    NCM_LOG_INFO(("- Enabled: %s", ncm_util_bool_to_str(gNTPSyncConf.is_enabled)));
    NCM_LOG_INFO(("- Primary server: %s", gNTPSyncConf.server[0].url));
    NCM_LOG_INFO(("- Secondary server: %s", gNTPSyncConf.server[1].url));
    NCM_LOG_INFO(("- Period: %d sec", gNTPSyncConf.period_s));
    NCM_LOG_INFO(("- Timeout: %d msec", gNTPSyncConf.timeout_ms));
    NCM_LOG_INFO(("- Retry delay: %d msec", gNTPSyncConf.retry_ms));


     /* Start NTP client synchronization */
    if ((gNTPSyncConf.is_enabled) && (NCM_SERVER_SCHEDULER_INVALID_ALARM_ID == gNTPSyncConf.alarm_id))
    {
        l_status = ncm_server_main_scheduler_add_alarm(
                2000,
                ncm_server_ntp_sync_alarm_cb,
                0U,
                (void *)NULL,
                &gNTPSyncConf.alarm_id);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Unable to schedule NTP synchronization task: %#x.", l_status));
            goto Error;
        }

        NCM_LOG_INFO(("Scheduled NTP synchronization task with alarm id: %#x.", gNTPSyncConf.alarm_id));
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ntp_term(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_ntp_term");

    if (NCM_SERVER_SCHEDULER_INVALID_ALARM_ID != gNTPSyncConf.alarm_id)
    {
        l_status = ncm_server_main_scheduler_del_alarm(gNTPSyncConf.alarm_id);
        if (!SYSTEM_STATUS_IS_OK(l_status)) {
            NCM_LOG_ERROR(("Failed to stop scheduled NTP synchronization task with alarm id %#x: %#x.",
                    gNTPSyncConf.alarm_id,
                    l_status));
        }
        gNTPSyncConf.alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
    }

    if (gNTPSyncConf.sock != -1)
    {
        NCM_LOG_INFO(("Closing NTP synchronization client socket %d.", gNTPSyncConf.sock));
        l_status = ncm_server_ntp_close_sock(&gNTPSyncConf.sock);
        if (!SYSTEM_STATUS_IS_OK(l_status)) {
            NCM_LOG_ERROR(("Failed to close socket: %#x.", l_status));
        }
    }

    l_status = SYSTEMTIME_Term();
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to term SYSTEMTIME_Term: %#x.",
                    l_status));
        l_status = NCM_STATUS_FAILURE;
    }

    /* Terminate SYSTEMUTIL_TBX_NET lib. */
    l_status = SYSTEMUTIL_TBX_NET_Term();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to terminate SYSTEMUTIL_TBX_NET: %#x.",
                l_status));
        l_status = NCM_STATUS_FAILURE;
    }

    /* Terminate SYSTEMUTIL_TBX lib. */
    l_status = SYSTEMUTIL_TBX_Term();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to terminate SYSTEMUTIL_TBX: %#x.",
                l_status));
        l_status = NCM_STATUS_FAILURE;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/***************************************************************************
 *          Public functions - NTP server
 ***************************************************************************/

SYSTEM_STATUS ncm_server_ntp_server_init(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_ntp_server_init");

    l_status = SYSTEMTIME_Init();
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to init SYSTEMTIME_Init: %#x.",
                    l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* sys conf init */
    ncm_server_ntp_sysconf_init();

    /* install the GLOBAL NET SET / UNSET callbacks */

    /* Subscribe to NCM LAN Link Up event to start NTP server. */
    l_status = ncm_server_main_event_subscribe(&sNTPLServerLinkupEvent, ncm_server_ntp_server_linkup_event_cb, (void *)&gNTPServerConf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM Link Up event subscription error: %#x.", l_status));
        goto Error;
    }

    /* Subscribe to NCM LAN Link Down event to stop NTP server. */
    l_status = ncm_server_main_event_subscribe(&sNTPLServerLinkdownEvent, ncm_server_ntp_server_linkdown_event_cb, (void *)&gNTPServerConf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("NCM Link Down event subscription error: %#x.", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ntp_server_term(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_ntp_server_term");

    /* uninstall the GLOBAL NET SET / UNSET callbacks */

    /* Unsubscribe to NCM LAN Link Up event. */
    l_status = ncm_server_main_event_unsubscribe(&sNTPLServerLinkupEvent, ncm_server_ntp_server_linkup_event_cb, (void *)&gNTPServerConf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Link Up event unsubscription error: %#x.", l_status));
    }

    /* Unsubscribe to NCM LAN Link Down event. */
    l_status = ncm_server_main_event_unsubscribe(&sNTPLServerLinkdownEvent, ncm_server_ntp_server_linkdown_event_cb, (void *)&gNTPServerConf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Link Down event unsubscription error: %#x.", l_status));
    }

    /* Stop NTP Server if it was started. */
    if (gNTPServerConf.is_enabled)
    {
        l_status = ncm_server_ntp_server_stop();
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to stop NTP server: %#x.", l_status));
        }
    }

    l_status = SYSTEMTIME_Term();
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to term SYSTEMTIME_Term: %#x.",
                    l_status));
        l_status = NCM_STATUS_FAILURE;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
