/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  Interface between SNMP and Treck stack tables/variables
 * Filename:     trlocal.c
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Jul 29 2003 15:12:34  $
 * Version:  $Revision:   1.1  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */

/* ANSI includes */
#include <string.h>

/* Intramodule includes */
#include "trdefs.h"
#include "trv3def.h"
#include "trasn1.h"
#include "trsnmp.h"
#include "trimpl.h"
#include "trmib.h"
#include "trconsts.h"
#include "trmib2.h"

#ifdef TM_SNMP_AGENT_V3
#include "trsnmpv3.h"
#include "trdeskey.h"
#endif /* TM_SNMP_AGENT_V3 */

#include "trcfg.h"
#include "trconcpt.h"

#include "trregstr.h"
#include "trintapi.h"

/* constant declarations and enumerations */
#define TM_FIRST_REAL_INTERFACE		2

/* type definitions */
/** in 'struct n2m_entry' and other structs defined in trmib2.h all IP
    addresses and ports are in the network order
**/

/* local function prototypes */
static int tfSendColdstartTraps (void);
static void tfSetIpAddrTableEntry(
    ttDeviceEntryPtr devPtr, int mHomeIndex,
    struct tsMib2IpAddrEntry *ip_addr_table);

#ifdef TM_USE_IPV4
#if (defined(TM_OPTIMIZE_MANY_MHOMES) && !defined(TM_SINGLE_INTERFACE_HOME))
static ttIpAddrEntryPtr tf4GetNextSortedIpAddr(
    tt4IpAddress ipAddr,
    ttSortedIpAddrCachePtr ipAddrCachePtr);
#endif /* TM_OPTIMIZE_MANY_MHOMES and not TM_SINGLE_INTERFACE_HOME */
#endif /* TM_USE_IPV4 */

#ifdef TM_TRECK_OS
static ttDeviceEntryPtr tfIfIndexToDevice (int);
#endif /* TRECK_OS */

/* static const tables */

/* macro definitions */

struct tsSysorIn
{
    oid auth_id[TM_SNMP_MAX_NAME_LEN];
    int auth_id_len;
    char auth_descr[MAX_STRING_LEN];
    int auth_descr_len;
};
const struct tsSysorIn tvSysorInit[] =
{
    {{1,3,6,1,6,3,1}, 7,         "The MIB Module from SNMPv2 entities", 35},
    {{1,3,6,1,6,3,10,3,1,1}, 10, "SNMP Management Architecture MIB", 32},
    {{1,3,6,1,6,3,11,3,1,1}, 10, "Message Processing and Dispatching MIB", 38},
    {{1,3,6,1,6,3,15,2,1,1}, 10, "USM User MIB", 12},
    {{1,3,6,1,6,3,16,2,1,1}, 10, "VACM MIB", 12}};

/******************************************************/

static int
tfSendColdstartTraps ()
{
    int n;
#ifdef TM_SNMP_AGENT_V2C
    struct tsSnmpTrapVarBind *pass, *start_pass = NULL;
    int pdu_error;
	char *macPtr;
	int  lengthPtr;
/***    for v2Trap      ***/
/***
    oid time[] = { 1, 3, 6, 1, 2, 1, 1, 3, 0 };
    oid cold_oid[] = { 1, 3, 6, 1, 6, 3, 1, 1, 4, 1, 0 };
    oid cold_trap[] = { 1, 3, 6, 1, 6, 3, 1, 1, 5, 1, 0 };
***/
    oid mac_oid[] = { 1, 3, 6, 1, 4, 1, 1855, 2, 64, 2, 3, 2 };

	oid *time, *cold_oid, *cold_trap;
    long timev;
#endif /* TM_SNMP_AGENT_V2C */
/***    end for v2Trap  ***/
    tm_snmp_log_msg1 (
        "%s: AGENT STARTED, sending ColdStart\n", "tfSendColdstartTraps");

    n = tfSendTrapsV1 (TM_SNMP_TRAP_COLDSTART, 0, 0);
    tm_snmp_log_msg2 (
        "%s: send SNMP_TRAP_COLDSTART returned %d\n", "tfSendColdstartTraps",
        n);

#ifdef TM_SNMP_AGENT_V2C
    time = (oid *)tm_snmp_malloc(9 * sizeof(oid));

    if(!time)
    {
        tm_snmp_log_msg0("Cannot allocate time OID\n");
        return -1;
    }
    *time = *(time + 3) = *(time + 5) = *(time + 6) = 1;
    *(time + 1) = *(time + 7) = 3;
    *(time + 2) = 6;
    *(time + 4) = 2;
    *(time + 8) = 0;
    cold_oid = (oid *)tm_snmp_malloc(11 * sizeof(oid));
    if(!cold_oid)
    {
        tm_snmp_free(time);
        tm_snmp_log_msg0("Cannot allocate cold_oid OID\n");
        return -1;
    }
    cold_trap = (oid *)tm_snmp_malloc(11 * sizeof(oid));
    if(!cold_trap)
    {
        tm_snmp_free(time);
        tm_snmp_free(cold_oid);
        tm_snmp_log_msg0("Cannot allocate cold_trap OID\n");
        return -1;
    }
    *cold_oid = *cold_trap = *(cold_oid + 3) = *(cold_trap + 3) =
        *(cold_oid + 6) = *(cold_trap + 6) = *(cold_oid + 7) = *(cold_trap + 7) = 1;
    *(cold_oid + 1) = *(cold_trap + 1) = *(cold_oid + 5) = *(cold_trap + 5) = 3;
    *(cold_oid + 2) = *(cold_trap + 2) = *(cold_oid + 4) = *(cold_trap + 4) = 6;
    *(cold_oid + 8) = 4;
    *(cold_oid + 9) = *(cold_trap + 9) = 1;
    *(cold_oid + 10) = *(cold_trap + 10) = 0;
    *(cold_trap + 8) = 5;

    timev = tfGetMibUptime ();
    pass = start_pass = tfFillTrapVars (
        time, 9, TM_SNMP_TIMETICKS, &timev, 1, &pdu_error);
    if (pdu_error)
    {
        tm_snmp_log_msg2 (
            "%s: Can't build SPEC_TRAP_RS, err = %x\n",
            "tfSendColdstartTraps", pdu_error);
        tm_snmp_free(time);
        tm_snmp_free(cold_oid);
        tm_snmp_free(cold_trap);
        tfFreeBindings (start_pass);
        return -1;
    }
    pass->next = tfFillTrapVars (
        cold_oid, 11, ASN_OBJECT_ID, cold_trap, 11, &pdu_error);
    if (pdu_error)
    {
        tm_snmp_log_msg2 (
            "%s: Can't build SPEC_TRAP_RS, err = %x\n",
            "tfSendColdstartTraps", pdu_error);
        tm_snmp_free(time);
        tm_snmp_free(cold_oid);
        tm_snmp_free(cold_trap);
        tfFreeBindings (start_pass);
        return -1;
    }

	/* Get the mac address of the first real interface (not loopback) and add this to the trap */
	macPtr = (char*)tfIfGroupInfoGet (TM_FIRST_REAL_INTERFACE, TM_MIB_IFPHYSADDR, &lengthPtr);
    pass->next->next = tfFillTrapVars (
        mac_oid, 12, ASN_OCTET_STR, macPtr, lengthPtr, &pdu_error);
    if (pdu_error)
    {
        tm_snmp_log_msg2 (
            "%s: Can't build SPEC_TRAP_RS, err = %x\n",
            "tfSendColdstartTraps", pdu_error);
        tm_snmp_free(time);
        tm_snmp_free(cold_oid);
        tm_snmp_free(cold_trap);
        tfFreeBindings (start_pass);
        return -1;
    }

    n = tfSendTrapsV2 (start_pass);
    tm_snmp_log_msg2 (
        "%s: send V2 SNMP_TRAP_COLDSTART returned %d\n",
        "tfSendColdstartTraps", n);

#ifndef TM_SNMP_AGENT_V3
    tm_snmp_free(time);
    tm_snmp_free(cold_oid);
    tm_snmp_free(cold_trap);
#endif /* TM_SNMP_AGENT_V3 */
    tfFreeBindings (start_pass);
#endif /* TM_SNMP_AGENT_V2C */

#ifdef TM_SNMP_AGENT_V3
    pass = start_pass = tfFillTrapVars (
        time, 9, TM_SNMP_TIMETICKS, &timev, 1, &pdu_error);
    if (pdu_error)
    {
        tm_snmp_log_msg2 (
            "%s: Can't build SPEC_TRAP_RS, err = %x\n",
            "tfSendColdstartTraps", pdu_error);
        tfFreeBindings (start_pass);
        tm_snmp_free(time);
        tm_snmp_free(cold_oid);
        tm_snmp_free(cold_trap);
        return -1;
    }
    pass->next = tfFillTrapVars (
        cold_oid, 11, ASN_OBJECT_ID, cold_trap, 11, &pdu_error);
    if (pdu_error)
    {
        tm_snmp_log_msg2 (
            "%s: Can't build SPEC_TRAP_RS, err = %x\n",
            "tfSendColdstartTraps", pdu_error);
        tfFreeBindings (start_pass);
        tm_snmp_free(time);
        tm_snmp_free(cold_oid);
        tm_snmp_free(cold_trap);
        return -1;
    }

    n = tfSendTrapsV3 (start_pass);
    tm_snmp_log_msg2 (
        "%s: send V3 SNMP_TRAP_COLDSTART returned %d\n",
        "tfSendColdstartTraps", n);

    tm_snmp_free(time);
    tm_snmp_free(cold_oid);
    tm_snmp_free(cold_trap);
    tfFreeBindings (start_pass);
#endif /* TM_SNMP_AGENT_V3 */
    return n;
}


/**********************************************************************/

int
tfSendTrapsV1 (int generic_trap, int specific_trap,
               struct tsSnmpTrapVarBind *varbinds)
{
    int m, n;

/* initialize default values */
    n = -1; /* assume failed */

    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock)
        return TM_SNMP_RECORD_LOCKED;
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock = 1;

    for (m = 0; m < TM_SNMP_MAX_NUM_TRAP_SINKS; m++)
    {
        if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpTrap[m].stpSocket
            != TM_SOCKET_ERROR)
        {
            n = tfSendTrapV1 (
                &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpTrap[m],
                generic_trap, specific_trap, varbinds);
            if (n)
            {
                tm_snmp_log_msg4 (
                    "send generic %d, specific %d, %d returned %d\n",
                    generic_trap,
                    specific_trap,
                    m, n);
            }
            else
            {
                tm_snmp_log_msg4 (
                    "send generic %d, specific %d, %d returned %d\n",
                    generic_trap,
                    specific_trap,
                    m, n);
            }
        }
    }
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpRecordLock.snmpTrapLock = 0;
    return n;
}

/**********************************************************************/

#ifdef TM_TRECK_OS

/**********************************************************************/

/*
 ** tfAgentInitialize
 *
 *  PARAMETERS:
 *      mib2_status:
 *          Indicates which MIB-II group is not under SNMP agent control.
 *      When set to 0, indicates all MIB-II groups except system and snmp
 *      are not under agent control.
 *
 *  DESCRIPTION:    Performs agent initialization (sockets,
 *      communities, trap receivers, etc.). A value of 0 indicates
 *      that the default value applies, because the field hasn't been
 *      initialized.
 *
 *  RETURNS:        The socket descriptor for the SNMP agent listen
 *                  socket.
 *
 */
