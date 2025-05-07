/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:
 *  The primary header file that the user needs to include in their
 *  application to be able to use the SNMP Agent.
 *
 * Filename: trapi.h
 * Author: Ed Remmell
 * Date Created: 12/28/01
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:01:16  $
 * Author:
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 * Description:
 *
 */ 

#ifndef _TRAPI_H_
#define _TRAPI_H_

#include "trdefs.h"
#include "trv3def.h"

#include "trasn1.h"
#include "trimpl.h"
#include "trmib.h"
#include "trconsts.h"
#include "trsnmpv3.h"
#include "trregstr.h"

#ifdef __cplusplus
extern "C" {
#endif

/* constant declarations and enumerations */
#define TM_SNMPAPI_NOERROR              0
#define TM_COMMUNITY_NOT_PRINTABLE      -1
#define TM_NOMORE_COMMUNITIES           -2
#define TM_UNKNOWN_COMMUNITY_FLAG       -3
#define TM_COMMUNITY_TOOLONG            -4
#define TM_RECORD_NOTFOUND              -5
#define TM_DEFAULT_NOTDELETED           -6
#define TM_RECORD_LOCKED                -7
#define TM_NOMORE_TRAPENTRIES           -8
#define TM_PORT_TOOLARGE                -9
#define TM_SYSSERVICES_TOOLARGE         -10
#define TM_AGENT_RUNNING                -11
/**#define SYS_ERR_OFFSET                  1000**/

#define TM_SYSDESCR_NOT_PRINTABLE       -1
#define TM_SYSDESCR_TOOLONG             -4
#define TM_SYSOID_TOOLONG               -4

#define TM_ZERO_ENGINEID_LENGTH         -1
#define TM_WRONG_USERNAME_LENGTH        -2
#define TM_USERNAME_NOT_PRINTABLE       -3
#define TM_ZERO_SECURITYNAME_LENGTH     -4
#define TM_SECURITYNAME_NOT_PRINTABLE   -5
#define TM_ZERO_CLONEFROM_LENGTH        -6
#define TM_PUBLIC_NOT_PRINTABLE         -7
#define TM_UNKNOWN_STORAGETYPE          -8
#define TM_WRONG_STATUS                 -9
#define TM_WRONG_PUBLIC_LENGTH          -10

#define TM_WRONG_CONTEXTNAME_LENGTH     -1
#define TM_CONTEXTNAME_NOT_PRINTABLE    -2

#define TM_WRONG_SECURITYMODEL          -1
#define TM_WRONG_SECURITYNAME_LENGTH    -2
#define TM_WRONG_GROUPNAME_LENGTH       -3
#define TM_GROUPNAME_NOT_PRINTABLE      -4

#define TM_WRONG_PREFIX_LENGTH          -1
#define TM_PREFIX_NOT_PRINTABLE         -2
#define TM_WRONG_SECURITYLEVEL          -3
#define TM_WRONG_MATCH                  -4

#define TM_WRONG_VTFNAME_LENGTH         -1
#define TM_VTFNAME_NOT_PRINTABLE        -2
#define TM_WRONG_TYPE                   -3

#define TM_ALLOCATION_ERROR             -1

#define TM_PASSWORD_NOT_PRINTABLE       -1
#define TM_PASSWORD_TOOLONG             -2

#define TM_READ_COMMUNITY_FLAG          1
#define TM_WRITE_COMMUNITY_FLAG         2

/* type definitions */

/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
typedef struct tr_pl_sync_handle
{
    unsigned short status;
}TR_PL_SYNC_RETURN;

/* global function prototypes */
TM_PROTO_EXTERN int tfSnmpdMain (
    int blockingState, unsigned long timerInterval);
TM_PROTO_EXTERN int tfSnmpdStop (void);

TM_PROTO_EXTERN int tfAddCommunity (int, char *);
TM_PROTO_EXTERN int tfModifyCommunity (int, char *, char *);
TM_PROTO_EXTERN int tfDeleteCommunity (int, char *);
TM_PROTO_EXTERN int tfAddTrapEntry (ttSnmpTrapParms *);
TM_PROTO_EXTERN int tfModifyTrapEntry (ttSnmpTrapParms *, ttSnmpTrapParms *);
TM_PROTO_EXTERN int tfDeleteTrapEntry (ttSnmpTrapParms *);
TM_PROTO_EXTERN int tfDisplayTrapEntry (ttSnmpTrapParms *, unsigned int);
TM_PROTO_EXTERN int tfSetSnmpPort (int);
TM_PROTO_EXTERN int tfModifySysDescr (char *);
TM_PROTO_EXTERN int tfModifySysObjId (unsigned long *, int);
TM_PROTO_EXTERN int tfModifySysServices (unsigned short );

#ifdef TM_SNMP_AGENT_V3
TM_PROTO_EXTERN int tfDeleteAccessEntry(ttSnmpVacmAccessTable * );
TM_PROTO_EXTERN int tfDisplayAccessEntry(
    ttSnmpVacmAccessTable * , unsigned int );
TM_PROTO_EXTERN int tfInsertAccessEntry(ttSnmpVacmAccessTable * );
TM_PROTO_EXTERN int tfDeleteContextEntry(ttSnmpVacmContextTable * );
TM_PROTO_EXTERN int tfDisplayContextEntry(
    ttSnmpVacmContextTable * , unsigned int );
TM_PROTO_EXTERN int tfInsertContextEntry(ttSnmpVacmContextTable * );
TM_PROTO_EXTERN int tfDeleteSec2GroupEntry(ttSnmpVacmSec2GroupTable * );
TM_PROTO_EXTERN int tfDisplaySec2GroupEntry(
    ttSnmpVacmSec2GroupTable * , unsigned int );
TM_PROTO_EXTERN int tfInsertSec2GroupEntry(ttSnmpVacmSec2GroupTable * );
TM_PROTO_EXTERN int tfDeleteUsmEntry(ttSnmpUsmUserTable * );
TM_PROTO_EXTERN int tfDisplayUsmEntry(ttSnmpUsmUserTable * , unsigned int );
TM_PROTO_EXTERN int tfInsertUsmEntry(ttSnmpUsmUserTable * );
TM_PROTO_EXTERN int tfDeleteVtfEntry(ttSnmpVacmViewTreeFamilyTable * );
TM_PROTO_EXTERN int tfDisplayVtfEntry(
    ttSnmpVacmViewTreeFamilyTable * , unsigned int );
TM_PROTO_EXTERN int tfInsertVtfEntry(ttSnmpVacmViewTreeFamilyTable * );
TM_PROTO_EXTERN int tfModifyAuthPassword (char * );
TM_PROTO_EXTERN int tfModifyPrivacyPassword (char * );
#endif /* TM_SNMP_AGENT_V3 */

/* global variable extern's */

/* macro definitions */

#ifdef __cplusplus
}
#endif

#endif /* #ifndef _TRAPI_H_ */
