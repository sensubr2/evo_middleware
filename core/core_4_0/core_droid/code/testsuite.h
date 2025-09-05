/************************************************************************
*Copyright (c) 2010    : NDS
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
*  Project Name        : DROID
*  Task/Module Name    : core_droid
*  File Name           : testsuite.h
*  Author              : Daniel Rex
*  Originated          : 23/06/2010
*
*  Description         : function prototype and Macros defined.
*
**************************************************************************/
#ifndef _TEST_SUITE_H_
#define _TEST_SUITE_H_

/* Test case ID Range for Subttile is 20001 - 20100 */
#define SUBTITLE_TESTCASE_ID_START          20001
#define SUBTITLE_TESTCASE_ID_END            20100

/* Test case ID Range for FFS is 20101 - 20200 */
#define FFS_TESTCASE_ID_START               20101
#define FFS_TESTCASE_ID_END                 20200

/* Test case ID Range for AspectRatio is 20201 - 20300 */
#define ASPECT_RATIO_TESTCASE_ID_START      20201
#define ASPECT_RATIO_TESTCASE_ID_END        20300

/* Test case ID Range for Parambag is 20301 - 20400 */
#define PARAMBAG_TESTCASE_ID_START          20301
#define PARAMBAG_TESTCASE_ID_END            20400

/* Test case ID Range for NVRAM is 20401 - 20500 */
#define NVRAM_TESTCASE_ID_START             20401
#define NVRAM_TESTCASE_ID_END               20500

/* Test case ID Range for http player  is 20501 - 20600 */
#define PLAYER_RATIO_TESTCASE_ID_START      20501
#define PLAYER_RATIO_TESTCASE_ID_END        20600

/* Test case ID Range for FLM is 20601 - 20700 */
#define FLM_TESTCASE_ID_START               20601
#define FLM_TESTCASE_ID_END                 20700

/* Test case ID Range for Resolution is 20901-21000 */
#define RESOLUTION_TESTCASE_ID_START        20901
#define RESOLUTION_TESTCASE_ID_END          21000

/* Test case ID Range for Audio is 21001 - 21200 */
#define AUDIO_TESTCASE_ID_BASE              (21000)
#define AUDIO_TESTCASE_ID_END               (AUDIO_TESTCASE_ID_BASE + 200)

/* Test case ID Range for GSA is 23001 - 23500 */
#define GSA_TESTCASE_ID_BASE                (23000)
#define GSA_TESTCASE_ID_END                 (GSA_TESTCASE_ID_BASE + 500)

/* Test case ID Range for Mediashare search is 21400 - 21500 */
#define GSAMS_TESTCASE_ID_BASE            (21400)
#define GSAMS_TESTCASE_ID_END             (GSAMS_TESTCASE_ID_BASE + 100)

/* Test case ID Range for GSA is 24601 - 24700 */
#define GSA_ASTRO5C_TESTCASE_ID_BASE        (24600)
#define GSA_ASTRO5C_TESTCASE_ID_END         (GSA_ASTRO5C_TESTCASE_ID_BASE + 100)

/* Test case ID Range for OFS is 21501 - 21600 */
#define OFS_TESTCASE_ID_BASE                (21500)
#define OFS_TESTCASE_ID_END                 (OFS_TESTCASE_ID_BASE + 99)

/* Test case ID Range for EIT is 21701 - 21800 */
#define EIT_TESTCASE_ID_BASE            	(21600)
#define EIT_TESTCASE_ID_END             	(EIT_TESTCASE_ID_BASE + 200)

/* Test case ID Range for RMD is 21801 - 21900 */
#define MDMRMD_TESTCASE_ID_BASE             (21800)
#define MDMRMD_TESTCASE_ID_END              (MDMRMD_TESTCASE_ID_BASE + 100)

/* Test case ID Range for Thumbnail Cache is 21901 - 22000 */
#define MDMTHUMBNAILCACHE_TESTCASE_ID_BASE  (21900)
#define MDMTHUMBNAILCACHE_TESTCASE_ID_END   (MDMTHUMBNAILCACHE_TESTCASE_ID_BASE + 100)

/* Test case ID Range for DVBT2 is 22000 - 22100 */
#define DVBT2_TESTCASE_ID_BASE            	(22000)
#define DVBT2_TESTCASE_ID_END            	(DVBT2_TESTCASE_ID_BASE + 100)

/* Test case ID Range for Wifi is 22101 - 22200 */
#define WIFI_TESTCASE_ID_BASE                (22100)
#define WIFI_TESTCASE_ID_END                 (WIFI_TESTCASE_ID_BASE + 100)

/* Test case ID Range for OTT is 22201-22400 */
#define OTT_TESTCASE_ID_BASE                (22200) 
#define OTT_TESTCASE_ID_END                 (OTT_TESTCASE_ID_BASE + 200)

/* Test case ID Range for MRDVR is 22401-22900 */
#define NAVMRDVR_TESTCASE_ID_BASE        	(22400)
#define NAVMRDVR_TESTCASE_ID_END          	(NAVMRDVR_TESTCASE_ID_BASE + 500)

/* Test case ID Range for MDM_MRDVR is 22901-23000 */
#define MDMMRDVR_TESTCASE_ID_BASE           (22900)
#define MDMMRDVR_TESTCASE_ID_END            (MDMMRDVR_TESTCASE_ID_BASE + 100)

