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
*  Project Name        : Core DROID
*  Task/Module Name    : MDM RMD
*  File Name           : mdm_rmd_testcase.h
*  Author              : Shridevi B
*  Originated          : 19/09/2011
*
*  Description         : function prototype and macros defined
*
*
**************************************************************************/
#ifndef _MDMRMD_TESTCASE_H_
#define _MDMRMD_TESTCASE_H_

#include "testsuite.h"

/* MACRO DECLARATIONS */
/* Test case ID for RMD Test cases. Test case ID starts from 21801 */

/* Base Content Data */
#define MDMRMD_TESTCASE_001   (MDMRMD_TESTCASE_ID_BASE + 1)  /* Testcase-ID 21801 */

/* string property */
#define MDMRMD_TESTCASE_002   (MDMRMD_TESTCASE_ID_BASE + 2)  /* Testcase-ID 21802 */
#define MDMRMD_TESTCASE_003   (MDMRMD_TESTCASE_ID_BASE + 3)  /* Testcase-ID 21803 */
#define MDMRMD_TESTCASE_004   (MDMRMD_TESTCASE_ID_BASE + 4)  /* Testcase-ID 21804 */
#define MDMRMD_TESTCASE_005   (MDMRMD_TESTCASE_ID_BASE + 5)  /* Testcase-ID 21805 */
#define MDMRMD_TESTCASE_006   (MDMRMD_TESTCASE_ID_BASE + 6)  /* Testcase-ID 21806 */
#define MDMRMD_TESTCASE_007   (MDMRMD_TESTCASE_ID_BASE + 7)  /* Testcase-ID 21807 */
#define MDMRMD_TESTCASE_008   (MDMRMD_TESTCASE_ID_BASE + 8)  /* Testcase-ID 21808 */

/* boolean property */
#define MDMRMD_TESTCASE_009   (MDMRMD_TESTCASE_ID_BASE + 9)  /* Testcase-ID 21809 */
#define MDMRMD_TESTCASE_010   (MDMRMD_TESTCASE_ID_BASE + 10) /* Testcase-ID 21810 */
#define MDMRMD_TESTCASE_011   (MDMRMD_TESTCASE_ID_BASE + 11) /* Testcase-ID 21811 */
#define MDMRMD_TESTCASE_012   (MDMRMD_TESTCASE_ID_BASE + 12) /* Testcase-ID 21812 */
#define MDMRMD_TESTCASE_013   (MDMRMD_TESTCASE_ID_BASE + 13) /* Testcase-ID 21813 */
#define MDMRMD_TESTCASE_014   (MDMRMD_TESTCASE_ID_BASE + 14) /* Testcase-ID 21814 */
#define MDMRMD_TESTCASE_015   (MDMRMD_TESTCASE_ID_BASE + 15) /* Testcase-ID 21815 */

/* integer property */
#define MDMRMD_TESTCASE_016   (MDMRMD_TESTCASE_ID_BASE + 16) /* Testcase-ID 21816 */
#define MDMRMD_TESTCASE_017   (MDMRMD_TESTCASE_ID_BASE + 17) /* Testcase-ID 21817 */
#define MDMRMD_TESTCASE_018   (MDMRMD_TESTCASE_ID_BASE + 18) /* Testcase-ID 21818 */

/* 64bit data property */
#define MDMRMD_TESTCASE_019   (MDMRMD_TESTCASE_ID_BASE + 19) /* Testcase-ID 21819 */
#define MDMRMD_TESTCASE_020   (MDMRMD_TESTCASE_ID_BASE + 20) /* Testcase-ID 21820 */

/* list property */
#define MDMRMD_TESTCASE_021   (MDMRMD_TESTCASE_ID_BASE + 21) /* Testcase-ID 21821 */
#define MDMRMD_TESTCASE_022   (MDMRMD_TESTCASE_ID_BASE + 22) /* Testcase-ID 21822 */
#define MDMRMD_TESTCASE_023   (MDMRMD_TESTCASE_ID_BASE + 23) /* Testcase-ID 21823 */
#define MDMRMD_TESTCASE_024   (MDMRMD_TESTCASE_ID_BASE + 24) /* Testcase-ID 21824 */
#define MDMRMD_TESTCASE_025   (MDMRMD_TESTCASE_ID_BASE + 25) /* Testcase-ID 21825 */