int
tfAgentInitialize (int *mib2_status)
{
    int                 socketDescriptor;
    struct sal_sockaddr_in me;
    struct tsMibSnmp   * mib_snmp;
    struct tsMibSystem * mib_system;
    int                 retCode;
#ifdef TM_SNMP_LOGGING
    int                 errorCode;
#endif /* TM_SNMP_LOGGING */
    int i;
    mib_system = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSystem;
    mib_snmp = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->mibSnmp;

/* Treck OS doesn't use the SNMP log buffer, since it has its own logging.
   Refer to tm_context(tvLogCtrlBlkPtr), also internal API tfWalkLog(). */

    me.sin_family = AF_INET;
    tm_ip_copy(TM_IP_ZERO, me.sin_addr);
    if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpPort)
    {
        me.sin_port = sal_htons(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpPort);
    }
    else
    {
        me.sin_port = sal_htons(TM_SNMP_DEF_PORT);
    }

    retCode = TM_SOCKET_ERROR;
    socketDescriptor = sal_socket(SAL_AF_INET, SAL_SOCK_DGRAM, 0);
    if (socketDescriptor != TM_SOCKET_ERROR)
    {
        tm_snmp_log_msg2 ("%s: snmp socket = %d\n", "tfAgentInitialize",
                       socketDescriptor);

        retCode = sal_bind(socketDescriptor, (struct sal_sockaddr *) &me,
                         sizeof (me) );
        if (retCode != TM_SOCKET_ERROR)
        {
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpTrap[0].stpSourceIp
                = tfGetRouterId ();
            tm_snmp_log_msg2 (
                "%s:source ip = %lx\n",  "tfAgentInitialize",
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[0].stpSourceIp);
            if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpReadCommunities[0][0] == '\0')
            {
                tm_snmp_strcpy (
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpReadCommunities[0], TM_SNMP_READ_COMMUNITY);
            }
            if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpWriteCommunities[0][0] == '\0')
            {
                tm_snmp_strcpy (
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpWriteCommunities[0], TM_SNMP_WRITE_COMMUNITY);
            }
            if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpTrap[0].stpSocket == TM_SOCKET_ERROR)
            {
                if(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                   snmpTrap[0].stpEnterpriseNum == 0)
                {
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                        snmpTrap[0].stpEnterpriseNum =
                        TM_DEFAULT_ENTERPRISE_NUMBER;
                    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                        snmpTrap[0].stpEnterpriseLen =
                        TM_DEFAULT_ENTERPRISE_LENGTH;
                }
                /*
                    Older implementation using default ip to send traps
                */
#ifdef SNMP_TRAP_USE_DEFAULT_PORT_IP

                tm_ip_copy(sal_inet_addr (TM_SNMP_TRAP_DEST_ADDR),
                           ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                           snmpTrap[0].stpDestIp);
                tm_snmp_strcpy (
                    (char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpTrap[0].stpCommunity,
                    TM_SNMP_TRAP_COMMUNITY);
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpTrap[0].stpCommunityLen =
                tm_snmp_strlen (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                                snmpTrap[0].stpCommunity);
                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpTrap[0].stpRemotePort = TM_SNMP_TRAP_DEF_PORT;
#endif/*SNMP_TRAP_USE_DEFAULT_PORT_IP*/

                ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpTrap[0].stpSocket =
                    sal_socket (AF_INET, SOCK_DGRAM, 0);
#ifdef TM_SNMP_LOGGING
                if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                    snmpTrap[0].stpSocket == TM_SOCKET_ERROR)
                {
                    errorCode = sal_getsocketerror(TM_SOCKET_ERROR);
                    tm_snmp_log_msg2 (
                        "%s: Cannot setup trap socket. err = %d."
                        " Continue w/o traps\n",
                        "tfAgentInitialize", errorCode);
                }
#endif /* TM_SNMP_LOGGING */
            }

            mib_system->sysUpTime = 0;
            tm_snmp_strcpy (
                mib_system->sysVersionDescription, tvSnmpSysDescription);
            tm_snmp_strcpy (mib_system->sysContact, tvSnmpSysContact);
            tm_snmp_strcpy (mib_system->sysName, tvSnmpSysName);
            tm_snmp_strcpy (mib_system->sysLocation, tvSnmpSysLocation);
            tm_snmp_memcpy (
                mib_system->sysVersionId, tvSnmpSysObjid,
                tvSnmpSysObjidLen * sizeof (oid));
            mib_system->sysVersionIdLen =
                (unsigned char)(tvSnmpSysObjidLen * sizeof (oid));
            mib_system->sysServices = tvSnmpSysServices;
            mib_snmp->snmpEnableAuthTraps = 1;
/***************
if((ret_code = initialize_mibsII()) < 0)
    *mib2_status = ret_code;
else
****************/
            *mib2_status = 0;

            tm_kernel_set_critical;
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpStartTime = tvTime;
            tm_kernel_release_critical;

#ifdef TM_SNMP_AGENT_V3
            if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpUserAuthPswd[0] == '\0')
                tm_snmp_strcpy (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                                snmpUserAuthPswd,
                    TM_SNMP_USER_AUTH_PSWD);
            if (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpUserPrivacyPswd[0] == '\0')
                tm_snmp_strcpy (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                                snmpUserPrivacyPswd,
                    TM_SNMP_USER_PRIVACY_PSWD);

            tfInitializeV3 ();
#endif /* TM_SNMP_AGENT_V3 */

            if(tm_ip_not_zero(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                           snmpTrap[0].stpDestIp) )
            {
                tfSendColdstartTraps ();
            }
            tm_snmp_log_msg1 (
                "Returning socket = %d.\n",
                socketDescriptor);
        }
    }
#ifdef TM_SNMP_LOGGING
    if (retCode == TM_SOCKET_ERROR)
    {
        errorCode = sal_getsocketerror(socketDescriptor);
        if(errorCode == E_ADDRINUSE)
        {
            tm_snmp_log_msg2 (
                "%s: Can't bind, port %d is in use\n",
                "tfAgentInitialize", me.sin_port);
        }
        else
        {
            tm_snmp_log_msg2 (
                "%s: socket error %d.\n",
                "tfAgentInitialize", errorCode);
        }
    }
#endif /* TM_SNMP_LOGGING */

    for(i = 0; i < NUM_SYSORENTRIES; i++)
    {
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->my_mib_sysor[i].sysOrindex = i + 1;
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->my_mib_sysor[i].sysOridLen =
            tvSysorInit[i].auth_id_len;
        tm_snmp_memcpy(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->my_mib_sysor[i].sysOrid,
            tvSysorInit[i].auth_id, tvSysorInit[i].auth_id_len * sizeof(oid));
        tm_strncpy(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->my_mib_sysor[i].sysOrdescription,
            tvSysorInit[i].auth_descr, tvSysorInit[i].auth_descr_len);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->my_mib_sysor[i].sysOruptime = 0;
    }

    return socketDescriptor;
}
#endif /* TRECK_OS */


/**********************************************************************/
/*
 ** tfGetMibUptime
 *
 *  PARAMETERS:         None.
 *
 *  DESCRIPTION:        Finds a MIB-II variable sysUptime.
 *
 *  RETURNS:            None.
 *
 */

#ifdef TM_TRECK_OS
long
tfGetMibUptime (void)
{
    long elapsedTime;

    tm_kernel_set_critical;
    elapsedTime = (long)((tt32Bit) tvTime
                         - (tt32Bit) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                         snmpStartTime);
    tm_kernel_release_critical;
    elapsedTime /= 10; /* SNMP units are hundredths of a second */

    tm_snmp_log_msg1 ("sysUpTime = %lu", elapsedTime);

    return elapsedTime;
}
#endif /* TRECK_OS */

/**********************************************************/
/*
 ** set_addr_port
 *
 *  PARAMETERS:         address(IN) - pointer to sockaddr_in struct;
 *          from(IN)    - pointer to saddr struct.
 *
 *  DESCRIPTION:        Sets an IP address and a port number.
 *
 *  RETURNS:            None.
 *
 */
void
tfSetAddrPort (struct sockaddr_in *address, struct sockaddr_in *from)
{
    tm_snmp_bzero ((char *) address, sizeof (struct sockaddr_in));
    address->sin_family = AF_INET;
    address->sin_port = from->sin_port;
    address->sin_addr = from->sin_addr;
    return;
}


/**********************************************************/
/*
 ** set_trap_addr_port
 *
 *  PARAMETERS:         iad(IN)     - pointer to isaddr struct;
 *          trap_p(IN)  - pointer to trap_parameters struct.
 *
 *  DESCRIPTION:        Sets an IP address and a port number for a trap
 *          recipient.
 *
 *  RETURNS:            None.
 *
 */

void
tfSetTrapAddrPort (struct sockaddr_in *iad, struct tsSnmpTrapParms *trap_p)
{
    tm_trace_func_entry(tfSetTrapAddrPort);

    tm_snmp_bzero ((char *) iad, sizeof (struct sockaddr_in));
    iad->sin_family = AF_INET;
    iad->sin_port = sal_htons(trap_p->stpRemotePort);
    iad->sin_addr = trap_p->stpDestIp;

    tm_snmp_log_msg2 (
        "sending trap to %x:%d\n", iad->sin_addr, iad->sin_port);

    tm_trace_func_exit(tfSetTrapAddrPort);
    return;
}

/**************************************************************
    ALL SPECIFIC TRECK ROUTINES COME HERE
**************************************************************/
#ifdef TM_TRECK_OS

/****************************************************************************
* FUNCTION: tfGetNumberIfs
*
* PURPOSE: This function retrieves the number of interfaces in the system.
*
* PARAMETERS:
*   None
*
* RETURNS:
*   Number of interfaces in the system
*
* NOTES:
*
****************************************************************************/
int
tfGetNumberIfs (void)
{
    tm_trace_func_entry(tfGetNumberIfs);

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpGlobalReturnU.snmpLongReturn =
        tm_context(tvAddedInterfaces);

    tm_trace_func_exit_rc(
        tfGetNumberIfs,
        (int) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpGlobalReturnU.snmpLongReturn);

    return ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpGlobalReturnU.snmpLongReturn;
}

/****************************************************************************
* FUNCTION: tfIfGroupInfoGet
*
* PURPOSE: This function retrieves parameters and statistics values on a
*   given interface.
*
* PARAMETERS:
*   interfaceIndex:
*       Interface number (1-based index).
*   what:
*       Magic number identifying a member of MIB-II interface group.
*
* RETURNS:
*   NULL:
*       The parameter/statistics value was not found.
*   != NULL:
*       Pointer to the found parameter/statistics value.
*
* NOTES:
*
****************************************************************************/
long *
tfIfGroupInfoGet (int interfaceIndex, unsigned char what, int *lengthPtr)
{
    ttDeviceEntryPtr devPtr;
    long *returnBuf;
    long longReturn;
    int isLongReturn;
    oid ifSpecific[] = { 0, 0 };

    tm_trace_func_entry(tfIfGroupInfoGet);

/* initialize default values */
    longReturn = 0;

    if ((unsigned int)interfaceIndex == ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpCache.snmpIfcIndex && interfaceIndex != 0)
    {
        devPtr = (ttDeviceEntryPtr) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpCache.snmpIfcDevPtr;
        tm_snmp_log_msg1 (
            "FOUND cache entry interface %d\n", interfaceIndex);
    }
    else
    {
        devPtr = tfIfIndexToDevice (interfaceIndex);
        if (devPtr != (ttDeviceEntryPtr) 0)
        {
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpCache.snmpIfcIndex
                = interfaceIndex;
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpCache.snmpIfcDevPtr
                = devPtr;
            tm_snmp_log_msg1 (
                "REPLACED cache entry interface %d\n", interfaceIndex);
        }
    }
    if (devPtr != (ttDeviceEntryPtr) 0)
    {
        isLongReturn = 1;
        returnBuf = (long *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpBufReturn;
        *lengthPtr = sizeof (long);

        switch (what)
        {
        case TM_MIB_IFINDEX:
            longReturn = devPtr->devIndex;
            break;
        case TM_MIB_IFDESCR:
            isLongReturn = 0;
            *lengthPtr = tm_snmp_strlen (devPtr->devNameArray);
            tm_snmp_strcpy (returnBuf, devPtr->devNameArray);
            break;
        case TM_MIB_IFTYPE:
            switch (devPtr->devLinkLayerProtocol)
            {
            case TM_LINK_LAYER_ETHERNET:
                longReturn = 6;
                break;
            case TM_LINK_LAYER_PPP:
                longReturn = 23;
                break;
            case TM_LINK_LAYER_SLIP:
                longReturn = 28;
                break;
            case TM_LINK_LAYER_NULL:
                longReturn = 24;
                break;
            default:
                longReturn = 1;
                break;
            }
            break;
        case TM_MIB_IFMTU:
            longReturn = devPtr->devMtu;
            break;
        case TM_MIB_IFSPEED:
            switch (devPtr->devLinkLayerProtocol)
            {
            case TM_LINK_LAYER_ETHERNET:
                longReturn = 10000000UL;
                break;
            default:
                longReturn = 0UL;
                break;
            }
            break;
        case TM_MIB_IFPHYSADDR:
            isLongReturn = 0;
            *lengthPtr = (int) devPtr->devPhysAddrLength;
            tm_snmp_bcpy (
                returnBuf, (unsigned char *) devPtr->devPhysAddrArr,
                (unsigned int) devPtr->devPhysAddrLength);
            break;
        case TM_MIB_IFADMINSTATUS:
            if ((devPtr->devFlag & TM_DEV_CONNECTING) ||
                (devPtr->devFlag & (TM_DEV_CONNECTED | TM_DEV_OPENED)))
                longReturn = TM_SNMP_UP;
            else
                longReturn = TM_SNMP_DOWN;
            break;
        case TM_MIB_IFOPERSTATUS:
            if (devPtr->devFlag & (TM_DEV_CONNECTED | TM_DEV_OPENED))
                longReturn = TM_SNMP_UP;
            else if (devPtr->devFlag & TM_DEV_CONNECTING)
                longReturn = TM_SNMP_DORMANT;
            else
                longReturn = TM_SNMP_DOWN;
            break;
        case TM_MIB_IFLASTCHANGE:
            longReturn = devPtr->devLastChange;
            break;
        case TM_MIB_IFINOCTETS:
            longReturn = devPtr->devInOctets;
            break;
        case TM_MIB_IFINUCASTPKTS:
            longReturn = devPtr->devInUcastPkts;
            break;
        case TM_MIB_IFINNUCASTPKTS:
            longReturn =
                devPtr->devInBroadcastPkts + devPtr->devInMulticastPkts;
            break;
        case TM_MIB_IFINDISCARDS:
            longReturn = devPtr->devInDiscards;
            break;
        case TM_MIB_IFINERRORS:
            longReturn = devPtr->devInErrors;
            break;
        case TM_MIB_IFINUNKNOWNPROTOS:
            longReturn = devPtr->devInUnknownProtos;
            break;
        case TM_MIB_IFOUTOCTETS:
            longReturn = devPtr->devOutOctets;
            break;
        case TM_MIB_IFOUTUCASTPKTS:
            longReturn = devPtr->devOutUcastPkts;
            break;
        case TM_MIB_IFOUTNUCASTPKTS:
            longReturn =
                devPtr->devOutBroadcastPkts + devPtr->devOutMulticastPkts;
            break;
        case TM_MIB_IFOUTDISCARDS:
            longReturn = devPtr->devOutDiscards;
            break;
        case TM_MIB_IFOUTERRORS:
            longReturn = devPtr->devOutErrors;
            break;
        case TM_MIB_IFOUTQLEN:
            longReturn = devPtr->devOutQLen;
            break;
        case TM_MIB_IFSPECIFIC:
            isLongReturn = 0;
            *lengthPtr = 2;
            tm_snmp_bcpy (
                returnBuf, (unsigned char *) ifSpecific, sizeof(ifSpecific));
            break;
        default:
            tm_snmp_log_msg0 ("Reached default case in tfIfGroupInfoGet\n");
/*      should NEVER get here   */
            isLongReturn = 0;
            *lengthPtr = 0;
            returnBuf = (long *) 0;
            break;
        }
        if (isLongReturn)
        {
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                snmpGlobalReturnU.snmpLongReturn = longReturn;
        }
    }
    else
    {
        *lengthPtr = 0;
        returnBuf = (long *) 0;
    }

    tm_trace_func_exit(tfIfGroupInfoGet);

    return returnBuf;
}

/****************************************************************************
* FUNCTION: tfIcmpGroupInfoGet
*
* PURPOSE: This function retrieves a value of an object in icmp group. The
*   calling function must specify which object by using the "what" argument.
*
* PARAMETERS:
*   what:
*       magic number identifying a member of MIB-II icmp group
*
* RETURNS:
*   NULL:
*       The object value was not found.
*   != NULL:
*       Pointer to the found object value.
*
* NOTES:
*
****************************************************************************/
long *
tfIcmpGroupInfoGet (unsigned char what)
{
    long *returnBuf = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpGlobalReturnU.snmpLongReturn;

    tm_trace_func_entry(tfIcmpGroupInfoGet);

    switch (what)
    {
    case TM_MIB_ICMPINMSGS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn =
            tm_context (tvIcmpData).icmpInMsgs;
        break;
    case TM_MIB_ICMPINERRORS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpInErrors;
        break;
    case TM_MIB_ICMPINDESTUNREACHS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpInDestUnreachs;
        break;
    case TM_MIB_ICMPINTIMEEXCDS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpInTimeExcds;
        break;
    case TM_MIB_ICMPINPARMPROBS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpInParmProbs;
        break;
    case TM_MIB_ICMPINSRCQUENCHS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpInSrcQuenchs;
        break;
    case TM_MIB_ICMPINREDIRECTS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpInRedirects;
        break;
    case TM_MIB_ICMPINECHOS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpInEchos;
        break;
    case TM_MIB_ICMPINECHOREPS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpInEchoReps;
        break;
    case TM_MIB_ICMPINTIMESTAMPS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpInTimestamps;
        break;
    case TM_MIB_ICMPINTIMESTAMPREPS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpInTimestampReps;
        break;
    case TM_MIB_ICMPINADDRMASKS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpInAddrMasks;
        break;
    case TM_MIB_ICMPINADDRMASKREPS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpInAddrMaskReps;
        break;
    case TM_MIB_ICMPOUTMSGS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpOutMsgs;
        break;
    case TM_MIB_ICMPOUTERRORS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpOutErrors;
        break;
    case TM_MIB_ICMPOUTDESTUNREACHS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpOutDestUnreachs;
        break;
    case TM_MIB_ICMPOUTTIMEEXCDS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpOutTimeExcds;
        break;
    case TM_MIB_ICMPOUTPARMPROBS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpOutParmProbs;
        break;
    case TM_MIB_ICMPOUTSRCQUENCHS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpOutSrcQuenchs;
        break;
    case TM_MIB_ICMPOUTREDIRECTS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpOutRedirects;
        break;
    case TM_MIB_ICMPOUTECHOS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpOutEchos;
        break;
    case TM_MIB_ICMPOUTECHOREPS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpOutEchoReps;
        break;
    case TM_MIB_ICMPOUTTIMESTAMPS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpOutTimestamps;
        break;
    case TM_MIB_ICMPOUTTIMESTAMPREPS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpOutTimestampReps;
        break;
    case TM_MIB_ICMPOUTADDRMASKS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpOutAddrMasks;
        break;
    case TM_MIB_ICMPOUTADDRMASKREPS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIcmpData).icmpOutAddrMaskReps;
        break;
    default:
        tm_snmp_log_msg0 ("Reached default case in tfIcmpGroupInfoGet\n");
        returnBuf = (long *) 0;
        break;
    }

    tm_trace_func_exit(tfIcmpGroupInfoGet);

    return returnBuf;
}

