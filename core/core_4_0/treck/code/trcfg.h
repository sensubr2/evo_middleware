/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  Agent configuration definitions
 * Filename:     trcfg.h
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:16  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 

#ifndef _TRCFG_H_
#define _TRCFG_H_

#ifdef __cplusplus
extern "C" {
#endif

#define TM_SNMP_TRAP_DEST_ADDR	"192.168.1.2"
#define TM_SNMP_TRAP_DEF_PORT	162
#define TM_SNMP_TRAP_COMMUNITY	"trap comm"

#define TM_SNMP_DEF_PORT        161

#ifdef CORE_CONFIG_SNMP_READ_COMMUNITY_STRING
#define TM_SNMP_READ_COMMUNITY	CORE_CONFIG_SNMP_READ_COMMUNITY_STRING
#else
#define TM_SNMP_READ_COMMUNITY	"public"
#endif

#define TM_SNMP_WRITE_COMMUNITY	"public"

#ifdef TM_SNMP_AGENT_V3
#define TM_SNMP_USER_AUTH_PSWD      "ElmicUSA"
#define TM_SNMP_USER_PRIVACY_PSWD   "TreckInc"
#endif  /** SNMP_AGENT_V3	**/

const char tvSnmpSysDescription[] = "NDS CORE SNMP Agent";
const oid tvSnmpSysObjid[] = { 1, 3, 6, 1, 4, 1, 29999, 1 };
const int tvSnmpSysObjidLen = sizeof (tvSnmpSysObjid) / sizeof (oid);
const char tvSnmpSysContact[] = "NDS Support";
const char tvSnmpSysName[] = "NDS, Ltd..";
const char tvSnmpSysLocation[] = "Chandlers ford, Hampshire, UK";
const unsigned short tvSnmpSysServices = 72;

#ifdef __cplusplus
}
#endif

#endif /* #ifndef _TRCFG_H_ */
