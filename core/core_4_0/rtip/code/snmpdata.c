/*                                                                      */
/* SNMPDATA.C - SNMP Data                                               */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */
/* Module description:                                                  */
/*   This module contains all the global data for SNMP                  */

#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "xnconf.h"  /* IPW */
#include "ebs.h"
#include "rtip.h"
#if (INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE)
	#include "md5.h"
#endif
#include "snmp.h"

/* ********************************************************************    */
/* Funcs that implement get,getfirst,getnext,set, and match for tables     */
int stc_get(struct req_desc *rqdp, PSNBENTRY bindl);
int stc_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int stc_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int stc_set(PSNBENTRY bindl, PMIB mip);
int srt_get(struct req_desc *rqdp, PSNBENTRY bindl);
int srt_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int srt_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int srt_set(PSNBENTRY bindl, PMIB mip);
int sae_get(struct req_desc *rqdp, PSNBENTRY bindl);
int sae_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int sae_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int sae_set(PSNBENTRY bindl, PMIB mip);
int sat_get(struct req_desc *rqdp, PSNBENTRY bindl);
int sat_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int sat_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int sat_set(PSNBENTRY bindl, PMIB mip);
int snm_get(struct req_desc *rqdp, PSNBENTRY bindl);
int snm_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int snm_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int snm_set(PSNBENTRY bindl, PMIB mip);
int sif_get(struct req_desc *rqdp, PSNBENTRY bindl);
int sif_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int sif_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int sif_set(PSNBENTRY bindl, PMIB mip);
int sud_get(struct req_desc *rqdp, PSNBENTRY bindl);
int sud_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int sud_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int sud_set(PSNBENTRY bindl, PMIB mip);
int srs_get(struct req_desc *rqdp, PSNBENTRY bindl);
int srs_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int srs_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int srs_set(PSNBENTRY bindl, PMIB mip);
int sra_get(struct req_desc *rqdp, PSNBENTRY bindl);
int sra_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int sra_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int sra_set(PSNBENTRY bindl, PMIB mip);
int sri_get(struct req_desc *rqdp, PSNBENTRY bindl);
int sri_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int sri_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int sri_set(PSNBENTRY bindl, PMIB mip);
int sro_get(struct req_desc *rqdp, PSNBENTRY bindl);
int sro_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int sro_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int sro_set(PSNBENTRY bindl, PMIB mip);
int set_get(struct req_desc *rqdp, PSNBENTRY bindl);
int set_getf(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int set_getn(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip);
int set_set(PSNBENTRY bindl, PMIB mip);

int sut_set(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int op);
int sut_get(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int op);
int agt_get(struct req_desc *rqdp, PSNBENTRY bindl, PMIB mip, int op);

int sat_verify(PSNBENTRY bindl, PMIB mip);
int snm_verify(PSNBENTRY bindl, PMIB mip);
int sif_verify(PSNBENTRY bindl, PMIB mip);
int srt_verify(PSNBENTRY bindl, PMIB mip);
int stc_verify(PSNBENTRY bindl, PMIB mip);

int syscontact_verify(PSNBENTRY bindl, PMIB mip);
int sysname_verify(PSNBENTRY bindl, PMIB mip);
int sysloc_verify(PSNBENTRY bindl, PMIB mip);
int ipttl_verify(PSNBENTRY bindl, PMIB mip);

/* ********************************************************************   */
extern dword  ip_forwarding;
extern dword  ip_ttl_val;

/* ********************************************************************   */
#if (INCLUDE_SNMPV2 && INCLUDE_SNMPV2_AUTHENTICATE)
    /* if password is anything but the empty string, sninit() will perform   */
    /* the password-to-key algorithm specified in RFC1910 to determine the   */
    /* final key value.  If the password is set to the empty string, the     */
    /* value in the "authkey" field will be keyed with the agent ID to       */
    /* determine the final key.                                              */

    struct snmpv2u_user_entry  snmpv2u_users[] =
    {
/*      { "matt", "", {0x9f,0xaf,0x32,0x83,0x88,0x4e,0x92,0x83,0x4e,0xbc,        */
/*                     0x98,0x47,0xd8,0xed,0xd9,0x63} } // password = maplesyrup */

        {"peter", "maplesyrup", ""}
    };

    word const  num_snmpv2u_users = sizeof(snmpv2u_users) /
                                                sizeof(struct snmpv2u_user_entry);


    /* Pointer to structure; this is done this way due to avoid some         */
    /* compilers giving you an error if you extern an array without its size */
    struct snmpv2u_user_entry  *snmpv2u_users_ptr = snmpv2u_users;
#endif


/* ********************************************************************   */


/* ********************************************************************   */
/* MISC                                                                   */
/* ********************************************************************   */

/* used to register SNMP init fnc   */
INIT_FNCS  snmp_fnc;      

BOOLEAN  snmpinitialized = FALSE;

#if (INCLUDE_TRAPS)
int  trap_socket;
int issue_v2_traps = TRUE; /* !0: transmit V2 traps; 0: transmit v1 traps, even when SNMP v2 support is enabled. */
#endif

/* standard version and community string -- backwards; used for output
   SNMP traps; an example for community string = public would be
   'c','i','l','b','u','p', 0x06, ASN1_OCTSTR, SVERSION, SVERS_LEN, ASN1_INT 
   The value will be filled in by xn_snmp_config()
   */
char  snvcback_trap[SNVCLEN];
word  snvclen_trap;    /* actual length of snvcback; SNVCLEN is max length; */
                            /* length is variable since community field has varaible len   */

/* MIB 2 OBJECT-IDENTIFIER                                           */
/* prefix which is the same for all mib data, therefore, it is not   */
/* stored in internal table, used by a1readoid and a1writeoid        */
/* NOTE: ASN.1 combinds the first 2 subids using the formula a*40+b, */
/*       therefore, 1.3 becomes 43 = 0x2b                            */
char  mib_prefix[MIB_OID_SIZ] = { 0x2b, 0x6, 0x1, 0x2, 0x1 };  /* 1.3.6.1.2.1 */

struct oid  mib_not_avail = { {0, 0}, 2};

/* community configuration information set by call to xn_snmp_config()   */
struct snmp_info  snmp_internal_info;

/* conversion from RTIP TCP state to SNMP TCP state   */
/* tbd - change tcp states to match SNMPs??           */
byte  tcp_state_to_snmp[14] =
{
    12,     /* dummy         =  0; not needed but just to be safe  */
    1,      /* TCP_S_CLOSED  =  1 */
    2,      /* TCP_S_LISTEN  =  2 */
    11,     /* TCP_S_TWAIT   =  3  */
    4,      /* TCP_S_SYNR    =  4 */
    3,      /* TCP_S_SYNS    =  5 */
    5,      /* TCP_S_EST     =  6 */
    6,      /* TCP_S_FW1     =  7 */
    7,      /* TCP_S_FW2     =  8 */
    10,     /* TCP_S_CLOSING =  9 */
    8,      /* TCP_S_CWAIT   = 10 */
    9,      /* TCP_S_LAST    = 11 */
    12,     /* TCP_S_ALLOCED = 12; not needed but just to be safe */
    12      /* TCP_S_FREE    = 13; not needed but just to be safe   */
};

/* ********************************************************************   */
/* MIB variables                                                          */
/* ********************************************************************   */

#if (!USE_OFFSET)
/* data structure containing all the mib variables   */
struct mib_variables  mib_vars;
#endif

/* variables used to calculate MIB variables   */
dword  sys_up_time;

/* ********************************************************************   */
/* All table and leaf variables that are found in the MIB                 */
/* ********************************************************************   */

/* table used to specify support routines for doing GETs, SETs etc         */
/* on MIB tables and variables                                             */
/* NOTE: the last field in each entry is used to point to the              */
/*       related MIB table entry.  It should be set to 0 in the            */
/*       declaration and will be setup by RTIPs SNMP                       */
/* NOTE: these must be in the same order as they appear in the MIB table   */
/*       but in reverse order due to method used to initialize the ti_mip  */
/*       entries (see hashinit)                                            */
struct tab_info  tabtab[] = 
{
    {sro_get, sro_getf, sro_getn, NULLP_SFUNC, sro_set, 0,}, /* RS232OutputSignalTable */
    {sri_get, sri_getf, sri_getn, NULLP_SFUNC, sri_set, 0,}, /* RS232InputSignalTable */
    {sra_get, sra_getf, sra_getn, NULLP_SFUNC, sra_set, 0,}, /* RS232AsyncTable */
    {srs_get, srs_getf, srs_getn, NULLP_SFUNC, srs_set, 0,}, /* RS232Table */
    {set_get, set_getf, set_getn, NULLP_SFUNC, set_set, 0,}, /* dot3StatsTable */
    {sud_get, sud_getf, sud_getn, NULLP_SFUNC, sud_set, 0,}, /* udpTable */
    {stc_get, stc_getf, stc_getn, stc_verify,  stc_set, 0,}, /* tcpConnTable */
    {snm_get, snm_getf, snm_getn, snm_verify,  snm_set, 0,}, /* ipNetToMediaTable */
    {srt_get, srt_getf, srt_getn, NULLP_SFUNC, srt_set, 0,}, /* ipRoutingTable */
    {sae_get, sae_getf, sae_getn, NULLP_SFUNC, sae_set, 0,}, /* ipAddrTable */
    {sat_get, sat_getf, sat_getn, sat_verify,  sat_set, 0,}, /* atTable  */
    {sif_get, sif_getf, sif_getn, sif_verify,  sif_set, 0 }, /* ifTable */
    /* end of table marker - DO NOT REMOVE!!!!!!   */
    {NULLP_SFUNC, NULLP_SFUNC, NULLP_SFUNC, NULLP_SFUNC, 0}
};

/* Pointer to tabtab; this is done this way due to avoid some compilers   */
/* giving you an error if you extern an array without its size            */
struct tab_info  *  tabtab_ptr = tabtab;

struct var_info  vartab[] = 
{
    {sut_get, sut_set},     /* V_SYSUPTIME - sysUpTime */
#if (INCLUDE_SNMPV2)
    {agt_get, sut_set},     /* V_AGENTTIME - agentTime */
#endif
};

#if (INCLUDE_MIB_STRING)
#define MIB_STRING(X, Y) X, Y,
#else
#define MIB_STRING(X, Y)
#endif
                  
/* ********************************************************************   */
/* MIB TABLE                                                              */
/* ********************************************************************   */
/* NOTE: all entries have the prefix 1.3.6.1.2.1 =                        */
/*       iso.org.dod.internet.mgmt.mib                                    */
/* NOTE: all ASN1_INT, ASN1_COUNTER etc. entries must be long or DWORD    */
struct mib_info  mib[MIB_TABLE_SIZE] = 
{
    { 
      MIB_STRING("system", "")
      {{MIB_OID, 1}, MIB_OID_SIZ + 1}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, 0
    },
    { 
      MIB_STRING("sysDescr", "system.")
      {{MIB_OID, 1, 1, 0}, MIB_OID_SIZ + 3}, 
      ASN1_OCTSTR, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, MIB_VAR(SysDescr), 0 
    },
    { 
      MIB_STRING("sysObjectID", "system.")
      {{MIB_OID, 1, 2, 0}, MIB_OID_SIZ + 3}, 
      ASN1_OBJID, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SysObjectID), 0 
    },
    { 
      MIB_STRING("sysUpTime", "system.")
      {{MIB_OID, 1, 3, 0}, MIB_OID_SIZ + 3}, 
      T_VAR, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&vartab[V_SYSUPTIME], 0 
    },
    { 
      MIB_STRING("sysContact", "system.")
      {{MIB_OID, 1, 4, 0}, MIB_OID_SIZ + 3}, 
      ASN1_OCTSTR, MIB_PUB_READ, MIB_PUB_WRITE, syscontact_verify, MIB_VAR(SysContact), 0 
    },
    { 
      MIB_STRING("sysName", "system.")
      {{MIB_OID, 1, 5, 0}, MIB_OID_SIZ + 3}, 
      ASN1_OCTSTR, MIB_PUB_READ, MIB_PUB_WRITE,sysname_verify, MIB_VAR(SysName), 0
    },
    { 
      MIB_STRING("sysLocation", "system.")
      {{MIB_OID, 1, 6, 0}, MIB_OID_SIZ + 3}, 
      ASN1_OCTSTR, MIB_PUB_READ, MIB_PUB_WRITE, sysloc_verify, MIB_VAR(SysLocation), 0 
    },
    { 
      MIB_STRING("sysServices", "system.")
      {{MIB_OID, 1, 7, 0}, MIB_OID_SIZ + 3}, 
      ASN1_INT, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SysServices),0 
    },
    /* ------------------------------------------------------------------/   */
    { 
      MIB_STRING("if", "")
      {{MIB_OID, 2}, MIB_OID_SIZ + 1}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, 0, 
    },
    { 
      MIB_STRING("ifNumber", "if.")
      {{MIB_OID, 2, 1, 0}, MIB_OID_SIZ + 3}, 
      ASN1_INT, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IfNumber), 0 
    },
    { 
      MIB_STRING("ifTable", "if.")
      {{MIB_OID, 2, 2}, MIB_OID_SIZ + 2}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC,0, 0 
    },
    { 
      MIB_STRING("ifEntry", "if.ifTable.")
      {{MIB_OID, 2, 2, 1}, MIB_OID_SIZ + 3}, 
      T_TABLE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&tabtab[T_IFTABLE], 0
    },
    /* ------------------------------------------------------------------/   */
    { 
      MIB_STRING("at", "")
      {{MIB_OID, 3}, MIB_OID_SIZ + 1}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, 0, 0 
    },
    { 
      MIB_STRING("atTable", "at.")
      {{MIB_OID, 3, 1}, MIB_OID_SIZ + 2}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, 0, 0
    },
    { 
      MIB_STRING("atEntry", "at.atTable.")
      {{MIB_OID, 3, 1, 1}, MIB_OID_SIZ + 3}, 
      T_TABLE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&tabtab[T_ATTABLE], 0
    },
    /* ------------------------------------------------------------------/   */
    { 
      MIB_STRING("ip", "")
      {{MIB_OID, 4}, MIB_OID_SIZ + 1}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_PUB_WRITE, NULLP_SFUNC, 0, 0},                          
  
    { 
      MIB_STRING("ipForwarding", "ip.")
      {{MIB_OID, 4, 1, 0}, MIB_OID_SIZ + 3}, 
      ASN1_INT, MIB_PUB_READ, MIB_PUB_WRITE, NULLP_SFUNC, (PFCHAR)&ip_forwarding, 0 
    },
    { 
      MIB_STRING("ipDefaultTTL", "ip.")
      {{MIB_OID, 4, 2, 0}, MIB_OID_SIZ + 3}, 
      ASN1_INT, MIB_PUB_READ, MIB_PUB_WRITE, ipttl_verify, (PFCHAR)&ip_ttl_val, 0
    },
    { 
      MIB_STRING("ipInReceives", "ip.")
      {{MIB_OID, 4, 3, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpInReceives), 0 
    },
    { 
      MIB_STRING("ipInHdrErrors", "ip.")
      {{MIB_OID, 4, 4, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpInHdrErrors), 0 
    },
    { 
      MIB_STRING("ipInAddrErrors", "ip.")
      {{MIB_OID, 4, 5, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpInAddrErrors), 0 
    },
    { 
      MIB_STRING("ipForwDatagrams", "ip.")
      {{MIB_OID, 4, 6, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpForwDatagrams), 0 
    },
    { 
      MIB_STRING("ipInUnknownProtos", "ip.")
      {{MIB_OID, 4, 7, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpInUnknownProtos), 0 
    },
    { 
      MIB_STRING("ipInDiscards", "ip.")
      {{MIB_OID, 4, 8, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpInDiscards), 0 
    },
    { 
      MIB_STRING("ipInDelivers", "ip.")
      {{MIB_OID, 4, 9, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpInDelivers), 0 
    },
    { 
      MIB_STRING("ipOutRequests", "ip.")
      {{MIB_OID, 4, 10, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpOutRequests), 0 
    },
    { 
      MIB_STRING("ipOutDiscards", "ip.")
      {{MIB_OID, 4, 11, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpOutDiscards), 0 
    },
    { 
      MIB_STRING("ipOutNoRoutes", "ip.")
      {{MIB_OID, 4, 12, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpOutNoRoutes),0 
    },
    { 
      MIB_STRING("ipReasmTimeout", "ip.")
      {{MIB_OID, 4, 13, 0}, MIB_OID_SIZ + 3}, 
      ASN1_INT, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpReasmTimeout), 0 
    },
    { 
      MIB_STRING("ipReasmReqds", "ip.")
      {{MIB_OID, 4, 14, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpReasmReqds),0 
    },
    { 
      MIB_STRING("ipReasmOKs", "ip.")
      {{MIB_OID, 4, 15, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpReasmOKs), 0 
    },
    { 
      MIB_STRING("ipReasmFails", "ip.")
      {{MIB_OID, 4, 16, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpReasmFails), 0 
    },
    { 
      MIB_STRING("ipFragOKs", "ip.")
      {{MIB_OID, 4, 17, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpFragOKs), 0 
    },
    { 
      MIB_STRING("ipFragFails", "ip.")
      {{MIB_OID, 4, 18, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpFragFails), 0 
    },
    { 
      MIB_STRING("ipFragCreates", "ip.")
      {{MIB_OID, 4, 19, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpFragCreates), 0 
    },
    { 
      MIB_STRING("ipAddrTable", "ip.")
      {{MIB_OID, 4, 20}, MIB_OID_SIZ + 2}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, 0, 0 
    },
    { 
      MIB_STRING("ipAddrEntry", "ip.ipAddrTable.")
      {{MIB_OID, 4, 20, 1}, MIB_OID_SIZ + 3}, 
      T_TABLE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&tabtab[T_AETABLE], 0 
    },
    { 
      MIB_STRING("ipRoutingTable", "ip.")
      {{MIB_OID, 4, 21}, MIB_OID_SIZ + 2}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC,0, 0 
    },
    { 
      MIB_STRING("ipRouteEntry", "ip.ipRoutingTable.")
      {{MIB_OID, 4, 21, 1}, MIB_OID_SIZ + 3}, 
      T_TABLE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC,(PFCHAR)&tabtab[T_RTTABLE], 0 
    },
    { 
      MIB_STRING("ipNetToMediaTable", "ip.")
      {{MIB_OID, 4, 22}, MIB_OID_SIZ + 2}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, 0, 0 
    },
    { 
      MIB_STRING("ipNetToMediaEntry", "ip.ipNetToMediaTable.")
      {{MIB_OID, 4, 22, 1}, MIB_OID_SIZ + 3}, 
      T_TABLE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&tabtab[T_NMTABLE], 0 
    },
    { 
      MIB_STRING("ipRoutingDiscards", "ip.")
      {{MIB_OID, 4, 23, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IpRoutingDiscards), 0 
    },
    /* ------------------------------------------------------------------/   */
    { 
      MIB_STRING("icmp", "")
      {{MIB_OID, 5}, MIB_OID_SIZ + 1}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, 0, 0 
    },
    { 
      MIB_STRING("icmpInMsgs", "icmp.")
      {{MIB_OID, 5, 1, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpInMsgs), 0 
    },
    { 
      MIB_STRING("icmpInErrors", "icmp.")
      {{MIB_OID, 5, 2, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpInErrors), 0 
    },
    { 
      MIB_STRING("icmpInDestUnreachs", "icmp.")
      {{MIB_OID, 5, 3, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpInDestUnreachs), 0 
    },
    { 
      MIB_STRING("icmpInTimeExcds", "icmp.")
      {{MIB_OID, 5, 4, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpInTimeExcds), 0 
    },
    { 
      MIB_STRING("icmpInParmProbs", "icmp.")
      {{MIB_OID, 5, 5, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpInParmProbs), 0 
    },
    { 
      MIB_STRING("icmpInSrcQuenchs", "icmp.")
      {{MIB_OID, 5, 6, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpInSrcQuenchs), 0 
    },
    { 
      MIB_STRING("icmpInRedirects", "icmp.")
      {{MIB_OID, 5, 7, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpInRedirects), 0 
    },
    { 
      MIB_STRING("icmpInEchos", "icmp.")
      {{MIB_OID, 5, 8, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpInEchos), 0 
    },
    { 
      MIB_STRING("icmpInEchoReps", "icmp.")
      {{MIB_OID, 5, 9, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpInEchoReps), 0 
    },
    { 
      MIB_STRING("icmpInTimestamps", "icmp.")
      {{MIB_OID, 5, 10, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpInTimestamps), 0 
    },
    { 
      MIB_STRING("icmpInTimestampReps", "icmp.")
      {{MIB_OID, 5, 11, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpInTimestampReps), 0 
    },
    { 
      MIB_STRING("icmpInAddrMasks", "icmp.")
      {{MIB_OID, 5, 12, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpInAddrMasks), 0 
    },
    { 
      MIB_STRING("icmpInAddrMaskReps", "icmp.")
      {{MIB_OID, 5, 13, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpInAddrMaskReps), 0 
    },
    { 
      MIB_STRING("icmpOutMsgs", "icmp.")
      {{MIB_OID, 5, 14, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpOutMsgs), 0 
    },
    { 
      MIB_STRING("icmpOutErrors", "icmp.")
      {{MIB_OID, 5, 15, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpOutErrors), 0 
    },
    { 
      MIB_STRING("icmpOutDestUnreachs", "icmp.")
      {{MIB_OID, 5, 16, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpOutDestUnreachs), 0 
    },
    { 
      MIB_STRING("icmpOutTimeExcds", "icmp.")
      {{MIB_OID, 5, 17, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpOutTimeExcds), 0 
    },
    { 
      MIB_STRING("icmpOutParmProbs", "icmp.")
      {{MIB_OID, 5, 18, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpOutParmProbs), 0 
    },
    { 
      MIB_STRING("icmpOutSrcQuenchs", "icmp.")
      {{MIB_OID, 5, 19, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpOutSrcQuenchs), 0 
    },
    { 
      MIB_STRING("icmpOutRedirects", "icmp.")
      {{MIB_OID, 5, 20, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpOutRedirects), 0 
    },
    { 
      MIB_STRING("icmpOutEchos", "icmp.")
      {{MIB_OID, 5, 21, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpOutEchos), 0 
    },
    { 
      MIB_STRING("icmpOutEchoReps", "icmp.")
      {{MIB_OID, 5, 22, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpOutEchoReps), 0 
    },
    { 
      MIB_STRING("icmpOutTimestamps", "icmp.")
      {{MIB_OID, 5, 23, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpOutTimestamps), 0 
    },
    { 
      MIB_STRING("icmpOutTimestampReps","icmp.")
      {{MIB_OID, 5, 24, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpOutTimestampReps), 0 
    },
    { 
      MIB_STRING("icmpOutAddrMasks", "icmp.")
      {{MIB_OID, 5, 25, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpOutAddrMasks), 0 
    },
    { 
      MIB_STRING("icmpOutAddrMaskReps", "icmp.")
      {{MIB_OID, 5, 26, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(IcmpOutAddrMaskReps), 0 
    },
    /* ------------------------------------------------------------------/   */
    { 
      MIB_STRING("tcp", "")
      {{MIB_OID, 6}, MIB_OID_SIZ + 1}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC,0, 0 
    },
    { 
      MIB_STRING("tcpRtoAlgorithm", "tcp.")
      {{MIB_OID, 6, 1, 0}, MIB_OID_SIZ + 3}, 
      ASN1_INT, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(TcpRtoAlgorithm), 0 
    },
    { 
      MIB_STRING("tcpRtoMin", "tcp.")
      {{MIB_OID, 6, 2, 0}, MIB_OID_SIZ + 3}, 
      ASN1_INT, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(TcpRtoMin), 0 
    },
    { 
      MIB_STRING("tcpRtoMax", "tcp.")
      {{MIB_OID, 6, 3, 0}, MIB_OID_SIZ + 3}, 
      ASN1_INT, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(TcpRtoMax), 0 
    },
    { 
      MIB_STRING("tcpMaxConn", "tcp.")
      {{MIB_OID, 6, 4, 0}, MIB_OID_SIZ + 3}, 
      ASN1_INT, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(TcpMaxConn), 0 
    },
    { 
      MIB_STRING("tcpActiveOpens", "tcp.")
      {{MIB_OID, 6, 5, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(TcpActiveOpens), 0 
    },
    { 
      MIB_STRING("tcpPassiveOpens", "tcp.")
      {{MIB_OID, 6, 6, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(TcpPassiveOpens), 0 
    },
    { 
      MIB_STRING("tcpAttemptFails", "tcp.")
      {{MIB_OID, 6, 7, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(TcpAttemptFails), 0 
    },
    { 
      MIB_STRING("tcpEstabResets", "tcp.")
      {{MIB_OID, 6, 8, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(TcpEstabResets), 0 
    },
    { 
      MIB_STRING("tcpCurrEstab", "tcp.") /* 'gauge' according to RFC1213 */
      {{MIB_OID, 6, 9, 0}, MIB_OID_SIZ + 3},
      ASN1_GAUGE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(TcpCurrEstab), 0
    },
    { 
      MIB_STRING("tcpInSegs", "tcp.")
      {{MIB_OID, 6, 10, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(TcpInSegs), 0 
    },
    { 
      MIB_STRING("tcpOutSegs", "tcp.")
      {{MIB_OID, 6, 11, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(TcpOutSegs), 0 
    },
    { 
      MIB_STRING("tcpRetransSegs", "tcp.")
      {{MIB_OID, 6, 12, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(TcpRetransSegs), 0 
    },
    { 
      MIB_STRING("tcpConnTable", "tcp.")
      {{MIB_OID, 6, 13}, MIB_OID_SIZ + 2}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, 0, 0 
    },
    { 
      MIB_STRING("tcpConnEntry", "tcp.tcpConnTable.")
      {{MIB_OID, 6, 13, 1}, MIB_OID_SIZ + 3}, 
      T_TABLE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC,(PFCHAR)&tabtab[T_TCPTABLE], 0 
    },
    { 
      MIB_STRING("tcpInErrs", "tcp.") /* should be 'counter' according to RFC1213 */
      {{MIB_OID, 6, 14, 0}, MIB_OID_SIZ + 3},
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(TcpInErrs), 0
    },
    { 
      MIB_STRING("tcpOutRsts", "tcp.") /* should be 'counter' according to RFC1213 */
      {{MIB_OID, 6, 15, 0}, MIB_OID_SIZ + 3},
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(TcpOutRsts), 0
    },
    /* ------------------------------------------------------------------/   */
    { 
      MIB_STRING("udp", "")
      {{MIB_OID, 7}, MIB_OID_SIZ + 1}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, 0, 0 
    },
    { 
      MIB_STRING("udpInDatagrams", "udp.")
      {{MIB_OID, 7, 1, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(UdpInDatagrams), 0 
    },
    { 
      MIB_STRING("udpNoPorts", "udp.")
      {{MIB_OID, 7, 2, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(UdpNoPorts), 0 
    },
    { 
      MIB_STRING("udpInErrors", "udp.")
      {{MIB_OID, 7, 3, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(UdpInErrors), 0
    }, 
    { 
      MIB_STRING("udpOutDatagrams", "udp.")
      {{MIB_OID, 7, 4, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(UdpOutDatagrams), 0 
    },
    { 
      MIB_STRING("udpTable", "udp.")
      {{MIB_OID, 7, 5}, MIB_OID_SIZ + 2}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC,0, 0 
    },
    { 
      MIB_STRING("udpEntry", "udp.udpudpTable.")
      {{MIB_OID, 7, 5, 1}, MIB_OID_SIZ + 3}, 
      T_TABLE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&tabtab[T_UDPTABLE], 0 
    },
    /* ------------------------------------------------------------------/   */
    { 
      MIB_STRING("dot3", "transmission.")
      {{MIB_OID, 10, 7}, MIB_OID_SIZ + 2}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, 0, 0 
    },
    { 
      MIB_STRING("dot3StatsTable", "transmission.dot3.")
      {{MIB_OID, 10, 7, 2}, MIB_OID_SIZ + 3}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, 0, 0 
    },
    { 
      MIB_STRING("dot3StatsEntry", "transmission.dot3.dot3StatsTable.")
      {{MIB_OID, 10, 7, 2, 1}, MIB_OID_SIZ + 4}, 
      T_TABLE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&tabtab[T_DOT3STABLE], 0 
    },
    { 
      MIB_STRING("rs232", "transmission.")
      {{MIB_OID, 10, 33}, MIB_OID_SIZ + 2}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, 0, 0 
    },
    { 
      MIB_STRING("rs232Number", "transmission.rs232.")
      {{MIB_OID, 10, 33, 1, 0}, MIB_OID_SIZ + 4}, 
      ASN1_INT, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(Rs232Number), 0 
    },
    { 
      MIB_STRING("rs232PortTable", "transmission.rs232.")
      {{MIB_OID, 10, 33, 2}, MIB_OID_SIZ + 3}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, 0, 0 
    },
    { 
      MIB_STRING("rs232PortEntry", "transmission.rs232.rs232PortTable.")
      {{MIB_OID, 10, 33, 2, 1}, MIB_OID_SIZ + 4}, 
      T_TABLE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&tabtab[T_RS232TABLE], 0 
    },
    { 
      MIB_STRING("rs232AsyncPortTable", "transmission.rs232.")
      {{MIB_OID, 10, 33, 3}, MIB_OID_SIZ + 3}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, 0, 0 
    },
    { 
      MIB_STRING("rs232AsyncPortEntry", "transmission.rs232.rs232AsyncPortTable.")
      {{MIB_OID, 10, 33, 3, 1}, MIB_OID_SIZ + 4}, 
      T_TABLE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&tabtab[T_RS232ATABLE], 0 
    },
    { 
      MIB_STRING("rs232InSigTable", "transmission.rs232.")
      {{MIB_OID, 10, 33, 5}, MIB_OID_SIZ + 3}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, 0, 0 
    },
    { 
      MIB_STRING("rs232InSigEntry", "transmission.rs232.rs232InSigTable.")
      {{MIB_OID, 10, 33, 5, 1}, MIB_OID_SIZ + 4}, 
      T_TABLE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&tabtab[T_RS232ITABLE], 0 
    },
    { 
      MIB_STRING("rs232OutSigTable", "transmission.rs232.")
      {{MIB_OID, 10, 33, 6}, MIB_OID_SIZ + 3}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, 0, 0 
    },
    { 
      MIB_STRING("rs232OutSigEntry", "transmission.rs232.rs232OutSigTable.")
      {{MIB_OID, 10, 33, 6, 1}, MIB_OID_SIZ + 4}, 
      T_TABLE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&tabtab[T_RS232OTABLE], 0 
    },

    /* ------------------------------------------------------------------/   */
    { 
      MIB_STRING("snmp", "")
      {{MIB_OID, 11}, MIB_OID_SIZ + 1}, 
      T_AGGREGATE, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, 0, 0 
    },
    { 
      MIB_STRING("snmpInPkts", "snmp.")
      {{MIB_OID, 11, 1, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpInPkts), 0 
    },
    { 
      MIB_STRING("snmpOutPkts", "snmp.")
      {{MIB_OID, 11, 2, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpOutPkts), 0 
    },
    { 
      MIB_STRING("snmpInBadVersions", "snmp.")
      {{MIB_OID, 11, 3, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpInBadVersions), 0 
    },
    { 
      MIB_STRING("snmpInBadCommunityNames", "snmp.")
      {{MIB_OID, 11, 4, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpInBadCommunityNames), 0 
    },                                     
    { 
      MIB_STRING("snmpInBadCommunityUses", "snmp.")
      {{MIB_OID, 11, 5, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpInBadCommunityUses), 0 
    },
    { 
      MIB_STRING("snmpInASNParseErrs", "snmp.")
      {{MIB_OID, 11, 6, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpInASNParseErrs), 0 
    },
    { 
      MIB_STRING("snmpInTooBigs", "snmp.")
      {{MIB_OID, 11, 8, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpInTooBigs), 0 
    },
    { 
      MIB_STRING("snmpInNoSuchNames", "snmp.")
      {{MIB_OID, 11, 9, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpInNoSuchNames), 0 
    },
    { 
      MIB_STRING("snmpInBadValues", "snmp.")
      {{MIB_OID, 11, 10, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpInBadValues), 0 
    },
    { 
      MIB_STRING("snmpInReadOnlys", "snmp.")
      {{MIB_OID, 11, 11, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpInReadOnlys), 0 
    },
    { 
      MIB_STRING("snmpInGenErrs", "snmp.")
      {{MIB_OID, 11, 12, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpInGenErrs), 0 
    },
    { 
      MIB_STRING("snmpInTotalReqVars", "snmp.")
      {{MIB_OID, 11, 13, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpInTotalReqVars), 0 
    },
    { 
      MIB_STRING("snmpInTotalSetVars", "snmp.")
      {{MIB_OID, 11, 14, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpInTotalSetVars), 0 
    },
    { 
      MIB_STRING("snmpInGetRequests", "snmp.")
      {{MIB_OID, 11, 15, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpInGetRequests), 0 
    },
    { 
      MIB_STRING("snmpInGetNexts", "snmp.")
      {{MIB_OID, 11, 16, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpInGetNexts), 0 
    },
    { 
      MIB_STRING("snmpInSetRequests", "snmp.")
      {{MIB_OID, 11, 17, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpInSetRequests), 0 
    },
    { 
      MIB_STRING("snmpInGetResponses", "snmp.")
      {{MIB_OID, 11, 18, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpInGetResponses), 0 
    },
    { 
      MIB_STRING("snmpInTraps", "snmp.")
      {{MIB_OID, 11, 19, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpInTraps), 0 
    },
    { 
      MIB_STRING("snmpOutTooBigs", "snmp.")
      {{MIB_OID, 11, 20, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpOutTooBigs), 0 
    },
    { 
      MIB_STRING("snmpOutNoSuchNames", "snmp.")
      {{MIB_OID, 11, 21, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpOutNoSuchNames), 0 
    },
    { 
      MIB_STRING("snmpOutBadValues", "snmp.")
      {{MIB_OID, 11, 22, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpOutBadValues), 0 
    },
    { 
      MIB_STRING("snmpOutGenErrs", "snmp.")
      {{MIB_OID, 11, 24, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpOutGenErrs), 0 
    },
    { 
      MIB_STRING("snmpOutGetRequests", "snmp.")
      {{MIB_OID, 11, 25, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpOutGetRequests), 0 
    },
    { 
      MIB_STRING("snmpOutGetNexts", "snmp.")
      {{MIB_OID, 11, 26, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpOutGetNexts), 0 
    },
    { 
      MIB_STRING("snmpOutSetRequests", "snmp.")
      {{MIB_OID, 11, 27, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpOutSetRequests), 0 
    },
    { 
      MIB_STRING("snmpOutGetResponses", "snmp.")
      {{MIB_OID, 11, 28, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpOutGetResponses), 0 
    },
    { 
      MIB_STRING("snmpOutTraps", "snmp.")
      {{MIB_OID, 11, 29, 0}, MIB_OID_SIZ + 3}, 
      ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpOutTraps), 0 
    },
    { 
      MIB_STRING("snmpEnableAuthenTraps", "snmp.")
      {{MIB_OID, 11, 30, 0}, MIB_OID_SIZ + 3}, 
      ASN1_INT, MIB_PUB_READ, MIB_PUB_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(SnmpOutEnableAuthTraps), 0 
    },

#if (INCLUDE_SNMPV2)
    /* ------------------------------------------------------------------/   */
    /* USEC MIB                                                              */
    /* USEC agent section                                                    */
    { 
        MIB_STRING("agentID",
            "snmpModules.usecMIB.usecMIBObjects.usecAgent.") 
        {{V2_MIB_OID,6,1,1,1,0}, V2_MIB_OID_SIZ + 5}, 
        ASN1_OCTSTR, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)MIB_VAR(AgentID),0 
    },
    { 
        MIB_STRING("agentBoots",
            "snmpModules.usecMIB.usecMIBObjects.usecAgent.") 
        {{V2_MIB_OID,6,1,1,2,0}, V2_MIB_OID_SIZ + 5}, 
        ASN1_UINT32, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(AgentBoots),0 
    },
    { 
        MIB_STRING("agentTime",
            "snmpModules.usecMIB.usecMIBObjects.usecAgent.") 
        {{V2_MIB_OID,6,1,1,3,0}, V2_MIB_OID_SIZ + 5}, 
        T_VAR, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&vartab[V_AGENTTIME], 0 
    },
    { 
        MIB_STRING("agentSize",
            "snmpModules.usecMIB.usecMIBObjects.usecAgent.") 
        {{V2_MIB_OID,6,1,1,4,0}, V2_MIB_OID_SIZ + 5}, 
        ASN1_INT, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(AgentSize),0 
    },
    /* USEC statistics section   */
    { 
        MIB_STRING("usecStatsUnsupportedQos",
            "snmpModules.usecMIB.usecMIBObjects.usecStats.") 
        {{V2_MIB_OID,6,1,2,1,0}, V2_MIB_OID_SIZ + 5}, 
        ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(UsecStatsUnsupportedQos),0 
    },
    { 
        MIB_STRING("usecStatsNotInWindows",
            "snmpModules.usecMIB.usecMIBObjects.usecStats.") 
        {{V2_MIB_OID,6,1,2,2,0}, V2_MIB_OID_SIZ + 5}, 
        ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(UsecStatsNotInWindows),0 
    },
    { 
        MIB_STRING("usecStatsUnknownUserNames",
            "snmpModules.usecMIB.usecMIBObjects.usecStats.") 
        {{V2_MIB_OID,6,1,2,3,0}, V2_MIB_OID_SIZ + 5}, 
        ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(UsecStatsUnknownUserNames),0 
    },
    { 
        MIB_STRING("usecStatsWrongDigestValues",
            "snmpModules.usecMIB.usecMIBObjects.usecStats.") 
        {{V2_MIB_OID,6,1,2,4,0}, V2_MIB_OID_SIZ + 5}, 
        ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(UsecStatsWrongDigestValues),0 
    },
    { 
        MIB_STRING("usecStatsUnknownContexts",
            "snmpModules.usecMIB.usecMIBObjects.usecStats.") 
        {{V2_MIB_OID,6,1,2,5,0}, V2_MIB_OID_SIZ + 5}, 
        ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(UsecStatsUnknownContexts),0 
    },
    { 
        MIB_STRING("usecStatsBadParameters",
            "snmpModules.usecMIB.usecMIBObjects.usecStats.") 
        {{V2_MIB_OID,6,1,2,6,0}, V2_MIB_OID_SIZ + 5}, 
        ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(UsecStatsBadParameters),0 
    },
    { 
        MIB_STRING("usecStatsUnauthorizedOperations",
            "snmpModules.usecMIB.usecMIBObjects.usecStats.") 
        {{V2_MIB_OID,6,1,2,7,0}, V2_MIB_OID_SIZ + 5}, 
        ASN1_COUNTER, MIB_PUB_READ, MIB_NO_WRITE, NULLP_SFUNC, (PFCHAR)&MIB_VAR(UsecStatsUnauthorizedOperations),0 
    },
#endif
};

/* ********************************************************************   */
/* HASH TABLE                                                             */
/* ********************************************************************   */

/* hash table   */
PSNHNODE  snhtab[S_HTABSIZ];

/* allocate entries to be inserted into hash table; one for every mib entry   */
struct snhnode  hashnode[MIB_TABLE_SIZE];

