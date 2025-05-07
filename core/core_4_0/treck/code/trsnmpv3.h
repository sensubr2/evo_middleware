/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  SNMP v3 specific definitions and structs
 * Filename:     trsnmpv3.h
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:24  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 

#ifndef _TRSNMPV3_H_
#define _TRSNMPV3_H_

#ifdef __cplusplus
extern "C" {
#endif

#ifdef TM_SNMP_AGENT_V3
#define TM_SNMP_MSG_USERNAME_LEN        32
#define TM_SNMP_MSG_ENGINEID_LEN_MAX    32
#define TM_SNMP_MSG_ENGINEID_LEN_MIN    5
#define TM_SNMP_MSG_CONTEXTNAME_LEN     255
typedef struct tsSnmpMsgGlobalData
{
    long smgdMsgId;
    long smgdMsgMaxSize;
    long smgdMsgSecurityModel;
    unsigned char smgdMsgFlags;
    char smgdPad[3];
} ttSnmpMsgGlobalData;

typedef struct tsSnmpUsmSecurityParams
{
    unsigned long suspAuthEngineBoots;
    unsigned long suspAuthEngineTime;
    int suspAuthEngineIdLen;
    int suspMsgUserNameLen;
    int suspMsgAuthParsLen;
    int suspMsgPrivParsLen;
    unsigned char suspMsgAuthPars[32];
    unsigned char suspMsgPrivPars[32];
    unsigned char suspAuthEngineId[
        ((TM_SNMP_MSG_ENGINEID_LEN_MAX + 3) / 4) * 4];
    unsigned char suspMsgUserName[((TM_SNMP_MSG_USERNAME_LEN + 3) / 4) * 4];
} ttSnmpUsmSecurityParams;

typedef struct tsSnmpMsgData
{
    int smdContextEngineIdLen;
    int smdContextNameLen;
    unsigned char smdContextName[32];
    unsigned char smdContextEngineId[
        ((TM_SNMP_MSG_ENGINEID_LEN_MAX + 3) / 4) * 4];
} ttSnmpMsgData;

typedef struct tsSnmpV3Packet
{
    struct tsSnmpMsgGlobalData sv3pGlobalData;
    struct tsSnmpUsmSecurityParams sv3pSecurityParams;
    struct tsSnmpMsgData sv3pMsgData;
} ttSnmpV3Packet;

#define TM_SNMP_ENGINEID_LEN    9
typedef struct tsSnmpEngineData
{
    unsigned long sedBoots;
    unsigned long sedTime;
    unsigned long sedMaxMsgSize;
    unsigned char sedId[((TM_SNMP_ENGINEID_LEN + 3) / 4) * 4];
} ttSnmpEngineData;


typedef struct tsSnmpMpdStats
{
unsigned long smsUnkSecModels;
unsigned long smsInvMessages;
unsigned long smsUnkPduHandlers;
}ttSnmpMpdStats;





typedef struct tsSnmpUsmStats
{
    unsigned long susUnsuppSecLevels;
    unsigned long susNotInTimeWin;
    unsigned long susUnknUserNames;
    unsigned long susUnknEngineIds;
    unsigned long susWrongDigests;
    unsigned long susDecryptErrs;
    unsigned long susUserSpinLock;      /* formally doesn't belong here    */
} ttSnmpUsmStats;

typedef struct tsSnmpUsmUserTable
{
    struct tsSnmpUsmUserTable *suutNext;
    oid suutCloneFrom[TM_SNMP_MAX_NAME_LEN];
    oid suutAuthProtocol[TM_SNMP_MAX_NAME_LEN];
    oid suutPrivProtocol[TM_SNMP_MAX_NAME_LEN];
    int suutSecurityNameLen;
    int suutCloneFromLen;
    int suutAuthProtocolLen;
    int suutAuthKeyChangeLen;
    int suutOwnAuthKeyChangeLen;
    int suutPrivProtocolLen;
    int suutPrivKeyChangeLen;
    int suutOwnPrivKeyChangeLen;
    int suutPublicLen;
    int suutStorageType;
    int suutStatus;
    char suutSecurityName[32];
    char suutAuthKeyChange[32];
    char suutOwnAuthKeyChange[32];
    char suutPrivKeyChange[32];
    char suutOwnPrivKeyChange[32];
    char suutUuPublic[32];
    char suutName[32];
    unsigned char suutEngineId[20];
    unsigned char suutEngineIdLen;
    unsigned char suutNameLen;
    char suutPad[2];
} ttSnmpUsmUserTable;
typedef ttSnmpUsmUserTable * ttSnmpUsmUserTablePtr;

typedef struct tsSnmpVacmContextTable
{
    struct tsSnmpVacmContextTable *svctNext;
    int svctNameLen;
    char svctName[32];
} ttSnmpVacmContextTable;
typedef ttSnmpVacmContextTable * ttSnmpVacmContextTablePtr;
#define VACM_CONTEXT_ENTRIES    3

typedef struct tsSnmpVacmSec2GroupTable
{
    struct tsSnmpVacmSec2GroupTable *svgtNext;
    int svgtModel;
    int svgtNameLen;
    int svgtGroupNameLen;
    int svgtStorageType;
    int svgtStatus;
    char svgtName[32];
    char svgtGroupName[32];
} ttSnmpVacmSec2GroupTable;
typedef ttSnmpVacmSec2GroupTable * ttSnmpVacmSec2GroupTablePtr;

typedef struct tsSnmpVacmAccessTable
{
    struct tsSnmpVacmAccessTable *svatNext;
    int svatGroupNameLen;
    int svatPrefixLen;
    int svatModel;
    int svatLevel;
    int svatMatch;
    int svatReadNameLen;
    int svatWriteNameLen;
    int svatNotifyNameLen;
    int svatStorageType;
    int svatStatus;
    char svatGroupName[32];
    char svatPrefix[32];
    char svatReadName[32];
    char svatWriteName[32];
    char svatNotifyName[32];
} ttSnmpVacmAccessTable;
typedef ttSnmpVacmAccessTable * ttSnmpVacmAccessTablePtr;

typedef struct tsSnmpSetSerialNo 
{
    unsigned long snmpSetSerialNo;
} ttSnmpSetSerialNo ;


typedef struct tsSnmpVacmSpinLock
{
    unsigned long svslViewSpinLock;
} ttSnmpVacmSpinLock;
typedef struct tsSnmpVacmViewTreeFamilyTable
{
    struct tsSnmpVacmViewTreeFamilyTable *svvtNext;
    oid svvtSubtree[TM_SNMP_MAX_NAME_LEN];
    long svvtCombination[TM_SNMP_MAX_NAME_LEN];
    int svvtNameLen;
    int svvtSubtreeLen;
    int svvtMaskLen;
    int svvtType;
    int svvtStorageType;
    int svvtStatus;
    char svvtName[32];
    unsigned char svvtMask[16];
} ttSnmpVacmViewTreeFamilyTable;
typedef ttSnmpVacmViewTreeFamilyTable * ttSnmpVacmViewTreeFamilyTablePtr;

#define TM_SNMP_HMACMD5_LEN_MIN     0
#define TM_SNMP_HMACMD5_LEN_MAX     32
#define TM_SNMP_HMACSHA_LEN_MIN     0
#define TM_SNMP_HMACSHA_LEN_MAX     40

#define TM_SNMP_TRANS_AUTHLEN_HMACMD5   128
#define TM_SNMP_BYTESIZE(bitsize)       ((bitsize+7)>>3)
#define TM_SNMP_HMACMD5_PROPER_LEN \
    TM_SNMP_BYTESIZE(TM_SNMP_TRANS_AUTHLEN_HMACMD5)
#define TM_SNMP_HMACMD5_DIGEST_LEN  12

#define TM_SNMP_HMACSHA1_PROPER_LEN 20
#define TM_SNMP_HMACSHA1_DIGEST_LEN 12

#define TM_SNMP_DES_PROPER_LEN      8

#define TM_SNMP_V3_AUTH_FLAG        1
#define TM_SNMP_V3_PRIV_FLAG        2
#define TM_SNMP_V3_REPT_FLAG        4

#define TM_SNMP_MD5_PROTOCOL        1
#define TM_SNMP_SHA1_PROTOCOL       2

#define TM_SNMP_USM_ABSOLUTE(a)     ((a)<0?-(a):(a))
#define TM_SNMP_USM_TIME_WINDOW     150

/* extern unsigned int salt_integer; */

#define TM_SNMP_USM_NOAUTH_PROTOCOL     TM_SNMP_AUTH_PROTOCOLS, 1
#define TM_SNMP_USM_MD5AUTH_PROTOCOL    TM_SNMP_AUTH_PROTOCOLS, 2
#define TM_SNMP_USM_SHAAUTH_PROTOCOL    TM_SNMP_AUTH_PROTOCOLS, 3

#define TM_SNMP_USM_NOPRIV_PROTOCOL     TM_SNMP_PRIV_PROTOCOLS, 1
#define TM_SNMP_USM_DESPRIV_PROTOCOL    TM_SNMP_PRIV_PROTOCOLS, 2

#define TM_SNMP_USM_PROTOCOLS_LEN       10

#define TM_SNMP_UU_ENTRY_USERNAME_FLAG  1
#define TM_SNMP_UU_ENTRY_AUTHPROT_FLAG  2
#define TM_SNMP_UU_ENTRY_PRIVPROT_FLAG  3

#endif  /** SNMP_AGENT_V3   **/

#ifdef __cplusplus
}
#endif

#endif /* #ifndef _TRSNMPV3_H_ */
