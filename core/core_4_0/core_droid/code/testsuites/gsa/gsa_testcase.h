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
*  Task/Module Name    : GSA(Global Search Aggregator)
*  File Name           : gsa_testcase.h
*  Author              : Basawaraj Beli
*  Originated          : 18/07/2011
*
*  Description         : This file contains declerations related to
*                        GSA test cases
*
*********************************************************************/
#ifndef _GSA_TESTCASE_H_
#define _GSA_TESTCASE_H_

#include "testsuite.h"

/* MACRO DECLERATIONS */
/* params for Evo GET */
/* GET */
#define TEST_GSA_EVO_GET_CATALOUGE_ID           (1)
#define TEST_GSA_EVO_GET_REGION_ID              ("25264")

/* ASTRO */
#define TEST_GSA_ASTRO_CATALOUGE_ID             (24802)
#define TEST_GSA_ASTRO_REGION_ID                ("255")
#define TEST_GSA_ASTRO_CLASSIFICATION_ID        (313)
#define TEST_GSA_ASTRO_CONTENT_GROUP_ID         ("group://15")

/* Astro 5c */
#define TEST_GSA_ASTRO5C_CLASSIFICATION_ID      (65505)
#define TEST_GSA_ASTRO5C_INVALID_CLASSIFICATION_ID (000)
#define TEST_GSA_NUM_OF_SORT_CRITERION          (1)
#define TEST_GSA_NUM_OF_SOURCES_4               (4)
#define TEST_GSA_NUM_OF_SOURCES_1               (1)
#define TEST_GSA_MAX_NUM_OF_RESULTS_REQ         (20)
#define TEST_GSA_PARTIAL_SEARCH_RESULTS         (5)
#define TEST_GSA_DISABLE_STRING_FIELDS          (0)

#define TEST_GSA_CONTENT_ID_1_NOT_EXPIRED       ("programid://53015")
#define TEST_GSA_CONTENT_ID_2_NOT_EXPIRED       ("programid://53016")
#define TEST_GSA_CONTENT_ID_3_EXPIRED           ("programid://53017")
#define TEST_GSA_CONTENT_ID_4_EXPIRED           ("programid://53019")
#define TEST_GSA_CONTENT_ID_3_NOT_EXPIRED       ("programid://53020")
#define TEST_GSA_CONTENT_ID_4_NOT_EXPIRED       ("programid://53022")
#define TEST_GSA_CONTENT_ID_5_NOT_EXPIRED       ("programid://53024")
#define TEST_GSA_CONTENT_ID_6_NOT_EXPIRED       ("programid://53018")
#define TEST_GSA_CONTENT_ID_7_NOT_EXPIRED       ("programid://53021")
#define TEST_GSA_CONTENT_ID_8_NOT_EXPIRED       ("programid://53023")
#define TEST_GSA_CONTENT_ID_9_NOT_EXPIRED       ("programid://53025")
#define TEST_GSA_CONTENT_ID_10_NOT_EXPIRED      ("programid://53026")
#define TEST_GSA_CONTENT_ID_11_NOT_EXPIRED      ("programid://53027")
#define TEST_GSA_CONTENT_ID_12_NOT_EXPIRED      ("programid://53028")
#define TEST_GSA_CONTENT_ID_13_NOT_EXPIRED      ("programid://53029")
#define TEST_GSA_CONTENT_ID_14_NOT_EXPIRED      ("programid://17177")
#define TEST_GSA_CONTENT_ID_15_NOT_EXPIRED      ("programid://17180")
#define TEST_GSA_CONTENT_ID_16_NOT_EXPIRED      ("programid://17183")
#define TEST_GSA_CONTENT_ID_17_NOT_EXPIRED      ("programid://17184")
#define TEST_GSA_CONTENT_ID_18_NOT_EXPIRED      ("programid://17185")
#define TEST_GSA_CONTENT_ID_19_NOT_EXPIRED      ("programid://17190")
#define TEST_GSA_CONTENT_ID_20_NOT_EXPIRED      ("programid://17192")
#define TEST_GSA_CONTENT_ID_21_NOT_EXPIRED      ("programid://17197")
#define TEST_GSA_CONTENT_ID_22_NOT_EXPIRED      ("programid://17207")
#define TEST_GSA_CONTENT_ID_23_NOT_EXPIRED      ("programid://80033")
#define TEST_GSA_CONTENT_ID_24_NOT_EXPIRED      ("programid://80034")
#define TEST_GSA_CONTENT_ID_25_NOT_EXPIRED      ("programid://17156")
#define TEST_GSA_CONTENT_ID_26_NOT_EXPIRED      ("programid://17157")
#define TEST_GSA_CONTENT_ID_27_NOT_EXPIRED      ("programid://17158")
#define TEST_GSA_CONTENT_ID_28_NOT_EXPIRED      ("programid://17163")
#define TEST_GSA_CONTENT_ID_29_NOT_EXPIRED      ("programid://17165")
#define TEST_GSA_CONTENT_ID_30_NOT_EXPIRED      ("programid://17166")
#define TEST_GSA_CONTENT_ID_31_NOT_EXPIRED      ("programid://17167")
#define TEST_GSA_CONTENT_ID_32_NOT_EXPIRED      ("programid://39037")
#define TEST_GSA_CONTENT_ID_33_NOT_EXPIRED      ("programid://38035")
#define TEST_GSA_CONTENT_ID_34_NOT_EXPIRED      ("programid://39038")
#define TEST_GSA_CONTENT_ID_1_PURCHASED         ("programid://59048")
#define TEST_GSA_CONTENT_ID_2_PURCHASED         ("programid://89046")
#define CI_DROID_EXPIRED1			("programid://95015")
#define CI_DROID_EXPIRED2			("programid://95017")
#define CI_DROID_PURCHASED1                     ("programid://96015")
#define CI_DROID_PURCHASED2                     ("programid://96016")


