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
*  Task/Module Name    : MHSI testcases
*  File Name           : mhsi_testcase.h
*  Author              : Shridevi
*  Originated          : 4/3/2013
*
*  Description         : function prototype and macros defined
*
*
**************************************************************************/
#ifndef _MHSI_TESTCASE_H_
#define _MHSI_TESTCASE_H_

#include "testsuite.h"

/* MACRO DECLARATIONS */
/* Test case ID for MHSI. Test case ID range 26001-26100 */

#define MHSI_TESTCASE_001   (MHSI_TESTCASE_ID_BASE + 1)  /*26001*/
#define MHSI_TESTCASE_002   (MHSI_TESTCASE_ID_BASE + 2)  /*26002*/
#define MHSI_TESTCASE_003   (MHSI_TESTCASE_ID_BASE + 3)  /*26003*/
#define MHSI_TESTCASE_004   (MHSI_TESTCASE_ID_BASE + 4)  /*26004*/
#define MHSI_TESTCASE_005   (MHSI_TESTCASE_ID_BASE + 5)  /*26005*/
#define MHSI_TESTCASE_006   (MHSI_TESTCASE_ID_BASE + 6)  /*26006*/
#define MHSI_TESTCASE_007   (MHSI_TESTCASE_ID_BASE + 7)  /*26007*/
#define MHSI_TESTCASE_008   (MHSI_TESTCASE_ID_BASE + 8)  /*26008*/
#define MHSI_TESTCASE_009   (MHSI_TESTCASE_ID_BASE + 9)  /*26009*/
#define MHSI_TESTCASE_010   (MHSI_TESTCASE_ID_BASE + 10)  /*26010*/
#define MHSI_TESTCASE_011   (MHSI_TESTCASE_ID_BASE + 11)  /*26011*/
#define MHSI_TESTCASE_012   (MHSI_TESTCASE_ID_BASE + 12)  /*26012*/
#define MHSI_TESTCASE_013   (MHSI_TESTCASE_ID_BASE + 13)  /*26013*/
#define MHSI_TESTCASE_014   (MHSI_TESTCASE_ID_BASE + 14)  /*26014*/
#define MHSI_TESTCASE_015   (MHSI_TESTCASE_ID_BASE + 15)  /*26015*/
#define MHSI_TESTCASE_016   (MHSI_TESTCASE_ID_BASE + 16)  /*26016*/
#define MHSI_TESTCASE_017   (MHSI_TESTCASE_ID_BASE + 17)  /*26017*/
#define MHSI_TESTCASE_018   (MHSI_TESTCASE_ID_BASE + 18)  /*26018*/
#define MHSI_TESTCASE_019   (MHSI_TESTCASE_ID_BASE + 19)  /*26019*/
#define MHSI_TESTCASE_020   (MHSI_TESTCASE_ID_BASE + 20)  /*26020*/
#define MHSI_TESTCASE_021   (MHSI_TESTCASE_ID_BASE + 21)  /*26021*/
#define MHSI_TESTCASE_022   (MHSI_TESTCASE_ID_BASE + 22)  /*26022*/
#define MHSI_TESTCASE_023   (MHSI_TESTCASE_ID_BASE + 23)  /*26023*/
#define MHSI_TESTCASE_024   (MHSI_TESTCASE_ID_BASE + 24)  /*26024*/
#define MHSI_TESTCASE_025   (MHSI_TESTCASE_ID_BASE + 25)  /*26025*/
#define MHSI_TESTCASE_026   (MHSI_TESTCASE_ID_BASE + 26)  /*26026*/
#define MHSI_TESTCASE_027   (MHSI_TESTCASE_ID_BASE + 27)  /*26027*/
#define MHSI_TESTCASE_028   (MHSI_TESTCASE_ID_BASE + 28)  /*26028*/
#define MHSI_TESTCASE_029   (MHSI_TESTCASE_ID_BASE + 29)  /*26029*/
#define MHSI_TESTCASE_030   (MHSI_TESTCASE_ID_BASE + 30)  /*26030*/
#define MHSI_TESTCASE_031   (MHSI_TESTCASE_ID_BASE + 31)  /*26031*/
#define MHSI_TESTCASE_032   (MHSI_TESTCASE_ID_BASE + 32)  /*26032*/
#define MHSI_TESTCASE_033   (MHSI_TESTCASE_ID_BASE + 33)  /*26033*/
#define MHSI_TESTCASE_034   (MHSI_TESTCASE_ID_BASE + 34)  /*26034*/
#define MHSI_TESTCASE_035   (MHSI_TESTCASE_ID_BASE + 35)  /*26035*/
#define MHSI_TESTCASE_036   (MHSI_TESTCASE_ID_BASE + 36)  /*26036*/
#define MHSI_TESTCASE_037   (MHSI_TESTCASE_ID_BASE + 37)  /*26037*/
#define MHSI_TESTCASE_038   (MHSI_TESTCASE_ID_BASE + 38)  /*26038*/
#define MHSI_TESTCASE_039   (MHSI_TESTCASE_ID_BASE + 39)  /*26039*/
#define MHSI_TESTCASE_040   (MHSI_TESTCASE_ID_BASE + 40)  /*26040*/
#define MHSI_TESTCASE_041   (MHSI_TESTCASE_ID_BASE + 41)  /*26041*/
#define MHSI_TESTCASE_042   (MHSI_TESTCASE_ID_BASE + 42)  /*26042*/
#define MHSI_TESTCASE_043   (MHSI_TESTCASE_ID_BASE + 43)  /*26043*/
#define MHSI_TESTCASE_044   (MHSI_TESTCASE_ID_BASE + 44)  /*26044*/
#define MHSI_TESTCASE_045   (MHSI_TESTCASE_ID_BASE + 45)  /*26045*/
#define MHSI_TESTCASE_046   (MHSI_TESTCASE_ID_BASE + 46)  /*26046*/
#define MHSI_TESTCASE_047   (MHSI_TESTCASE_ID_BASE + 47)  /*26047*/
#define MHSI_TESTCASE_048   (MHSI_TESTCASE_ID_BASE + 48)  /*26048*/
#define MHSI_TESTCASE_049   (MHSI_TESTCASE_ID_BASE + 49)  /*26049*/
#define MHSI_TESTCASE_050   (MHSI_TESTCASE_ID_BASE + 50)  /*26050*/
#define MHSI_TESTCASE_051   (MHSI_TESTCASE_ID_BASE + 51)  /*26051*/
#define MHSI_TESTCASE_052   (MHSI_TESTCASE_ID_BASE + 52)  /*26052*/
#define MHSI_TESTCASE_053   (MHSI_TESTCASE_ID_BASE + 53)  /*26053*/
#define MHSI_TESTCASE_054   (MHSI_TESTCASE_ID_BASE + 54)  /*26054*/
#define MHSI_TESTCASE_055   (MHSI_TESTCASE_ID_BASE + 55)  /*26055*/
#define MHSI_TESTCASE_056   (MHSI_TESTCASE_ID_BASE + 56)  /*26056*/
#define MHSI_TESTCASE_057   (MHSI_TESTCASE_ID_BASE + 57)  /*26057*/
#define MHSI_TESTCASE_058   (MHSI_TESTCASE_ID_BASE + 58)  /*26058*/
#define MHSI_TESTCASE_059   (MHSI_TESTCASE_ID_BASE + 59)  /*26059*/
#define MHSI_TESTCASE_060   (MHSI_TESTCASE_ID_BASE + 60)  /*26060*/

/* Retrieve event info */                
STATUS MHSI_001_RetrieveEventInfo(ULONG testcase_id);

/* Retrieve grid window event info */                
STATUS MHSI_008_RetrieveGridEventInfo(USHORT indx);

/* Update */                
STATUS MHSI_021_Update(USHORT indx);

/* Update while on standby */
STATUS MHSI_028_UpdateWhileOnStandBy(USHORT indx);

/* search */
STATUS MHSI_042_Search(USHORT indx);

#endif /* _MHSI_TESTCASE_H_ */