/****************************************************************************
* FUNCTION: tfN2mTableEntryGet
*
* PURPOSE: This function retrieves the values in a particular row of
*   ipNetToMediaTable (ARP cache).
*
* PARAMETERS:
*   exact:
*       Flag indicating whether an exact match is requested (TRUE or FALSE)
*   n2mRowPtr:
*       Pointer to ttMib2IpNetToMediaEntry with the { n2mIfIndex, n2mNetAddr }
*       fields filled in on input; pointer to ttMib2IpNetToMediaEntry with all
*       members filled on output.
*
* RETURNS:
*   0:
*       exact = TRUE and the row was not found, OR exact = FALSE and the row
*       lexicographically following the requested one was not found.
*   1:
*       exact = TRUE and the row was found, OR exact = FALSE and the row
*       lexicographically following the requested one was found.
*
* NOTES:
*
****************************************************************************/
int
tfN2mTableEntryGet (int exact, struct tsMib2IpNetToMediaEntry *n2mRowPtr)
{
#ifdef TM_SNMP_CACHE
    ttSnmpdCacheHeadPtr arpCacheHeadPtr;
    ttRteEntryPtr       cachedRtePtr;
    ttIpAddress searchIpAddr;
    int searchIfIndex;
#endif /* TM_SNMP_CACHE */
    ttArpMapping arpMapping;
    int found = 0;
    int errorCode;
    unsigned int n2mType;

    tm_trace_func_entry(tfN2mTableEntryGet);

/* initialize default values */
    found = 0; /* match not found */
    n2mType = TM_SNMP_N2M_TYPE_INVALID; /* assume we can't find the row */

#ifdef TM_SNMP_CACHE
    if (!exact)
    {
/* non-exact match case */
/* Save search criteria in local variables for loop efficiency */
        searchIfIndex = (int) n2mRowPtr->n2mIfIndex;
        tm_ntohl(n2mRowPtr->n2mNetAddr, searchIpAddr);

        arpCacheHeadPtr = &(tm_context(tvSnmpdCaches)[TM_SNMPC_ARP_INDEX]);
#ifdef TM_LOCK_NEEDED
/* Lock the cache */
        tm_lock_wait(&(arpCacheHeadPtr->snmpcLockEntry));
#endif /* TM_LOCK_NEEDED */

        if (arpCacheHeadPtr->snmpcSerialNum !=
            arpCacheHeadPtr->snmpcSerialNumAtLastRead)
        {
            tm_snmp_log_msg1 (
                "%s: cache invalidated\n",
                "tfN2mTableEntryGet");

/* cache changed since we last read it, update our copy of the cache serial
   number */
            arpCacheHeadPtr->snmpcSerialNumAtLastRead =
                arpCacheHeadPtr->snmpcSerialNum;

/* restart GET-NEXT at the beginning of the list of sorted entries */
            cachedRtePtr = arpCacheHeadPtr->snmpcFirstPtrU.snmpcRtePtr;
            arpCacheHeadPtr->snmpcLastReadPtrU.snmpcRtePtr = cachedRtePtr;
        }
        else
        {
/* assume that we are doing a SNMP walk, in which case this GET-NEXT is for
   the entry in the list following the last one we read. */
            cachedRtePtr = arpCacheHeadPtr->snmpcLastReadPtrU.snmpcRtePtr;

            if (cachedRtePtr != TM_RTE_NULL_PTR)
            {
/* see if we are starting our search at the correct place in the list, or if
   instead we need to restart at the head of the list */
                if ((searchIfIndex < cachedRtePtr->rteDevIndex) ||
                    ((searchIfIndex == cachedRtePtr->rteDevIndex)
                     && (searchIpAddr < ntohl(cachedRtePtr->rteDest))))
                {
                    tm_snmp_log_msg1 (
                        "%s: restart GETNEXT at head of cache\n",
                        "tfN2mTableEntryGet");

/* restart GET-NEXT at the head of the list of sorted entries */
                    cachedRtePtr = arpCacheHeadPtr->snmpcFirstPtrU.snmpcRtePtr;
                }
            }
            else
            {
/* if the cache hasn't been updated since our last read, then
   snmpcLastReadPtrU should only be NULL when the list is empty. */
                tm_assert(
                    tfN2mTableEntryGet,
                    (arpCacheHeadPtr->snmpcFirstPtrU.snmpcRtePtr
                     == TM_RTE_NULL_PTR));
            }
        }

/* search the list of sorted entries to find the first non-exact match
   which is greater than the specified search criteria. */
        while (cachedRtePtr != TM_RTE_NULL_PTR)
        {
/* note that we must skip ARP cache entries which aren't yet resolved */
            if ( tm_16bit_one_bit_set(
                     cachedRtePtr->rteFlags, TM_RTE_LINK_LAYER ) )
            {
                if ((searchIfIndex < cachedRtePtr->rteDevIndex) ||
                    ((searchIfIndex == cachedRtePtr->rteDevIndex)
                     && (searchIpAddr < ntohl(cachedRtePtr->rteDest))))
                {
                    break;
                }
            }

            cachedRtePtr = cachedRtePtr->rteNextCachePtr;
        }

        if (cachedRtePtr != TM_RTE_NULL_PTR)
        {
            found = 1; /* non-exact match found */

            arpCacheHeadPtr->snmpcLastReadPtrU.snmpcRtePtr = cachedRtePtr;

/* copy the index field values, which won't change while the cache is
   locked. */
            tm_ip_copy(cachedRtePtr->rteDest, n2mRowPtr->n2mNetAddr);
            n2mRowPtr->n2mIfIndex = cachedRtePtr->rteDevIndex;
        }

#ifdef TM_LOCK_NEEDED
/* Unlock the cache */
        tm_unlock(&(arpCacheHeadPtr->snmpcLockEntry));
#endif /* TM_LOCK_NEEDED */
    }
#endif /* TM_SNMP_CACHE */

    if (exact || ((!exact) && found))
    {
        found = 0; /* match not found */

        tm_ip_copy(n2mRowPtr->n2mNetAddr, arpMapping.arpmIpAddress);
        arpMapping.arpmCommand = TM_ARP_GET_BY_IP;
/* use the IP address to get the physical address, devIndex and TTL from the
   ARP cache. Note that this only finds resolved ARP entries. */
        errorCode = tfRtArpCommand (&arpMapping);

        if (errorCode == TM_ENOERROR)
        {
/* convert the TTL to an ARP entry type */
            switch(arpMapping.arpmTtl)
            {
            case TM_RTE_INF:
/* this only works because we only look at resolved ARP entries */
                n2mType = TM_SNMP_N2M_TYPE_STATIC;
                break;
            case 0:
                n2mType = TM_SNMP_N2M_TYPE_INVALID; /* row doesn't exist */
                break;
            default:
                n2mType =  TM_SNMP_N2M_TYPE_DYNAMIC;
                break;
            }

/* Check if we found a valid ARP cache entry. Note that we must match
   on all of the index fields, including the interface index. If we did
   not match on a valid ARP cache entry, then return an error indicating
   that the row wasn't found. */
            if ((n2mType != TM_SNMP_N2M_TYPE_INVALID)
                && (n2mRowPtr->n2mIfIndex
                    == (unsigned int ) arpMapping.arpmDevIndex))
            {
                found = 1; /* match found */

                tm_memcpy (
                    (char *) n2mRowPtr->n2mPhysAddr,
                    arpMapping.arpmEnetAddress, TM_MAX_PHYS_ADDR);
                n2mRowPtr->n2mType = n2mType;
            }
        }
    }

    tm_trace_func_exit_rc(tfN2mTableEntryGet, found);
    return found;
}

