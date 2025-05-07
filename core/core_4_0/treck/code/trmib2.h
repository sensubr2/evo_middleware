/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  Interfaces between MIB-II retrieval functions and Treck stack
 * Filename:     trmib2.h
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:22  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 
/**************************************************************************
*  File Description:  
    This file is solely for communications between
    SNMP retrieve and assign functions and system
    dependent functions actually doing the work
**************************************************************************/

#ifndef _TRMIB2_H_
#define _TRMIB2_H_

#ifdef __cplusplus
extern "C" {
#endif

typedef struct tsMib2UdpListener
{
    ttIpAddress udpLocalAddr;
    ttIpPort udpLocalPort;
} ttMib2UdpListener;
typedef struct tsMib2TcpConnection
{
    ttIpAddress tcpConnLocalAddr;
    ttIpAddress tcpConnRemoteAddr;

#define TM_SNMP_TCP_CLOSED      1
#define TM_SNMP_TCP_LISTEN      2
#define TM_SNMP_TCP_SYNSENT     3
#define TM_SNMP_TCP_SYNRECVD    4
#define TM_SNMP_TCP_ESTABL      5
#define TM_SNMP_TCP_FINWAIT1    6
#define TM_SNMP_TCP_FINWAIT2    7
#define TM_SNMP_TCP_CLOSEWAIT   8
#define TM_SNMP_TCP_LASTACK     9
#define TM_SNMP_TCP_CLOSING     10
#define TM_SNMP_TCP_TIMEWAIT    11
#define TM_SNMP_TCP_DELETE_TCB  12
    unsigned int tcpConnState;

    ttIpPort tcpConnLocalPort;
    ttIpPort tcpConnRemotePort;
} ttMib2TcpConnection;
typedef struct tsMib2IpNetToMediaEntry
{
    ttIpAddress n2mNetAddr;
    unsigned int n2mIfIndex;

#define TM_SNMP_N2M_TYPE_OTHER      1
#define TM_SNMP_N2M_TYPE_INVALID    2
#define TM_SNMP_N2M_TYPE_DYNAMIC    3 /* Dynamic ARP entry */
#define TM_SNMP_N2M_TYPE_STATIC     4 /* Static ARP Entry */
    unsigned int n2mType;

    unsigned char n2mPhysAddr[6];
    char n2mPad[2];
} ttMib2IpNetToMediaEntry;
typedef struct tsMib2IpAddrEntry
{
    ttIpAddress ipAdEntAddr;
    ttIpAddress ipAdEntNetMask;
    unsigned int ipAdEntIfIndex;
    unsigned int ipAdEntBcastAddr;
    unsigned int ipAdEntReasmMaxSize;
} ttMib2IpAddrEntry;
typedef struct tsMib2IpRouteEntry
{
    ttIpAddress ipRouteDest;
    ttIpAddress ipRouteNextHop;
    ttIpAddress ipRouteMask;
    long ipRouteInfo[TM_SNMP_MAX_NAME_LEN];
    unsigned int ipRouteIfIndex;
    unsigned int ipRouteMetric[5];

#define TM_SNMP_RTE_TYPE_OTHER          1
#define TM_SNMP_RTE_TYPE_INVALID        2
#define TM_SNMP_RTE_TYPE_DIRECT         3
#define TM_SNMP_RTE_TYPE_INDIRECT       4 /* indirect route */
    unsigned int ipRouteType;

#define TM_SNMP_PROT_OTHER      1
#define TM_SNMP_PROT_LOCAL      2 /* user created */
#define TM_SNMP_PROT_NETMGMT    3 /* SNMP manager created */
#define TM_SNMP_PROT_ICMP       4 /* REDIRECT, Router discovery */
#define TM_SNMP_PROT_RIP        8 /* RIP protocol */
    unsigned int ipRouteProto;

    unsigned int ipRouteAge;
    unsigned int ipRouteInfoLen;
} ttMib2IpRouteEntry;

/*Function Prototypes*/

unsigned char *tfVarSysOr (
    struct tsSnmpVariable *, oid *, int *, int, int *,
    int (**write_method) (int, unsigned char *,
                          unsigned char, int,
                          oid *, int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));

unsigned char *tfVarSystem (
    struct tsSnmpVariable *, oid *, int *, int, int *,
    int (**write_method) (int, unsigned char *,
                          unsigned char, int,
                          oid *, int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));


unsigned char *tfVarIfEntry (
    struct tsSnmpVariable *, oid *, int *, int, int *,
    int (**write_method) (int, unsigned char *,
                          unsigned char, int,
                          oid *, int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));

unsigned char *tfVarIpNetToMediaTable (
    struct tsSnmpVariable *, oid *, int *,
    int, int *,
    int (**write_method) (int,
                          unsigned
                          char *,
                          unsigned
                          char, int,
                          oid *, int),
    int (**create_method) (oid *, int,
                           oid),
    int (**delete_method) (oid *,
                           int));
unsigned char *tfVarIp (
    struct tsSnmpVariable *, oid *, int *, int, int *,
    int (**write_method) (int, unsigned char *,
                          unsigned char, int, oid *,
                          int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));

unsigned char *tfVarIpRouteEntry (
    struct tsSnmpVariable *, oid *, int *, int,
    int *, int (**write_method) (int,
                                 unsigned
                                 char *,
                                 unsigned
                                 char, int,
                                 oid *,
                                 int),
    int (**create_method) (oid *, int,
                           oid),
    int (**delete_method) (oid *, int));

unsigned char *tfVarSnmp (
    struct tsSnmpVariable *, oid *, int *, int, int *,
    int (**write_method) (int, unsigned char *,
                          unsigned char, int,
                          oid *, int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));

unsigned char *tfVarUdpListener (
    struct tsSnmpVariable *, oid *, int *, int,
    int *, int (**write_method) (int,
                                 unsigned
                                 char *,
                                 unsigned
                                 char, int,
                                 oid *,
                                 int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));

unsigned char *tfVarTcpConnState (
    struct tsSnmpVariable *, oid *, int *, int,
    int *, int (**write_method) (int,
                                 unsigned
                                 char *,
                                 unsigned
                                 char, int,
                                 oid *,
                                 int),
    int (**create_method) (oid *, int,
                           oid),
    int (**delete_method) (oid *, int));

unsigned char *tfVarIpAddrEntry (
    struct tsSnmpVariable *, oid *, int *, int,
    int *, int (**write_method) (int,
                                 unsigned
                                 char *,
                                 unsigned
                                 char, int,
                                 oid * name,
                                 int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));


unsigned char *tfVarIcmp (
    struct tsSnmpVariable *, oid *, int *, int, int *,
    int (**write_method) (int, unsigned char *,
                          unsigned char, int,
                          oid *, int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));

unsigned char *tfVarTcp (
    struct tsSnmpVariable *, oid *, int *, int, int *,
    int (**write_method) (int, unsigned char *,
                          unsigned char, int, oid *,
                          int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));

unsigned char *tfVarUdp (
    struct tsSnmpVariable *, oid *, int *, int, int *,
    int (**write_method) (int, unsigned char *,
                          unsigned char, int, oid *,
                          int),
    int (**create_method) (oid *, int, oid),
    int (**delete_method) (oid *, int));



#ifdef __cplusplus
}
#endif

#endif /* #ifndef _TRMIB2_H_ */
