/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: DHCP Client protocol
 *
 * Filename: trdhcp.c
 * Author: Odile
 * Date Created: 06/25/98
 *
 * Modification History
 * Date: $Date:   Oct 22 2003 11:49:00  $
 * Author:
 * Version:  $Revision:   1.12  $
 * Description:
 *
 */

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apirtc.h"
#include "apixdbg.h"
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
#include "apiofs.h"
#endif

/* Intrermodule includes */
#include "coredbg.h"
#include "rtc.h"
#include "trgsvm.h"


/* Intramodule includes */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"
#include "trasn1.h"
#include "trsnmp.h"
#include "trimpl.h"
#include "trmib.h"
#include "trconsts.h"
#include "trregstr.h"
#include "trapi.h"
/* ULive01481062 */
#include "trdhcp_config.h"


#ifdef NORTH_AMERICAN_CABLE
/* Functions to retrieve information for the vendor class ID
   These are defined in TRTASK.C */
extern char *        GetCmtsMAC (void);
extern unsigned long GetCmtsUCID(void);
#endif

/* Define unreferenced macro for PC-LINT compile error suppression */
#ifdef TM_LINT
LINT_UNREF_MACRO(TM_DHCP_OVERLOAD_BOTH)
LINT_UNREF_MACRO(TM_DHCP_ERR_MSG)
LINT_UNREF_MACRO(TM_DHCP_MAX_MSG_SIZE)
LINT_UNREF_MACRO(TM_DHCP_MAXMSGSIZE)
LINT_UNREF_MACRO(TM_DHCPINFORM_END)
LINT_UNREF_MACRO(TM_DHCPINFORM)
LINT_UNREF_MACRO(TM_DHCPE_R_OFFER)
LINT_UNREF_MACRO(TM_DHCPE_R_ACK)
LINT_UNREF_MACRO(TM_DHCP_MSG_LENGTH)
LINT_UNREF_MACRO(TM_DHCPDISCOVER)
LINT_UNREF_MACRO(TM_DHCPREQUEST)
LINT_UNREF_MACRO(TM_DHCPRELEASE)
LINT_UNREF_MACRO(TM_DHCPDECLINE)
#endif/* TM_LINT */

/*
 *  DHCP header (from RFC 1542, modified for DHCP)
 *
 * 0                   1                   2                   3
 * 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 * |     op (1)    |   htype (1)   |   hlen (1)    |   hops (1)    |
 * +---------------+---------------+---------------+---------------+
 * |                            xid (4)                            |
 * +-------------------------------+-------------------------------+
 * |           secs (2)            |           flags (2)           |
 * +-------------------------------+-------------------------------+
 * |                           ciaddr (4)                          |
 * +---------------------------------------------------------------+
 * |                           yiaddr (4)                          |
 * +---------------------------------------------------------------+
 * |                           siaddr (4)                          |
 * +---------------------------------------------------------------+
 * |                           giaddr (4)                          |
 * +---------------------------------------------------------------+
 * |                                                               |
 * |                           chaddr (16)                         |
 * |                                                               |
 * |                                                               |
 * +---------------------------------------------------------------+
 * |                                                               |
 * |                           sname  (64)                         |
 * +---------------------------------------------------------------+
 * |                                                               |
 * |                           file   (128)                        |
 * +---------------------------------------------------------------+
 * |                                                               |
 * |                           options(312)                        |
 * +---------------------------------------------------------------+
 */

/*
 * Local macros, and local const variables.
 */

/*
 * Number of seconds to wait until trying again a DHCP discover after
 * declining an IP address (because of conflict)
 */
#ifndef TM_DHCP_RESTART_DELAY
#define TM_DHCP_RESTART_DELAY  TM_UL(10000)
#endif /* TM_DHCP_RESTART_DELAY */

/* Flags for tfDhcpInit() */
#define TM_DHCP_START       0
#define TM_DHCP_RESTART     1

/*
 * Flags for btLeaseFlags
 */
#define TM_BTF_LEASE_TIME   (tt8Bit)0x01
#define TM_BTF_T1           (tt8Bit)0x02
#define TM_BTF_T2           (tt8Bit)0x04

/* Maximum lease to allow is sligthlty over 49 days */
#define TM_DHCP_MAX_LEASE_TIME_SECONDS TM_UL(4294967) /* 49.7 days */
#define TM_DHCP_MIN_LEASE_TIME_SECONDS TM_UL(8)       /* 8 seconds */

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    50      Address Request   4          Requested IP Address
 */
#define TM_DHCP_IP_ADDRESS (tt8Bit)50            /* 0x32 */
/* Requested IP address option */
static const tt8Bit tlDhcpRequestedIp[2] =
            { TM_DHCP_IP_ADDRESS, TM_IP_ADDRESS_LENGTH };

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    51      Address Time      4          IP Address Lease Time
 */
#define TM_DHCP_LEASE_TIME (tt8Bit)51

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    52      Overload          1          Overload "sname" or "file"
 */
#define TM_DHCP_OVERLOAD   (tt8Bit)52

#define TM_DHCP_OVERLOAD_FILE   1
#define TM_DHCP_OVERLOAD_SNAME  2
#define TM_DHCP_OVERLOAD_BOTH   (TM_DHCP_OVERLOAD_FILE|TM_DHCP_OVERLOAD_SNAME)

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    54      DHCP Server Id    4          DHCP Server Identification
 */
#define TM_DHCP_SERVER_ID (tt8Bit)54           /* 0x36 */
/* Server IP address option */
static const tt8Bit tlDhcpServerId[2] =
                        {TM_DHCP_SERVER_ID, TM_IP_ADDRESS_LENGTH };

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    55      Parameter List    N          Parameter Request List
 */
#define TM_DHCPGET_PARAMETER_LIST (tt8Bit)55  /* 0x37 */

/*
 * Request DNS servers (6), and Default router (3)
 * Request subnet mask (1), domain name (15 == 0xF), TFTP server name
 * (66 == 0x42) when TFTP server name field has been overloaded,
 * boot file name (67 == 0x43) when boot file name field has been overloaded.
 * Request boot file size (13 == 0xD)
 */
#define TM_DHCP_PARAM_DNS_SERVER      (tt8Bit)6
#define TM_DHCP_PARAM_DEF_ROUTER      (tt8Bit)3
#define TM_DHCP_PARAM_SUBNET_MASK     (tt8Bit)1
#define TM_DHCP_PARAM_DOMAIN_NAME     (tt8Bit)15
#define TM_DHCP_PARAM_TFTP_SERVER     (tt8Bit)66
#define TM_DHCP_PARAM_BOOT_FILE_NAM   (tt8Bit)67
#define TM_DHCP_PARAM_BOOT_FILE_SIZ   (tt8Bit)13


/* Number of items requested in the list (sizeof(tlDhcpParameterList)-2)) */
#ifdef ENABLE_LOCALISATION_SUPPORT

#define TM_DHCP_PARAM_LIST_SIZE       (tt8Bit)9

#else

#define TM_DHCP_PARAM_LIST_SIZE       (tt8Bit)7

#endif
/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    193     OOB config       4           This option specifies the multicast address on
 *            address                      which the OOB configuration table is being
 *                                         transmitted. This option only ever contains a
 *                                         single IP address.
 *                                         Defined in the site wide options range 128-254
 */
#define TM_DHCP_OOB_CONFIG_ADDR (tt8Bit)193
/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    194     SNMP trap       n            This option specifies a list of SNMP trap sinks
 *            sinks                        for which traps shall be sent to. For SNMPv2
 *                                         this takes the form of IP address:port:community string
 *                                         e.g.
 *                                         192.168.19.1:161:public
 *
 *                                         This is defined in draft-bakke-dhc-snmp-trap-01.txt
 *                                         (This is an IETF draft document)
 */
#define TM_DHCP_SNMP_TRAP_SINKS (tt8Bit)194

#define TM_SNMP_TRAP_DEFAULT_PORT (tt8Bit)162
/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    225     LOCAL ID         10
 *            address
 *
 *
 *
 */
#define TM_DHCP_VENDOR_SPECIFIC (tt8Bit)43
#define TM_DHCP_LOCAL_ID (tt8Bit)144
#define TM_DHCP_OIG_IP   (tt8Bit)145
#define TM_DHCP_OIG_PORT (tt8Bit)146

#ifdef ENABLE_LOCALISATION_SUPPORT

static const tt8Bit tlDhcpParameterList[] =
{ TM_DHCPGET_PARAMETER_LIST, TM_DHCP_PARAM_LIST_SIZE,
  TM_DHCP_PARAM_DNS_SERVER, TM_DHCP_PARAM_DEF_ROUTER,
  TM_DHCP_PARAM_SUBNET_MASK, TM_DHCP_PARAM_DOMAIN_NAME,
  TM_DHCP_PARAM_TFTP_SERVER, TM_DHCP_PARAM_BOOT_FILE_NAM,
  TM_DHCP_PARAM_BOOT_FILE_SIZ,TM_DHCP_VENDOR_SPECIFIC,
  TM_DHCP_SNMP_TRAP_SINKS

};
#else

static const tt8Bit tlDhcpParameterList[] =
{ TM_DHCPGET_PARAMETER_LIST, TM_DHCP_PARAM_LIST_SIZE,
  TM_DHCP_PARAM_DNS_SERVER, TM_DHCP_PARAM_DEF_ROUTER,
  TM_DHCP_PARAM_SUBNET_MASK, TM_DHCP_PARAM_DOMAIN_NAME,
  TM_DHCP_PARAM_TFTP_SERVER, TM_DHCP_PARAM_BOOT_FILE_NAM,
  TM_DHCP_PARAM_BOOT_FILE_SIZ, TM_DHCP_OOB_CONFIG_ADDR,
  TM_DHCP_SNMP_TRAP_SINKS

};

#endif
/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    56      DHCP Message      N          DHCP Error Message
 */
#define TM_DHCP_ERR_MSG (tt8Bit)56

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    57      DHCP Max Msg Size 2          DHCP Maximum Message Size
 */
#define TM_DHCP_MAX_MSG_SIZE (tt8Bit)57
#define TM_DHCP_MAXMSGSIZE   tm_cons_htons(0x5702)

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    58      Renewal Time      4          IP Address Renewal Time (T1)
 */

#define TM_DHCP_RENEWAL_TIME (tt8Bit)58

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    59      Rebinding Time    4          IP Address Rebinding Time (T2)
 */
#define TM_DHCP_REBINDING_TIME (tt8Bit)59

 /*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    60      vendor class      n          This option is used by DHCP clients to optionally
 *            Identifier                   identify the vendor type and configuration of a DHCP client.
 */
#define TM_DHCP_VENDOR_CLASS_ID (tt8Bit)60

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    61      Client            n          Uniquely Identifies the client on
 *            Identifier                   the server
 */

#define TM_DHCP_CLIENT_ID (tt8Bit)61

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    66      TFTP server       n          TFTP server name when 'sname'
 *            name                         has been overloaded
 */
#define TM_DHCP_TFTPS_NAME (tt8Bit)66

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    67      BOOT file        n           Boot file name when 'file'
 *            name                         has been overloaded
 */
#define TM_DHCP_BOOTF_NAME      (tt8Bit)67

/*
 * NDS localization options now follow :
 *
 * NOTE : These are all defined in the site wide options range of (128-254)
 *        rather than in the vendor specific options range.
 */

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    190     Region ID        2           This option specifies the frequency plan region
 *                                         in which a STB is located. The region ID is
 *                                         a 16 bit unsigned integer value.
 *                                         Defined in the site wide options range 128-254
 */
#define TM_DHCP_REGION_ID       (tt8Bit)190

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    191     Node Group       6           This option specifies the video on demand Node
 *            ID                           Group ID to which a STB belongs.
 *                                           Defined in the site wide options range 128-254
 */
#define TM_DHCP_NODE_GROUP_ID   (tt8Bit)191

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    192     FIPS Code        n           This option specifies a list of FIPS codes for
 *                                         the geographical area in which the STB lives.
 *                                         This option is always a multiple of 6 in length.
 *                                         There are a maximum of MAX_FIPS_CODES FIPS codes.
 *                                         Defined in the site wide options range 128-254
 */
#define TM_DHCP_FIPS_CODE       (tt8Bit)192


/*

 * DHCP messages
 */

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    53      DHCP Msg Type     1          DHCP Message Type
 */
#define TM_DHCP_MSG_TYPE   (tt8Bit)53     /* 0x35 */
/*
 * RFC 2132: 9.6. DHCP Message Type
 *   This option is used to convey the type of the DHCP message.  The code
 *  for this option is 53, and its length is 1.  Legal values for this
 *   option are:
 *
 *           Value   Message Type
 *          -----   ------------
 *            1     DHCPDISCOVER
 *            2     DHCPOFFER
 *            3     DHCPREQUEST
 *            4     DHCPDECLINE
 *            5     DHCPACK
 *            6     DHCPNAK
 *            7     DHCPRELEASE
 *            8     DHCPINFORM
 *
 *   Code   Len  Type
 *  +-----+-----+-----+
 *  |  53 |  1  | 1-9 |
 *  +-----+-----+-----+
 */

/*
 * DHCP message types (one byte)
 */
#define TM_DHCP_MSG_LENGTH    (tt8Bit)1

#define TM_DHCPDISCOVER       (tt8Bit)1
#define TM_DHCPOFFER          (tt8Bit)2
#define TM_DHCPREQUEST        (tt8Bit)3
#define TM_DHCPDECLINE        (tt8Bit)4
#define TM_DHCPACK            (tt8Bit)5
#define TM_DHCPNAK            (tt8Bit)6
#define TM_DHCPRELEASE        (tt8Bit)7
#define TM_DHCPINFORM         (tt8Bit)8

/*
 * DHCP Message including code, length, type, and End tag.
 * We add the END tag (255), to make it a 4 bytes, so that we can quickly
 * store a 4-byte constant in one instruction as opposed to copy bytes.
 */
#define TM_DHCPDISCOVER_END   tm_const_htonl(TM_UL(0x350101FF))
#define TM_DHCPREQUEST_END    tm_const_htonl(TM_UL(0x350103FF))
#define TM_DHCPDECLINE_END    tm_const_htonl(TM_UL(0x350104FF))
#define TM_DHCPRELEASE_END    tm_const_htonl(TM_UL(0x350107FF))
#define TM_DHCPINFORM_END     tm_const_htonl(TM_UL(0x350108FF))


/* Infinite lease time */
#define TM_DHCPT_INF_LEASE_TIME  TM_UL(0xFFFFFFFF)
/*
 * Minimum amount of time left in T1, or T2 above which we are allowed to
 * retransmit. (60 seconds)
 */
#define TM_DHCPT_MIN_TX     TM_UL(60000)

/* Events in the DHCP client state machine */
/* User request a configuration */
#define TM_DHCPE_SEND          0
/* Receive an offer from the server */
#define TM_DHCPE_R_OFFER       1  /* Has to be 1 to match DHCPOFFER - 1 */
/* Retry timer */
#define TM_DHCPE_RETRY         2
/* Retry timeout */
#define TM_DHCPE_RTIMEOUT      3
/* Receive an ACK from the server */
#define TM_DHCPE_R_ACK         4 /* Has to be 4 to match DHCPACK - 1 */
/* Receive an NAK from the server */
#define TM_DHCPE_R_NAK         5  /* Has to be 5 to match DHCPNAK - 1 */

/* State machine no op index (no action) */
#define TM_MATRIX_NOOP            TM_DHCPA_LAST_INDEX
/* State machine Discard receive packet index (no action) */
#define TM_R_DISCARD              TM_MATRIX_NOOP

/* State machine error index (action is to set the corresponding error) */
#define TM_DHCPA_EALREADY         tm_dhcpa_err(TM_EALREADY)

/* The shortest allowable trap sink option would be something like :

    "v1:1.1.1.1:a"        = 12 characters

      trap version      = v1 traps
      trap sink ip addr = 1.1.1.1
      community string  = a
 */


#define TM_MIN_TRAP_SINK_OPTION_LEN 11
#define NDS_EMTERPRISE_NUMBER 1855

 /*
 * system error to state machine error index. Use TM_DHCPA_LAST_INDEX as base
 * of error
 */
#define tm_dhcpa_err(errorCode)  (tt8Bit)((int)((int)(errorCode-TM_ERR_BASE) \
                                                       + TM_DHCPA_LAST_INDEX))
/* State machine error index to system error */
#define tm_dhcpa_sys_err(index)  ((((int)(index))-TM_DHCPA_LAST_INDEX) \
                                                   + TM_ERR_BASE)



/* Macro to call a state function */
#define tm_call_state_function(stateEntryPtr, btEntryPtr, packetPtr) \
    (*(stateEntryPtr->dstaFunctPtr))(btEntryPtr, packetPtr)