#define TEST_GSA_ASTRO5C_CLIENT_ID                      ("1100000370")


/* params for Evo DBS */
#define TEST_GSA_EVO_DBS_CATALOUGE_ID           (24833)
#define TEST_GSA_EVO_DBS_REGION_ID              ("24833")
#define TEST_GSA_EVO_DBS_CLASSIFICATION_ID      (541)
#define TEST_GSA_EVO_DBS_CLASSIFICATION_ID_1    (631)
#define TEST_GSA_EVO_DBS_CONTENT_GROUP_ID       ("group://50036")
#define TEST_GSA_EVO_DBS_YEAR_OF_RELEASE_MAX    (2012)   
#define TEST_GSA_EVO_DBS_YEAR_OF_RELEASE_MIN    (2000)
#define TEST_GSA_EVO_DBS_OFFER_ID               (111)       /* SR: To update */
#define TEST_GSA_EVO_DBS_BOUQUET_ID             (TEST_GSA_EVO_DBS_CATALOUGE_ID) /* catalogue_id is same as bouquet_id */ 
#define TEST_GSA_EVO_DBS_PROFILE_ID             ("24833")   /* SR: To update */
#define TEST_GSA_EVO_DBS_BROADCASTER_NAME       ("sony")    /* SR: To update */
#define TEST_GSA_EVO_DBS_ENTITLEMENT_INFO       ("movies")  /* SR: To update */
#define TEST_GSA_EVO_DBS_PRODUCTION_LOCATION    ("France")
#define TEST_GSA_EVO_DBS_CLIENT_ID              ("792")     /* SR: subscriber ID of my smartcard */


/* params used in code */
#define TEST_GSA_CATALOUGE_ID                   (TEST_GSA_EVO_DBS_CATALOUGE_ID)
#define TEST_GSA_REGION_ID                      (TEST_GSA_EVO_DBS_REGION_ID)
#define TEST_GSA_CLASSIFICATION_ID              (TEST_GSA_EVO_DBS_CLASSIFICATION_ID)
#define TEST_GSA_CLASSIFICATION_ID_1            (TEST_GSA_EVO_DBS_CLASSIFICATION_ID_1)
#define TEST_GSA_INVALID_CLASSIFICATION_ID      (TEST_GSA_ASTRO5C_INVALID_CLASSIFICATION_ID)
#define TEST_GSA_CONTENT_GROUP_ID               (TEST_GSA_EVO_DBS_CONTENT_GROUP_ID) 
#define TEST_GSA_YEAR_OF_RELEASE_MAX            (TEST_GSA_EVO_DBS_YEAR_OF_RELEASE_MAX)
#define TEST_GSA_YEAR_OF_RELEASE_MIN            (TEST_GSA_EVO_DBS_YEAR_OF_RELEASE_MIN)
#define TEST_GSA_OFFER_ID                       (TEST_GSA_EVO_DBS_OFFER_ID)
#define TEST_GSA_BOUQUET_ID                     (TEST_GSA_EVO_DBS_BOUQUET_ID)
#define TEST_GSA_PROFILE_ID                     (TEST_GSA_EVO_DBS_PROFILE_ID)
#define TEST_GSA_BROADCASTER_NAME               (TEST_GSA_EVO_DBS_BROADCASTER_NAME)
#define TEST_GSA_ENTITLEMENT_INFO               (TEST_GSA_EVO_DBS_ENTITLEMENT_INFO)
#define TEST_GSA_PRODUCTION_LOCATION            (TEST_GSA_EVO_DBS_PRODUCTION_LOCATION)
#define TEST_GSA_CLIENT_ID                      (TEST_GSA_EVO_DBS_CLIENT_ID)

#define TEST_GSA_SYSTEM_LANG_ISO639_ENG         ("eng")
#define TEST_GSA_SYSTEM_LANG_ISO639_FRE         ("fre")
#define TEST_GSA_SYSTEM_LANG_ISO639_FRA         ("fra")
#define TEST_GSA_DUMMY_VALUE                    (0xFF)
#define TEST_GSA_MAX_RESULTS_25                 (25)
#define TEST_GSA_INVALID_RETRIEVE_DIRECTION     (-1)
#define TEST_GSA_PARAMETER_BAG_INVALID_HANDLE   (0)
#define TEST_GSA_OPERATION_INVALID_HANDLE       (-1)
#define TEST_GSA_NO_TIME_OUT_LIMIT_0            (0)         /* no time out limit */ 
#define TEST_GSA_LESS_TIME_OUT                  (1)         /* for minimum time out */
#define TEST_GSA_TIME_OUT_LIMIT                 (1000 * 6)  /* system alarm takes in milisec */ 
#define TEST_GSA_TIME_OUT_LIMIT_FIRST_TC        (1000 * 60)  /* system alarm takes in milisec */ 

#define TEST_GSA_SEM_OS_TIME_OUT_25_SEC         (100 * 25)  /* 25 sec, OSSemPend() will take timeout value in ticks(100 ticks = 1 sec) */
#define TEST_GSA_SEM_OS_TIME_OUT_3_MIN         	(100 * 60 * 3)  /* 180 sec, OSSemPend() will take timeout value in ticks(100 ticks = 1 sec) */
#define TEST_GSA_MJD_01JAN1970                  (40587)     /* Modified Julian Date representation */
#define TEST_GSA_SECONDS_PER_DAY                (60 * 60 * 24)
#define TEST_GSA_STAR_RATING_MIN                (1)
#define TEST_GSA_STAR_RATING_MAX                (5)
#define TEST_GSA_PRICE_MIN                      (0)         /* free assets */
#define TEST_GSA_PRICE_MAX                      (1)         /* paid assets */

#define TEST_GSA_TIME_OUT_LIMIT_FOR_RSLT_CT_GRT_THN_100 (1000 * 30)