/* structure property */
#define MDMRMD_TESTCASE_026   (MDMRMD_TESTCASE_ID_BASE + 26) /* Testcase-ID 21826 */
#define MDMRMD_TESTCASE_027   (MDMRMD_TESTCASE_ID_BASE + 27) /* Testcase-ID 21827 */
#define MDMRMD_TESTCASE_028   (MDMRMD_TESTCASE_ID_BASE + 28) /* Testcase-ID 21828 */
#define MDMRMD_TESTCASE_029   (MDMRMD_TESTCASE_ID_BASE + 29) /* Testcase-ID 21829 */
#define MDMRMD_TESTCASE_030   (MDMRMD_TESTCASE_ID_BASE + 30) /* Testcase-ID 21830 */
#define MDMRMD_TESTCASE_031   (MDMRMD_TESTCASE_ID_BASE + 31) /* Testcase-ID 21831 */

/* base offer, offer fecm and offer drm flags */
#define MDMRMD_TESTCASE_032   (MDMRMD_TESTCASE_ID_BASE + 32) /* Testcase-ID 21832 */

/* content genre details */
#define MDMRMD_TESTCASE_033   (MDMRMD_TESTCASE_ID_BASE + 33) /* Testcase-ID 21833 */

/* content offer */
#define MDMRMD_TESTCASE_034   (MDMRMD_TESTCASE_ID_BASE + 34) /* Testcase-ID 21834 */

/* content uri */
#define MDMRMD_TESTCASE_035   (MDMRMD_TESTCASE_ID_BASE + 35) /* Testcase-ID 21835 */

/* classification heriarchy */
#define MDMRMD_TESTCASE_036   (MDMRMD_TESTCASE_ID_BASE + 36) /* Testcase-ID 21836 */

/* classification id */
#define MDMRMD_TESTCASE_037   (MDMRMD_TESTCASE_ID_BASE + 37) /* Testcase-ID 21837 */

/* classification num of contents */
#define MDMRMD_TESTCASE_038   (MDMRMD_TESTCASE_ID_BASE + 38) /* Testcase-ID 21838 */

/* classification leaf info */
#define MDMRMD_TESTCASE_039   (MDMRMD_TESTCASE_ID_BASE + 39) /* Testcase-ID 21839 */

/* classification detail */
#define MDMRMD_TESTCASE_040   (MDMRMD_TESTCASE_ID_BASE + 40) /* Testcase-ID 21840 */