/* Macro to declare a state function */
#define tm_state_function(dhcpStateFunction, btEntryPtr, packetPtr) \
    dhcpStateFunction(ttBtEntryPtr btEntryPtr, ttPacketPtr packetPtr)


/*
 * Local types
 */

/* Transition matrix Entry for DHCP event/state processing */
typedef struct tsTransitionMatrixEntry {
    tt8Bit mtxTransition;
    tt8Bit mtxFunctionIndex;
} ttTransitionMatrixEntry;

/* Pointer type to a transition matrix */
typedef ttTransitionMatrixEntry * ttTransitionMatrixEntryPtr;

/* state function type */
typedef int (*ttDhcpStateFunctPtr)(ttBtEntryPtr       btEntryPtr,
                                   ttPacketPtr        packetPtr);

/* State function table entry */
#ifdef TM_LINT
LINT_UNREF_MEMBER_BEGIN
#endif/* TM_LINT */
typedef struct tsDhcpStateFunctEntry {
    tt8Bit              dstaIndex;
    tt8Bit              dstaFiller[3];
    ttDhcpStateFunctPtr dstaFunctPtr;
} ttDhcpStateFunctEntry;
#ifdef TM_LINT
LINT_UNREF_MEMBER_END
#endif/* TM_LINT */

/* pointer type to a state function table */
typedef ttDhcpStateFunctEntry * ttDhcpStateFunctEntryPtr;

/*
 * Local functions
 */

static int tfDhcpConfig(ttVoidPtr voidPtr, int flag, tt8Bit multiHomeIndex);
static void tfDhcpBtStop( ttBtEntryPtr btEntryPtr );

static void tfDhcpScanOptions( ttPacketPtr     packetPtr,
                               ttBtEntryPtr    btEntryPtr,
                               int             action );

static void tfDhcpRetryTimer(ttVoidPtr voidPtr);

static void tfDhcpLeaseTimer(ttVoidPtr voidPtr);

static void tfDhcpRestartTimer (ttVoidPtr voidPtr);

static int tfDhcpMsgSend( ttBtEntryPtr     btEntryPtr,
                          ttTmCBFuncPtr    timerFuncPtr,
                          tt32Bit          dhcpMsgEnd );

static void tfDhcpDecline(ttBtEntryPtr btEntryPtr);

#ifdef TM_USE_AUTO_IP
static int tfDhcpFinish( ttUserInterface    interfaceHandle,
                         ttUserIpAddress    ipAddress,
                         int                errorCode,
                         ttUserGenericUnion dhcpParam );
#endif /* TM_USE_AUTO_IP */

static void tfDhcpInit (ttBtEntryPtr btEntryPtr, int restart);

static int tfDhcpStateMachine( ttBtEntryPtr   btEntryPtr,
                               ttPacketPtr    packetPtr,
/* event (to be used as index in tlDhcpTransitionMatrix[][] */
                               tt8Bit         event );
static int tfDhcpGetVendorSpecificOptionData(int option, void *option_data, unsigned int *option_data_len);
static int tfDhcpGetPrivateParam(int option, void *option_buffer, unsigned int *option_buffer_length);



static int tm_state_function(tfDhcpaDiscover, btEntryPtr, packetPtr);
static int tm_state_function(tfDhcpaRequest, btEntryPtr, packetPtr);
static int tm_state_function(tfDhcpaCollect, btEntryPtr, packetPtr);
static int tm_state_function(tfDhcpaConfigure, btEntryPtr, packetPtr);
static int tm_state_function(tfDhcpaNewLease, btEntryPtr, packetPtr);
static int tm_state_function(tfDhcpaLease, btEntryPtr, packetPtr);
static int tm_state_function(tfDhcpaHalt, btEntryPtr, packetPtr);
static int tm_state_function(tfDhcpaRestart, btEntryPtr, packetPtr);
static int tm_state_function(tfDhcpaRcvInvalid, btEntryPtr, packetPtr);
static int tm_state_function(tfDhcpaTimeout, btEntryPtr, packetPtr);

static tt8Bit IsDHCPOfferValid(tt8BitPtr ptrOption60, int optionLength);
static int ExtractOption60(tt8BitPtr ptrOption60, int optionLength, tt8BitPtr vendorClassId);
static tt8Bit IsVendorClassIdEqual(tt8BitPtr vendorClassId_option, tt8BitPtr vendorClassId_configured);

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
extern NW_DEV_TYPE DetermineNWDevTypeFromIFHandle (ttUserInterface if_handle);
#endif

/*
 * Initialized local variables
 */

/*
 * The following two tables are used by the DHCP state machine function
 * tfDhcpStateMachine().
 *
 * tlDhcpTransitionMatrix[][]
 * The transition matrix corresponds to the DHCP state-transition diagram
 * for DHCP clients pictured in figure 5 of RFC 2131, with retry timer,
 * and retry timer timeout added to it, but without the T1 and T2 timers
 * expirations. The transitions and actions for T1 and T2 timer expirations
 * are handled directly in tfDhcpLeaseTimer().
 * Given a causing event, and a DHCP state, the transition matrix yields a
 * next state to transition to, and an action index to be used in the state
 * function table below to obtain a list of functions to be called.
 * tlDhcpStateFuncTable[], the state function table gives a mapping between
 * an action procedure index and the list of DHCP state functions that need
 * to be called to take that action. The state functions corresponding to
 * an action procedure index are called sequentially one at a time.
 */
const ttDhcpStateFunctEntry tlDhcpStateFunctTable[]=
{
#define TM_DHCPA_DISCOVER                                     (tt8Bit)0
    {  TM_DHCPA_DISCOVER, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO},
       tfDhcpaDiscover                                           },/* 0 */
#define TM_DHCPA_COLLECT                                      (tt8Bit)1
    { TM_DHCPA_COLLECT, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO},
      tfDhcpaCollect                                             },/* 1 */
    { TM_DHCPA_COLLECT, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO},
      tfDhcpaRequest                                             },/* 2 */
#define TM_DHCPA_REQUEST                                      (tt8Bit)3
    { TM_DHCPA_REQUEST, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO},
      tfDhcpaRequest                                             },/* 3 */
#define TM_DHCPA_CONFIGURE                                    (tt8Bit)4
    { TM_DHCPA_CONFIGURE, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO},
      tfDhcpaConfigure                                           },/* 4 */
    { TM_DHCPA_CONFIGURE, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO},
      tfDhcpaNewLease                                            },/* 5 */
#define TM_DHCPA_RESTART                                      (tt8Bit)6
    { TM_DHCPA_RESTART, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO},
      tfDhcpaRestart                                             },/* 6 */
    { TM_DHCPA_RESTART, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO},
      tfDhcpaDiscover                                            },/* 7 */
#define TM_DHCPA_LEASE                                        (tt8Bit)8
    { TM_DHCPA_LEASE, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO},
      tfDhcpaLease                                               },/* 8 */
#define TM_DHCPA_HALT                                         (tt8Bit)9
    { TM_DHCPA_HALT, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO},
      tfDhcpaHalt                                                },/* 9 */
#define TM_DHCPA_TIMEOUT                                      (tt8Bit)10
    { TM_DHCPA_TIMEOUT, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO},
      tfDhcpaTimeout                                             },/* 10 */
#define TM_R_INVALID                                          (tt8Bit)11
    { TM_R_INVALID, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO},
      tfDhcpaRcvInvalid                                          },/* 11 */
#define TM_DHCPA_LAST_INDEX                                   (tt8Bit)12
    { TM_DHCPA_LAST_INDEX, {TM_8BIT_ZERO, TM_8BIT_ZERO, TM_8BIT_ZERO},
      (ttDhcpStateFunctPtr)0                                     } /* 12 */
};


/*
 * The transition matrix tlDhcpTransitionMatrix[][] below yields an action
 * procedure index, and a new DHCP state given a current DHCP state and a
 * causing event. tlDhcpTransitionMatrix[][] is described in more details
 * above. States, and Causing events are defined and described above.
 */
const ttTransitionMatrixEntry tlDhcpTransitionMatrix[TM_DHCPS_REBINDING+1]
                                                    [TM_DHCPE_R_NAK+1]=
{
    {/* State == TM_DHCPS_INIT */
/*      Event                 Next State         Action Procedure Index */
    {/* TM_DHCPE_SEND    */ TM_DHCPS_SELECTING,   TM_DHCPA_DISCOVER     },
    {/* TM_DHCPE_R_OFFER */ TM_DHCPS_INIT,        TM_R_INVALID          },
    {/* TM_DHCPE_RETRY   */ TM_DHCPS_INIT,        TM_MATRIX_NOOP        },
    {/* TM_DHCPE_RTIMEOUT*/ TM_DHCPS_INIT,        TM_MATRIX_NOOP        },
    {/* TM_DHCPE_R_ACK   */ TM_DHCPS_INIT,        TM_R_INVALID          },
    {/* TM_DHCPE_R_NAK   */ TM_DHCPS_INIT,        TM_R_INVALID          }
    } ,
    {/* State == TM_DHCPS_SELECTING */
/*      Event                 Next State         Action Procedure Index */
    {/* TM_DHCPE_SEND    */ TM_DHCPS_SELECTING,   TM_DHCPA_EALREADY     },
/* Transition to TM_DHCPS_REQUESTING occurs when client makes a selection */
    {/* TM_DHCPE_R_OFFER */ TM_DHCPS_SELECTING,   TM_DHCPA_COLLECT      },
    {/* TM_DHCPE_RETRY   */ TM_DHCPS_SELECTING,   TM_DHCPA_DISCOVER     },
    {/* TM_DHCPE_RTIMEOUT*/ TM_DHCPS_INIT,        TM_DHCPA_TIMEOUT      },
    {/* TM_DHCPE_R_ACK   */ TM_DHCPS_SELECTING,   TM_R_INVALID          },
    {/* TM_DHCPE_R_NAK   */ TM_DHCPS_SELECTING,   TM_R_INVALID          }
    } ,
    {/* State == TM_DHCPS_REQUESTING */
/*      Event                 Next State         Action Procedure Index */
    {/* TM_DHCPE_SEND    */ TM_DHCPS_REQUESTING,  TM_DHCPA_EALREADY     },
    {/* TM_DHCPE_R_OFFER */ TM_DHCPS_REQUESTING,  TM_R_DISCARD          },
    {/* TM_DHCPE_RETRY   */ TM_DHCPS_REQUESTING,  TM_DHCPA_REQUEST      },
    {/* TM_DHCPE_RTIMEOUT*/ TM_DHCPS_INIT,        TM_DHCPA_TIMEOUT      },
/* record lease, set T1, T2 timers, cancel retry timer + configure */
    {/* TM_DHCPE_R_ACK   */ TM_DHCPS_BOUND,       TM_DHCPA_CONFIGURE    },
/* Discard offer, restart */
    {/* TM_DHCPE_R_NAK   */ TM_DHCPS_SELECTING,   TM_DHCPA_RESTART      }
    } ,
    {/* State == TM_DHCPS_INITREBOOT */
/*      Event                 Next State         Action Procedure Index */
    {/* TM_DHCPE_SEND    */ TM_DHCPS_REBOOTING,   TM_DHCPA_REQUEST      },
    {/* TM_DHCPE_R_OFFER */ TM_DHCPS_INITREBOOT,  TM_R_INVALID          },
    {/* TM_DHCPE_RETRY   */ TM_DHCPS_INITREBOOT,  TM_MATRIX_NOOP        },
    {/* TM_DHCPE_RTIMEOUT*/ TM_DHCPS_INITREBOOT,  TM_MATRIX_NOOP        },
    {/* TM_DHCPE_R_ACK   */ TM_DHCPS_INITREBOOT,  TM_R_INVALID          },
    {/* TM_DHCPE_R_NAK   */ TM_DHCPS_INITREBOOT,  TM_R_INVALID          }
    } ,
    {/* State == TM_DHCPS_REBOOTING */
/*      Event                 Next State         Action Procedure Index */
    {/* TM_DHCPE_SEND    */ TM_DHCPS_REBOOTING,   TM_DHCPA_EALREADY     },
    {/* TM_DHCPE_R_OFFER */ TM_DHCPS_REBOOTING,   TM_R_INVALID          },
    {/* TM_DHCPE_RETRY   */ TM_DHCPS_REBOOTING,   TM_DHCPA_REQUEST      },
    {/* TM_DHCPE_RTIMEOUT*/ TM_DHCPS_INIT,        TM_DHCPA_TIMEOUT      },
    {/* TM_DHCPE_R_ACK   */ TM_DHCPS_BOUND,       TM_DHCPA_CONFIGURE    },
    {/* TM_DHCPE_R_NAK   */ TM_DHCPS_SELECTING,   TM_DHCPA_RESTART      }
    } ,
    {/* State == TM_DHCPS_BOUND */
/*      Event                 Next State         Action Procedure Index */
    {/* TM_DHCPE_SEND    */ TM_DHCPS_BOUND,       TM_MATRIX_NOOP        },
    {/* TM_DHCPE_R_OFFER */ TM_DHCPS_BOUND,       TM_R_DISCARD          },
    {/* TM_DHCPE_RETRY   */ TM_DHCPS_BOUND,       TM_MATRIX_NOOP        },
    {/* TM_DHCPE_RTIMEOUT*/ TM_DHCPS_BOUND,       TM_MATRIX_NOOP        },
    {/* TM_DHCPE_R_ACK   */ TM_DHCPS_BOUND,       TM_R_DISCARD          },
    {/* TM_DHCPE_R_NAK   */ TM_DHCPS_BOUND,       TM_R_DISCARD          }
    } ,
    {/* State == TM_DHCPS_RENEWING */
/*      Event                 Next State         Action Procedure Index */
    {/* TM_DHCPE_SEND    */ TM_DHCPS_RENEWING,    TM_MATRIX_NOOP        },
    {/* TM_DHCPE_R_OFFER */ TM_DHCPS_RENEWING,    TM_R_INVALID          },
    {/* TM_DHCPE_RETRY   */ TM_DHCPS_RENEWING,    TM_MATRIX_NOOP        },
    {/* TM_DHCPE_RTIMEOUT*/ TM_DHCPS_RENEWING,    TM_MATRIX_NOOP        },
/* record lease, set T1, T2 timers */
    {/* TM_DHCPE_R_ACK   */ TM_DHCPS_BOUND,       TM_DHCPA_LEASE        },
    {/* TM_DHCPE_R_NAK   */ TM_DHCPS_INIT,        TM_DHCPA_HALT         }
    } ,
    {/* State == TM_DHCPS_REBINDING */
/*      Event                 Next State         Action Procedure Index */
    {/* TM_DHCPE_SEND    */ TM_DHCPS_REBINDING,   TM_MATRIX_NOOP        },
    {/* TM_DHCPE_R_OFFER */ TM_DHCPS_REBINDING,   TM_R_INVALID          },
    {/* TM_DHCPE_RETRY   */ TM_DHCPS_REBINDING,   TM_MATRIX_NOOP        },
    {/* TM_DHCPE_RTIMEOUT*/ TM_DHCPS_REBINDING,   TM_MATRIX_NOOP        },
    {/* TM_DHCPE_R_ACK   */ TM_DHCPS_BOUND,       TM_DHCPA_LEASE        },
    {/* TM_DHCPE_R_NAK   */ TM_DHCPS_INIT,        TM_DHCPA_HALT         }
    }
};

/*
 * tfUseDhcp function description:
 * 1. Check that the device entry is valid.
 * 2. If a BOOTP client socket has not been opened yet, call
 *    tfBtOpenSocket() to do so.
 * 3. Check that the interface is not opened.
 * 4. Initialize device boot function with tfDhcpConfig()
 * 5. Initialize device recv call back function with tfDhcpRecvCB()
 *
 * Parameters       meaning
 * interfaceHandle  Pointer to interface
 * devNotifyFuncPtr Pointer to a user notify function (for notification of
 *                  configuration completion)
 *
 * Return value     meaning
 * TM_ENOERROR      success
 * TM_EINVAL        Invalid link layer handle
 * TM_EPERM         Interface is already opened.
 * TM_EADDRINUSE    A UDP socket is already bound to the BOOTP client port
 * TM_EMFILE        No more sockets
 */
