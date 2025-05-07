/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  SNMP v3 initialization functions 
 * Filename:     trv3init.c
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:24  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 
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

#include "trconcpt.h"

#include "trregstr.h"
#include "trintapi.h"

#ifdef TM_SNMP_AGENT_V3

/* constant declarations and enumerations */

/* type definitions */
typedef struct tsSnmpUsmInit
{
    char suiName[32];
    int suiNameLen;
    char suiSecurityName[32];
    int suiSecurityNameLen;
    oid suiCloneFromOid[32];
    int suiCloneFromLen;
    oid suiAuthProtocol[32];
    int suiAuthProtocolLen;
    char suiAuthKeyChange[32];
    int suiAuthKeyChangeLen;
    char suiOwnAuthKeyChange[32];
    int suiOwnAuthKeyChangeLen;
    oid suiPrivProtocol[32];
    int suiPrivProtocolLen;
    char suiPrivKeyChange[32];
    int suiPrivKeyChangeLen;
    char suiOwnPrivKeyChange[32];
    int suiOwnPrivKeyChangeLen;
    char suiUuPublic[32];
    int suiPublicLen;
    int suiStorageType;
    int suiStatus;
} ttSnmpUsmInit;

typedef struct tsSnmpVacmContextInit
{
    char svciName[32];
    int svciNameLen;
} ttSnmpVacmContextInit;

typedef struct tsSnmpVacmSec2GroupInit
{
    int svsgModel;
    char svsgName[32];
    int svsgNameLen;
    char svsgGroupName[32];
    int svsgGroupNameLen;
    int svsgStorageType;
    int svsgStatus;
} ttSnmpVacmSec2GroupInit;

typedef struct tsSnmpVacmAccessInit
{
    char svaiGroupName[32];
    int svaiGroupNameLen;
    char svaiPrefix[32];
    int svaiPrefixLen;
    int svaiModel;
    int svaiLevel;
    int svaiMatch;
    char svaiReadName[32];
    int svaiReadNameLen;
    char svaiWriteName[32];
    int svaiWriteNameLen;
    char svaiNotifyName[32];
    int svaiNotifyNameLen;
    int svaiStorageType;
    int svaiStatus;
} ttSnmpVacmAccessInit;

typedef struct tsSnmpVacmVtfInit
{
    char svviName[32];
    int svviNameLen;
    oid svviSubtree[32];
    int svviSubtreeLen;
    unsigned char svviMask[2];
    char svviPad[2]; /* pad to 32-bit address boundary */
    int svviMaskLen;
    int svviType;
    int svviStorageType;
    int svviStatus;
} ttSnmpVacmVtfInit;

typedef struct
{
    unsigned long buffer[4];
    unsigned char count[8];
    unsigned long done;
}
MDstruct, *MDptr;

/* local function prototypes */
static unsigned long tfSnmpGetRandom (void);
static void tfGetKeyedHash (void);
static void tfGetPrivateHash (void);

/**static**/ int tfGenerateKu (unsigned char *, unsigned int, unsigned char *,
                  unsigned int *);
/**static**/ int generate_kul (
    unsigned char *, unsigned int, unsigned char *, unsigned int,
    unsigned char *, unsigned int *);
static int sc_hash (
    unsigned char *, unsigned int, unsigned char *, unsigned int *);
static void MDbegin (MDptr);
static int MDupdate (MDptr, unsigned char *, unsigned int);
static void MDprint (MDptr);
static void MDreverse (unsigned long *);
static void MDget (MDptr, unsigned char *, unsigned int /*size_t */ );
static void MDblock (MDptr, unsigned long *);
/*static*/ int MDchecksum (
    unsigned char *, unsigned int, unsigned char *, unsigned int);

static void tfInitializeEngine (void);
static int tfInitializeUsmUserEntry (void);
static int tfInitializeVacmContextEntry (void);
static int tfInitializeVacmSecurityToGroupEntry (void);
static int tfInitializeVacmAccessEntry (void);
static int tfInitializeVacmViewTreeFamilyEntry (void);

/* static const tables */
/* #define USM_INITIAL_ENTRIES   2 */
const ttSnmpUsmInit tvSnmpUsmInit[] =
{
    {
        "initial", 7, "initial", 7,
        {
        1, 3, 6, 1, 4, 1, 115, 0}
        , 8 * sizeof (oid),
        {
        TM_SNMP_USM_MD5AUTH_PROTOCOL}
/*        , TM_SNMP_USM_PROTOCOLS_LEN * sizeof (oid), "Elmic", 5, "Elmic USA", 9, */
        , TM_SNMP_USM_PROTOCOLS_LEN * sizeof (oid), "Elmic", 5, "", 0,
        {
        TM_SNMP_USM_DESPRIV_PROTOCOL}
    , TM_SNMP_USM_PROTOCOLS_LEN * sizeof (oid),
/*            "Treck", 5, "Treck USA", 9, "Public", 6, 4, 1} */
            "", 0, "", 0, "Public", 6, 4, 1}
    ,
    {
        "initial1", 8, "initial1", 8,
        {
        1, 3, 6, 1, 4, 1, 115, 0}
        , 8 * sizeof (oid),
        {
        TM_SNMP_USM_NOAUTH_PROTOCOL}
        , TM_SNMP_USM_PROTOCOLS_LEN * sizeof (oid),
/*            "auth key", 8, "own auth key", 12, */
            "auth key", 8, "", 0,
        {
        TM_SNMP_USM_NOPRIV_PROTOCOL}
    , TM_SNMP_USM_PROTOCOLS_LEN * sizeof (oid),
/*            "privacy key", 11, "ownpriv key", 11, "private", 7, 2, 1} */
            "", 0, "", 0, "private", 7, 2, 1}
    ,





    {
        "initial2", 8, "initial2", 8,
        {
        1, 3, 6, 1, 4, 1, 115, 0}
        , 8 * sizeof (oid),
        {
        TM_SNMP_USM_MD5AUTH_PROTOCOL}
        , TM_SNMP_USM_PROTOCOLS_LEN * sizeof (oid),
            "auth key", 8, "", 0,
        {
        TM_SNMP_USM_NOPRIV_PROTOCOL}
    , TM_SNMP_USM_PROTOCOLS_LEN * sizeof (oid),
            "", 0, "", 0, "private", 7, 2, 1}
    ,




    {
        "", 0, "", 0,
        {
        0}
        , 0,
        {
        0}
        , 0, "", 0, "", 0,
        {
        0}
    , 0, "", 0, "", 0, "", 0, -1, 0}
};

const ttSnmpVacmContextInit tvSnmpVacmContextInit[] =
{
    {
    "", 0}
    ,
    {
    "context_1", 9}
    ,
    {
    "context_2", 9}
    ,
    {
    "", -1}
};

/* #define VACM_S2G_INITIAL_ENTRIES      2 */
const ttSnmpVacmSec2GroupInit tvSnmpVacmSec2GroupInit[] =
{
    {
    3, "initial", 7, "group 1", 7, 2/*5*/, 1}
    ,
    {
    3, "Elmic Systems", 13, "group 2", 7, 2/*5*/, 1}
    ,
    {
    -1, "", 0, "", 0, 0, 0}
};

/* #define VACM_ACC_INITIAL_ENTRIES      2 */
const ttSnmpVacmAccessInit tvSnmpVacmAccessInit[] =
{
    {
    "group 1", 7,
            "context_2", 9,
            3, 1, 1, "read view", 9, "write view", 10, "notify view", 11, 2/*5*/, 1}
    ,
    {
    "group 2", 7,
            "", 0,
            3, 0, 2, "read view", 9, "write view", 10, "notify view", 11, 2/*5*/, 1}
    ,
    {
    "", 0, "", 0, -1, 0, 0, "", 0, "", 0, "", 0, 0, 0}
};