#define TEST_GSA_CONVERT_TO_EPOCH(mjd, time) \
            ((time) + ((mjd - TEST_GSA_MJD_01JAN1970) * TEST_GSA_SECONDS_PER_DAY))

/* GSA test case id's */
/* SEARCH OPERATION TEST CASES ID's (23001 to 23200)*/
#define GSA_TESTCASE_001    (GSA_TESTCASE_ID_BASE + 1)      /* 23001 */
#define GSA_TESTCASE_002    (GSA_TESTCASE_ID_BASE + 2)      /* 23002 */
#define GSA_TESTCASE_003    (GSA_TESTCASE_ID_BASE + 3)      /* 23003 */
#define GSA_TESTCASE_004    (GSA_TESTCASE_ID_BASE + 4)      /* 23004 */
#define GSA_TESTCASE_005    (GSA_TESTCASE_ID_BASE + 5)      /* 23005 */
#define GSA_TESTCASE_006    (GSA_TESTCASE_ID_BASE + 6)      /* 23006 */
#define GSA_TESTCASE_007    (GSA_TESTCASE_ID_BASE + 7)      /* 23007 */
#define GSA_TESTCASE_008    (GSA_TESTCASE_ID_BASE + 8)      /* 23008 */
#define GSA_TESTCASE_009    (GSA_TESTCASE_ID_BASE + 9)      /* 23009 */
#define GSA_TESTCASE_010    (GSA_TESTCASE_ID_BASE + 10)     /* 23010 */
#define GSA_TESTCASE_011    (GSA_TESTCASE_ID_BASE + 11)     /* 23011 */
#define GSA_TESTCASE_012    (GSA_TESTCASE_ID_BASE + 12)     /* 23012 */
#define GSA_TESTCASE_013    (GSA_TESTCASE_ID_BASE + 13)     /* 23013 */
#define GSA_TESTCASE_014    (GSA_TESTCASE_ID_BASE + 14)     /* 23014 */
#define GSA_TESTCASE_015    (GSA_TESTCASE_ID_BASE + 15)     /* 23015 */

#define GSA_TESTCASE_016    (GSA_TESTCASE_ID_BASE + 16)     /* 23016 */
#define GSA_TESTCASE_017    (GSA_TESTCASE_ID_BASE + 17)     /* 23017 */
#define GSA_TESTCASE_018    (GSA_TESTCASE_ID_BASE + 18)     /* 23018 */
#define GSA_TESTCASE_019    (GSA_TESTCASE_ID_BASE + 19)     /* 23019 */
#define GSA_TESTCASE_020    (GSA_TESTCASE_ID_BASE + 20)     /* 23020 */
#define GSA_TESTCASE_021    (GSA_TESTCASE_ID_BASE + 21)     /* 23021 */
#define GSA_TESTCASE_022    (GSA_TESTCASE_ID_BASE + 22)     /* 23022 */
#define GSA_TESTCASE_023    (GSA_TESTCASE_ID_BASE + 23)     /* 23023 */
#define GSA_TESTCASE_024    (GSA_TESTCASE_ID_BASE + 24)     /* 23024 */
#define GSA_TESTCASE_025    (GSA_TESTCASE_ID_BASE + 25)     /* 23025 */
#define GSA_TESTCASE_026    (GSA_TESTCASE_ID_BASE + 26)     /* 23026 */
#define GSA_TESTCASE_027    (GSA_TESTCASE_ID_BASE + 27)     /* 23027 */
#define GSA_TESTCASE_028    (GSA_TESTCASE_ID_BASE + 28)     /* 23028 */
#define GSA_TESTCASE_029    (GSA_TESTCASE_ID_BASE + 29)     /* 23029 */
#define GSA_TESTCASE_030    (GSA_TESTCASE_ID_BASE + 30)     /* 23030 */

#define GSA_TESTCASE_031    (GSA_TESTCASE_ID_BASE + 31)     /* 23031 */
#define GSA_TESTCASE_032    (GSA_TESTCASE_ID_BASE + 32)     /* 23032 */
#define GSA_TESTCASE_033    (GSA_TESTCASE_ID_BASE + 33)     /* 23033 */
#define GSA_TESTCASE_034    (GSA_TESTCASE_ID_BASE + 34)     /* 23034 */
#define GSA_TESTCASE_035    (GSA_TESTCASE_ID_BASE + 35)     /* 23035 */
#define GSA_TESTCASE_036    (GSA_TESTCASE_ID_BASE + 36)     /* 23036 */
#define GSA_TESTCASE_037    (GSA_TESTCASE_ID_BASE + 37)     /* 23037 */
#define GSA_TESTCASE_038    (GSA_TESTCASE_ID_BASE + 38)     /* 23038 */
#define GSA_TESTCASE_039    (GSA_TESTCASE_ID_BASE + 39)     /* 23039 */
#define GSA_TESTCASE_040    (GSA_TESTCASE_ID_BASE + 40)     /* 23040 */
#define GSA_TESTCASE_041    (GSA_TESTCASE_ID_BASE + 41)     /* 23041 */
#define GSA_TESTCASE_042    (GSA_TESTCASE_ID_BASE + 42)     /* 23042 */
#define GSA_TESTCASE_043    (GSA_TESTCASE_ID_BASE + 43)     /* 23043 */
#define GSA_TESTCASE_044    (GSA_TESTCASE_ID_BASE + 44)     /* 23044 */
#define GSA_TESTCASE_045    (GSA_TESTCASE_ID_BASE + 45)     /* 23045 */

#define GSA_TESTCASE_046    (GSA_TESTCASE_ID_BASE + 46)     /* 23046 */
#define GSA_TESTCASE_047    (GSA_TESTCASE_ID_BASE + 47)     /* 23047 */