/* negative testcase */
#define MDMRMD_TESTCASE_041   (MDMRMD_TESTCASE_ID_BASE + 41) /* Testcase-ID 21841 */
#define MDMRMD_TESTCASE_042   (MDMRMD_TESTCASE_ID_BASE + 42) /* Testcase-ID 21842 */
#define MDMRMD_TESTCASE_043   (MDMRMD_TESTCASE_ID_BASE + 43) /* Testcase-ID 21843 */
#define MDMRMD_TESTCASE_044   (MDMRMD_TESTCASE_ID_BASE + 44) /* Testcase-ID 21844 */
#define MDMRMD_TESTCASE_045   (MDMRMD_TESTCASE_ID_BASE + 45) /* Testcase-ID 21845 */
#define MDMRMD_TESTCASE_046   (MDMRMD_TESTCASE_ID_BASE + 46) /* Testcase-ID 21846 */
#define MDMRMD_TESTCASE_047   (MDMRMD_TESTCASE_ID_BASE + 47) /* Testcase-ID 21847 */
#define MDMRMD_TESTCASE_048   (MDMRMD_TESTCASE_ID_BASE + 48) /* Testcase-ID 21848 */
#define MDMRMD_TESTCASE_049   (MDMRMD_TESTCASE_ID_BASE + 49) /* Testcase-ID 21849 */
#define MDMRMD_TESTCASE_050   (MDMRMD_TESTCASE_ID_BASE + 50) /* Testcase-ID 21850 */
#define MDMRMD_TESTCASE_051   (MDMRMD_TESTCASE_ID_BASE + 51) /* Testcase-ID 21851 */
#define MDMRMD_TESTCASE_052   (MDMRMD_TESTCASE_ID_BASE + 52) /* Testcase-ID 21852 */
#define MDMRMD_TESTCASE_053   (MDMRMD_TESTCASE_ID_BASE + 53) /* Testcase-ID 21853 */
#define MDMRMD_TESTCASE_054   (MDMRMD_TESTCASE_ID_BASE + 54) /* Testcase-ID 21854 */
#define MDMRMD_TESTCASE_055   (MDMRMD_TESTCASE_ID_BASE + 55) /* Testcase-ID 21855 */
#define MDMRMD_TESTCASE_056   (MDMRMD_TESTCASE_ID_BASE + 56) /* Testcase-ID 21856 */
#define MDMRMD_TESTCASE_057   (MDMRMD_TESTCASE_ID_BASE + 57) /* Testcase-ID 21857 */
#define MDMRMD_TESTCASE_058   (MDMRMD_TESTCASE_ID_BASE + 58) /* Testcase-ID 21858 */
#define MDMRMD_TESTCASE_059   (MDMRMD_TESTCASE_ID_BASE + 59) /* Testcase-ID 21859 */
#define MDMRMD_TESTCASE_060   (MDMRMD_TESTCASE_ID_BASE + 60) /* Testcase-ID 21860 */
#define MDMRMD_TESTCASE_061   (MDMRMD_TESTCASE_ID_BASE + 61) /* Testcase-ID 21861 */
#define MDMRMD_TESTCASE_062   (MDMRMD_TESTCASE_ID_BASE + 62) /* Testcase-ID 21862 */
#define MDMRMD_TESTCASE_063   (MDMRMD_TESTCASE_ID_BASE + 63) /* Testcase-ID 21863 */
#define MDMRMD_TESTCASE_064   (MDMRMD_TESTCASE_ID_BASE + 64) /* Testcase-ID 21864 */
#define MDMRMD_TESTCASE_065   (MDMRMD_TESTCASE_ID_BASE + 65) /* Testcase-ID 21865 */
#define MDMRMD_TESTCASE_066   (MDMRMD_TESTCASE_ID_BASE + 66) /* Testcase-ID 21866 */
#define MDMRMD_TESTCASE_067   (MDMRMD_TESTCASE_ID_BASE + 67) /* Testcase-ID 21867 */
#define MDMRMD_TESTCASE_068   (MDMRMD_TESTCASE_ID_BASE + 68) /* Testcase-ID 21868 */
#define MDMRMD_TESTCASE_069   (MDMRMD_TESTCASE_ID_BASE + 69) /* Testcase-ID 21869 */
#define MDMRMD_TESTCASE_070   (MDMRMD_TESTCASE_ID_BASE + 70) /* Testcase-ID 21870 */
#define MDMRMD_TESTCASE_071   (MDMRMD_TESTCASE_ID_BASE + 71) /* Testcase-ID 21871 */
#define MDMRMD_TESTCASE_072   (MDMRMD_TESTCASE_ID_BASE + 72) /* Testcase-ID 21872 */
#define MDMRMD_TESTCASE_073   (MDMRMD_TESTCASE_ID_BASE + 73) /* Testcase-ID 21873 */
#define MDMRMD_TESTCASE_074   (MDMRMD_TESTCASE_ID_BASE + 74) /* Testcase-ID 21874 */
#define MDMRMD_TESTCASE_075   (MDMRMD_TESTCASE_ID_BASE + 75) /* Testcase-ID 21875 */
#define MDMRMD_TESTCASE_076   (MDMRMD_TESTCASE_ID_BASE + 76) /* Testcase-ID 21876 */
#define MDMRMD_TESTCASE_077   (MDMRMD_TESTCASE_ID_BASE + 77) /* Testcase-ID 21877 */
#define MDMRMD_TESTCASE_078   (MDMRMD_TESTCASE_ID_BASE + 78) /* Testcase-ID 21878 */






/* retrieve metadata for all property set */
STATUS MDMRMD_001_RetrieveMetaDataForPropsSet(USHORT indx);