int tfUseDhcp (ttUserInterface    interfaceHandle,
               ttDevNotifyFuncPtr notifyFuncPtr)
{
    ttDeviceEntryPtr devEntryPtr;
    int              errorCode;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    NW_DEV_TYPE nwDevType ;
    UBYTE iface_name[MAX_IFACE_NAME_LENGTH] = {0};
#endif

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    errorCode = tfValidInterface(devEntryPtr);
    if (errorCode == TM_ENOERROR)
    {
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
        nwDevType = DetermineNWDevTypeFromIFHandle(interfaceHandle);
        if (GetIfaceNameByDevType(iface_name, nwDevType) == OK)
        {
            if (tm_context(tvBootSocketDescriptor[nwDevType]) == TM_SOCKET_ERROR)
            {
                errorCode = tfBtOpenSocket(iface_name);
            }
        }
#else
        if (tm_context(tvBootSocketDescriptor) == TM_SOCKET_ERROR)
        {
            errorCode = tfBtOpenSocket();
        }
#endif       
        if (errorCode == TM_ENOERROR)
        {
            tm_call_lock_wait(&(devEntryPtr->devLockEntry));
            if ( tm_16bit_bits_not_set( devEntryPtr->devFlag,
                                          TM_DEV_OPENED | TM_DEV_CONNECTING
                                        | TM_DEV_CONNECTED ) )
            {
                devEntryPtr->devBootFuncPtr = tfDhcpConfig;
/* receive call back from tfBootRecvCB */
                devEntryPtr->devBootRecvFuncPtr = tfDhcpRecvCB;
/* User notify */
                devEntryPtr->devNotifyFuncPtr = notifyFuncPtr;
            }
            else
            {
                errorCode = TM_EPERM;
            }
            tm_call_unlock(&(devEntryPtr->devLockEntry));
        }
    }
    return errorCode;
}

int tfDhcpStart ( ttDeviceEntryPtr deviceEntryPtr, int indx, tt8Bit type )
{
    ttBtEntryPtr btEntryPtr;
    int          errorCode;

/* Start DHCP State Machine with a send event */
    btEntryPtr = tfBtMap(deviceEntryPtr, indx, type);
    tfDhcpInit(btEntryPtr, TM_DHCP_START);
    errorCode = tfDhcpStateMachine( btEntryPtr,
                                    TM_PACKET_NULL_PTR,
                                    TM_DHCPE_SEND );
    if (    (errorCode == TM_ENOERROR)
         && (btEntryPtr->btDhcpState < TM_DHCPS_BOUND) )
    {
        errorCode = TM_EINPROGRESS;
    }
    return errorCode;
}

/*
 * Stop the DHCP protocol on an interface/multihome, or for a user index.
 * 1. Map to btEntryPtr.
 * 2. Remove retry timer, and lease timer
 * 3. Transition to the correct state.
 */
int tfDhcpStop ( ttDeviceEntryPtr deviceEntryPtr, int indx, tt8Bit type )
{
    ttBtEntryPtr btEntryPtr;

    btEntryPtr = tfBtMap( deviceEntryPtr, indx, type );
    if (btEntryPtr != (ttBtEntryPtr)0)
    {
        tfDhcpBtStop(btEntryPtr);
    }
    return TM_ENOERROR;
}

static void tfDhcpBtStop ( ttBtEntryPtr btEntryPtr )
{
    btEntryPtr->btDevEntryPtr->devFlag &= ~(TM_DEV_CONNECTING|TM_DEV_IP_DHCP);

    tfBtRemoveRetryTimer(btEntryPtr);
    if (btEntryPtr->btDhcpLeaseTimerPtr != TM_TMR_NULL_PTR)
    {
        tm_timer_remove(btEntryPtr->btDhcpLeaseTimerPtr);
        btEntryPtr->btDhcpLeaseTimerPtr = TM_TMR_NULL_PTR;
    }
    if (btEntryPtr->btDhcpState >= TM_DHCPS_BOUND)
    {
/*
 * Send a RELEASE message to the server. If we are in BOUND state,
 * move to renewing state so that the logic in tfDhcpMsgSend() will
 * set the right ciaddr, and unicast destination. In rebinding state
 * do as usual (ciaddr, and broadcast destination.)
 */
        if (btEntryPtr->btDhcpState == TM_DHCPS_BOUND)
        {
            btEntryPtr->btDhcpState = TM_DHCPS_RENEWING;
        }
        (void)tfDhcpMsgSend(btEntryPtr, (ttTmCBFuncPtr)0, TM_DHCPRELEASE_END);
    }

    btEntryPtr->btDhcpState = TM_DHCPS_INIT;

    return;
}

/*
 * tfDhcpConfig() function description
 * tfDhcpConfig function pointer is stored in the device driver structure
 * at devBootFuncPtr.
 * When the user wants to configure the interface with the BOOTP or DHCP
 * client protocol, tfConfigInterface() is called, which in turns calls
 * the device link layer open function, which in turns calls the interface
 * boot function: tfDhcpConfig(). Note that tfConfigInterface() prevents
 * re_entrancy as long as the configuration as not completed or failed.
 *
 * 1. If the BOOTP client UDP socket is not opened, open it.
 * 2. Start the DHCP state machine.
 * Parameter        meaning
 * voidPtr          pointer to device entry
 * flag             open/close
 *
 * Return value     meaning
 * TM_EINPROGRESS   success
 * TM_EMFILE        Not enough sockets
 * TM_ENOBUFS       Not enough memory
 * other error code UDP send failed
 */
static int tfDhcpConfig (ttVoidPtr voidPtr, int flag, tt8Bit multiHomeIndex)
{
    ttDeviceEntryPtr devEntryPtr;
    int              errorCode;

    devEntryPtr = (ttDeviceEntryPtr)voidPtr;
    if (flag == TM_LL_OPEN_STARTED)
/* open */
    {
        if ( tm_16bit_one_bit_set( devEntryPtr->devFlag,
                                   TM_DEV_IP_DHCP ) )
        {
            errorCode = tfBtInit( devEntryPtr,
                                  TM_DHCP_NOTIFY_FUNC_NULL_PTR,
                                  (int)multiHomeIndex,
                                  TM_BT_CONF );
            if (errorCode == TM_ENOERROR)
            {
                errorCode = tfDhcpStart( devEntryPtr,
                                         (int)multiHomeIndex,
                                         TM_BT_CONF );
            }
        }
        else
        {
/* Need to use tfUseBootp with TM_DEV_IP_BOOTP */
            errorCode = TM_EPERM;
        }
    }
    else
/* close */
    {
        errorCode = tfDhcpStop( devEntryPtr,
                                (int)multiHomeIndex,
                                TM_BT_CONF );
    }
    return errorCode;
}

/*
 * tfDhcpRetryTimer function description:
 * Called by the timer when retry interval has expired during rebooting,
 * selecting, or requesting states.
 * 1. Lock interface
 * 2. If number of retries has not been reached,
 *      . start the state machine with a retry timer event.
 *    else
 *      . start the state machine with a retry timeout event.
 * 4. Unlock interface
 *
 * Parameters       meaning
 * voidPtr          pointer to boot (for Dhcp) entry
 *
 * RETURN
 * no return value
 */
static void tfDhcpRetryTimer (ttVoidPtr voidPtr)
{
    ttDeviceEntryPtr    devEntryPtr;
    ttBtEntryPtr        btEntryPtr;
    tt8Bit              event;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    tt32Bit nwDevType ;
    int errorCode = TM_ENOERROR;
#endif


    btEntryPtr = (ttBtEntryPtr)voidPtr;
    devEntryPtr = btEntryPtr->btDevEntryPtr;
    
/* If BOOT client socket descriptor open */
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT    
    errorCode = tfGetNwTypeFromIFName(devEntryPtr->devNameArray , &nwDevType); 
    if ((errorCode == TM_ENOERROR) && (tm_context(tvBootSocketDescriptor[nwDevType]) != TM_SOCKET_ERROR))
#else    
    if (tm_context(tvBootSocketDescriptor) != TM_SOCKET_ERROR)
#endif        
    {
        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
/*
 * and if we trying to configure using DHCP protocol
 * and device not configured yet
 */
        if ( btEntryPtr->btRetryTimerPtr != TM_TMR_NULL_PTR )
        {
            if ( btEntryPtr->btRetries < devEntryPtr->devBtMaxRetries )
            {
                event = (tt8Bit)TM_DHCPE_RETRY;
            }
            else
            {
                event = (tt8Bit)TM_DHCPE_RTIMEOUT;
            }
            (void)tfDhcpStateMachine(btEntryPtr,
                                     TM_PACKET_NULL_PTR,
                                     event);
        }
        tm_call_unlock(&(devEntryPtr->devLockEntry));
    }
}

/*
 * tfDhcpLeaseTimer function description:
 * Called by the timer when lease timer interval has expired. Handles
 * state transition, and retries when T1 or T2 has expired.
 * 1. Lock interface
 * 2. Check that timer has not been removed, updated, and that we are in
 *    a valid state for the lease (BOUND, RENEWING, or REBINDING)
 * 2. In bound state, T1 expired, update T1, move to
 *    RENEWING state, and execute following renewing state code (in 3. below).
 * 3. In Renewing state, update T2.
 *    . if T2 has expired, move to rebinding state, and execute rebinding
 *      state code (in 4. below).
 *    . else if T2 has not expired:
 *       . update lease time.
 *       . If T2 half time is bigger than 60 seconds,
 *         re-initialize the timer to T2 half time.
 *       . else if T2 half time is less than 60 seconds, re-initialize the
 *         timer to T2.
 * 4. In rebinding state, update lease time.
 *   . update lease time.
 *   . If lease time has expired, move to init state.
 *   . else if Lease time has not expired:
 *       . If lease half time is bigger than 60 seconds,
 *         re-initialize the timer to lease half time.
 *       . else if lease half time is less than 60 seconds, re-initialize the
 *         timer to lease time.
 * 5. . If we moved to init state, halt the network
 *    . else update the timer for the next timeout, and send a DHCP request.
 * 6. Unlock interface
 * Parameters       meaning
 * voidPtr          pointer to boot (for Dhcp) entry
 *
 * RETURN
 * no return value
 */
static void tfDhcpLeaseTimer (ttVoidPtr voidPtr)
{
#ifdef TM_LOCK_NEEDED
    ttDeviceEntryPtr    devEntryPtr;
#endif /* TM_LOCK_NEEDED */
    ttBtEntryPtr        btEntryPtr;
    ttTimerPtr          dhcpLeaseTimerPtr;
    tt32Bit             leaseTxTimeout;
    tt32Bit             nextLeaseTxTimeout;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    tt32Bit     nwDevType ;
    int errorCode = TM_ENOERROR;
#endif     

    btEntryPtr = (ttBtEntryPtr)voidPtr;
#ifdef TM_LOCK_NEEDED
        devEntryPtr = btEntryPtr->btDevEntryPtr;
#endif /* TM_LOCK_NEEDED */    

/* If BOOT client socket descriptor open */
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    errorCode = tfGetNwTypeFromIFName(devEntryPtr->devNameArray , &nwDevType);
    if ((errorCode == TM_ENOERROR )  && (tm_context(tvBootSocketDescriptor[nwDevType]) != TM_SOCKET_ERROR))
#else    
    if (tm_context(tvBootSocketDescriptor) != TM_SOCKET_ERROR)
#endif        
    {
        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
        dhcpLeaseTimerPtr = btEntryPtr->btDhcpLeaseTimerPtr;
/*
 * and we are in bound, renewing or rebinding state.
 */
        if (    (dhcpLeaseTimerPtr != TM_TMR_NULL_PTR)
             && (btEntryPtr->btDhcpState >= TM_DHCPS_BOUND)  )
        {
/*
 * Get timer reinit flag to check whether the timer has been re-initialized
 * between the call back function and obtaining the device lock.
 * If timer has not been reinitialized:
 */
            if ( tm_timer_not_reinit(dhcpLeaseTimerPtr) )
            {
/* DHCP lease timeout */
                leaseTxTimeout = dhcpLeaseTimerPtr->tmrInitialTime;
/* Next DHCP lease timeout */
                nextLeaseTxTimeout = TM_UL(0);
/* Update leaseTime/T1/T2 */
                if (btEntryPtr->btDhcpState == TM_DHCPS_BOUND)
                {
/*
 * In bound state, T1 expired, update T1, T2, and lease time, move to
 * RENEWING state.
 */
                    btEntryPtr->btDhcpT1 = TM_UL(0);
                    btEntryPtr->btDhcpState = TM_DHCPS_RENEWING;
/* execute renewing state code below */
                }
                if (btEntryPtr->btDhcpState == TM_DHCPS_RENEWING)
                {
/* In Renewing state, update T2, and lease time  */
                    if (leaseTxTimeout >= btEntryPtr->btDhcpT2)
                    {
                        btEntryPtr->btDhcpT2 = TM_UL(0);
/* T2 expired: state transition */
                        btEntryPtr->btDhcpState = TM_DHCPS_REBINDING;
/* Execute REBINDING state code below */
                    }
                    else
                    {
/* T2 has not expired yet, no state transition */
                        btEntryPtr->btDhcpT2 -= leaseTxTimeout;
                        btEntryPtr->btDhcpLeaseTime -= leaseTxTimeout;
                        nextLeaseTxTimeout = btEntryPtr->btDhcpT2/2;
                        if ( nextLeaseTxTimeout < TM_DHCPT_MIN_TX )
                        {
                            nextLeaseTxTimeout = btEntryPtr->btDhcpT2;
                        }
                    }
                }
                if (btEntryPtr->btDhcpState == TM_DHCPS_REBINDING)
                {
/* In Rebinding state, update lease time */
                    if (leaseTxTimeout >= btEntryPtr->btDhcpLeaseTime)
                    {
/* Lease expired, move back to init state */
                        btEntryPtr->btDhcpLeaseTime = TM_UL(0);
                        btEntryPtr->btDhcpState = TM_DHCPS_INIT;
/* Execute INIT state code below */
                    }
                    else
                    {
                        btEntryPtr->btDhcpLeaseTime -= leaseTxTimeout;
                        nextLeaseTxTimeout =
                                           btEntryPtr->btDhcpLeaseTime/2;
                        if (nextLeaseTxTimeout < TM_DHCPT_MIN_TX)
                        {
                            nextLeaseTxTimeout = btEntryPtr->btDhcpLeaseTime;
                        }
                    }
                }
                if (btEntryPtr->btDhcpState == TM_DHCPS_INIT)
                {
/* Back to init state */
                    (void)tfDhcpaHalt(btEntryPtr, TM_PACKET_NULL_PTR);
                }
                else
                {
                    tm_timer_remove(btEntryPtr->btDhcpLeaseTimerPtr);
                    btEntryPtr->btDhcpLeaseTimerPtr =
                                    tfTimerAdd( tfDhcpLeaseTimer,
                                                (ttVoidPtr)btEntryPtr,
                                                nextLeaseTxTimeout,
                                                TM_TIM_AUTO );

                    (void)tfDhcpaRequest(btEntryPtr, TM_PACKET_NULL_PTR);

                }
            } /* If timer not being re-initialized */
        } /* If in bound, renewing, rebinding state */
        tm_call_unlock(&(devEntryPtr->devLockEntry));
    } /* if tvBootSocketDescriptor */
}

/*
 * tfDhcpStateMachine() function description.
 *
 * State machine main function.
 * Given a causing event, and the DHCP current state,
 * get an action procedure index and a new DHCP state from the local
 * variable array tlDhcpTransitionMatrix[][]. Transition to the new state,
 * and then call all state functions
 * corresponding to the action procedure index in the local variable
 * array tlDhcpStateFunctTable[]. If any of the
 * state functions in the list returns an error, return immediately, and do
 * not call the remaining state functions in the action procedure index list.
 *
 * Special values for action procedure index:
 * TM_DHCPA_LAST_INDEX (== TM_MATRIX_NOOP): no state function is called,
 *                                         just a DHCP state transition
 * index > TM_DHCPA_LAST_INDEX: no state function is called, no DHCP state
 *                             transition either. Return
 *                             error corresponding to index value.
 *
 *
 * Parameters  description
 * btEntryPtr  pointer to boot (for Dhcp) entry
 * packetPtr   DHCP RecvCB packet pointer to be passed to the
 *             DHCP state function. (Null for non RecvCB packet events)
 * event       Causing Event (to be used as second index in
 *             tvDhcpTransitionMatrix[][])
 *
 * Return value
 * error
 */
static int tfDhcpStateMachine (ttBtEntryPtr       btEntryPtr,
                               ttPacketPtr        packetPtr,
/* event (to be used as index in tlDhcpTransitionMatrix[][] */
                               tt8Bit             event)
{
    ttTransitionMatrixEntryPtr matrixEntryPtr;
    ttDhcpStateFunctEntryPtr   dhcpStateFunctEntryPtr;
    int                        errCode;
    tt8Bit                     curState;
    tt8Bit                     indx;

/* Current state */
    curState = btEntryPtr->btDhcpState;
/* Point to transition matrix for the current state, event pair */
    matrixEntryPtr = (ttTransitionMatrixEntryPtr)
                                     &tlDhcpTransitionMatrix[curState][event];
/* Index into state function table */
    indx = matrixEntryPtr->mtxFunctionIndex;
/* New state */
    btEntryPtr->btDhcpState = matrixEntryPtr->mtxTransition;
/* Check whether there is any function to call */
    if (indx < TM_DHCPA_LAST_INDEX)
    {
/* State function table entry pointer */
        dhcpStateFunctEntryPtr =(ttDhcpStateFunctEntryPtr)
                                                &tlDhcpStateFunctTable[indx];
/* Call all functions corresponding to indx */
        do
        {
/* Call state function */
            errCode = tm_call_state_function(dhcpStateFunctEntryPtr,
                                             btEntryPtr,
                                             packetPtr);
/* If state function returned an error */
            if (errCode != 0)
            {
/* Stop any further processing in the state machine */
                break;
            }
/* Point to next entry in state function table */
            dhcpStateFunctEntryPtr++;
        } while (dhcpStateFunctEntryPtr->dstaIndex == indx);
    }
    else
    {
/* No function to call */
        if (indx == TM_MATRIX_NOOP)
        {
/* No error. */
            errCode = TM_ENOERROR;
        }
        else
        {
/*
 * Index is coded socket error value. Retrieve system error.
 */
            errCode = tm_dhcpa_sys_err(indx);
        }
    }
    return errCode;
}

