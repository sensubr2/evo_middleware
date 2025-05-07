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
*  Project Name              : NDS Core Droid
*  Task/Module Name          : MDM MRDVR phase 2 
*  File Name                 : mdm_mrdvr2_testcase.c
*  Author                    : Shridevi B
*  Originated                : 12/12/2012
*
*  Description               : MDM MRDVR test cases
*
**************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <stdint.h>
#include <nds/xstd.h> 
#include <stdbool.h>
#include <string.h>

/* General includes */
#include "type.h"

/* HDI includes */
#include "device.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "systemutil_xml.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apimdm.h"

/* Intermodule includes */
#include "gsa.h"
#include "gsa_api.h"
#include "coredbg.h"
#include "cmdc_api.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "navitypes.h"
#include "naviapi.h"
#include "navigator_internal.h"
#include "navigator_port.h"
#include "navt_port.h"
#include "navtools.h"
#include "content_util.h"

/* Intramodule includes */
#include "testsuite.h"
#include "mdm_mrdvr2_testcase.h"

/* MACRO DECLERATIONS */
#define TEST_MDMMRDVR2_DBS_SYSTEM_LANG_ISO639        ("eng")                                 /* for DBS */

#define TEST_MDMMRDVR2_SYSTEM_LANG_ISO639            (TEST_MDMMRDVR2_DBS_SYSTEM_LANG_ISO639)      

#define TEST_MDMMRDVR2_RESPONSE_CALLBACK_TIMEOUT     (1000)                                  /* 10 sec, (100 ticks = 1 sec) */
#define TEST_MDMMRDVR2_BUFFER_SIZE                   (512)
#define TEST_MDMMRDVR2_NUM_OF_FILTERS                (2)                                     
#define TEST_MDMMRDVR2_CONTENT_ID_SIZE               (150)
#define TEST_MDMMRDVR2_NUM_OF_PROP                   (1)

#define TEST_MDMMRDVR2_PROP_NOT_SET                  (0xFF)
#define TEST_MDMMRDVR2_FILTER_NOT_SET                (0xFF)
#define TEST_MDMMRDVR2_ONE_PROP_ITEM                 (1)
#define TEST_MDMMRDVR2_TWO_PROP_ITEM                 (2)
#define TEST_MDMMRDVR2_INVALID_HANDLE                (API_MDM_INVALID_HANDLE)

#define TEST_MDMMRDVR2_PARAMETER_BAG_INVALID_HANDLE  (0)                                     
#define TEST_MDMMRDVR2_OPERATION_INVALID_HANDLE      (-1)                                    
#define TEST_MDMMRDVR2_TIME_OUT_LIMIT                (0)                                     
#define TEST_MDMMRDVR2_SEM_OS_TIME_OUT               (300 * 100)                             
#define TEST_MDMMRDVR2_RESULTS_PER_PAGE              (10)
#define TEST_MDMMRDVR2_PVR_PREFIX                    ("PEM")
#define TEST_MDMMRDVR2_LOCAL_PREFIX                  ("PEL")

#define TEST_MDMMRDVR2_TIMEOUT_VALUE                 (180)                                   /* 180 sec, (3 mins)*/
#define TEST_MDMMRDVR2_DD_DELAY_IN_TICKS             (300 * 100)                             /* 5 mins */
#define TEST_MDMMRDVR2_SP_DELAY_IN_TICKS             (300 * 100)                             /* 5 mins */

#define TEST_MDMMRDVR2_FILTER_STRING                 ("NDS")
#define TEST_MDMMRDVR2_SERVER_ONE                    ("MRDVRS2")
#define TEST_MDMMRDVR2_SERVER_TWO                    ("MRDVR2")

#define TEST_MDMMRDVR2_STR_LEN                       (NAV_MAX_STR_LEN)
#define TEST_MDMMRDVR2_BROWSE_TIMEOUT                (180*100)                               /* 180 sec, (3 mins)*/
#define TEST_MDMMRDVR2_LANG_ENG                      ("en")
#define TEST_MDMMRDVR2_PVR_CONTAINER                 ("PVR")

/* ENUMS DECLERATIONS */
/* none */

/* STRUCTURE & UNION DECLERATIONS */		
typedef struct test_mdmmrdvr2_input_params				/* used for tc input params */
{														
    uint32_t testcase_id;                               /* testcase id */
    API_MDM_METADATA_PROPERTIES metadata_prop_list[1];  /* MDM property list */ 
    API_MDM_FILTER_TYPE filter_type[2];					/* filter types */
    API_MDM_RETRIEVAL_TYPE retrieval_type;				/* retrieval type */
    API_MDM_METADATA_PROPERTIES metadata_prop_type; 	/* property type */
	GSA_DVR_BOOKING_TYPE booking_type;					/* booking type */
    uint8_t     num_of_servers; 						/* num_of_servers */
}TEST_MDMMRDVR2_INPUT_PARAMS;


typedef struct test_mdmmrdvr2_user_ctx_data          /* used for user ctx data from test case to GSA api's for validation in callback */
{
    uint32_t                testcase_id;            /* test case id */
    uint32_t                exptd_status;           /* expected status for GSA api call */
    uint32_t                received_result_count;  /* result count received from get result count GSA api */
    SYSTEMSTRING_Handle     sys_str_handle;         /* sys str handle from sys tr create */
}TEST_MDMMRDVR2_USER_CTX_DATA;


/* STATIC VARIABLE DECLERATIONS */
static NAV_PARTIAL_DEVICE_INFO      f_test_mdmmrdvr2_partial_devc_info;                       	/* device info */

static uint32_t                     f_test_mdmmrdvr2_discovery_handle  = NAV_INVALID_HANDLE;  	/* device discovery */

static uint32_t                     f_test_mdmmrdvr2_content_count;                      		/* content_count */

static uint8_t                      f_test_mdmmrdvr2_pvr_obj_id[TEST_MDMMRDVR2_STR_LEN];       	/* PVR object ID */

static uint8_t                      f_test_mdmmrdvr2_item_obj_id[TEST_MDMMRDVR2_STR_LEN];      	/* asset object Id */

static uint8_t                      f_test_mdmmrdvr2_device_count;                            	/* Total num of devices discovered */

static uint8_t                      f_test_mdmmrdvr2_properties_list;                         	/* total num of devices which get session property */

static uint8_t                      *f_test_mdmmrdvr2_remote_obj = NULL;   						/* content_identifier for remote planner event */

static uint8_t                      *f_test_mdmmrdvr2_local_obj = NULL;   						/* content_identifier for local planner event */

static bool                         f_test_mdmmrdvr2_browsing_cl_bk_st = FALSE;               	/* browsing callback state */

static bool                         f_test_mdmmrdvr2_first_dd_flag = false;                   	/* device discovery flag 1 */

static bool                         f_test_mdmmrdvr2_second_dd_flag = false;                  	/* device discovery flag 2 */

static bool                         f_test_mdmmrdvr2_browsing_flag = false;                   	/* browsing flag */

static bool                         f_test_mdmmrdvr2_search_start_flag = false;              	/* used for TC validation flag for search start */

static bool                         f_test_mdmmrdvr2_search_retrieve_result_flag = false;    	/* used for TC validation flag for search retrieve results */

static bool                         f_test_mdmmrdvr2_search_close_flag = false; 				/* used for TC validation flag for search close */

static bool                         f_test_mdmmrdvr2_found_remote_obj = false; 					/* used for TC validation flag for retrieve remote object */

static bool                         f_test_mdmmrdvr2_found_local_obj = false; 					/* used for TC validation flag for retrieve local object */

static TEST_MDMMRDVR2_USER_CTX_DATA  f_test_mdmmrdvr2_tc_user_ctx = {0};


/* GLOBAL VARIABLE DECLERATIONS */
bool                                g_test_mdmmrdvr2_response_error_flag = false;             	/* response error flag */
API_MDM_Request_Handle              g_test_mdmmrdvr2_callbk_request_handle;                   	/* request_handle */
API_MDM_Response_Handle             g_test_mdmmrdvr2_callbk_response_handle;                  	/* response handle */
NAV_BROWSE_RESPONSE                 g_test_mdmmrdvr2_browse_response;                         	/* browse response */