#define GSA_TESTCASE_048    (GSA_TESTCASE_ID_BASE + 48)     /* 23048 */
#define GSA_TESTCASE_049    (GSA_TESTCASE_ID_BASE + 49)     /* 23049 */
#define GSA_TESTCASE_050    (GSA_TESTCASE_ID_BASE + 50)     /* 23050 */
#define GSA_TESTCASE_051    (GSA_TESTCASE_ID_BASE + 51)     /* 23051 */
#define GSA_TESTCASE_052    (GSA_TESTCASE_ID_BASE + 52)     /* 23052 */
#define GSA_TESTCASE_053    (GSA_TESTCASE_ID_BASE + 53)     /* 23053 */
#define GSA_TESTCASE_054    (GSA_TESTCASE_ID_BASE + 54)     /* 23054 */
#define GSA_TESTCASE_055    (GSA_TESTCASE_ID_BASE + 55)     /* 23055 */
#define GSA_TESTCASE_056    (GSA_TESTCASE_ID_BASE + 56)     /* 23056 */
#define GSA_TESTCASE_057    (GSA_TESTCASE_ID_BASE + 57)     /* 23057 */
#define GSA_TESTCASE_058    (GSA_TESTCASE_ID_BASE + 58)     /* 23058 */
#define GSA_TESTCASE_059    (GSA_TESTCASE_ID_BASE + 59)     /* 23059 */
#define GSA_TESTCASE_060    (GSA_TESTCASE_ID_BASE + 60)     /* 23060 */
#define GSA_TESTCASE_061    (GSA_TESTCASE_ID_BASE + 61)     /* 23061 */

#define GSA_TESTCASE_062    (GSA_TESTCASE_ID_BASE + 62)     /* 23062 */
#define GSA_TESTCASE_063    (GSA_TESTCASE_ID_BASE + 63)     /* 23063 */
#define GSA_TESTCASE_064    (GSA_TESTCASE_ID_BASE + 64)     /* 23064 */
#define GSA_TESTCASE_065    (GSA_TESTCASE_ID_BASE + 65)     /* 23065 */
#define GSA_TESTCASE_066    (GSA_TESTCASE_ID_BASE + 66)     /* 23066 */
#define GSA_TESTCASE_067    (GSA_TESTCASE_ID_BASE + 67)     /* 23067 */

#define GSA_TESTCASE_068    (GSA_TESTCASE_ID_BASE + 68)     /* 23068 */
#define GSA_TESTCASE_069    (GSA_TESTCASE_ID_BASE + 69)     /* 23069 */
#define GSA_TESTCASE_070    (GSA_TESTCASE_ID_BASE + 70)     /* 23070 */
#define GSA_TESTCASE_071    (GSA_TESTCASE_ID_BASE + 71)     /* 23071 */
#define GSA_TESTCASE_072    (GSA_TESTCASE_ID_BASE + 72)     /* 23072 */
#define GSA_TESTCASE_073    (GSA_TESTCASE_ID_BASE + 73)     /* 23073 */
#define GSA_TESTCASE_074    (GSA_TESTCASE_ID_BASE + 74)     /* 23074 */
#define GSA_TESTCASE_075    (GSA_TESTCASE_ID_BASE + 75)     /* 23075 */
#define GSA_TESTCASE_076    (GSA_TESTCASE_ID_BASE + 76)     /* 23076 */
#define GSA_TESTCASE_077    (GSA_TESTCASE_ID_BASE + 77)     /* 23077 */
#define GSA_TESTCASE_078    (GSA_TESTCASE_ID_BASE + 78)     /* 23078 */
#define GSA_TESTCASE_079    (GSA_TESTCASE_ID_BASE + 79)     /* 23079 */
#define GSA_TESTCASE_080    (GSA_TESTCASE_ID_BASE + 80)     /* 23080 */
#define GSA_TESTCASE_081    (GSA_TESTCASE_ID_BASE + 81)     /* 23081 */
#define GSA_TESTCASE_082    (GSA_TESTCASE_ID_BASE + 82)     /* 23082 */
#define GSA_TESTCASE_083    (GSA_TESTCASE_ID_BASE + 83)     /* 23083 */
#define GSA_TESTCASE_084    (GSA_TESTCASE_ID_BASE + 84)     /* 23084 */

#define GSA_TESTCASE_085    (GSA_TESTCASE_ID_BASE + 85)     /* 23085 */
#define GSA_TESTCASE_086    (GSA_TESTCASE_ID_BASE + 86)     /* 23086 */
#define GSA_TESTCASE_087    (GSA_TESTCASE_ID_BASE + 87)     /* 23087 */
#define GSA_TESTCASE_088    (GSA_TESTCASE_ID_BASE + 88)     /* 23088 */
#define GSA_TESTCASE_089    (GSA_TESTCASE_ID_BASE + 89)     /* 23089 */
#define GSA_TESTCASE_090    (GSA_TESTCASE_ID_BASE + 90)     /* 23090 */
#define GSA_TESTCASE_091    (GSA_TESTCASE_ID_BASE + 91)     /* 23091 */

#define GSA_TESTCASE_092    (GSA_TESTCASE_ID_BASE + 92)     /* 23092 */
#define GSA_TESTCASE_093    (GSA_TESTCASE_ID_BASE + 93)     /* 23093 */
#define GSA_TESTCASE_094    (GSA_TESTCASE_ID_BASE + 94)     /* 23094 */
#define GSA_TESTCASE_095    (GSA_TESTCASE_ID_BASE + 95)     /* 23095 */
#define GSA_TESTCASE_096    (GSA_TESTCASE_ID_BASE + 96)     /* 23096 */
#define GSA_TESTCASE_097    (GSA_TESTCASE_ID_BASE + 97)     /* 23097 */
#define GSA_TESTCASE_098    (GSA_TESTCASE_ID_BASE + 98)     /* 23098 */
#define GSA_TESTCASE_099    (GSA_TESTCASE_ID_BASE + 99)     /* 23099 */
#define GSA_TESTCASE_100    (GSA_TESTCASE_ID_BASE + 100)    /* 23100 */

