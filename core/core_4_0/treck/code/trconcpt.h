/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  Conceptual row tables and struct
 * Filename:     trconcpt.h
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:16  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */

#ifndef _TRCONCPT_H_
#define _TRCONCPT_H_

#ifdef __cplusplus
extern "C" {
#endif

#define TM_SNMP_ROWSTATUS_ACTIVE        1
#define TM_SNMP_ROWSTATUS_NOTINSERVICE  2
#define TM_SNMP_ROWSTATUS_NOTREADY      3
#define TM_SNMP_ROWSTATUS_CREATEANDGO   4
#define TM_SNMP_ROWSTATUS_CREATEANDWAIT 5
#define TM_SNMP_ROWSTATUS_DESTROY       6
/* #define ROWSTATUS_NOTEXISTS      7 */

#define TM_SNMP_CONCEPT_ROOT_LEN        16
#define TM_SNMP_CONCEPT_INDEX_LEN       64
#define TM_SNMP_NUM_CONCEPT_ENTRIES     4
#define TM_SNMP_NUM_COLS_IN_CONCEPT_ENTRY   16

/* #define STORAGETYPE_OTHER    1 */
/* #define STORAGETYPE_VOLATILE 2 */
#define TM_SNMP_STORAGETYPE_NONVOLATILE 3
/* #define STORAGETYPE_PERMANENT    Z */

typedef struct tsSnmpCollectConcept
{
    struct tsSnmpCollectConcept *next;
    oid *sccConceptRoot;
    oid *sccConceptIndex;
    int (*sccCreateMethod) (oid * indx, int index_length, oid status);
    long sccOrder;
    oid sccStatusColInst;
    oid sccExistingStatusColInst;
    int sccConceptRootLen;
    int sccConceptIndexLen;
    int sccColNums[TM_SNMP_NUM_COLS_IN_CONCEPT_ENTRY];
    int sccNoDefvalCols[TM_SNMP_NUM_COLS_IN_CONCEPT_ENTRY];
    unsigned char sccRowExists;
    unsigned char sccPad[3]; /* pad to 32-bit address boundary */
} ttSnmpCollectConcept;

#ifdef __cplusplus
}
#endif

#endif /* #ifndef _TRCONCPT_H_ */