TEST_MDMMRDVR2_INPUT_PARAMS g_test_mdmmrdvr2_tc_input_params[] = 
{
/* index */     /*-- test case id    --|--          property                    --|--                               filter type                             --|--           retrieval type          --|--   		        property            --|--				booking_type			--|-- num_of_servers--*/

/* MRDVR */
/*0 - 22901*/   {MDMMRDVR2_TESTCASE_001, {API_MDM_METADATA_BASE_CONTENT_DATA         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BASE_CONTENT_DATA,         GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* system_locator */
/*1 - 22902*/   {MDMMRDVR2_TESTCASE_002, {API_MDM_METADATA_PDL_ASSET_ID              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PDL_ASSET_ID,              GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,	1},
/*2 - 22903*/   {MDMMRDVR2_TESTCASE_003, {API_MDM_METADATA_PDL_GROUP_ID              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PDL_GROUP_ID,              GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,	1},
/*3 - 22904*/   {MDMMRDVR2_TESTCASE_004, {API_MDM_METADATA_PROGRAM_ID                },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PROGRAM_ID,                GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* int prop */
/*4 - 22905*/   {MDMMRDVR2_TESTCASE_005, {API_MDM_METADATA_CHANNEL_NUMBER            },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_CHANNEL_NUMBER,            GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*5 - 22906*/   {MDMMRDVR2_TESTCASE_006, {API_MDM_METADATA_RECORDED_DURATION         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORDED_DURATION,         GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*6 - 22907*/   {MDMMRDVR2_TESTCASE_007, {API_MDM_METADATA_RECORD_EXCEPTION_CODE     },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORD_EXCEPTION_CODE,     GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*7 - 22908*/   {MDMMRDVR2_TESTCASE_008, {API_MDM_METADATA_DISK_ESTIMATED_SIZE       },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_DISK_ESTIMATED_SIZE,       GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* string prop */
/*8 - 22909*/   {MDMMRDVR2_TESTCASE_009, {API_MDM_METADATA_OBJECT_ID                 },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_OBJECT_ID,                 GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*9 - 22910*/   {MDMMRDVR2_TESTCASE_010, {API_MDM_METADATA_CHANNEL_NAME              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_CHANNEL_NAME,              GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*10 - 22911*/  {MDMMRDVR2_TESTCASE_011, {API_MDM_METADATA_DISK_QUOTA_NAME           },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_DISK_QUOTA_NAME,           GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*11 - 22912*/  {MDMMRDVR2_TESTCASE_012, {API_MDM_METADATA_SIGNUP_CRID_INFO          },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_SIGNUP_CRID_INFO,          GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*12 - 22913*/  {MDMMRDVR2_TESTCASE_013, {API_MDM_METADATA_OPPV_OPCODE               },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_OPPV_OPCODE,               GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* bool prop */
/*13 - 22914*/  {MDMMRDVR2_TESTCASE_014, {API_MDM_METADATA_RESTRICTED_FLAG           },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RESTRICTED_FLAG,           GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*14 - 22915*/  {MDMMRDVR2_TESTCASE_015, {API_MDM_METADATA_PLAYING_FLAG              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PLAYING_FLAG,              GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*15 - 22916*/  {MDMMRDVR2_TESTCASE_016, {API_MDM_METADATA_KEEP_FLAG                 },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_KEEP_FLAG,                 GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*16 - 22917*/  {MDMMRDVR2_TESTCASE_017, {API_MDM_METADATA_LOCKED_FLAG               },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_LOCKED_FLAG,               GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*17 - 22918*/  {MDMMRDVR2_TESTCASE_018, {API_MDM_METADATA_VIEWED_FLAG               },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_VIEWED_FLAG,               GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*18 - 22919*/  {MDMMRDVR2_TESTCASE_019, {API_MDM_METADATA_IS_FULLY_VIEWED           },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_IS_FULLY_VIEWED,           GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* date_time prop */
/*19 - 22920*/  {MDMMRDVR2_TESTCASE_020, {API_MDM_METADATA_RECORDED_START_DATE_TIME  },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORDED_START_DATE_TIME,  GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*20 - 22921*/  {MDMMRDVR2_TESTCASE_021, {API_MDM_METADATA_BOOKING_TIME              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BOOKING_TIME,              GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* enum prop */
/*21 - 22922*/  {MDMMRDVR2_TESTCASE_022, {API_MDM_METADATA_RECORD_STATUS             },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORD_STATUS,             GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*22 - 22923*/  {MDMMRDVR2_TESTCASE_023, {API_MDM_METADATA_CONTENT_STATUS            },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_CONTENT_STATUS,            GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*23 - 22924*/  {MDMMRDVR2_TESTCASE_024, {API_MDM_METADATA_REMINDER_STATUS           },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_REMINDER_STATUS,           GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*24 - 22925*/  {MDMMRDVR2_TESTCASE_025, {API_MDM_METADATA_SERVICE_TYPE              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_SERVICE_TYPE,              GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*25 - 22926*/  {MDMMRDVR2_TESTCASE_026, {API_MDM_METADATA_DOWNLOAD_STATUS           },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_DOWNLOAD_STATUS,           GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,	1},

/* 64-bit prop*/
/*26 - 22927*/  {MDMMRDVR2_TESTCASE_027, {API_MDM_METADATA_RECORD_SIZE               },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORD_SIZE,               GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*27 - 22928*/  {MDMMRDVR2_TESTCASE_028, {API_MDM_METADATA_LAST_PLAYBACK_POSITION    },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_LAST_PLAYBACK_POSITION,    GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* genre list */
/*28 - 22929*/  {MDMMRDVR2_TESTCASE_029, {API_MDM_METADATA_GENRE_LIST                },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_GENRE_LIST,                GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* purchase info */
/*29 - 22930*/  {MDMMRDVR2_TESTCASE_030, {API_MDM_METADATA_PURCHASE_INFO             },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PURCHASE_INFO,             GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,	1},

/* content instance delivery */
/*30 - 22931*/  {MDMMRDVR2_TESTCASE_031, {API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DELIVERY,API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY, GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* booking type */
/*31 - 22932*/  {MDMMRDVR2_TESTCASE_032, {API_MDM_METADATA_BOOKING_TYPE              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BOOKING_TYPE,              GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* record details */
/*32 - 22933*/  {MDMMRDVR2_TESTCASE_033, {API_MDM_METADATA_RECORD_STATUS             },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORD_STATUS,             GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* content drm */
/*33 - 22934*/  {MDMMRDVR2_TESTCASE_034, {API_MDM_METADATA_DRM_FLAGS                 },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_DRM_FLAGS,                 GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* content uri */
/*34 - 22935*/  {MDMMRDVR2_TESTCASE_035, {API_MDM_METADATA_CONTENT_URI               },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_CONTENT_URI,               GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* pdl content type */
/*35 - 22936*/  {MDMMRDVR2_TESTCASE_036, {API_MDM_METADATA_PDL_CONTENT_TYPE          },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PDL_CONTENT_TYPE,          GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,	1},

/* synopsis */
/*36 - 22937*/  {MDMMRDVR2_TESTCASE_037, {API_MDM_METADATA_SYNOPSIS                  },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_SYNOPSIS,                  GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* dummy entries */
/*37 - 22938*/  {MDMMRDVR2_TESTCASE_038, {API_MDM_METADATA_BASE_CONTENT_DATA         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BASE_CONTENT_DATA,         GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*38 - 22939*/  {MDMMRDVR2_TESTCASE_039, {API_MDM_METADATA_BASE_CONTENT_DATA         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BASE_CONTENT_DATA,         GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*39 - 22940*/  {MDMMRDVR2_TESTCASE_040, {API_MDM_METADATA_BASE_CONTENT_DATA         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BASE_CONTENT_DATA,         GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*40 - 22941*/  {MDMMRDVR2_TESTCASE_041, {API_MDM_METADATA_BASE_CONTENT_DATA         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BASE_CONTENT_DATA,         GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*41 - 22942*/  {MDMMRDVR2_TESTCASE_042, {API_MDM_METADATA_BASE_CONTENT_DATA         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BASE_CONTENT_DATA,         GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*42 - 22943*/  {MDMMRDVR2_TESTCASE_043, {API_MDM_METADATA_BASE_CONTENT_DATA         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BASE_CONTENT_DATA,         GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*43 - 22944*/  {MDMMRDVR2_TESTCASE_044, {API_MDM_METADATA_BASE_CONTENT_DATA         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BASE_CONTENT_DATA,         GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*44 - 22945*/  {MDMMRDVR2_TESTCASE_045, {API_MDM_METADATA_BASE_CONTENT_DATA         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BASE_CONTENT_DATA,         GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*45 - 22946*/  {MDMMRDVR2_TESTCASE_046, {API_MDM_METADATA_BASE_CONTENT_DATA         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BASE_CONTENT_DATA,         GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*46 - 22947*/  {MDMMRDVR2_TESTCASE_047, {API_MDM_METADATA_BASE_CONTENT_DATA         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BASE_CONTENT_DATA,         GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*47 - 22948*/  {MDMMRDVR2_TESTCASE_048, {API_MDM_METADATA_BASE_CONTENT_DATA         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BASE_CONTENT_DATA,         GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*48 - 22949*/  {MDMMRDVR2_TESTCASE_049, {API_MDM_METADATA_BASE_CONTENT_DATA         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BASE_CONTENT_DATA,         GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*49 - 22950*/  {MDMMRDVR2_TESTCASE_050, {API_MDM_METADATA_BASE_CONTENT_DATA         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BASE_CONTENT_DATA,         GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* LOCAL */
/* Base contant data */
/*50 - 22951*/  {MDMMRDVR2_TESTCASE_051, {API_MDM_METADATA_BASE_CONTENT_DATA         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BASE_CONTENT_DATA,         GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* system_locator */
/*51 - 22952*/  {MDMMRDVR2_TESTCASE_052, {API_MDM_METADATA_PDL_ASSET_ID              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PDL_ASSET_ID,              GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,	1},
/*52 - 22953*/  {MDMMRDVR2_TESTCASE_053, {API_MDM_METADATA_PDL_GROUP_ID              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PDL_GROUP_ID,              GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,	1},
/*53 - 22954*/  {MDMMRDVR2_TESTCASE_054, {API_MDM_METADATA_PROGRAM_ID                },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PROGRAM_ID,                GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* int prop */
/*54 - 22955*/  {MDMMRDVR2_TESTCASE_055, {API_MDM_METADATA_CHANNEL_NUMBER            },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_CHANNEL_NUMBER,            GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*55 - 22956*/  {MDMMRDVR2_TESTCASE_056, {API_MDM_METADATA_RECORDED_DURATION         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORDED_DURATION,         GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*56 - 22957*/  {MDMMRDVR2_TESTCASE_057, {API_MDM_METADATA_RECORD_EXCEPTION_CODE     },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORD_EXCEPTION_CODE,     GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*57 - 22958*/  {MDMMRDVR2_TESTCASE_058, {API_MDM_METADATA_DISK_ESTIMATED_SIZE       },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_DISK_ESTIMATED_SIZE,       GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* string prop */
/*58 - 22959*/  {MDMMRDVR2_TESTCASE_059, {API_MDM_METADATA_OBJECT_ID                 },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_OBJECT_ID,                 GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*59 - 22960*/  {MDMMRDVR2_TESTCASE_060, {API_MDM_METADATA_CHANNEL_NAME              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_CHANNEL_NAME,              GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*60 - 22961*/  {MDMMRDVR2_TESTCASE_061, {API_MDM_METADATA_DISK_QUOTA_NAME           },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_DISK_QUOTA_NAME,           GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*61 - 22962*/  {MDMMRDVR2_TESTCASE_062, {API_MDM_METADATA_SIGNUP_CRID_INFO          },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_SIGNUP_CRID_INFO,          GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*62 - 22963*/  {MDMMRDVR2_TESTCASE_063, {API_MDM_METADATA_OPPV_OPCODE               },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_OPPV_OPCODE,               GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* bool prop */
/*63 - 22964*/  {MDMMRDVR2_TESTCASE_064, {API_MDM_METADATA_RESTRICTED_FLAG           },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RESTRICTED_FLAG,           GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*64 - 22965*/  {MDMMRDVR2_TESTCASE_065, {API_MDM_METADATA_PLAYING_FLAG              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PLAYING_FLAG,              GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*65 - 22966*/  {MDMMRDVR2_TESTCASE_066, {API_MDM_METADATA_KEEP_FLAG                 },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_KEEP_FLAG,                 GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*66 - 22967*/  {MDMMRDVR2_TESTCASE_067, {API_MDM_METADATA_LOCKED_FLAG               },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_LOCKED_FLAG,               GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*67 - 22968*/  {MDMMRDVR2_TESTCASE_068, {API_MDM_METADATA_VIEWED_FLAG               },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_VIEWED_FLAG,               GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*68 - 22969*/  {MDMMRDVR2_TESTCASE_069, {API_MDM_METADATA_IS_FULLY_VIEWED           },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_IS_FULLY_VIEWED,           GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* date_time prop */
/*69 - 22970*/  {MDMMRDVR2_TESTCASE_070, {API_MDM_METADATA_RECORDED_START_DATE_TIME  },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORDED_START_DATE_TIME,  GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*70 - 22971*/  {MDMMRDVR2_TESTCASE_071, {API_MDM_METADATA_BOOKING_TIME              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BOOKING_TIME,              GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* enum prop */
/*71 - 22972*/  {MDMMRDVR2_TESTCASE_072, {API_MDM_METADATA_RECORD_STATUS             },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORD_STATUS,             GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*72 - 22973*/  {MDMMRDVR2_TESTCASE_073, {API_MDM_METADATA_CONTENT_STATUS            },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_CONTENT_STATUS,            GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*73 - 22974*/  {MDMMRDVR2_TESTCASE_074, {API_MDM_METADATA_REMINDER_STATUS           },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_REMINDER_STATUS,           GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*74 - 22975*/  {MDMMRDVR2_TESTCASE_075, {API_MDM_METADATA_SERVICE_TYPE              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_SERVICE_TYPE,              GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*75 - 22976*/  {MDMMRDVR2_TESTCASE_076, {API_MDM_METADATA_DOWNLOAD_STATUS           },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_DOWNLOAD_STATUS,           GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,	1},

/* 64-bit prop*/
/*76 - 22977*/  {MDMMRDVR2_TESTCASE_077, {API_MDM_METADATA_RECORD_SIZE               },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORD_SIZE,               GSA_DVR_BOOKING_TYPE_RECORDING,			1},
/*77 - 22978*/  {MDMMRDVR2_TESTCASE_078, {API_MDM_METADATA_LAST_PLAYBACK_POSITION    },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_LAST_PLAYBACK_POSITION,    GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* genre list */
/*78 - 22979*/  {MDMMRDVR2_TESTCASE_079, {API_MDM_METADATA_GENRE_LIST                },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_GENRE_LIST,                GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* purchase info */
/*79 - 22980*/  {MDMMRDVR2_TESTCASE_080, {API_MDM_METADATA_PURCHASE_INFO             },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PURCHASE_INFO,             GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* content instance delivery */
/*80 - 22981*/  {MDMMRDVR2_TESTCASE_081, {API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DELIVERY,API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY, GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* booking type */
/*81 - 22982*/  {MDMMRDVR2_TESTCASE_082, {API_MDM_METADATA_BOOKING_TYPE              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BOOKING_TYPE,              GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* record details */
/*82 - 22983*/  {MDMMRDVR2_TESTCASE_083, {API_MDM_METADATA_RECORD_STATUS             },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORD_STATUS,             GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* content drm */
/*83 - 22984*/  {MDMMRDVR2_TESTCASE_084, {API_MDM_METADATA_DRM_FLAGS                 },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_DRM_FLAGS,                 GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* content uri */
/*84 - 22985*/  {MDMMRDVR2_TESTCASE_085, {API_MDM_METADATA_CONTENT_URI               },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_CONTENT_URI,               GSA_DVR_BOOKING_TYPE_RECORDING,			1},

/* pdl content type */
/*85 - 22986*/  {MDMMRDVR2_TESTCASE_086, {API_MDM_METADATA_PDL_CONTENT_TYPE          },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PDL_CONTENT_TYPE,          GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,	1},

/* synopsis */
/*86 - 22987*/  {MDMMRDVR2_TESTCASE_087, {API_MDM_METADATA_SYNOPSIS                  },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_SYNOPSIS,                  GSA_DVR_BOOKING_TYPE_RECORDING,			1},

};


/* function declaration */
/* response callback */
void Test_MDMMRDVR2_ResponseCallback(API_MDM_NOTIFY_RESPONSE *response);

/* STATIC FUNCTION DECLERATIONS */
static STATUS Test_MDMMRDVR2_CreateSysLocatorAndSetProp(
                            SYSTEMLOCATOR_Protocol sys_loc_protocol,
                            SYSTEMLOCATOR_Type sys_loc_type,
                            SYSTEMLOCATOR_Handle *sys_loc_handle,
                            SYSTEMLOCATOR_Propid sys_loc_prop_id,
                            uint8_t *property_value);
static STATUS Test_MDMMRDVR2_CreateMetadataSetAndRequest(USHORT indx,
                            API_MDM_MetadataSet_Handle *metadata_handle,
                            API_MDM_Request_Handle *request_handle);
static STATUS Test_MDMMRDVR2_CfgRequestAndFilterParams(USHORT indx,
                            API_MDM_MetadataSet_Handle metadata_handle,
                            API_MDM_Request_Handle request_handle);
static STATUS Test_MDMMRDVR2_GetNumDataSetAndHandles(USHORT indx,
                            uint32_t *num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR2_RetrieveMetaData(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR2_GetBaseContentData(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR2_PrintBaseContentData(API_MDM_DATA *p_data,
                            uint32_t num_contents);
static STATUS Test_MDMMRDVR2_GetMetadataForPropSysLoc(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR2_GetMetadataForPropInt(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR2_GetMetadataForPropString(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR2_GetMetadataForPropBool(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR2_GetMetadataForPropDateTime(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR2_GetMetadataForPropEnum(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR2_GetMetadataForProp64bitData(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR2_DestroyAndFreeHandles(uint32_t testcase_id,
                            API_MDM_MetadataSet_Handle metadata_handle,
                            API_MDM_Request_Handle request_handle);
static STATUS Test_MDMMRDVR2_GetMetadataForPropGenre(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR2_GetMetadataForPropPurchaseInfo(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);                                    
static STATUS Test_MDMMRDVR2_GetMetadataForPropContentInstance(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR2_GetMetadataForPropBookingDetails(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR2_GetMetadataForPropRecordDetails(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR2_GetMetadataForPropDrmFlags(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR2_SearchContentIdentifier(USHORT indx);
static void Test_MDMMRDVR2_AnalyseSearchNodeData(GSA_RESULT_ELEM *node_data, 
                            GSA_USER_COOKIE user_ctx);
static STATUS Test_MDMMRDVR2_CloseAndDestroyHandles(USHORT indx,
                            SYSTEMSTRING_Handle sys_str_handle,
                            GSA_OPERATION_HANDLE search_handle,
                            GSA_PARAMETER_BAG param_bag_handle);
static STATUS Test_MDMMRDVR2_CreateAndSetParams(USHORT indx,
                            GSA_PARAMETER_BAG           *param_bag_handle,
                            GSA_PARAMETER_BAG_PARAMETER *param_bag,
                            GSA_SEARCH_CONFIGURATIONS   *search_cfg,
                            GSA_DVR_BOOKING_INFO_LIST   *booking_list,
                            SYSTEMSTRING_Handle         sys_str_handle);
static STATUS Test_MDMMRDVR2_SetSearchParams(USHORT indx,
                            SYSTEMSTRING_Handle sys_str_handle,
                            GSA_SEARCH_CONFIGURATIONS *search_cfg,
                            GSA_PARAMETER_BAG_PARAMETER *param_bag,
                            GSA_DVR_BOOKING_INFO_LIST *booking_list);
void Test_MDMMRDVR2_SearchStartCallbck(GSA_OPERATION_HANDLE op_handle,
                            GSA_SEARCH_STATUS search_status, 
                            GSA_PARAMETER_BAG param_bag,
                            GSA_USER_COOKIE user_ctx);
void Test_MDMMRDVR2_SearchRetrieveResultsCallbck(
                           GSA_OPERATION_HANDLE search_handle,
                           GSA_RESULT_SYSTEM_DLIST result_list,
                           GSA_SEARCH_RESULT_RETRIEVAL_STATUS status,
                           uint32_t start_indx,
                           uint32_t nb_elem,
                           GSA_PARAMETER_BAG param_bag,
                           GSA_USER_COOKIE user_ctx);

/* STATIC FUNCTION IMPLEMENTATIONS */
/******************************************************************************
 * Function Name : Test_MDMMRDVR2_CreateSysLocatorAndSetProp
 *
 * Description   : Create the system locator and set property id
 *
 * Param         : [in]SYSTEMLOCATOR_Protocol sys_loc_protocol,
 *                 [in]SYSTEMLOCATOR_Type sys_loc_type,
 *                 [out]SYSTEMLOCATOR_Handle *sys_loc_handle,
 *                 [in]SYSTEMLOCATOR_Propid sys_loc_prop_id,
 *                 [in]uint8_t *property_value
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_CreateSysLocatorAndSetProp(
                                    SYSTEMLOCATOR_Protocol sys_loc_protocol,
                                    SYSTEMLOCATOR_Type sys_loc_type,
                                    SYSTEMLOCATOR_Handle *sys_loc_handle,
                                    SYSTEMLOCATOR_Propid sys_loc_prop_id,
                                    uint8_t *property_value)
{
    SYSTEM_STATUS   sys_status = SYSTEMLOCATOR_STATUS_OK;
    STATUS          status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_MDMMRDVR2_CreateSysLocatorAndSetProp",
        "sys_loc_protocol:[%u], sys_loc_type:[%u],\nsys_loc_prop_id:[0x%x], property_value:[%s] ------ Entry", 
        sys_loc_protocol, sys_loc_type, sys_loc_prop_id, property_value));

    do
    {
        /* get system locator handle */
        sys_status = SYSTEMLOCATOR_CreateEmpty(sys_loc_protocol, 
                                                sys_loc_type, 
                                                sys_loc_handle);
        if(sys_status != SYSTEMLOCATOR_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_MDMMRDVR2_CreateSysLocatorAndSetProp",
                "SYSTEMLOCATOR_CreateEmpty failed with sys_loc_handle:[0x%x], sys_status:[0x%x]", 
                *sys_loc_handle, sys_status));

            status = NOT_OK;
            break;
        }

        /* get property value for the system locator handle */
        sys_status = SYSTEMLOCATOR_SetStringProperty(*sys_loc_handle, 
                                                    sys_loc_prop_id, 
                                                    property_value);
        if(sys_status != SYSTEMLOCATOR_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_MDMMRDVR2_CreateSysLocatorAndSetProp",
                "SYSTEMLOCATOR_SetStringProperty failed sys_status:[0x%x]", 
                sys_status));

            status = NOT_OK;
            break;
        }
    }
    while(0);


    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_MDMMRDVR2_CreateSysLocatorAndSetProp",
        "status:[%u]------ Exit", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_MDMMRDVR2_ResponseCallback
*
*  Description     : Callback function for server response 
*
*  Parameters      : [in/out]API_MDM_NOTIFY_RESPONSE *response
*
*  Returns         : none
*
*******************************************************************************/
void Test_MDMMRDVR2_ResponseCallback(API_MDM_NOTIFY_RESPONSE *response)
{
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_MDMMRDVR2_ResponseCallback",
        "response:[0x%x]------ Entry", response));
    
    if(response != NULL)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_MDMMRDVR2_ResponseCallback",
            "\n->request_handle:[0x%x],\n->response_handle:[0x%x],\n->error_response:[0x%x],\n->[API_MDM_STATUS_OK][status]:[0x%x][0x%x],\n->user_tag:[%u]\n", 
            response->request_handle,
            response->response_handle,
            response->error_response,
            API_MDM_STATUS_OK,
            response->status,
            response->user_tag));

        /* check for the error responce,
         * if (error_responce == NULL), then no error has occured 
         * else error has occured
         */
        if((response->error_response == NULL) && 
            (response->status == API_MDM_STATUS_OK))
        {
            /* working case */
            g_test_mdmmrdvr2_response_error_flag = true;
            
            g_test_mdmmrdvr2_callbk_request_handle = response->request_handle;
            g_test_mdmmrdvr2_callbk_response_handle = response->response_handle;
        }
        else
        {
            /* error case */
            g_test_mdmmrdvr2_response_error_flag = false;

            if(response->error_response != NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_MDMMRDVR2_ResponseCallback",
                    "!!!!! error in response, error_id:[%d]", 
                    response->error_response->error_id));
            }

            if(response->status != NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_MDMMRDVR2_ResponseCallback",
                    "!!!!! wrong response status:[0x%x]", 
                    response->status));
            }
        }

        /* post semaphore */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_ResponseCallback", "CoreDroidSemPost - called"));      
        CoreDroidSemPost();
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_MDMMRDVR2_ResponseCallback",
            "!!!!! error - response == NULL"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_MDMMRDVR2_ResponseCallback",
        "------ Exit"));
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_CreateMetadataSetAndRequest
 *
 * Description   : Create MetadataSet and Create Metadata Request
 *
 * Param         : [in]USHORT indx,
 *                 [out]API_MDM_MetadataSet_Handle *metadata_handle,
 *                 [out]API_MDM_Request_Handle *request_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_CreateMetadataSetAndRequest(USHORT indx,
                                    API_MDM_MetadataSet_Handle *metadata_handle,
                                    API_MDM_Request_Handle *request_handle)
{
    API_MDM_METADATA_PROPERTIES     metadata_list[TEST_MDMMRDVR2_NUM_OF_PROP]; 
    API_MDM_STATUS                  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t                        num_strings;
    uint32_t                        num_metadata_items = 0;
    uint32_t                        metadata_prop_ct = 0;
    STATUS                          status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "Test_MDMMRDVR2_CreateMetadataSetAndRequest",
        "[indx][testcase_id]:[%u][%u] ------ Entry", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;         /* at present, it is always one. going forward if required it can be a global variable*/

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT,  INS_FILE_LINE,
        "Test_MDMMRDVR2_CreateMetadataSetAndRequest",
        "\n->[num_metadata_items]:[%u]", num_metadata_items));

    for(metadata_prop_ct = 0; 
        metadata_prop_ct < num_metadata_items; 
        metadata_prop_ct++)
    {
        metadata_list[metadata_prop_ct] = 
            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_list[metadata_prop_ct];

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT,  INS_FILE_LINE,
            "Test_MDMMRDVR2_CreateMetadataSetAndRequest",
            "\n->[metadata_prop_ct][metadata_list][g metadata_prop_list]:[%u][%d][%d]", 
            metadata_prop_ct,
            metadata_list[metadata_prop_ct],
            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_list[metadata_prop_ct]));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_MDMMRDVR2_CreateMetadataSetAndRequest", 
        "APIMdmCreateMetaDataSet - called"));

    /* api to create metadataset*/
    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items, 
                                        &metadata_list[0], 
                                        num_strings, 
                                        NULL, 
                                        metadata_handle);       
    if(mdm_status != API_MDM_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_CreateMetadataSetAndRequest",
            "!!!!! APIMdmCreateMetaDataSet Failed, mdm_status:[0x%x]",
            mdm_status));
        
        status = NOT_OK;
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_MDMMRDVR2_CreateMetadataSetAndRequest", 
        "APIMdmCreateMetaDataSet,\n->metadata_handle:[0x%x]",
        *metadata_handle));

    /* api to create request */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_MDMMRDVR2_CreateMetadataSetAndRequest", 
        "APIMdmCreateRequest - called"));
    mdm_status  = APIMdmCreateRequest(request_handle);
    if(mdm_status != API_MDM_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_CreateMetadataSetAndRequest",
            "!!!!! APIMdmCreateRequest Failed, mdm_status:[0x%x]",
            mdm_status));
        
        status = NOT_OK;
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_MDMMRDVR2_CreateMetadataSetAndRequest", 
        "APIMdmCreateRequest,\n->request_handle:[0x%x]",
        *request_handle));


    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMMRDVR2_CreateMetadataSetAndRequest",
        "[indx][testcase_id][status]:[%u][%u][%u] ------ Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_CfgRequestAndFilterParams
 *
 * Description   : Configure Request and filter params
 *
 * Param         : [in]USHORT indx,
 *                 [in]API_MDM_MetadataSet_Handle metadata_handle,
 *                 [in]API_MDM_Request_Handle request_handle,
 *                 [out]SYSTEMSTRING_Handle *content_handle,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_CfgRequestAndFilterParams(USHORT indx,
                                    API_MDM_MetadataSet_Handle metadata_handle,
                                    API_MDM_Request_Handle request_handle)
{
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t                            num_filters = 0;
    STATUS                              status = OK;
    SYSTEMLANG_ISO639                   language;
    SYSTEM_STATUS                       sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    uint8_t                             *iso639 = (uint8_t*)TEST_MDMMRDVR2_SYSTEM_LANG_ISO639;
    uint8_t                             *buffer = NULL;
    uint8_t                             cntent_ident;
    uint32_t                            content_count = 0;
    uint8_t                             prefix_str[3] = {0};
    uint8_t                             *content_id;
    uint8_t                             *count;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "Test_MDMMRDVR2_CfgRequestAndFilterParams",
        "[indx][testcase_id]:[%u][%u] ------ Entry", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

    do
    {
        /* Configure Request */
        config_param.config_type = 
                API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
        config_param.config_details.config_params.retrieval_type = 
                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
        config_param.config_details.config_params.retrieval_source =  
                API_MDM_RETRIEVAL_SOURCE_MRDVR;
        config_param.config_details.config_params.metadata_handle = 
                metadata_handle;
        config_param.config_details.config_params.p_dataset_id = NULL;
        config_param.config_details.config_params.user_tag = 1234; /* any value */
        config_param.config_details.config_params.res_callback = 
                Test_MDMMRDVR2_ResponseCallback;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_CfgRequestAndFilterParams", 
            "config_type:[%d], retrieval_type:[%d], retrieval_source:[%d]",
            config_param.config_type,
            config_param.config_details.config_params.retrieval_type,
            config_param.config_details.config_params.retrieval_source));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_CfgRequestAndFilterParams", 
            "APIMdmConfigureRequest - called request_handle:[0x%x], metadata_handle:[0x%x]",
            request_handle, metadata_handle));  

        /* api to configure request */
        mdm_status = APIMdmConfigureRequest(request_handle, 
                                            &config_param);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_CfgRequestAndFilterParams",
                "!!!!! APIMdmConfigureRequest Failed, mdm_status:[0x%x]",
                mdm_status));
            
            status = NOT_OK;
        }

        
        /* Configure Filter */
        num_filters = 2;    /* at present, it is always 2. going forward if required it can be a global variable*/

        /* For Remote Planner */
        if(g_test_mdmmrdvr2_tc_input_params[indx].testcase_id >= MDMMRDVR2_TESTCASE_001 &&
            g_test_mdmmrdvr2_tc_input_params[indx].testcase_id < MDMMRDVR2_TESTCASE_038)
        {
            filter_params[0].config_info.p_config_value = (void *)f_test_mdmmrdvr2_remote_obj;
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_CfgRequestAndFilterParams", 
                "<<<<<REMOTE OBJECT>>>> \n->f_test_mdmmrdvr2_remote_obj:[%s], filter_params[0].config_info.p_config_value:[%s]",
                f_test_mdmmrdvr2_remote_obj, filter_params[0].config_info.p_config_value));  

        }

        /* For Local Planner */
        if(g_test_mdmmrdvr2_tc_input_params[indx].testcase_id >= MDMMRDVR2_TESTCASE_051 &&
            g_test_mdmmrdvr2_tc_input_params[indx].testcase_id < MDMMRDVR2_TESTCASE_088)
        {
            filter_params[0].config_info.p_config_value = (void *)f_test_mdmmrdvr2_local_obj;

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_CfgRequestAndFilterParams", 
                "<<<<<LOCAL OBJECT>>>> \n->f_test_mdmmrdvr2_local_obj:[%s], filter_params[0].config_info.p_config_value:[%s]",
                f_test_mdmmrdvr2_local_obj, filter_params[0].config_info.p_config_value));   

        }

        filter_params[0].filter_type = 
                g_test_mdmmrdvr2_tc_input_params[indx].filter_type[0];
        filter_params[0].config_info.type = API_MDM_SET_TYPE_SET;
        filter_params[0].config_info.num_of_values = 1;

        
        /* language filter */
        sys_status = SYSTEMLANG_MapIso639(iso639, &language);
        if(sys_status != SYSTEMLANG_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_CfgRequestAndFilterParams", 
                "!!!!! SYSTEMLANG_MapIso639 Failed, sys_status:[0x%x]", 
                sys_status));

            status = NOT_OK;
        }
        filter_params[1].filter_type = 
                            g_test_mdmmrdvr2_tc_input_params[indx].filter_type[1];
        filter_params[1].config_info.type = API_MDM_SET_TYPE_SET;
        filter_params[1].config_info.num_of_values = 1;
        filter_params[1].config_info.p_config_value = (void *)&language;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_CfgRequestAndFilterParams", 
            "APIMdmConfigureFilterParams - called, request_handle:[0x%x], num_filters:[%u]",
            request_handle, num_filters));
    
        /* api to configure filter params */
        mdm_status = APIMdmConfigureFilterParams(request_handle, 
                                                num_filters, 
                                                &filter_params[0]);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_CfgRequestAndFilterParams",
                "!!!!! APIMdmConfigureFilterParams Failed, mdm_status:[0x%x]",
                mdm_status));
            
            status = NOT_OK;
        }
    }while(0);

    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMMRDVR2_CfgRequestAndFilterParams",
        "[indx][testcase_id][status]:[%u][%u][%u] ------ Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMRDVR_GetNumDataSetAndHandles
 *
 * Description   : Get MetadataSet and metadata handles
 *
 * Param         : [in]USHORT indx,
 *                 [out]uint32_t *num_contents,
 *                 [out] API_MDM_Object_Handle *metadata_sub_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_GetNumDataSetAndHandles(USHORT indx,
                                    uint32_t *num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        start_index = 0; 
    uint32_t        obj_count = 0;
    STATUS          status = OK;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "Test_MDMMRDVR2_GetNumDataSetAndHandles",
        "[indx][testcase_id]:[%u][%u] ------ Entry", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));
    do
    {       
        /* Get Number of DataSet */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_GetNumDataSetAndHandles", 
            "APIMdmGetNumDataSet - called with metadata_prop_list[0]:[%d], retrieval_type:[%d], g_test_mdmmrdvr2_callbk_response_handle:[0x%x]",
            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_list[0],
            g_test_mdmmrdvr2_tc_input_params[indx].retrieval_type,
            g_test_mdmmrdvr2_callbk_response_handle));

        mdm_status = APIMdmGetNumDataSet(
                g_test_mdmmrdvr2_callbk_response_handle,
                g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_list[0],                
                g_test_mdmmrdvr2_tc_input_params[indx].retrieval_type,
                num_contents);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetNumDataSetAndHandles",
                "!!!!! APIMdmGetNumDataSet Failed, mdm_status:[0x%x]",
                mdm_status));
            
            status = NOT_OK;
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_GetNumDataSetAndHandles", 
            "APIMdmGetNumDataSet,\n->num_contents:[%u]", 
            *num_contents));

        if(*num_contents > 0)
        {
            /* Get Data Set Handles */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetNumDataSetAndHandles", 
                "APIMdmGetDataSetHandles - called with metadata_prop_list[0]:[0x%x], retrieval_type:[%d], g_test_mdmmrdvr2_callbk_response_handle:[0x%x]",
                g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_list[0],
                g_test_mdmmrdvr2_tc_input_params[indx].retrieval_type,
                g_test_mdmmrdvr2_callbk_response_handle));

            mdm_status = APIMdmGetDataSetHandles(
                            g_test_mdmmrdvr2_callbk_response_handle, 
                            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_list[0], 
                            g_test_mdmmrdvr2_tc_input_params[indx].retrieval_type,
                            start_index, 
                            num_contents, 
                            metadata_sub_handle);

            if(mdm_status != API_MDM_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetNumDataSetAndHandles",
                    "!!!!! APIMdmGetDataSetHandles Failed, mdm_status:[0x%x]",
                    mdm_status));
                
                status = NOT_OK;
                break;
            }
#if 1 /* enable for debugging */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetNumDataSetAndHandles", 
                "APIMdmGetDataSetHandles - metadata sub handles are:"));

            for(obj_count = 0; obj_count < *num_contents; obj_count++)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetNumDataSetAndHandles", 
                    "->obj_count:[%u] => &metadata_sub_handle:[0x%x] metadata_sub_handle:[0x%x]\n", 
                    obj_count, &metadata_sub_handle[obj_count],metadata_sub_handle[obj_count]));
            }
#endif
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetNumDataSetAndHandles", 
                "!!!!! number of objects is zero *num_contents:[%u]",
                *num_contents));

            status = NOT_OK;
        }
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMMRDVR2_GetNumDataSetAndHandles",
        "[indx][testcase_id][status]:[%u][%u][%u] ------ Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_RetrieveMetaData
 *
 * Description   : Retrieve metadata for all the properties
 *
 * Param         : [in]USHORT indx,
 *                 [in]uint32_t num_contents,
 *                 [in] API_MDM_Object_Handle *metadata_sub_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_RetrieveMetaData(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    STATUS status = OK;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_RetrieveMetaData",
        "[indx][testcase_id]:[%u][%u] ------ Entry", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

    switch(g_test_mdmmrdvr2_tc_input_params[indx].testcase_id)
    {
        case MDMMRDVR2_TESTCASE_001:/* base content data - remote */
        case MDMMRDVR2_TESTCASE_051:/* base content data - local */
        {
            status = Test_MDMMRDVR2_GetBaseContentData(indx,
                                                    num_contents,
                                                    metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR2_GetBaseContentData Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;

        case MDMMRDVR2_TESTCASE_002: /* pdl asset id - remote */
        case MDMMRDVR2_TESTCASE_003: /* pdl group id - remote */
        case MDMMRDVR2_TESTCASE_004: /* program id - remote */
        case MDMMRDVR2_TESTCASE_052: /* pdl asset id - local */
        case MDMMRDVR2_TESTCASE_053: /* pdl group id - local */
        case MDMMRDVR2_TESTCASE_054: /* program id - local */
        {
            status = Test_MDMMRDVR2_GetMetadataForPropSysLoc(indx,
                                                        num_contents,
                                                        metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR2_GetMetadataForPropSysLoc Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;

        case MDMMRDVR2_TESTCASE_005: /* channel number - remote */
        case MDMMRDVR2_TESTCASE_006: /* recorded duration - remote */
        case MDMMRDVR2_TESTCASE_007: /* recorded exception code - remote */
        case MDMMRDVR2_TESTCASE_008: /* disk estimated size - remote */
        case MDMMRDVR2_TESTCASE_055: /* channel number - local */
        case MDMMRDVR2_TESTCASE_056: /* recorded duration - local */
        case MDMMRDVR2_TESTCASE_057: /* recorded exception code - local */
        case MDMMRDVR2_TESTCASE_058: /* disk estimated size - local */
        {
            status = Test_MDMMRDVR2_GetMetadataForPropInt(indx,
                                                        num_contents,
                                                        metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR2_GetMetadataForPropInt Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;

        case MDMMRDVR2_TESTCASE_009: /* object_id - remote */
        case MDMMRDVR2_TESTCASE_010: /* channel_name - remote */
        case MDMMRDVR2_TESTCASE_011: /* disk_quota_name - remote */
        case MDMMRDVR2_TESTCASE_012: /* signup_crid_info - remote */
        case MDMMRDVR2_TESTCASE_013: /* oppv_opcode - remote */
        case MDMMRDVR2_TESTCASE_035: /* content_uri - remote */
        case MDMMRDVR2_TESTCASE_037: /* synopsis - remote */
        case MDMMRDVR2_TESTCASE_059: /* object_id - local */
        case MDMMRDVR2_TESTCASE_060: /* channel_name - local */
        case MDMMRDVR2_TESTCASE_061: /* disk_quota_name - local */
        case MDMMRDVR2_TESTCASE_062: /* signup_crid_info - local */
        case MDMMRDVR2_TESTCASE_063: /* oppv_opcode - local */
        case MDMMRDVR2_TESTCASE_085: /* content_uri - local */
        case MDMMRDVR2_TESTCASE_087: /* synopsis - local */
        {
            status = Test_MDMMRDVR2_GetMetadataForPropString(indx,
                                                        num_contents,
                                                        metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR2_GetMetadataForPropString Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;

        case MDMMRDVR2_TESTCASE_014: /* restricted_flag - remote */
        case MDMMRDVR2_TESTCASE_015: /* playing_flag - remote */
        case MDMMRDVR2_TESTCASE_016: /* keep_flag - remote */
        case MDMMRDVR2_TESTCASE_017: /* locked_flag - remote */
        case MDMMRDVR2_TESTCASE_018: /* viewed_flag - remote */
        case MDMMRDVR2_TESTCASE_019: /* fully_viewed - remote */  
        case MDMMRDVR2_TESTCASE_064: /* restricted_flag - local */
        case MDMMRDVR2_TESTCASE_065: /* playing_flag - local */
        case MDMMRDVR2_TESTCASE_066: /* keep_flag - local */
        case MDMMRDVR2_TESTCASE_067: /* locked_flag - local */
        case MDMMRDVR2_TESTCASE_068: /* viewed_flag - local */
        case MDMMRDVR2_TESTCASE_069: /* fully_viewed - local */  
        {
            status = Test_MDMMRDVR2_GetMetadataForPropBool(indx,
                                                        num_contents,
                                                        metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR2_GetMetadataForPropBool Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;

        case MDMMRDVR2_TESTCASE_020: /* booking_time - remote */ 
        case MDMMRDVR2_TESTCASE_021: /* recorded_start_date_time - remote */
        case MDMMRDVR2_TESTCASE_070: /* booking_time - local */ 
        case MDMMRDVR2_TESTCASE_071: /* recorded_start_date_time - local */
        {
            status = Test_MDMMRDVR2_GetMetadataForPropDateTime(indx,
                                                        num_contents,
                                                        metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR2_GetMetadataForPropDateTime Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;


        case MDMMRDVR2_TESTCASE_022: /* record_status - remote */
        case MDMMRDVR2_TESTCASE_023: /* content_status - remote */
        case MDMMRDVR2_TESTCASE_024: /* reminder_status - remote */
        case MDMMRDVR2_TESTCASE_025: /* service_type - remote */
        case MDMMRDVR2_TESTCASE_026: /* download_status - remote */
        case MDMMRDVR2_TESTCASE_036: /* pdl content type - remote */
        case MDMMRDVR2_TESTCASE_072: /* record_status - local */
        case MDMMRDVR2_TESTCASE_073: /* content_status - local */
        case MDMMRDVR2_TESTCASE_074: /* reminder_status - local */
        case MDMMRDVR2_TESTCASE_075: /* service_type - local */
        case MDMMRDVR2_TESTCASE_076: /* download_status - local */
        case MDMMRDVR2_TESTCASE_086: /* pdl content type - local */
        {
            status = Test_MDMMRDVR2_GetMetadataForPropEnum(indx,
                                                        num_contents,
                                                        metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR2_GetMetadataForPropEnum Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;
    
        case MDMMRDVR2_TESTCASE_027: /* record_size - remote */
        case MDMMRDVR2_TESTCASE_028: /* last_playback_position - remote */
        case MDMMRDVR2_TESTCASE_077: /* record_size - local */
        case MDMMRDVR2_TESTCASE_078: /* last_playback_position - local */
        {
            status = Test_MDMMRDVR2_GetMetadataForProp64bitData(indx,
                                                        num_contents,
                                                        metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR2_GetMetadataForProp64bitData Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;

        case MDMMRDVR2_TESTCASE_029: /* genre - remote */
        case MDMMRDVR2_TESTCASE_079: /* genre - local */
        {
            status = Test_MDMMRDVR2_GetMetadataForPropGenre(indx,
                                                        num_contents,
                                                        metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR2_GetMetadataForPropGenre Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;

        case MDMMRDVR2_TESTCASE_030: /* purchase_info - remote */
        case MDMMRDVR2_TESTCASE_080: /* purchase_info - local */
        {

            status = Test_MDMMRDVR2_GetMetadataForPropPurchaseInfo(indx,
                                                        num_contents,
                                                        metadata_sub_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR2_GetMetadataForPropPurchaseInfo Failed, status:[0x%x]", 
                    status));
            }           
        }           
        break;
        
        case MDMMRDVR2_TESTCASE_031: /* content_instance - remote */
        case MDMMRDVR2_TESTCASE_081: /* content_instance - local */
        {
            status = Test_MDMMRDVR2_GetMetadataForPropContentInstance(indx,
                                                        num_contents,
                                                        metadata_sub_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR2_GetMetadataForPropContentInstance Failed, status:[0x%x]", 
                    status));
            }           
        }           
        break;
        
        case MDMMRDVR2_TESTCASE_032: /* booking type - remote */
        case MDMMRDVR2_TESTCASE_082: /* booking type - local */
        {

            status = Test_MDMMRDVR2_GetMetadataForPropBookingDetails(indx,
                                                        num_contents,
                                                        metadata_sub_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR2_GetMetadataForPropBookingDetails Failed, status:[0x%x]", 
                    status));
            }           
        }           
        break;
        
        case MDMMRDVR2_TESTCASE_033: /* record details - remote */
        case MDMMRDVR2_TESTCASE_083: /* record details - local */
        {

            status = Test_MDMMRDVR2_GetMetadataForPropRecordDetails(indx,
                                                        num_contents,
                                                        metadata_sub_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR2_GetMetadataForPropRecordDetails Failed, status:[0x%x]", 
                    status));
            }           
        }           
        break;

        case MDMMRDVR2_TESTCASE_034: /* content drm flags - remote */
        case MDMMRDVR2_TESTCASE_084: /* content drm flags - local */
        {

            status = Test_MDMMRDVR2_GetMetadataForPropDrmFlags(indx,
                                                        num_contents,
                                                        metadata_sub_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR2_GetMetadataForPropDrmFlags Failed, status:[0x%x]", 
                    status));
            }           
        }           
        break;
        
        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT,  INS_FILE_LINE,
                "Test_MDMMRDVR2_RetrieveMetaData",
                "!!!!! default case [indx][testcase_id]:[%u][%u]", 
                indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

            status = NOT_OK;
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR2_RetrieveMetaData",
        "[indx][testcase_id][status]:[%u][%u][%u] ------ Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_DestroyAndFreeHandles
 *
 * Description   : Destroy and free the handles
 *
 * Param         : [in]uint32_t testcase_id,
 *                 [in]API_MDM_MetadataSet_Handle metadata_handle,
 *                 [in]API_MDM_Request_Handle request_handle,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_DestroyAndFreeHandles(uint32_t testcase_id,
                                    API_MDM_MetadataSet_Handle metadata_handle,
                                    API_MDM_Request_Handle request_handle)
{
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    STATUS          status = OK; 
    SYSTEM_STATUS   sys_status;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "Test_MDMMRDVR2_DestroyAndFreeHandles",
        "[testcase_id]:[%u]------ Entry", testcase_id));

    /* Free Response */
    if(g_test_mdmmrdvr2_callbk_response_handle != TEST_MDMMRDVR2_INVALID_HANDLE)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_DestroyAndFreeHandles", 
            "APIMdmFreeResponse - called with [g_test_mdmmrdvr2_callbk_response_handle]:[0x%x]",
            g_test_mdmmrdvr2_callbk_response_handle)); 
        mdm_status = APIMdmFreeResponse(g_test_mdmmrdvr2_callbk_response_handle);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_MDMMRDVR2_DestroyAndFreeHandles",
                "!!!!! APIMdmFreeResponse Failed, mdm_status:[0x%x]",
                mdm_status));
            
            status = NOT_OK;        
        }
    }

    /* destroy request */
    if(request_handle != TEST_MDMMRDVR2_INVALID_HANDLE)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_DestroyAndFreeHandles", 
            "APIMdmDestroyRequest - called with [request_handle]:[0x%x]",
            request_handle));
        mdm_status = APIMdmDestroyRequest(request_handle);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_DestroyAndFreeHandles",
                "!!!!! APIMdmDestroyRequest Failed, mdm_status:[0x%x]",
                mdm_status));
            
            status = NOT_OK;
        }
    }

    /* destroy metadataset */
    if(metadata_handle != TEST_MDMMRDVR2_INVALID_HANDLE)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_MDMMRDVR2_DestroyAndFreeHandles",
            "APIMdmDestroyMetaDataSet called with [metadata_handle]:[0x%x]",
            metadata_handle));
        mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_MDMMRDVR2_DestroyAndFreeHandles",
                "!!!!!!APIMdmDestroyMetaDataSet Failed, mdm_status:[0x%x]",
                mdm_status));

            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMMRDVR2_DestroyAndFreeHandles",
        "[testcase_id]:[%u], status:[%u] ------ Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_GetBaseContentData
 *
 * Description   : Retrieve base content data
 *
 * Param         : [in]USHORT indx,
 *                 [in]uint32_t num_contents,
 *                 [in]API_MDM_Object_Handle *metadata_sub_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_GetBaseContentData(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    API_MDM_DATA    *p_data = NULL;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        start_index = 0; 
    uint32_t        content_count = 0;
    STATUS          status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetBaseContentData",
        "[indx]:[%u],[testcase_id]:[%u] ------ Entry", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

    do
    {
        /* Retrieve Metadata Set */        
        p_data = 
            (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetBaseContentData",
                "!!!!! APIMalloc Failed for p_data, p_data is NULL"));

            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));

        for(content_count = 0; content_count < num_contents; content_count++)
        {
            p_data[content_count].metadata_property_type = 
                                        API_MDM_METADATA_BASE_CONTENT_DATA;

            p_data[content_count].request_data_ptr.p_base_content_data = 
                (API_MDM_BASE_CONTENT_DATA*)APIMalloc(sizeof(API_MDM_BASE_CONTENT_DATA));
            if(p_data[content_count].request_data_ptr.p_base_content_data == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetBaseContentData",
                    "!!!!! APIMalloc Failed for content_count:[%u], p_base_content_data is NULL",
                    content_count));

                status = NOT_OK;
                break;      
            }
            memset(p_data[content_count].request_data_ptr.p_base_content_data, 
                    0x00, 
                    sizeof(API_MDM_BASE_CONTENT_DATA));                     
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_GetBaseContentData", 
            "APIMdmRetrieveMetaData - called, &metadata_sub_handle[0]:[0x%x], metadata_sub_handle:[0x%x]",
            &metadata_sub_handle[0], metadata_sub_handle[0]));
        
        /* api to reteive metadata */
        mdm_status = APIMdmRetrieveMetaData(&metadata_sub_handle[0], 
                                            start_index, 
                                            &num_contents, 
                                            p_data);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetBaseContentData",
                "!!!!! APIMdmRetrieveMetaData Failed, mdm_status:[0x%x]",
                mdm_status));

            status = NOT_OK;
            break;
        }

        status = Test_MDMMRDVR2_PrintBaseContentData(p_data,num_contents);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetBaseContentData", 
                "!!!!! Test_MDMMRDVR2_PrintBaseContentData Failed for content_count:[%u]-metadata_sub_handle:[0x%x], status:[%u]",
                content_count, metadata_sub_handle[content_count],
                status));
        }
    }while(0);

     /* free the memories */
    for(content_count = 0; content_count < num_contents; content_count++)
    {
        if(p_data[content_count].request_data_ptr.p_base_content_data != NULL)
        {
            APIFree(p_data[content_count].request_data_ptr.p_base_content_data);
        }
    }       
    if(p_data != NULL)
    {
        APIFree(p_data);
    }
   
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetBaseContentData",
        "[testcase_id][status]:[%u][%u] ------ Exit", 
        g_test_mdmmrdvr2_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_PrintBaseContentData
 *
 * Description   : Print base content data
 *
 * Param         : [in]API_MDM_DATA *p_data,
 *                 [in]uint32_t num_contents,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_PrintBaseContentData(API_MDM_DATA *p_data,
                                                uint32_t num_contents)
{
    SYSTEM_STATUS           sys_status = SYSTEM_STATUS_NOT_OK;
    uint32_t                content_count = 0;
    uint32_t                actual_length = 0;
    uint8_t                 *buffer = NULL;
    STATUS                  status = OK;
    SYSTEMLOCATOR_Handle    sys_locator_handle;
    uint32_t                loc_data[3];
    SYSTEMLOCATOR_Type      locator_type = 0;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_PrintBaseContentData",
        "[num_contents]:[%u] ------ Entry", num_contents));

    do
    {
        buffer = (uint8_t*)APIMalloc(TEST_MDMMRDVR2_BUFFER_SIZE);
        if(buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_PrintBaseContentData",
                "!!!!! APIMalloc Failed for buffer"));

            status = NOT_OK;
            break;
        }           

        for(content_count = 0; content_count < num_contents; content_count++)
        {
            /* content_id*/
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_PrintBaseContentData", 
                "\n->BASE_CONTENT_DATA \n->content_id:[%s], \n->channel_identifier:[%s]", 
                p_data->request_data_ptr.p_base_content_data->content_identifier,
                p_data->request_data_ptr.p_base_content_data->channel_identifier));

            /* title */
            memset(buffer, 0x00, TEST_MDMMRDVR2_BUFFER_SIZE);
            sys_status = SYSTEMSTRING_GetBytes(
                            p_data[content_count].request_data_ptr.p_base_content_data->title,
                            SYSTEMSTRING_ENCODING_UTF8,
                            TEST_MDMMRDVR2_BUFFER_SIZE, 
                            &actual_length,
                            buffer);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_PrintBaseContentData", 
                    "!!!!! SYSTEMSTRING_GetBytes Failed for title, with sys_str_handle:[0x%x], sys_status:[0x%x]",
                    (SYSTEMSTRING_Handle*)p_data[content_count].request_data_ptr.p_base_content_data->title,
                    sys_status));

                status = NOT_OK;
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_PrintBaseContentData", 
                "\n->actual_length:[%u], title:[%s]",
                actual_length, buffer));

            /* parental rating info, broadcast_date_time, duration, video_format, end_availability */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_PrintBaseContentData",
                "\n->parental_rating:[%u],\n->broadcast_date_time:[%u],\n->duration:[%u],\n->video_format:[%d],\n->end_availability:[%u]",
                p_data[content_count].request_data_ptr.p_base_content_data->parental_rating_info.parental_rating,
                p_data[content_count].request_data_ptr.p_base_content_data->broadcast_date_time,
                p_data[content_count].request_data_ptr.p_base_content_data->duration,
                p_data[content_count].request_data_ptr.p_base_content_data->video_format,
                p_data[content_count].request_data_ptr.p_base_content_data->end_availability));

            /* series_id, event_id, content_source, content_type, group_type */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_PrintBaseContentData",
                "\n->series_id:[%u],\n->event_id:[%u],\n->content_source:[%d],\n->content_type:[%d], ,\n->group_type:[%d]",
                p_data[content_count].request_data_ptr.p_base_content_data->series_id,
                p_data[content_count].request_data_ptr.p_base_content_data->event_id,
                p_data[content_count].request_data_ptr.p_base_content_data->content_source,
                p_data[content_count].request_data_ptr.p_base_content_data->content_type,
                p_data[content_count].request_data_ptr.p_base_content_data->group_type));

        }
    }while(0);

    if(buffer != NULL)
    {
        APIFree(buffer);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR2_PrintBaseContentData", "status:[%u] ------ Exit", 
        status));

    return(status);
}


/******************************************************************************
 * Function Name : Test_MDMMRDVR2_GetMetadataForPropSysLoc
 *
 * Description   : Retrieve metadata for system locator properties
 *
 * Param         : [in]USHORT indx,
 *                 [in]uint32_t num_contents,
 *                 [in]API_MDM_Object_Handle *metadata_sub_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_GetMetadataForPropSysLoc(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    API_MDM_DATA            *p_data = NULL;
    API_MDM_STATUS          mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t                start_index = 0;
    uint32_t                obj_count = 0;
    STATUS                  status = OK;
    SYSTEM_STATUS           sys_status = SYSTEM_STATUS_NOT_OK;
    uint8_t                 *buffer = NULL;
    SYSTEMLOCATOR_Handle    sys_locator_handle;
    SYSTEMLOCATOR_Type      locator_type = 0;
    uint32_t                loc_data[1] = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropSysLoc",
        "num_contents:[%u], [indx][testcase_id]:[%u][%u] ------ Entry", 
        num_contents, indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

    do
    {
        /* allocate memory */
        p_data = 
            (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropSysLoc",
                "!!!!! APIMalloc Failed for p_data, p_data is NULL"));
            
            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
                    g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type;

            p_data[obj_count].request_data_ptr.p_extended_content_data = 
                    (uint32_t *)APIMalloc(sizeof(uint32_t));            
            if(p_data[obj_count].request_data_ptr.p_extended_content_data == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForPropSysLoc",
                    "!!!!! APIMalloc Failed for obj_count:[%u], p_extended_content_data is NULL",
                    obj_count));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_extended_content_data, 
                    0x00, 
                    sizeof(uint32_t));                      
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_GetMetadataForPropSysLoc", 
            "APIMdmRetrieveMetaData - called with \n->metadata_prop_type:[%d],\n->start_index:[%u],\n->num_contents:[%u]\n->metadata_sub_handle:[0x%x]",
            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type,
            start_index,
            num_contents,
            metadata_sub_handle));

        /* Api to retrieve metadata */
        mdm_status = APIMdmRetrieveMetaData(metadata_sub_handle, 
                                            start_index, 
                                            &num_contents, 
                                            p_data);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropSysLoc",
                "!!!!! APIMdmRetrieveMetaData Failed, mdm_status:[0x%x]",
                mdm_status));
            
            status = NOT_OK;
            break;
        }

        buffer = (uint8_t*)APIMalloc(TEST_MDMMRDVR2_BUFFER_SIZE);
        if(buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropSysLoc",
                "!!!!! APIMalloc Failed for buffer"));

            status = NOT_OK;
            break;
        }           


        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* print metadata */
            switch(g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type)
            {
                /* pdl asset id */
                case API_MDM_METADATA_PDL_ASSET_ID:
                {
                    sys_locator_handle = *(SYSTEMLOCATOR_Handle *)p_data[obj_count].request_data_ptr.p_extended_content_data;
                    sys_status = SYSTEMLOCATOR_GetIntegerProperty(sys_locator_handle,
                                        SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                        &loc_data[0]);
                    if(sys_status != SYSTEMLOCATOR_STATUS_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                            "Test_MDMMRDVR2_GetMetadataForPropSysLoc",
                            "SYSTEMLOCATOR_GetIntegerProperty Failed sys_status:[0x%x]", 
                            sys_status));
                    
                        status = NOT_OK;
                    }

                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropSysLoc", 
                        "\n->PDL_ASSET_ID for obj_count:[%u]\n->PDL_ASSET_ID:[%u]", 
                        obj_count, loc_data[0]));
                }
                break;

                /* pdl catalogue id */
                case API_MDM_METADATA_PDL_CATALOGUE_ID:
                {
                    memset(buffer, 0x00, TEST_MDMMRDVR2_BUFFER_SIZE);
                    sys_status = SYSTEMLOCATOR_GetStringProperty(
                                    p_data[obj_count].request_data_ptr.p_extended_content_data,
                                    SYSTEMLOCATOR_PROPID_S_URI,
                                    TEST_MDMMRDVR2_BUFFER_SIZE, 
                                    buffer);
                    if(sys_status != SYSTEMLOCATOR_STATUS_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_MDMMRDVR2_GetMetadataForPropSysLoc",
                            "!!!!! SYSTEMLOCATOR_GetStringProperty Failed for PDL_CATALOGUE_ID, sys_status:[0x%x]",
                            (SYSTEMLOCATOR_Handle*)p_data[obj_count].request_data_ptr.p_extended_content_data,
                            sys_status));
                    
                        status = NOT_OK;
                    }                                       
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropSysLoc", 
                        "\n->PDL_CATALOGUE_ID for obj_count:[%u]\n->PDL_CATALOGUE_ID:[%s]", 
                        obj_count, buffer));
                }
                break;

                /* pdl group id */
                case API_MDM_METADATA_PDL_GROUP_ID:
                {
                    memset(buffer, 0x00, TEST_MDMMRDVR2_BUFFER_SIZE);
                    sys_status = SYSTEMLOCATOR_GetStringProperty(
                                    p_data[obj_count].request_data_ptr.p_extended_content_data,
                                    SYSTEMLOCATOR_PROPID_S_URI,
                                    TEST_MDMMRDVR2_BUFFER_SIZE, 
                                    buffer);
                    if(sys_status != SYSTEMLOCATOR_STATUS_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_MDMMRDVR2_GetMetadataForPropSysLoc",
                            "!!!!! SYSTEMLOCATOR_GetStringProperty Failed for PDL_GROUP_ID, sys_status:[0x%x]",
                            (SYSTEMLOCATOR_Handle*)p_data[obj_count].request_data_ptr.p_extended_content_data,
                            sys_status));
                    
                        status = NOT_OK;
                    }                                       
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropSysLoc", 
                        "\n->PDL_GROUP_ID for obj_count:[%u]\n->PDL_GROUP_ID:[%s]", 
                        obj_count, buffer));
                }
                break;

                /* program id */
                case API_MDM_METADATA_PROGRAM_ID:
                {
                    sys_locator_handle = *(SYSTEMLOCATOR_Handle *)p_data[obj_count].request_data_ptr.p_extended_content_data;
                    
                    sys_status = SYSTEMLOCATOR_GetType(sys_locator_handle, &locator_type);
                    if(sys_status != SYSTEMLOCATOR_STATUS_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                            "Test_MDMMRDVR2_GetMetadataForPropSysLoc",
                            "SYSTEMLOCATOR_GetType Failed sys_status:[0x%x]", 
                            sys_status));
                    
                        status = NOT_OK;
                    }
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                        "Test_MDMMRDVR2_GetMetadataForPropSysLoc",
                        "SYSTEMLOCATOR_GetType sys_status:[0x%x], locator_type:[%u]", 
                        sys_status, locator_type));
                    
                    if((sys_status == SYSTEMLOCATOR_STATUS_OK) && 
                        (locator_type == SYSTEMLOCATOR_TYPE_PROGRAMME))
                    {
                        sys_status = SYSTEMLOCATOR_GetIntegerProperty(
                                                sys_locator_handle,
                                                SYSTEMLOCATOR_PROPID_I_EVENT_ID,
                                                &loc_data[0]);
                        if(sys_status != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                                "Test_MDMMRDVR2_GetMetadataForPropSysLoc",
                                "SYSTEMLOCATOR_GetIntegerProperty Failed sys_status:[0x%x]", 
                                sys_status));
                    
                            status = NOT_OK;
                        }
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                            "Test_MDMMRDVR2_GetMetadataForPropSysLoc",
                            "!!!!! sys_status and locator_type condition check failed"));
                    }
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropSysLoc", 
                        "\n->PROGRAM_ID for obj_count:[%u]\n->PROGRAM_ID:[%u]", 
                        obj_count, loc_data[0]));
                }
                break;

                default:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropSysLoc",
                        "\n->!!!!! default case metadata_prop_type:[%d]\n",
                        g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type));
                
                    status = NOT_OK;
                }
                break;
            }
        }
    }while(0);

    /* free memory */
    for(obj_count = 0; obj_count < num_contents; obj_count++)
    {
        if(p_data[obj_count].request_data_ptr.p_extended_content_data != NULL)
        {
            APIFree(p_data[obj_count].request_data_ptr.p_extended_content_data);
        }
    }   
    if(p_data != NULL)
    {
        APIFree(p_data);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropSysLoc",
        "[indx][testcase_id][status]:[%u][%u][%u] ------ Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_GetMetadataForPropInt
 *
 * Description   : Retrieve metadata for integer properties
 *
 * Param         : [in]USHORT indx,
 *                 [in]uint32_t num_contents,
 *                 [in] API_MDM_Object_Handle *metadata_sub_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_GetMetadataForPropInt(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    API_MDM_DATA    *p_data = NULL;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        start_index = 0;
    uint32_t        obj_count = 0;
    STATUS          status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropInt",
        "num_contents:[%u], [indx][testcase_id]:[%u][%u] ------ Entry", 
        num_contents, indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

    do
    {
        /* allocate memory */
        p_data = 
            (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropInt",
                "!!!!! APIMalloc Failed for p_data, p_data is NULL"));
            
            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
                    g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type;

            p_data[obj_count].request_data_ptr.p_extended_content_data = 
                    (uint32_t *)APIMalloc(sizeof(uint32_t));
            if(p_data[obj_count].request_data_ptr.p_extended_content_data == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForPropInt",
                    "!!!!! APIMalloc Failed for obj_count:[%u], p_extended_content_data is NULL",
                    obj_count));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_extended_content_data, 
                    0x00, 
                    sizeof(uint32_t));                      
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_GetMetadataForPropInt", 
            "APIMdmRetrieveMetaData - called with \n->metadata_prop_type:[%d],\n->start_index:[%u],\n->num_contents:[%u]\n->metadata_sub_handle:[0x%x]",
            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type,
            start_index,
            num_contents,
            metadata_sub_handle));

        /* Api to retrieve metadata */
        mdm_status = APIMdmRetrieveMetaData(metadata_sub_handle, 
                                            start_index, 
                                            &num_contents, 
                                            p_data);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropInt",
                "!!!!! APIMdmRetrieveMetaData Failed, mdm_status:[0x%x]",
                mdm_status));
            
            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* print metadata */
            switch(g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type)
            {
                /* channel number */
                case API_MDM_METADATA_CHANNEL_NUMBER:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropInt",
                        "\n->CHANNEL_NUMBER - for obj_count:[%u]\n->CHANNEL_NUMBER:[%u]",
                        obj_count,
                        *(uint32_t *)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* recorded duration */
                case API_MDM_METADATA_RECORDED_DURATION:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropInt",
                        "\n->RECORDED_DURATION - for obj_count:[%u]\n->RECORDED_DURATION:[%u]",
                        obj_count,
                        *(uint32_t *)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* recorded exception code */
                case API_MDM_METADATA_RECORD_EXCEPTION_CODE:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropInt",
                        "\n->RECORD_EXCEPTION_CODE - for obj_count:[%u]\n->RECORD_EXCEPTION_CODE:[%u]",
                        obj_count,
                        *(uint32_t *)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* disk estimated code */
                case API_MDM_METADATA_DISK_ESTIMATED_SIZE:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropInt",
                        "\n->DISK_ESTIMATED_SIZE - for obj_count:[%u]\n->DISK_ESTIMATED_SIZE:[%u]",
                        obj_count,
                        *(uint32_t *)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* download exception code */
                case API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropInt",
                        "\n->DOWNLOAD_EXCEPTION_CODE - for obj_count:[%u]\n->DOWNLOAD_EXCEPTION_CODE:[%u]",
                        obj_count,
                        *(uint32_t *)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* pdl content type */
                case API_MDM_METADATA_PDL_CONTENT_TYPE:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropInt",
                        "\n->PDL_CONTENT_TYPE - for obj_count:[%u]\n->PDL_CONTENT_TYPE:[%u]",
                        obj_count,
                        *(uint32_t *)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                default:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropInt",
                        "\n->!!!!! default case metadata_prop_type:[%d]\n",
                        g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type));

                    status = NOT_OK;
                }
                break;
            }
        }   
    }while(0);

    /* free memory */
    for(obj_count = 0; obj_count < num_contents; obj_count++)
    {
        if(p_data[obj_count].request_data_ptr.p_extended_content_data != NULL)
        {
            APIFree(p_data[obj_count].request_data_ptr.p_extended_content_data);
        }
    }   
    if(p_data != NULL)
    {
        APIFree(p_data);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropInt",
        "[indx][testcase_id][status]:[%u][%u][%u] ------ Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_GetMetadataForPropString
 *
 * Description   : Retrieve metadata for string properties
 *
 * Param         : [in]USHORT indx,
 *                 [in]uint32_t num_contents,
 *                 [in] API_MDM_Object_Handle *metadata_sub_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_GetMetadataForPropString(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    API_MDM_DATA    *p_data = NULL;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    SYSTEM_STATUS   sys_status = SYSTEMSTRING_STATUS_OK;
    uint32_t        start_index = 0;
    uint32_t        actual_length = 0;
    uint32_t        obj_count = 0;
    uint32_t        content_count = 0;
    STATUS          status = OK;
    uint8_t         *buffer = NULL;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropString",
        "num_contents:[%u], [indx][testcase_id]:[%u][%u] ------ Entry", 
        num_contents, indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

    do
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_GetMetadataForPropString", 
            "\n->num_contents:[%u] - for content_count:[%u] with metadata_sub_handle:[0x%x] & metadata_prop_type:[%d]",
            num_contents, content_count, metadata_sub_handle[content_count],
            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type));
        
        /* allocate memory */
        p_data = 
            (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropString",
                "!!!!! APIMalloc Failed for p_data, p_data is NULL"));
            
            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
                        g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type;

            p_data[obj_count].request_data_ptr.p_extended_content_data = 
                (SYSTEMSTRING_Handle *)APIMalloc(sizeof(SYSTEMSTRING_Handle));
            if(p_data[obj_count].request_data_ptr.p_extended_content_data == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForPropString",
                    "!!!!! APIMalloc Failed for obj_count:[%u], p_extended_content_data is NULL",
                    obj_count));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_extended_content_data, 
                    0x00, 
                    sizeof(SYSTEMSTRING_Handle));                       
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_GetMetadataForPropString", 
            "APIMdmRetrieveMetaData - called with \n->metadata_prop_type:[%d],\n->start_index:[%u],\n->num_contents:[%u]\n->metadata_sub_handle:[0x%x]",
            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type,
            start_index,
            num_contents,
            metadata_sub_handle));
        
        /* Api to retrieve metadata */          
        mdm_status = APIMdmRetrieveMetaData(metadata_sub_handle, 
                                            start_index, 
                                            &num_contents, 
                                            p_data);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropString",
                "!!!!! APIMdmRetrieveMetaData Failed, mdm_status:[0x%x]",
                mdm_status));
            
            status = NOT_OK;
            break;
        }

        /* allocate memory */
        buffer = (uint8_t*)APIMalloc(TEST_MDMMRDVR2_BUFFER_SIZE);
        if(buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropString",
                "!!!!! APIMalloc Failed for buffer"));
            
            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            memset(buffer, 0x00, TEST_MDMMRDVR2_BUFFER_SIZE);

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropString",
                "SYSTEMSTRING_GetBytes called with sys str handle:[0x%x]",
                (SYSTEMSTRING_Handle*)p_data[obj_count].request_data_ptr.p_extended_content_data));
            sys_status = SYSTEMSTRING_GetBytes(
                            *(SYSTEMSTRING_Handle*)(p_data[obj_count].request_data_ptr.p_extended_content_data),
                            SYSTEMSTRING_ENCODING_UTF8,
                            TEST_MDMMRDVR2_BUFFER_SIZE,
                            &actual_length,
                            buffer);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForPropString", 
                    "!!!!! SYSTEMSTRING_GetBytes Failed, sys_status:[0x%x]",
                    sys_status));
                
                status = NOT_OK;
            }

            /* print meta data */
            switch(g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type)
            {
                /* object_id */
                case API_MDM_METADATA_OBJECT_ID:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropString",
                        "\n->OBJECT_ID - for obj_count:[%u]\n->actual_length:[%u] ->OBJECT_ID:[%s]",
                        obj_count, actual_length, buffer)); 
                }
                break;

                /* channel_name */
                case API_MDM_METADATA_CHANNEL_NAME:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropString",
                        "\n->CHANNEL_NAME - for obj_count:[%u]\n->actual_length:[%u] ->CHANNEL_NAME:[%s]",
                        obj_count, actual_length, buffer)); 
                }
                break;

                /* disk_quota_name */
                case API_MDM_METADATA_DISK_QUOTA_NAME:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropString",
                        "\n->DISK_QUOTA_NAME - for obj_count:[%u]\n->actual_length:[%u] ->DISK_QUOTA_NAME:[%s]",
                        obj_count, actual_length, buffer)); 
                }
                break;

                /* signup_crid_info */
                case API_MDM_METADATA_SIGNUP_CRID_INFO:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropString",
                        "\n->SIGNUP_CRID_INFO - for obj_count:[%u]\n->actual_length:[%u] ->SIGNUP_CRID_INFO:[%s]",
                        obj_count, actual_length, buffer)); 
                }
                break;

                /* oppv_opcode */
                case API_MDM_METADATA_OPPV_OPCODE:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropString",
                        "\n->OPPV_OPCODE - for obj_count:[%u]\n->actual_length:[%u] ->OPPV_OPCODE:[%s]",
                        obj_count, actual_length, buffer)); 
                }
                break;

                /* content_uri */
                case API_MDM_METADATA_CONTENT_URI:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropString",
                        "\n->CONTENT_URI - for obj_count:[%u]\n->actual_length:[%u] ->CONTENT_URI:[%s]",
                        obj_count, actual_length, buffer)); 
                }
                break;

                /* synopsis */
                case API_MDM_METADATA_SYNOPSIS:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropString",
                        "\n->SYNOPSIS - for obj_count:[%u]\n->actual_length:[%u] ->SYNOPSIS:[%s]",
                        obj_count, actual_length, buffer)); 
                }
                break;

                /* long synopsis */
                case API_MDM_METADATA_LONG_SYNOPSIS:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropString",
                        "\n->LONG_SYNOPSIS - for obj_count:[%u]\n->actual_length:[%u] ->LONG_SYNOPSIS:[%s]",
                        obj_count, actual_length, buffer)); 
                }
                break;

                default:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropString",
                        "!!!!! default case metadata_prop_type:[%d]\n",
                        g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type)); 

                    status = NOT_OK;
                }
                break;
            }
        }
    }while(0);

    /* free memory */
    if(buffer != NULL)
    {
        APIFree(buffer);
    }
    for(obj_count = 0; obj_count < num_contents; obj_count++)
    {
        if(p_data[obj_count].request_data_ptr.p_extended_content_data != NULL)
        {
            APIFree(p_data[obj_count].request_data_ptr.p_extended_content_data);
        }
    }   
    if(p_data != NULL)
    {
        APIFree(p_data);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropString",
        "[indx][testcase_id][status]:[%u][%u][%u] ------ Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_GetMetadataForPropBool
 *
 * Description   : Retrieve metadata for bool properties
 *
 * Param         : [in]USHORT indx,
 *                 [in]uint32_t num_contents,
 *                 [in] API_MDM_Object_Handle *metadata_sub_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_GetMetadataForPropBool(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    API_MDM_DATA    *p_data = NULL;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        start_index = 0;
    uint32_t        obj_count = 0;
    STATUS          status = OK;

    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropBool",
        "num_contents:[%u], [indx][testcase_id]:[%u][%u] ------ Entry", 
        num_contents, indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

    do
    {
        /* allocate memory */
        p_data = 
            (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropBool",
                "!!!!! APIMalloc Failed for p_data, p_data is NULL"));
            
            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
                        g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type;

            p_data[obj_count].request_data_ptr.p_extended_content_data = 
                (CMDC_API_Boolean_Type_t *)APIMalloc(sizeof(CMDC_API_Boolean_Type_t));
            if(p_data[obj_count].request_data_ptr.p_extended_content_data == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForPropBool",
                    "!!!!! APIMalloc Failed for obj_count:[%u], p_extended_content_data is NULL",
                    obj_count));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_extended_content_data, 
                    0x00, 
                    sizeof(CMDC_API_Boolean_Type_t));                       
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_GetMetadataForPropBool", 
            "APIMdmRetrieveMetaData - called with \n->metadata_prop_type:[%d],\n->start_index:[%u],\n->num_contents:[%u]\n->metadata_sub_handle:[0x%x]",
            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type,
            start_index,
            num_contents,
            metadata_sub_handle));
        
        /* Api to retrieve metadata */
        mdm_status = APIMdmRetrieveMetaData(metadata_sub_handle, 
                                            start_index, 
                                            &num_contents, 
                                            p_data);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropBool",
                "!!!!! APIMdmRetrieveMetaData Failed, mdm_status:[0x%x]",
                mdm_status));

            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* print metadata */
            switch(g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type)
            {
                /* restricted_flag */
                case API_MDM_METADATA_RESTRICTED_FLAG:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropBool",
                        "\n->RESTRICTED_FLAG - for obj_count:[%u]\n->RESTRICTED_FLAG:[%d]",
                        obj_count,
                        *(CMDC_API_Boolean_Type_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* playing_flag */
                case API_MDM_METADATA_PLAYING_FLAG:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropBool",
                        "\n->PLAYING_FLAG - for obj_count:[%u]\n->PLAYING_FLAG:[%d]",
                        obj_count,
                        *(CMDC_API_Boolean_Type_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* keep_flag */
                case API_MDM_METADATA_KEEP_FLAG:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropBool",
                        "\n->KEEP_FLAG - for obj_count:[%u]\n->KEEP_FLAG:[%d]",
                        obj_count,
                        *(CMDC_API_Boolean_Type_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* locked_flag */
                case API_MDM_METADATA_LOCKED_FLAG:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropBool",
                        "\n->LOCKED_FLAG - for obj_count:[%u]\n->LOCKED_FLAG:[%d]",
                        obj_count,
                        *(CMDC_API_Boolean_Type_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* viewed_flag */
                case API_MDM_METADATA_VIEWED_FLAG:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropBool",
                        "\n->VIEWED_FLAG - for obj_count:[%u]\n->VIEWED_FLAG:[%d]",
                        obj_count,
                        *(CMDC_API_Boolean_Type_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* fully_viewed */
                case API_MDM_METADATA_IS_FULLY_VIEWED:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropBool",
                        "\n->IS_FULLY_VIEWED - for obj_count:[%u]\n->IS_FULLY_VIEWED:[%d]",
                        obj_count,
                        *(CMDC_API_Boolean_Type_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* playback_available_status */
                case API_MDM_METADATA_PLAYBACK_AVAILABLE_STATUS:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropBool",
                        "\n->PLAYBACK_AVAILABLE_STATUS - for obj_count:[%u]\n->PLAYBACK_AVAILABLE_STATUS:[%d]",
                        obj_count,
                        *(CMDC_API_Boolean_Type_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                default:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropBool",
                        "\n->!!!!! default case metadata_prop_type:[%d]\n",
                        g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type)); 

                    status = NOT_OK;
                }
                break;
            }
        }
    }while(0);

    /* free memory */
    for(obj_count = 0; obj_count < num_contents; obj_count++)
    {
        if(p_data[obj_count].request_data_ptr.p_extended_content_data != NULL)
        {
            APIFree(p_data[obj_count].request_data_ptr.p_extended_content_data);
        }
    }   
    if(p_data != NULL)
    {
        APIFree(p_data);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropBool",
        "[indx][testcase_id][status]:[%u][%u][%u] ------ Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_GetMetadataForPropDateTime
 *
 * Description   : Retrieve metadata for system_datetime properties 
 *
 * Param         : [in]USHORT indx,
 *                 [in]uint32_t num_contents,
 *                 [in] API_MDM_Object_Handle *metadata_sub_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_GetMetadataForPropDateTime(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    API_MDM_DATA    *p_data = NULL;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        start_index = 0;
    uint32_t        obj_count = 0;
    STATUS          status = OK;

    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropDateTime",
        "num_contents:[%u], [indx][testcase_id]:[%u][%u] ------ Entry", 
        num_contents, indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

    do
    {
        /* allocate memory */
        p_data = 
            (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropDateTime",
                "!!!!! APIMalloc Failed for p_data, p_data is NULL"));
            
            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
                        g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type;

            p_data[obj_count].request_data_ptr.p_extended_content_data = 
                (SYSTEMTIME_TIMEDATE *)APIMalloc(sizeof(SYSTEMTIME_TIMEDATE));
            if(p_data[obj_count].request_data_ptr.p_extended_content_data == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForPropDateTime",
                    "!!!!! APIMalloc Failed for obj_count:[%u], p_extended_content_data is NULL",
                    obj_count));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_extended_content_data, 
                    0x00, 
                    sizeof(SYSTEMTIME_TIMEDATE));                       
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_GetMetadataForPropDateTime", 
            "APIMdmRetrieveMetaData - called with \n->metadata_prop_type:[%d],\n->start_index:[%u],\n->num_contents:[%u]\n->metadata_sub_handle:[0x%x]",
            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type,
            start_index,
            num_contents,
            metadata_sub_handle));

        /* Api to retrieve metadata */
        mdm_status = APIMdmRetrieveMetaData(metadata_sub_handle, 
                                            start_index, 
                                            &num_contents, 
                                            p_data);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropDateTime",
                "!!!!! APIMdmRetrieveMetaData Failed, mdm_status:[0x%x]",
                mdm_status));

            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* print metadata */
            switch(g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type)
            {
                /* booking_time */
                case API_MDM_METADATA_BOOKING_TIME:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropDateTime",
                        "\n->BOOKING_TIME - for obj_count:[%u]\n->BOOKING_TIME:[%u]",
                        obj_count,
                        *(SYSTEMTIME_TIMEDATE*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* recorded_start_date_time */
                case API_MDM_METADATA_RECORDED_START_DATE_TIME:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropDateTime",
                        "\n->RECORDED_START_DATE_TIME - for obj_count:[%u]\n->RECORDED_START_DATE_TIME:[%u]",
                        obj_count,
                        *(SYSTEMTIME_TIMEDATE*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                default:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropDateTime",
                        "\n->!!!!! default case metadata_prop_type:[%d]\n",
                        g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type)); 

                    status = NOT_OK;
                }
                break;
            }
        }
    }while(0);

    /* free memory */
    for(obj_count = 0; obj_count < num_contents; obj_count++)
    {
        if(p_data[obj_count].request_data_ptr.p_extended_content_data != NULL)
        {
            APIFree(p_data[obj_count].request_data_ptr.p_extended_content_data);
        }
    }   
    if(p_data != NULL)
    {
        APIFree(p_data);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropDateTime",
        "[indx][testcase_id][status]:[%u][%u][%u] ------ Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_GetMetadataForPropEnum
 *
 * Description   : Retrieve metadata for properties with enum data
 *
 * Param         : [in]USHORT indx,
 *                 [in]uint32_t *num_contents,
 *                 [in] API_MDM_Object_Handle *metadata_sub_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_GetMetadataForPropEnum(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    API_MDM_DATA    *p_data = NULL;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        start_index = 0;
    uint32_t        obj_count = 0;
    STATUS          status = OK;

    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropEnum",
        "num_contents:[%u], [indx][testcase_id]:[%u][%u] ------ Entry", 
        num_contents, indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

    do
    {
        /* allocate memory */
        p_data = 
            (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropEnum",
                "!!!!! APIMalloc Failed for p_data, p_data is NULL"));
            
            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
                        g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type;

            p_data[obj_count].request_data_ptr.p_extended_content_data = 
                (uint32_t *)APIMalloc(sizeof(uint32_t));
            if(p_data[obj_count].request_data_ptr.p_extended_content_data == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForPropEnum",
                    "!!!!! APIMalloc Failed for obj_count:[%u], p_extended_content_data is NULL",
                    obj_count));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_extended_content_data, 
                    0x00, 
                    sizeof(uint32_t));                      
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_GetMetadataForPropEnum", 
            "APIMdmRetrieveMetaData - called with \n->metadata_prop_type:[%d],\n->start_index:[%u],\n->num_contents:[%u]\n->metadata_sub_handle:[0x%x]",
            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type,
            start_index,
            num_contents,
            metadata_sub_handle));

        /* Api to retrieve metadata */
        mdm_status = APIMdmRetrieveMetaData(metadata_sub_handle, 
                                            start_index, 
                                            &num_contents, 
                                            p_data);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropEnum",
                "!!!!! APIMdmRetrieveMetaData Failed, mdm_status:[0x%x]",
                mdm_status));

            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* print metadata */
            switch(g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type)
            {
                /* record_status */
                case API_MDM_METADATA_RECORD_STATUS:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropEnum",
                        "\n->RECORD_STATUS - for obj_count:[%u]\n->RECORD_STATUS:[%u]",
                        obj_count,
                        *(uint32_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* content_status */
                case API_MDM_METADATA_CONTENT_STATUS:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropEnum",
                        "\n->CONTENT_STATUS - for obj_count:[%u]\n->CONTENT_STATUS:[%u]",
                        obj_count,
                        *(uint32_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* reminder_status */
                case API_MDM_METADATA_REMINDER_STATUS:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropEnum",
                        "\n->REMINDER_STATUS - for obj_count:[%u]\n->REMINDER_STATUS:[%u]",
                        obj_count,
                        *(uint32_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* service_type */
                case API_MDM_METADATA_SERVICE_TYPE:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropEnum",
                        "\n->SERVICE_TYPE - for obj_count:[%u]\n->SERVICE_TYPE:[%u]",
                        obj_count,
                        *(uint32_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* download_status */
                case API_MDM_METADATA_DOWNLOAD_STATUS:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropEnum",
                        "\n->DOWNLOAD_STATUS - for obj_count:[%u]\n->DOWNLOAD_STATUS:[%u]",
                        obj_count,
                        *(uint32_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* pdl_content_type */
                case API_MDM_METADATA_PDL_CONTENT_TYPE:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropEnum",
                        "\n->PDL_CONTENT_TYPE - for obj_count:[%u]\n->PDL_CONTENT_TYPE:[%u]",
                        obj_count,
                        *(uint32_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                default:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropEnum",
                        "\n->!!!!! default case metadata_prop_type:[%d]\n",
                        g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type)); 

                    status = NOT_OK;
                }
                break;
            }
        }   
    }while(0);

    /* free memory */
    for(obj_count = 0; obj_count < num_contents; obj_count++)
    {
        if(p_data[obj_count].request_data_ptr.p_extended_content_data != NULL)
        {
            APIFree(p_data[obj_count].request_data_ptr.p_extended_content_data);
        }
    }   
    if(p_data != NULL)
    {
        APIFree(p_data);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropEnum",
        "[indx][testcase_id][status]:[%u][%u][%u] ------ Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_GetMetadataForProp64bitData
 *
 * Description   : Retrieve metadata for properties with 64 bit data
 *
 * Param         : [in]USHORT indx,
 *                 [in]uint32_t num_contents,
 *                 [in] API_MDM_Object_Handle *metadata_sub_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_GetMetadataForProp64bitData(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    API_MDM_DATA    *p_data = NULL;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        start_index = 0;
    uint32_t        obj_count = 0;
    uint32_t        msb = 0;
    uint32_t        lsb = 0;
    STATUS          status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForProp64bitData",
        "num_contents:[%u], [indx][testcase_id]:[%u][%u] ------ Entry", 
        num_contents, indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

    do
    {
        /* allocate memory */
        p_data = 
            (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForProp64bitData",
                "!!!!! APIMalloc Failed for p_data, p_data is NULL"));
            
            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
                        g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type;

            p_data[obj_count].request_data_ptr.p_extended_content_data = 
                (xuint64_t *)APIMalloc(sizeof(xuint64_t));
            if(p_data[obj_count].request_data_ptr.p_extended_content_data == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForProp64bitData",
                    "!!!!! APIMalloc Failed for obj_count:[%u], p_extended_content_data is NULL",
                    obj_count));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_extended_content_data, 
                    0x00, 
                    sizeof(xuint64_t));                     
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_GetMetadataForProp64bitData", 
            "APIMdmRetrieveMetaData - called with \n->metadata_prop_type:[%d],\n->start_index:[%u],\n->num_contents:[%u]\n->metadata_sub_handle:[0x%x]",
            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type,
            start_index,
            num_contents,
            metadata_sub_handle));
        
        /* Api to retrieve metadata */
        mdm_status = APIMdmRetrieveMetaData(metadata_sub_handle, 
                                            start_index, 
                                            &num_contents, 
                                            p_data);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForProp64bitData",
                "!!!!! APIMdmRetrieveMetaData Failed, mdm_status:[0x%x]",
                mdm_status));

            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* print meta data */
            switch(g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type)
            {
                /* record size */
                case API_MDM_METADATA_RECORD_SIZE:
                {
                    msb = 0; lsb = 0;
                    msb = xuint64_t_high((xuint64_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data));
                    lsb = xuint64_t_low((xuint64_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data));
                    
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForProp64bitData", 
                        "\n->RECORD_SIZE - for obj_count:[%u]\n->RECORD_SIZE-[msb][lsb]:[0x%x][0x%x]",
                        obj_count, msb, lsb));
                }
                break;

                /* last_playback_position */
                case API_MDM_METADATA_LAST_PLAYBACK_POSITION:
                {
                    msb = 0; lsb = 0;
                    msb = xuint64_t_high((xuint64_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data));
                    lsb = xuint64_t_low((xuint64_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data));
                    
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForProp64bitData", 
                        "\n->LAST_PLAYBACK_POSITION - for obj_count:[%u]\n->LAST_PLAYBACK_POSITION-[msb][lsb]:[0x%x][0x%x]",
                        obj_count, msb, lsb));
                }
                break;

                default:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForProp64bitData",
                        "!!!!! default case metadata_prop_type:[%d]\n",
                        g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type));

                    status = NOT_OK;
                }
                break;
            }
        }
    }while(0);

    /* free memory */
    for(obj_count = 0; obj_count < num_contents; obj_count++)
    {
        if(p_data[obj_count].request_data_ptr.p_extended_content_data != NULL)
        {
            APIFree(p_data[obj_count].request_data_ptr.p_extended_content_data);
        }
    }   
    if(p_data != NULL)
    {
        APIFree(p_data);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForProp64bitData",
        "[indx][testcase_id][status]:[%u][%u][%u] ------ Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_GetMetadataForPropGenre
 *
 * Description   : Retrieve metadata for genre and sub genre
 *
 * Param         : [in]USHORT indx,
 *                 [in]uint32_t num_contents,
 *                 [in] API_MDM_Object_Handle *metadata_sub_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_GetMetadataForPropGenre(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    STATUS          status = OK;
    API_MDM_DATA    *p_data = NULL;
    uint32_t        start_index = 0;
    uint8_t         *buffer = NULL;
    SYSTEM_STATUS   sys_status = SYSTEMSTRING_STATUS_OK;
    uint32_t        actual_length = 0;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        obj_count = 0;
    uint32_t        content_count = 0;
    bool            is_free_mem = false; /* to check memory freed or not */

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropGenre",
        "num_contents:[%u], [indx][testcase_id]:[%u][%u] ------ Entry", 
        num_contents, indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

    do
    {           
        /* allocate memory */
        p_data = (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropGenre",
                "!!!!! APIMalloc FAILED, p_data is NULL"));

            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type;
            
            p_data[obj_count].request_data_ptr.p_content_genre = 
                (API_MDM_CONTENT_GENRE_DETAILS*)APIMalloc(sizeof(API_MDM_CONTENT_GENRE_DETAILS));
            if(p_data[obj_count].request_data_ptr.p_content_genre == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForPropGenre",
                    "!!!!! APIMalloc FAILED for obj_count:[%u], p_content_genre is NULL",
                    obj_count));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_content_genre, 
                    0x00, 
                    sizeof(API_MDM_CONTENT_GENRE_DETAILS));                     
        }

        /* make is_free_mem false in case if any below api's fail for second loop */
        is_free_mem = false;

        start_index = 0;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_GetMetadataForPropGenre", 
            "APIMdmRetrieveMetaData - called for content_count:[%u] with \n->metadata_sub_handle:[0x%x],\n->start_index:[%u],\n->num_contents:[%u]",
            content_count, metadata_sub_handle[content_count],
            start_index, num_contents));
        
        /* Api to retrieve metadata */
        mdm_status = APIMdmRetrieveMetaData(&metadata_sub_handle[content_count], 
                                            start_index, 
                                            &num_contents, 
                                            p_data);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropGenre",
                "!!!!! APIMdmRetrieveMetaData Failed for content_count:[%u], mdm_status:[0x%x]",
                content_count, mdm_status));

            status = NOT_OK;
            break;
        }

        buffer = (uint8_t*)APIMalloc(TEST_MDMMRDVR2_BUFFER_SIZE);
        if(buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropGenre ",
                "!!!!! APIMalloc Failed for content_count:[%u] for buffer",
                content_count));
            
            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* genre name */
            if(p_data[obj_count].request_data_ptr.p_content_genre->genre_name != NULL)
            {
                memset(buffer, 0x00, TEST_MDMMRDVR2_BUFFER_SIZE);
                sys_status = SYSTEMSTRING_GetBytes(
                                    p_data[obj_count].request_data_ptr.p_content_genre->genre_name,
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    TEST_MDMMRDVR2_BUFFER_SIZE,
                                    &actual_length,
                                    buffer);
                if(sys_status != SYSTEMSTRING_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_GetMetadataForPropGenre", 
                        "!!!!! SYSTEMSTRING_GetBytes Failed for genre_name, with sys_str_handle:[0x%x], sys_status:[0x%x]",
                        (SYSTEMSTRING_Handle*)p_data[obj_count].request_data_ptr.p_content_genre->genre_name,
                        sys_status));
                    
                    status = NOT_OK;
                }
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForPropGenre",
                    "\n->GENRE_LIST - for content_count:[%u] for obj_count:[%u]\n-> actual_length:[%u], genre_name:[%s]",
                    content_count, obj_count, actual_length, buffer));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForPropGenre",
                    "\n->GENRE_LIST - sys_str handle is NULL genre_name currently not supported by MDM"));
            }

            /* genre & sub-genre */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropGenre",
                "\n->genre:[%u],\n->sub_genre[%u]",
                p_data[obj_count].request_data_ptr.p_content_genre->genre,
                p_data[obj_count].request_data_ptr.p_content_genre->sub_genre));        
        }

        /* free memory */
        if(buffer != NULL)
        {
            APIFree(buffer);
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            if(p_data[obj_count].request_data_ptr.p_content_genre != NULL)
            {
                APIFree(p_data[obj_count].request_data_ptr.p_content_genre);
            }
        }
        if(p_data != NULL)
        {
            APIFree(p_data);
        } 

        is_free_mem = true;
        
    }while(0);

    /* free memory, if not done before */
    for(obj_count = 0; obj_count < num_contents; obj_count++)
    {
        if((p_data[obj_count].request_data_ptr.p_content_genre != NULL) && 
            (is_free_mem != true))
        {
            APIFree(p_data[obj_count].request_data_ptr.p_content_genre);
        }
    }
    if((p_data != NULL) && (is_free_mem != true))
    {
        APIFree(p_data);
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropGenre",
        "[indx][testcase_id][status]:[%u][%u][%u] ------ Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id,status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_GetMetadataForPropPurchaseInfo
 *
 * Description   : Retrieve metadata for purchase info
 *
 * Param         : [in]USHORT indx,
 *                 [in]uint32_t num_contents,
 *                 [in] API_MDM_Object_Handle *metadata_sub_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_GetMetadataForPropPurchaseInfo(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    STATUS          status = OK;
    API_MDM_DATA    *p_data = NULL;
    uint32_t        start_index = 0;
    uint8_t         *buffer = NULL;
    SYSTEM_STATUS   sys_status = SYSTEMSTRING_STATUS_OK;
    uint32_t        actual_length = 0;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        obj_count = 0;
    uint32_t        content_count = 0;
    bool            is_free_mem = false; /* to check memory freed or not */

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropPurchaseInfo",
        "num_contents:[%u], [indx][testcase_id]:[%u][%u] ------ Entry", 
        num_contents, indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

    do
    {           
        /* allocate memory */
        p_data = (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropPurchaseInfo",
                "!!!!! APIMalloc FAILED p_data is NULL"));

            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type;
            
            p_data[obj_count].request_data_ptr.p_purchase_info = 
                (API_MDM_PURCHASE_INFO_DETAILS*)APIMalloc(sizeof(API_MDM_PURCHASE_INFO_DETAILS));
            if(p_data[obj_count].request_data_ptr.p_purchase_info == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForPropPurchaseInfo",
                    "!!!!! APIMalloc FAILED  for obj_count:[%u] p_purchase_info is NULL",
                    obj_count));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_purchase_info, 
                    0x00, 
                    sizeof(API_MDM_PURCHASE_INFO_DETAILS));                     
        }

        /* make is_free_mem false in case if any below api's fail for second loop */
        is_free_mem = false;

        start_index = 0;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_GetMetadataForPropPurchaseInfo", 
            "APIMdmRetrieveMetaData - called for content_count:[%u] with \n->metadata_sub_handle:[0x%x],\n->start_index:[%u],\n->num_contents:[%u]",
            content_count, metadata_sub_handle[content_count],
            start_index, num_contents));
        
        /* Api to retrieve metadata */
        mdm_status = APIMdmRetrieveMetaData(&metadata_sub_handle[content_count], 
                                            start_index, 
                                            &num_contents, 
                                            p_data);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropPurchaseInfo",
                "!!!!! APIMdmRetrieveMetaData Failed for content_count:[%u], mdm_status:[0x%x]",
                content_count, mdm_status));

            status = NOT_OK;
            break;
        }

        buffer = (uint8_t*)APIMalloc(TEST_MDMMRDVR2_BUFFER_SIZE);
        if(buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropPurchaseInfo ",
                "!!!!! APIMalloc Failed for buffer"));
            
            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* purchase_packet */
            memset(buffer, 0x00, TEST_MDMMRDVR2_BUFFER_SIZE);
            sys_status = SYSTEMSTRING_GetBytes(
                                p_data[obj_count].request_data_ptr.p_purchase_info->purchase_packet,
                                SYSTEMSTRING_ENCODING_UTF8,
                                TEST_MDMMRDVR2_BUFFER_SIZE,
                                &actual_length,
                                buffer);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForPropPurchaseInfo", 
                    "!!!!! SYSTEMSTRING_GetBytes Failed for purchase_packet, with sys_str_handle:[0x%x], sys_status:[0x%x]",
                    (SYSTEMSTRING_Handle*)p_data[obj_count].request_data_ptr.p_purchase_info->purchase_packet,
                    sys_status));
                
                status = NOT_OK;
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropPurchaseInfo",
                "\n->PURCHASE_INFO - for obj_count:[%u]\n-> actual_length:[%u], purchase_packet:[%s]",
                obj_count, actual_length, buffer));
            
            /* is_purchase_packet_valid */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropPurchaseInfo",
                "\n->is_purchase_packet_valid:[%d]",
                p_data[obj_count].request_data_ptr.p_purchase_info->is_purchase_packet_valid));
        }

        /* free memory */
        if(buffer != NULL)
        {
            APIFree(buffer);
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            if(p_data[obj_count].request_data_ptr.p_purchase_info != NULL)
            {
                APIFree(p_data[obj_count].request_data_ptr.p_purchase_info);
            }
        }
        if(p_data != NULL)
        {
            APIFree(p_data);
        } 

        is_free_mem = true;
        
    }while(0);

    /* free memory, if not done before */
    for(obj_count = 0; obj_count < num_contents; obj_count++)
    {
        if((p_data[obj_count].request_data_ptr.p_purchase_info != NULL) && 
            (is_free_mem != true))
        {
            APIFree(p_data[obj_count].request_data_ptr.p_purchase_info);
        }
    }
    if((p_data != NULL) && (is_free_mem != true))
    {
        APIFree(p_data);
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropPurchaseInfo",
        "[indx][testcase_id][status]:[%u][%u][%u] ------ Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id,status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_GetMetadataForPropContentInstance
 *
 * Description   : Retrieve metadata for Content Instance
 *
 * Param         : [in]USHORT indx,
 *                 [in]uint32_t num_contents,
 *                 [in] API_MDM_Object_Handle *metadata_sub_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_GetMetadataForPropContentInstance(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    STATUS          status = OK;
    API_MDM_DATA    *p_data = NULL;
    uint32_t        start_index = 0;
    uint8_t         *buffer = NULL;
    SYSTEM_STATUS   sys_status = SYSTEMSTRING_STATUS_OK;
    uint32_t        actual_length = 0;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        obj_count = 0;
    uint32_t        content_count = 0;
    bool            is_free_mem = false; /* to check memory freed or not */
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropContentInstance",
        "num_contents:[%u], [indx][testcase_id]:[%u][%u] ------ Entry", 
        num_contents, indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

    do
    {           
        /* allocate memory */
        p_data = (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropContentInstance",
                "!!!!! APIMalloc FAILED p_data is NULL"));

            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type;
            
            p_data[obj_count].request_data_ptr.p_content_instance = 
                (API_MDM_CONTENT_INSTANCE_DELIVERY*)APIMalloc(sizeof(API_MDM_CONTENT_INSTANCE_DELIVERY));
            if(p_data[obj_count].request_data_ptr.p_content_instance == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForPropContentInstance",
                    "!!!!! APIMalloc FAILED for obj_count:[%u] p_content_instance is NULL",
                    obj_count));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_content_instance, 
                    0x00, 
                    sizeof(API_MDM_CONTENT_INSTANCE_DELIVERY));                     
        }

        /* make is_free_mem false in case if any below api's fail for second loop */
        is_free_mem = false;

        start_index = 0;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_GetMetadataForPropContentInstance", 
            "APIMdmRetrieveMetaData - called for content_count:[%u] with \n->metadata_sub_handle:[0x%x],\n->start_index:[%u],\n->num_contents:[%u]",
            content_count, metadata_sub_handle[content_count],
            start_index, num_contents));
        
        /* Api to retrieve metadata */
        mdm_status = APIMdmRetrieveMetaData(&metadata_sub_handle[content_count], 
                                            start_index, 
                                            &num_contents, 
                                            p_data);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropContentInstance",
                "!!!!! APIMdmRetrieveMetaData Failed for content_count:[%u], mdm_status:[0x%x]",
                content_count, mdm_status));

            status = NOT_OK;
            break;
        }

        buffer = (uint8_t*)APIMalloc(TEST_MDMMRDVR2_BUFFER_SIZE);
        if(buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropContentInstance ",
                "!!!!! APIMalloc Failed for buffer"));
            
            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* uri */
            memset(buffer, 0x00, TEST_MDMMRDVR2_BUFFER_SIZE);
            sys_status = SYSTEMSTRING_GetBytes(
                                p_data[obj_count].request_data_ptr.p_content_instance->uri,
                                SYSTEMSTRING_ENCODING_UTF8,
                                TEST_MDMMRDVR2_BUFFER_SIZE,
                                &actual_length,
                                buffer);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForPropContentInstance", 
                    "!!!!! SYSTEMSTRING_GetBytes Failed for uri, with sys_str_handle:[0x%x], sys_status:[0x%x]",
                    (SYSTEMSTRING_Handle*)p_data[obj_count].request_data_ptr.p_content_instance->uri,
                    sys_status));
                
                status = NOT_OK;
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropContentInstance",
                "\n->CONTENT_INSTANCE_DELIVERY - for obj_count:[%u]\n-> actual_length:[%u], uri:[%s]",
                obj_count, actual_length, buffer));
        }

        /* free memory */
        if(buffer != NULL)
        {
            APIFree(buffer);
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            if(p_data[obj_count].request_data_ptr.p_content_instance != NULL)
            {
                APIFree(p_data[obj_count].request_data_ptr.p_content_instance);
            }
        }
        if(p_data != NULL)
        {
            APIFree(p_data);
        } 

        is_free_mem = true;
        
    }while(0);

    /* free memory, if not done before */
    for(obj_count = 0; obj_count < num_contents; obj_count++)
    {
        if((p_data[obj_count].request_data_ptr.p_content_instance != NULL) && 
            (is_free_mem != true))
        {
            APIFree(p_data[obj_count].request_data_ptr.p_content_instance);
        }
    }
    if((p_data != NULL) && (is_free_mem != true))
    {
        APIFree(p_data);
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropContentInstance",
        "[indx][testcase_id][status]:[%u][%u][%u] ------ Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id,status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_GetMetadataForPropBookingDetails
 *
 * Description   : Retrieve metadata for booking details
 *
 * Param         : [in]USHORT indx,
 *                 [in]uint32_t num_contents,
 *                 [in] API_MDM_Object_Handle *metadata_sub_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_GetMetadataForPropBookingDetails(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    STATUS          status = OK;
    API_MDM_DATA    *p_data = NULL;
    uint32_t        start_index = 0;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        obj_count = 0;
    uint32_t        content_count = 0;
    bool            is_free_mem = false; /* to check memory freed or not */

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropBookingDetails",
        "num_contents:[%u], [indx][testcase_id]:[%u][%u] ------ Entry", 
        num_contents, indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

    do
    {           
        /* allocate memory */
        p_data = (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropBookingDetails",
                "!!!!! APIMalloc FAILED , p_data is NULL"));

            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type;
            
            p_data[obj_count].request_data_ptr.p_booking_details = 
                (API_MDM_BOOKING_DETAILS*)APIMalloc(sizeof(API_MDM_BOOKING_DETAILS));
            if(p_data[obj_count].request_data_ptr.p_booking_details == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForPropBookingDetails",
                    "!!!!! APIMalloc FAILED for obj_count:[%u] p_booking_details is NULL",
                    obj_count));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_booking_details, 
                    0x00, 
                    sizeof(API_MDM_BOOKING_DETAILS));                     
        }

        /* make is_free_mem false in case if any below api's fail for second loop */
        is_free_mem = false;

        start_index = 0;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_GetMetadataForPropBookingDetails", 
            "APIMdmRetrieveMetaData - called for content_count:[%u] with \n->metadata_sub_handle:[0x%x],\n->start_index:[%u],\n->num_contents:[%u]",
            content_count, metadata_sub_handle[content_count],
            start_index, num_contents));

        /* retrieve metadata */
        mdm_status = APIMdmRetrieveMetaData(&metadata_sub_handle[content_count], 
                                            start_index, 
                                            &num_contents, 
                                            p_data);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropBookingDetails",
               "!!!!! APIMdmRetrieveMetaData Failed for content_count:[%u], mdm_status:[0x%x]",
                content_count, mdm_status));

            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {           
            /* booking_type,  base_type, booking_source */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropBookingDetails",
                "\n->BOOKING_DETAILS, \n->booking_type:[%d],\n->base_type:[%d],\n->booking_source:[%d]",
                p_data[obj_count].request_data_ptr.p_booking_details->booking_type,
                p_data[obj_count].request_data_ptr.p_booking_details->base_type,
                p_data[obj_count].request_data_ptr.p_booking_details->booking_source));
        }

        /* free memory */
        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            if(p_data[obj_count].request_data_ptr.p_booking_details != NULL)
            {
                APIFree(p_data[obj_count].request_data_ptr.p_booking_details);
            }
        }
        if(p_data != NULL)
        {
            APIFree(p_data);
        } 

        is_free_mem = true;
        
    }while(0);

    /* free memory, if not done before */
    for(obj_count = 0; obj_count < num_contents; obj_count++)
    {
        if((p_data[obj_count].request_data_ptr.p_booking_details != NULL) && 
            (is_free_mem != true))
        {
            APIFree(p_data[obj_count].request_data_ptr.p_booking_details);
        }
    }
    if((p_data != NULL) && (is_free_mem != true))
    {
        APIFree(p_data);
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropBookingDetails",
        "[indx][testcase_id][status]:[%u][%u][%u] ------ Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id,status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_GetMetadataForPropRecordDetails
 *
 * Description   : Retrieve metadata for record details
 *
 * Param         : [in]USHORT indx,
 *                 [in]uint32_t num_contents,
 *                 [in] API_MDM_Object_Handle *metadata_sub_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_GetMetadataForPropRecordDetails(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    STATUS          status = OK;
    API_MDM_DATA    *p_data = NULL;
    uint32_t        start_index = 0;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        obj_count = 0;
    uint32_t        content_count = 0;
    bool            is_free_mem = false; /* to check memory freed or not */

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropRecordDetails",
        "num_contents:[%u], [indx][testcase_id]:[%u][%u] ------ Entry", 
        num_contents, indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

    do
    {           
        /* allocate memory */
        p_data = (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropRecordDetails",
                "!!!!! APIMalloc FAILED p_data is NULL"));

            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type;
            
            p_data[obj_count].request_data_ptr.p_record_details = 
                (API_MDM_RECORD_DETAILS*)APIMalloc(sizeof(API_MDM_RECORD_DETAILS));
            if(p_data[obj_count].request_data_ptr.p_record_details == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForPropRecordDetails",
                    "!!!!! APIMalloc FAILED for obj_count:[%u] p_record_details is NULL",
                    obj_count));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_record_details, 
                    0x00, 
                    sizeof(API_MDM_RECORD_DETAILS));                     
        }

        /* make is_free_mem false in case if any below api's fail for second loop */
        is_free_mem = false;

        start_index = 0;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_GetMetadataForPropRecordDetails", 
            "APIMdmRetrieveMetaData - called for content_count:[%u] with \n->metadata_sub_handle:[0x%x],\n->start_index:[%u],\n->num_contents:[%u]",
            content_count, metadata_sub_handle[content_count],
            start_index, num_contents));

        /* Api to retrieve metadata */
        mdm_status = APIMdmRetrieveMetaData(&metadata_sub_handle[content_count], 
                                            start_index, 
                                            &num_contents, 
                                            p_data);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropRecordDetails",
                "!!!!! APIMdmRetrieveMetaData Failed for content_count:[%u], mdm_status:[0x%x]",
                content_count, mdm_status));

            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {           
            /* record_status,  content_status */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropRecordDetails",
                "\n->RECORD_DETAILS, \n->record_status:[%d], \n->content_status:[%d]",
                p_data[obj_count].request_data_ptr.p_record_details->record_status,
                p_data[obj_count].request_data_ptr.p_record_details->content_status));
        }

        /* free memory */
        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            if(p_data[obj_count].request_data_ptr.p_record_details != NULL)
            {
                APIFree(p_data[obj_count].request_data_ptr.p_record_details);
            }
        }
        if(p_data != NULL)
        {
            APIFree(p_data);
        } 

        is_free_mem = true;
        
    }while(0);

    /* free memory if not done before */
    for(obj_count = 0; obj_count < num_contents; obj_count++)
    {
        if((p_data[obj_count].request_data_ptr.p_record_details != NULL) && 
            (is_free_mem != true))
        {
            APIFree(p_data[obj_count].request_data_ptr.p_record_details);
        }
    }
    if((p_data != NULL) && (is_free_mem != true))
    {
        APIFree(p_data);
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropRecordDetails",
        "[indx][testcase_id][status]:[%u][%u][%u] ------ Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id,status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_GetMetadataForPropDrmFlags
 *
 * Description   : Retrieve metadata for drm flags
 *
 * Param         : [in]USHORT indx,
 *                 [in]uint32_t num_contents,
 *                 [in] API_MDM_Object_Handle *metadata_sub_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_GetMetadataForPropDrmFlags(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    STATUS          status = OK;
    API_MDM_DATA    *p_data = NULL;
    uint32_t        start_index = 0;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        obj_count = 0;
    uint32_t        content_count = 0;
    bool            is_free_mem = false; /* to check memory freed or not */

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropDrmFlags",
        "num_contents:[%u], [indx][testcase_id]:[%u][%u] ------ Entry", 
        num_contents, indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));

    do
    {           
        /* allocate memory */
        p_data = (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropDrmFlags",
                "!!!!! APIMalloc FAILED p_data is NULL"));

            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
            g_test_mdmmrdvr2_tc_input_params[indx].metadata_prop_type;
            
            p_data[obj_count].request_data_ptr.p_content_drm_flags = 
                (API_MDM_CONTENT_DRM_FLAGS*)APIMalloc(sizeof(API_MDM_CONTENT_DRM_FLAGS));
            if(p_data[obj_count].request_data_ptr.p_content_drm_flags == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_GetMetadataForPropDrmFlags",
                    "!!!!! APIMalloc FAILED for obj_count:[%u] p_content_drm_flags is NULL",
                    obj_count));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_content_drm_flags, 
                    0x00, 
                    sizeof(API_MDM_CONTENT_DRM_FLAGS));                     
        }

        /* make is_free_mem false in case if any below api's fail for second loop */
        is_free_mem = false;

        start_index = 0;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_GetMetadataForPropDrmFlags", 
            "APIMdmRetrieveMetaData - called for content_count:[%u] with \n->metadata_sub_handle:[0x%x],\n->start_index:[%u],\n->num_contents:[%u]",
            content_count, metadata_sub_handle[content_count],
            start_index, num_contents));

        /* Api to retrieve metadata */
        mdm_status = APIMdmRetrieveMetaData(&metadata_sub_handle[content_count], 
                                            start_index, 
                                            &num_contents, 
                                            p_data);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropDrmFlags",
                "!!!!! APIMdmRetrieveMetaData Failed for content_count:[%u], mdm_status:[0x%x]",
                content_count, mdm_status));

            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {           
            /* is_ippv, is_oppv */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_GetMetadataForPropDrmFlags",
                "\n->DRM_FLAGS, \n->is_ippv:[%d], \n->is_oppv:[%d]",
                p_data[obj_count].request_data_ptr.p_content_drm_flags->is_ippv,
                p_data[obj_count].request_data_ptr.p_content_drm_flags->is_oppv));
        }

        /* free memory */
        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            if(p_data[obj_count].request_data_ptr.p_content_drm_flags != NULL)
            {
                APIFree(p_data[obj_count].request_data_ptr.p_content_drm_flags);
            }
        }
        if(p_data != NULL)
        {
            APIFree(p_data);
        } 

        is_free_mem = true;
        
    }while(0);

    /* free memory, if not done before */
    for(obj_count = 0; obj_count < num_contents; obj_count++)
    {
        if((p_data[obj_count].request_data_ptr.p_content_drm_flags != NULL) && 
            (is_free_mem != true))
        {
            APIFree(p_data[obj_count].request_data_ptr.p_content_drm_flags);
        }
    }
    if((p_data != NULL) && (is_free_mem != true))
    {
        APIFree(p_data);
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR2_GetMetadataForPropDrmFlags",
        "[indx][testcase_id][status]:[%u][%u][%u] ------ Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id,status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_SearchContentIdentifier  
 *
 * Description   : To provide search operation to retrieve content_identifer 
 *
 *                  [Steps]:
 *                   1) Create a Parameter Bag by calling GSA_PARAMMGR_API_ParameterBagCreate()
 *                   2) Set values to Parameter bag by calling GSA_PARAMMGR_API_ParameterBagSetParameter(), 
 *                      with param_bag = handle value got from step1 for search configuration,
 *                   3) perfrom search by calling GSA_API_SearchStart()
 *                   4) get search result count by calling GSA_API_SearchGetResultCount()
 *                   5) retrive the search result by calling GSA_API_SearchRetrieveResults()
 *                   6) close search by calling GSA_API_SearchClose() with search handle got from step3
 *                   7) destroy param bag by calling GSA_PARAMMGR_API_ParameterBagDestroy() 
 *                      with param bag handle got from step1
 *
 * Param         : [in]USHORT indx, to read diff values from g_test_gsamrdvr_search_ip_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_SearchContentIdentifier(USHORT indx)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_MDMMRDVR2_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_MDMMRDVR2_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    GSA_DVR_BOOKING_INFO_LIST   booking_list;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_SearchContentIdentifier", "--Entry"));
    
    /* Initialize the TC validation flags to default values */
    f_test_mdmmrdvr2_search_start_flag = false;
    f_test_mdmmrdvr2_search_retrieve_result_flag = false;
    f_test_mdmmrdvr2_search_close_flag = false;
 
    do
    {       
         /* Create parambag handle, configure search params and set parambag for search */
         status = Test_MDMMRDVR2_CreateAndSetParams(indx,
         											&param_bag_handle,
				                                    param_bag,
				                                    search_cfg,
				                                    &booking_list,
				                                    sys_str_handle);
        if(status != OK)
        {
            break;
        }

        /* user ctx for search start */
        f_test_mdmmrdvr2_tc_user_ctx.testcase_id = g_test_mdmmrdvr2_tc_input_params[indx].testcase_id;
        f_test_mdmmrdvr2_tc_user_ctx.exptd_status = GSA_SEARCH_STATUS_COMPLETE;

        user_ctx = (GSA_USER_COOKIE)&f_test_mdmmrdvr2_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_SearchContentIdentifier", 
            "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_MDMMRDVR2_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchContentIdentifier", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_SearchContentIdentifier", 
            "CoreDroidSemPend for search start called")); 
		
        CoreDroidSemPend(TEST_MDMMRDVR2_SEM_OS_TIME_OUT);

        /* If search has failed, no need to proceed further */
        if(f_test_mdmmrdvr2_search_start_flag == false)
        {   
            status = NOT_OK;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_SearchContentIdentifier", 
            "GSA_API_SearchStart, search_handle:[0x%x]", 
            search_handle));        

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_SearchContentIdentifier", 
            "GSA_API_SearchGetResultCount called, search_handle:[0x%x]", 
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchContentIdentifier", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_SearchContentIdentifier", 
            "search get result count, result_count:[%u]", 
            result_count));

        if(result_count > 0)
        {
            /* on retrieve results server is giving only 10 results. Server limitation */  
            if(result_count >= TEST_MDMMRDVR2_RESULTS_PER_PAGE)
            {
                result_count = TEST_MDMMRDVR2_RESULTS_PER_PAGE;
            }

            /* user ctx for search retrieve result */
            f_test_mdmmrdvr2_tc_user_ctx.testcase_id = 
                    g_test_mdmmrdvr2_tc_input_params[indx].testcase_id;
            f_test_mdmmrdvr2_tc_user_ctx.exptd_status = 
                    GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS;
            f_test_mdmmrdvr2_tc_user_ctx.received_result_count = result_count; 
            f_test_mdmmrdvr2_tc_user_ctx.sys_str_handle = sys_str_handle;
            
            user_ctx = (GSA_USER_COOKIE)&f_test_mdmmrdvr2_tc_user_ctx;
            
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchContentIdentifier", 
                "GSA_API_SearchRetrieveResults called, search_handle:[0x%x]", 
                search_handle));      
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_MDMMRDVR2_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_SearchContentIdentifier", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                status = NOT_OK;
            
                break;
            }
            
            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchContentIdentifier", 
                "CoreDroidSemPend for search restrieval called"));   
			
            CoreDroidSemPend(TEST_MDMMRDVR2_SEM_OS_TIME_OUT);    

            /* If retrieve has failed, no need to proceed further */    
            if(f_test_mdmmrdvr2_search_retrieve_result_flag == false)
            {   
                status = NOT_OK;
                break;
            }
        }     
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchContentIdentifier", 
                "search get result count is ZERO"));
            f_test_mdmmrdvr2_search_retrieve_result_flag = false;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_SearchContentIdentifier", 
            "Test_MDMMRDVR2_CloseAndDestroyHandles called"));        
        status = Test_MDMMRDVR2_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    search_handle,
                                                    param_bag_handle);
        if(status != OK)
        {
            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_MDMMRDVR2_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_MDMMRDVR2_PARAMETER_BAG_INVALID_HANDLE;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_SearchContentIdentifier", 
            "Test_MDMMRDVR2_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_MDMMRDVR2_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    search_handle,
                                                    param_bag_handle);
        if(destroy_status != OK)
        {
            /* do nothing */
        }   
    }

    /* free allocated memory */
    if(search_cfg != NULL)
    {
        APIFree(search_cfg);
    }
    if(param_bag != NULL)
    {
        APIFree(param_bag);
    }
    if(booking_list.booking_info_list != NULL) 
    {
        APIFree(booking_list.booking_info_list);
    }


    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_MDMMRDVR2_SearchContentIdentifier", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u]",
        indx,
        g_test_mdmmrdvr2_tc_input_params[indx].testcase_id,
        f_test_mdmmrdvr2_search_start_flag,
        f_test_mdmmrdvr2_search_retrieve_result_flag,
        f_test_mdmmrdvr2_search_close_flag,
        status));

    if( (f_test_mdmmrdvr2_search_start_flag == true) &&
        (f_test_mdmmrdvr2_search_retrieve_result_flag == true) &&
        (f_test_mdmmrdvr2_search_close_flag == true) &&
        (status == OK))
    {
		status = OK;
	}
    else
    {
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR2_SearchContentIdentifier", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_CreateAndSetParams
 *
 * Description   : Create parambag, configure the search  paramters and set paramater 
 to perfrom 
 *                 search operation with indx.
 *
 * Param         : [in]GSA_PARAMETER_BAG           *param_bag_handle,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]GSA_SEARCH_CONFIGURATIONS   *search_cfg,
 *                 [in]GSA_DVR_BOOKING_INFO_LIST   *booking_list,
 *                 [in]SYSTEMSTRING_Handle         sys_str_handle
 * 
 * Return        :  STATUS, OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_CreateAndSetParams(USHORT indx,
                                GSA_PARAMETER_BAG           *param_bag_handle,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                GSA_SEARCH_CONFIGURATIONS   *search_cfg,
                                GSA_DVR_BOOKING_INFO_LIST   *booking_list,
                                SYSTEMSTRING_Handle         sys_str_handle)
{
    STATUS                      status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
       "Test_MDMMRDVR2_CreateAndSetParams","Entry--"));

    do
    {
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_CreateAndSetParams", 
            "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreateEx(param_bag_handle, 
                                                    GSA_PARAMBAG_TYPE_REQUEST);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_CreateAndSetParams", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_CreateAndSetParams", 
            "GSA_PARAMMGR_API_ParameterBagCreate, param_bag_handle:[0x%x]",
            *param_bag_handle));  
        
        /* configure the search params */
        search_cfg  = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag   = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(2 * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_CreateAndSetParams", 
                "<<<<< APIMalloc for search_cfg/param_cfg is NULL, FAILED >>>>>, [search_cfg][param_bag] - sizeof[%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER))); 
            break;
        } 
        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, (2 * sizeof(GSA_PARAMETER_BAG_PARAMETER)));


        booking_list->booking_info_list = (GSA_DVR_BOOKING_INFO *)APIMalloc(1 * sizeof(GSA_DVR_BOOKING_INFO));
        if(booking_list->booking_info_list == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_CreateAndSetParams", 
                "<<<<< APIMalloc for booking_list.booking_info_list is NULL, FAILED >>>>>"));
            break;  
        }
        memset(booking_list->booking_info_list, 0x00, (1 * sizeof(GSA_DVR_BOOKING_INFO)));


        /* set param bag */
        status = Test_MDMMRDVR2_SetSearchParams(indx,
        										sys_str_handle,
                                                search_cfg,
                                                param_bag,
                                                booking_list);        
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_CreateAndSetParams", 
                "<<<<< Test parameter bag set param FAILED >>>>>, status:[%u]", 
                status));

            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_CreateAndSetParams", 
            "GSA_PARAMMGR_API_ParameterBagSetParameter called with param_bag_handle:[0x%x]", 
            *param_bag_handle));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(*param_bag_handle,
                                                                param_bag,
                                                                2);
        
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_CreateAndSetParams", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
        status = OK;    
        
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
       "Test_MDMMRDVR2_CreateAndSetParams",
       "status = [%u] --Exit--",
       status));
       
    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_SetSearchParams
 *
 * Description   : MDM MRDVR search param configuration for basic search to list 
 *                 all shared recorded contents from the planner.
 *
 * Param         : [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 *                 [in]GSA_DVR_BOOKING_INFO_LIST *booking_list
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_SetSearchParams(USHORT indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                GSA_DVR_BOOKING_INFO_LIST *booking_list)
{
    STATUS status = OK;
    uint8_t booking_info_ct = 0;
    uint8_t *search_string = "dummy"; 
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_SetSearchParams", "--Entry"));

    if((search_cfg != NULL) && (param_bag != NULL) && (booking_list != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->source_list.num_sources             = 1;
        search_cfg->max_results_req                     = 25;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_MDMMRDVR2_TIME_OUT_LIMIT;
        search_cfg->search_lang                         = GSA_SEARCH_ISO639_ENGLISH;      
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        if((strcmp(search_string,(uint8_t *)"dummy" ) == 0))
        {
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
        }
        else
        {
            search_cfg->search_string_info.string_fields    = 
					GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        }
        search_cfg->is_collapse_disabled		= true;
        search_cfg->lang_handle 				= *(SYSTEMLANG_ISO639_ENGLISH);
        search_cfg->search_type                 = GSA_SEARCH_TYPE_NORMAL_SEARCH; 

        /* Mandatory param GSA_PARAM_TYPE_SEARCH_CONFIGURATION */
        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = GSA_SEARCH_SOURCE_DVR;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        param_bag[1].type           = GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST;
        param_bag[1].sources        = GSA_SEARCH_SOURCE_DVR;
        param_bag[1].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity       = GSA_PARAMETER_VALID;

        booking_list->nb_values = 1;
        //booking_list->booking_info_list[0].booking_type = GSA_DVR_BOOKING_TYPE_RECORDING;
        booking_list->booking_info_list[0].booking_type = 
        			g_test_mdmmrdvr2_tc_input_params[indx].booking_type;
        booking_list->booking_info_list[0].booking_mode = 
					GSA_DVR_BOOKING_MODE_EVENT_BASE;
        booking_list->booking_info_list[0].booking_source = 
					GSA_DVR_BOOKING_SOURCE_USER;
        booking_list->booking_info_list[0].content_status = 
					GSA_DVR_CONTENT_STATUS_ALL_CONTENT;
        booking_list->booking_info_list[0].status.record_status = 
					GSA_DVR_RECORD_STATUS_COMPLETED; 
        
        param_bag[1].data.aggr_data.pData = booking_list;
        param_bag[1].data.aggr_data.data_len = ((booking_list->nb_values * sizeof(GSA_DVR_BOOKING_INFO)) + 
                                              		(sizeof(booking_list->nb_values)));    
    }   
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_MDMMRDVR2_SetSearchParams", 
            "<<<<< invalid params for search_cfg, param_bag & booking_list >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_SetSearchParams", "[status]:[%u]--Exit",
 		status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_SearchStartCallbck  
 *
 * Description   : Callback function to search start api, test case validation 
 *                 flag is made true if configured status and callback status
 *                 are same.  
 *
 * Param         : [in] GSA_OPERATION_HANDLE op_handle
 *                 [in] GSA_SEARCH_STATUS search_status 
 *                 [in] GSA_PARAMETER_BAG param_bag
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
void Test_MDMMRDVR2_SearchStartCallbck(GSA_OPERATION_HANDLE op_handle,
                                GSA_SEARCH_STATUS search_status, 
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx)
{
    TEST_MDMMRDVR2_USER_CTX_DATA * testcase_user_ctx;

    param_bag = param_bag; /* PC Lint 715 */
    testcase_user_ctx = (TEST_MDMMRDVR2_USER_CTX_DATA *)user_ctx;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_SearchStartCallbck", 
        "[tc_id][expted_st][actual_st]::[%u][%u][%d], op_handle:[0x%x] --Entry",
        testcase_user_ctx->testcase_id, 
        testcase_user_ctx->exptd_status,
        search_status, op_handle));

    switch(search_status)
    {
        case GSA_SEARCH_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchStartCallbck", 
                "GSA_SEARCH_STATUS_UNDEF"));
        }
        break;

        case GSA_SEARCH_STATUS_INITIATED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchStartCallbck", 
                "GSA_SEARCH_STATUS_INITIATED"));
        }
        break;

        case GSA_SEARCH_STATUS_IN_PROGRESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchStartCallbck", 
                "GSA_SEARCH_STATUS_IN_PROGRESS"));
        }
        break;

        case GSA_SEARCH_STATUS_COMPLETE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchStartCallbck", 
                "GSA_SEARCH_STATUS_COMPLETE"));         
        }
        break;

        case GSA_SEARCH_STATUS_INTERRUPTED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchStartCallbck", 
                "GSA_SEARCH_STATUS_INTERRUPTED"));
        }
        break;

        case GSA_SEARCH_STATUS_TIMEOUT_STOPPED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchStartCallbck", 
                "GSA_SEARCH_STATUS_TIMEOUT_STOPPED"));
        }
        break;

        case GSA_SEARCH_STATUS_TIMEOUT_STOP_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchStartCallbck", 
                "GSA_SEARCH_STATUS_TIMEOUT_STOP_FAILED"));
        }
        break;

        case GSA_SEARCH_STATUS_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchStartCallbck", 
                "GSA_SEARCH_STATUS_FAILED"));
        }
        break;

        case GSA_SEARCH_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchStartCallbck", 
                "GSA_SEARCH_STATUS_LAST_VALUE"));
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchStartCallbck", 
                "<<<<< default case >>>>>"));
        }
        break;
    }


    if(search_status == (GSA_SEARCH_STATUS)testcase_user_ctx->exptd_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_SearchStartCallbck", 
            "<<<<< tc_id:[%u] search start SUCCESSFUL >>>>>",
            testcase_user_ctx->testcase_id));

        f_test_mdmmrdvr2_search_start_flag = true;
        
        /* post semaphore */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_SearchStartCallbck", 
            "CoreDroidSemPost called on searchstart"));
        CoreDroidSemPost();
    }
    else
    {
        /* do not consider initiated and progress status */
        if( (search_status == GSA_SEARCH_STATUS_INITIATED) ||
            (search_status == GSA_SEARCH_STATUS_IN_PROGRESS)
          )
        {
            /* do nothing */
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchStartCallbck", 
                "<<<<< tc_id:[%u] search start FAILED >>>>>",
                testcase_user_ctx->testcase_id));

            /* post semaphore */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchStartCallbck", 
                "CoreDroidSemPost called on searchstart"));
            CoreDroidSemPost();
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR2_SearchStartCallbck", "tc_id:[%u] --Exit",
        testcase_user_ctx->testcase_id));   
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_SearchRetrieveResultsCallbck  
 *
 * Description   : Callback function to search retrieve result api, test case  
 *                 validation flag is made true if configured status and 
 *                 callback status are same.  
 *
 * Param         : [in] GSA_OPERATION_HANDLE search_handle
 *                 [in] GSA_RESULT_SYSTEM_DLIST result_list 
 *                 [in] GSA_SEARCH_RESULT_RETRIEVAL_STATUS status
 *                 [in] uint32_t start_indx
 *                 [in] uint32_t nb_elem
 *                 [in] GSA_PARAMETER_BAG param_bag
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
 void Test_MDMMRDVR2_SearchRetrieveResultsCallbck(
                                GSA_OPERATION_HANDLE search_handle,
                                GSA_RESULT_SYSTEM_DLIST result_list,
                                GSA_SEARCH_RESULT_RETRIEVAL_STATUS status,
                                uint32_t start_indx,
                                uint32_t nb_elem,
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx)
{
    SYSTEM_STATUS               sys_status = NOT_OK;
    uint32_t                    node_count = 0;
    SYSTEMUTIL_DLIST_ListNode_t node;
    GSA_RESULT_ELEM             * node_data = NULL;
    TEST_MDMMRDVR2_USER_CTX_DATA * testcase_user_ctx;

    testcase_user_ctx = (TEST_MDMMRDVR2_USER_CTX_DATA *)user_ctx;
    start_indx = start_indx; /* PC Lint 715 */
    param_bag = param_bag; /* PC Lint 715 */
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_SearchRetrieveResultsCallbck",  /* BB: update debug logs properly - check and update in all place */
        "[tc_id][expted_st][actual_st]::[%u][%u][%d], [user_ctx_rslt_ct - nb_elem]::[%u-%u], search_handle:[0x%x]--Entry",
        testcase_user_ctx->testcase_id, 
        testcase_user_ctx->exptd_status, status, 
        testcase_user_ctx->received_result_count, nb_elem,
        search_handle));

    switch(status)
    {
        case GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                "GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF"));
        }
        break;
        
        case GSA_SEARCH_RESULT_RETRIEVAL_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                "GSA_SEARCH_RESULT_RETRIEVAL_FAILED"));
        }
        break;

        case GSA_SEARCH_RESULT_RETRIEVAL_INSUFFICIENT_RESULTS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                "GSA_SEARCH_RESULT_RETRIEVAL_INSUFFICIENT_RESULTS"));
        }
        break;

        case GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchRetrieveResultsCallbck for", 
                "GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS"));
        }
        break;

        case GSA_SEARCH_RESULT_RETRIEVAL_INCOMPLETE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                "GSA_SEARCH_RESULT_RETRIEVAL_INCOMPLETE"));
        }
        break;
        
        case GSA_SEARCH_RESULT_RETRIEVAL_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                "GSA_SEARCH_RESULT_RETRIEVAL_STATUS_LAST_VALUE"));
        }
        break;

        default :
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                "<<<<< default case >>>>>"));
        }
        break;  
    }

    if(testcase_user_ctx->exptd_status == (uint32_t)status)
    {
        do
        {
            /* get the number of nodes from SYSTEM DLIST */
            sys_status = SYSTEMUTIL_DLIST_Count(result_list, &f_test_mdmmrdvr2_content_count);

            printf("\n============================ RESULT LIST DATA START ============================\n");

			DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                "SYSTEMUTIL_DLIST_Count, result_list:[0x%x], f_test_mdmmrdvr2_content_count:[%u], sys_status:[0x%x]", 
                result_list, f_test_mdmmrdvr2_content_count, sys_status));


            /* memory allocation for remote object */
            f_test_mdmmrdvr2_remote_obj = (uint8_t *)APIMalloc(sizeof(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN) 
            								* (f_test_mdmmrdvr2_content_count));
            if(f_test_mdmmrdvr2_remote_obj == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                    "<<<<< APIMalloc for f_test_mdmmrdvr2_remote_obj is NULL, FAILED >>>>>"));
                break;  
            }
            memset(f_test_mdmmrdvr2_remote_obj, 0x00, (sizeof(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN) 
						* (f_test_mdmmrdvr2_content_count)));


            /* memory allocation for local object */
            f_test_mdmmrdvr2_local_obj = (uint8_t *)APIMalloc(sizeof(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN) 
            								* (f_test_mdmmrdvr2_content_count));
            if(f_test_mdmmrdvr2_local_obj == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                    "<<<<< APIMalloc for f_test_mdmmrdvr2_local_obj is NULL, FAILED >>>>>"));
                break;  
            }
            memset(f_test_mdmmrdvr2_local_obj, 0x00, (sizeof(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN) 
						* (f_test_mdmmrdvr2_content_count)));


            for(node_count = 0; 
					node_count < f_test_mdmmrdvr2_content_count; 
						node_count++)
            {
                /* get the node */
                node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                
                sys_status = SYSTEMUTIL_DLIST_RemoveFirst(result_list, &node);
                if(sys_status != SYSTEMUTIL_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                        "<<<<< SYSTEMUTIL_DLIST_RemoveFirst FAILED >>>>>, sys_status:[0x%x]",
                        sys_status));
                }

                printf("\n---------------------------- NODE DATA START ----------------------------\n");
            
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                    "SYSTEMUTIL_DLIST_RemoveFirst, f_test_mdmmrdvr2_content_count:[%u], node_count:[%u], node:[0x%x]",
                    f_test_mdmmrdvr2_content_count, node_count, node));               


                /* get the data items associated with node */
                node_data = (GSA_RESULT_ELEM *)SYSTEMUTIL_DLIST_NodeGet(node);
                if(node_data != NULL)
                {
                    Test_MDMMRDVR2_AnalyseSearchNodeData(node_data, user_ctx);

                    /* free memory allocated for result element */
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                        "GSA_API_DestroyResultElement, node_data:[0x%x]",
                        node_data));
                                        
                    GSA_API_DestroyResultElement((void *)node_data,
	                                        GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                        "<<<<< SYSTEMUTIL_DLIST_NodeGet is NULL >>>>>, node_data:[0x%x]",
                        node_data));
                }
				
                printf("\n---------------------------- NODE DATA END ----------------------------\n");

				/* destroy node */
                sys_status = SYSTEMUTIL_DLIST_NodeDestroy(node);
                if(sys_status != SYSTEMUTIL_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                        "<<<<< SYSTEMUTIL_DLIST_NodeDestroy FAILED >>>>>, sys_status:[0x%x]",
                        sys_status));
                }               
            }

            /* check number of nodes */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                "\n[received_result_count - num_of_nodes]::[%u - %u]\n[f_test_mdmmrdvr2_content_count - node_count]::[%u - %u]\n[exptd_status - status]::[%u - %d]\n",
                testcase_user_ctx->received_result_count,
                f_test_mdmmrdvr2_content_count,
                f_test_mdmmrdvr2_content_count,
                node_count,
                testcase_user_ctx->exptd_status, 
                status));

            if( (testcase_user_ctx->received_result_count == f_test_mdmmrdvr2_content_count) &&
                (f_test_mdmmrdvr2_content_count == node_count) && 
                (f_test_mdmmrdvr2_found_remote_obj == true) ||
                (f_test_mdmmrdvr2_found_local_obj == true) &&
                (testcase_user_ctx->exptd_status == (int32_t)status))                
            {
                f_test_mdmmrdvr2_search_retrieve_result_flag = true;
            }

            /* destroy the result list */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                "SYSTEMUTIL_DLIST_Destroy, result_list:[0x%x]",
                result_list));
			
            sys_status = SYSTEMUTIL_DLIST_Destroy(result_list);
            if(sys_status != SYSTEMUTIL_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                    "<<<<< SYSTEMUTIL_DLIST_Destroy FAILED >>>>>, sys_status:[0x%x]",
                    sys_status));
            }
			
            printf("\n============================ RESULT LIST DATA END ============================\n");

            /* post semaphore */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
                "CoreDroidSemPost called"));
			
            CoreDroidSemPost();
            
        }while(0);
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
            "<<<<< recieved unwanted status >>>>>, TC_id:[%u], [exptd_st-status]::[%u-%d]",
            testcase_user_ctx->testcase_id,
            testcase_user_ctx->exptd_status,
            status));

        /* post semaphore */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
            "CoreDroidSemPost called"));
        CoreDroidSemPost();
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR2_SearchRetrieveResultsCallbck", 
        "TC_id:[%u], --Exit",
        testcase_user_ctx->testcase_id));
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_SearchCloseCallbck  
 *
 * Description   : Callback function to search close api, test case validation 
 *                 flag is made true if configured status and callback status
 *                 are same.  
 *
 * Param         : [in] GSA_OPERATION_HANDLE search_handle
 *                 [in] GSA_SEARCH_CLOSE_STATUS status  
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
void Test_MDMMRDVR2_SearchCloseCallbck(GSA_OPERATION_HANDLE search_handle,
                                GSA_SEARCH_CLOSE_STATUS status,
                                GSA_USER_COOKIE user_ctx)
{
    TEST_MDMMRDVR2_USER_CTX_DATA * testcase_user_ctx;

    testcase_user_ctx = (TEST_MDMMRDVR2_USER_CTX_DATA *)user_ctx;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_MDMMRDVR2_SearchCloseCallbck", 
        "[TC_id][expted_st-actual_st]::[%u][%u-%d], search_handle:[0x%x] --Entry", 
        testcase_user_ctx->testcase_id, 
        testcase_user_ctx->exptd_status, status, 
        search_handle));

    switch(status)
    {
        case GSA_SEARCH_CLOSE_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchCloseCallbck", 
                "GSA_SEARCH_CLOSE_STATUS_UNDEF"));
        }
        break;

        case GSA_SEARCH_CLOSE_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchCloseCallbck", 
                "GSA_SEARCH_CLOSE_FAILED"));
        }
        break;

        case GSA_SEARCH_CLOSE_SUCCESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchCloseCallbck", 
                "GSA_SEARCH_CLOSE_SUCCESS"));
        }
        break;

        case GSA_SEARCH_CLOSE_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchCloseCallbck", 
                "GSA_SEARCH_CLOSE_STATUS_LAST_VALUE"));
        }
        break;

        default :
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_SearchCloseCallbck", 
                "<<<<< default case >>>>>"));
        }
        break;  
    }

    if(status == (GSA_SEARCH_CLOSE_STATUS)testcase_user_ctx->exptd_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_SearchCloseCallbck", 
            "<<<<< tc_id:[%u] search close SUCCESSFUL >>>>>",
            testcase_user_ctx->testcase_id));

        f_test_mdmmrdvr2_search_close_flag = true;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_SearchCloseCallbck", 
            "<<<<< tc_id:[%u] search close FAILED >>>>>",
            testcase_user_ctx->testcase_id));
    }

    /* post semaphore */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_MDMMRDVR2_SearchCloseCallbck", "CoreDroidSemPost called"));
    CoreDroidSemPost();

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR2_SearchCloseCallbck", "TC_id:[%u], --Exit",
        testcase_user_ctx->testcase_id));
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_CloseAndDestroyHandles
 *
 * Description   : MDM MRDVR close and destroy handles for system string, udn url's
 *                 search handle and parambag handle    
 *                 
 * Param         : [in]USHORT indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_OPERATION_HANDLE search_handle,
 *                 [in]GSA_PARAMETER_BAG param_bag_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR2_CloseAndDestroyHandles(USHORT indx,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        GSA_OPERATION_HANDLE search_handle,
                                        GSA_PARAMETER_BAG param_bag_handle)
{
    STATUS                  status = OK;
    GSA_API_STATUS          gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    SYSTEM_STATUS           sys_status;
    GSA_USER_COOKIE         user_ctx;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_CloseAndDestroyHandles", 
        "--Entry\nsys_str_handle:[0x%x] \n search_handle:[0x%x] nparam_bag_handle:[0x%x]",
        sys_str_handle,search_handle, 
        param_bag_handle));

    /* destroy system string for sys_str_handle */
    if(sys_str_handle != SYSTEMSTRING_NULL_HANDLE)
    {            
        sys_status = SYSTEMSTRING_Destroy(sys_str_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_CloseAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, sys_str_handle:[0x%x], sys_status:[0x%x]",
                sys_str_handle, sys_status));
            status = NOT_OK;
        }
    }

    /* close search */
    if(search_handle != TEST_MDMMRDVR2_OPERATION_INVALID_HANDLE)
    {
        /* user ctx for search close */
        f_test_mdmmrdvr2_tc_user_ctx.testcase_id = 
                g_test_mdmmrdvr2_tc_input_params[indx].testcase_id;
        f_test_mdmmrdvr2_tc_user_ctx.exptd_status = 
                GSA_SEARCH_CLOSE_SUCCESS;               /* SB: to be checked */

        user_ctx = (GSA_USER_COOKIE)&f_test_mdmmrdvr2_tc_user_ctx;
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_CloseAndDestroyHandles", 
            "GSA_API_SearchClose called"));
        gsa_status = GSA_API_SearchClose(
                        search_handle, 
                        (GSA_SEARCH_CLOSE_CALLBACK_FN)Test_MDMMRDVR2_SearchCloseCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_CloseAndDestroyHandles", 
                "<<<<< search close FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                search_handle,
                gsa_status));
            status = NOT_OK;
        }
        
        /* pend till close callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_CloseAndDestroyHandles",
            "CoreDroidSemPend for search close called"));
        CoreDroidSemPend(TEST_MDMMRDVR2_SEM_OS_TIME_OUT);

        if(f_test_mdmmrdvr2_search_close_flag == FALSE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_CloseAndDestroyHandles", 
                "<<<<< search close callback status: GSA_SEARCH_CLOSE_FAILED >>>>>"));
            status = NOT_OK;
        }       
    }

    /* destroy param bag */
    if(param_bag_handle != TEST_MDMMRDVR2_OPERATION_INVALID_HANDLE)
    {        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR2_CloseAndDestroyHandles", 
            "GSA_PARAMMGR_API_ParameterBagDestroy called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR2_CloseAndDestroyHandles", 
                "<<<<< param bag destroy FAILED >>>>>, param_bag_handle:[0x%x], gsa_status:[0x%x]", 
                param_bag_handle,
                gsa_status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR2_CloseAndDestroyHandles", 
        "[indx]:[%u], status:[%u] --Exit", 
        g_test_mdmmrdvr2_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR2_AnalyseSearchNodeData  
 *
 * Description   : Analyse the node_data for search operation
 *
 * Param         : [in] GSA_RESULT_ELEM * node_data
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
static void Test_MDMMRDVR2_AnalyseSearchNodeData(GSA_RESULT_ELEM * node_data, 
                                                GSA_USER_COOKIE user_ctx)
{
    TEST_MDMMRDVR2_USER_CTX_DATA * testcase_user_ctx; 
    testcase_user_ctx = (TEST_MDMMRDVR2_USER_CTX_DATA *)user_ctx;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR2_AnalyseSearchNodeData", 
        "TC_id:[%u], node_data:[0x%x], node_data->type:[%d]--Entry",
        testcase_user_ctx->testcase_id, 
        node_data, node_data->type));

	do
	{
	    if(node_data->type == GSA_RESULT_ELEM_TYPE_DVR_EVENT)
	    {
	        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	            "Test_MDMMRDVR2_AnalyseSearchNodeData", "from DVR EVENT"));

	        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	            "Test_MDMMRDVR2_AnalyseSearchNodeData", 
	            "content_identifier:[%s]",
	            node_data->content_identifier));

	        if(testcase_user_ctx->testcase_id >= MDMMRDVR2_TESTCASE_001 &&
	            testcase_user_ctx->testcase_id < MDMMRDVR2_TESTCASE_038)
	        {
	            if(strstr((char *)node_data->content_identifier, (char *)TEST_MDMMRDVR2_PVR_PREFIX))
	            {
	                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	                    "Test_MDMMRDVR2_AnalyseSearchNodeData", 
	                    "\n<<<<<REMOTE OBJECT FOUND>>>>>\n"));

					f_test_mdmmrdvr2_found_remote_obj = true;

	                strcpy((char *)f_test_mdmmrdvr2_remote_obj, (char *)node_data->content_identifier);
	                break;
	            }

	        }

	        if(testcase_user_ctx->testcase_id >= MDMMRDVR2_TESTCASE_051 &&
	            testcase_user_ctx->testcase_id < MDMMRDVR2_TESTCASE_088)
	        {
	            if(strstr((char *)node_data->content_identifier, (char *)TEST_MDMMRDVR2_LOCAL_PREFIX))
	            {
	                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	                    "Test_MDMMRDVR2_AnalyseSearchNodeData", 
	                    "\n<<<<<LOCAL OBJECT FOUND>>>>>\n"));

					f_test_mdmmrdvr2_found_local_obj = true;
	        
	                strcpy((char *)f_test_mdmmrdvr2_local_obj, (char *)node_data->content_identifier);
	                break;
	            }
        
	        }
	        else
	        {
	            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	                "Test_MDMMRDVR2_AnalyseSearchNodeData", 
	                "\n!!!!!!NO OBJECT FOUND\n"));
	        }
        
	    }
	    else    
	    {
	        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	            "Test_MDMMRDVR2_AnalyseSearchNodeData", 
	            "<<<<< analyse node data for GSA_RESULT_ELEM_TYPE_DVR_EVENT not performed >>>>>, node_data->type:[%d]",
	            node_data->type));
	    }
    
	}while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR2_AnalyseSearchNodeData", "TC_id:[%u]--Exit", 
        testcase_user_ctx->testcase_id));

}