/*
 * tfDhcpRecvCB() Function Description
 * 1. Lock the interface
 * 2. Process an RecvCB packet for the DHCP client. We cannot assume
 *    any particular order in the options. Scan the option fields
 *    to get the DHCP message type and the Server ID. Check for overloaded
 *    options. If message type and server ID are valid, then start the state
 *    machine with the Message type.
 * 3. Unlock the interface.
 *
 * Parameters:
 * socketDescriptor socketDescritor of the BOOT socket opened in
 *                  tfDhcpConfig() or tfUseDhcp().
 * socketCBFlags    event flag (TM_CB_RECV always, since it is the only
 *                  flag we have registered for)
 *
 * No return value
 */
void tfDhcpRecvCB ( ttPacketPtr  packetPtr,
                    ttBtEntryPtr btEntryPtr )
{
    ttBootHeaderPtr bootHdrPtr;

/* point to packet DHCP header */
    bootHdrPtr = (ttBootHeaderPtr)packetPtr->pktLinkDataPtr;
/*
 * RFC 2131 specifies that the option length should be at least 312 bytes,
 * but since windows NT sends DHCP packets with option lengths smaller
 * than 312 bytes, we will not check on that.
 */
/* gather information from the option area */

/* check RFC2132 compliant BOOTP vendor field */
    if (bootHdrPtr->bootOptions.optMagic == TM_BOOT_MAGIC)
    {
/*
 * Scan the option for DHCP message, and server ID. We cannot assume that
 * the recvCB message TAGS are word aligned, and we cannot assume any option
 * order. If message is OK, call the state machine.
 */
        tfDhcpScanOptions( packetPtr,
                           btEntryPtr,
                           TM_DHCPA_LAST_INDEX );
    }/* RFC 2132 if */
    return;
}

/*
 * tfDhcpMsgSend function description:
 * Called whenever a DHCP message type need to be send/broadcast to a
 * server.
 * Send a DHCP Message:
 *  .  Use common routine to allocate and fill in DHCP header.
 *  .  Finish filling the DHCP header depending on the DHCP state:
 *     0. Renewing state:   DHCP message with no option.
 *                          Use leased address for Ciaddr field.
 *                          send is unicast to server Ip address.
 *     1. Rebinding state:  DHCP message with no option.
 *                          Use leased address for Ciaddr field.
 *                          send is broadcast.
 *     2. Selecting state:  DHCP message with requested IP option only if
 *                          user set a requested IP address.
 *                          Use 0 for ciaddr field.
 *                          send is broadcast.
 *     3. Rebooting state:  DHCP message with requested IP option,
 *                          parameter list option.
 *                          Use 0 for ciaddr field.
 *                          send is broadcast.
 *     4. Requesting state: DHCP message with requested IP option,
 *                          parameter list option, and server IP address
 *                          option. Note that parameter list option is
 *                          not added for a DECLINE message.
 *                          Use 0 for ciaddr field.
 *                          send is broadcast.
 *  . Add server IP option for DECLINE or RELEASE messages (rebinding
 *    or renewing states only)
 *  . Add Client Identifier option in all cases.
 * Parameters       Meaning
 * btEntryPtr       pointer to boot (for Dhcp) entry
 * timerFuncPtr     pointer to timer function to add (if any)
 * dhcpMsgPtr       Pointer to dhcp Message without end tag
 * dhcpMsgEnd       DHCP message type to send with end tag
 *
 * Return
 * TM_ENOERROR      no error
 * TM_ENOBUFS       not enough buffer to send message.
 * Other            as returned by send function.
 */
static int tfDhcpMsgSend ( ttBtEntryPtr     btEntryPtr,
                           ttTmCBFuncPtr    timerFuncPtr,
                           tt32Bit          dhcpMsgEnd)
{
    ttBootHeaderPtr bootHdrPtr;
    ttPacketPtr     packetPtr;
    tt8BitPtr       bootOptionPtr;
    ttIpAddress     destIpAddress;
    int             state;
    int             errorCode;
    tt8Bit          addServerIdOption;
    /* ULive01481062 */
    tt8Bit          vendorClassId[MAX_LEN_DHCP_OPTION60_STRING];
    const char *option60_in_offer = NULL;

    errorCode = TM_ENOERROR;
    addServerIdOption = TM_8BIT_ZERO;
		
/* Allocate and fill in a DHCP header */
    packetPtr = tfBtGetFillHeader(btEntryPtr,
                                  TM_DHCP_HEADER_SIZE,
                                  timerFuncPtr);
    if (packetPtr != TM_PACKET_NULL_PTR)
    {
        state = btEntryPtr->btDhcpState;
        bootHdrPtr = (ttBootHeaderPtr)packetPtr->pktLinkDataPtr;
        bootOptionPtr = bootHdrPtr->bootOptions.optFields;
/*
 * ciaddr already initialized to zero in tfBtGetFillHeader().
 */
/* Message is broadcast except in renewing state. */
        tm_ip_copy(TM_IP_LIMITED_BROADCAST, destIpAddress);
/* Copy DHCP message type, with END tag */
        bootHdrPtr->bootOptions.optDhcpMsg = dhcpMsgEnd;
        bootOptionPtr += 3; /* Point to end tag */
/* We will add additional options (if any) + client ID option + End tag below */
        if (    (state == TM_DHCPS_RENEWING)
             || (state == TM_DHCPS_REBINDING) )
        {
            if (btEntryPtr->btType == TM_BT_USER)
            {
/* Reset zero IP address requirement */
                packetPtr->pktFlags2 &= ~TM_PF2_ZERO_SRC_IP_ADDRESS;
            }
            if (state == TM_DHCPS_RENEWING)
            {
/*
 * In RENEWING state:
 * . send is unicast to server Ip address (set here).
 */
                tm_ip_copy(btEntryPtr->btDhcpServerId, destIpAddress);
            }
/*
 * In REBINDING state:
 * . send is broadcast (default))
 */
/*
 * In REBINDING state or RENEWING state:
 * . Use leased address for Ciaddr field (set here).
 */
            tm_ip_copy(btEntryPtr->btYiaddr, bootHdrPtr->bootCiaddr);
/*
 * In REBINDING, RENEWING state:
 * 1. if not sending a RELEASE message:
 * . DHCP message with no additional option
 * 2. Otherwise (release message):
 * . Add DHCP server ID option
 */
            if (dhcpMsgEnd == TM_DHCPRELEASE_END)
            {
/* DHCP Release Message. Add DHCP server ID option. */
                addServerIdOption = TM_8BIT_YES;
            }
        }
        else
        {
/*
 * In REQUESTING, REBOOTING, or SELECTING state
 * . send is broadcast (default) .
 * . Ciaddr is 0 (default).
 */
            if (    (state != TM_DHCPS_SELECTING)
                 || (tm_8bit_one_bit_set( btEntryPtr->btUserSetFlags,
                                          TM_BT_USER_SET_IPADDRESS )) )
            {
/*
 * In REQUESTING or REBOOTING state:
 * . DHCP message with requested IP option
 * In Selecting state
 *  . DHCP message with requested IP option only if user has set a requested
 *    IP address.
 */
/* requested IP option */
                tm_bcopy(tlDhcpRequestedIp, bootOptionPtr, 2);
                bootOptionPtr += 2;
                tm_bcopy( (tt8BitPtr)&btEntryPtr->btYiaddr,
                           bootOptionPtr,
                           TM_IP_ADDRESS_LENGTH );
                bootOptionPtr += TM_IP_ADDRESS_LENGTH;
            }
/* In SELECTING state, no parameter list option, no server ID option */
#ifdef ENABLE_LOCALISATION_SUPPORT
            if (1)
            {
/* REQUESTING, or REBOOTING state */
/*
 * In REBOOTING state:
 * DHCP message with parameter list option.
 * In REQUESTING state:
 * DHCP message with parameter list option, except when sending a
 * DECLINE message.
 */
                if (dhcpMsgEnd != TM_DHCPDECLINE_END)
                {
                    tm_bcopy(tlDhcpParameterList, bootOptionPtr,
                             sizeof(tlDhcpParameterList));
#ifdef TM_ERROR_CHECKING
                    if ( tlDhcpParameterList[1] !=
                                        (sizeof(tlDhcpParameterList) - 2) )
                    {
                        tfKernelWarning("tfDhcpMsgSend",
                      "tlDhcpParameterList size not initialized correctly\n");

/* Fix it */            /*Srini Debug DHCP not initialized parameters properly*/
                        bootOptionPtr[1] = sizeof(tlDhcpParameterList) - 2;
                    }
#endif /* TM_ERROR_CHECKING */
                    bootOptionPtr += sizeof(tlDhcpParameterList);
                }
/*
 * In REQUESTING state:
 * . Add server ID option
 * (This will also catch DECLINE messages)
 */
                if (state == TM_DHCPS_REQUESTING)
                {
                    addServerIdOption = TM_8BIT_YES;
                }
        } /* else: (REQUESTING, REBOOTING, SELECTING) */
#else
            if (state != TM_DHCPS_SELECTING)
            {
/* REQUESTING, or REBOOTING state */
/*
 * In REBOOTING state:
 * DHCP message with parameter list option.
 * In REQUESTING state:
 * DHCP message with parameter list option, except when sending a
 * DECLINE message.
 */
                if (dhcpMsgEnd != TM_DHCPDECLINE_END)
                {
                    tm_bcopy(tlDhcpParameterList, bootOptionPtr,
                             sizeof(tlDhcpParameterList));
#ifdef TM_ERROR_CHECKING
                    if ( tlDhcpParameterList[1] !=
                                        (sizeof(tlDhcpParameterList) - 2) )
                    {
                        tfKernelWarning("tfDhcpMsgSend",
                      "tlDhcpParameterList size not initialized correctly\n");

/* Fix it */
                        bootOptionPtr[1] = sizeof(tlDhcpParameterList) - 2;
                    }
#endif /* TM_ERROR_CHECKING */
                    bootOptionPtr += sizeof(tlDhcpParameterList);
                }
/*
 * In REQUESTING state:
 * . Add server ID option
 * (This will also catch DECLINE messages)
 */
                if (state == TM_DHCPS_REQUESTING)
                {
                    addServerIdOption = TM_8BIT_YES;
                }
        }
#endif
}/* else: (REQUESTING, REBOOTING, SELECTING) */
        if (addServerIdOption != TM_8BIT_ZERO)
        {
            tm_bcopy(tlDhcpServerId, bootOptionPtr, 2);
            bootOptionPtr += 2;
/* server IP address */
            tm_bcopy((tt8BitPtr)&btEntryPtr->btDhcpServerId,
                      bootOptionPtr, TM_IP_ADDRESS_LENGTH);
            bootOptionPtr += TM_IP_ADDRESS_LENGTH;
        }
        if ( tm_8bit_bits_not_set( btEntryPtr->btUserSetFlags,
                                   TM_BT_SUPPRESS_CLIENT_ID ) )
        {
/* Add the Client ID option as set in tfDhcpInit() */
            *bootOptionPtr++ = TM_DHCP_CLIENT_ID;
            *bootOptionPtr++ = btEntryPtr->btDhcpClientIdLength;
            tm_bcopy( btEntryPtr->btDhcpClientIdPtr,
                      bootOptionPtr,
                      (unsigned int)btEntryPtr->btDhcpClientIdLength );
            bootOptionPtr += (unsigned)btEntryPtr->btDhcpClientIdLength;
        }

#ifdef NORTH_AMERICAN_CABLE

        /* Insert the vendor class identifier */
        *bootOptionPtr++ = TM_DHCP_VENDOR_CLASS_ID;

        sprintf((char *)vendorClassId, "ndsLocalization:1.0:%s:%d", GetCmtsMAC(), GetCmtsUCID());
        *bootOptionPtr++ = strlen((char *)vendorClassId);
        strcpy((char *)bootOptionPtr, (char *)vendorClassId);
        bootOptionPtr += *(bootOptionPtr-1);
#endif
/*
We need to ask for vendor specific options only in case of we need
localization parameters else we dont need to send this,
Unnecesarily sending this information might result in not getting
an offer from dhcp server.
*/
/*
Fix me:- I think this shouldnt be put under localization supported
makro. This needs to put in some other makro so that projects requiring
Only localization information from server can use this.
*/
#ifdef ENABLE_LOCALISATION_SUPPORT
        *bootOptionPtr++ = TM_DHCP_VENDOR_SPECIFIC;
          *bootOptionPtr++ = 20;
          bootOptionPtr += 20;
#endif
        *bootOptionPtr++ = TM_DHCP_VENDOR_CLASS_ID;

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
        option60_in_offer = GetConfig_DhcpOption60InReqBasedOnIfaceName((char*)btEntryPtr->btDevEntryPtr->devNameArray);
#else
        /* ULive01481062 */
        option60_in_offer = GetConfig_DhcpOption60InReq();
#endif/*ENABLE_MULTI_IF_COEXISTENCE_SUPPORT*/

        if((strlen(option60_in_offer)) >= MAX_LEN_DHCP_OPTION60_STRING)
        {
            tfKernelWarning("tfDhcpMsgSend", "ERROR: length of CORE_IP_DHCP_VENDOR_CLASS_ID exceeds MAX_LEN_DHCP_OPTION60_STRING bytes\n");
        }

        (void)snprintf((char *)vendorClassId, MAX_LEN_DHCP_OPTION60_STRING, option60_in_offer);
        *bootOptionPtr++ = strlen((char *)vendorClassId);
        strcpy((char *)bootOptionPtr, (char *)vendorClassId);
        bootOptionPtr += *(bootOptionPtr-1);
        *bootOptionPtr = TM_BOOT_END_TAG;
/*
 * destination address is based on state. See above.
 */
        errorCode = tfBtSendPacket( packetPtr, destIpAddress, state);

#ifdef CDI
        /* Free the packet */
        tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
#endif
    }
    else
    {
        errorCode = TM_ENOBUFS;
    }
    return errorCode;
}



/*
 * tfDhcpaDiscover function description:
 * Called in init state, when user wants to configure the interface, or
 * when a previous server offer was nacked by the server.
 * . Broadcast a DHCP discover message. Use tfDhcpMsgSend() routine.
 *
 * Parameters       Meaning
 * btEntryPtr       pointer to boot (for Dhcp) entry
 * packetPtr        null pointer
 *
 * Return
 * TM_ENOERROR      no error
 * TM_ENOBUFS       not enough buffer to send message.
 * Other            as returned by send function.
 */
static int tm_state_function (tfDhcpaDiscover, btEntryPtr, packetPtr)
{
    int             errorCode;

    packetPtr = packetPtr;
    errorCode = tfDhcpMsgSend( btEntryPtr, tfDhcpRetryTimer,
                               TM_DHCPDISCOVER_END );
    return errorCode;
}

/*
 * tfDhcpaRequest function description:
 * Send a DHCP request:
 *  . If we have not reached the bound state yet, use an exponential
 *    backoff timer.
 *  . Use common routine to send the DHCP message request.
 *
 * Parameters       Meaning
 * btEntryPtr       pointer to boot (for Dhcp) entry
 * packetPtr        null pointer
 *
 * Return
 * TM_ENOERROR      no error
 * TM_ENOBUFS       not enough buffer to send message.
 * Other            as returned by send function.
 */
static int tm_state_function (tfDhcpaRequest, btEntryPtr, packetPtr)
{
    ttTmCBFuncPtr   retryTimerFuncPtr;
    int             state;
    int             errorCode;

    errorCode = TM_ENOERROR;
    packetPtr = packetPtr;
    state = btEntryPtr->btDhcpState;
    if ( state >= TM_DHCPS_BOUND)
    {
/* No retry timer */
        retryTimerFuncPtr = (ttTmCBFuncPtr)0;
    }
    else
    {
        retryTimerFuncPtr = tfDhcpRetryTimer;
    }
    tm_kernel_set_critical;
/* Time stamp when we send DHCP request */
    btEntryPtr->btDhcpRequestTimeStamp = tvTime;
    tm_kernel_release_critical;
    errorCode = tfDhcpMsgSend( btEntryPtr, retryTimerFuncPtr,
                               TM_DHCPREQUEST_END );
    return errorCode;
}

