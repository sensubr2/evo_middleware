/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  MIB-II constant definitions and structs
 * Filename:     trconsts.h
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:16  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 
/***********************************************************
    Copyright 1988, 1989 by Carnegie Mellon University
    Copyright 1989  TGV, Incorporated

              All Rights Reserved

Permission to use, copy, modify, and distribute this software and its
documentation for any purpose and without fee is hereby granted,
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in
supporting documentation, and that the name of CMU and TGV not be used
in advertising or publicity pertaining to distribution of the software
without specific, written prior permission.

CMU AND TGV DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE,
INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO
EVENT SHALL CMU OR TGV BE LIABLE FOR ANY SPECIAL, INDIRECT OR
CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF
USE, DATA OR PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR
OTHER TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR
PERFORMANCE OF THIS SOFTWARE.
******************************************************************/

#ifndef _TRCONSTS_H_
#define _TRCONSTS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "trimpl.h"

/*
 * These are unit magic numbers for each variable.
 */

#define TM_MIB_VERSION_DESCR    0
#define TM_MIB_VERSION_ID       1
#define TM_MIB_IFNUMBER         2
#define TM_MIB_UPTIME           3
#define TM_MIB_SYSCONTACT       4
#define TM_MIB_SYSNAME          5
#define TM_MIB_SYSLOCATION      6
#define TM_MIB_SYSSERVICES      7


#define TM_MIB_SYSORLASTCHANGE  8

#define TM_MIB_SYSORID           1
#define TM_MIB_SYSORDESCR        2
#define TM_MIB_SYSORUPTIME       3



#define TM_MIB_IFINDEX                  1
#define TM_MIB_IFDESCR                  2
#define TM_MIB_IFTYPE                   3
#define TM_MIB_IFMTU                    4
#define TM_MIB_IFSPEED                  5
#define TM_MIB_IFPHYSADDR               6
#define TM_MIB_IFADMINSTATUS            7
#define TM_MIB_IFOPERSTATUS             8
#define TM_MIB_IFLASTCHANGE             9
#define TM_MIB_IFINOCTETS               10
#define TM_MIB_IFINUCASTPKTS            11
#define TM_MIB_IFINNUCASTPKTS           12
#define TM_MIB_IFINDISCARDS             13
#define TM_MIB_IFINERRORS               14
#define TM_MIB_IFINUNKNOWNPROTOS        15
#define TM_MIB_IFOUTOCTETS              16
#define TM_MIB_IFOUTUCASTPKTS           17
#define TM_MIB_IFOUTNUCASTPKTS          18
#define TM_MIB_IFOUTDISCARDS            19
#define TM_MIB_IFOUTERRORS              20
#define TM_MIB_IFOUTQLEN                21
#define TM_MIB_IFSPECIFIC               22

#define TM_MIB_ATIFINDEX        80
#define TM_MIB_ATPHYSADDR       81
#define TM_MIB_ATNETADDR        82

#define TM_MIB_IPFORWARDING             0
#define TM_MIB_IPDEFAULTTTL             1
#define TM_MIB_IPINRECEIVES             2
#define TM_MIB_IPINHDRERRORS            3
#define TM_MIB_IPINADDRERRORS           4
#define TM_MIB_IPFORWDATAGRAMS          5
#define TM_MIB_IPINUNKNOWNPROTOS        6
#define TM_MIB_IPINDISCARDS             7
#define TM_MIB_IPINDELIVERS             8
#define TM_MIB_IPOUTREQUESTS            9
#define TM_MIB_IPOUTDISCARDS            10
#define TM_MIB_IPOUTNOROUTES            11
#define TM_MIB_IPREASMTIMEOUT           12
#define TM_MIB_IPREASMREQDS             13
#define TM_MIB_IPREASMOKS               14
#define TM_MIB_IPREASMFAILS             15
#define TM_MIB_IPFRAGOKS                16
#define TM_MIB_IPFRAGFAILS              17
#define TM_MIB_IPFRAGCREATES            18
#define TM_MIB_IPROUTINGDISCARDS        19

#define TM_MIB_IPADADDR         1
#define TM_MIB_IPADIFINDEX      2
#define TM_MIB_IPADNETMASK      3
#define TM_MIB_IPADBCASTADDR    4
#define TM_MIB_IPADREASMMAXSIZE 5