/****************************************************************************
* FUNCTION: tfIpRouteTableEntryGet
*
* PURPOSE: This function retrieves the values in a particular row of
*   ipRouteTable.
*
* PARAMETERS:
*   exact:
*       Flag indicating whether an exact match is requested (TRUE or FALSE)
*   ipRouteRowPtr:
*       Pointer to ttMib2IpRouteEntry with the ipRouteDest field filled in on
*       input; pointer to ttMib2IpRouteEntry with all members filled on output
*
* RETURNS:
*   0:
*       exact = TRUE and the row was not found, OR exact = FALSE and the row
*       lexicographically following the requested one was not found.
*   1:
*       exact = TRUE and the row was found, OR exact = FALSE and the row
*       lexicographically following the requested one was found.
*
* NOTES:
*
****************************************************************************/
int
tfIpRouteTableEntryGet (int exact, struct tsMib2IpRouteEntry *ipRouteRowPtr)
{
#ifdef TM_SNMP_CACHE
    ttSnmpdCacheHeadPtr routeCacheHeadPtr;
    ttRteEntryPtr       cachedRtePtr;
    ttIpAddress searchIpRouteDest;
#endif /* TM_SNMP_CACHE */
    oid defaultRouteInfo[] = { 0, 0 };
    ttRteEntryPtr ipRouteEntryPtr;
    int found = 0;
    int errorCode;

    tm_trace_func_entry(tfIpRouteTableEntryGet);

/* initialize default values */
    found = 0; /* match not found */

#ifdef TM_SNMP_CACHE
    if (!exact)
    {
/* non-exact match case */
/* Save search criteria in local variables for loop efficiency */
        tm_ntohl(ipRouteRowPtr->ipRouteDest, searchIpRouteDest);

        routeCacheHeadPtr = &(tm_context(tvSnmpdCaches)[TM_SNMPC_ROUTE_INDEX]);
#ifdef TM_LOCK_NEEDED
/* Lock the cache */
        tm_lock_wait(&(routeCacheHeadPtr->snmpcLockEntry));
#endif /* TM_LOCK_NEEDED */

        if (routeCacheHeadPtr->snmpcSerialNum !=
            routeCacheHeadPtr->snmpcSerialNumAtLastRead)
        {
            tm_snmp_log_msg1 (
                "%s: cache invalidated\n",
                "tfIpRouteTableEntryGet");

/* cache changed since we last read it, update our copy of the cache serial
   number */
            routeCacheHeadPtr->snmpcSerialNumAtLastRead =
                routeCacheHeadPtr->snmpcSerialNum;

/* restart GET-NEXT at the beginning of the list of sorted entries */
            cachedRtePtr = routeCacheHeadPtr->snmpcFirstPtrU.snmpcRtePtr;
            routeCacheHeadPtr->snmpcLastReadPtrU.snmpcRtePtr = cachedRtePtr;
        }
        else
        {
/* assume that we are doing a SNMP walk, in which case this GET-NEXT is for
   the entry in the list following the last one we read. */
            cachedRtePtr = routeCacheHeadPtr->snmpcLastReadPtrU.snmpcRtePtr;

            if (cachedRtePtr != TM_RTE_NULL_PTR)
            {
/* see if we are starting our search at the correct place in the list, or if
   instead we need to restart at the head of the list. Note that we use a
   special value of 0xFFFFFFFF to indicate that we need to GET-NEXT the
   first entry in the list, to support GET-NEXT of the default route. */
                if ((searchIpRouteDest == TM_UL(0xFFFFFFFF))
                    || (searchIpRouteDest < ntohl(cachedRtePtr->rteDest)))
                {
                    tm_snmp_log_msg1 (
                        "%s: restart GETNEXT at head of cache\n",
                        "tfIpRouteTableEntryGet");

/* restart GET-NEXT at the head of the list of sorted entries */
                    cachedRtePtr =
                        routeCacheHeadPtr->snmpcFirstPtrU.snmpcRtePtr;
                }
            }
            else
            {
/* if the cache hasn't been updated since our last read, then
   snmpcLastReadPtrU should only be NULL when the list is empty. */
                tm_assert(
                    tfIpRouteTableEntryGet,
                    (routeCacheHeadPtr->snmpcFirstPtrU.snmpcRtePtr
                     == TM_RTE_NULL_PTR));
            }
        }

/* search the list of sorted entries to find the first non-exact match
   which is greater than the specified search criteria. */
        while (cachedRtePtr != TM_RTE_NULL_PTR)
        {
/* Only keep indirect routes, and local routes */
            if (tm_16bit_one_bit_set(
                    cachedRtePtr->rteFlags, TM_RTE_INDIRECT | TM_RTE_LOCAL)
                && tm_16bit_bits_not_set(
                    cachedRtePtr->rteFlags, TM_RTE_REJECT))
            {
/* Note that we use a special value of 0xFFFFFFFF to indicate that we need to
   GET-NEXT the first entry in the list, to support GET-NEXT of the default
   route. */
                if ((searchIpRouteDest == TM_UL(0xFFFFFFFF))
                    || (searchIpRouteDest < ntohl(cachedRtePtr->rteDest)))
                {
                    break;
                }
            }

            cachedRtePtr = cachedRtePtr->rteNextCachePtr;
        }

        if (cachedRtePtr != TM_RTE_NULL_PTR)
        {
            found = 1; /* non-exact match found */

            routeCacheHeadPtr->snmpcLastReadPtrU.snmpcRtePtr = cachedRtePtr;

/* copy the index field values, which won't change while the cache is
   locked. */
            tm_ip_copy(cachedRtePtr->rteDest, ipRouteRowPtr->ipRouteDest);
        }

#ifdef TM_LOCK_NEEDED
/* Unlock the cache */
        tm_unlock(&(routeCacheHeadPtr->snmpcLockEntry));
#endif /* TM_LOCK_NEEDED */
    }
#endif /* TM_SNMP_CACHE */

    if (exact || ((!exact) && found))
    {
        found = 0; /* match not found */

/* try to lookup the routing entry */
        ipRouteEntryPtr = tm_malloc(sizeof(ttRteEntry));
        if (ipRouteEntryPtr != TM_RTE_NULL_PTR)
        {
            errorCode = tfSnmpRtFindIpRouteDest(
                ipRouteEntryPtr, ipRouteRowPtr->ipRouteDest);

            if (errorCode == TM_ENOERROR)
            {
/* Only keep indirect routes, and local routes */
                if (tm_16bit_one_bit_set(
                        ipRouteEntryPtr->rteFlags,
                        TM_RTE_INDIRECT | TM_RTE_LOCAL)
                    && tm_16bit_bits_not_set(
                        ipRouteEntryPtr->rteFlags, TM_RTE_REJECT))
                {
                    found = 1; /* match found */

                    ipRouteRowPtr->ipRouteIfIndex =
                        ipRouteEntryPtr->rteDevIndex;
                    ipRouteRowPtr->ipRouteNextHop =
                        ipRouteEntryPtr->rteNextHop;
                    ipRouteRowPtr->ipRouteMetric[0] = ipRouteEntryPtr->rteHops;
                    ipRouteRowPtr->ipRouteMetric[1] = (unsigned int) -1;
                    ipRouteRowPtr->ipRouteMetric[2] = (unsigned int) -1;
                    ipRouteRowPtr->ipRouteMetric[3] = (unsigned int) -1;
                    ipRouteRowPtr->ipRouteMetric[4] = (unsigned int) -1;

                    if (tm_16bit_one_bit_set(
                            ipRouteEntryPtr->rteFlags, TM_RTE_INDIRECT))
                    {
                        ipRouteRowPtr->ipRouteType = TM_SNMP_RTE_TYPE_INDIRECT;
                    }
                    else
                    {
                        ipRouteRowPtr->ipRouteType = TM_SNMP_RTE_TYPE_DIRECT;
                    }

                    if (tm_16bit_one_bit_set(
                            ipRouteEntryPtr->rteFlags,
                            TM_RTE_STATIC | TM_RTE_LOCAL))
                    {
                        ipRouteRowPtr->ipRouteProto = TM_SNMP_PROT_LOCAL;
                    }
                    else
                    {
                        if (tm_16bit_one_bit_set(
                                ipRouteEntryPtr->rteFlags,
                                TM_RTE_REDIRECT | TM_RTE_RDISC))
                        {
                            ipRouteRowPtr->ipRouteProto = TM_SNMP_PROT_ICMP;
                        }
                        else
                        {
                            if (tm_16bit_one_bit_set(
                                    ipRouteEntryPtr->rteFlags, TM_RTE_RIP))
                            {
                                ipRouteRowPtr->ipRouteProto = TM_SNMP_PROT_RIP;
                            }
                            else
                            {
                                if (tm_16bit_one_bit_set
                                    (ipRouteEntryPtr->rteFlags, TM_RTE_SNMP))
                                {
                                    ipRouteRowPtr->ipRouteProto =
                                        TM_SNMP_PROT_NETMGMT;
                                }
                                else
                                {
                                    ipRouteRowPtr->ipRouteProto =
                                        TM_SNMP_PROT_OTHER;
                                }
                            }
                        }
                    }

                    if (ipRouteEntryPtr->rteTtl != TM_RTE_INF)
                    {
                        ipRouteRowPtr->ipRouteAge =
                            tm_context(tvRtTimeout) - ipRouteEntryPtr->rteTtl;
                    }
                    else
                    {
                        ipRouteRowPtr->ipRouteAge = (unsigned int) -1;
                    }

                    ipRouteRowPtr->ipRouteMask = ipRouteEntryPtr->rteMask;
                    tm_snmp_memcpy (
                        ipRouteRowPtr->ipRouteInfo, defaultRouteInfo,
                        2 * sizeof (long));
                    ipRouteRowPtr->ipRouteInfoLen = 2;
                }
            }

            tm_free(ipRouteEntryPtr);
        }
        else
        {
            tm_snmp_log_msg2 (
                "%s: tm_malloc failed, line %d\n",
                "tfIpRouteTableEntryGet", __LINE__);
        }
    }

    tm_trace_func_exit_rc(tfIpRouteTableEntryGet, found);
    return found;
}

/****************************************************************************
* FUNCTION: tfUdpTableEntryGet
*
* PURPOSE: This function retrieves the values in a particular row of
*   udpTable.
*
* PARAMETERS:
*   exact:
*       Flag indicating whether an exact match is requested (TRUE or FALSE)
*   udpRowPtr:
*       Pointer to ttMib2UdpListener with the udpLocalAddr, udpLocalPort
*       fields filled in on input; pointer to ttMib2UdpListener with all
*       members filled on output
*
* RETURNS:
*   0:
*       exact = TRUE and the row was not found, OR exact = FALSE and the row
*       lexicographically following the requested one was not found.
*   1:
*       exact = TRUE and the row was found, OR exact = FALSE and the row
*       lexicographically following the requested one was found.
*
* NOTES:
*
****************************************************************************/
int
tfUdpTableEntryGet (int exact, struct tsMib2UdpListener *udpRowPtr)
{
#ifdef TM_SNMP_CACHE
    ttSnmpdCacheHeadPtr udpCacheHeadPtr;
    ttSocketEntryPtr    cachedUdpSockPtr;
    ttIpAddress         cachedUdpLocalAddr;
    ttIpAddress         searchUdpLocalAddr;
    ttIpPort            cachedUdpLocalPort;
    ttIpPort            searchUdpLocalPort;
#endif /* TM_SNMP_CACHE */
    ttSocketEntryPtr socketEntryPtr;
    int found = 0;

    tm_trace_func_entry(tfUdpTableEntryGet);

/* initialize default values */
    found = 0; /* match not found */

#ifdef TM_SNMP_CACHE
    if (!exact)
    {
/* non-exact match case */
/* Save search criteria in local variables for loop efficiency */
        tm_ntohl(udpRowPtr->udpLocalAddr, searchUdpLocalAddr);
        tm_ntohs(udpRowPtr->udpLocalPort, searchUdpLocalPort);

        udpCacheHeadPtr = &(tm_context(tvSnmpdCaches)[TM_SNMPC_UDP_INDEX]);
#ifdef TM_LOCK_NEEDED
/* Lock the cache */
        tm_lock_wait(&(udpCacheHeadPtr->snmpcLockEntry));
#endif /* TM_LOCK_NEEDED */

        if (udpCacheHeadPtr->snmpcSerialNum !=
            udpCacheHeadPtr->snmpcSerialNumAtLastRead)
        {
            tm_snmp_log_msg1 (
                "%s: cache invalidated\n",
                "tfUdpTableEntryGet");

/* cache changed since we last read it, update our copy of the cache serial
   number */
            udpCacheHeadPtr->snmpcSerialNumAtLastRead =
                udpCacheHeadPtr->snmpcSerialNum;

/* restart GET-NEXT at the beginning of the list of sorted entries */
            cachedUdpSockPtr = udpCacheHeadPtr->snmpcFirstPtrU.snmpcSocketPtr;
            udpCacheHeadPtr->snmpcLastReadPtrU.snmpcSocketPtr
                = cachedUdpSockPtr;
        }
        else
        {
/* assume that we are doing a SNMP walk, in which case this GET-NEXT is for
   the entry in the list following the last one we read. */
            cachedUdpSockPtr =
                udpCacheHeadPtr->snmpcLastReadPtrU.snmpcSocketPtr;

            if (cachedUdpSockPtr != TM_SOCKET_ENTRY_NULL_PTR)
            {
/* see if we are starting our search at the correct place in the list, or if
   instead we need to restart at the head of the list */
                tm_ntohl(
                    cachedUdpSockPtr->socOurIfIpAddress, cachedUdpLocalAddr);
                tm_ntohs(
                    cachedUdpSockPtr->socOurLayer4Port, cachedUdpLocalPort);

                if ((searchUdpLocalAddr < cachedUdpLocalAddr) ||
                    ((searchUdpLocalAddr == cachedUdpLocalAddr)
                     && (searchUdpLocalPort < cachedUdpLocalPort)))
                {
                    tm_snmp_log_msg1 (
                        "%s: restart GETNEXT at head of cache\n",
                        "tfUdpTableEntryGet");

/* restart GET-NEXT at the head of the list of sorted entries */
                    cachedUdpSockPtr =
                        udpCacheHeadPtr->snmpcFirstPtrU.snmpcSocketPtr;
                }
            }
            else
            {
/* if the cache hasn't been updated since our last read, then
   snmpcLastReadPtrU should only be NULL when the list is empty. */
                tm_assert(
                    tfUdpTableEntryGet,
                    (udpCacheHeadPtr->snmpcFirstPtrU.snmpcSocketPtr
                     == TM_SOCKET_ENTRY_NULL_PTR));
            }
        }

/* search the list of sorted entries to find the first non-exact match
   which is greater than the specified search criteria. */
        while (cachedUdpSockPtr != TM_SOCKET_ENTRY_NULL_PTR)
        {
            tm_ntohl(
                cachedUdpSockPtr->socOurIfIpAddress, cachedUdpLocalAddr);
            tm_ntohs(
                cachedUdpSockPtr->socOurLayer4Port, cachedUdpLocalPort);

            if ((searchUdpLocalAddr < cachedUdpLocalAddr) ||
                ((searchUdpLocalAddr == cachedUdpLocalAddr)
                 && (searchUdpLocalPort < cachedUdpLocalPort)))
            {
                break;
            }

            cachedUdpSockPtr = cachedUdpSockPtr->socNextCachePtr;
        }

        if (cachedUdpSockPtr != TM_SOCKET_ENTRY_NULL_PTR)
        {
            found = 1; /* non-exact match found */

            udpCacheHeadPtr->snmpcLastReadPtrU.snmpcSocketPtr
                = cachedUdpSockPtr;

/* copy the index field values, which won't change while the cache is
   locked. */
            tm_ip_copy(
                cachedUdpSockPtr->socOurIfIpAddress, udpRowPtr->udpLocalAddr);
            udpRowPtr->udpLocalPort = cachedUdpSockPtr->socOurLayer4Port;
        }

#ifdef TM_LOCK_NEEDED
/* Unlock the cache */
        tm_unlock(&(udpCacheHeadPtr->snmpcLockEntry));
#endif /* TM_LOCK_NEEDED */
    }
#endif /* TM_SNMP_CACHE */

    if (exact)
    {
/* try to lookup the socket entry */
        socketEntryPtr = tfSocketLookup(
            TM_IP_UDP,
            (ttIpAddress) udpRowPtr->udpLocalAddr,      /* local address */
            (ttIpPort) udpRowPtr->udpLocalPort,         /* Local Ip port */
            TM_IP_ZERO,         /* peer IP address. Unused */
            (ttIpPort) 0,       /* peer Ip Port. Unused */
            TM_16BIT_ZERO );
        if (socketEntryPtr != TM_SOCKET_ENTRY_NULL_PTR)
        {
            found = 1; /* match found */

            tm_socket_checkin_call_unlock(socketEntryPtr);
        }
    }

    tm_trace_func_exit_rc(tfUdpTableEntryGet, found);
    return found;
}