/* #define VACM_VTF_INITIAL_ENTRIES      1 */
const ttSnmpVacmVtfInit tvSnmpVacmVtfInit[] =
{
    {
        "read view", 9,
        {1, 3, 6, 1, 2, 1, 3, 1, 5},
/** IWL 3.1.1.3, 3.2.3.3, 3.4.3.1, 3.4.3.2, 3.4.3.3, 3.5.2.6, 3.5.2.4, 3.5.2.2,
    3.5.2.1, 3.5.1.6, 3.5.1.2, 3.4.6.2, 3.4.4.1, 3.4.4.2, 3.4.4.3, 3.4.4.4 ***/
#if 0
        4/*9*/ * sizeof (oid),
        {0xf0, 0x00},
#endif
        2 * sizeof (oid),
        {0x00, 0x00},
/** end IWL 3.1.1.3, 3.2.3.3, 3.4.3.1, 3.4.3.2, 3.4.3.3, 3.5.2.6, 3.5.2.4, 3.5.2.2,
    3.5.2.1, 3.5.1.6, 3.5.1.2, 3.4.6.2, 3.4.4.1, 3.4.4.2, 3.4.4.3, 3.4.4.4 ***/
        {0x00},
        2, 1, 2/*5*/, 1},
    {
        "write view", 10,
        {1, 3, 6, 1, 2, 1, 3, 1, 5},
        2 * sizeof (oid),
        {0x00, 0x00},
        {0x00},
        2, 1, 2/*5*/, 1},

    {
        "", 0,
        {0},
        0,
        {0x00},
        {0x00},
        0, 0, -1, 0}
};


/* macro definitions */