#define TM_MIB_IPROUTEDEST      0
#define TM_MIB_IPROUTEIFINDEX   1
#define TM_MIB_IPROUTEMETRIC1   2
#define TM_MIB_IPROUTEMETRIC2   3
#define TM_MIB_IPROUTEMETRIC3   4
#define TM_MIB_IPROUTEMETRIC4   5
#define TM_MIB_IPROUTENEXTHOP   6
#define TM_MIB_IPROUTETYPE      7
#define TM_MIB_IPROUTEPROTO     8
#define TM_MIB_IPROUTEAGE       9

#define TM_MIB_IPROUTEMASK      10
#define TM_MIB_IPROUTEMETRIC5   11
#define TM_MIB_IPROUTEINFO      12

#define TM_MIB_IPNETTOMEDIAIFINDEX      0
#define TM_MIB_IPNETTOMEDIAPHYSADDR     4
#define TM_MIB_IPNETTOMEDIAIPADDR       16
#define TM_MIB_IPNETTOMEDIATYPE         20

#define TM_MIB_ICMPINMSGS               0
#define TM_MIB_ICMPINERRORS             1
#define TM_MIB_ICMPINDESTUNREACHS       2
#define TM_MIB_ICMPINTIMEEXCDS          3
#define TM_MIB_ICMPINPARMPROBS          4
#define TM_MIB_ICMPINSRCQUENCHS         5
#define TM_MIB_ICMPINREDIRECTS          6
#define TM_MIB_ICMPINECHOS              7
#define TM_MIB_ICMPINECHOREPS           8
#define TM_MIB_ICMPINTIMESTAMPS         9
#define TM_MIB_ICMPINTIMESTAMPREPS      10
#define TM_MIB_ICMPINADDRMASKS          11
#define TM_MIB_ICMPINADDRMASKREPS       12
#define TM_MIB_ICMPOUTMSGS              13
#define TM_MIB_ICMPOUTERRORS            14
#define TM_MIB_ICMPOUTDESTUNREACHS      15
#define TM_MIB_ICMPOUTTIMEEXCDS         16
#define TM_MIB_ICMPOUTPARMPROBS         17
#define TM_MIB_ICMPOUTSRCQUENCHS        18
#define TM_MIB_ICMPOUTREDIRECTS         19
#define TM_MIB_ICMPOUTECHOS             20
#define TM_MIB_ICMPOUTECHOREPS          21
#define TM_MIB_ICMPOUTTIMESTAMPS        22
#define TM_MIB_ICMPOUTTIMESTAMPREPS     23
#define TM_MIB_ICMPOUTADDRMASKS         24
#define TM_MIB_ICMPOUTADDRMASKREPS      25

#define TM_MIB_TCPRTOALGORITHM  0
#define TM_MIB_TCPRTOMIN        4
#define TM_MIB_TCPRTOMAX        8
#define TM_MIB_TCPMAXCONN       12
#define TM_MIB_TCPACTIVEOPENS   16
#define TM_MIB_TCPPASSIVEOPENS  20
#define TM_MIB_TCPATTEMPTFAILS  24
#define TM_MIB_TCPESTABRESETS   28
#define TM_MIB_TCPCURRESTAB     32
#define TM_MIB_TCPINSEGS        36
#define TM_MIB_TCPOUTSEGS       40
#define TM_MIB_TCPRETRANSSEGS   44
#define TM_MIB_TCPINERRS        48
#define TM_MIB_TCPOUTRSTS       52

#define TM_MIB_TCPCONNSTATE     13
#define TM_MIB_TCPCONNLOCALADDR 14
#define TM_MIB_TCPCONNLOCALPORT 15
#define TM_MIB_TCPCONNREMADDR   16
#define TM_MIB_TCPCONNREMPORT   17

#define TM_MIB_UDPINDATAGRAMS   0
#define TM_MIB_UDPNOPORTS       4
#define TM_MIB_UDPINERRORS      8
#define TM_MIB_UDPOUTDATAGRAMS  12


#define TM_MIB_UDPLOCALADDR     0
#define TM_MIB_UDPLOCALPORT     1