/****************************************************************************
* FUNCTION: tfTcpTableEntryGet
*
* PURPOSE: This function retrieves the values in a particular row of
*   tcpConnTable.
*
* PARAMETERS:
*   exact:
*       Flag indicating whether an exact match is requested (TRUE or FALSE)
*   tcpConnRowPtr:
*       Pointer to ttMib2TcpConnection with the tcpConnLocalAddr,
*       tcpConnLocalPort, tcpConnRemoteAddr, tcpConnRemotePort fields filled
*       in on input; pointer to ttMib2TcpConnection with all members filled
*       on output
*
* RETURNS:
*   0:
*       exact = TRUE and the row was not found, OR exact = FALSE and the row
*       lexicographically following the requested one was not found.
*   1:
*       exact = TRUE and the row was found, OR exact = FALSE and the row
*       lexicographically following the requested one was found.
*
* NOTES:
*
****************************************************************************/
int
tfTcpTableEntryGet (int exact, struct tsMib2TcpConnection *tcpConnRowPtr)
{
#define tcpVectPtr ((ttTcpVectPtr)socketEntryPtr)
#ifdef TM_SNMP_CACHE
    ttSnmpdCacheHeadPtr tcpConnCacheHeadPtr;
    ttSocketEntryPtr    cachedTcpSockPtr;
    ttIpAddress         cachedTcpLocalAddr;
    ttIpAddress         searchTcpLocalAddr;
    ttIpAddress         cachedTcpRemoteAddr;
    ttIpAddress         searchTcpRemoteAddr;
    ttIpPort            cachedTcpLocalPort;
    ttIpPort            searchTcpLocalPort;
    ttIpPort            cachedTcpRemotePort;
    ttIpPort            searchTcpRemotePort;
#endif /* TM_SNMP_CACHE */
    ttSocketEntryPtr socketEntryPtr;
    unsigned int state;
    int found = 0;

    tm_trace_func_entry(tfTcpTableEntryGet);

/* initialize default values */
    found = 0; /* match not found */

#ifdef TM_SNMP_CACHE
    if (!exact)
    {
/* non-exact match case */
/* Save search criteria in local variables for loop efficiency */
        tm_ntohl(tcpConnRowPtr->tcpConnLocalAddr, searchTcpLocalAddr);
        tm_ntohs(tcpConnRowPtr->tcpConnLocalPort, searchTcpLocalPort);
        tm_ntohl(tcpConnRowPtr->tcpConnRemoteAddr, searchTcpRemoteAddr);
        tm_ntohs(tcpConnRowPtr->tcpConnRemotePort, searchTcpRemotePort);

        tcpConnCacheHeadPtr = &(tm_context(tvSnmpdCaches)[TM_SNMPC_TCP_INDEX]);
#ifdef TM_LOCK_NEEDED
/* Lock the cache */
        tm_lock_wait(&(tcpConnCacheHeadPtr->snmpcLockEntry));
#endif /* TM_LOCK_NEEDED */

        if (tcpConnCacheHeadPtr->snmpcSerialNum !=
            tcpConnCacheHeadPtr->snmpcSerialNumAtLastRead)
        {
            tm_snmp_log_msg1 (
                "%s: cache invalidated\n",
                "tfTcpTableEntryGet");

/* cache changed since we last read it, update our copy of the cache serial
   number */
            tcpConnCacheHeadPtr->snmpcSerialNumAtLastRead =
                tcpConnCacheHeadPtr->snmpcSerialNum;

/* restart GET-NEXT at the beginning of the list of sorted entries */
            cachedTcpSockPtr =
                tcpConnCacheHeadPtr->snmpcFirstPtrU.snmpcSocketPtr;
            tcpConnCacheHeadPtr->snmpcLastReadPtrU.snmpcSocketPtr =
                cachedTcpSockPtr;
        }
        else
        {
/* assume that we are doing a SNMP walk, in which case this GET-NEXT is for
   the entry in the list following the last one we read. */
            cachedTcpSockPtr =
                tcpConnCacheHeadPtr->snmpcLastReadPtrU.snmpcSocketPtr;

            if (cachedTcpSockPtr != TM_SOCKET_ENTRY_NULL_PTR)
            {
/* see if we are starting our search at the correct place in the list, or if
   instead we need to restart at the head of the list */
                tm_ntohl(
                    cachedTcpSockPtr->socOurIfIpAddress, cachedTcpLocalAddr);
                tm_ntohs(
                    cachedTcpSockPtr->socOurLayer4Port, cachedTcpLocalPort);
                tm_ntohl(
                    cachedTcpSockPtr->socPeerIpAddress, cachedTcpRemoteAddr);
                tm_ntohs(
                    cachedTcpSockPtr->socPeerLayer4Port,
                    cachedTcpRemotePort);

                if ((searchTcpLocalAddr < cachedTcpLocalAddr)
                    || ((searchTcpLocalAddr == cachedTcpLocalAddr)
                        && (searchTcpLocalPort < cachedTcpLocalPort))
                    || ((searchTcpLocalAddr == cachedTcpLocalAddr)
                        && (searchTcpLocalPort == cachedTcpLocalPort)
                        && (searchTcpRemoteAddr < cachedTcpRemoteAddr))
                    || ((searchTcpLocalAddr == cachedTcpLocalAddr)
                        && (searchTcpLocalPort == cachedTcpLocalPort)
                        && (searchTcpRemoteAddr == cachedTcpRemoteAddr)
                        && (searchTcpRemotePort < cachedTcpRemotePort)))
                {
                    tm_snmp_log_msg1 (
                        "%s: restart GETNEXT at head of cache\n",
                        "tfTcpTableEntryGet");

/* restart GET-NEXT at the head of the list of sorted entries */
                    cachedTcpSockPtr =
                        tcpConnCacheHeadPtr->snmpcFirstPtrU.snmpcSocketPtr;
                }
            }
            else
            {
/* if the cache hasn't been updated since our last read, then
   snmpcLastReadPtrU should only be NULL when the list is empty. */
                tm_assert(
                    tfTcpTableEntryGet,
                    (tcpConnCacheHeadPtr->snmpcFirstPtrU.snmpcSocketPtr
                     == TM_SOCKET_ENTRY_NULL_PTR));
            }
        }

/* search the list of sorted entries to find the first non-exact match
   which is greater than the specified search criteria. */
        while (cachedTcpSockPtr != TM_SOCKET_ENTRY_NULL_PTR)
        {
            tm_ntohl(
                cachedTcpSockPtr->socOurIfIpAddress, cachedTcpLocalAddr);
            tm_ntohs(
                cachedTcpSockPtr->socOurLayer4Port, cachedTcpLocalPort);
            tm_ntohl(
                cachedTcpSockPtr->socPeerIpAddress, cachedTcpRemoteAddr);
            tm_ntohs(
                cachedTcpSockPtr->socPeerLayer4Port, cachedTcpRemotePort);

            if ((searchTcpLocalAddr < cachedTcpLocalAddr)
                || ((searchTcpLocalAddr == cachedTcpLocalAddr)
                    && (searchTcpLocalPort < cachedTcpLocalPort))
                || ((searchTcpLocalAddr == cachedTcpLocalAddr)
                    && (searchTcpLocalPort == cachedTcpLocalPort)
                    && (searchTcpRemoteAddr < cachedTcpRemoteAddr))
                || ((searchTcpLocalAddr == cachedTcpLocalAddr)
                    && (searchTcpLocalPort == cachedTcpLocalPort)
                    && (searchTcpRemoteAddr == cachedTcpRemoteAddr)
                    && (searchTcpRemotePort < cachedTcpRemotePort)))
            {
                break;
            }

            cachedTcpSockPtr = cachedTcpSockPtr->socNextCachePtr;
        }

        if (cachedTcpSockPtr != TM_SOCKET_ENTRY_NULL_PTR)
        {
            found = 1; /* non-exact match found */

            tcpConnCacheHeadPtr->snmpcLastReadPtrU.snmpcSocketPtr
                = cachedTcpSockPtr;

/* copy the index field values, which won't change while the cache is
   locked. */
            tm_ip_copy(
                cachedTcpSockPtr->socOurIfIpAddress,
                tcpConnRowPtr->tcpConnLocalAddr);
            tcpConnRowPtr->tcpConnLocalPort =
                cachedTcpSockPtr->socOurLayer4Port;
            tm_ip_copy(
                cachedTcpSockPtr->socPeerIpAddress,
                tcpConnRowPtr->tcpConnRemoteAddr);
            tcpConnRowPtr->tcpConnRemotePort =
                cachedTcpSockPtr->socPeerLayer4Port;
        }

#ifdef TM_LOCK_NEEDED
/* Unlock the cache */
        tm_unlock(&(tcpConnCacheHeadPtr->snmpcLockEntry));
#endif /* TM_LOCK_NEEDED */
    }
#endif /* TM_SNMP_CACHE */

    if (exact || ((!exact) && found))
    {
        found = 0; /* match not found */

/* try to lookup the socket entry */
        socketEntryPtr = tfSocketLookup(
            TM_IP_TCP,
            (ttIpAddress) tcpConnRowPtr->tcpConnLocalAddr, /* local address */
            (ttIpPort) tcpConnRowPtr->tcpConnLocalPort, /* Local Ip port */
            (ttIpAddress) tcpConnRowPtr->tcpConnRemoteAddr,
            (ttIpPort) tcpConnRowPtr->tcpConnRemotePort,
            (tt16Bit)(   TM_SOC_TREE_CO_FLAG | TM_SOC_TREE_EXACT_MATCH ) );
        if (socketEntryPtr != TM_SOCKET_ENTRY_NULL_PTR)
        {
            found = 1; /* match found */

/* cache non-index fields */
            state = (unsigned int) tcpVectPtr->tcpsState;
            tm_socket_checkin_call_unlock(socketEntryPtr);

            switch (state)
            {
            case TM_TCPS_CLOSE_WAIT:
                state = TM_SNMP_TCP_CLOSEWAIT;
                break;
            case TM_TCPS_FIN_WAIT_1:
                state = TM_SNMP_TCP_FINWAIT1;
                break;
            case TM_TCPS_FIN_WAIT_2:
                state = TM_SNMP_TCP_FINWAIT2;
                break;
            case TM_TCPS_CLOSING:
                state = TM_SNMP_TCP_CLOSING;
                break;
            default:
                state = state + 1;
                break;
            }

/* populate non-index fields in row */
            tcpConnRowPtr->tcpConnState = state;
        }
    }

    tm_trace_func_exit_rc(tfTcpTableEntryGet, found);
    return found;
#undef tcpVectPtr
}