/*
 * tfDhcpaCollect function description:
 * Called when receiving a DHCP offer from the server, in selecting state.
 * . Retrieve offered IP address from the server.
 * . If offered IP address is not invalid,
 *     . remove the Discover retry timer,
 *     . DHCP state transition to REQUESTING
 *     . return no error to the state machine, to cause the state machine
 *       to send a DHCP request.
 * . If offered IP address is invalid, return TM_EINVAL to the state machine.
 *
 * Parameters       Meaning
 * btEntryPtr       pointer to boot (for Dhcp) entry
 * packetPtr        pointer to recvCB packet
 *
 * Return
 * TM_ENOERROR      no error, state machine can call tfDhcpaRequest
 * TM_EINVAL        Invalide offered address. Stop the state machine.
 */
static int tm_state_function(tfDhcpaCollect, btEntryPtr, packetPtr)
{
    ttBootHeaderPtr     bootHdrPtr;
    int                 errorCode;

/* Point to packet DHCP header */
    bootHdrPtr = (ttBootHeaderPtr)packetPtr->pktLinkDataPtr;
/* We use the first received offer */
    tm_ip_copy(bootHdrPtr->bootYiaddr, btEntryPtr->btYiaddr);
    if (tm_ip_not_zero(btEntryPtr->btYiaddr))
    {
/* Remove the Discover retry timer */
        tfBtRemoveRetryTimer(btEntryPtr);
/* Move to requesting state */
        btEntryPtr->btDhcpState = TM_DHCPS_REQUESTING;
/*
 * A no error return code, will cause the state machine to call
 * tfDhcpaRequest.
 */
        errorCode = TM_ENOERROR;
    }
    else
    {
/* Ignore invalid offered address */
#ifdef TM_ERROR_CHECKING
        tfKernelWarning("tfDhcpCollect", "Invalid offered IP address");
#endif /* TM_ERROR_CHECKING */
        errorCode = TM_EINVAL;
    }
    return errorCode;
}

/*
 * tfDhcpaConfigure function description:
 * Called when receiving a DHCP ACK from the server, in requesting state.
 * . Remove the retry timer.
 * . Check that the IP address is not in use, by querying the ARP table.
 * . If not in use
 *   . Retrieve all options sent by the server, checking for overloaded
 *     options.
 *   . Configure the IP address.
 *   . If the configuration of the IP address did not fail
 *     return TM_ENOERROR to the state machine, so that lease times can
 *     be recorded, and T1 and T2 timers started.
 *   . If the configuration of the IP address failed, go back to the init
 *     state, and return errorCode to the state machine to stop any further
 *     processing.
 * . If in use, send a DECLINE message, go back to
 *   the init state, and send a discover message, return error to the state
 *   machine, to stop any further processing.
 *
 * Parameters       Meaning
 * btEntryPtr       pointer to boot (for Dhcp) entry
 * packetPtr        pointer to recvCB packet
 *
 * Return
 * TM_ENOERROR      no error, state machine can call tfDhcpaLease
 * TM_EINVAL        Invalid offered address. Stop the state machine.
 */
static int tm_state_function(tfDhcpaConfigure, btEntryPtr, packetPtr)
{
    ttBootHeaderPtr     bootHdrPtr;
    ttIpAddress         bootYiaddr;
#ifdef TM_USE_AUTO_IP
    ttUserGenericUnion  dhcpParam;
#else /* TM_USE_AUTO_IP */
    ttArpMapping        arpMapping;
#endif /* TM_USE_AUTO_IP */
    int                 errorCode;

    bootHdrPtr = (ttBootHeaderPtr)packetPtr->pktLinkDataPtr;
/* Remove the Request retry timer */
    tfBtRemoveRetryTimer(btEntryPtr);
/* In case the server changed IP address on us */
    tm_ip_copy(bootHdrPtr->bootYiaddr, bootYiaddr);
    tm_ip_copy(bootYiaddr, btEntryPtr->btYiaddr);
/*
 * Extract all information from the server
 * We cannot assume that any field in the recvCB message is
 * aligned on a 4-byte boundary.
 */
    tfDhcpScanOptions( packetPtr, btEntryPtr, TM_DHCPA_CONFIGURE );
#ifdef TM_USE_AUTO_IP
    dhcpParam.genVoidParmPtr = (ttVoidPtr)btEntryPtr;
/*
 * Make sure that there is not a collision detection started on that IP
 * address
 */
    (void)tfCancelCollisionDetection(bootYiaddr);
/* Register the call back function for that IP address with the stack */
    errorCode = tfUseCollisionDetection( bootYiaddr,
                                         tfDhcpFinish, dhcpParam );
    if (errorCode == TM_ENOERROR)
    {
/* Start sending ARP probes for that IP address */
        errorCode = tfStartArpSend( packetPtr->pktDeviceEntryPtr,
                                    bootYiaddr, 0, 0, 0);
        if (errorCode != TM_ENOERROR)
        {
/* We could not start sending probles. We will not check this. */
            (void)tfCancelCollisionDetection(bootYiaddr);
/* Finish the configuration below */
            errorCode = TM_ENOERROR;
        }
        else
        {
/* Stop any further processing in the current state machine */
/* Do not finish the configuration below */
            errorCode = TM_ENOENT;
        }
    }
    else
    {
/* Found a collision in the ARP cache */
        tfDhcpDecline(btEntryPtr);
/*
 * Do not finish the configuration below, and stop any further processing
 * in the current state machine, because errorCode is non zero.
 */
    }
#else /* !TM_USE_AUTO_IP */
/* Query the ARP table for the IP address acked by the server */
    tm_ip_copy(bootYiaddr, arpMapping.arpmIpAddress);
    arpMapping.arpmCommand = TM_ARP_GET_BY_IP;
    errorCode = tfRtArpCommand(&arpMapping);
/* If entry is in the ARP table (zero error code) */
    if (errorCode == TM_ENOERROR)
    {
        tfDhcpDecline(btEntryPtr);
/* stop any further processing in the current state machine */
        errorCode = TM_EINVAL;
    }
    else
    {
/* Finish configuration below */
       errorCode = TM_ENOERROR;
    }
#endif /* TM_USE_AUTO_IP */
/* configure IP address */
    if (errorCode == TM_ENOERROR)
    {
        errorCode = tfBtFinishConfig(btEntryPtr, TM_ENOERROR);
        if (errorCode != TM_ENOERROR)
        {
/* The configuration failed. Stop DHCP and go back to the INIT state */
            tfDhcpBtStop(btEntryPtr);
            btEntryPtr->btDhcpState = TM_DHCPS_INIT;
/*
 * Stop any further processing in the current state machine, because errorCode
 * is non zero.
 */
        }
    }
/* If errorCode is zero, tfDhcpaNewLease will be called by the state machine */
    return errorCode;
}

#ifdef TM_USE_AUTO_IP
static int tfDhcpFinish ( ttUserInterface    interfaceHandle,
                          ttUserIpAddress    ipAddress,
                          int                errorCode,
                          ttUserGenericUnion dhcpParam )
{
    ttBtEntryPtr     btEntryPtr;
    ttDeviceEntryPtr devEntryPtr;

    (void)tfCancelCollisionDetection(ipAddress);
    btEntryPtr = (ttBtEntryPtr)dhcpParam.genVoidParmPtr;
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
/* Lock the device */
    tm_call_lock_wait(&(devEntryPtr->devLockEntry));
/* To let the user take a pick at the BOOT entry (tfConfGetBootEntry()) */
    if (errorCode == TM_ENOERROR)
    {
/* configure IP address */
        errorCode = tfBtFinishConfig(btEntryPtr, TM_ENOERROR);
        if (errorCode != TM_ENOERROR)
        {
/* The configuration failed. Stop DHCP and go back to the INIT state */
            tfDhcpBtStop(btEntryPtr);
            btEntryPtr->btDhcpState = TM_DHCPS_INIT;
        }
        else
        {
/* Enter the lease */
            (void)tfDhcpaNewLease(btEntryPtr, (ttPacketPtr)0);
        }
    }
    else
    {
        tfDhcpDecline(btEntryPtr);
    }
/* UnLock the device */
    tm_call_unlock(&(devEntryPtr->devLockEntry));
    return TM_ENOERROR;
}
#endif /* TM_USE_AUTO_IP */

/*
 * tfDhcpDecline function description
 */
static void tfDhcpDecline(ttBtEntryPtr btEntryPtr)
{

#ifdef TM_ERROR_CHECKING
    tfKernelWarning("tfDhcpDecline", "Declining Acked IP address");
#endif /* TM_ERROR_CHECKING */
/*
 * Send a DECLINE message to the server (in requesting state, so that
 * the ciaddr field is 0, and that the message is broadcast (since
 * we are not configured)), and that the Requested IP option is set.
 */
    btEntryPtr->btDhcpState = TM_DHCPS_REQUESTING;
    (void)tfDhcpMsgSend( btEntryPtr, (ttTmCBFuncPtr)0,
                         TM_DHCPDECLINE_END );
/* Discard previously discovered values */
    tfDhcpInit(btEntryPtr, TM_DHCP_RESTART);
/* Restart the whole process in 10 seconds */
    btEntryPtr->btDhcpState = TM_DHCPS_INIT;
    (void)tfTimerAdd( tfDhcpRestartTimer,
                      (ttVoidPtr)btEntryPtr,
                      TM_DHCP_RESTART_DELAY,
                      0 );
    return;
}

static void tfDhcpRestartTimer (ttVoidPtr voidPtr)
{
    ttBtEntryPtr btEntryPtr;
#ifdef TM_LOCK_NEEDED
    ttDeviceEntryPtr    devEntryPtr;
#endif /* TM_LOCK_NEEDED */

/*
 * Send a Discover message.
 */
    btEntryPtr = (ttBtEntryPtr)voidPtr;
#ifdef TM_LOCK_NEEDED
    devEntryPtr = btEntryPtr->btDevEntryPtr;
#endif /* TM_LOCK_NEEDED */
    tm_call_lock_wait(&(devEntryPtr->devLockEntry));
    (void)tfDhcpStateMachine( btEntryPtr,
                              TM_PACKET_NULL_PTR,
                              TM_DHCPE_SEND );
    tm_call_unlock(&(devEntryPtr->devLockEntry));
}

/*
 * tfDhcpaNewLease function description:
 * Called when receiving a DHCP ACK from the server, in BOUND, Renewing,
 * or rebinding state.
 *   . Retrieve all lease/T1/T2 options sent by the server, checking for
 *     overloaded options. Convert from seconds to milliseconds. Remove
 *     time elapsed since last Request was sent.
 *   . If Lease Time is not infinite, and T1, T2 and Lease time seem valid,
 *     start or update lease timer so that it expires in T1.
 *
 * Parameters       Meaning
 * btEntryPtr       pointer to boot (for Dhcp) entry
 * packetPtr        pointer to recvCB packet
 *
 * Return
 * TM_ENOERROR      no error
 */
static int tm_state_function(tfDhcpaNewLease, btEntryPtr, packetPtr)
{
/* point to packet DHCP header */
    ttS32Bit            timeElapsed;
    int                 errorCode;

    packetPtr = packetPtr;
    errorCode = TM_ENOERROR;
    tm_kernel_set_critical;
/* We stored tvTime when we sent DHCP request */
    timeElapsed = (ttS32Bit)(tvTime - btEntryPtr->btDhcpRequestTimeStamp);
    tm_kernel_release_critical;

/* First convert possible lease time, T1 and T2 to host byte order */
    btEntryPtr->btDhcpT1 = ntohl(btEntryPtr->btDhcpT1);
    btEntryPtr->btDhcpT2 = ntohl(btEntryPtr->btDhcpT2);
    btEntryPtr->btDhcpLeaseTime = ntohl(btEntryPtr->btDhcpLeaseTime);

/*
 * Lease, T1 and T2 sanity and default processing is designed to work
 *      with any lease time.  We don't want to be too picky.
 *      We would rather work with a DHCP server if at all possible.
 *
 *      RFC1541 specified a minimum lease time of 60 seconds. RFC2141 removed
 *      that requirement, i.e. there is no mimimum lease requirement period.
 *      But the RFC also says:
 *      "T1 MUST be earlier than T2, which, in turn, MUST be earlier than the
 *       time at which the client's lease will expire." So it would make
 *       sense to enforce a minimum lease time of 8 seconds, if the DHCP
 *       server sets the lease time to zero.
 *
 *      A maximum lease time of 49 days is enforced because we convert it to
 *      a 32 bit millisecond value for use with our timers.  Don't shorten
 *      an infinite lease! We also enforce a minimum of 60 seconds so the
 *      default T1 and T2 values make sense all though the value could be as
 *      small as 8 seconds without a problem.
 *
 *       Use default T1 (1/2 of lease time) and T2 (7/8 of lease time) as
 *       specified by the RFC 2131 if any of the following conditions exist:
 *
 *         T1 or T2 is not specified or
 *         T1 or T2 is greater than lease time or
 *         T1 is greater than T2
 *
 *       All lease time, T1 and T2 processing is done in seconds before
 *       converting to milliseconds to avoid overflow in compute 7/8ths of the
 *       lease time.
 */

    if (tm_8bit_one_bit_set(btEntryPtr->btLeaseFlags, TM_BTF_LEASE_TIME))
    {
/* Lease time is usable */
        if (btEntryPtr->btDhcpLeaseTime != TM_DHCPT_INF_LEASE_TIME)
        {
/* Enforce maximum lease time. */
            if (btEntryPtr->btDhcpLeaseTime > TM_DHCP_MAX_LEASE_TIME_SECONDS)
            {
               btEntryPtr->btDhcpLeaseTime = TM_DHCP_MAX_LEASE_TIME_SECONDS;
            }

/* Enforce minmum lease time, even for a zero lease time. */
            if (btEntryPtr->btDhcpLeaseTime < TM_DHCP_MIN_LEASE_TIME_SECONDS)
            {
/* If the DHCP server sets the lease time to zero, execute that code as well */
                btEntryPtr->btDhcpLeaseTime = TM_DHCP_MIN_LEASE_TIME_SECONDS;
            }

            if (!tm_8bit_one_bit_set(btEntryPtr->btLeaseFlags, TM_BTF_T1) ||
                !tm_8bit_one_bit_set(btEntryPtr->btLeaseFlags, TM_BTF_T2) ||
                btEntryPtr->btDhcpT1 > btEntryPtr->btDhcpLeaseTime ||
                btEntryPtr->btDhcpT2 > btEntryPtr->btDhcpLeaseTime ||
                btEntryPtr->btDhcpT1 > btEntryPtr->btDhcpT2 )
            {
/* Use RFC 2131 defaults */
                btEntryPtr->btDhcpT1 = btEntryPtr->btDhcpLeaseTime >> 1 ;
                btEntryPtr->btDhcpT2 = (btEntryPtr->btDhcpLeaseTime * 7) >> 3;
            }

/*
 * Convert T1, T2 and lease time to milliseconds and remove the already elapsed
 * time since the request was sent. Don't go negative.
 */
            if (btEntryPtr->btDhcpT1*TM_UL(1000) < (tt32Bit)timeElapsed)
            {
                btEntryPtr->btDhcpT1 = 0;
            }
            else
            {
                btEntryPtr->btDhcpT1 =
                        btEntryPtr->btDhcpT1*TM_UL(1000) - (tt32Bit)timeElapsed;
            }
            if (btEntryPtr->btDhcpT2*TM_UL(1000) < (tt32Bit)timeElapsed)
            {
                btEntryPtr->btDhcpT2 = 0;
            }
            else
            {
                btEntryPtr->btDhcpT2 =
                         btEntryPtr->btDhcpT2*TM_UL(1000) - (tt32Bit)timeElapsed;
            }
            if (btEntryPtr->btDhcpLeaseTime*TM_UL(1000) < (tt32Bit)timeElapsed)
            {
                btEntryPtr->btDhcpLeaseTime = 0;
            }
            else
            {
                btEntryPtr->btDhcpLeaseTime =
                  btEntryPtr->btDhcpLeaseTime*TM_UL(1000) - (tt32Bit)timeElapsed;
            }

            if ( btEntryPtr->btDhcpLeaseTimerPtr == TM_TMR_NULL_PTR )
            {
/* Add lease timer */
                btEntryPtr->btDhcpLeaseTimerPtr = tfTimerAdd(
                                                         tfDhcpLeaseTimer,
                                                         (ttVoidPtr)btEntryPtr,
                                                         btEntryPtr->btDhcpT1,
                                                         TM_TIM_AUTO );
            }
            else
            {
/* If lease timer has already been added, update its timeout */
                tm_timer_new_time(btEntryPtr->btDhcpLeaseTimerPtr,
                                  btEntryPtr->btDhcpT1);
            }
       }
    }
/* Reset flags for next lease renewal */
    btEntryPtr->btLeaseFlags &= ~(TM_BTF_LEASE_TIME |TM_BTF_T1 | TM_BTF_T2);

    return errorCode;
}

