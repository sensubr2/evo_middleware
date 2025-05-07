/****************************Copyright (c) 2011  : NDS********************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name        : Core-DROID
*  Task/Module Name    : MDM Channel Logo
*  File Name           : mdm_chlogo_testcase.h
*  Author              : Shridevi B
*  Originated          : 17/1/2012
*
*  Description         : function prototype and macros defined
*
*
**************************************************************************/
#ifndef _MDMCHLOGO_TESTCASE_H_
#define _MDMCHLOGO_TESTCASE_H_

#include "testsuite.h"


/* MACRO DECLARATIONS */
/* MDM Channel Logo Test case ID ranges from 23501 to 23600 */

#define MDMCHLOGO_TESTCASE_001   (MDMCHLOGO_TESTCASE_ID_BASE + 1)  /* 23501 */
#define MDMCHLOGO_TESTCASE_002   (MDMCHLOGO_TESTCASE_ID_BASE + 2)  /* 23502 */
#define MDMCHLOGO_TESTCASE_003   (MDMCHLOGO_TESTCASE_ID_BASE + 3)  /* 23503 */
#define MDMCHLOGO_TESTCASE_004   (MDMCHLOGO_TESTCASE_ID_BASE + 4)  /* 23504 */
#define MDMCHLOGO_TESTCASE_005   (MDMCHLOGO_TESTCASE_ID_BASE + 5)  /* 23505 */
#define MDMCHLOGO_TESTCASE_006   (MDMCHLOGO_TESTCASE_ID_BASE + 6)  /* 23506 */
#define MDMCHLOGO_TESTCASE_007   (MDMCHLOGO_TESTCASE_ID_BASE + 7)  /* 23507 */
#define MDMCHLOGO_TESTCASE_008   (MDMCHLOGO_TESTCASE_ID_BASE + 8)  /* 23508 */
#define MDMCHLOGO_TESTCASE_009   (MDMCHLOGO_TESTCASE_ID_BASE + 9)  /* 23509 */
#define MDMCHLOGO_TESTCASE_010   (MDMCHLOGO_TESTCASE_ID_BASE + 10) /* 23510 */
#define MDMCHLOGO_TESTCASE_011   (MDMCHLOGO_TESTCASE_ID_BASE + 11) /* 23511 */
#define MDMCHLOGO_TESTCASE_012   (MDMCHLOGO_TESTCASE_ID_BASE + 12) /* 23512 */
#define MDMCHLOGO_TESTCASE_013   (MDMCHLOGO_TESTCASE_ID_BASE + 13) /* 23513 */
#define MDMCHLOGO_TESTCASE_014   (MDMCHLOGO_TESTCASE_ID_BASE + 14) /* 23514 */
#define MDMCHLOGO_TESTCASE_015   (MDMCHLOGO_TESTCASE_ID_BASE + 15) /* 23515 */


/* download image */
STATUS MDMCHLOGO_001_GetMetadata(USHORT indx);

/* download image in stand by mode */
STATUS MDMCHLOGO_011_DowlInStandByMode(USHORT indx);

/* configure with invalid region id */
STATUS MDMCHLOGO_012_CfgInvalidRgnId(ULONG testcase_id);

/* configure with invalid localization config type */
STATUS MDMCHLOGO_013_CfgInvalidCfgType(ULONG testcase_id);

/* get image download status */
STATUS MDMCHLOGO_014_GetDownloadStatus(ULONG testcase_id);

/* suspend image downloading by unplugging the ethernet and resume by plugging it back */
STATUS MDMCHLOGO_015_SuspendAndResumeDownloading(ULONG testcase_id);

#endif /* _MDMCHLOGO_TESTCASE_H_ */