/******************************************************************************
*
*  Function Name   : MDMMRDVR2_001_RetrieveMetaDataForPropSet()
* 
*  PreCondition    : MDM should be initialized
*
*  Description     : Test to Retrieve MetaData For set of properties
*                    [steps]:
*                    1)Create metadata set for Base content Data
*                    2)Create metadata request 
*                    3)Configure Metadata Request 
*                    4)Configure Filter Parameters 
*                    5)Perform request 
*                    6)Retrieve the number of elements available in the dataset 
*                    7)Retrieve dataset handles for the properties
*                    8)Retrieve metadata
*
*  Parameters      : [IN] USHORT  indx
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMMRDVR2_001_RetrieveMetaDataForPropSet(USHORT indx)
{
    API_MDM_STATUS              mdm_status = API_MDM_STATUS_NOT_OK;
    STATUS                      status = OK; 
    STATUS                      des_fre_status = OK; 
    API_MDM_MetadataSet_Handle  metadata_handle = TEST_MDMMRDVR2_INVALID_HANDLE; 
    API_MDM_Request_Handle      request_handle = TEST_MDMMRDVR2_INVALID_HANDLE;
    uint32_t                    num_contents = 0;
    API_MDM_Object_Handle       metadata_sub_handle[10] = {0}; /* BB: array size check */

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "MDMMRDVR2_001_RetrieveMetaDataForPropSet",
        "[indx][testcase_id]:[%u][%u] ------ Entry", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));
    
    do
    {
        /* assigning default value to response flag before the 
         * response callback notification 
         */
        g_test_mdmmrdvr2_callbk_request_handle = TEST_MDMMRDVR2_INVALID_HANDLE;
        g_test_mdmmrdvr2_callbk_response_handle = TEST_MDMMRDVR2_INVALID_HANDLE;

        /* local func to perform GSA Search for getting content identifier */
        status = Test_MDMMRDVR2_SearchContentIdentifier(indx);
        if(status != OK)
        {
            break;
        }

        /* Create MetaDataSet and Request for Metadata Properties set */
        status = Test_MDMMRDVR2_CreateMetadataSetAndRequest(indx,
                                                        &metadata_handle,
                                                        &request_handle);
        if(status != OK)
        {
            break;
        }       

        /* configure Request And Filter Parameters */
        status = Test_MDMMRDVR2_CfgRequestAndFilterParams(indx,
                                                        metadata_handle,
                                                        request_handle);
        if(status != OK)
        {
            break;
        }       

        /* Perform Request */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMMRDVR2_001_RetrieveMetaDataForPropSet", 
            "APIMdmPerformRequest - called, request_handle:[0x%x]",
            request_handle));
        mdm_status = APIMdmPerformRequest(request_handle);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMMRDVR2_001_RetrieveMetaDataForPropSet",
                "!!!!! APIMdmPerformRequest Failed, mdm_status:[0x%x]",
                mdm_status));
            
            status = NOT_OK;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMMRDVR2_001_RetrieveMetaDataForPropSet", 
            "CoreDroidSemPend - called"));
        CoreDroidSemPend(TEST_MDMMRDVR2_RESPONSE_CALLBACK_TIMEOUT);

        /* check for the response error in callback notification */
        if(g_test_mdmmrdvr2_response_error_flag == false)
        {
            /* no need to continue in case of error */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMMRDVR2_001_RetrieveMetaDataForPropSet",
                "!!!!! response error in callback notification, g_test_mdmmrdvr2_response_error_flag:[%d]",
                g_test_mdmmrdvr2_response_error_flag));
            
            status = NOT_OK;
            break;
        }

        /* Get Number of DataSet and Data Set Handles */
        status = Test_MDMMRDVR2_GetNumDataSetAndHandles(indx,
                                                    &num_contents,
                                                    &metadata_sub_handle[0]);
        if(status != OK)
        {
            break;
        }       

        /* Retrieve Meta Data for the property type */
        status = Test_MDMMRDVR2_RetrieveMetaData(indx,
                                                num_contents,
                                                &metadata_sub_handle[0]);
        if(status != OK)
        {
            break;
        } 

    }while(0);

    if(f_test_mdmmrdvr2_local_obj != NULL)
    {
        APIFree(f_test_mdmmrdvr2_local_obj);
		f_test_mdmmrdvr2_local_obj = NULL;
    }
    
    if(f_test_mdmmrdvr2_remote_obj != NULL)
    {
        APIFree(f_test_mdmmrdvr2_remote_obj);
		f_test_mdmmrdvr2_remote_obj= NULL;
    }


    /* destroy handles and free response */
    des_fre_status = Test_MDMMRDVR2_DestroyAndFreeHandles(
                            g_test_mdmmrdvr2_tc_input_params[indx].testcase_id,
                            metadata_handle,
                            request_handle);
    if(des_fre_status != OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMMRDVR2_001_RetrieveMetaDataForPropSet",
            "!!!!! Test_MDMMRDVR2_DestroyAndFreeHandles Failed, des_fre_status:[0x%x]", 
            des_fre_status));
    } 

    if((status == OK) && (des_fre_status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "MDMMRDVR2_001_RetrieveMetaDataForPropSet",
            "[indx][testcase_id]:[%u][%u]- PASSED",
            indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "MDMMRDVR2_001_RetrieveMetaDataForPropSet",
            "!!!!! [indx][testcase_id]:[%u][%u]- FAILED",
            indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id));
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMMRDVR2_001_RetrieveMetaDataForPropSet",
        "[indx][testcase_id][status]:[%u][%u][%u] --------Exit", 
        indx, g_test_mdmmrdvr2_tc_input_params[indx].testcase_id, status));

    return(status);
}
