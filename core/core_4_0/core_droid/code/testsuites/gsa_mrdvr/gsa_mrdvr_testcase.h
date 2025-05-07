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
*  Task/Module Name    : GSA MRDVR
*  File Name           : gsa_mrdvr_testcase.h
*  Author              : Sandesh Reddy
*  Originated          : 17/04/2011
*
*  Description         : This file contains declerations related to
*                        GSA MRDVR test cases
*
*********************************************************************/
#ifndef _GSAMRDVR_TESTCASE_H_
#define _GSAMRDVR_TESTCASE_H_

#include "testsuite.h"

/* MRDVR GSA test case id's */
/* SEARCH OPERATION TEST CASES ID's (24301 to 24500)*/ 
#define GSAMRDVR_TESTCASE_001    (GSAMRDVR_TESTCASE_ID_BASE + 1)      /* 24301 */
#define GSAMRDVR_TESTCASE_002    (GSAMRDVR_TESTCASE_ID_BASE + 2)      /* 24302 */
#define GSAMRDVR_TESTCASE_003    (GSAMRDVR_TESTCASE_ID_BASE + 3)      /* 24303 */
#define GSAMRDVR_TESTCASE_004    (GSAMRDVR_TESTCASE_ID_BASE + 4)      /* 24304 */
#define GSAMRDVR_TESTCASE_005    (GSAMRDVR_TESTCASE_ID_BASE + 5)      /* 24305 */
#define GSAMRDVR_TESTCASE_006    (GSAMRDVR_TESTCASE_ID_BASE + 6)      /* 24306 */
#define GSAMRDVR_TESTCASE_007    (GSAMRDVR_TESTCASE_ID_BASE + 7)      /* 24307 */
#define GSAMRDVR_TESTCASE_008    (GSAMRDVR_TESTCASE_ID_BASE + 8)      /* 24308 */
#define GSAMRDVR_TESTCASE_009    (GSAMRDVR_TESTCASE_ID_BASE + 9)      /* 24309 */
#define GSAMRDVR_TESTCASE_010    (GSAMRDVR_TESTCASE_ID_BASE + 10)     /* 24310 */
#define GSAMRDVR_TESTCASE_011    (GSAMRDVR_TESTCASE_ID_BASE + 11)     /* 24311 */
#define GSAMRDVR_TESTCASE_012    (GSAMRDVR_TESTCASE_ID_BASE + 12)     /* 24312 */
#define GSAMRDVR_TESTCASE_013    (GSAMRDVR_TESTCASE_ID_BASE + 13)     /* 24313 */
#define GSAMRDVR_TESTCASE_014    (GSAMRDVR_TESTCASE_ID_BASE + 14)     /* 24314 */
#define GSAMRDVR_TESTCASE_015    (GSAMRDVR_TESTCASE_ID_BASE + 15)     /* 24315 */

#define GSAMRDVR_TESTCASE_016    (GSAMRDVR_TESTCASE_ID_BASE + 16)     /* 24316 */
#define GSAMRDVR_TESTCASE_017    (GSAMRDVR_TESTCASE_ID_BASE + 17)     /* 24317 */
#define GSAMRDVR_TESTCASE_018    (GSAMRDVR_TESTCASE_ID_BASE + 18)     /* 24318 */
#define GSAMRDVR_TESTCASE_019    (GSAMRDVR_TESTCASE_ID_BASE + 19)     /* 24319 */
#define GSAMRDVR_TESTCASE_020    (GSAMRDVR_TESTCASE_ID_BASE + 20)     /* 24320 */
#define GSAMRDVR_TESTCASE_021    (GSAMRDVR_TESTCASE_ID_BASE + 21)     /* 24321 */
#define GSAMRDVR_TESTCASE_022    (GSAMRDVR_TESTCASE_ID_BASE + 22)     /* 24322 */
#define GSAMRDVR_TESTCASE_023    (GSAMRDVR_TESTCASE_ID_BASE + 23)     /* 24323 */
#define GSAMRDVR_TESTCASE_024    (GSAMRDVR_TESTCASE_ID_BASE + 24)     /* 24324 */
#define GSAMRDVR_TESTCASE_025    (GSAMRDVR_TESTCASE_ID_BASE + 25)     /* 24325 */
#define GSAMRDVR_TESTCASE_026    (GSAMRDVR_TESTCASE_ID_BASE + 26)     /* 24326 */
#define GSAMRDVR_TESTCASE_027    (GSAMRDVR_TESTCASE_ID_BASE + 27)     /* 24327 */
#define GSAMRDVR_TESTCASE_028    (GSAMRDVR_TESTCASE_ID_BASE + 28)     /* 24328 */
#define GSAMRDVR_TESTCASE_029    (GSAMRDVR_TESTCASE_ID_BASE + 29)     /* 24329 */
#define GSAMRDVR_TESTCASE_030    (GSAMRDVR_TESTCASE_ID_BASE + 30)     /* 24330 */