#ifdef TM_USE_IPV4
#if (defined(TM_OPTIMIZE_MANY_MHOMES) && !defined(TM_SINGLE_INTERFACE_HOME))
/****************************************************************************
* FUNCTION: tf4GetNextSortedIpAddr
*
* PURPOSE: GETNEXT IPv4 unicast address in sorted array of IP addresses.
*
* PARAMETERS:
*   ipAddr:
*       IPv4 address specified in GETNEXT request
*   ipAddrCachePtr:
*       control block for sorted IP address array.
*
* RETURNS:
*   == TM_IP_ADDR_ENTRY_NULL_PTR:
*       next IPv4 address was not found in array.
*   != TM_IP_ADDR_ENTRY_NULL_PTR:
*       pointer to ttIpAddrEntry structure, with devIndex and mHomeIndex
*       populated with the information for the found IPv4 address
*
* NOTES:
*   Implements uniform binary search algorithm as described by the Knuth
*   book "Sorting and Searching":
*   Given a table of records R1, R2, ..., Rn, whose keys are in increasing
*   order K1 < K2 < ... < Kn, this algorithm searches a given argument K. If
*   N is even, the algorithm will sometimes refer to a dummy key K0 which
*   should be set to negative infinity (or any value less than the least
*   possible key value - in this case, 0, since we don't allow insertion of a
*   0 IP address in the cache). We assume that N >= 1.
*
****************************************************************************/
static ttIpAddrEntryPtr tf4GetNextSortedIpAddr(
    tt4IpAddress ipAddr,
    ttSortedIpAddrCachePtr ipAddrCachePtr)
{
    ttIpAddrEntryPtr startSearchPoint, midSearchPoint, nextEntryPtr;
    tt32Bit          N, m, nextM, ceilingAdjustment;
    int              i;
    tt4IpAddress     devIpAddr, searchIpAddr;
    ttDeviceEntryPtr devEntryPtr;
    tt16Bit          mHomeIndex;
    tt16Bit          devIndex; /* 1-based index, same as what SNMP uses */

    midSearchPoint = TM_IP_ADDR_ENTRY_NULL_PTR;
    nextEntryPtr = TM_IP_ADDR_ENTRY_NULL_PTR; /* assume not found */
    tm_lock_wait(&(ipAddrCachePtr->sipcLockEntry));

    startSearchPoint = ipAddrCachePtr->sipcIpAddrArray;
    N = ipAddrCachePtr->sipcIpAddrArrayCount;

    if ((startSearchPoint != TM_IP_ADDR_ENTRY_NULL_PTR) && (N > 0))
    {
        tm_ntohl(ipAddr, searchIpAddr);

        if ((ipAddrCachePtr->sipcSerialNum ==
             ipAddrCachePtr->sipcSerialNumAtLastRead)
            && (tm_ip_dev_addr(
                    tm_context(tvDevIndexToDevPtr)[
                        ipAddrCachePtr->sipcLastReadPtr->devIndex],
                    ipAddrCachePtr->sipcLastReadPtr->mHomeIndex)
                == ipAddr))
        {
/* we are doing a GETNEXT for the next sorted IP address entry in the list */
            midSearchPoint = ipAddrCachePtr->sipcLastReadPtr;
            devIpAddr = searchIpAddr;
        }
        else
        {
            tm_snmp_log_msg1 (
                "%s: restart GETNEXT at head of cache\n",
                "tf4GetNextSortedIpAddr");

/* U1. [Initialize.] Set i = ceiling(N/2), m = floor(N/2) */
            ceilingAdjustment = N & 1;
            nextM = N >> 1; /* see first statement in do loop */
            i = nextM + ceilingAdjustment;

            do
            {
                m = nextM; /* initialization: m = floor(N/2) */
                ceilingAdjustment = m & 1;
                nextM = m >> 1;
                midSearchPoint = &(startSearchPoint[i - 1]);

                devIndex = midSearchPoint->devIndex;
                devEntryPtr = tm_context(tvDevIndexToDevPtr)[devIndex];
                mHomeIndex = midSearchPoint->mHomeIndex;

                tm_ntohl(
                    tm_ip_dev_addr(devEntryPtr, mHomeIndex), devIpAddr);

/* U2. [Compare.] If K < Ki, got to U3; if K > Ki, go to U4; and if K == Ki,
   the algorithm terminates successfully. */
                if (searchIpAddr < devIpAddr)
                {
/* U3. [Decrease i]. (We have pinpointed the search to an interval which
   contains either m or (m - 1) records; i points just to the right of this
   interval.) If m == 0, the algorithm terminates unsuccessfully. Otherwise,
   set i = (i - ceiling(m/2)); then set m = floor(m/2) and return to U2. */
                    if (m == 0)
                    {
                        break; /* not found */
                    }
                    i = i - (nextM + ceilingAdjustment);
                }
                else if (searchIpAddr > devIpAddr)
                {
/* U4. [Increase i]. (We have pinpointed the search to an interval which
   contains either m or (m - 1) records; i points just to the left of this
   interval.) If m == 0, the algorithm terminates unsuccessfully. Otherwise
   set i = (i + ceiling(m/2)); then set m = floor(m/2) and return to U2. */
                    if (m == 0)
                    {
                        break; /* not found */
                    }
                    i = i + (nextM + ceilingAdjustment);
                }
                else
                {
/* we found an exact match on our search key */
                    break;
                }
            }
            while (i > 0);
        }

        if (midSearchPoint != TM_IP_ADDR_ENTRY_NULL_PTR)
        {
/* the search has converged to attempt to find an exact match. midSearchPoint
   points to the entry in the sorted list which is either just greater than
   the search key (i.e. the entry we want to find) or is just less than or
   equal to the search key (i.e. the entry before the entry we want to find).
   If it is less than or equal to the search key, increment it to point to the
   next entry, checking to make sure we don't fall off the end of the list. */
            if (devIpAddr <= searchIpAddr)
            {
/* we need to advance to the next entry in the list, if there is one */
                midSearchPoint++;
/* check if there is a next entry */
                if (midSearchPoint
                    < (ipAddrCachePtr->sipcIpAddrArray
                       + ipAddrCachePtr->sipcIpAddrArrayCount))
                {
/* there is a next entry, so return it to the SNMP Manager */
                    nextEntryPtr = midSearchPoint;
                }
            }
            else
            {
                nextEntryPtr = midSearchPoint;
            }
        }
    }

    if (nextEntryPtr != TM_IP_ADDR_ENTRY_NULL_PTR)
    {
/* remember where we read last in the IP address cache, so we can avoid
   doing a full binary search when we get a request to GETNEXT */
        ipAddrCachePtr->sipcSerialNumAtLastRead =
            ipAddrCachePtr->sipcSerialNum;
        ipAddrCachePtr->sipcLastReadPtr = nextEntryPtr;
    }
    tm_unlock(&(ipAddrCachePtr->sipcLockEntry));
    return nextEntryPtr;
}
#endif /* TM_OPTIMIZE_MANY_MHOMES and not TM_SINGLE_INTERFACE_HOME */
#endif /* TM_USE_IPV4 */

/* set the members of an IP address table entry */
static void tfSetIpAddrTableEntry(
    ttDeviceEntryPtr devPtr, int mHomeIndex,
    struct tsMib2IpAddrEntry *ip_addr_table)
{
    if (devPtr != TM_DEV_NULL_PTR)
    {
        ip_addr_table->ipAdEntAddr = tm_ip_dev_addr(devPtr, mHomeIndex);
        ip_addr_table->ipAdEntIfIndex = devPtr->devIndex;
        ip_addr_table->ipAdEntNetMask = tm_ip_dev_mask(devPtr, mHomeIndex);
        ip_addr_table->ipAdEntReasmMaxSize = devPtr->devMtu;
/*
 * Elmic uses only the IP standard IP broadcast address (not the old BSD
 * all 0's type))
 */
        ip_addr_table->ipAdEntBcastAddr = 1;
    }

    return;
}

/****************************************************************************
* FUNCTION: tfIpAddrTableEntryGet
*
* PURPOSE: This function retrieves the values in a particular row of
*   ipAddrTable.
*
* PARAMETERS:
*   exact:
*       Flag indicating whether an exact match is requested (TRUE or FALSE)
*   ip_addr_table:
*       Pointer to ttMib2IpAddrEntry with the ipAdEntAddr field filled in on
*       input; pointer to ttMib2IpAddrEntry with all members filled on output
*
* RETURNS:
*   0:
*       exact = TRUE and the row was not found, OR exact = FALSE and the row
*       lexicographically following the requested one was not found.
*   1:
*       exact = TRUE and the row was found, OR exact = FALSE and the row
*       lexicographically following the requested one was found.
*
* NOTES:
*   This function could be optimized to use a cache which is already in
*   sorted order (for the non-exact match case), in which case tfDeviceStart
*   and tfRemoveInterface would need to be modified to update the cache.
*
****************************************************************************/
int
tfIpAddrTableEntryGet (int exact, struct tsMib2IpAddrEntry *ip_addr_table)
{
    int i, minMhomeIndex, found;
    unsigned long minAddr;
    ttDeviceEntryPtr devPtr, minDevPtr;
#ifndef TM_SINGLE_INTERFACE_HOME
    int maxMhomeEntries;
#endif /* TM_SINGLE_INTERFACE_HOME */
    ttIpAddress devIpAddr, searchIpAddr;
#if (defined(TM_OPTIMIZE_MANY_MHOMES) && !defined(TM_SINGLE_INTERFACE_HOME))
    ttIpAddrEntryPtr ipAddrEntryPtr;
    ttSortedIpAddrCachePtr ipAddrCachePtr;
#endif /* TM_OPTIMIZE_MANY_MHOMES and not TM_SINGLE_INTERFACE_HOME */

    tm_trace_func_entry(tfIpAddrTableEntryGet);

/* initialize default values */
    found = 0; /* match not found */

#if (defined(TM_OPTIMIZE_MANY_MHOMES) && !defined(TM_SINGLE_INTERFACE_HOME))
    ipAddrCachePtr = &(tm_context(tv4SortedIpAddrCache));
#endif /* TM_OPTIMIZE_MANY_MHOMES and not TM_SINGLE_INTERFACE_HOME */

    tm_lock_wait (&tm_context (tvDeviceListLock));
    devPtr = tm_context (tvDeviceList);

    if (exact)
    {
#if (defined(TM_OPTIMIZE_MANY_MHOMES) && !defined(TM_SINGLE_INTERFACE_HOME))
        if (ipAddrCachePtr->sipcIpAddrArray != TM_IP_ADDR_ENTRY_NULL_PTR)
        {
            ipAddrEntryPtr = tf4LookupSortedIpAddr(
                ip_addr_table->ipAdEntAddr, 0,
                ipAddrCachePtr, TM_8BIT_ZERO);
            if (ipAddrEntryPtr != TM_IP_ADDR_ENTRY_NULL_PTR)
            {
                devPtr = tm_context(tvDevIndexToDevPtr)[
                    ipAddrEntryPtr->devIndex];
                i = (tt16Bit) ipAddrEntryPtr->mHomeIndex;

/* only configured IP addresses are in the cache */
                tfSetIpAddrTableEntry(devPtr, i, ip_addr_table);
                found = 1; /* exact match found */
            }
        }
        else
        {
#endif /* TM_OPTIMIZE_MANY_MHOMES and not TM_SINGLE_INTERFACE_HOME */
        while ((devPtr != TM_DEV_NULL_PTR) && (!found))
        {
#ifdef TM_SINGLE_INTERFACE_HOME
            i = 0;
#else /* ! TM_SINGLE_INTERFACE_HOME */
            maxMhomeEntries = devPtr->devMhomeUsedEntries;
            for (i = 0; i < maxMhomeEntries; i++)
            {
#endif /* ! TM_SINGLE_INTERFACE_HOME */
                if (tm_8bit_one_bit_set
                    (tm_ip_dev_conf_flag (devPtr, i), TM_DEV_IP_CONFIG))
                {
                    if (ip_addr_table->ipAdEntAddr
                        == tm_ip_dev_addr (devPtr, i))
                    {
                        tfSetIpAddrTableEntry(devPtr, i, ip_addr_table);
                        found = 1; /* exact match found */
                        break;
                    }
                }
#ifndef TM_SINGLE_INTERFACE_HOME
            }
#endif /* TM_SINGLE_INTERFACE_HOME */
            devPtr = devPtr->devNextDeviceEntry;
        }
#if (defined(TM_OPTIMIZE_MANY_MHOMES) && !defined(TM_SINGLE_INTERFACE_HOME))
        }
#endif /* TM_OPTIMIZE_MANY_MHOMES and not TM_SINGLE_INTERFACE_HOME */
    }
    else
    {
/* non-exact match case */
#if (defined(TM_OPTIMIZE_MANY_MHOMES) && !defined(TM_SINGLE_INTERFACE_HOME))
        if (ipAddrCachePtr->sipcIpAddrArray != TM_IP_ADDR_ENTRY_NULL_PTR)
        {
            ipAddrEntryPtr = tf4GetNextSortedIpAddr(
                ip_addr_table->ipAdEntAddr, ipAddrCachePtr);
            if (ipAddrEntryPtr != TM_IP_ADDR_ENTRY_NULL_PTR)
            {
                devPtr = tm_context(tvDevIndexToDevPtr)[
                    ipAddrEntryPtr->devIndex];
                i = (tt16Bit) ipAddrEntryPtr->mHomeIndex;

/* only configured IP addresses are in the cache */
                tfSetIpAddrTableEntry(devPtr, i, ip_addr_table);
                found = 1; /* non-exact match found */
            }
        }
        else
        {
#endif /* TM_OPTIMIZE_MANY_MHOMES and not TM_SINGLE_INTERFACE_HOME */
/* non-exact match case */
        minAddr = 0xffffffffUL; /* indicates we haven't found a match */

/* put IP address search criteria for non-exact match in host-byte order so
   that we can sort IP addresses correctly on little-endian CPU */
        tm_ntohl(ip_addr_table->ipAdEntAddr, searchIpAddr);

        while (devPtr != TM_DEV_NULL_PTR)
        {
#ifdef TM_SINGLE_INTERFACE_HOME
            i = 0;
#else /* ! TM_SINGLE_INTERFACE_HOME */
            maxMhomeEntries = devPtr->devMhomeUsedEntries;
            for (i = 0; i < maxMhomeEntries; i++)
            {
#endif /* ! TM_SINGLE_INTERFACE_HOME */
                if (tm_8bit_one_bit_set
                    (tm_ip_dev_conf_flag (devPtr, i), TM_DEV_IP_CONFIG))
                {
/* sort IP addresses in host-byte order for little-endian CPU */
/* we are finding the minimum IP address which is greater than our
   search criteria */
                    tm_ntohl(tm_ip_dev_addr(devPtr, i), devIpAddr);
                    if ((searchIpAddr < devIpAddr) && (devIpAddr < minAddr))
                    {
                        minAddr = devIpAddr;
                        minDevPtr = devPtr;
                        minMhomeIndex = i;
                    }
                }
#ifndef TM_SINGLE_INTERFACE_HOME
            }
#endif /* TM_SINGLE_INTERFACE_HOME */
            devPtr = devPtr->devNextDeviceEntry;
        }

        if (minAddr != 0xffffffffUL)
        {
/* put found IP address back in network-byte order since we are done sorting */
            minAddr = htonl(minAddr);

            if (tm_8bit_one_bit_set
                (tm_ip_dev_conf_flag (
                    minDevPtr, minMhomeIndex), TM_DEV_IP_CONFIG))
            {
                if (minAddr == tm_ip_dev_addr (minDevPtr, minMhomeIndex))
                {
                    tfSetIpAddrTableEntry(
                        minDevPtr, minMhomeIndex, ip_addr_table);
                    found = 1; /* non-exact match found */
                }
            }
        }
#if (defined(TM_OPTIMIZE_MANY_MHOMES) && !defined(TM_SINGLE_INTERFACE_HOME))
        }
#endif /* TM_OPTIMIZE_MANY_MHOMES and not TM_SINGLE_INTERFACE_HOME */
    }

    tm_unlock (&tm_context (tvDeviceListLock));

    tm_trace_func_exit_rc(tfIpAddrTableEntryGet, found);
    return found;
}