static int tm_state_function(tfDhcpaLease, btEntryPtr, packetPtr)
{
/* point to packet DHCP header */
    int                 errorCode;

    tfDhcpScanOptions( packetPtr,
                       btEntryPtr,
                       TM_DHCPA_LEASE );
    errorCode = tfDhcpaNewLease(btEntryPtr, packetPtr);
    return errorCode;
}

/*
 * tfDhcpaRestart function description
 * Called when receiving a NAK in selecting state, or rebooting state.
 * . Remove retry timer
 * . Return TM_ENOERROR to the state machine, to allow call to
 *   tfDhcpaDiscover
 * Parameters       Meaning
 * btEntryPtr       pointer to boot (for Dhcp) entry
 * packetPtr        pointer to recvCB packet
 *
 * Return
 * TM_ENOERROR      no error, state machine can call tfDhcpaDiscover
 */
static int tm_state_function(tfDhcpaRestart, btEntryPtr, packetPtr)
{
    packetPtr = packetPtr;
/* Discard previously discovered values */
    tfDhcpInit(btEntryPtr, TM_DHCP_RESTART);
/*
 * return no error, will cause the state machine to call
 * tfDhcpaDiscover from init state
 */
    return TM_ENOERROR;
}

/*
 * tfDhcpaHalt function description
 * Called when receiving a NAK in renewing state, or rebinding state
 * or when lease expires in rebinding state.
 * . Remove lease timer.
 * . unconfigure the interface
 * . Notify the user of the error.
 * . Return TM_ENOERROR
 * Parameters       Meaning
 * btEntryPtr       pointer to boot (for Dhcp) entry
 * packetPtr        pointer to recvCB packet
 *
 * Return
 * TM_ENOERROR      no error
 */
static int tm_state_function(tfDhcpaHalt, btEntryPtr, packetPtr)
{

    packetPtr = packetPtr;
/* Remove lease timer */
    if (btEntryPtr->btDhcpLeaseTimerPtr != TM_TMR_NULL_PTR)
    {
        tm_timer_remove(btEntryPtr->btDhcpLeaseTimerPtr);
        btEntryPtr->btDhcpLeaseTimerPtr = TM_TMR_NULL_PTR;
    }
/* Unconfigure the interface */
    if (btEntryPtr->btType == TM_BT_CONF)
    {
        (void)tfRemoveInterface(
            btEntryPtr->btDevEntryPtr, btEntryPtr->btIndex);
    }
/* Let the user know about it */
    (void)tfBtFinishConfig(btEntryPtr, TM_ETIMEDOUT);
    return TM_ENOERROR;
}

/*
 * tfDhcpaRcvInvalid function description
 * Called when receiving an invalid packet from the network for the
 * current DHCP state.
 * Give warning to the user.
 *
 * Parameters       Meaning
 * btEntryPtr       pointer to boot (for Dhcp) entry
 * packetPtr        pointer to recvCB packet
 *
 * Return
 * TM_ENOERROR      no error.
 */
static int tm_state_function(tfDhcpaRcvInvalid, btEntryPtr, packetPtr)
{

    packetPtr = packetPtr;
    btEntryPtr = btEntryPtr;
#ifdef TM_ERROR_CHECKING
    tfKernelWarning("tfDhcpaRcvInvalid", "DHCP invalid message for state");
#endif /* TM_ERROR_CHECKING */
    return TM_ENOERROR;
}

/*
 * tfDhcpaTimeout function description
 * Called when retry timer expires (in SELECTING/REQUESTING/REBOOTING state)
 * . Move back to init state.
 * . Reset retry timer pointer
 * . Let the user know that tfConfigInterface timed out.
 * Parameters       Meaning
 * btEntryPtr       pointer to boot (for Dhcp) entry
 * packetPtr        pointer to recvCB packet
 *
 * Return
 * TM_ENOERROR      no error.
 */
static int tm_state_function(tfDhcpaTimeout, btEntryPtr, packetPtr)
{

    packetPtr = packetPtr;
/* Back to init state */
    btEntryPtr->btDhcpState = TM_DHCPS_INIT;
    btEntryPtr->btRetryTimerPtr = TM_TMR_NULL_PTR;
/* Let the user know about it */
    (void)tfBtFinishConfig(btEntryPtr, TM_ETIMEDOUT);
    return TM_ENOERROR;
}

/*
 * Scan the options, and copy the options appropriate for the action, and
 * state. Look up all options, even the overloaded ones. We do not
 * assume any order in the options. This is why we have to scan all the
 * options to make sure we got the ones we need.
 * . If action is configure (TM_DHCPA_CONFIGURE), copy all the
 *   configuration parameters in the boot structure.
 * . If action is lease, copy all the lease parameters in the boot structure.
 * . If we just received the message (action == TM_DHCPA_LAST_INDEX),
 *   check on msgType, and serverID; If OK, call the state machine with
 *   the msgType mapped to event.
 */
static void tfDhcpScanOptions ( ttPacketPtr     packetPtr,
                                ttBtEntryPtr    btEntryPtr,
                                int             action )
{
    ttBootHeaderPtr     bootHdrPtr;
    tt8BitPtr           optionPtr;
    tt8BitPtr           lastOptionPtr;
    tt32Bit             leaseTime;
    ttIpAddress         dhcpServerId;
    int                 optionLength;
    int                 vendorOptionLength;
    int                 tempOptionLength;
    tt8BitPtr           vendorOptionPtr;
    tt16Bit             bootFileSize;
    tt8Bit              dhcpMsgType;
    tt8Bit              dhcpOverload;
    tt8Bit              dhcpFileOverloaded;
    tt8Bit              dhcpSnameOverloaded;
    ttSnmpTrapParms     trapAddr;
    tt8BitPtr           sinkPtr;
    tt8Bit              *buff;
    int                 i, colonCount,j;
    unsigned short      temp16;
    ttUserIpAddress     temp32;

    /* ULive01481062 */
    BOOLEAN validate_offer = FALSE ;
    tt8Bit dhcp_offer_is_valid = TM_8BIT_YES;
    
    bootHdrPtr = (ttBootHeaderPtr)packetPtr->pktLinkDataPtr;
/*
 * Scan the option for DHCP message, and server ID. We cannot assume that
 * the recvCB message TAGS are word aligned.
 */
    optionPtr = bootHdrPtr->bootOptions.optFields;
/* Allow for options bigger than 312 bytes */
    lastOptionPtr =   ((tt8BitPtr)bootHdrPtr)
                    + packetPtr->pktChainDataLength - 1;
/* Assume no server id */
    tm_ip_copy(TM_IP_ZERO, dhcpServerId);
/* assume no overload */
    dhcpFileOverloaded = TM_8BIT_ZERO;
    dhcpSnameOverloaded = TM_8BIT_ZERO;
    dhcpOverload = TM_8BIT_ZERO;
    dhcpMsgType = TM_8BIT_ZERO;
    do
    {
        if (dhcpOverload & TM_DHCP_OVERLOAD_FILE)
        {
/* Server overloads file field first */
            dhcpFileOverloaded = TM_8BIT_YES;
            dhcpOverload &= ~TM_DHCP_OVERLOAD_FILE;
            optionPtr = (tt8BitPtr)&bootHdrPtr->bootFile[0];
            lastOptionPtr =
                  (tt8BitPtr)&bootHdrPtr->bootFile[TM_BOOTFILENAME_SIZE];
        }
        else
        {
/* Server overloads sname field second */
            if (dhcpOverload & TM_DHCP_OVERLOAD_SNAME)
            {
                dhcpSnameOverloaded = TM_8BIT_YES;
                dhcpOverload &= ~TM_DHCP_OVERLOAD_SNAME;
                optionPtr = (tt8BitPtr)&bootHdrPtr->bootSname[0];
                lastOptionPtr =
                      (tt8BitPtr)&bootHdrPtr->bootSname[TM_BOOTSNAME_SIZE];
            }
        }
        while (    (*optionPtr != TM_BOOT_END_TAG)
                && (optionPtr <= lastOptionPtr) )
        {
            if (*optionPtr == TM_BOOT_PAD_TAG)
            {
/* Fixed length field */
                optionPtr++;
            }
            else
            {
/* variable length data */
                optionLength = *(optionPtr + TM_BOOT_TAGCODE_SIZE);
                switch (*optionPtr)
                {
                    case TM_DHCP_MSG_TYPE:
                        if (    (action == TM_DHCPA_LAST_INDEX)
                             && (optionLength == 1) )
                        {
                            dhcpMsgType = optionPtr[TM_BOOT_TAG_OFFSET];
                    
                            /* ULive01481062 */
                            if(dhcpMsgType == TM_DHCPOFFER)
                            {
                                validate_offer = IsOfferValidationRequired();
                                dhcp_offer_is_valid = (validate_offer == TRUE)?TM_8BIT_ZERO:TM_8BIT_YES;
                            }
                        }
/* point to next tag */
                        break;
                    case TM_DHCP_OVERLOAD:
                        if (optionLength == 1)
                        {
                            dhcpOverload = optionPtr[TM_BOOT_TAG_OFFSET];
                        }
/* point to next tag */
                        break;
                    case TM_DHCP_SERVER_ID:
/* Option Length should be 4 */
                        if (optionLength == TM_IP_ADDRESS_LENGTH)
                        {
                            tm_bcopy( &optionPtr[TM_BOOT_TAG_OFFSET],
                                      &dhcpServerId,
                                      TM_IP_ADDRESS_LENGTH );
                            if (    (    btEntryPtr->btDhcpState
                                      == TM_DHCPS_SELECTING)
                                 || (action == TM_DHCPA_CONFIGURE) )
                            {
/* Copy only if we are in the selecting phase, or configuring */
                                tm_ip_copy( dhcpServerId,
                                            btEntryPtr->btDhcpServerId );
                            }
                        }
                        break;

                        /* ULive01481062 */
                    case TM_DHCP_VENDOR_CLASS_ID:
                        if(dhcpMsgType == TM_DHCPOFFER && validate_offer == TRUE) 
                        {
                            dhcp_offer_is_valid = IsDHCPOfferValid(optionPtr, optionLength);
                        }
                        break ;
                        
                    case TM_DHCP_LEASE_TIME:
                        if (    (    (action == TM_DHCPA_LEASE)
                                  || (action == TM_DHCPA_CONFIGURE) )
                             && (optionLength == 4) )
                        {
/* Cannot assume 4-byte boundary */
                            tm_bcopy( &optionPtr[TM_BOOT_TAG_OFFSET],
                                      &leaseTime, /* in seconds */
                                      sizeof(tt32Bit));
                            btEntryPtr->btLeaseFlags |= TM_BTF_LEASE_TIME;
                            btEntryPtr->btDhcpLeaseTime = leaseTime;
                        }
                        break;
                    case TM_DHCP_RENEWAL_TIME:
                        if (    (    (action == TM_DHCPA_LEASE)
                                  || (action == TM_DHCPA_CONFIGURE) )
                             && (optionLength == 4) )
                        {
/* Cannot assume 4-byte boundary */
                            tm_bcopy( &optionPtr[TM_BOOT_TAG_OFFSET],
                                      &leaseTime, /* in seconds */
                                      sizeof(tt32Bit));
                            btEntryPtr->btLeaseFlags |= TM_BTF_T1;
                            btEntryPtr->btDhcpT1 = leaseTime;
                        }
                        break;
                    case TM_DHCP_REBINDING_TIME:
                        if (    (    (action == TM_DHCPA_LEASE)
                                  || (action == TM_DHCPA_CONFIGURE) )
                             && (optionLength == 4) )
                        {
/* Cannot assume 4-byte boundary */
                            tm_bcopy( &optionPtr[TM_BOOT_TAG_OFFSET],
/* Cannot assume 4-byte boundary */
                                      &leaseTime, /* in seconds */
                                      sizeof(tt32Bit));
                            btEntryPtr->btLeaseFlags |= TM_BTF_T2;
                            btEntryPtr->btDhcpT2 = leaseTime;
                        }
                        break;
/* TFTP server name (for TFTP download) */
                    case TM_DHCP_TFTPS_NAME:
                        if ( action == TM_DHCPA_CONFIGURE )
                        {
                            if ( (unsigned)optionLength <
                                             sizeof(btEntryPtr->btBootSname) )
                            {
                                tm_bcopy( &optionPtr[TM_BOOT_TAG_OFFSET],
                                          &btEntryPtr->btBootSname[0],
                                          optionLength);
                                btEntryPtr->btBootSname[optionLength] = '\0';
                            }
                            dhcpSnameOverloaded = TM_8BIT_YES;
                        }
                        break;
/* TFTP boot file name (for TFTP download) */
                    case TM_DHCP_BOOTF_NAME:
                        if ( action == TM_DHCPA_CONFIGURE )
                        {
                            dhcpFileOverloaded = TM_8BIT_YES;
                            if ( (unsigned)optionLength
                                        < sizeof(btEntryPtr->btBootFileName) )
                            {
                                tm_bcopy( &optionPtr[TM_BOOT_TAG_OFFSET],
                                          &btEntryPtr->btBootFileName[0],
                                          optionLength);
                                btEntryPtr->btBootFileName[optionLength] =
                                                                        '\0';
                            }
                        }
                        break;
/* TFTP boot file size (for TFTP download) */
                    case TM_BOOTFILESIZE_TAG:
/* Copy boot file size from &optionPtr[TM_BOOT_TAG_OFFSET] */
                        if (    (action == TM_DHCPA_CONFIGURE)
                             && (optionLength == 2) )
                        {
                            tm_bcopy(&optionPtr[TM_BOOT_TAG_OFFSET],
                                     &bootFileSize,
                                     sizeof(tt16Bit));
                            btEntryPtr->btBootFileSize = ntohs(bootFileSize);
                        }
                        break;
                    case TM_DOMAINSERVER_TAG: /* Domain Name Servers (BIND) */
/* copy first 2 domain name servers from &optionPtr[TM_BOOT_TAG_OFFSET] */
                        if (action == TM_DHCPA_CONFIGURE)
                        {
                            if ( optionLength >= TM_IP_ADDRESS_LENGTH )
                            {
                                tm_bcopy(&optionPtr[TM_BOOT_TAG_OFFSET],
                                         &btEntryPtr->btDns1ServerIpAddress,
                                         TM_IP_ADDRESS_LENGTH);
                            }
                            if ( optionLength >= (2 * TM_IP_ADDRESS_LENGTH) )
                            {
                                tm_bcopy(&optionPtr[TM_BOOT_TAG_OFFSET+
                                                    TM_IP_ADDRESS_LENGTH],
                                         &btEntryPtr->btDns2ServerIpAddress,
                                         TM_IP_ADDRESS_LENGTH);
                            }
                        }
                        break;
                    case TM_DOMAINNAME_TAG: /* Domain Name */
                        if (    (action == TM_DHCPA_CONFIGURE)
                             && ((unsigned)optionLength <
                                           sizeof(btEntryPtr->btDomainName)) )
                        {
                            tm_bcopy(&optionPtr[TM_BOOT_TAG_OFFSET],
                                     &btEntryPtr->btDomainName[0],
                                     optionLength);
                            btEntryPtr->btDomainName[optionLength] = '\0';
                        }
                        break;
                    case TM_SUBNETMASK_TAG: /* Subnet Mask */
/* Length should be 4 bytes */
/* copy subnet mask from &optionPtr[TM_BOOT_TAG_OFFSET], set flag */
                        if (    (action == TM_DHCPA_CONFIGURE)
                             && (optionLength == TM_IP_ADDRESS_LENGTH) )
                        {
                            tm_bcopy(&optionPtr[TM_BOOT_TAG_OFFSET],
                                     &btEntryPtr->btNetMask,
                                     TM_IP_ADDRESS_LENGTH);
                        }
                        break;
                    case TM_ROUTER_TAG: /* routers */
/* copy routing entries, set flag */
                        if (    (action == TM_DHCPA_CONFIGURE)
                             && (optionLength >= TM_IP_ADDRESS_LENGTH) )
                        {
                            tm_bcopy(&optionPtr[TM_BOOT_TAG_OFFSET],
                                     &btEntryPtr->btDefRouter,
                                     TM_IP_ADDRESS_LENGTH);
                        }
                        break;
                    case TM_IPFORWARD_TAG:
/* Enable/disable IP forwarding at the IP level (tvIpForward) */
                        if (    (action == TM_DHCPA_CONFIGURE)
                             && (optionLength == 1) )
                        {
                            tm_context(tvIpForward) =
                                                optionPtr[TM_BOOT_TAG_OFFSET];
                        }
                        break;
                    case TM_DHCP_REGION_ID :
                        if (    (action == TM_DHCPA_CONFIGURE)
                             && (optionLength == 2) )
                        {
                            tm_bcopy(&optionPtr[TM_BOOT_TAG_OFFSET],
                                     &temp16, 2);
                            btEntryPtr->btRegionId = ntohs(temp16);
                        }
                        break;

                    case TM_DHCP_NODE_GROUP_ID :
                        if (    (action == TM_DHCPA_CONFIGURE)
                             && (optionLength == NODE_GROUP_ID_LENGTH) )
                        {
                            tm_bcopy(&optionPtr[TM_BOOT_TAG_OFFSET],
                                     &btEntryPtr->btNodeGroupId,
                                     NODE_GROUP_ID_LENGTH);
                        }
                        break;

                    case TM_DHCP_FIPS_CODE :
                        if (    (action == TM_DHCPA_CONFIGURE)
                             && (!(optionLength % FIPS_CODE_LENGTH) ) )
                        {
                            if(optionLength < FIPS_CODE_LENGTH*MAX_FIPS_CODES)
                            {
                                tm_bcopy(&optionPtr[TM_BOOT_TAG_OFFSET],
                                     &btEntryPtr->btFipsCodeList,
                                     optionLength);

                                btEntryPtr->btNumFIPSCodes = optionLength / FIPS_CODE_LENGTH;
                            }
                            else
                            {
                                /* Cut off the list at a max of MAX_FIPS_CODES entries */
                                tm_bcopy(&optionPtr[TM_BOOT_TAG_OFFSET],
                                     &btEntryPtr->btFipsCodeList,
                                     FIPS_CODE_LENGTH*MAX_FIPS_CODES);

                                btEntryPtr->btNumFIPSCodes = MAX_FIPS_CODES;

                            }
                        }
                        break;

                    case TM_DHCP_OOB_CONFIG_ADDR :
                        if (    (action == TM_DHCPA_CONFIGURE)
                             && (optionLength == TM_IP_ADDRESS_LENGTH) )
                        {

                            tm_bcopy(&optionPtr[TM_BOOT_TAG_OFFSET],
                                     &temp32, TM_IP_ADDRESS_LENGTH);
                            btEntryPtr->btOOBConfigAddress = ntohl(temp32);
                        }
                        break;
                     case TM_DHCP_VENDOR_SPECIFIC:
                        vendorOptionLength = *(optionPtr+TM_BOOT_TAGCODE_SIZE);
                        vendorOptionLength = 0;
                        vendorOptionPtr = (optionPtr+TM_BOOT_TAGCODELEN_SIZE);
                        tempOptionLength = optionLength;
                        while(tempOptionLength > 0)
                        {
                            switch(*vendorOptionPtr)
                            {
                                case TM_DHCP_LOCAL_ID:
                                {
                                    ++vendorOptionPtr;
                                    vendorOptionLength = *(vendorOptionPtr);
                                    ++vendorOptionPtr;
                                    tempOptionLength--;
                                    tempOptionLength--;
                                    tempOptionLength-=vendorOptionLength;
                                    if(vendorOptionLength < 10)
                                    {
                                        tm_bcopy(vendorOptionPtr,
                                                 &btEntryPtr->btLocalID[0],
                                                 vendorOptionLength);
                                        btEntryPtr->btLocalID[vendorOptionLength] = '\0';
                                        btEntryPtr->btLocalIDLength = vendorOptionLength;
                                    }
                                    else
                                    {
                                        tfKernelWarning("trdhcp.c\t","Error Local id Size is greater then disscussed length :( \n");
                                    }
                                    vendorOptionPtr+=vendorOptionLength;

                                }
                                break;
                                case TM_DHCP_OIG_IP:
                                {
                                    ++vendorOptionPtr;
                                    vendorOptionLength = *(vendorOptionPtr);
                                    ++vendorOptionPtr;
                                    tempOptionLength--;
                                    tempOptionLength--;
                                    /*Update the OIG IP address*/

                                    memset(btEntryPtr->btServerAddress,0,TM_SERVER_ADDRESS_LENGTH_MAX);

                                    if(TM_SERVER_ADDRESS_LENGTH_MAX > vendorOptionLength)
                                    {
                                       memcpy(btEntryPtr->btServerAddress, vendorOptionPtr, vendorOptionLength);
                                       /*We dont require to terminate this will null since we have already done memset 0*/
                                    }
                                    else
                                    {
                                        tfKernelWarning("trdhcp.c\t","tfDhcpScanOptions vendorOption Lenght greater then allocated length\n");
                                    }

                                    tempOptionLength-=vendorOptionLength;
                                    vendorOptionPtr+=vendorOptionLength;

                                }
                                break;
                                default:
                                tempOptionLength = 0; /*Safety:~ To remove after testing*/
                                break; /*Not really required here*/
                            }
                        }
                        break;
                    case TM_DHCP_SNMP_TRAP_SINKS :
                        if(action == TM_DHCPA_CONFIGURE && optionLength > TM_MIN_TRAP_SINK_OPTION_LEN)
                        {
                            tempOptionLength = optionLength;
                            buff = tfKernelMalloc(optionLength);
                            if(!buff)
                            {
                                break;
                            }
                            j = 0;
                            btEntryPtr->btSnmpTrapNo = 0;

                            while(tempOptionLength > 0)
                            {

                                /* Clear the trap sink structure */
                                memset(&trapAddr, 0, sizeof(ttSnmpTrapParms));

                                /* Sanity check that the option contains 2 ':' chars */
                                colonCount = 0;
                                for(i = 0; i < optionLength; i++)
                                {
                                    if(optionPtr[i] ==  ':')
                                    {
                                        colonCount++;
                                    }
                                }
                                if(colonCount != 2)
                                {
                                    /* It didn't so ignore the option */
                                    tfKernelFree(buff);
                                    break;
                                }

                                /* format of the option is

                                    version:host:community

                                  e.g.

                                    "v1:192.168.19.1:public" */

                                /* Skip the trap version string and find the hostname */
                                    sinkPtr = optionPtr + j;

                                while(*sinkPtr != ':' && sinkPtr <= (optionPtr + optionLength + 1))
                                {
                                    sinkPtr++;
                                    j++;
                                }

                                sinkPtr++;
                                j++;
                                /* Copy the hostname/IP address out of the option string */
                                i = 0;
                                while(*sinkPtr != ':' && sinkPtr <= (optionPtr+optionLength+1))
                                {
                                    buff[i] = *sinkPtr;
                                    sinkPtr++;
                                    i++;
                                    j++;
                                }
                                buff[i] = '\0';

                                /* Community string */
                                sinkPtr++;
                                j++;
                                i = 0;
                                while(sinkPtr <= (optionPtr+optionLength+1))
                                {
                                    trapAddr.stpCommunity[i] = *sinkPtr;
                                    sinkPtr++;
                                    i++;
                                    j++;
                                }
                                trapAddr.stpCommunity[i] = '\0';
                                trapAddr.stpCommunityLen = strlen((char *)trapAddr.stpCommunity);

                                /* Set the rest of the fields to defaults */
                                trapAddr.stpDestIp = inet_addr((char *)buff);
                                trapAddr.stpSourceIp = btEntryPtr->btUserEntry.btuYiaddr;
                                    trapAddr.stpRemotePort = TM_SNMP_TRAP_DEFAULT_PORT;
                                trapAddr.stpEnterpriseNum = NDS_EMTERPRISE_NUMBER;
                                trapAddr.stpEnterpriseLen = TM_DEFAULT_ENTERPRISE_LENGTH;

                                /* Add it to the trap entry list */
                                tfAddTrapEntry (&trapAddr);
                                    /*Increase the trap entry in bootEntry*/
                                btEntryPtr->btSnmpTrapNo += 1;

                                if((j!=optionLength) && (*sinkPtr==','))
                                {
                                    tempOptionLength -=j;
                                    continue;
                                }
                                else
                                {
                                    /*This will help to break from the loop*/
                                    tempOptionLength = 0;
                                    tfKernelFree(buff);
                                }
                            }
                        }
                        break;

                    default:
                        break;
                } /* switch */
/* pass over variable data, point to next tag */
                optionPtr += optionLength + TM_BOOT_TAGCODELEN_SIZE;
            } /* else */
        } /* while */
    } /* do */
    while (dhcpOverload != TM_8BIT_ZERO);

    if (action == TM_DHCPA_CONFIGURE)
    {
        if (dhcpFileOverloaded == TM_8BIT_ZERO)
        {
            tm_bcopy( &bootHdrPtr->bootFile[0],
                      &btEntryPtr->btBootFileName[0],
                      TM_BOOTFILENAME_SIZE);
        }
        if (dhcpSnameOverloaded == TM_8BIT_ZERO)
        {
            tm_bcopy( &bootHdrPtr->bootSname[0],
                      &btEntryPtr->btBootSname[0],
                      TM_BOOTSNAME_SIZE );
        }
/* copy second phase BOOT server address (Siaddr) */
        tm_ip_copy( bootHdrPtr->bootSiaddr,
                    btEntryPtr->btBootSIpAddress );
    }
/*
 * Only valid DHCP messages are DHCPOFFER, DHCPACK, or DHCPNAK, with
 * a server ID option
 */
    if (action == TM_DHCPA_LAST_INDEX)
    {
        if (    (tm_ip_not_zero(dhcpServerId))
             && (    (dhcpMsgType == TM_DHCPOFFER)
                  || (dhcpMsgType == TM_DHCPACK)
                  || (dhcpMsgType == TM_DHCPNAK) ) )
        {
            if(dhcpMsgType == TM_DHCPOFFER)
                {
                	if(dhcp_offer_is_valid == TM_8BIT_YES)
                        {
                            (void)tfDhcpStateMachine( btEntryPtr,
                                                      packetPtr,
                                            /* Event matches msgType - 1 */
                                                      (tt8Bit)((int)dhcpMsgType - 1));
                        }
                }
            else
                {
                    (void)tfDhcpStateMachine( btEntryPtr,
                                              packetPtr,
                                    /* Event matches msgType - 1 */
                                              (tt8Bit)((int)dhcpMsgType - 1));
                }
        }
#ifdef TM_ERROR_CHECKING
        else
        {
/*
 * If dhcpMsgType is zero, then we probably received a BOOTP message, so
 * we should ignore the error.
 */
            if (dhcpMsgType != TM_8BIT_ZERO)
            {
                tfKernelWarning("tfDhcpRecvCB",
                                "invalid DHCP message for client");
            }
        }
#endif /* TM_ERROR_CHECKING */
    }
    return;
}