#define GSAMRDVR_TESTCASE_031    (GSAMRDVR_TESTCASE_ID_BASE + 31)     /* 24331 */
#define GSAMRDVR_TESTCASE_032    (GSAMRDVR_TESTCASE_ID_BASE + 32)     /* 24332 */
#define GSAMRDVR_TESTCASE_033    (GSAMRDVR_TESTCASE_ID_BASE + 33)     /* 24333 */
#define GSAMRDVR_TESTCASE_034    (GSAMRDVR_TESTCASE_ID_BASE + 34)     /* 24334 */
#define GSAMRDVR_TESTCASE_035    (GSAMRDVR_TESTCASE_ID_BASE + 35)     /* 24335 */
#define GSAMRDVR_TESTCASE_036    (GSAMRDVR_TESTCASE_ID_BASE + 36)     /* 24336 */
#define GSAMRDVR_TESTCASE_037    (GSAMRDVR_TESTCASE_ID_BASE + 37)     /* 24337 */
#define GSAMRDVR_TESTCASE_038    (GSAMRDVR_TESTCASE_ID_BASE + 38)     /* 24338 */
#define GSAMRDVR_TESTCASE_039    (GSAMRDVR_TESTCASE_ID_BASE + 39)     /* 24339 */
#define GSAMRDVR_TESTCASE_040    (GSAMRDVR_TESTCASE_ID_BASE + 40)     /* 24340 */
#define GSAMRDVR_TESTCASE_041    (GSAMRDVR_TESTCASE_ID_BASE + 41)     /* 24341 */
#define GSAMRDVR_TESTCASE_042    (GSAMRDVR_TESTCASE_ID_BASE + 42)     /* 24342 */
#define GSAMRDVR_TESTCASE_043    (GSAMRDVR_TESTCASE_ID_BASE + 43)     /* 24343 */
#define GSAMRDVR_TESTCASE_044    (GSAMRDVR_TESTCASE_ID_BASE + 44)     /* 24344 */
#define GSAMRDVR_TESTCASE_045    (GSAMRDVR_TESTCASE_ID_BASE + 45)     /* 24345 */

#define GSAMRDVR_TESTCASE_046    (GSAMRDVR_TESTCASE_ID_BASE + 46)     /* 24346 */
#define GSAMRDVR_TESTCASE_047    (GSAMRDVR_TESTCASE_ID_BASE + 47)     /* 24347 */
#define GSAMRDVR_TESTCASE_048    (GSAMRDVR_TESTCASE_ID_BASE + 48)     /* 24348 */
#define GSAMRDVR_TESTCASE_049    (GSAMRDVR_TESTCASE_ID_BASE + 49)     /* 24349 */
#define GSAMRDVR_TESTCASE_050    (GSAMRDVR_TESTCASE_ID_BASE + 50)     /* 24350 */
#define GSAMRDVR_TESTCASE_051    (GSAMRDVR_TESTCASE_ID_BASE + 51)     /* 24351 */
#define GSAMRDVR_TESTCASE_052    (GSAMRDVR_TESTCASE_ID_BASE + 52)     /* 24352 */
#define GSAMRDVR_TESTCASE_053    (GSAMRDVR_TESTCASE_ID_BASE + 53)     /* 24353 */
#define GSAMRDVR_TESTCASE_054    (GSAMRDVR_TESTCASE_ID_BASE + 54)     /* 24354 */
#define GSAMRDVR_TESTCASE_055    (GSAMRDVR_TESTCASE_ID_BASE + 55)     /* 24355 */
#define GSAMRDVR_TESTCASE_056    (GSAMRDVR_TESTCASE_ID_BASE + 56)     /* 24356 */
#define GSAMRDVR_TESTCASE_057    (GSAMRDVR_TESTCASE_ID_BASE + 57)     /* 24357 */
#define GSAMRDVR_TESTCASE_058    (GSAMRDVR_TESTCASE_ID_BASE + 58)     /* 24358 */
#define GSAMRDVR_TESTCASE_059    (GSAMRDVR_TESTCASE_ID_BASE + 59)     /* 24359 */
#define GSAMRDVR_TESTCASE_060    (GSAMRDVR_TESTCASE_ID_BASE + 60)     /* 24360 */