/****************************************************************************
* FUNCTION: tfTcpGroupInfoGet
*
* PURPOSE: This function retrieves a value of an object in tcp group.
*
* PARAMETERS:
*   what:
*       Magic number identifying a member of MIB-II tcp group
*
* RETURNS:
*   NULL:
*       The statistics counter value was not found.
*   != NULL:
*       Pointer to the found statistics counter value.
*
* NOTES:
*
****************************************************************************/
long *
tfTcpGroupInfoGet (unsigned char what)
{
    long *returnBuf = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpGlobalReturnU.snmpLongReturn;

    tm_trace_func_entry(tfTcpGroupInfoGet);

    switch (what)
    {
    case TM_MIB_TCPRTOALGORITHM:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvTcpData).tcpRtoAlgorithm;
        break;
    case TM_MIB_TCPRTOMIN:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvTcpData).tcpRtoMin;
        break;
    case TM_MIB_TCPRTOMAX:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvTcpData).tcpRtoMax;
        break;
    case TM_MIB_TCPMAXCONN:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvTcpData).tcpMaxConn;
        break;
    case TM_MIB_TCPACTIVEOPENS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvTcpData).tcpActiveOpens;
        break;
    case TM_MIB_TCPPASSIVEOPENS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvTcpData).tcpPassiveOpens;
        break;
    case TM_MIB_TCPATTEMPTFAILS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvTcpData).tcpAttemptFails;
        break;
    case TM_MIB_TCPESTABRESETS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvTcpData).tcpEstabResets;
        break;
    case TM_MIB_TCPCURRESTAB:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvTcpData).tcpCurrEstab;
        break;
    case TM_MIB_TCPINSEGS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvTcpData).tcpInSegs;
        break;
    case TM_MIB_TCPOUTSEGS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvTcpData).tcpOutSegs;
        break;
    case TM_MIB_TCPRETRANSSEGS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvTcpData).tcpRetransSegs;
        break;
    case TM_MIB_TCPINERRS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvTcpData).tcpInErrs;
        break;
    case TM_MIB_TCPOUTRSTS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvTcpData).tcpOutRsts;
        break;
    default:
        tm_snmp_log_msg0 ("Reached default case in tfTcpGroupInfoGet\n");
        returnBuf = (long *) 0;
        break;
    }

    tm_trace_func_exit(tfTcpGroupInfoGet);
    return returnBuf;
}

/****************************************************************************
* FUNCTION: tfUdpGroupInfoGet
*
* PURPOSE: This function retrieves a value of a statistics counters in udp
*   group.
*
* PARAMETERS:
*   what:
*       Magic number identifying a member of MIB-II udp group
*
* RETURNS:
*   NULL:
*       The statistics counter value was not found.
*   != NULL:
*       Pointer to the found statistics counter value.
*
* NOTES:
*
****************************************************************************/
long *
tfUdpGroupInfoGet (unsigned char what)
{
    long *returnBuf = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpGlobalReturnU.snmpLongReturn;
    tm_trace_func_entry(tfUdpGroupInfoGet);

    switch (what)
    {
    case TM_MIB_UDPINDATAGRAMS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvUdpData).udpInDatagrams;
        break;
    case TM_MIB_UDPNOPORTS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvUdpData).udpNoPorts;
        break;
    case TM_MIB_UDPINERRORS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvUdpData).udpInErrors;
        break;
    case TM_MIB_UDPOUTDATAGRAMS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvUdpData).udpOutDatagrams;
        break;
    default:
        tm_snmp_log_msg0 ("Reached default case in tfUdpGroupInfoGet\n");
        returnBuf = (long *) 0;
        break;
    }

    tm_trace_func_exit(tfUdpGroupInfoGet);
    return returnBuf;
}

/****************************************************************************
* FUNCTION: tfIpGroupInfoGet
*
* PURPOSE: This function retrieves a value of an object in ip group.
*
* PARAMETERS:
*   what:
*       Magic number identifying a member of MIB-II ip group
*
* RETURNS:
*   NULL:
*       The statistics counter value was not found.
*   != NULL:
*       Pointer to the found statistics counter value.
*
* NOTES:
*
****************************************************************************/
long *
tfIpGroupInfoGet (unsigned char what)
{
    long *returnBuf = &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpGlobalReturnU.snmpLongReturn;
    tm_trace_func_entry(tfIpGroupInfoGet);

    switch (what)
    {
    case TM_MIB_IPFORWARDING:
        if (tm_context(tvIpForward))
        {
/* acting as a router */
            tm_context(tvIpData).ipForwarding = (ttS32Bit) 1;
        }
        else
        {
/* Not acting as a router */
            tm_context(tvIpData).ipForwarding = (ttS32Bit) 2;
        }
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipForwarding;
        break;
    case TM_MIB_IPDEFAULTTTL:
        tm_context(tvIpData).ipDefaultTTL = (ttS32Bit)tm_context(tvIpDefTtl);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipDefaultTTL;
        break;
    case TM_MIB_IPINRECEIVES:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipInReceives;
        break;
    case TM_MIB_IPINHDRERRORS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipInHdrErrors;
        break;
    case TM_MIB_IPINADDRERRORS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipInAddrErrors;
        break;
    case TM_MIB_IPFORWDATAGRAMS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipForwDatagrams;
        break;
    case TM_MIB_IPINUNKNOWNPROTOS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipInUnknownProtos;
        break;
    case TM_MIB_IPINDISCARDS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipInDiscards;
        break;
    case TM_MIB_IPINDELIVERS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipInDelivers;
        break;
    case TM_MIB_IPOUTREQUESTS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipOutRequests;
        break;
    case TM_MIB_IPOUTDISCARDS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipOutDiscards;
        break;
    case TM_MIB_IPOUTNOROUTES:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipOutNoRoutes;
        break;
    case TM_MIB_IPREASMTIMEOUT:
        tm_context(tvIpData).ipReasmTimeout = (ttS32Bit)
            ((ttS32Bit)tm_context(tvFragTtl) & 0xFFL);
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipReasmTimeout;
        break;
    case TM_MIB_IPREASMREQDS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipReasmReqds;
        break;
    case TM_MIB_IPREASMOKS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipReasmOKs;
        break;
    case TM_MIB_IPREASMFAILS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipReasmFails;
        break;
    case TM_MIB_IPFRAGOKS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipFragOKs;
        break;
    case TM_MIB_IPFRAGFAILS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipFragFails;
        break;
    case TM_MIB_IPFRAGCREATES:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipFragCreates;
        break;
    case TM_MIB_IPROUTINGDISCARDS:
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpGlobalReturnU.snmpLongReturn   =
            tm_context (tvIpData).ipRoutingDiscards;
        break;
    default:
        tm_snmp_log_msg0 ("Reached default case in tfIpGroupInfoGet\n");
        returnBuf = (long *) 0;
        break;
    }

    tm_trace_func_exit(tfIpGroupInfoGet);
    return returnBuf;
}

/****************************************************************************
* FUNCTION: tfWriteIp
*
* PURPOSE: This function is called to modify ipForwarding or ipDefaultTTL,
*   the objects in the ip group of MIB-II, changing the ip parameters of the
*   entity. ipForwarding allows the entiry to act or not to act as a gateway,
*   with the values forwarding (1) and not-forwarding (2), correspondingly.
*   The ipDefaultTTL is inserted into the Time-To-Live field of the IP header
*   of datagrams originated at this entity
*
* PARAMETERS:
*   what:
*       1, for ipForwarding; 2 for ipDefaultTTL
*   value:
*       forwarding (1), or not-forwarding (2) for ipForwarding; integer value
*       for ipDefaultTTL
*
* RETURNS:
*   TM_SNMP_ERR_NOERR:
*       Success.
*
* NOTES:
*
****************************************************************************/
int
tfWriteIp (int what, long value)
{
    tm_trace_func_entry(tfWriteIp);

    if (what == 1)
        tm_context (tvIpForward) = (unsigned char) value;
    else
        tm_context (tvIpDefTtl) = (unsigned char) value;

    tm_trace_func_exit_rc(tfWriteIp, TM_SNMP_ERR_NOERROR);
    return TM_SNMP_ERR_NOERROR;
}

/****************************************************************************
* FUNCTION: tfIfIndexToDevice
*
* PURPOSE: Map from interface index to a devPtr
*
* PARAMETERS:
*   ifIndex:
*       interface index
*
* RETURNS:
*   Pointer to the device/interface.
*
* NOTES:
*
****************************************************************************/
static ttDeviceEntryPtr
tfIfIndexToDevice (int ifIndex)
{
    ttDeviceEntryPtr devPtr;

    tm_trace_func_entry(tfIfIndexToDevice);

    devPtr = (ttDeviceEntryPtr) 0;
    if (ifIndex <= tm_context (tvAddedInterfaces))
    {
        tm_lock_wait (&tm_context (tvDeviceListLock));
        devPtr = tm_context (tvDeviceList);
        while (devPtr != TM_DEV_NULL_PTR)
        {
            if (ifIndex == devPtr->devIndex)
            {
                break;
            }
            devPtr = devPtr->devNextDeviceEntry;
        }
        tm_unlock (&tm_context (tvDeviceListLock));
    }

    tm_trace_func_exit(tfIfIndexToDevice);
    return devPtr;
}

/****************************************************************************
* FUNCTION: tfWriteIpRouteEntry
*
* PURPOSE: This function is called to modify every row member in
*   ipRouteTable, except ipRouteProto and ipRouteInfo. The modifiable objects
*   are: ipRouteDest, ipRouteIfIndex, ipRouteMetric1, ipRouteMetric2,
*   ipRouteMetric3, ipRouteMetric4, ipRouteNextHop, ipRouteType, ipRouteAge,
*   ipRouteMask and ipRouteMetric5. The ipRouteTable is indexed by
*   ipRouteDest, and the paramter "address" indicates ipRouteTable row, one of
*   whose members is to be modified. The paramter "what" denotes the member
*   of the row whose instance is to be modified, and "value" contains the new
*   instance.
*
* PARAMETERS:
*   ipRouteDest:
*       ipRouteDest address of the row to be modified
*   what:
*       A member of the row whose instance is to be modified. The following
*       values are defined:
*       1 = ipRouteDest
*       2 = ipRouteIfIndex
*       3 = ipRouteMetric1
*       4 = ipRouteMetric2
*       5 = ipRouteMetric3
*       6 = ipRouteMetric4
*       7 = ipRouteNextHop
*       8 = ipRouteType
*       10 = ipRouteAge
*       11 = ipRouteMask
*       12 = ipRouteMetric5
*   value:
*       New numeric value for the member in the row
*
* RETURNS:
*   TM_SNMP_ERR_NOERROR:
*       Success.
*   TM_SNMP_ERR_NOSUCHNAME:
*       Failure to find the requested row.
*   TM_SNMP_ERR_NOTWRITABLE:
*       Field specified by what is not writable.
*   TM_SNMP_ERR_GENERR
*       Non-specific error occurred.
*
* NOTES:
*   The table index itself, ipRouteDest, can be modified. In this case a
*   special care should be exercised: first, delete the existing row saving
*   the values of all members in that row, then add another row with members
*   assuming these values and the new ipRouteDest equal to value.
*
*   We don't support modifying entries in the routing table, because to
*   modify an entry, we would need to be able to delete it first to insert
*   it with a modified value for one of the fields, but we can't delete
*   routing entries that we didn't create, and since this table is closed
*   for read/write w/ regards to the SNMP Agent, we can't create entries
*   in it. Therefore, we lookup the entry, and if we don't find it, we
*   return TM_SNMP_ERR_NOSUCHNAME, otherwise we return TM_SNMP_ERR_GENERR.
*
****************************************************************************/
int
tfWriteIpRouteEntry (long ipRouteDest, int what, long value)
{
    int retCode;
    int errorCode;
    ttRteEntryPtr ipRouteEntryPtr;

    tm_trace_func_entry(tfWriteIpRouteEntry);

/* initialize to default values */
    retCode = TM_SNMP_ERR_NOERROR;

/* try to lookup the routing entry */
    ipRouteEntryPtr = tm_malloc(sizeof(ttRteEntry));
    if (ipRouteEntryPtr != TM_RTE_NULL_PTR)
    {
        errorCode = tfSnmpRtFindIpRouteDest(ipRouteEntryPtr, ipRouteDest);
        tm_free(ipRouteEntryPtr);

        switch(errorCode)
        {
        case TM_ENOENT:
            retCode = TM_SNMP_ERR_NOSUCHNAME; /* row not found */
            break;
        case TM_ENOERROR:
        default:
            retCode = TM_SNMP_ERR_GENERR; /* we don't allow updates */
            break;
        }
    }
    else
    {
        tm_snmp_log_msg2 (
            "%s: tm_malloc failed, line %d\n",
            "tfWriteIpRouteEntry", __LINE__);
        retCode = TM_SNMP_ERR_GENERR; /* failed to allocate memory */
    }

    tm_trace_func_exit_rc(tfWriteIpRouteEntry, retCode);
    return retCode;
}