#define GSA_TESTCASE_200    (GSA_TESTCASE_ID_BASE + 200)    /* 23200 */


/* SEARCH OPERATION FOR PDL3 SEARCH. CIR NAV, CHAR JUMP, SKIP INDEX and RECOMENDATION 
    TEST CASES ID's (23201 to 23300)*/
#define GSA_TESTCASE_201    (GSA_TESTCASE_ID_BASE + 201)    /* 23201 */
#define GSA_TESTCASE_202    (GSA_TESTCASE_ID_BASE + 202)    /* 23202 */
#define GSA_TESTCASE_203    (GSA_TESTCASE_ID_BASE + 203)    /* 23203 */
#define GSA_TESTCASE_204    (GSA_TESTCASE_ID_BASE + 204)    /* 23204 */
#define GSA_TESTCASE_205    (GSA_TESTCASE_ID_BASE + 205)    /* 23205 */
#define GSA_TESTCASE_206    (GSA_TESTCASE_ID_BASE + 206)    /* 23206 */
#define GSA_TESTCASE_207    (GSA_TESTCASE_ID_BASE + 207)    /* 23207 */
#define GSA_TESTCASE_208    (GSA_TESTCASE_ID_BASE + 208)    /* 23208 */
#define GSA_TESTCASE_209    (GSA_TESTCASE_ID_BASE + 209)    /* 23209 */
#define GSA_TESTCASE_210    (GSA_TESTCASE_ID_BASE + 210)    /* 23210 */
#define GSA_TESTCASE_211    (GSA_TESTCASE_ID_BASE + 211)    /* 23211 */
#define GSA_TESTCASE_212    (GSA_TESTCASE_ID_BASE + 212)    /* 23212 */
#define GSA_TESTCASE_213    (GSA_TESTCASE_ID_BASE + 213)    /* 23213 */
#define GSA_TESTCASE_214    (GSA_TESTCASE_ID_BASE + 214)    /* 23214 */
#define GSA_TESTCASE_215    (GSA_TESTCASE_ID_BASE + 215)    /* 23215 */
#define GSA_TESTCASE_216    (GSA_TESTCASE_ID_BASE + 216)    /* 23216 */
#define GSA_TESTCASE_217    (GSA_TESTCASE_ID_BASE + 217)    /* 23217 */
#define GSA_TESTCASE_218    (GSA_TESTCASE_ID_BASE + 218)    /* 23218 */
#define GSA_TESTCASE_219    (GSA_TESTCASE_ID_BASE + 219)    /* 23219 */
#define GSA_TESTCASE_220    (GSA_TESTCASE_ID_BASE + 220)    /* 23220 */
#define GSA_TESTCASE_221    (GSA_TESTCASE_ID_BASE + 221)    /* 23221 */
#define GSA_TESTCASE_222    (GSA_TESTCASE_ID_BASE + 222)    /* 23222 */
#define GSA_TESTCASE_223    (GSA_TESTCASE_ID_BASE + 223)    /* 23223 */
#define GSA_TESTCASE_224    (GSA_TESTCASE_ID_BASE + 224)    /* 23224 */
#define GSA_TESTCASE_225    (GSA_TESTCASE_ID_BASE + 225)    /* 23225 */
#define GSA_TESTCASE_226    (GSA_TESTCASE_ID_BASE + 226)    /* 23226 */
#define GSA_TESTCASE_227    (GSA_TESTCASE_ID_BASE + 227)    /* 23227 */
#define GSA_TESTCASE_228    (GSA_TESTCASE_ID_BASE + 228)    /* 23228 */
#define GSA_TESTCASE_229    (GSA_TESTCASE_ID_BASE + 229)    /* 23229 */
#define GSA_TESTCASE_230    (GSA_TESTCASE_ID_BASE + 230)    /* 23230 */
#define GSA_TESTCASE_231    (GSA_TESTCASE_ID_BASE + 231)    /* 23231 */
#define GSA_TESTCASE_232    (GSA_TESTCASE_ID_BASE + 232)    /* 23232 */
#define GSA_TESTCASE_233    (GSA_TESTCASE_ID_BASE + 233)    /* 23233 */
#define GSA_TESTCASE_234    (GSA_TESTCASE_ID_BASE + 234)    /* 23234 */
#define GSA_TESTCASE_235    (GSA_TESTCASE_ID_BASE + 235)    /* 23235 */
#define GSA_TESTCASE_236    (GSA_TESTCASE_ID_BASE + 236)    /* 23236 */
#define GSA_TESTCASE_237    (GSA_TESTCASE_ID_BASE + 237)    /* 23237 */
#define GSA_TESTCASE_238    (GSA_TESTCASE_ID_BASE + 238)    /* 23238 */
#define GSA_TESTCASE_239    (GSA_TESTCASE_ID_BASE + 239)    /* 23239 */
#define GSA_TESTCASE_240    (GSA_TESTCASE_ID_BASE + 240)    /* 23240 */
#define GSA_TESTCASE_241    (GSA_TESTCASE_ID_BASE + 241)    /* 23241 */
#define GSA_TESTCASE_242    (GSA_TESTCASE_ID_BASE + 242)    /* 23242 */

#define GSA_TESTCASE_300    (GSA_TESTCASE_ID_BASE + 300)    /* 23300 */

/* AUTOCOMPLETE OPERATION TEST CASES ID's (23301 to 23400)*/
#define GSA_TESTCASE_301    (GSA_TESTCASE_ID_BASE + 301)    /* 23301 */