/* ULive01481062 */
/*************************************************************************************
 *
 *  Function Name : IsDHCPOfferValid
 *  Description   : This function determines if the DHCP OFFER is valid
 *  Parameters  : IN : Current DHCP message's Option 60, Length of option 60
 *
 *  Returns       :  OK                  - TM_8BIT_YES
 *                      NOT_OK           - TM_8BIT_ZERO
 *
 *************************************************************************************/
static tt8Bit IsDHCPOfferValid(tt8BitPtr ptrOption60, int optionLength)
{
    tt8Bit vendorClassId[MAX_LEN_DHCP_OPTION60_STRING] = {0, } ;
    tt8Bit retStatus = TM_8BIT_ZERO;
    
    if(ExtractOption60(ptrOption60, optionLength, vendorClassId) == OK)
    {
        retStatus = IsVendorClassIdEqual(vendorClassId, GetConfig_DhcpOption60InOffer()) ;
    }

    return retStatus ;
}


/*************************************************************************************
 *  Function Name : ExtractOption60
 *  Description   : This function extracts the option 60 from the DHCP OFFER
 *  Parameters  : IN : Current DHCP message's Option 60, Length of option 60
 *                       OUT : vendorClassId
 *
 *  Returns       :  OK                  - OK
 *                      NOT_OK           - NOT_OK
 *************************************************************************************/
static int ExtractOption60(tt8BitPtr ptrOption60, int optionLength, tt8BitPtr vendorClassId)
{
    int retStatus = NOT_OK;

    if(optionLength < MAX_LEN_DHCP_OPTION60_STRING)
    {

        memcpy(vendorClassId, ptrOption60+TM_BOOT_TAG_OFFSET, optionLength) ;
        *(vendorClassId+optionLength) = '\0' ;

        retStatus = OK ;
    }

    return retStatus ;
}


/*************************************************************************************
 *  Function Name : IsVendorClassIdEqual
 *  Description   : This function determines if the vendor_class_id in the current DHCP OFFER is same as that configured in defines
 *  Parameters  : IN : vendorClassId_option : vendor_class_id from the current DHCP OFFER
 *                       IN : vendorClassId_configured : vendor_class_id from defines
 *
 *  Returns       :  OK                  - TM_8BIT_YES
 *                      NOT_OK           - TM_8BIT_ZERO
 *************************************************************************************/
static tt8Bit IsVendorClassIdEqual(tt8BitPtr vendorClassId_option, tt8BitPtr vendorClassId_configured)
{
    tt8Bit retStatus = TM_8BIT_ZERO ;
    
    if(strcmp(vendorClassId_option, vendorClassId_configured) == 0)
    {
        retStatus = TM_8BIT_YES;
    }

    return retStatus ;
}


/*
 * tfDhcpInit function description
 * . Called from tfDhcpStart() with the TM_DHCP_START flag.
 * . called from tfDhcpDecline() (when we found a conflict) or
 *   from tfDhcpaRestart() (when we got a NAK) with the TM_DHCP_RESTART flag
 * . If flag is RESTART, make sure that we do not use the user requested
 *   IP address, and discard the previously discovered values.
 * . Initialize the Client ID option (from the user, or using our own if
 *   user has not set one.)
 * . Initialize the requested IP address, if set by the user (and not
 *   reset by us.)
 *
 */
