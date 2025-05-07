/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  Global SNMP v1, v2/v2c, v2/v2c/v3 agent definition
 * Filename:     trv3def.h
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:24  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 

#ifndef _TRV3DEF_H_
#define _TRV3DEF_H_

#ifdef __cplusplus
extern "C" {
#endif

/* NOTE: you must #define the TM_SNMP_VERSION macro in your trsystem.h file */

#if (TM_SNMP_VERSION == 3)
#ifndef TM_SNMP_AGENT_V3
#define TM_SNMP_AGENT_V3
#endif /* ! TM_SNMP_AGENT_V3 */
#endif /* (TM_SNMP_VERSION == 3) */

#if (TM_SNMP_VERSION == 2) || (TM_SNMP_VERSION == 3)
#ifndef TM_SNMP_AGENT_V2C
#define TM_SNMP_AGENT_V2C
#endif /* ! TM_SNMP_AGENT_V2C */
#endif /* (TM_SNMP_VERSION == 2) || (TM_SNMP_VERSION == 3) */

#ifdef __cplusplus
}
#endif

#endif /* #ifndef _TRV3DEF_H_ */