#define TM_MIB_SNMPINPKTS               0
#define TM_MIB_SNMPOUTPKTS              4
#define TM_MIB_SNMPINBADVERSIONS        8
#define TM_MIB_SNMPINBADCOMMUNITYNAMES  12
#define TM_MIB_SNMPINBADCOMMUNITYUSES   16
#define TM_MIB_SNMPINASNPARSEERRS       20
#define TM_MIB_SNMPINTOOBIGS            24
#define TM_MIB_SNMPINNOSUCHNAMES        28
#define TM_MIB_SNMPINBADVALUES          32
#define TM_MIB_SNMPINREADONLYS          36
#define TM_MIB_SNMPINGENERRS            40
#define TM_MIB_SNMPINTOTALREQVARS       44
#define TM_MIB_SNMPINTOTALSETVARS       48
#define TM_MIB_SNMPINGETREQUESTS        52
#define TM_MIB_SNMPINGETNEXTS           56
#define TM_MIB_SNMPINSETREQUESTS        60
#define TM_MIB_SNMPINGETRESPONSES       64
#define TM_MIB_SNMPINTRAPS              68
#define TM_MIB_SNMPOUTTOOBIGS           72
#define TM_MIB_SNMPOUTNOSUCHNAMES       76
#define TM_MIB_SNMPOUTBADVALUES         80
#define TM_MIB_SNMPOUTGENERRS           84
#define TM_MIB_SNMPOUTGETREQUESTS       88
#define TM_MIB_SNMPOUTGETNEXTS          92
#define TM_MIB_SNMPOUTSETREQUESTS       96
#define TM_MIB_SNMPOUTGETRESPONSES      100
#define TM_MIB_SNMPOUTTRAPS             104
#define TM_MIB_SNMPENABLEAUTHTRAPS      108

#define TM_MIB_SNMPSILENTDROPS          112
#define TM_MIB_SNMPPROXYDROPS           116


#define TM_MIB_SNMPENGINEID             1
#define TM_MIB_SNMPENGINEBOOTS          2
#define TM_MIB_SNMPENGINETIME           3
#define TM_MIB_SNMPENGINEMAXMSGSIZE     4

#define TM_MIB_SNMPSETSERIALNO             1

#define TM_MIB_SNMPUNKNOWNSECURITYMODELS    1
#define TM_MIB_SNMPINVALIDMESSAGES          2
#define TM_MIB_SNMPUNKNOWNPDUHANDLERS       3


#define TM_MIB_USMUNSUPPORTEDSECLEVELS  1
#define TM_MIB_USMNOTINTIMEWINDOWS      2
#define TM_MIB_USMUNKNOWNUSERNAMES      3
#define TM_MIB_USMUNKNOWNENGINEIDS      4
#define TM_MIB_USMWRONGDIGESTS          5
#define TM_MIB_USMDECRYPTIONERRORS      6

#define TM_MIB_USMUSERSPINLOCK          7

#define TM_MIB_USERENGINEID             1
#define TM_MIB_USERNAME                 2
#define TM_MIB_USERSECURITYNAME         3
#define TM_MIB_USERCLONEFROM            4
#define TM_MIB_USERAUTHPROTOCOL         5
#define TM_MIB_USERAUTHKEYCHANGE        6
#define TM_MIB_USEROWNAUTHKEYCHANGE     7
#define TM_MIB_USERPRIVPROTOCOL         8
#define TM_MIB_USERPRIVKEYCHANGE        9
#define TM_MIB_USEROWNPRIVKEYCHANGE     10
#define TM_MIB_USERPUBLIC               11
#define TM_MIB_USERSTORAGETYPE          12
#define TM_MIB_USERSTATUS               13

#define TM_MIB_VACMCONTEXTNAME          1

#define TM_MIB_VACMS2GGROUPNAME         1
#define TM_MIB_VACMS2GSTORAGETYPE       2
#define TM_MIB_VACMS2GSTATUS            3

#define TM_MIB_VACMACCCONTEXTMATCH      1
#define TM_MIB_VACMACCREADVIEWNAME      2
#define TM_MIB_VACMACCWRITEVIEWNAME     3
#define TM_MIB_VACMACCNOTFVIEWNAME      4
#define TM_MIB_VACMACCSTORAGETYPE       5
#define TM_MIB_VACMACCSTATUS            6

#define TM_MIB_VACMVIEWSPINLOCK         1

#define TM_MIB_VACMVIEWFAMILYMASK       1
#define TM_MIB_VACMVIEWFAMILYTYPE       2
#define TM_MIB_VACMVFSTORAGETYPE        3
#define TM_MIB_VACMVFSTATUS             4

#define tm_snmp_write_null_method \
( (int ( *)(int action, unsigned char *var_val, \
            unsigned char var_val_type, \
            int var_val_len, oid *name_val, int length_val)) 0)

#define tm_snmp_create_null_method \
    ((int (*)(oid *indx, int index_length, oid status)) 0)
#define tm_snmp_delete_null_method \
    ((int (*)(oid *indx, int index_length)) 0)