/************************************************************
*
* FUNCTION: tfInitializeEngine
*
* PURPOSE
*  Initialize engine
*
* PARAMETERS:
*  None
*
* RETURNS
*  None
*
*************************************************************/
static void
tfInitializeEngine ()
{
        long num = htonl (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                          snmpTrap[0].stpEnterpriseNum | 0x80000000L);

    tm_snmp_log_msg1 (
        "tfInitializeEngine: trap_p.source_ip = %lx\n",
        (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpTrap[0].stpSourceIp));
    tm_snmp_bzero (
        (char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpV3Tables.snmpUsmStats,
        sizeof (struct tsSnmpUsmStats));
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpV3Tables.snmpUsmStats.susUserSpinLock = tfSnmpGetRandom ();

    tm_snmp_bzero (
        (char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpV3Tables.snmpMpdStats,
        sizeof (struct tsSnmpMpdStats ));


    tm_snmp_bcpy (
        (char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitSecurity.snmpEngine.sedId, (char *) &num, 4);
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitSecurity.snmpEngine.sedId[4] = (char) 1;
    tm_snmp_bcpy (
        (char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitSecurity.snmpEngine.sedId[5],
        (char *) &((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpTrap[0].stpSourceIp, 4);

    {
        int s;
        tm_snmp_log_msg0 ("Engine id = ");
        for (s = 0; s < 9; s++)
            tm_snmp_log_msg1 (
                "%02x ", (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                          snmpInitSecurity.snmpEngine.sedId[s]));
        tm_snmp_log_msg0 ("\n");
    }

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitSecurity.snmpEngine.sedBoots = 1;
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitSecurity.snmpEngine.sedTime = 0;
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitSecurity.snmpEngine.sedMaxMsgSize = TM_SNMP_MAX_LEN;
}

/************************************************************
*
* FUNCTION: tfInitializeUsmUserEntry
*
* PURPOSE
*  Initialize usmUserTable
*
* PARAMETERS:
*  None
*
* RETURNS
*  None
*
*************************************************************/

static int
tfInitializeUsmUserEntry ()
{
    int i;
    struct tsSnmpUsmUserTable *entry;

    if(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
       snmpInitTables.snmpUsmUserEntryStart)
        return 0;

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpUsmUserEntryStart =
        (struct tsSnmpUsmUserTable *) tm_snmp_malloc (
            sizeof (struct tsSnmpUsmUserTable));
    if (!((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpUsmUserEntryStart)
    {
        tm_snmp_log_msg0 (
            "Can't malloc usm_usr_entry_start, continue w/o it\n");
        return 1;
    }

    tm_snmp_bzero (
        (char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpUsmUserEntryStart,
                sizeof (struct tsSnmpUsmUserTable));
    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpUsmUserEntryStart;
    i = 0;
    while (tvSnmpUsmInit[i].suiStorageType != -1)
    {
        entry->suutNext = (struct tsSnmpUsmUserTable *)
            tm_snmp_malloc (sizeof (struct tsSnmpUsmUserTable));
        if (!entry->suutNext)
        {
            tm_snmp_log_msg0 (
                "Can't malloc usm_usr_entry 1st row, continue w/o it\n");
            return 1;
        }
        tm_snmp_bzero (
            (char *) entry->suutNext, sizeof (struct tsSnmpUsmUserTable));
        tm_snmp_bcpy (
            (char *) entry->suutNext->suutEngineId,
            (char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitSecurity.snmpEngine.sedId, TM_SNMP_ENGINEID_LEN);

        entry->suutNext->suutEngineIdLen = TM_SNMP_ENGINEID_LEN;

        tm_snmp_strcpy (entry->suutNext->suutName, tvSnmpUsmInit[i].suiName);
        entry->suutNext->suutNameLen = tvSnmpUsmInit[i].suiNameLen;
        entry->suutNext->suutName[entry->suutNext->suutNameLen] = '\0';

        tm_snmp_strcpy (
            entry->suutNext->suutSecurityName,
            tvSnmpUsmInit[i].suiSecurityName);
        entry->suutNext->suutSecurityNameLen =
            tvSnmpUsmInit[i].suiSecurityNameLen;
        entry->suutNext->suutSecurityName[
            entry->suutNext->suutSecurityNameLen] = '\0';

        tm_snmp_bcpy ((char *) entry->suutNext->suutCloneFrom,
                   (char *) tvSnmpUsmInit[i].suiCloneFromOid,
                   tvSnmpUsmInit[i].suiCloneFromLen);
        entry->suutNext->suutCloneFromLen =
            tvSnmpUsmInit[i].suiCloneFromLen / sizeof (oid);

        tm_snmp_bcpy ((char *) entry->suutNext->suutAuthProtocol,
                   (char *) tvSnmpUsmInit[i].suiAuthProtocol,
                   tvSnmpUsmInit[i].suiAuthProtocolLen);
        entry->suutNext->suutAuthProtocolLen =
            tvSnmpUsmInit[i].suiAuthProtocolLen / sizeof (oid);

        tm_snmp_strcpy (
            entry->suutNext->suutAuthKeyChange,
            tvSnmpUsmInit[i].suiAuthKeyChange);
        entry->suutNext->suutAuthKeyChangeLen =
            tvSnmpUsmInit[i].suiAuthKeyChangeLen;
        entry->suutNext->suutAuthKeyChange[
            entry->suutNext->suutAuthKeyChangeLen] = '\0';

        tm_snmp_strcpy (entry->suutNext->suutOwnAuthKeyChange,
                     tvSnmpUsmInit[i].suiOwnAuthKeyChange);
        entry->suutNext->suutOwnAuthKeyChangeLen =
            tvSnmpUsmInit[i].suiOwnAuthKeyChangeLen;
        entry->suutNext->suutOwnAuthKeyChange[
            entry->suutNext->suutOwnAuthKeyChangeLen] = '\0';

        tm_snmp_bcpy (
            (char *) entry->suutNext->suutPrivProtocol,
            (char *) tvSnmpUsmInit[i].suiPrivProtocol,
            tvSnmpUsmInit[i].suiPrivProtocolLen);
        entry->suutNext->suutPrivProtocolLen =
            tvSnmpUsmInit[i].suiPrivProtocolLen / sizeof (oid);

        tm_snmp_strcpy (
            entry->suutNext->suutPrivKeyChange,
            tvSnmpUsmInit[i].suiPrivKeyChange);
        entry->suutNext->suutPrivKeyChangeLen =
            tvSnmpUsmInit[i].suiPrivKeyChangeLen;
        entry->suutNext->suutPrivKeyChange[
            entry->suutNext->suutPrivKeyChangeLen] = '\0';

        tm_snmp_strcpy (
            entry->suutNext->suutOwnPrivKeyChange,
            tvSnmpUsmInit[i].suiOwnPrivKeyChange);
        entry->suutNext->suutOwnPrivKeyChangeLen =
            tvSnmpUsmInit[i].suiOwnPrivKeyChangeLen;
        entry->suutNext->suutOwnPrivKeyChange[
            entry->suutNext->suutOwnPrivKeyChangeLen] = '\0';

        tm_snmp_strcpy (
            entry->suutNext->suutUuPublic, tvSnmpUsmInit[i].suiUuPublic);
        entry->suutNext->suutPublicLen = tvSnmpUsmInit[i].suiPublicLen;
        entry->suutNext->suutUuPublic[entry->suutNext->suutPublicLen] = '\0';

        entry->suutNext->suutStorageType = tvSnmpUsmInit[i].suiStorageType;
        entry->suutNext->suutStatus = tvSnmpUsmInit[i].suiStatus;
        entry = entry->suutNext;
        i++;
    }
    return 0;
}

/************************************************************
*
* FUNCTION: tfInitializeVacmContextEntry
*
* PURPOSE
*  Initialize vacmContextTable
*
* PARAMETERS:
*  None
*
* RETURNS
*  None
*
*************************************************************/

static int
tfInitializeVacmContextEntry (void)
{
    int i;
    struct tsSnmpVacmContextTable *entry;

    if(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
       snmpInitTables.snmpVacmContextEntryStart)
        return 0;

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmContextEntryStart =
        (struct tsSnmpVacmContextTable *)
        tm_snmp_malloc (sizeof (struct tsSnmpVacmContextTable));
    if (!((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmContextEntryStart)
    {
        tm_snmp_log_msg0 (
            "Can't malloc vacm_context_entry_start, continue w/o it\n");
        return 1;
    }

    tm_snmp_bzero (
        (char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmContextEntryStart,
        sizeof (struct tsSnmpVacmContextTable));
    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmContextEntryStart;
    i = 0;
    for (i = 0; i < VACM_CONTEXT_ENTRIES; i++)
    {
        entry->svctNext = (struct tsSnmpVacmContextTable *)
            tm_snmp_malloc (sizeof (struct tsSnmpVacmContextTable));
        if (!entry->svctNext)
        {
            tm_snmp_log_msg0 (
                "Can't malloc vacm_context_entry row, continue w/o it\n");
            return 1;
        }
        tm_snmp_bzero (
            (char *) entry->svctNext, sizeof (struct tsSnmpVacmContextTable));
        tm_snmp_strcpy (
            (char *) entry->svctNext->svctName,
            tvSnmpVacmContextInit[i].svciName);

        entry->svctNext->svctNameLen = tvSnmpVacmContextInit[i].svciNameLen;
        entry->svctNext->svctName[entry->svctNext->svctNameLen] = '\0';
        tm_snmp_log_msg2 (
            "CONTEXT entry %s %d\n",
            entry->svctNext->svctName,
            (entry->svctNext->svctNameLen));
        entry = entry->svctNext;
    }
    return 0;
}

/************************************************************
*
* FUNCTION: tfInitializeVacmSecurityToGroupEntry
*
* PURPOSE
*  Initialize vacmSecurityToGroupTable
*
* PARAMETERS:
*  None
*
* RETURNS
*  None
*
*************************************************************/

static int
tfInitializeVacmSecurityToGroupEntry (void)
{
    int i;
    struct tsSnmpVacmSec2GroupTable *entry;

    if(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
       snmpInitTables.snmpVacmSec2GroupEntryStart)
        return 0;

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmSec2GroupEntryStart =
        (struct tsSnmpVacmSec2GroupTable *)
        tm_snmp_malloc (sizeof (struct tsSnmpVacmSec2GroupTable));
    if (!((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmSec2GroupEntryStart)
    {
        tm_snmp_log_msg0(
            "Can't malloc vacm_security2group_entry_start, continue w/o it\n");
        return 1;
    }
    tm_snmp_bzero (
        (char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmSec2GroupEntryStart,
        sizeof (struct tsSnmpVacmSec2GroupTable));
    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmSec2GroupEntryStart;
    i = 0;
    while (tvSnmpVacmSec2GroupInit[i].svsgModel != -1)
    {
        entry->svgtNext = (struct tsSnmpVacmSec2GroupTable *)
            tm_snmp_malloc (sizeof (struct tsSnmpVacmSec2GroupTable));
        if (!entry->svgtNext)
        {
            tm_snmp_log_msg0 (
                "Can't malloc vacm_s2g_entry 1st row, continue w/o it\n");
            return 1;
        }
        tm_snmp_bzero (
            (char *) entry->svgtNext,
            sizeof (struct tsSnmpVacmSec2GroupTable));
        entry->svgtNext->svgtModel = tvSnmpVacmSec2GroupInit[i].svsgModel;
        tm_snmp_strcpy (
            entry->svgtNext->svgtName, tvSnmpVacmSec2GroupInit[i].svsgName);
        entry->svgtNext->svgtNameLen = tvSnmpVacmSec2GroupInit[i].svsgNameLen;

        entry->svgtNext->svgtName[entry->svgtNext->svgtNameLen] = '\0';
        tm_snmp_strcpy (
            entry->svgtNext->svgtGroupName,
            tvSnmpVacmSec2GroupInit[i].svsgGroupName);
        entry->svgtNext->svgtGroupNameLen =
            tvSnmpVacmSec2GroupInit[i].svsgGroupNameLen;
        entry->svgtNext->svgtGroupName[entry->svgtNext->svgtGroupNameLen] =
            '\0';
        entry->svgtNext->svgtStorageType =
            tvSnmpVacmSec2GroupInit[i].svsgStorageType;
        entry->svgtNext->svgtStatus = tvSnmpVacmSec2GroupInit[i].svsgStatus;

        entry = entry->svgtNext;
        i++;
    }
    return 0;
}

/************************************************************
*
* FUNCTION: tfInitializeVacmAccessEntry
*
* PURPOSE
*  Initialize vacmAccessTable
*
* PARAMETERS:
*  None
*
* RETURNS
*  None
*
*************************************************************/

static int
tfInitializeVacmAccessEntry (void)
{
    int i;
    struct tsSnmpVacmAccessTable *entry;

    if(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
       snmpInitTables.snmpVacmAccessEntryStart)
        return 0;

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmAccessEntryStart =
        (struct tsSnmpVacmAccessTable *)
        tm_snmp_malloc (sizeof (struct tsSnmpVacmAccessTable));
    if (!((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmAccessEntryStart)
    {
        tm_snmp_log_msg0 (
            "Can't malloc vacm_access_entry_start, continue w/o it\n");
        return 1;
    }
    tm_snmp_bzero (
        (char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmAccessEntryStart,
        sizeof (struct tsSnmpVacmAccessTable));

    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmAccessEntryStart;
    i = 0;
    while (tvSnmpVacmAccessInit[i].svaiModel != -1)
    {
        entry->svatNext = (struct tsSnmpVacmAccessTable *)
            tm_snmp_malloc (sizeof (struct tsSnmpVacmAccessTable));
        if (!entry->svatNext)
        {
            tm_snmp_log_msg0
                ("Can't malloc vacm_access_entry 1st row, continue w/o it\n");
            return 1;
        }
        tm_snmp_bzero (
            (char *) entry->svatNext, sizeof (struct tsSnmpVacmAccessTable));
        tm_snmp_strcpy (
            entry->svatNext->svatGroupName,
            tvSnmpVacmAccessInit[i].svaiGroupName);
        entry->svatNext->svatGroupNameLen =
            tvSnmpVacmAccessInit[i].svaiGroupNameLen;
        entry->svatNext->svatGroupName[entry->svatNext->svatGroupNameLen] =
            '\0';
        tm_snmp_strcpy (
            entry->svatNext->svatPrefix, tvSnmpVacmAccessInit[i].svaiPrefix);
        entry->svatNext->svatPrefixLen = tvSnmpVacmAccessInit[i].svaiPrefixLen;
        entry->svatNext->svatPrefix[entry->svatNext->svatPrefixLen] = '\0';
        entry->svatNext->svatModel = tvSnmpVacmAccessInit[i].svaiModel;
        entry->svatNext->svatLevel = tvSnmpVacmAccessInit[i].svaiLevel;
        entry->svatNext->svatMatch = tvSnmpVacmAccessInit[i].svaiMatch;
        tm_snmp_strcpy (
            entry->svatNext->svatReadName,
            tvSnmpVacmAccessInit[i].svaiReadName);
        entry->svatNext->svatReadNameLen =
            tvSnmpVacmAccessInit[i].svaiReadNameLen;
        entry->svatNext->svatReadName[entry->svatNext->svatReadNameLen] = '\0';
        tm_snmp_strcpy (
            entry->svatNext->svatWriteName,
            tvSnmpVacmAccessInit[i].svaiWriteName);
        entry->svatNext->svatWriteNameLen =
            tvSnmpVacmAccessInit[i].svaiWriteNameLen;
        entry->svatNext->svatWriteName[entry->svatNext->svatWriteNameLen] =
            '\0';
        tm_snmp_strcpy (
            entry->svatNext->svatNotifyName,
            tvSnmpVacmAccessInit[i].svaiNotifyName);
        entry->svatNext->svatNotifyNameLen =
            tvSnmpVacmAccessInit[i].svaiNotifyNameLen;
        entry->svatNext->svatNotifyName[entry->svatNext->svatNotifyNameLen] =
            '\0';
        entry->svatNext->svatStorageType =
            tvSnmpVacmAccessInit[i].svaiStorageType;
        entry->svatNext->svatStatus = tvSnmpVacmAccessInit[i].svaiStatus;
        entry = entry->svatNext;
        i++;
    }
    return 0;
}

/************************************************************
*
* FUNCTION: tfInitializeVacmViewTreeFamilyEntry
*
* PURPOSE
*  Initialize vacmViewTreeFamilyTable
*
* PARAMETERS:
*  None
*
* RETURNS
*  None
*
*************************************************************/

static int
tfInitializeVacmViewTreeFamilyEntry (void)
{
    int i;
    struct tsSnmpVacmViewTreeFamilyTable *entry;

    if(((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
       snmpInitTables.snmpVacmViewTreeFamilyEntryStart)
        return 0;

    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmViewTreeFamilyEntryStart =
        (struct tsSnmpVacmViewTreeFamilyTable *)
        tm_snmp_malloc (sizeof (struct tsSnmpVacmViewTreeFamilyTable));
    if (!((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmViewTreeFamilyEntryStart)
    {
        tm_snmp_log_msg0 (
            "Can't malloc vacm_viewtreefamily_entry_start, continue w/o it\n");
        return 1;
    }
    tm_snmp_bzero (
        (char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmViewTreeFamilyEntryStart,
        sizeof (struct tsSnmpVacmViewTreeFamilyTable));
    entry = ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitTables.snmpVacmViewTreeFamilyEntryStart;
    i = 0;
    while (tvSnmpVacmVtfInit[i].svviStorageType != -1)
    {
        entry->svvtNext = (struct tsSnmpVacmViewTreeFamilyTable *)
            tm_snmp_malloc (sizeof (struct tsSnmpVacmViewTreeFamilyTable));
        if (!((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitTables.snmpVacmViewTreeFamilyEntryStart->
            svvtNext)
        {
            tm_snmp_log_msg0 (
                "Can't malloc vacm_vtf_entry 1st row, continue w/o it\n");
            return 1;
        }

        tm_snmp_bzero (
            (char *) entry->svvtNext,
            sizeof (struct tsSnmpVacmViewTreeFamilyTable));
        tm_snmp_strcpy (
            entry->svvtNext->svvtName, tvSnmpVacmVtfInit[i].svviName);
        entry->svvtNext->svvtNameLen = tvSnmpVacmVtfInit[i].svviNameLen;
        entry->svvtNext->svvtName[entry->svvtNext->svvtNameLen] = '\0';
        tm_snmp_bcpy (
            (char *) entry->svvtNext->svvtSubtree,
            (char *) tvSnmpVacmVtfInit[i].svviSubtree,
            tvSnmpVacmVtfInit[i].svviSubtreeLen);
        entry->svvtNext->svvtSubtreeLen =
            tvSnmpVacmVtfInit[i].svviSubtreeLen / sizeof (oid);
        tm_snmp_bzero (
            (char *) entry->svvtNext->svvtMask,
            tvSnmpVacmVtfInit[i].svviMaskLen);
        entry->svvtNext->svvtMask[0] = tvSnmpVacmVtfInit[i].svviMask[0];
        entry->svvtNext->svvtMask[1] = tvSnmpVacmVtfInit[i].svviMask[1];
        entry->svvtNext->svvtMaskLen = tvSnmpVacmVtfInit[i].svviMaskLen;
        entry->svvtNext->svvtType = tvSnmpVacmVtfInit[i].svviType;
        entry->svvtNext->svvtStorageType =
            tvSnmpVacmVtfInit[i].svviStorageType;
        entry->svvtNext->svvtStatus = tvSnmpVacmVtfInit[i].svviStatus;
        entry = entry->svvtNext;
        i++;
    }
    return 0;
}

/************************************************************
*
* FUNCTION: tfInitializeV3 
*
* PURPOSE
*  Initialize SNMPv3 part of agent
*
* PARAMETERS:
*  None
*
* RETURNS
*  None
*
*************************************************************/

int
tfInitializeV3 ()
{
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpV3Tables.snmpSetSerialNo.snmpSetSerialNo= tfSnmpGetRandom ();
    tfInitializeEngine ();
    tfInitializeUsmUserEntry ();
    tfInitializeVacmContextEntry ();
    tfInitializeVacmSecurityToGroupEntry ();
    tfInitializeVacmAccessEntry ();
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpV3Tables.snmpVacmSpinLock.svslViewSpinLock = tfSnmpGetRandom ();
    tfInitializeVacmViewTreeFamilyEntry ();
    tfGetKeyedHash ();
    tfGetPrivateHash ();
    ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitSecurity.snmpSaltInteger = tfSnmpGetRandom ();
    return 0;
}

/************************************************************
*
* FUNCTION: tfGetPrivateHash
*
* PURPOSE
*  Generate DES hash string
*
* PARAMETERS:
*  None
*
* RETURNS
*  None
*
*************************************************************/
static void
tfGetPrivateHash ()
{
/**
    unsigned char privkey[100], kul[100];
**/
    unsigned char *privkey, *kul;
    unsigned int privkeylen, kulen = 16;
    int result;

    unsigned int englen = TM_SNMP_ENGINEID_LEN;

    privkey = (unsigned char *)tm_snmp_malloc(100 * sizeof(char));
    if(!privkey)
    {
        tm_snmp_log_msg0("Cannot allocate privkey");
        return;
    }
    kul = (unsigned char *)tm_snmp_malloc(100 * sizeof(char));
    if(!kul )
    {
        tm_snmp_log_msg0("Cannot allocate kul ");
        tm_snmp_free(privkey);
        return;
    }

    result = tfGenerateKu (
        (unsigned char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpUserPrivacyPswd,
        tm_snmp_strlen (
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpUserPrivacyPswd),
        privkey, &privkeylen);

/**
{
int i;
tm_snmp_log_msg0("tfGenerateKu returned %d\n", result);
for(i = 0; i < privkeylen; i++)
        {
        tm_snmp_log_msg1("%02x", privkey[i]);
        }
tm_snmp_log_msg0("\n");
}

tm_snmp_log_msg1("private: calling generate_kul with kulen = %d\n",
kulen);
**/

    result =
        generate_kul (
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
            snmpInitSecurity.snmpEngine.sedId, englen, privkey,
            privkeylen, kul, &kulen);
/**
tm_snmp_log_msg2("result = %d, kulen = %d\n", result,
kulen);
**/
    tm_snmp_bcpy (
        (char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitSecurity.snmpPrivateKeyedHash,
        (char *) kul, (int) kulen);
/**
{
int i;
tm_snmp_log_msg0("private keyed hash = \n");
for(i = 0; i < kulen; i++)
        {
        tm_snmp_log_msg1("%02x", kul[i]);
        }
tm_snmp_log_msg0("\n");
}
{
int properLength = HMACMD5_PROPER_LENGTH;
tm_snmp_log_msg1("HMACMD5_PROPER_LENGTH = %d\n", properLength );
properLength = DES_PROPER_LENGTH;
tm_snmp_log_msg1("DES_PROPER_LENGTH = %d\n", properLength );
}
**/
tm_snmp_free(privkey);
tm_snmp_free(kul);
}

/************************************************************
*
* FUNCTION: tfGetKeyedHash
*
* PURPOSE
*  Generate MD5 and SHA1 hash strings
*
* PARAMETERS:
*  None
*
* RETURNS
*  None
*
*************************************************************/

static void
tfGetKeyedHash ()
{
/***
    unsigned char authkey[100], kul[100];
***/
    unsigned char *authkey, *kul;
    unsigned int authkeylen;
    int kulen_md5 = TM_SNMP_HMACMD5_PROPER_LEN;
    int result;

    unsigned int englen = TM_SNMP_ENGINEID_LEN;
    authkey= (unsigned char *)tm_snmp_malloc(100 * sizeof(char));
    if(!authkey)
    {
        tm_snmp_log_msg0("Cannot allocate authkey");
        return;
    }
    kul = (unsigned char *)tm_snmp_malloc(100 * sizeof(char));
    if(!kul )
    {
        tm_snmp_log_msg0("Cannot allocate kul ");
        tm_snmp_free(authkey);
        return;
    }

/**
tm_snmp_log_msg1("Starting tfGenerateKu, time = %d\n",
	        (unsigned long *)tfSysGroupInfoGet(UPTIME, &vlength) / 100);
**/

    result = tfGenerateKu (
        (unsigned char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpUserAuthPswd,
        tm_snmp_strlen (
            ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->snmpUserAuthPswd),
        authkey, &authkeylen);
/**
{
int i;
tm_snmp_log_msg1("tfGenerateKu returned %d\n", result);
for(i = 0; i < authkeylen; i++)
        {
        tm_snmp_log_msg1("%02x", authkey[i]);
        }
tm_snmp_log_msg0("\n");
tm_snmp_log_msg0("46d11d79e19df953b50757fd518379c4\n");
}

tm_snmp_log_msg1("auth: calling generate_kul with kulen = %d\n",
kulen_md5);
**/

    result = generate_kul (
        ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitSecurity.snmpEngine.sedId, englen, authkey,
        authkeylen, kul, (unsigned int *) &kulen_md5);
    tm_snmp_bcpy (
        (char *) ((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
        snmpInitSecurity.snmpKeyedHashMd5, (char *) kul,
        (int) kulen_md5);
     /**/
    {
        int i;
        tm_snmp_log_msg0 ("keyed hash MD5 = \n");
        for (i = 0; i < TM_SNMP_HMACMD5_PROPER_LEN; i++)
        {
            tm_snmp_log_msg1 (
                "%02x", (((ttSnmpdPtr) tm_context(tvSnmpdPtr))->
                         snmpInitSecurity.snmpKeyedHashMd5[i]));
        }
        tm_snmp_log_msg0 ("\n");
    }
     /**/
tm_snmp_free(authkey);
tm_snmp_free(kul);
}


/*********************************************/
/*
 ** tfSnmpGetRandom
 *
 *  PARAMETERS:         None.
 *
 *  DESCRIPTION:        Generates a random number.
 *
 *  RETURNS:    A random number.
 *
 */

static unsigned long
tfSnmpGetRandom ()
{
    static unsigned long next = 1;

    next = next * 1103515245L + 12345;
    return (next / 65536L) % (((unsigned long) 32767) + 1);
}

/*********************************************/

#define USM_LENGTH_EXPANDED_PASSPHRASE	1048576L        /*1024*1024 */
#define USM_LENGTH_KU_HASHBLOCK		64
#define USM_LENGTH_KU_CHUNK		USM_LENGTH_KU_HASHBLOCK * 8
#define KU_ITERATIONS USM_LENGTH_EXPANDED_PASSPHRASE / USM_LENGTH_KU_HASHBLOCK
#define SNMPERR_USM_ENCRYPTIONERROR  	-45
/********************
#define USM_LENGTH_OID_TRANSFORM	10
#define USM_LENGTH_P_MIN		8
*********************/
#ifdef WORDS_BIGENDIAN
#define rex { t = (*X << 16) | (*X >> 16); \
       *X++ = ((t & 0xFF00FF00L) >> 8) | ((t & 0x00FF00FFL) << 8); }

void
MDflip (unsigned long *X)
{
    register unsigned long t;
    rex;
    rex;
    rex;
    rex;
}
#endif /* WORDS_BIGENDIAN         */

int
tfGenerateKu (unsigned char *P, unsigned int pplen, unsigned char *Ku,
              unsigned int *kulen)
{
    int rval = 0;
    int nbytes = 1024*1024;
    unsigned int i, pindex = 0;
    unsigned char *buf, *bufp;
    MDstruct MD;

    buf = (unsigned char *)
        tm_snmp_malloc(USM_LENGTH_KU_HASHBLOCK * 2 * sizeof(char));
    if(!buf)
        return SNMPERR_USM_ENCRYPTIONERROR;

    MDbegin (&MD);
    while(nbytes > 0)
    {
	  bufp = buf;
	  for(i = 0; i < USM_LENGTH_KU_HASHBLOCK; i++)
	      *bufp++ = P[pindex++ % pplen];
	  if(MDupdate(&MD, buf, USM_LENGTH_KU_HASHBLOCK * 8))
	  {
		rval = SNMPERR_USM_ENCRYPTIONERROR;
		goto md5_fin;
	  }
	  nbytes -= USM_LENGTH_KU_HASHBLOCK;
    }
    if(MDupdate(&MD, buf, 0))
    {
	  rval = SNMPERR_USM_ENCRYPTIONERROR;
	  goto md5_fin;
    }
    *kulen =  TM_SNMP_BYTESIZE (TM_SNMP_TRANS_AUTHLEN_HMACMD5);
    MDget(&MD, Ku, *kulen);
    md5_fin:
    tm_snmp_memset(&MD, 0, sizeof(MD));
    tm_snmp_memset(buf, 0, sizeof(buf));
    tm_snmp_free(buf);
    return rval;
}

#if 0
static int
tfGenerateKu (unsigned char *P, unsigned int pplen, unsigned char *Ku,
              unsigned int *kulen)
{
    unsigned int i;
/**
    unsigned char buf[USM_LENGTH_KU_HASHBLOCK * 2];
**/
    unsigned char *buf;
    MDstruct MD;

    buf = tm_snmp_malloc(USM_LENGTH_KU_HASHBLOCK * 2 * sizeof(char));
    if(!buf)
        return SNMPERR_USM_ENCRYPTIONERROR;

    for (i = 0; i < USM_LENGTH_KU_HASHBLOCK / pplen + 1; i++)
        tm_snmp_bcpy ((char *) buf + (int) (pplen * i), (char *) P,
                   (int) pplen < USM_LENGTH_KU_HASHBLOCK ?
                   (int) pplen : USM_LENGTH_KU_HASHBLOCK);

    MDbegin (&MD);

    for (i = 0; i < KU_ITERATIONS; i++)
        if (MDupdate (&MD, buf, USM_LENGTH_KU_CHUNK))
    {
        tm_snmp_free(buf);
        return SNMPERR_USM_ENCRYPTIONERROR;
    }
    if (MDupdate (&MD, buf, 0))
    {
        tm_snmp_free(buf);
        return SNMPERR_USM_ENCRYPTIONERROR;
    }

    *kulen = TM_SNMP_BYTESIZE (TM_SNMP_TRANS_AUTHLEN_HMACMD5);
#ifdef WORDS_BIGENDIAN
    MDflip (&MD.buffer[0]);
#endif /* WORDS_BIGENDIAN */

    tm_snmp_bcpy ((char *) Ku, (char *) &MD, sizeof (MDstruct));

    tm_snmp_free(buf);
    return 0;
}
#endif /* 0 */
/******************************************************/

/**static**/ int
generate_kul (unsigned char *engineID, unsigned int engineID_len,
              unsigned char *Ku, unsigned int ku_len, unsigned char *Kul,
              unsigned int *kul_len)
{
    unsigned int nbytes = 0;
/***
    unsigned char buf[1024];
***/
    unsigned char *buf;
    int rval;

/********************
NW: is it for BOTH priv and auth 'HMACMD5_PROPER_LENGTH'????????
*********************/
    buf = (unsigned char *)tm_snmp_malloc(1024 * sizeof(char));
    if(!buf)
        return 0;

/*****************
if(*kul_len == HMACMD5_PROPER_LENGTH)
******************/
    {
        nbytes = 0;
        tm_snmp_bcpy ((char *) buf, (char *) Ku, TM_SNMP_HMACMD5_PROPER_LEN);
        nbytes += TM_SNMP_HMACMD5_PROPER_LEN;
        tm_snmp_bcpy ((char *) (buf + (int) nbytes), (char *) engineID,
                   (int) engineID_len);
        nbytes += engineID_len;
        tm_snmp_bcpy ((char *) (buf + (int) nbytes), (char *) Ku,
                   TM_SNMP_HMACMD5_PROPER_LEN);
        nbytes += TM_SNMP_HMACMD5_PROPER_LEN;
    }
/*************
if(*kul_len == HMACSHA1_PROPER_LENGTH)
  {
  nbytes = 0;
  snmp_bcpy((char *)buf, (char *)Ku, HMACSHA1_PROPER_LENGTH);
  nbytes += HMACSHA1_PROPER_LENGTH;
  snmp_bcpy((char *)(buf + (int)nbytes), (char *)engineID, (int)engineID_len);
  nbytes += engineID_len;
  snmp_bcpy((char *)(buf + (int)nbytes), (char *)Ku, HMACSHA1_PROPER_LENGTH);
  nbytes += HMACSHA1_PROPER_LENGTH;
  }
**********************/
/**
tm_snmp_log_msg0("before sc_hash\n");
tm_snmp_log_msg3("hashtype_len = %d, nbytes = %d, kul_len = %d\n",
hashtype_len, nbytes,
    (unsigned long *)kul_len);
**/
    rval = sc_hash (buf, nbytes, Kul, kul_len);
/**
{
int i;
tm_snmp_log_msg2("after sc_hash, rval = %d, *kul_len = %d\n",
rval, 
(unsigned long *)kul_len);
for(i=0; i < *kul_len; i++)
tm_snmp_log_msg1("%02x", Kul[i]);
tm_snmp_log_msg0("\n");
}
**/
    tm_snmp_free(buf);
    return rval;
}

/****************************************************/
static int
sc_hash (unsigned char *buf, unsigned int buf_len, unsigned char *MAC,
         unsigned int *MAC_len)
{
    if (*MAC_len == TM_SNMP_HMACMD5_PROPER_LEN)
    {
        tm_snmp_log_msg0 ("sc_hash: doing md5\n");
/****************
  c = snmp_malloc(sizeof(HMAC_CTX));
  if(c == NULL)
    	return (SNMP_ERR_GENERR);
  EVP_DigestInit(&c->md_ctx, (const EVP_MD *) EVP_md5());
  EVP_DigestUpdate(&c->md_ctx, buf, buf_len);
  EVP_DigestFinal(&(c->md_ctx), MAC, MAC_len);
  snmp_free(c);
********************/
        if (MDchecksum
            (buf, (unsigned int) buf_len, MAC, (unsigned int) *MAC_len))
        {
            return 1;
        }
        if (*MAC_len > 16)
            *MAC_len = 16;
    }
    return 0;
}

/* 
** **************************************************************************
** md5.c -- Implementation of MD5 Message Digest Algorithm                 **
** Updated: 2/16/90 by Ronald L. Rivest                                    **
** (C) 1990 RSA Data Security, Inc.                                        **
** **************************************************************************
*/

/* 
** To use MD5:
**   -- Include md5.h in your program
**   -- Declare an MDstruct MD to hold the state of the digest computation.
**   -- Initialize MD using MDbegin(&MD)
**   -- For each full block (64 bytes) X you wish to process, call
**          MDupdate(&MD,X,512)
**      (512 is the number of bits in a full block.)
**   -- For the last block (less than 64 bytes) you wish to process,
**          MDupdate(&MD,X,n)
**      where n is the number of bits in the partial block. A partial
**      block terminates the computation, so every MD computation should
**      terminate by processing a partial block, even if it has n = 0.
**   -- The message digest is available in MD.buffer[0] ... MD.buffer[3].
**      (Least-significant byte of each word should be output first.)
**   -- You can print out the digest using MDprint(&MD)
*/

/* Implementation notes:
** This implementation assumes that ints are 32-bit quantities.
** If the machine stores the least-significant byte of an int in the
** least-addressed byte (eg., VAX and 8086), then LOWBYTEFIRST should be
** set to TRUE.  Otherwise (eg., SUNS), LOWBYTEFIRST should be set to
** FALSE.  Note that on machines with LOWBYTEFIRST FALSE the routine
** MDupdate modifies has a side-effect on its input array (the order of bytes
** in each word are reversed).  If this is undesired a call to MDreverse(X) can
** reverse the bytes of X back into order after each call to MDupdate.
*/

/* code uses WORDS_BIGENDIAN defined by configure now  -- WH 9/27/95 */

/* Compile-time includes 
*/


/* Compile-time declarations of MD5 ``magic constants''.
*/
#define I0  0x67452301L         /* Initial values for MD buffer */
#define I1  0xefcdab89L
#define I2  0x98badcfeL
#define I3  0x10325476L
#define fs1  7                  /* round 1 shift amounts */
#define fs2 12
#define fs3 17
#define fs4 22
#define gs1  5                  /* round 2 shift amounts */
#define gs2  9
#define gs3 14
#define gs4 20
#define hs1  4                  /* round 3 shift amounts */
#define hs2 11
#define hs3 16
#define hs4 23
#define is1  6                  /* round 4 shift amounts */
#define is2 10
#define is3 15
#define is4 21


/* Compile-time macro declarations for MD5.
** Note: The ``rot'' operator uses the variable ``tmp''.
** It assumes tmp is declared as unsigned int, so that the >>
** operator will shift in zeros rather than extending the sign bit.
*/
#define	f(X,Y,Z)             ((X&Y) | ((~X)&Z))
#define	g(X,Y,Z)             ((X&Z) | (Y&(~Z)))
#define h(X,Y,Z)             (X^Y^Z)
#define i_(X,Y,Z)            (Y ^ ((X) | (~Z)))
/*#define rot(X,S)             (tmp=X,(tmp<<S) | (tmp>>(32-S)))*/
#define rot(X,S)             (((X)<<(S)) | ((X)>>(32-(S))))
#define ff(A,B,C,D,i,s,lp)   A = rot((A + f(B,C,D) + X[i] + lp),s) + B
#define gg(A,B,C,D,i,s,lp)   A = rot((A + g(B,C,D) + X[i] + lp),s) + B
#define hh(A,B,C,D,i,s,lp)   A = rot((A + h(B,C,D) + X[i] + lp),s) + B
#define ii(A,B,C,D,i,s,lp)   A = rot((A + i_(B,C,D) + X[i] + lp),s) + B

#define Uns(num) num##UL

/*void MDreverse(unsigned long *);*/
/*static void MDblock (MDptr, unsigned long *);*/

/* MDprint(MDp)
** Print message digest buffer MDp as 32 hexadecimal digits.
** Order is from low-order byte of buffer[0] to high-order byte of buffer[3].
** Each byte is printed with high-order hexadecimal digit first.
** This is a user-callable routine.
*/
static void
MDprint (MDptr MDp)
{
    int i, j, m;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 32; j = j + 8)
        {
            m = (MDp->buffer[i] >> j) & 0xFF;
            tm_snmp_log_msg1 ("%02lx", m);
        }
    tm_snmp_log_msg0 ("\n");
}

/* MDbegin(MDp)
** Initialize message digest buffer MDp. 
** This is a user-callable routine.
*/
static void
MDbegin (MDptr MDp)
{
    int i;
    MDp->buffer[0] = I0;
    MDp->buffer[1] = I1;
    MDp->buffer[2] = I2;
    MDp->buffer[3] = I3;
    for (i = 0; i < 8; i++)
        MDp->count[i] = 0;
    MDp->done = 0;
}

/* MDreverse(X)
** Reverse the byte-ordering of every int in X.
** Assumes X is an array of 16 ints.
** The macro revx reverses the byte-ordering of the next word of X.
*/
#define revx { t = (*X << 16) | (*X >> 16); \
       *X++ = ((t & 0xFF00FF00L) >> 8) | ((t & 0x00FF00FFL) << 8); }

static void
MDreverse (unsigned long *X)
{
    register unsigned long t;
    revx;
    revx;
    revx;
    revx;
    revx;
    revx;
    revx;
    revx;
    revx;
    revx;
    revx;
    revx;
    revx;
    revx;
    revx;
    revx;
}

/* MDblock(MDp,X)
** Update message digest buffer MDp->buffer using 16-word data block X.
** Assumes all 16 words of X are full of data.
** Does not update MDp->count.
** This routine is not user-callable. 
*/
static void
MDblock (MDptr MDp, unsigned long /*int */ *X)
{
    register unsigned long /**tmp,***/ A, B, C, D;      /* hpux sysv sun */
#ifdef WORDS_BIGENDIAN
    MDreverse (X);
#endif /* WORDS_BIGENDIAN */
    A = MDp->buffer[0];
    B = MDp->buffer[1];
    C = MDp->buffer[2];
    D = MDp->buffer[3];

    /* Update the message digest buffer */
    ff (A, B, C, D, 0, fs1, Uns (3614090360));  /* Round 1 */
    ff (D, A, B, C, 1, fs2, Uns (3905402710));
    ff (C, D, A, B, 2, fs3, Uns (606105819));
    ff (B, C, D, A, 3, fs4, Uns (3250441966));
    ff (A, B, C, D, 4, fs1, Uns (4118548399));
    ff (D, A, B, C, 5, fs2, Uns (1200080426));
    ff (C, D, A, B, 6, fs3, Uns (2821735955));
    ff (B, C, D, A, 7, fs4, Uns (4249261313));
    ff (A, B, C, D, 8, fs1, Uns (1770035416));
    ff (D, A, B, C, 9, fs2, Uns (2336552879));
    ff (C, D, A, B, 10, fs3, Uns (4294925233));
    ff (B, C, D, A, 11, fs4, Uns (2304563134));
    ff (A, B, C, D, 12, fs1, Uns (1804603682));
    ff (D, A, B, C, 13, fs2, Uns (4254626195));
    ff (C, D, A, B, 14, fs3, Uns (2792965006));
    ff (B, C, D, A, 15, fs4, Uns (1236535329));
    gg (A, B, C, D, 1, gs1, Uns (4129170786));  /* Round 2 */
    gg (D, A, B, C, 6, gs2, Uns (3225465664));
    gg (C, D, A, B, 11, gs3, Uns (643717713));
    gg (B, C, D, A, 0, gs4, Uns (3921069994));
    gg (A, B, C, D, 5, gs1, Uns (3593408605));
    gg (D, A, B, C, 10, gs2, Uns (38016083));
    gg (C, D, A, B, 15, gs3, Uns (3634488961));
    gg (B, C, D, A, 4, gs4, Uns (3889429448));
    gg (A, B, C, D, 9, gs1, Uns (568446438));
    gg (D, A, B, C, 14, gs2, Uns (3275163606));
    gg (C, D, A, B, 3, gs3, Uns (4107603335));
    gg (B, C, D, A, 8, gs4, Uns (1163531501));
    gg (A, B, C, D, 13, gs1, Uns (2850285829));
    gg (D, A, B, C, 2, gs2, Uns (4243563512));
    gg (C, D, A, B, 7, gs3, Uns (1735328473));
    gg (B, C, D, A, 12, gs4, Uns (2368359562));
    hh (A, B, C, D, 5, hs1, Uns (4294588738));  /* Round 3 */
    hh (D, A, B, C, 8, hs2, Uns (2272392833));
    hh (C, D, A, B, 11, hs3, Uns (1839030562));
    hh (B, C, D, A, 14, hs4, Uns (4259657740));
    hh (A, B, C, D, 1, hs1, Uns (2763975236));
    hh (D, A, B, C, 4, hs2, Uns (1272893353));
    hh (C, D, A, B, 7, hs3, Uns (4139469664));
    hh (B, C, D, A, 10, hs4, Uns (3200236656));
    hh (A, B, C, D, 13, hs1, Uns (681279174));
    hh (D, A, B, C, 0, hs2, Uns (3936430074));
    hh (C, D, A, B, 3, hs3, Uns (3572445317));
    hh (B, C, D, A, 6, hs4, Uns (76029189));
    hh (A, B, C, D, 9, hs1, Uns (3654602809));
    hh (D, A, B, C, 12, hs2, Uns (3873151461));
    hh (C, D, A, B, 15, hs3, Uns (530742520));
    hh (B, C, D, A, 2, hs4, Uns (3299628645));
    ii (A, B, C, D, 0, is1, Uns (4096336452));  /* Round 4 */
    ii (D, A, B, C, 7, is2, Uns (1126891415));
    ii (C, D, A, B, 14, is3, Uns (2878612391));
    ii (B, C, D, A, 5, is4, Uns (4237533241));
    ii (A, B, C, D, 12, is1, Uns (1700485571));
    ii (D, A, B, C, 3, is2, Uns (2399980690));
    ii (C, D, A, B, 10, is3, Uns (4293915773));
    ii (B, C, D, A, 1, is4, Uns (2240044497));
    ii (A, B, C, D, 8, is1, Uns (1873313359));
    ii (D, A, B, C, 15, is2, Uns (4264355552));
    ii (C, D, A, B, 6, is3, Uns (2734768916));
    ii (B, C, D, A, 13, is4, Uns (1309151649));
    ii (A, B, C, D, 4, is1, Uns (4149444226));
    ii (D, A, B, C, 11, is2, Uns (3174756917));
    ii (C, D, A, B, 2, is3, Uns (718787259));
    ii (B, C, D, A, 9, is4, Uns (3951481745));

    MDp->buffer[0] += A;
    MDp->buffer[1] += B;
    MDp->buffer[2] += C;
    MDp->buffer[3] += D;
#ifdef WORDS_BIGENDIAN
    MDreverse (X);
#endif /* WORDS_BIGENDIAN */
}

/* MDupdate(MDp,X,count)
** Input: MDp -- an MDptr
**        X -- a pointer to an array of unsigned characters.
**        count -- the number of bits of X to use.
**                 (if not a multiple of 8, uses high bits of last byte.)
** Update MDp using the number of bits of X given by count.
** This is the basic input routine for an MD5 user.
** The routine completes the MD computation when count < 512, so
** every MD computation should end with one call to MDupdate with a
** count less than 512.  A call with count 0 will be ignored if the
** MD has already been terminated (done != 0), so an extra call with count
** 0 can be given as a ``courtesy close'' to force termination if desired.
** Returns : 0 if processing succeeds or was already done;
**          -1 if processing was already done
**          -2 if count was too large
*/
static int
MDupdate (MDptr MDp, unsigned char *X, unsigned int count)
{
    unsigned int i, tmp, bit, byte, mask;
    unsigned char XX[64];
    unsigned char *p;
    /* return with no error if this is a courtesy close with count
     ** zero and MDp->done is true.
     */
    if (count == 0 && MDp->done)
        return 0;
    /* check to see if MD is already done and report error */
    if (MDp->done)
    {
        return -1;
    }
/*
if(MDp->done)
	{ 
	tm_snmp_log_msg0(stderr,"\nError: MDupdate MD already done.");
	return;
	}
*/
    /* Add count to MDp->count */
    tmp = count;
    p = MDp->count;
    while (tmp)
    {
        tmp += *p;
        *p++ = tmp;
        tmp = tmp >> 8;
    }
    /* Process data */
    if (count == 512)
    {                           /* Full block of data to handle */
        MDblock (MDp, (unsigned long *) X);
    }
    else if (count > 512)
        /* Check for count too large */
        return -2;
/*
{ 
tm_snmp_log_msg1(
stderr,"\nError: MDupdate called with illegal count value %d.",
count);
return;
}
*/
    else      /* partial block -- must be last block so finish up */
    {
        /* Find out how many bytes and residual bits there are */
        int copycount;

        byte = count >> 3;
        bit = count & 7;
        copycount = byte;
        if (bit)
            copycount++;
        /* Copy X into XX since we need to modify it */
        tm_snmp_memset ((char *) XX, 0, sizeof (XX));
        tm_snmp_bcpy ((char *) XX, (char *) X, copycount);

        /* Add padding '1' bit and low-order zeros in last byte */
        mask = (1) << (7 - bit);
        XX[byte] = (XX[byte] | mask) & ~(mask - 1);
        /* If room for bit count, finish up with this block */
        if (byte <= 55)
        {
            for (i = 0; i < 8; i++)
                XX[56 + i] = MDp->count[i];
            MDblock (MDp, (unsigned long *) XX);
        }
        else                    /* need to do two blocks to finish up */
        {
            MDblock (MDp, (unsigned long *) XX);
            for (i = 0; i < 56; i++)
                XX[i] = 0;
            for (i = 0; i < 8; i++)
                XX[56 + i] = MDp->count[i];
            MDblock (MDp, (unsigned long /*int */ *) XX);
        }
        /* Set flag saying we're done with MD computation */
        MDp->done = 1;
    }
    return 0;
}

/* MDchecksum(data, len, MD5): do a checksum on an arbirtrary amount of data */
/*static*/ int
MDchecksum (unsigned char *data, unsigned int len, unsigned char *mac,
            unsigned int maclen)
{
    MDstruct md;
    MDstruct *MD = &md;
    int rc = 0;

    MDbegin (MD);
    while (len >= 64)
    {
        rc = MDupdate (MD, data, 64 * 8);
        if (rc)
            goto check_end;
        data += 64;
        len -= 64;
    }

    rc = MDupdate (MD, data, (unsigned int) (len * 8));
    if (rc)
        goto check_end;

/* copy the checksum to the outgoing data (all of it that is requested). */
    MDget (MD, mac, maclen);

  check_end:
    tm_snmp_memset ((char *) &md, 0, sizeof (md));
    return rc;
}

 /*
    ** tfMDsign
    *
    *  PARAMETERS:
    *
    *  DESCRIPTION:
    *
    *  RETURNS:
    *
  */


/* tfMDsign(data, len, MD5): do a checksum on an arbirtrary amount
   of data, and prepended with a secret in the standard fashion */
int
tfMDsign (unsigned char *data, unsigned int len, unsigned char *mac,
        unsigned int maclen, unsigned char *secret, unsigned int secretlen)
{
#define HASHKEYLEN 64

    MDstruct MD;
    unsigned char K1[HASHKEYLEN];
    unsigned char K2[HASHKEYLEN];
    unsigned char extendedAuthKey[HASHKEYLEN];
    unsigned char buf[HASHKEYLEN];
    unsigned int i;
    unsigned char *cp;
    int rc = 0;

/*
snmp_memset(K1,0,HASHKEYLEN);
snmp_memset(K2,0,HASHKEYLEN);
snmp_memset(buf,0,HASHKEYLEN);
snmp_memset(extendedAuthKey,0,HASHKEYLEN);
*/

    if (secretlen != 16 || secret == NULL || mac == NULL || data == NULL ||
        len <= 0 || maclen <= 0)
    {
        /*    DEBUGPMSGTL(("md5","MD5 signing not properly initialized")); */
        return -1;
    }

    tm_snmp_memset ((char *) extendedAuthKey, 0, HASHKEYLEN);
    tm_snmp_bcpy ((char *) extendedAuthKey, (char *) secret, (int) secretlen);
    for (i = 0; i < HASHKEYLEN; i++)
    {
        K1[i] = extendedAuthKey[i] ^ 0x36;
        K2[i] = extendedAuthKey[i] ^ 0x5c;
    }

    MDbegin (&MD);
    rc = MDupdate (&MD, K1, HASHKEYLEN * 8);
    if (rc)
        goto update_end;

    i = len;
    cp = data;
    while (i >= 64)
    {
        rc = MDupdate (&MD, cp, 64 * 8);
        if (rc)
            goto update_end;
        cp += 64;
        i -= 64;
    }

    rc = MDupdate (&MD, cp, (unsigned int) (i * 8));
    if (rc)
        goto update_end;

    tm_snmp_memset ((char *) buf, 0, HASHKEYLEN);
    MDget (&MD, buf, HASHKEYLEN);

    MDbegin (&MD);
    rc = MDupdate (&MD, K2, HASHKEYLEN * 8);
    if (rc)
        goto update_end;
    rc = MDupdate (&MD, buf, 16 * 8);
    if (rc)
        goto update_end;

/* copy the sign checksum to the outgoing pointer */
    MDget (&MD, mac, maclen);

  update_end:
    tm_snmp_memset ((char *) buf, 0, HASHKEYLEN);
    tm_snmp_memset ((char *) K1, 0, HASHKEYLEN);
    tm_snmp_memset ((char *) K2, 0, HASHKEYLEN);
    tm_snmp_memset ((char *) extendedAuthKey, 0, HASHKEYLEN);
    tm_snmp_memset ((char *) &MD, 0, sizeof (MD));

    return rc;
}

static void
MDget (MDstruct * MD, unsigned char *buf, unsigned int /*size_t */ buflen)
{
    int i, j;

/* copy the checksum to the outgoing data (all of it that is requested). */
    for (i = 0; i < 4 && i * 4 < (int) buflen; i++)
        for (j = 0; j < 4 && i * 4 + j < (int) buflen; j++)
            buf[i * 4 + j] =
                (unsigned char) ((long /*int */ ) MD->buffer[i] >> j *
                                 8) & 0xff;
}

/* 
** End of md5.c
****************************(cut)*****************************************/
#endif /* TM_SNMP_AGENT_V3 */