/* Test case ID Range for GSA MRDVR is 24301 - 24500 */
#define GSAMRDVR_TESTCASE_ID_BASE                (24300)
#define GSAMRDVR_TESTCASE_ID_END                 (GSAMRDVR_TESTCASE_ID_BASE + 200)

/* Test case ID Range for MDM channel logo is 23501 - 23600 */
#define MDMCHLOGO_TESTCASE_ID_BASE          (23500)
#define MDMCHLOGO_TESTCASE_ID_END           (MDMCHLOGO_TESTCASE_ID_BASE + 100)

/* Test case ID Range for MRDVR is 25100-25600 */
#define NAVMS_TESTCASE_ID_BASE        	(25100)
#define NAVMS_TESTCASE_ID_END          	(NAVMS_TESTCASE_ID_BASE + 500)

/* Test case ID Range for MDM MRDVR phase 2 is 23601 - 23700 */
#define MDMMRDVR2_TESTCASE_ID_BASE		(23600)
#define MDMMRDVR2_TESTCASE_ID_END		(MDMMRDVR2_TESTCASE_ID_BASE + 100)

/* Test case ID Range for MHSI is 26001-26100 */
#define MHSI_TESTCASE_ID_BASE        	(26000)
#define MHSI_TESTCASE_ID_END          	(MHSI_TESTCASE_ID_BASE + 100)

/* Test case ID Range for dynamic_lite_ngbh test is 28000-28100 */
#define DYNAMIC_LITE_NGBH_TESTCASE_ID_BASE        	(28000)
#define DYNAMIC_LITE_NGBH_TESTCASE_ID_END          	(DYNAMIC_LITE_NGBH_TESTCASE_ID_BASE + 100)

/* Test case ID Range for RCE feature */
#define RCE_TESTCASE_ID_BASE        	(29000)
#define RCE_TESTCASE_ID_END          	(RCE_TESTCASE_ID_BASE + 20)

/* Test case ID Range for WIFI Country code feature */
#define WIFI_CC_TESTCASE_ID_BASE        	(29300)
#define WIFI_CC_TESTCASE_ID_END          	(WIFI_CC_TESTCASE_ID_BASE + 20)

/* Path to the Core-Droid configuration file */
#define DROID_CFG_FILE_NAME "/NDS/config/droid.cfg"	
#define DROID_CFG_FILE_NAME_LEN		(50)
#define DROID_CFG_SECTION_NAME_LEN	(50)
#define DROID_CFG_KEY_NAME_LEN		(50)

/* function to pend for core droid test cases */
void CoreDroidSemPend(USHORT time_out);

/* function to post for core droid test cases */
void CoreDroidSemPost(void);

/* Function to trigger the Resolution Test cases */
STATUS TestSuite_Resolution(ULONG testcase_id);

/* Function to trigger the Audio Test cases */
STATUS TestSuite_Audio(ULONG testcase_id);

/* Function to trigger the GSA Test cases */
STATUS TestSuite_Gsa(ULONG testcase_id);

/* Function to trigger the OFS Test cases */
STATUS TestSuite_Ofs(ULONG testcase_id);

/* Function to trigger the EIT Testcases */
STATUS TestSuite_Eit(ULONG testcase_id);

/* Function to trigger the MDM RMD Test cases */
STATUS TestSuite_MDMRMD(ULONG testcase_id);

/* Function to trigger the DVBT2 Test cases */
/* STATUS TestSuite_DvbT2(ULONG testcase_id); */ /* Will uncomment once DVBT2 feature is checked-in */

/* Function to trigger OTT test cases */
STATUS TestSuite_OTT(ULONG testcase_id);

/* Function to trigger the GSA Media Share Test cases */
STATUS TestSuite_GSAMS(ULONG testcase_id);

/* Function to trigger the WIFI Test cases */
STATUS TestSuite_Wifi(ULONG testcase_id);

/* Function to trigger the WIFI Country Code Test cases */
STATUS TestSuite_Wifi_CC(ULONG testcase_id);

/* Function to trigger the Thumbnail Cache Test cases */
STATUS TestSuite_MDMTHUMBNAILCACHE(ULONG testcase_id);

/* Function to trigger the MRDVR Test cases */
STATUS TestSuite_NAVMRDVR(ULONG testcase_id);

/* Function to trigger the GSA Test cases */
STATUS TestSuite_GSAMRDVR(ULONG testcase_id);

/* Function to trigger the MDM MRDVR Test cases */
STATUS TestSuite_MDMMRDVR(ULONG testcase_id);

/* Function to trigger the MRDVR Test cases */
STATUS TestSuite_NAVMS(ULONG testcase_id);

/* Function to trigger the MDM Channel Logo Test Cases */
STATUS TestSuite_MDMCHLOGO(ULONG testcase_id);

/* Function to trigger the MDM MRDVR Phase 2 Test Cases */
STATUS TestSuite_MDMMRDVR2(ULONG testcase_id);

/* Function to trigger the MHSI Test Cases */
STATUS TestSuite_MHSI(ULONG testcase_id);

/* Function to trigger the dynamic lite ngbh Test cases */
STATUS TestSuite_dynamic_lite_ngbh(ULONG testcase_id);

/* Function to trigger the rce test cases */
STATUS TestSuite_Rce (ULONG testcase_id);
	
#endif /* _TEST_SUITE_H_ */