#define GSAMRDVR_TESTCASE_061    (GSAMRDVR_TESTCASE_ID_BASE + 61)     /* 24361 */
#define GSAMRDVR_TESTCASE_062    (GSAMRDVR_TESTCASE_ID_BASE + 62)     /* 24362 */
#define GSAMRDVR_TESTCASE_063    (GSAMRDVR_TESTCASE_ID_BASE + 63)     /* 24363 */
#define GSAMRDVR_TESTCASE_064    (GSAMRDVR_TESTCASE_ID_BASE + 64)     /* 24364 */
#define GSAMRDVR_TESTCASE_065    (GSAMRDVR_TESTCASE_ID_BASE + 65)     /* 24365 */
#define GSAMRDVR_TESTCASE_066    (GSAMRDVR_TESTCASE_ID_BASE + 66)     /* 24366 */
#define GSAMRDVR_TESTCASE_067    (GSAMRDVR_TESTCASE_ID_BASE + 67)     /* 24367 */
#define GSAMRDVR_TESTCASE_068    (GSAMRDVR_TESTCASE_ID_BASE + 68)     /* 24368 */
#define GSAMRDVR_TESTCASE_069    (GSAMRDVR_TESTCASE_ID_BASE + 69)     /* 24369 */
#define GSAMRDVR_TESTCASE_070    (GSAMRDVR_TESTCASE_ID_BASE + 70)     /* 24370 */

#define GSAMRDVR_TESTCASE_071    (GSAMRDVR_TESTCASE_ID_BASE + 71)     /* 24371 */
#define GSAMRDVR_TESTCASE_072    (GSAMRDVR_TESTCASE_ID_BASE + 72)     /* 24372 */
#define GSAMRDVR_TESTCASE_073    (GSAMRDVR_TESTCASE_ID_BASE + 73)     /* 24373 */
#define GSAMRDVR_TESTCASE_074    (GSAMRDVR_TESTCASE_ID_BASE + 74)     /* 24374 */
#define GSAMRDVR_TESTCASE_075    (GSAMRDVR_TESTCASE_ID_BASE + 75)     /* 24375 */
#define GSAMRDVR_TESTCASE_076    (GSAMRDVR_TESTCASE_ID_BASE + 76)     /* 24376 */
#define GSAMRDVR_TESTCASE_077    (GSAMRDVR_TESTCASE_ID_BASE + 77)     /* 24377 */
#define GSAMRDVR_TESTCASE_078    (GSAMRDVR_TESTCASE_ID_BASE + 78)     /* 24378 */
#define GSAMRDVR_TESTCASE_079    (GSAMRDVR_TESTCASE_ID_BASE + 79)     /* 24379 */
#define GSAMRDVR_TESTCASE_080    (GSAMRDVR_TESTCASE_ID_BASE + 80)     /* 24380 */

#define GSAMRDVR_TESTCASE_081    (GSAMRDVR_TESTCASE_ID_BASE + 81)     /* 24381 */
#define GSAMRDVR_TESTCASE_082    (GSAMRDVR_TESTCASE_ID_BASE + 82)     /* 24382 */
#define GSAMRDVR_TESTCASE_083    (GSAMRDVR_TESTCASE_ID_BASE + 83)     /* 24383 */
#define GSAMRDVR_TESTCASE_084    (GSAMRDVR_TESTCASE_ID_BASE + 84)     /* 24384 */
#define GSAMRDVR_TESTCASE_085    (GSAMRDVR_TESTCASE_ID_BASE + 85)     /* 24385 */
#define GSAMRDVR_TESTCASE_086    (GSAMRDVR_TESTCASE_ID_BASE + 86)     /* 24386 */
#define GSAMRDVR_TESTCASE_087    (GSAMRDVR_TESTCASE_ID_BASE + 87)     /* 24387 */
#define GSAMRDVR_TESTCASE_088    (GSAMRDVR_TESTCASE_ID_BASE + 88)     /* 24388 */
#define GSAMRDVR_TESTCASE_089    (GSAMRDVR_TESTCASE_ID_BASE + 89)     /* 24389 */
#define GSAMRDVR_TESTCASE_090    (GSAMRDVR_TESTCASE_ID_BASE + 90)     /* 24390 */
#define GSAMRDVR_TESTCASE_091    (GSAMRDVR_TESTCASE_ID_BASE + 91)     /* 24391 */
#define GSAMRDVR_TESTCASE_092    (GSAMRDVR_TESTCASE_ID_BASE + 92)     /* 24392 */
#define GSAMRDVR_TESTCASE_093    (GSAMRDVR_TESTCASE_ID_BASE + 93)     /* 24393 */
#define GSAMRDVR_TESTCASE_094    (GSAMRDVR_TESTCASE_ID_BASE + 94)     /* 24394 */
#define GSAMRDVR_TESTCASE_095    (GSAMRDVR_TESTCASE_ID_BASE + 95)     /* 24395 */
#define GSAMRDVR_TESTCASE_096    (GSAMRDVR_TESTCASE_ID_BASE + 96)     /* 24396 */
#define GSAMRDVR_TESTCASE_097    (GSAMRDVR_TESTCASE_ID_BASE + 97)     /* 24397 */
#define GSAMRDVR_TESTCASE_098    (GSAMRDVR_TESTCASE_ID_BASE + 98)     /* 24398 */
#define GSAMRDVR_TESTCASE_099    (GSAMRDVR_TESTCASE_ID_BASE + 99)     /* 24399 */
#define GSAMRDVR_TESTCASE_100    (GSAMRDVR_TESTCASE_ID_BASE + 100)    /* 24400 */