#define GSA_TESTCASE_302    (GSA_TESTCASE_ID_BASE + 302)    /* 23302 */
#define GSA_TESTCASE_303    (GSA_TESTCASE_ID_BASE + 303)    /* 23303 */
#define GSA_TESTCASE_304    (GSA_TESTCASE_ID_BASE + 304)    /* 23304 */
#define GSA_TESTCASE_305    (GSA_TESTCASE_ID_BASE + 305)    /* 23305 */
#define GSA_TESTCASE_306    (GSA_TESTCASE_ID_BASE + 306)    /* 23306 */
#define GSA_TESTCASE_307    (GSA_TESTCASE_ID_BASE + 307)    /* 23307 */
#define GSA_TESTCASE_308    (GSA_TESTCASE_ID_BASE + 308)    /* 23308 */
#define GSA_TESTCASE_309    (GSA_TESTCASE_ID_BASE + 309)    /* 23309 */
#define GSA_TESTCASE_310    (GSA_TESTCASE_ID_BASE + 310)    /* 23310 */
#define GSA_TESTCASE_311    (GSA_TESTCASE_ID_BASE + 311)    /* 23311 */
#define GSA_TESTCASE_312    (GSA_TESTCASE_ID_BASE + 312)    /* 23312 */
#define GSA_TESTCASE_313    (GSA_TESTCASE_ID_BASE + 313)    /* 23313 */
#define GSA_TESTCASE_314    (GSA_TESTCASE_ID_BASE + 314)    /* 23314 */
#define GSA_TESTCASE_315    (GSA_TESTCASE_ID_BASE + 315)    /* 23315 */
#define GSA_TESTCASE_316    (GSA_TESTCASE_ID_BASE + 316)    /* 23316 */
#define GSA_TESTCASE_317    (GSA_TESTCASE_ID_BASE + 317)    /* 23317 */

#define GSA_TESTCASE_318    (GSA_TESTCASE_ID_BASE + 318)    /* 23318 */
#define GSA_TESTCASE_319    (GSA_TESTCASE_ID_BASE + 319)    /* 23319 */
#define GSA_TESTCASE_320    (GSA_TESTCASE_ID_BASE + 320)    /* 23320 */
#define GSA_TESTCASE_321    (GSA_TESTCASE_ID_BASE + 321)    /* 23321 */
#define GSA_TESTCASE_322    (GSA_TESTCASE_ID_BASE + 322)    /* 23322 */
#define GSA_TESTCASE_323    (GSA_TESTCASE_ID_BASE + 323)    /* 23323 */
#define GSA_TESTCASE_324    (GSA_TESTCASE_ID_BASE + 324)    /* 23324 */
#define GSA_TESTCASE_325    (GSA_TESTCASE_ID_BASE + 325)    /* 23325 */
#define GSA_TESTCASE_326    (GSA_TESTCASE_ID_BASE + 326)    /* 23326 */
#define GSA_TESTCASE_327    (GSA_TESTCASE_ID_BASE + 327)    /* 23327 */
#define GSA_TESTCASE_328    (GSA_TESTCASE_ID_BASE + 328)    /* 23328 */
#define GSA_TESTCASE_329    (GSA_TESTCASE_ID_BASE + 329)    /* 23329 */
#define GSA_TESTCASE_330    (GSA_TESTCASE_ID_BASE + 330)    /* 23330 */
#define GSA_TESTCASE_331    (GSA_TESTCASE_ID_BASE + 331)    /* 23331 */
#define GSA_TESTCASE_332    (GSA_TESTCASE_ID_BASE + 332)    /* 23332 */

#define GSA_TESTCASE_400    (GSA_TESTCASE_ID_BASE + 400)    /* 23400 */

#define GSA_TESTCASE_500    (GSA_TESTCASE_ID_END)    /* 23500 */

/* GSA Astro 5c test case ID range */
#define GSA_TESTCASE_601    (GSA_ASTRO5C_TESTCASE_ID_BASE + 1)    /* 24601 */
#define GSA_TESTCASE_602    (GSA_ASTRO5C_TESTCASE_ID_BASE + 2)    /* 24602 */
#define GSA_TESTCASE_603    (GSA_ASTRO5C_TESTCASE_ID_BASE + 3)    /* 24603 */
#define GSA_TESTCASE_604    (GSA_ASTRO5C_TESTCASE_ID_BASE + 4)    /* 24604 */
#define GSA_TESTCASE_605    (GSA_ASTRO5C_TESTCASE_ID_BASE + 5)    /* 24605 */
#define GSA_TESTCASE_606    (GSA_ASTRO5C_TESTCASE_ID_BASE + 6)    /* 24606 */
#define GSA_TESTCASE_607    (GSA_ASTRO5C_TESTCASE_ID_BASE + 7)    /* 24607 */
#define GSA_TESTCASE_608    (GSA_ASTRO5C_TESTCASE_ID_BASE + 8)    /* 24608 */
#define GSA_TESTCASE_609    (GSA_ASTRO5C_TESTCASE_ID_BASE + 9)    /* 24609 */
#define GSA_TESTCASE_610    (GSA_ASTRO5C_TESTCASE_ID_BASE + 10)    /* 24610 */
#define GSA_TESTCASE_611    (GSA_ASTRO5C_TESTCASE_ID_BASE + 11)    /* 24611 */
#define GSA_TESTCASE_612    (GSA_ASTRO5C_TESTCASE_ID_BASE + 12)    /* 24612 */
#define GSA_TESTCASE_613    (GSA_ASTRO5C_TESTCASE_ID_BASE + 13)    /* 24613 */
#define GSA_TESTCASE_614    (GSA_ASTRO5C_TESTCASE_ID_BASE + 14)    /* 24614 */
#define GSA_TESTCASE_615    (GSA_ASTRO5C_TESTCASE_ID_BASE + 15)    /* 24615 */
#define GSA_TESTCASE_616    (GSA_ASTRO5C_TESTCASE_ID_BASE + 16)    /* 24616 */
#define GSA_TESTCASE_617    (GSA_ASTRO5C_TESTCASE_ID_BASE + 17)    /* 24617 */
#define GSA_TESTCASE_618    (GSA_ASTRO5C_TESTCASE_ID_BASE + 18)    /* 24618 */
#define GSA_TESTCASE_619    (GSA_ASTRO5C_TESTCASE_ID_BASE + 19)    /* 24619 */
#define GSA_TESTCASE_620    (GSA_ASTRO5C_TESTCASE_ID_BASE + 20)    /* 24620 */
#define GSA_TESTCASE_621    (GSA_ASTRO5C_TESTCASE_ID_BASE + 21)    /* 24621 */
#define GSA_TESTCASE_622    (GSA_ASTRO5C_TESTCASE_ID_BASE + 22)    /* 24622 */