/****************************************************************************
* FUNCTION: tfWriteN2mEntry
*
* PURPOSE: This function is called to modify the row entry in
*   ipNetToMediaTable. The ipNetToMediaTable is indexed by ipNetToMediaIndex
*   and ipNetToMediaNetAddress ({n2mIfIndex, n2mNetAddr }). The calling
*   function passes as the first argument, n2mOldRowPtr, the pointer to
*   ttMib2IpNetToMediaEntry with index and net_addr fields filled in and
*   identifying the valid row entry in ipNetToMediaTable. The second argument,
*   n2mNewRowPtr, is also a pointer to ttMib2IpNetToMediaEntry with one
*   field having a non-zero value, and the remaining fields set to 0. The
*   field having the non-zero value is that field that is being modified, and
*   this fuction is called to modify only a single field at a time. If one of
*   n2mPhysAddr or n2mType is non-zero, this function must modify the field
*   values accordingly and return. If one of n2mIfIndex or n2mNetAddr is
*   non-zero, the function must delete the existing row saving the values of
*   all members not subject to change, and create a new row with the new
*   index field value specified. It is the responsibility of a calling
*   function to allocate memory for n2mOldRowPtr and n2mNewRowPtr.
*
* PARAMETERS:
*   n2mOldRowPtr:
*       pointer to ttMib2IpNetToMediaEntry with the
*       index { n2mIfIndex, n2mNetAddr } filled in on input
*   n2mNewRowPtr:
*       pointer to ttMib2IpNetToMediaEntry with the values filled in on input.
*       Only a single field in n2mNewRowPtr will be non-zero, all the others
*       will be zero. The field which is non-zero is the one that is being
*       updated.
*
* RETURNS:
*   TM_SNMP_ERR_NOERROR:
*       Success.
*   TM_SNMP_ERR_NOSUCHNAME:
*       Failure to find the requested row.
*   TM_SNMP_ERR_GENERR:
*       Non-specific error occurred.
*
* NOTES:
*   n2mNewRowPtr->n2mType set to TM_SNMP_N2M_TYPE_INVALID indicates that we must
*   delete the entry. No new rows can be created, only deleted and modified.
*   However, if an index field is changed (i.e. n2mNetAddr), then we must
*   delete the ARP cache entry and re-add it with the new index value. We
*   currently don't support changing the index field n2mIfIndex.
*
****************************************************************************/
int
tfWriteN2mEntry (struct tsMib2IpNetToMediaEntry *n2mOldRowPtr,
                 struct tsMib2IpNetToMediaEntry *n2mNewRowPtr)
{
    ttArpMapping arpMapping;
    int retCode;
    int errorCode;
    unsigned int oldN2mType;

    tm_trace_func_entry(tfWriteN2mEntry);

/* initialize default values */
    retCode = TM_SNMP_ERR_NOERROR; /* assume no error occurred */
    oldN2mType = TM_SNMP_N2M_TYPE_INVALID; /* assume we can't find the row */

    tm_ip_copy(n2mOldRowPtr->n2mNetAddr, arpMapping.arpmIpAddress);
    arpMapping.arpmCommand = TM_ARP_GET_BY_IP;
/* use the IP address to get the physical address, devIndex and TTL from the
   ARP cache. Note that this only finds resolved ARP entries. */
    errorCode = tfRtArpCommand(&arpMapping);

    if (errorCode == TM_ENOERROR)
    {
/* convert the TTL to an ARP entry type */
        switch(arpMapping.arpmTtl)
        {
        case TM_RTE_INF:
/* this only works because we only look at resolved ARP entries */
            oldN2mType = TM_SNMP_N2M_TYPE_STATIC;
            break;
        case 0:
            oldN2mType = TM_SNMP_N2M_TYPE_INVALID; /* this row doesn't exist */
            break;
        default:
            oldN2mType =  TM_SNMP_N2M_TYPE_DYNAMIC;
            break;
        }
    }

/* Check if we found a valid ARP cache entry. Note that we must match
   on all of the index fields, including the interface index. If we did
   not match on a valid ARP cache entry, then return an error indicating
   that the row wasn't found. */
    if ((oldN2mType == TM_SNMP_N2M_TYPE_INVALID)
        || ((errorCode == TM_ENOERROR)
            && (n2mOldRowPtr->n2mIfIndex
                != (unsigned int ) arpMapping.arpmDevIndex)))
    {
/* row was not found */
        tm_snmp_log_msg4 (
            "%s: row not found, netAddr= %lu, ifIndex= %d, arpmDevIndex= %d\n",
            "tfWriteN2mEntry ",
            n2mOldRowPtr->n2mNetAddr,
            n2mOldRowPtr->n2mIfIndex,
            arpMapping.arpmDevIndex);
        retCode = TM_SNMP_ERR_NOSUCHNAME;
    }
    else
    {
/* only one field is being modified at a time, and it is the only field in
   the new row which is non-zero */
        if (n2mNewRowPtr->n2mType != 0)
        {
/* we are being asked to change the type of the ARP cache entry, which
   results in a refresh of the ARP cache entry TTL if the type is
   TM_SNMP_N2M_TYPE_DYNAMIC and hasn't actually changed */
            switch (n2mNewRowPtr->n2mType)
            {
            case TM_SNMP_N2M_TYPE_STATIC:
                arpMapping.arpmTtl = TM_RTE_INF;
                break;
            case TM_SNMP_N2M_TYPE_INVALID:
                arpMapping.arpmTtl= 0UL;
                break;
            case TM_SNMP_N2M_TYPE_DYNAMIC:
            case TM_SNMP_N2M_TYPE_OTHER:
            default:
                arpMapping.arpmTtl= tm_context(tvArpTimeout);
                break;
            }

/* go change the type of the ARP cache entry */
            arpMapping.arpmCommand = TM_ARP_SET_TTL;
            errorCode = tfRtArpCommand(&arpMapping);

            if ((errorCode != TM_ENOERROR)
                && ((errorCode != TM_ENOENT)
                    && (n2mNewRowPtr->n2mType == TM_SNMP_N2M_TYPE_INVALID)))
            {
                tm_snmp_log_msg3 (
                    "%s: tfRtArpCommand TM_ARP_SET_TTL returned %d, line %d\n",
                    "tfWriteN2mEntry ",
                    errorCode, __LINE__);
                retCode = TM_SNMP_ERR_GENERR;
            }
        }
        else if (n2mNewRowPtr->n2mIfIndex != 0)
        {
            if (n2mNewRowPtr->n2mIfIndex
                != (unsigned int) arpMapping.arpmDevIndex)
            {
/* we do not support modifying the interface index */
                tm_snmp_log_msg1 (
                    "%s: modifying the interface index is not supported\n",
                    "tfWriteN2mEntry ");
                retCode = TM_SNMP_ERR_GENERR;
            }
/* if the interface index is not being changed, then we don't need to
   modify the ARP entry */
        }
        else if (tm_ip_not_zero(n2mNewRowPtr->n2mNetAddr))
        {
            if (tm_ip_not_match(
                    n2mOldRowPtr->n2mNetAddr,
                    n2mNewRowPtr->n2mNetAddr))
            {
/* we do not support modifying the IP address, because it is an index
   field of this table. */
                tm_snmp_log_msg1 (
                    "%s: modifying the IP address is not supported\n",
                    "tfWriteN2mEntry ");
                retCode = TM_SNMP_ERR_GENERR;
            }
/* if the IP address is not being changed, then we don't need to modify
   the ARP entry */
        }
        else
        {
/* assume that we are being asked to modify the physical address, since all
   of the other fields in the new row are 0 */

/* first see if the physical address has changed. If it hasn't, then
   we don't need to modify it. */
            if (tm_memcmp(
                    n2mNewRowPtr->n2mPhysAddr,
                    arpMapping.arpmEnetAddress, TM_MAX_PHYS_ADDR)
                != 0)
            {
/* we do not allow the physical address to be set to 0 */
                if ((n2mNewRowPtr->n2mPhysAddr[0] == '\0')
                    && (n2mNewRowPtr->n2mPhysAddr[1] == '\0')
                    && (n2mNewRowPtr->n2mPhysAddr[2] == '\0')
                    && (n2mNewRowPtr->n2mPhysAddr[3] == '\0')
                    && (n2mNewRowPtr->n2mPhysAddr[4] == '\0')
                    && (n2mNewRowPtr->n2mPhysAddr[5] == '\0'))
                {
                    tm_snmp_log_msg1 (
                        "%s: setting physical address to 0 is not supported\n",
                        "tfWriteN2mEntry ");
                    retCode = TM_SNMP_ERR_GENERR;
                }
                else
                {
/* modify the physical address associated with the ARP entry */
                    tm_bcopy(
                        n2mNewRowPtr->n2mPhysAddr,
                        arpMapping.arpmEnetAddress, TM_MAX_PHYS_ADDR);
/* go change the physical address of the ARP cache entry */
                    arpMapping.arpmCommand = TM_ARP_SET_PHYS;
                    errorCode = tfRtArpCommand(&arpMapping);

                    if (errorCode != TM_ENOERROR)
                    {
                        tm_snmp_log_msg3 (
                            "%s: tfRtArpCommand TM_ARP_SET_PHYS returned %d, "
                            "line %d\n",
                            "tfWriteN2mEntry ",
                            errorCode, __LINE__);
                        retCode = TM_SNMP_ERR_GENERR;
                    }
                }
            }
        }
    }

    tm_trace_func_exit_rc(tfWriteN2mEntry, retCode);
    return retCode;
}

/****************************************************************************
* FUNCTION: tfWriteAdminStat
*
* PURPOSE: This function is called to modify ifAdminStatus, the object in the
*   interfaces group of MIB-II, changing the state of the interface.
*   ifAdminStatus can take on values: up (1), down (2), and testing (3). The
*   testing state indicates that no operational packets can be passed through
*   this interface.
*
* PARAMETERS:
*   row:
*       The 1-based interface index.
*   value:
*       up (1), or down (2), or testing (3)
*
* RETURNS:
*   TM_SNMP_ERR_NOERR:
*       Success.
*   TM_SNMP_ERR_GENERR:
*       Failure.
*
* NOTES:
*   Currently, we don't support changing the state of the interface, so
*   TM_SNMP_ERR_GENERR is always returned.
*
****************************************************************************/
int
tfWriteAdminStat (int row, long value)
{
    tm_trace_func_entry(tfWriteAdminStat);

    tm_trace_func_exit_rc(tfWriteAdminStat, TM_SNMP_ERR_GENERR);
    return TM_SNMP_ERR_GENERR;
}

/****************************************************************************
* FUNCTION: tfWriteTcpState
*
* PURPOSE: This function is called to modify tcpConnState, the object in
*   tcpConnTable.
*
* PARAMETERS:
*   tcp_conn_entry:
*       pointer to ttMib2TcpConnection with the index { tcpConnLocalAddr,
*       tcpConnLocalPort, tcpConnRemoteAddr, tcpConnRemotePort } and
*       tcpConnState value filled in on input
*
* RETURNS:
*   TM_SNMP_ERR_NOERROR
*       Success.
*   TM_SNMP_ERR_NOSUCHNAME
*       Failure to find the requested row.
*   TM_SNMP_ERR_GENERR
*       Non-specific error occurred.
*
* NOTES:
*   This function is only called to close an existing TCP connection,
*   i.e. tcpConnState is set to 12 (deleteTCB).
*
****************************************************************************/
int
tfWriteTcpState (struct tsMib2TcpConnection *tcp_conn_entry)
{
    unsigned int returnValue;
    ttSocketEntryPtr socketEntryPtr;
    ttTcpVectPtr tcpVectPtr;

    tm_trace_func_entry(tfWriteTcpState);

/* assume IP addresses and port #s are stored internally in network byte
   order */
    socketEntryPtr = tfSocketLookup(
        TM_IP_TCP,
        (ttIpAddress) tcp_conn_entry->tcpConnLocalAddr,
        (ttIpPort) tcp_conn_entry->tcpConnLocalPort,
        (ttIpAddress) tcp_conn_entry->tcpConnRemoteAddr,
        (ttIpPort) tcp_conn_entry->tcpConnRemotePort,
        (tt16Bit)(   TM_SOC_TREE_CO_FLAG | TM_SOC_TREE_EXACT_MATCH ) );
    tcpVectPtr = (ttTcpVectPtr) socketEntryPtr;

    if (tcpVectPtr != TM_TCPVECT_NULL_PTR)
    {
        (void) tfTcpAbort (tcpVectPtr, TM_ECONNABORTED);

        tm_socket_checkin_call_unlock(socketEntryPtr);
        returnValue = TM_SNMP_ERR_NOERROR;
    }
    else
    {
        returnValue = TM_SNMP_ERR_NOSUCHNAME; /* could not find row */
    }

    tm_trace_func_exit_rc(tfWriteTcpState, returnValue);
    return returnValue;
}

#endif /* TRECK_OS */


