/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  MIB-II groups structs and SNMPv2 branch definitions
 * Filename:     trmib.h
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:22  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 
/***********************************************************
    Copyright 1988, 1989 by Carnegie Mellon University

                      All Rights Reserved

Permission to use, copy, modify, and distribute this software and its 
documentation for any purpose and without fee is hereby granted, 
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in 
supporting documentation, and that the name of CMU not be
used in advertising or publicity pertaining to distribution of the
software without specific, written prior permission.  

CMU DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING
ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL
CMU BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR
ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS
SOFTWARE.
******************************************************************/

#ifndef _TRMIB_H_
#define _TRMIB_H_

#ifdef __cplusplus
extern "C" {
#endif

/* extern unsigned long time_mib; */

typedef struct tsMibSystem
{
    oid sysVersionId[16 * sizeof (oid)];    /* OBJECT IDENTIFIER of system */
    unsigned long sysUpTime;                /* Uptime in 100/s of a second */
    unsigned short sysServices;
    short sysPad1;
    char sysVersionDescription[((MAX_STRING_LEN + 3) / 4) * 4];
    char sysContact[((MAX_STRING_LEN + 3) / 4) * 4];
    char sysName[((MAX_STRING_LEN + 3) / 4) * 4];
    char sysLocation[((MAX_STRING_LEN + 3) / 4) * 4];
    unsigned char sysVersionIdLen;          /* length of sysVersionId */

    unsigned long sysORLastChange;

    char sysPad2[3];
} ttMibSystem;

typedef struct tsMibSysor
{
int sysOrindex;
oid sysOrid[16 * sizeof(oid)];
int sysOridLen;
char sysOrdescription[((MAX_STRING_LEN + 3) / 4) * 4];
unsigned long sysOruptime;
} ttMibSysor;



typedef struct tsMibInterface
{
    long ifNumber;              /* number of interfaces */
} ttMibInterface;

typedef struct tsMibIfEntry
{
    long ifIndex;               /* index of this interface  */
    long ifType;                /* network type of device   */
    long ifMtu;                 /* size of largest packet in bytes  */
    unsigned long ifSpeed;      /* bandwidth in bits/sec    */
    long ifAdminStatus;         /* desired state of interface */
    long ifOperStatus;          /* current operational status */
    unsigned long ifLastChange; /* sysUpTime when current state entered */
    unsigned long ifInOctets;   /* number of octets received on interface */
    unsigned long ifInUcastPkts;    /* number of unicast packets delivered */
    unsigned long ifInNUcastPkts;   /* number of broadcasts or multicasts */
    unsigned long ifInDiscards; /* packets discarded with no error */
    unsigned long ifInErrors;   /* number of packets containing errors */
    unsigned long ifInUnknownProtos;/* packets with unknown protocol */
    unsigned long ifOutOctets;  /* number of octets transmitted */
    unsigned long ifOutUcastPkts;   /* number of unicast packets sent */
    unsigned long ifOutNUcastPkts;  /* number of broadcast/multicast pkts */
    unsigned long ifOutDiscards;    /* packets discarded with no error */
    unsigned long ifOutErrors;  /* number of pkts discarded with an error */
    unsigned long ifOutQLen;    /* number of packets in output queue */
    char ifDescr[32];           /* english description of interface */
    unsigned char ifPhysAddress[11];/* interface's address */
    unsigned char PhysAddrLen;  /* length of physAddr */
} ttMibIfEntry;

typedef struct tsMibAtEntry
{
    long atIfIndex;             /* interface on which this entry maps */
    unsigned long atNetAddress; /* IP address of physical address */
    unsigned char atPhysAddress[11];/* physical address of destination */
    unsigned char PhysAddressLen;   /* length of atPhysAddress */
} ttMibAtEntry;

typedef struct tsMibIp
{
    long ipForwarding;          /* 1 if gateway, 2 if host */
    long ipDefaultTTL;          /* default TTL for pkts originating here */
    unsigned long ipInReceives; /* IP packets received from interfaces */
    unsigned long ipInHdrErrors;    /* pkts discarded due to header errors */
    unsigned long ipInAddrErrors;   /* pkts discarded due to bad address */
    unsigned long ipForwDatagrams;  /* pkts forwarded through this entity */
    unsigned long ipInUnknownProtos;/* local-addressed pkts unknown proto */
    unsigned long ipInDiscards; /* number of error-free packets discarded */
    unsigned long ipInDelivers; /* datagrams delivered to upper level */
    unsigned long ipOutRequests;    /* IP datagrams originating locally */
    unsigned long ipOutDiscards;    /* error-free output IP pkts discarded */
    unsigned long ipOutNoRoutes;    /* IP pkts discarded due to no route */
    long ipReasmTimeout;        /* seconds fragment held for reassembly */
    unsigned long ipReasmReqds; /* of fragments needing reassembly (here) */
    unsigned long ipReasmOKs;   /* number of fragments reassembled */
    unsigned long ipReasmFails; /* number of failures in IP reassembly */
    unsigned long ipFragOKs;    /* number of datagrams fragmented here */
    unsigned long ipFragFails;  /* no. pkts unable to be fragmented here */
    unsigned long ipFragCreates;    /* number of IP fragments created here */
    unsigned long ipRoutingDiscards;
} ttMibIp;

typedef struct tsMibIpAddrEntry
{
    unsigned long ipAdEntAddr;  /* IP address of this entry */
    long ipAdEntIfIndex;        /* IF for this entry */
    unsigned long ipAdEntNetMask;   /* subnet mask of this entry */
    long ipAdEntBcastAddr;      /* read the MIB for this one */
} ttMibIpAddrEntry;

typedef struct tsMibIpRouteEntry
{
    unsigned long ipRouteDest;  /* destination IP addr for this route */
    long ipRouteIfIndex;        /* index of local IF for this route */
    long ipRouteMetric1;        /* Primary routing metric */
    long ipRouteMetric2;        /* Alternate routing metric */
    long ipRouteMetric3;        /* Alternate routing metric */
    long ipRouteMetric4;        /* Alternate routing metric */
    unsigned long ipRouteNextHop;   /* IP addr of next hop */
    long ipRouteType;           /* Type of this route */
    long ipRouteProto;          /* How this route was learned */
    long ipRouteAge;            /* seconds since updating this route */
} ttMibIpRouteEntry;

typedef struct tsMibIcmp
{
    unsigned long icmpInMsgs;   /* Total of ICMP msgs received */
    unsigned long icmpInErrors; /* Total of ICMP msgs received with errors */
    unsigned long icmpInDestUnreachs;
    unsigned long icmpInTimeExcds;
    unsigned long icmpInParmProbs;
    unsigned long icmpInSrcQuenchs;
    unsigned long icmpInRedirects;
    unsigned long icmpInEchos;
    unsigned long icmpInEchoReps;
    unsigned long icmpInTimestamps;
    unsigned long icmpInTimestampReps;
    unsigned long icmpInAddrMasks;
    unsigned long icmpInAddrMaskReps;
    unsigned long icmpOutMsgs;
    unsigned long icmpOutErrors;
    unsigned long icmpOutDestUnreachs;
    unsigned long icmpOutTimeExcds;
    unsigned long icmpOutParmProbs;
    unsigned long icmpOutSrcQuenchs;
    unsigned long icmpOutRedirects;
    unsigned long icmpOutEchos;
    unsigned long icmpOutEchoReps;
    unsigned long icmpOutTimestamps;
    unsigned long icmpOutTimestampReps;
    unsigned long icmpOutAddrMasks;
    unsigned long icmpOutAddrMaskReps;
} ttMibIcmp;

typedef struct tsMibTcp
{
    long tcpRtoAlgorithm;       /* retransmission timeout algorithm */
    long tcpRtoMin;             /* minimum retransmission timeout (mS) */
    long tcpRtoMax;             /* maximum retransmission timeout (mS) */
    long tcpMaxConn;            /* maximum tcp connections possible */
    unsigned long tcpActiveOpens;   /* SYN-SENT -> CLOSED transitions */
    unsigned long tcpPassiveOpens;  /* SYN-RCVD -> LISTEN transitions */
    unsigned long tcpAttemptFails;  /* failed connection attempts */
    unsigned long tcpEstabResets;   /* (ESTABLISHED,CLOSE-WAIT) -> CLOSED */
    unsigned long tcpCurrEstab; /* ESTABLISHED or CLOSE-WAIT state */
    unsigned long tcpInSegs;    /* number of segments received */
    unsigned long tcpOutSegs;   /* number of segments sent */
    unsigned long tcpRetransSegs;   /* number of retransmitted segments */
    unsigned long tcpInErrs;    /* number of received errors */
    unsigned long tcpOutRsts;   /* number of transmitted resets */
} ttMibTcp;

typedef struct tsMibTcpConnEntry
{
    long tcpConnState;                  /* State of this connection */
    unsigned long tcpConnLocalAddr;     /* local IP address of connection */
    long tcpConnLocalPort;              /* local port of connection */
    unsigned long tcpConnRemoteAddr;    /* remote IP address of connection */
    long tcpConnRemotePort;             /* remote port of connection */
} ttMibTcpConnEntry;

typedef struct tsMibUdp
{
    unsigned long udpInDatagrams;   /* UDP datagrams delivered to users */
    unsigned long udpNoPorts;   /* UDP datagrams to port with no listener */
    unsigned long udpInErrors;  /* UDP datagrams unable to be delivered */
    unsigned long udpOutDatagrams;  /* UDP datagrams sent from this entity */
} ttMibUdp;

typedef struct tsMibEgp
{
    unsigned long egpInMsgs;    /* No. of EGP msgs received without error */
    unsigned long egpInErrors;  /* No. of EGP msgs received with error */
    unsigned long egpOutMsgs;   /* No. of EGP msgs sent */
    unsigned long egpOutErrors; /* outgoing EGP msgs dropped due to error */
} ttMibEgp;

typedef struct tsMibEgpNeighEntry
{
    long egpNeighState;     /* local EGP state with this entry's neighbor */
    unsigned long egpNeighAddr; /* IP address of this entry's neighbor */
} ttMibEgpNeighEntry;

typedef struct tsMibSnmp
{
    long snmpInPkts;
    long snmpOutPkts;
    long snmpInBadVersions;
    long snmpInBadCommunityNames;
    long snmpInBadCommunityUses;
    long snmpInASNParseErrs;
    long snmpInTooBigs;
    long snmpInNoSuchNames;
    long snmpInBadValues;
    long snmpInReadOnlys;
    long snmpInGenErrs;
    long snmpInTotalReqVars;
    long snmpInTotalSetVars;
    long snmpInGetRequests;
    long snmpInGetNexts;
    long snmpInSetRequests;
    long snmpInGetResponses;
    long snmpInTraps;
    long snmpOutTooBigs;
    long snmpOutNoSuchNames;
    long snmpOutBadValues;
    long snmpOutGenErrs;
    long snmpOutGetRequests;
    long snmpOutGetNexts;
    long snmpOutSetRequests;
    long snmpOutGetResponses;
    long snmpOutTraps;
    long snmpEnableAuthTraps;

    long snmpSilentDrops;
    long snmpProxyDrops;

} ttMibSnmp;

#define TM_SNMP_MAX_SLOTS       24
#define TM_SNMP_MAX_INTERVALS   96


#define TM_MIB      1, 3, 6, 1, 2, 1
#define TM_MIB_LEN  6

#define TM_SNMP_MODULES                 1, 3, 6, 1, 6, 3
#define TM_SNMP_FRAMEWORK_MIB           TM_SNMP_MODULES, 10
#define TM_SNMP_FRAMEWORK_ADMIN         TM_SNMP_FRAMEWORK_MIB, 1
#define TM_SNMP_FRAMEWORK_MIB_OBJECTS   TM_SNMP_FRAMEWORK_MIB, 2

#define TM_SNMP_AUTH_PROTOCOLS      TM_SNMP_FRAMEWORK_ADMIN, 1
#define TM_SNMP_PRIV_PROTOCOLS      TM_SNMP_FRAMEWORK_ADMIN, 2

#define TM_SNMP_ENGINE_GROUP        TM_SNMP_FRAMEWORK_MIB_OBJECTS, 1
#define TM_SNMP_ENGINE_GROUP_LEN    (TM_MIB_LEN + 3)


#define TM_SNMP_SNMP_MPD_GROUP         1, 3, 6, 1, 6, 3, 11, 2, 1
#define TM_SNMP_SNMP_MPD_GROUP_LENGTH  9

#define TM_SNMP_SNMP_SET_SERIALNO      1, 3, 6, 1, 6, 3, 1, 1, 6, 1


#define TM_SNMP_USM_MIB             TM_SNMP_MODULES, 15
#define TM_SNMP_USM_MIB_OBJECTS     TM_SNMP_USM_MIB, 1
#define TM_SNMP_USM_STATS_GROUP     TM_SNMP_USM_MIB_OBJECTS, 1
#define TM_SNMP_USM_STATS_GROUP_LEN (TM_MIB_LEN + 3)
#define TM_SNMP_USM_USER            TM_SNMP_USM_MIB_OBJECTS, 2
#define TM_SNMP_USM_USERTABLE_ENTRY TM_SNMP_USM_MIB_OBJECTS, 2, 2, 1
#define TM_SNMP_USM_USERTABLE_LEN   (TM_MIB_LEN + 5)

#define TM_SNMP_USR_MAX_ENGINE_LEN  32
#define TM_SNMP_USR_MAX_USRNAME_LEN 32
#define TM_SNMP_USR_MAX_SUBOID_LEN \
    (TM_SNMP_USR_MAX_ENGINE_LEN+TM_SNMP_USR_MAX_USRNAME_LEN+2)

#define TM_SNMP_VACM_MIB                TM_SNMP_MODULES, 16
#define TM_SNMP_VACM_MIB_OBJECTS        TM_SNMP_VACM_MIB, 1
#define TM_SNMP_VACM_CONTEXT_ENTRY      TM_SNMP_VACM_MIB_OBJECTS, 1, 1
#define TM_SNMP_VACM_SEC2GROUP_ENTRY    TM_SNMP_VACM_MIB_OBJECTS, 2, 1
#define TM_SNMP_VACM_ACCESS_ENTRY       TM_SNMP_VACM_MIB_OBJECTS, 4, 1
#define TM_SNMP_VACM_MIB_VIEWS          TM_SNMP_VACM_MIB_OBJECTS, 5
#define TM_SNMP_VACM_MIB_VIEW_FAM_ENTRY TM_SNMP_VACM_MIB_OBJECTS, 5, 2, 1

#define TM_SNMP_VACM_TABLES_LEN         (TM_MIB_LEN + 4)
#define TM_SNMP_VACM_FAMILYTABLE_LEN    (TM_MIB_LEN + 5)

#define TM_MIB_IFTYPE_OTHER                     1
#define TM_MIB_IFTYPE_REGULAR1822               2
#define TM_MIB_IFTYPE_HDH1822                   3
#define TM_MIB_IFTYPE_DDNX25                    4
#define TM_MIB_IFTYPE_RFC877X25                 5
#define TM_MIB_IFTYPE_ETHERNETCSMACD            6
#define TM_MIB_IFTYPE_ISO88023CSMACD            7
#define TM_MIB_IFTYPE_ISO88024TOKENBUS          8
#define TM_MIB_IFTYPE_ISO88025TOKENRING         9
#define TM_MIB_IFTYPE_ISO88026MAN               10
#define TM_MIB_IFTYPE_STARLAN                   11
#define TM_MIB_IFTYPE_PROTEON10MBIT             12
#define TM_MIB_IFTYPE_PROTEON80MBIT             13
#define TM_MIB_IFTYPE_HYPERCHANNEL              14
#define TM_MIB_IFTYPE_FDDI                      15
#define TM_MIB_IFTYPE_LAPB                      16
#define TM_MIB_IFTYPE_SDLC                      17
#define TM_MIB_IFTYPE_T1CARRIER                 18
#define TM_MIB_IFTYPE_CEPT                      19
#define TM_MIB_IFTYPE_BASICISDN                 20
#define TM_MIB_IFTYPE_PRIMARYISDN               21
#define TM_MIB_IFTYPE_PROPPOINTTOPOINTSERIAL    22
#define TM_MIB_IFTYPE_PPP                       23
#define TM_MIB_IFTYPE_SOFTWARELOOPBACK          24
#define TM_MIB_IFTYPE_EON                       25
#define TM_MIB_IFTYPE_ETHERNET3BIT              26
#define TM_MIB_IFTYPE_NSIP                      27
#define TM_MIB_IFTYPE_SLIP                      28
#define TM_MIB_IFTYPE_ULTRA                     29
#define TM_MIB_IFTYPE_DS3                       30
#define TM_MIB_IFTYPE_SIP                       31
#define TM_MIB_IFTYPE_FRAMERELAY                32
#define TM_MIB_IFTYPE_RS232                     33

#ifdef __cplusplus
}
#endif

#endif /* #ifndef _TRMIB_H_ */

