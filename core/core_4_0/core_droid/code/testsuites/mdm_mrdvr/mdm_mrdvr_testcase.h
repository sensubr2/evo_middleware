/****************************Copyright (c) 2011  : NDS********************
*
* P R O P R I E T A R Y    &	C O N F I D E N T I A L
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
*  Project Name 	   : Core-DROID
*  Task/Module Name    : MDM MRDVR testcases
*  File Name		   : mdm_mrdvr_testcase.h
*  Author			   : Shridevi B
*  Originated		   : 16/04/2012
*
*  Description		   : function prototype and macros defined
*
*
**************************************************************************/
#ifndef _MDMMRDVR_TESTCASE_H_
#define _MDMMRDVR_TESTCASE_H_

#include "testsuite.h"

/* MACRO DECLARATIONS */
/* Test case ID for MDM MRDVR Test cases. Test case ID starts from 22901  */

#define MDMMRDVR_TESTCASE_001   (MDMMRDVR_TESTCASE_ID_BASE + 1)  /* Testcase-ID 22901 */
#define MDMMRDVR_TESTCASE_002   (MDMMRDVR_TESTCASE_ID_BASE + 2)  /* Testcase-ID 22902 */
#define MDMMRDVR_TESTCASE_003   (MDMMRDVR_TESTCASE_ID_BASE + 3)  /* Testcase-ID 22903 */
#define MDMMRDVR_TESTCASE_004   (MDMMRDVR_TESTCASE_ID_BASE + 4)  /* Testcase-ID 22904 */
#define MDMMRDVR_TESTCASE_005   (MDMMRDVR_TESTCASE_ID_BASE + 5)  /* Testcase-ID 22905 */
#define MDMMRDVR_TESTCASE_006   (MDMMRDVR_TESTCASE_ID_BASE + 6)  /* Testcase-ID 22906 */
#define MDMMRDVR_TESTCASE_007   (MDMMRDVR_TESTCASE_ID_BASE + 7)  /* Testcase-ID 22907 */
#define MDMMRDVR_TESTCASE_008   (MDMMRDVR_TESTCASE_ID_BASE + 8)  /* Testcase-ID 22908 */
#define MDMMRDVR_TESTCASE_009   (MDMMRDVR_TESTCASE_ID_BASE + 9)  /* Testcase-ID 22909 */
#define MDMMRDVR_TESTCASE_010   (MDMMRDVR_TESTCASE_ID_BASE + 10)  /* Testcase-ID 22910 */
#define MDMMRDVR_TESTCASE_011   (MDMMRDVR_TESTCASE_ID_BASE + 11)  /* Testcase-ID 22911 */
#define MDMMRDVR_TESTCASE_012   (MDMMRDVR_TESTCASE_ID_BASE + 12)  /* Testcase-ID 22912 */
#define MDMMRDVR_TESTCASE_013   (MDMMRDVR_TESTCASE_ID_BASE + 13)  /* Testcase-ID 22913 */
#define MDMMRDVR_TESTCASE_014   (MDMMRDVR_TESTCASE_ID_BASE + 14)  /* Testcase-ID 22914 */
#define MDMMRDVR_TESTCASE_015   (MDMMRDVR_TESTCASE_ID_BASE + 15)  /* Testcase-ID 22915 */
#define MDMMRDVR_TESTCASE_016   (MDMMRDVR_TESTCASE_ID_BASE + 16)  /* Testcase-ID 22916 */
#define MDMMRDVR_TESTCASE_017   (MDMMRDVR_TESTCASE_ID_BASE + 17)  /* Testcase-ID 22917 */
#define MDMMRDVR_TESTCASE_018   (MDMMRDVR_TESTCASE_ID_BASE + 18)  /* Testcase-ID 22918 */
#define MDMMRDVR_TESTCASE_019   (MDMMRDVR_TESTCASE_ID_BASE + 19)  /* Testcase-ID 22919 */
#define MDMMRDVR_TESTCASE_020   (MDMMRDVR_TESTCASE_ID_BASE + 20)  /* Testcase-ID 22920 */
#define MDMMRDVR_TESTCASE_021   (MDMMRDVR_TESTCASE_ID_BASE + 21)  /* Testcase-ID 22921 */
#define MDMMRDVR_TESTCASE_022   (MDMMRDVR_TESTCASE_ID_BASE + 22)  /* Testcase-ID 22922 */
#define MDMMRDVR_TESTCASE_023   (MDMMRDVR_TESTCASE_ID_BASE + 23)  /* Testcase-ID 22923 */
#define MDMMRDVR_TESTCASE_024   (MDMMRDVR_TESTCASE_ID_BASE + 24)  /* Testcase-ID 22924 */
#define MDMMRDVR_TESTCASE_025   (MDMMRDVR_TESTCASE_ID_BASE + 25)  /* Testcase-ID 22925 */
#define MDMMRDVR_TESTCASE_026   (MDMMRDVR_TESTCASE_ID_BASE + 26)  /* Testcase-ID 22926 */
#define MDMMRDVR_TESTCASE_027   (MDMMRDVR_TESTCASE_ID_BASE + 27)  /* Testcase-ID 22927 */
#define MDMMRDVR_TESTCASE_028   (MDMMRDVR_TESTCASE_ID_BASE + 28)  /* Testcase-ID 22928 */
#define MDMMRDVR_TESTCASE_029   (MDMMRDVR_TESTCASE_ID_BASE + 29)  /* Testcase-ID 22929 */
#define MDMMRDVR_TESTCASE_030   (MDMMRDVR_TESTCASE_ID_BASE + 30)  /* Testcase-ID 22930 */
#define MDMMRDVR_TESTCASE_031   (MDMMRDVR_TESTCASE_ID_BASE + 31)  /* Testcase-ID 22931 */
#define MDMMRDVR_TESTCASE_032   (MDMMRDVR_TESTCASE_ID_BASE + 32)  /* Testcase-ID 22932 */
#define MDMMRDVR_TESTCASE_033   (MDMMRDVR_TESTCASE_ID_BASE + 33)  /* Testcase-ID 22933 */
#define MDMMRDVR_TESTCASE_034   (MDMMRDVR_TESTCASE_ID_BASE + 34)  /* Testcase-ID 22934 */
#define MDMMRDVR_TESTCASE_035   (MDMMRDVR_TESTCASE_ID_BASE + 35)  /* Testcase-ID 22935 */
#define MDMMRDVR_TESTCASE_036   (MDMMRDVR_TESTCASE_ID_BASE + 36)  /* Testcase-ID 22936 */
#define MDMMRDVR_TESTCASE_037   (MDMMRDVR_TESTCASE_ID_BASE + 37)  /* Testcase-ID 22937 */
#define MDMMRDVR_TESTCASE_038   (MDMMRDVR_TESTCASE_ID_BASE + 38)  /* Testcase-ID 22938 */
#define MDMMRDVR_TESTCASE_039   (MDMMRDVR_TESTCASE_ID_BASE + 39)  /* Testcase-ID 22939 */
#define MDMMRDVR_TESTCASE_040   (MDMMRDVR_TESTCASE_ID_BASE + 40)  /* Testcase-ID 22940 */
#define MDMMRDVR_TESTCASE_041   (MDMMRDVR_TESTCASE_ID_BASE + 41)  /* Testcase-ID 22941 */
#define MDMMRDVR_TESTCASE_042   (MDMMRDVR_TESTCASE_ID_BASE + 42)  /* Testcase-ID 22942 */
#define MDMMRDVR_TESTCASE_043   (MDMMRDVR_TESTCASE_ID_BASE + 43)  /* Testcase-ID 22943 */
#define MDMMRDVR_TESTCASE_044   (MDMMRDVR_TESTCASE_ID_BASE + 44)  /* Testcase-ID 22944 */
#define MDMMRDVR_TESTCASE_045   (MDMMRDVR_TESTCASE_ID_BASE + 45)  /* Testcase-ID 22945 */
#define MDMMRDVR_TESTCASE_046   (MDMMRDVR_TESTCASE_ID_BASE + 46)  /* Testcase-ID 22946 */
#define MDMMRDVR_TESTCASE_047   (MDMMRDVR_TESTCASE_ID_BASE + 47)  /* Testcase-ID 22947 */
#define MDMMRDVR_TESTCASE_048   (MDMMRDVR_TESTCASE_ID_BASE + 48)  /* Testcase-ID 22948 */
#define MDMMRDVR_TESTCASE_049   (MDMMRDVR_TESTCASE_ID_BASE + 49)  /* Testcase-ID 22949 */
#define MDMMRDVR_TESTCASE_050   (MDMMRDVR_TESTCASE_ID_BASE + 50)  /* Testcase-ID 22950 */

/* testcase declaration */
STATUS MDMMRDVR_001_RetrieveMetaDataForPropSet(USHORT indx);

#endif /* _MDMMRDVR_TESTCASE_H_ */
