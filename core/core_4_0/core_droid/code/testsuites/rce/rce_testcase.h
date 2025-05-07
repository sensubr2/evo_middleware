/*********************************************************************
* Copyright (c) 2010   : NDS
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
**********************************************************************
*
*  Project Name        : DROID
*  Task/Module Name    : PPM-RCE(Personal Planner Manager - RCE feature)
*  File Name           : rce_testcase.h
*  Author              : Akshay R
*  Originated          : 16/12/2014
*
*  Description         : This file contains declerations related to
*                        RCE test cases
*
*********************************************************************/
#ifndef _RCE_TESTCASE_H_
#define _RCE_TESTCASE_H_

#include "testsuite.h"

/* RCE test case id's */
#define RCE_TESTCASE_001    (RCE_TESTCASE_ID_BASE + 1)    /* 29001 */

/* Initialization w.r.t. to RCE test-cases */
STATUS RCE_000_TestInit (void);

/* test case declerations for search operation for rce */ 
STATUS RCE_001_CreateSnapshotAddAndRemoveBookmark_Success (void);

#endif /* _RCE_TESTCASE_H_ */