typedef struct tsSnmpVariable
{
/* function that finds variable */
    unsigned char *(*svarFindVar)
        (struct tsSnmpVariable * vp, oid * name, int *length,
         int exact, int *var_len,
         int (**write_method) (int action, unsigned char *var_val,
                               unsigned char var_val_type, int var_val_len,
                               oid * name, int length),
         int (**create_method) (oid * indx, int index_length, oid status),
         int (**delete_method) (oid * indx, int index_length));
/* See important comment in snmp_vars.c relating to acl */
    unsigned short svarAcl;     /* access control list for variable */
    short svarPad;              /* pad to 32-bit address boundary */
    unsigned char svarNameLen;  /* length of svarName OID */
    unsigned char svarMagic;    /* passed to function as a hint */
    char svarType;              /* type of variable */
    unsigned char svarIsDefaulted;

/* the following field must be last in this structure, since this structure
   is used to map the types ttSnmpVariable2, ttSnmpVariable4, etc. */
    oid svarName[32];           /* object identifier of variable */
} ttSnmpVariable;

typedef struct tsSnmpTrapVarBind
{
    struct tsSnmpTrapVarBind *next;
    oid *stvbObjId;
    void *stvbSetting;
    int stvbOidLen;
    int stvbType;
    int stvbValLen;
} ttSnmpTrapVarBind;

typedef struct tsSnmpTrapParms
{
    unsigned long stpDestIp;    /* trap manager's IP address */

/* IP address of the agent/entity on behalf of which the trap is issued */
    unsigned long stpSourceIp;

/* enterprise number assigned to the organization by IETF */
    unsigned long stpEnterpriseNum;
    unsigned long stpEnterpriseLen; /* length of stpEnterprise OID */

/* trap enterprise field of SNMPv1 trap. It can be of any length between 8
   and TM_SNMP_MAX_NAME_LEN. The sub-oids 0 to 6 are pre-defined as
   1.3.6.1.4.1.stpEnterpriseNum */
    oid stpEnterprise[TM_SNMP_MAX_NAME_LEN];

    int stpCommunityLen;        /* community string length */
    int stpSocket;              /* agent's trap socket (assigned by system) */

    unsigned short stpRemotePort;   /* trap manager's port */
    short stpPad;                   /* pad to 32-bit address boundary */

/* the community string sent with SNMPv1 and SNMPv2 traps */
    unsigned char stpCommunity[((TM_SNMP_MAX_NAME_LEN + 3) / 4) * 4];
} ttSnmpTrapParms;

typedef struct tsSnmpSetValue
{
    void *value;
    int type;
    int length;
} ttSnmpSetValue;
typedef struct tsSnmpSetHandling
{
    struct tsSnmpSetHandling *next;
    oid *incoming_oid;
    int (*create_method) (oid * indx, int index_length, oid status);
    int (*write_method) (int action, unsigned char *var_val, unsigned char var_val_type, 
                         int var_val_len, oid *name, int length);
    int (*delete_method) (oid * indx, int index_length);
    long order;
    ttSnmpSetValue incoming;
    ttSnmpSetValue existing;
    int incoming_oid_len;
    unsigned char value_exists;
    unsigned char permission;
    char pad[2];
} ttSnmpSetHandling;

#ifdef TM_SNMP_AGENT_V2C
typedef struct tsSnmpRepeater
{
    oid name[TM_SNMP_MAX_NAME_LEN];
    int length;
} ttSnmpRepeater;
#endif  /* TM_SNMP_AGENT_V2C */

typedef union
{
    long *integer;
    unsigned char *string;
    oid *objid;
}
ttSnmpValue;

/***
#define TM_SNMP_PSI_ENTERPRISE      4484
#define TM_SNMP_SNMP_ENTERPRISE     TM_SNMP_PSI_ENTERPRISE
***/
#define TM_SNMP_DO_NOT_EXIST_ERR        31

#define TM_SNMP_ASCII_STRING            1
#define TM_SNMP_HEX_STRING              2

#define TM_SNMP_NO_MIB2_SYSTEM_GROUP    -1
#define TM_SNMP_NO_MIB2_IP_GROUP        -2
#define TM_SNMP_NO_MIB2_ICMP_GROUP      -3
#define TM_SNMP_NO_MIB2_TCP_GROUP       -4
#define TM_SNMP_NO_MIB2_UDP_GROUP       -5
#define TM_SNMP_NO_MIB2_SNMP_GROUP      -6

#define TM_SNMP_NO_MIB2_GROUPS          -16

#ifdef __cplusplus
}
#endif

#endif /* #ifndef _TRCONSTS_H_ */
