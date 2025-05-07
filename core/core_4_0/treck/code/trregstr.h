/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  Global SNMP agent structure
 * Filename:     trregstr.h
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:22  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */

#ifndef _TRREGSTR_H_
#define _TRREGSTR_H_

#ifdef __cplusplus
extern "C" {
#endif

#define TM_SNMP_MAX_USER_AUTH_PSWD_LEN      24
#define TM_SNMP_MAX_USER_PRIVACY_PSWD_LEN   24

#define TM_SNMP_MAX_NUM_TRAP_SINKS          5
#define TM_SNMP_MAX_NUM_READ_COMMUNITIES    5
#define TM_SNMP_MAX_NUM_WRITE_COMMUNITIES   5
#define TM_SNMP_MAX_COMMUNITY_LEN           24

#define TM_DEFAULT_ENTERPRISE_NUMBER        29999
#define TM_DEFAULT_ENTERPRISE_LENGTH        8

#define TM_SNMP_RECORD_LOCKED               -7

#define TM_SNMP_COMMUNITY_LOCK_DELAY        5       /*msec */

#define NUM_SYSORENTRIES	5

#ifndef TM_TRECK_OS
#define TM_SNMP_LOG_BUFFER_LEN              4096
#endif /* !TM_TRECK_OS */

typedef struct tsSnmpd
{
    ttSnmpSetHandling *snmpSetListStart;
    int (*snmpWriteMethod) (
        int action, unsigned char *var_val,
        unsigned char var_val_type, int var_val_len, oid * name, int length);
    int (*snmpCreateMethod) (oid * indx, int index_length, oid status);
    int (*snmpDeleteMethod) (oid * indx, int index_length);

#ifdef TM_SNMP_AGENT_V2C
    ttSnmpRepeater snmpRepeaterList[10];
#endif  /* TM_SNMP_AGENT_V2C */

#ifndef TM_TRECK_OS
    char *snmpLogBuffer;
#endif /* !TM_TRECK_OS */
    long snmpStartTime;

    struct tsSnmpTrapParms snmpTrap[TM_SNMP_MAX_NUM_TRAP_SINKS];
    struct tsSnmpLockRecord
    {
        int snmpCommunityLock;
        int snmpTrapLock;
    }
    snmpRecordLock;
    struct tsSnmpCache
    {
        oid snmpIfcIndex;
        void *snmpIfcDevPtr;
    }
    snmpCache;
    union tuSnmpGlobalReturn
    {
        unsigned char snmpBufReturn[256];
        long snmpLongReturn;
    }
    snmpGlobalReturnU;
    struct tsMibSnmp mibSnmp;
    struct tsMibSystem mibSystem;

    struct tsMibSysor my_mib_sysor[NUM_SYSORENTRIES];

#ifdef TM_SNMP_AGENT_V3
    struct tsSnmpSecurityInit
    {
        unsigned int snmpSaltInteger;
        unsigned char snmpKeyedHashMd5[TM_SNMP_HMACMD5_PROPER_LEN];
        unsigned char snmpPrivateKeyedHash[2 * TM_SNMP_DES_PROPER_LEN];
        struct tsSnmpEngineData snmpEngine;
    }
    snmpInitSecurity;
    struct tsSnmpTablesInit
    {
        struct tsSnmpUsmUserTable *snmpUsmUserEntryStart;
        struct tsSnmpVacmContextTable *snmpVacmContextEntryStart;
        struct tsSnmpVacmSec2GroupTable *snmpVacmSec2GroupEntryStart;
        struct tsSnmpVacmAccessTable *snmpVacmAccessEntryStart;
        struct tsSnmpVacmViewTreeFamilyTable 
        *snmpVacmViewTreeFamilyEntryStart;
    }
    snmpInitTables;
    struct tsSnmpTablesV3
    {
        struct tsSnmpUsmStats snmpUsmStats;

        struct tsSnmpMpdStats snmpMpdStats;

        struct tsSnmpVacmSpinLock snmpVacmSpinLock;

        struct tsSnmpSetSerialNo snmpSetSerialNo;

    }
    snmpV3Tables;
#endif                          /* SNMP_AGENT_V3 */

#ifdef TM_LOCK_NEEDED
/* snmpdStopLockEntry is used to synchronize between tfSnmpdStop and
   tfSnmpdMain. Without this lock, tfSnmpdMain could call tfSnmpFreeGlobals
   before tfSnmpdStop has completed processing. */
    ttLockEntry snmpdStopLockEntry;
#endif /* TM_LOCK_NEEDED */

#ifndef TM_TRECK_OS
    int snmpLogBufferLength;
    int snmpLogMsgEnd;
#endif /* !TM_TRECK_OS */

    int snmpMib2Status;
    int snmpInTotalReqVars;
    int snmpSocket;
    int snmpPort;

#define TM_SNMP_STATE_AGENT_RUNNING     (tt16Bit) 0x0001
#define TM_SNMP_STATE_BLOCKING_ON       (tt16Bit) 0x0002
#define TM_SNMP_STATE_AGENT_STOPPING    (tt16Bit) 0x0004
    tt16Bit snmpState; /* LSB set to 1 indicates agent is running */
    tt16Bit snmpPad;   /* pad to 32-bit address boundary */

#ifdef TM_SNMP_AGENT_V3
/** SNMPv3 secret passwords **/
    char snmpUserAuthPswd[((TM_SNMP_MAX_USER_AUTH_PSWD_LEN + 3) / 4) * 4];
    char snmpUserPrivacyPswd[
        ((TM_SNMP_MAX_USER_PRIVACY_PSWD_LEN + 3) / 4) * 4];
#endif  /** SNMP_AGENT_V3   **/

    char snmpReadCommunities[
        TM_SNMP_MAX_NUM_READ_COMMUNITIES][
            ((TM_SNMP_MAX_COMMUNITY_LEN + 3) / 4) * 4];
    char snmpWriteCommunities[
        TM_SNMP_MAX_NUM_WRITE_COMMUNITIES][
            ((TM_SNMP_MAX_COMMUNITY_LEN + 3) / 4) * 4];
}
ttSnmpd;
typedef ttSnmpd *ttSnmpdPtr;

#ifdef __cplusplus
}
#endif

#endif /* #ifndef _TRREGSTR_H_ */