/* STRUCTURE & UNION DECLERATIONS */

/* used for user ctx data from test case to GSA api's for validation in callback */
typedef struct test_gsa_user_ctx_data
{
    uint32_t            testcase_id;            /* test case id */
    uint32_t            exptd_status;           /* expected status for GSA api call */
    uint32_t            received_result_count;  /* result count received from get result count GSA api */
    SYSTEMSTRING_Handle sys_str_handle;         /* sys str handle from sys tr create */
    SYSTEMLANG_ISO639   language;               /* Stores a language definition as a 3-character language code */ /* BB: check this language is used ...? */
}TEST_GSA_USER_CTX_DATA;


/* to configure search input params for 5B */
typedef struct test_gsa_search_input_params 
{
    uint32_t    testcase_id;                    /* test case id */
    uint8_t     num_of_params;                  /* number of params set */
    uint8_t *   search_str;                     /* search string */
    GSA_SEARCH_STATUS                   expctd_start_callbk_st;     /* expected search start st in callback func */
    GSA_SEARCH_RESULT_RETRIEVAL_STATUS  expctd_retrieve_callbk_st;  /* expected search retrieve st in callback func */
    GSA_SEARCH_CLOSE_STATUS             expctd_close_callbk_st;     /* expected search close st in callback func */
}TEST_GSA_SEARCH_INPUT_PARAMS;

/* to configure search input params for 5B */
typedef struct test_gsa_search_input_params_for_pdl3 
{
    uint32_t    testcase_id;                    /* test case id */
    uint8_t     num_of_params;                  /* number of params set */
    uint8_t *   search_str;                     /* search string */
    uint8_t *   char_jump_str;                  /* char jump string */
    int32_t     skip_index_value;               /* skip index value */
    GSA_CAROUSEL_MODE carousel_mode;            /* Circular navigation ON or OFF */ 
    GSA_SORT_ORDER sort_order;                  /* sort order */
    GSA_SEARCH_STATUS                   expctd_start_callbk_st;     /* expected search start st in callback func */
    GSA_SEARCH_RESULT_RETRIEVAL_STATUS  expctd_retrieve_callbk_st;  /* expected search retrieve st in callback func */
    GSA_SEARCH_CLOSE_STATUS             expctd_close_callbk_st;     /* expected search close st in callback func */
}TEST_GSA_SEARCH_INPUT_PARAMS_FOR_PDL3;



/* to configure autocomplete input params */
typedef struct test_gsa_autocomp_input_params 
{
    uint32_t    testcase_id;                    /* test case id */
    uint8_t     num_of_params;                  /* number of params set */
    uint8_t *   search_str;                     /* search string */
    GSA_AUTOCOMPLETE_CREATE_STATUS  expctd_create_sess_callbk_st;   /* expected autocomp create st in callback func */
    GSA_AUTOCOMPLETE_START_STATUS   expctd_autocomp_start_callbk_st;/* expected autocomp start st in callback func */
    GSA_AUTOCOMPLETE_DESTROY_STATUS expctd_destroy_sess_callbk_st;  /* expected autocomp destroy st in callback func */
}TEST_GSA_AUTOCOMP_INPUT_PARAMS;


/* gsa search start callback */
void Test_GSA_SearchStartCallbck(GSA_OPERATION_HANDLE op_handle,
                                GSA_SEARCH_STATUS search_status, 
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx);

/* gsa retrieve results callback */
void Test_GSA_SearchRetrieveResultsCallbck(GSA_OPERATION_HANDLE search_handle,
                                GSA_RESULT_SYSTEM_DLIST result_list,
                                GSA_SEARCH_RESULT_RETRIEVAL_STATUS status,
                                uint32_t start_index,
                                uint32_t nb_elem,
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx);

/* gsa close callback */
void Test_GSA_SearchCloseCallbck(GSA_OPERATION_HANDLE search_handle,
                                GSA_SEARCH_CLOSE_STATUS status,
                                GSA_USER_COOKIE user_ctx);

void Test_GSA_SearchStartCallbckForMultiSearch(GSA_OPERATION_HANDLE op_handle,
                                GSA_SEARCH_STATUS search_status, 
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx);

STATUS Test_GSA_SysStrCreate(uint8_t *search_str,
                                SYSTEMSTRING_Handle *sys_str_handle);
STATUS Test_GSA_SystemStrCreate(uint8_t *search_str,
                                SYSTEMSTRING_Handle *sys_str_handle,
                                uint8_t *iso_lang);
STATUS Test_GSA_CreateSysLocatorAndSetProp(
                                SYSTEMLOCATOR_Protocol sys_loc_protocol,
                                SYSTEMLOCATOR_Type sys_loc_type,
                                SYSTEMLOCATOR_Handle *sys_loc_handle,
                                SYSTEMLOCATOR_Propid sys_loc_prop_id,
                                uint8_t *property_value);

STATUS Test_GSA_SetSearchParams(uint16_t indx,
                                ULONG testcase_id, 
                                uint32_t source,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                SYSTEMSTRING_Handle reg_handle);

/* gsa autocomplete create session callback */
void Test_GSA_AutocompCreateSessionCallbck(
                                GSA_OPERATION_HANDLE autocomp_handle,
                                GSA_AUTOCOMPLETE_CREATE_STATUS create_status,
                                GSA_USER_COOKIE user_ctx);