#define GSAMRDVR_TESTCASE_200    (GSAMRDVR_TESTCASE_ID_BASE + 200)    /* 24500 */


/* FUNCTION DECLARATIONS */
/* gsa mrdvr search start callback */
void Test_GSAMRDVR_SearchStartCallbck(GSA_OPERATION_HANDLE op_handle,
                                GSA_SEARCH_STATUS search_status, 
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx); 

/* gsa mrdvr retrieve results callback */
void Test_GSAMRDVR_SearchRetrieveResultsCallbck(
                                GSA_OPERATION_HANDLE search_handle,
                                GSA_RESULT_SYSTEM_DLIST result_list,
                                GSA_SEARCH_RESULT_RETRIEVAL_STATUS status,
                                uint32_t start_index,
                                uint32_t nb_elem,
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx);

/* gsa mrdvr close callback */
void Test_GSAMRDVR_SearchCloseCallbck(GSA_OPERATION_HANDLE search_handle,
                                GSA_SEARCH_CLOSE_STATUS status,
                                GSA_USER_COOKIE user_ctx);

/* gsa mrdvr series search start callback */
void Test_GSAMRDVR_SeriesSearchStartCallbck(GSA_OPERATION_HANDLE op_handle,
                                GSA_SEARCH_STATUS search_status, 
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx); 


/* gsa mrdvr series retrieve results callback */
void Test_GSAMRDVR_SeriesSearchRetrieveResultsCallbck(
                                GSA_OPERATION_HANDLE search_handle,
                                GSA_RESULT_SYSTEM_DLIST result_list,
                                GSA_SEARCH_RESULT_RETRIEVAL_STATUS status,
                                uint32_t start_index,
                                uint32_t nb_elem,
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx);

/* gsa mrdvr series close callback */
void Test_GSAMRDVR_SeriesSearchCloseCallbck(GSA_OPERATION_HANDLE search_handle,
                                GSA_SEARCH_CLOSE_STATUS status,
                                GSA_USER_COOKIE user_ctx);


/* gsa mrdvr test case declerations for search operation */
STATUS GSAMRDVR_001_SearchWithDiffFilters(uint16_t indx);

/* gsa mrdvr test case declerations for series search operation */
STATUS GSAMRDVR_010_SearchWithSeriesFilters(uint16_t indx);

/* gsa mrdvr test case declerations for same UDN and object handle search
for multiple  testcases */	
STATUS GSAMRDVR_069_SearchWithSameUDN(uint16_t indx);

/* gsa mrdvr test case declerations for retrieval of next page when 
	on last page */
STATUS GSAMRDVR_092_SearchTillLastPgPlusExtraNextPg(uint16_t indx);

/* gsa mrdvr test case declerations for retrieval of prev page when 
	on first page */
STATUS GSAMRDVR_093_SearchWithPrevPageRetrvOnFirstPage(uint16_t indx);

/* gsa mrdvr test case declerations for retrieval till last page and 
	  then coming back to first page */
STATUS GSAMRDVR_094_SearchTillLastPgAndBackToFirstPg(uint16_t indx);

/* gsa mrdvr test case declerations for retrieval count 5 */
STATUS GSAMRDVR_095_SearchWithRetrCnt5(uint16_t indx);

/* gsa mrdvr test case declerations for retrieval count 10*/
STATUS GSAMRDVR_096_SearchWithRetrCnt10(uint16_t indx);

/* gsa mrdvr test case declerations for retrieval count 15 */
STATUS GSAMRDVR_097_SearchWithRetrCnt15(uint16_t indx);

/* gsa mrdvr test case declerations for retrieval till last page and 
	  then coming back to first page in multiple loops*/
STATUS GSAMRDVR_098_SearchWithPageRetrvFwdAndRevMulLoops(uint16_t indx);


#endif /* _GSAMRDVR_TESTCASE_H_ */