static void tfDhcpInit (ttBtEntryPtr btEntryPtr, int flag)
{
    ttDeviceEntryPtr devEntryPtr;

    if (flag == TM_DHCP_RESTART)
    {
/* Discard previously discovered values */
        tm_bzero(&btEntryPtr->btUserEntry, sizeof(ttUserBtEntry));
/* Free the timer */
        tfBtRemoveRetryTimer(btEntryPtr);
/* Do not use requested user IP address, since it was declined/NAKed */
        btEntryPtr->btUserSetFlags &= ~TM_BT_USER_SET_IPADDRESS;
    }
/* Initialize the client ID option */
    if ( tm_8bit_one_bit_set( btEntryPtr->btUserSetFlags,
                              TM_BT_USER_SET_CLIENTID ) )
    {
        tm_bcopy(btEntryPtr->btUserSetDhcpClientIdPtr,
                 btEntryPtr->btDhcpClientIdPtr,
                 (unsigned int)btEntryPtr->btUserSetDhcpClientIdLength);
        btEntryPtr->btDhcpClientIdLength =
                                btEntryPtr->btUserSetDhcpClientIdLength;
    }
    else
    {
        if ( tm_8bit_bits_not_set( btEntryPtr->btUserSetFlags,
                                   TM_BT_SUPPRESS_CLIENT_ID ) )
        {
/*
    This piece of code is not required for most of the boxes.
    As of now this is just commented with a dummy makro so that
    if required latter this can be enabled.

    Reason for change In Brief:-
    Some of the dhcp servers gives ip address based on client id,
    adding index to dhcp client id makes it different from one
    sent by dhcp client in linux. We are adding IFtype and index
    to mac address. This changes the client ID from the one sent
    by LINUX dhcp client. Thus we end up getting different IP,
    when we use linux DHCP client and Core DHCP client.

    This changes makes box to behave almost similiar to that of linux clients.

*/
#ifdef ADD_IF_TYPE_AND_INDEX_TO_DHCP_CLIENT_ID
/* Use the hardware address + btType + btIndex */
            btEntryPtr->btDhcpClientIdPtr[0] = TM_8BIT_ZERO; /* Hardware type */
            devEntryPtr = btEntryPtr->btDevEntryPtr;
/* Add the harware address */
            tm_bcopy(devEntryPtr->devPhysAddrArr,
                 &btEntryPtr->btDhcpClientIdPtr[1],
                 TM_ETHER_ADDRESS_LENGTH);
/* ADD the type (BT_CONF, or BT_USER) */
            btEntryPtr->btDhcpClientIdPtr[TM_ETHER_ADDRESS_LENGTH + 1] =
                    btEntryPtr->btType;
/* ADD the index */
            btEntryPtr->btDhcpClientIdPtr[TM_ETHER_ADDRESS_LENGTH + 2] =
                    btEntryPtr->btIndex;
            btEntryPtr->btDhcpClientIdLength =
                                        (tt8Bit)(TM_ETHER_ADDRESS_LENGTH + 3);
#else
/* Use the hardware address only in this case client_id =
    hardware type according to RFC ARP + Mac address*/
/*
    Fix me :- I think hardware type should be configurable code.
    Latter if we add wifi cards it would sending hardware type
    ethernet again
*/

            btEntryPtr->btDhcpClientIdPtr[0] = TM_8BIT_YES; /* Hardware type */
            devEntryPtr = btEntryPtr->btDevEntryPtr;
/* Add the harware address */

            tm_bcopy(devEntryPtr->devPhysAddrArr,
                            &btEntryPtr->btDhcpClientIdPtr[1],
                                             TM_ETHER_ADDRESS_LENGTH);

            btEntryPtr->btDhcpClientIdLength =
                                                    (tt8Bit)(TM_ETHER_ADDRESS_LENGTH+1);
#endif
        }
    }
/* Initialize the Requested IP address */
    if ( tm_8bit_one_bit_set( btEntryPtr->btUserSetFlags,
                              TM_BT_USER_SET_IPADDRESS ) )
    {
        tm_ip_copy(btEntryPtr->btUserSetDhcpIpAddress, btEntryPtr->btYiaddr);
    }
}
/*****************************************************************************
 *  Function Name : tfDhcpGetOptionData
 *  Description   : This function is used for getting the private parameters
 *                  received using dhcp.
 *
 *  Parameters    : Param 1 : int option - Indicates the private option interested
 *
 *                  Param2  : int vendor_specific_option - If the option is vendor
 *                            specific, then this field would indicate the option
 *                            inside the vendor specic option data.
 *
 *                  Param 3 : void * option_data - Place holder to copy dhcp option
 *
 *                  Param 4 : ULONG *option_data_len
 *                            input/output parameter
 *                            specifies number of bytes specified by user as input
 *                            specifies number of bytes copied or received by dhcp
 *
 *  Changes       :
 *  Returns       : TM_ENOERROR - success
 *                : Positive return value indicates failure
 *
******************************************************************************/
int tfDhcpGetOptionData(int option, int vendor_specific_option, void *option_data, unsigned int *option_data_len)
{
    ttUserInterface if_handle;
    ttUserBtEntryPtr boot_entry;
    int return_status = 1;

    if((if_handle = (ttUserInterface)GetEthernetIfHandle()) != NULL)
    {
        return_status = TM_ENOERROR;
    }

    if(TM_ENOERROR == return_status)
    {
        boot_entry = tfConfGetBootEntry(if_handle, 0);

        if(boot_entry)
        {
            switch(option)
            {
                case TM_DHCP_PARAM_DOMAIN_NAME:
                {
                    unsigned short domain_str_len=0;

                    /* Request for Domain Name information. */
                    domain_str_len = (unsigned short)strlen((char *)boot_entry->btuDomainName);

                    /* Check the allocated memory. */
                    if(domain_str_len >0)
                    {
                        if(domain_str_len <= *option_data_len)
                        {
                            memcpy(option_data, boot_entry->btuDomainName, domain_str_len);
                            *option_data_len = domain_str_len;
                        }
                        else
                        {
                            TRECK_MSG((CORE_SEVERITY_NONE,
                                              INS_FILE_LINE,
                                              "tfDhcpGetOptionData",
                                              "Domain Name String Length is %d - Allocated is - %d\n",domain_str_len,*option_data_len));
                            return_status = 1;
                        }
                     }
                     else
                     {
                          TRECK_MSG((CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            "tfDhcpGetOptionData",
                                            "Domain Name not present in boot entry"));

                          return_status = 1;
                     }
                }
                break;
                case TM_DHCP_VENDOR_SPECIFIC:
                {
                    return_status = tfDhcpGetVendorSpecificOptionData(vendor_specific_option, option_data, option_data_len);
                }
                break;
                default:
                    return_status = 1;
                    break;
              }
        }
        else
        {
            return_status = 1;
        }
    }

    return return_status;

}
/*****************************************************************************
 *  Function Name : tfDhcpGetVendorSpecificOptionData
 *  Description   : This function is used for getting the private parameters
 *                  received using dhcp.
 *
 *  Parameters    : Param 1 : int option - Indicates the private option interested

 *                  Param 2 : void * option_data - Place holder to copy dhcp option
 *
 *                  Param 4 : ULONG *option_data_len
 *                            input/output parameter
 *                            specifies number of bytes specified by user as input
 *                            specifies number of bytes copied or received by dhcp
 *
 *  Changes       :
 *  Returns       : TM_ENOERROR - success
 *                : Positive return value indicates failure
 *
******************************************************************************/
static int tfDhcpGetVendorSpecificOptionData(int option, void *option_data, unsigned int *option_data_len)
{
    ttUserInterface if_handle;
    ttUserBtEntryPtr boot_entry;
    int return_status = 1;

    if((if_handle = (ttUserInterface)GetEthernetIfHandle()) != NULL)
    {
        return_status = TM_ENOERROR;
    }

    if(TM_ENOERROR == return_status)
    {
        boot_entry = tfConfGetBootEntry(if_handle, 0);

        if(boot_entry)
        {
            switch(option)
            {
                case TM_DHCP_LOCAL_ID:
                {
                    if(boot_entry->btuLocaleIdLength > 0)
                    {
                        if((NULL != option_data_len) &&
                           (boot_entry->btuLocaleIdLength < *option_data_len)
                           && (NULL != option_data))
                        {
                            memcpy(option_data,(void *)&(boot_entry->btuLocaleID[0]),
                                          boot_entry->btuLocaleIdLength);
                            *option_data_len = boot_entry->btuLocaleIdLength;
                        }
                        else
                        {
                            TRECK_MSG((CORE_SEVERITY_WARNING,
                                              INS_FILE_LINE,
                                              "tfDhcpGetVendorSpecificOptionData",
                                              "Unable to fill option buffer for Locale ID\n"));

                            return_status = 1;
                        }
                    }
                    else
                    {
                            TRECK_MSG((CORE_SEVERITY_NONE,
                                              INS_FILE_LINE,
                                              "tfDhcpGetVendorSpecificOptionData",
                                              "Local ID not present in boot_entry\n"));
                            return_status = 1;
                    }
                }
                break;
               case TM_DHCP_OIG_IP:
               {
                    unsigned short str_len = 0;

                    str_len  = (unsigned short)strlen((char *)boot_entry->btuServerAddress);

                    if(str_len > 0)
                    {
                        /* Check the allocated memory. */
                        if(str_len <= *option_data_len)
                        {
                             memcpy(option_data,boot_entry->btuServerAddress,str_len);
                             *option_data_len = str_len;
                        }
                        else
                        {
                            TRECK_MSG((CORE_SEVERITY_WARNING,
                                              INS_FILE_LINE,
                                              "tfDhcpGetVendorSpecificOptionData",
                                              "Unable to fill option buffer for OIG IP\n"));

                            return_status = 1;
                        }
                    }
                    else
                    {
                            TRECK_MSG((CORE_SEVERITY_NONE,
                                              INS_FILE_LINE,
                                              "tfDhcpGetVendorSpecificOptionData",
                                              "OIG IP not present in boot entry\n"));

                            return_status = 1;
                    }
               }
               break;
               case TM_DHCP_OIG_PORT:
               {
                    unsigned short portLen = 0;

                    portLen = (unsigned short)strlen((char *)boot_entry->btuServerPort);

                    if(portLen > 0)
                    {
                        /* Check the allocated memory. */
                        if(portLen <= *option_data_len)
                        {
                             memcpy(option_data,boot_entry->btuServerPort,portLen);
                             return_status = TM_ENOERROR;
                             *option_data_len = portLen;
                        }
                        else
                        {
                              TRECK_MSG((CORE_SEVERITY_NONE,
                                                  INS_FILE_LINE,
                                                  "tfDhcpGetVendorSpecificOptionData",
                                                  "Unable to fill option buffer for OIG Port\n"));
                             return_status = 1;
                        }
                    }
                    else
                    {
                            TRECK_MSG((CORE_SEVERITY_NONE,
                                              INS_FILE_LINE,
                                              "tfDhcpGetVendorSpecificOptionData",
                                              "OIG Port not present in boot entry\n"));

                             return_status = 1;
                    }
                }
                break;
                default:
                    return_status = 1;
                    break;
              }
        }
        else
        {
            return_status = 1;
        }
    }

    return return_status;

}


/*****************************************************************************
 *  Function Name : tfDhcpGetPrivateParam
 *  Description   : This function is used for getting the private parameters
 *                  received using dhcp.
 *
 *  Parameters    : Param 1 : int option - Indicates the private option interested

 *                  Param 2 : void * option_buffer - Place holder to copy dhcp option
 *
 *                  Param 4 : ULONG *option_buffer_length
 *                            input/output parameter
 *                            specifies number of bytes specified by user as input
 *                            specifies number of bytes copied or received by dhcp
 *
 *  Changes       :
 *  Returns       : TM_ENOERROR - success
 *                : Positive return value indicates failure
 *
******************************************************************************/
static int tfDhcpGetPrivateParam(int option, void *option_buffer, unsigned int *option_buffer_length)
{
    ttUserInterface if_handle;
    ttUserBtEntryPtr boot_entry;
    int return_status = 1;

    if((if_handle = (ttUserInterface)GetEthernetIfHandle()) != NULL)
    {
        return_status = TM_ENOERROR;
    }

    if(TM_ENOERROR == return_status)
    {
        boot_entry = tfConfGetBootEntry(if_handle, 0);

        if(boot_entry)
        {
            switch(option)
            {
                case TM_DHCP_LOCAL_ID:
                {
                    if((NULL != option_buffer_length) &&
                       (sizeof(unsigned short) < *option_buffer_length)
                       && (NULL != option_buffer))
                    {
                        memcpy(option_buffer,(void *)&(boot_entry->btuLocaleID),
                               boot_entry->btuLocaleIdLength);
                        *option_buffer_length = boot_entry->btuLocaleIdLength;
                    }
                    else
                    {
                        CoreDebug("NUGetDHCPPrivateParameter Unable to fill option buffer for parameter 224\n");
                        return_status = 1;
                    }
                }
                break;
               case TM_DHCP_OIG_IP:
               {
                    unsigned short str_len = 0;

                    str_len  = strlen((char *)boot_entry->btuServerAddress);

                    /* Check the allocated memory. */
                    if(str_len <= *option_buffer_length)
                    {
                                memcpy(option_buffer,boot_entry->btuServerAddress,str_len);
                                *option_buffer_length = str_len;
                    }
                    else
                    {
                        return_status = 1;
                    }
               }
               break;
               case TM_DHCP_OIG_PORT:
               {
                    unsigned short portLen = 0;

                    portLen = strlen((char *)boot_entry->btuServerPort);

                    /* Check the allocated memory. */
                    if(portLen <= *option_buffer_length)
                    {
                                memcpy(option_buffer,boot_entry->btuServerPort,portLen);
                                return_status = TM_ENOERROR;
                                *option_buffer_length = portLen;
                    }
                    else
                    {
                                return_status = 1;
                    }
                }
                break;
                case TM_DHCP_PARAM_DOMAIN_NAME:
                {
                    unsigned short domain_str_len=0;

                    /* Request for Domain Name information. */
                    domain_str_len = strlen((char *)boot_entry->btuDomainName);

                    /* Check the allocated memory. */
                    if(domain_str_len >0)
                    {
                        if(domain_str_len <= *option_buffer_length)
                        {
                            memcpy(option_buffer,boot_entry->btuDomainName,domain_str_len);
                            *option_buffer_length = domain_str_len;
                        }
                        else
                        {
                            CoreDebug("Domain Name String Length is %d - Allocated is - %d\n",domain_str_len,*option_buffer_length);
                                    return_status = 1;
                        }
                    }
                }
                break;
                default:
                    return_status = 1;
                    break;
              }
        }
        else
        {
            return_status = 1;
        }
    }

    return return_status;

}


#ifdef TM_MOBILE_IP4
/*
 * tfDhcpRenewTimer function description
 * Called when a DHCP request sent to renew a lease (from tfDhcpRenewLease)
 * times out.  This routine will either retransmit a REQUEST or will notify
 * the user that the lease renewal has timed out.
 *
 * Return
 * None
 *
 */
static void tfDhcpRenewTimer (ttVoidPtr voidPtr)
{
    ttTimerPtr         dhcpRenewTimerPtr;
    ttDeviceEntryPtr   devEntryPtr;
    ttBtEntryPtr       btEntryPtr;
    ttDevNotifyFuncPtr notifyFuncPtr;

    btEntryPtr = (ttBtEntryPtr)voidPtr;
    devEntryPtr = btEntryPtr->btDevEntryPtr;
    tm_call_lock_wait(&(devEntryPtr->devLockEntry));

    dhcpRenewTimerPtr = btEntryPtr->btDhcpRenewTimerPtr;
    if (btEntryPtr->btDhcpState == TM_DHCPS_RENEWING)
    {
        if (btEntryPtr->btDhcpRenewRetries > 1)
        {
/* Retransmit DHCP REQUEST */
            btEntryPtr->btDhcpRenewRetries--;
            btEntryPtr->btDhcpRenewTimerPtr =
                tfTimerAdd( tfDhcpRenewTimer,
                            (ttVoidPtr)btEntryPtr,
                            dhcpRenewTimerPtr->tmrInitialTime,
                            0 );

            (void)tfDhcpaRequest(btEntryPtr, TM_PACKET_NULL_PTR);
        }
        else
        {
/* No retries left - notify user that lease renewal has timed out */
                notifyFuncPtr = devEntryPtr->devNotifyFuncPtr;
                tm_call_unlock(&(devEntryPtr->devLockEntry));
                (*(notifyFuncPtr))( (ttUserInterface)devEntryPtr,
                                    TM_EHOSTDOWN);
                tm_call_lock_wait(&(devEntryPtr->devLockEntry));
                btEntryPtr->btDhcpRenewTimerPtr = TM_TMR_NULL_PTR;
        }
    }
    else
    {
/* DHCP lease has been renewed - remove timer */
        btEntryPtr->btDhcpRenewTimerPtr = TM_TMR_NULL_PTR;
    }

    tm_call_unlock(&(devEntryPtr->devLockEntry));
}

/*
 * tfDhcpRenewLease function description
 * Forces DCHP to renew the lease for a particular address.
 * . Get boot entry for interface/mhome.
 *
 *
 * Return
 * TM_ENOERROR      No error.
 * TM_EINVAL        No DHCP boot entry found for this interface/mhome.
 * TM_EPERM         Can't renew lease because no lease has been obtained.
 * TM_EALREADY      Lease renewal already in progress
 */
int tfDhcpRenewLease(ttUserInterface interfaceHandle,
                     int             mHomeIndex,
                     ttUser32Bit     timeoutMilliSecs,
                     unsigned char   retries)
{
    ttDeviceEntryPtr devEntryPtr;
    ttBtEntryPtr     btEntryPtr;
    int              errorCode;
    tt8Bit           dhcpState;

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    tm_call_lock_wait(&(devEntryPtr->devLockEntry));
/* Get boot entry for interface/mhome. */
    btEntryPtr = tfBtMap( devEntryPtr,
                           mHomeIndex,
                           TM_BT_CONF );

    errorCode = TM_ENOERROR;
    if (btEntryPtr != (ttBtEntryPtr) 0)
    {

        dhcpState = btEntryPtr->btDhcpState;

/* No lease has been obtained yet */
        if ( (dhcpState != TM_DHCPS_BOUND) &&
             (dhcpState != TM_DHCPS_RENEWING) )
        {
            errorCode = TM_EPERM;
        }

/* Renewal already in progress */
        if ( btEntryPtr->btDhcpRenewTimerPtr != TM_TMR_NULL_PTR )
        {
            errorCode = TM_EALREADY;
        }

        if ( errorCode == TM_ENOERROR )
        {
/*
 * This flags needs to be set for the IP layer to receive DHCP packets;
 * it was previously cleared by tfStartDevice.
 */
            devEntryPtr->devFlag |= TM_DEV_IP_DHCP;

            btEntryPtr->btDhcpRenewRetries = retries;
            btEntryPtr->btDhcpRenewTimerPtr =
                        tfTimerAdd( tfDhcpRenewTimer,
                                    (ttVoidPtr)btEntryPtr,
                                    timeoutMilliSecs,
                                    0 );

            btEntryPtr->btDhcpState = TM_DHCPS_RENEWING;

/* Send first DHCP REQUEST */
            (void)tfDhcpaRequest(btEntryPtr, TM_PACKET_NULL_PTR);
        }
    }
    else
    {
/* No boot entry */
        errorCode = TM_EINVAL;
    }

    tm_call_unlock(&(devEntryPtr->devLockEntry));

    return errorCode;
}

#endif /* TM_MOBILE_IP4 */