/* gsa autocomplete start callback */
void Test_GSA_AutocompStartCallbck(GSA_OPERATION_HANDLE autocomp_handle,
                                GSA_RESULT_SYSTEM_DLIST result_list,
                                uint32_t num_result_elems,
                                GSA_SYSTEM_STRING next_char_set,
                                uint32_t max_available_results,
                                GSA_AUTOCOMPLETE_START_STATUS autocomp_start_status,
                                GSA_USER_COOKIE user_ctx);

/* gsa autocomplete destroy callback */
void Test_GSA_AutocompDestroySessionCallbck(
                                GSA_OPERATION_HANDLE autocomp_handle,
                                GSA_AUTOCOMPLETE_DESTROY_STATUS destroy_status,
                                GSA_USER_COOKIE user_ctx);
/* gsa stop callback */
void Test_GSA_SearchStopCallbck(GSA_OPERATION_HANDLE search_handle,
                                GSA_SEARCH_STOP_STATUS stop_status,
                                GSA_USER_COOKIE user_ctx);

/* gsa autocomp stop callback */
void Test_GSA_AutoCompStopCallbck(GSA_OPERATION_HANDLE autocomp_handle,
                                GSA_AUTOCOMPLETE_STOP_STATUS stop_status,
                                GSA_USER_COOKIE user_ctx);

/* test case declerations for search operation for Astro 5b */ 
STATUS GSA_001_SearchWithDiffSearchStr(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_046_SearchForKeywdAndCreditFields(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_048_SearchWithOutSettingParamBag(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_049_MultipleSearchOperation(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_050_SearchWithLessTimeOutAndZeroResltCt(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_052_SearchWithZeroRetrieveRslt(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_053_SearchForGenreSubGenre(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_054_SearchForRetrvResltLesserThnResltCount(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_055_SearchForMaxAndMinParentalRatingField(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_057_SearchForNegMaxParentalRating(uint16_t indx,ULONG testcase_id,uint32_t source);
STATUS GSA_058_SearchForNegMinParentalRating(uint16_t indx,ULONG testcase_id,uint32_t source);
STATUS GSA_059_SearchForAllStrField(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_060_SearchTillLastPgExtraNextPgAndBckToLastPg(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_061_SearchTillLastPgThnPrevPgTillFirstPgAndExtraPrevPg(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_062_StopSearchAfterStartSearchStatusComplete(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_063_StopSearchWhenStartSearchInprogress(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_065_SearchWithClassficationID(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_066_SearchWithMaxMinYearofRelease(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_067_SearchCatupPDLAssets(uint16_t indx, ULONG testcase_id, uint32_t source);

STATUS GSA_068_SearchForStarRatingPriceFilters(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_072_SearchForBroadcasterNameFilter(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_073_SearchForProdLocFilter(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_074_SearchForClientIdOfferIdFilters(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_075_SearchWithDiffFilters(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_085_SearchPrevPgBeingOnFirstPg(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_086_SearchFrmFristPgToLastPgAndFrmLastPgToFirstPg(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_087_SearchForRsltCtMorThn100(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_088_SearchGroupContentList(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_089_SearchInEventTitleForLangFrench(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_090_SearchInEventTitleForLangFrance(uint16_t indx, ULONG testcase_id, uint32_t source);

/* search api test cases for Astro 5b API scenarios */
STATUS GSA_091_SearchStopWithCallbkFuncAsNull(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_092_SearchStartWithSearchHandleAsNull(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_093_SearchStartWithCallbkFuncAsNull(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_094_SearchWithInvalidRetrieveDirection(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_095_SearchRetrieveRsltWithCallbkFuncAsNull(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_096_SearchCloseWithCallbkFuncAsNull(uint16_t indx, ULONG testcase_id, uint32_t source);


/* search testcases for circular navigation, char jump, and skip index. PDL3 search*/
STATUS GSA_201_SearchCircularNavigFwdDirect(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_205_SearchCircularNavigRevrDirect(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_209_SearchCircularNavigFwdTillEndAndRevr(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_213_SearchCircularNavigRevrTillEndAndFwd(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_217_SearchCharJumpWthAndWthoutSkipIndx(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_242_SearchWithTypeRecomendations(uint16_t indx, ULONG testcase_id, uint32_t source);

/* test case declerations for auto-complete operation for Astro 5b*/
STATUS GSA_301_AutoCompOperWithDiffStr(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_319_AutoCompWthLessTimeOutLimit(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_320_AutoCompWthOutParamBagSet(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_321_AutoCompStartWithCallbckFuncAsNull(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_322_AutoCompDestroyBeforeStartCallbckNotify(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_323_AutoCompStartCalledTwice(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_324_AutoCompStopAfterStartStatusComplete(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_325_AutoCompStopWhnSearchInProgress(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_326_AutoCompStartWthInvalidSysStr(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_327_AutoCompStartForTwoDiffStrings(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_329_AutoCompCreateSessWthOperationHandleAsNull(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_330_AutoCompCreateSessWthCallbkFuncAsNull(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_331_AutoCompStartWthCallbkFuncAsNull(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_332_AutoCompDestroySessWthCallbkFuncAsNULL(uint16_t indx, ULONG testcase_id, uint32_t source);

/* GSA search testcases declaration for Astro 5C */
STATUS GSA_601_SearchAddAssetsToWishlist(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_605_SearchLogicalOrAudioSubtitleLang(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_609_SearchForMySubscription(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_613_SearchVodWithSequentialSorting(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_615_SearchEntlmntPurchacedEvents(uint16_t indx, ULONG testcase_id, uint32_t source);
STATUS GSA_619_AutoCompContentIncrementalSuggestion(uint16_t indx, ULONG testcase_id, uint32_t source);

#endif /* _GSA_TESTCASE_H_ */