/* content instance delivery */
STATUS MDMRMD_031_RetrieveContentInstanceDelivery(USHORT indx);

/* content offer list */
STATUS MDMRMD_032_RetrieveBaseOfferOfferDrmFlagsOfferFecm(USHORT indx);

/* content offer */
STATUS MDMRMD_034_RetrieveContentOfferOfferDrmFlagsOfferFecm(USHORT indx);

/* content uri */
STATUS MDMRMD_035_RetrieveContentURI(USHORT indx);

/* classification heriarchy, classification id, 
classification num_of_contents, classification leaf info */
STATUS MDMRMD_036_RetrieveClassiHeiraIdNumOfContsLeafInfo(USHORT indx);

/* classification detail */
STATUS MDMRMD_040_RetrieveClassificationDetail(USHORT indx);

/* Negative testcases */
STATUS MDMRMD_041_PerformCancelPerformRequest(USHORT indx);
STATUS MDMRMD_042_PerformWthCallbkCancelPerformRequest(USHORT indx);
STATUS MDMRMD_043_PerformCancelTwiceWthoutCallbk(USHORT indx);

#if 0 /* SB: this scenario is covered in test case 36 & 38, going forward will be replaced with new testcase */
STATUS MDMRMD_044_CancelRequestBeforeResponse(USHORT indx);
STATUS MDMRMD_045_CancelRequestAfterResponse(USHORT indx);
#endif

STATUS MDMRMD_046_DestroyRequestWithoutCancel(USHORT indx);
STATUS MDMRMD_047_DestroyRequestBeforePerformingRequest(USHORT indx);
STATUS MDMRMD_048_DestroyRequestBeforeCfgRequest(USHORT indx);

#if 0 /* not a valid scenario after changes in MDM code */
STATUS MDMRMD_049_DestroyRequestAndReuseRequestHandle(USHORT indx);
#endif

STATUS MDMRMD_050_PerformRequestTwice(USHORT indx);

#if 0 /* SB: this test case may create problem so commented, going forward will be replaced with new testcase */
STATUS MDMRMD_051_PerformRequestTwiceWithSinglePend(USHORT indx);
#endif

STATUS MDMRMD_052_RetrieveDataWthStartIndxGrtThnZero(USHORT indx);
STATUS MDMRMD_053_CreateMetadataWithNumOfItemsAsZero(ULONG testcase_id);
STATUS MDMRMD_054_CreateMetadataWithMetadataPropListAsNull(ULONG testcase_id);
STATUS MDMRMD_055_CreateMetadataWithNumOfStringAsOne(ULONG testcase_id);
STATUS MDMRMD_056_CfgRequestWthCfgParamAsNull(ULONG testcase_id);
STATUS MDMRMD_057_CfgRequestWthRespCallbkAsNull(ULONG testcase_id);
STATUS MDMRMD_058_CfgRequestWthInvalidCfgType(ULONG testcase_id);
STATUS MDMRMD_059_CfgRequestWthInvalidRetrievalType(ULONG testcase_id);

#if 0 /* not a valid scenario after changes in MDM code */
STATUS MDMRMD_060_CfgRequestWthInvalidRetrievalSrc(ULONG testcase_id);
#endif

STATUS MDMRMD_061_CfgRequestWthInvalidUserTag(ULONG testcase_id);
STATUS MDMRMD_062_CfgFilterWthNumOfFiltersAsZero(ULONG testcase_id);
STATUS MDMRMD_063_CfgFilterWthFilterParamAsNull(ULONG testcase_id);

#if 0 /* not a valid scenario after changes in MDM code */
STATUS MDMRMD_064_DestroyAndReuseMetadataHandle(ULONG testcase_id);
#endif

#if 0 /* as of now its not feasible */
STATUS MDMRMD_067_RetrieveCatalogueId(USHORT indx);
#endif

STATUS MDMRMD_072_RetrieveOfferPriority(USHORT indx);

STATUS MDMRMD_073_RetrieveBaseOfferWithSortParams(USHORT indx);

#endif /* _MDMRMD_TESTCASE_H_ */
