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
*  Task/Module Name          : MDM MRDVR
*  File Name                 : mdm_mrdvr_testcase.c
*  Author                    : Shridevi B
*  Originated                : 16/4/2012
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
#include "mdm_mrdvr_testcase.h"

/* MACRO DECLERATIONS */
//#define TEST_MDMMRDVR_MORETHAN_ONE_CONTENT        1
#define TEST_MDMMRDVR_DBS_SYSTEM_LANG_ISO639        ("eng")                                 /* for DBS */

#define TEST_MDMMRDVR_SYSTEM_LANG_ISO639            (TEST_MDMMRDVR_DBS_SYSTEM_LANG_ISO639)      

#define TEST_MDMMRDVR_RESPONSE_CALLBACK_TIMEOUT     (1000)                                  /* 10 sec, (100 ticks = 1 sec) */
#define TEST_MDMMRDVR_BUFFER_SIZE                   (512)
#define TEST_MDMMRDVR_NUM_OF_FILTERS                (2)                                     
#define TEST_MDMMRDVR_CONTENT_ID_SIZE               (150)
#define TEST_MDMMRDVR_NUM_OF_PROP                   (1)

#define TEST_MDMMRDVR_PROP_NOT_SET                  (0xFF)
#define TEST_MDMMRDVR_FILTER_NOT_SET                (0xFF)
#define TEST_MDMMRDVR_ONE_PROP_ITEM                 (1)
#define TEST_MDMMRDVR_TWO_PROP_ITEM                 (2)
#define TEST_MDMMRDVR_INVALID_HANDLE                (API_MDM_INVALID_HANDLE)

#define TEST_MDMMRDVR_TIMEOUT_VALUE                 (180)                                   /* 180 sec, (3 mins)*/
#define TEST_MDMMRDVR_DD_DELAY_IN_TICKS             (10 * 100)                               /* 10 sec */
#define TEST_MDMMRDVR_SP_DELAY_IN_TICKS             (20 * 100)                              /* 20 sec */

#define TEST_MDMMRDVR_FILTER_STRING                 ("NDS")
#define TEST_MDMMRDVR_SERVER_ONE                    ("SERVER1")
#define TEST_MDMMRDVR_SERVER_TWO                    ("XYZ")

#define TEST_MDMMRDVR_STR_LEN                       (NAV_MAX_STR_LEN)
#define TEST_MDMMRDVR_BROWSE_TIMEOUT                (180*100)                               /* 180 sec, (3 mins)*/
#define TEST_MDMMRDVR_LANG_ENG                      ("en")
#define TEST_MDMMRDVR_PVR_CONTAINER                 ("PVR")
//#define TEST_MDMMRDVR_VIDEO_ITEM                  ("Home Survival")
#define TEST_MDMMRDVR_VIDEO_ITEM                    ("Training room")

/* ENUMS DECLERATIONS */
/* none */

/* STRUCTURE & UNION DECLERATIONS */
typedef struct test_mdmmrdvr_input_params
{
    uint32_t testcase_id;                               
    API_MDM_METADATA_PROPERTIES metadata_prop_list[1];   
    API_MDM_FILTER_TYPE filter_type[2];
    API_MDM_RETRIEVAL_TYPE retrieval_type;
    API_MDM_METADATA_PROPERTIES metadata_prop_type; 
    uint8_t     num_of_servers; 
}TEST_MDMMRDVR_INPUT_PARAMS;

/* content data */
typedef struct test_mdmmrdvr_content_data
{
    UBYTE *udn;
    void *group_content_id;
}TEST_MDMMRDVR_CONTENT_DATA;

/* STATIC VARIABLE DECLERATIONS */
static NAV_PARTIAL_DEVICE_INFO      f_test_mdmmrdvr_partial_devc_info;                       /* device info */
static uint32_t                     f_test_mdmmrdvr_discovery_handle  = NAV_INVALID_HANDLE;  /* device discovery */
static uint8_t                      f_test_mdmmrdvr_pvr_obj_id[TEST_MDMMRDVR_STR_LEN];       /* PVR object ID */
static uint8_t                      f_test_mdmmrdvr_item_obj_id[TEST_MDMMRDVR_STR_LEN];      /* asset object Id */
static uint8_t                      f_test_mdmmrdvr_device_count;                            /* Total num of devices discovered */
static uint8_t                      f_test_mdmmrdvr_properties_list;                         /* total num of devices which get session property */
static bool                         f_test_mdmmrdvr_browsing_cl_bk_st = FALSE;               /* browsing callback state */
static bool                         f_test_mdmmrdvr_first_dd_flag = false;                   /* device discovery flag 1 */
static bool                         f_test_mdmmrdvr_second_dd_flag = false;                  /* device discovery flag 2 */
static bool                         f_test_mdmmrdvr_browsing_flag = false;                   /* browsing flag */

/* GLOBAL VARIABLE DECLERATIONS */
bool                                g_test_mdmmrdvr_response_error_flag = false;             /* response error flag */
API_MDM_Request_Handle              g_test_mdmmrdvr_callbk_request_handle;                   /* request_handle */
API_MDM_Response_Handle             g_test_mdmmrdvr_callbk_response_handle;                  /* response handle */
NAV_BROWSE_RESPONSE                 g_test_mdmmrdvr_browse_response;                         /* browse response */

TEST_MDMMRDVR_INPUT_PARAMS g_test_mdmmrdvr_tc_input_params[] = 
{
/* index */     /*-- test case id    --|--          property                    --|--                               filter type                             --|--           retrieval type          --|--           property            --|-- num_of_servers--*/

/*0 - 22901*/   {MDMMRDVR_TESTCASE_001, {API_MDM_METADATA_BASE_CONTENT_DATA         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BASE_CONTENT_DATA,         1},

/* system_locator */
/*1 - 22902*/   {MDMMRDVR_TESTCASE_002, {API_MDM_METADATA_PDL_ASSET_ID              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PDL_ASSET_ID,              1},
/*2 - 22903*/   {MDMMRDVR_TESTCASE_003, {API_MDM_METADATA_PDL_GROUP_ID              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PDL_GROUP_ID,              1},
/*3 - 22904*/   {MDMMRDVR_TESTCASE_004, {API_MDM_METADATA_PROGRAM_ID                },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PROGRAM_ID,                1},

/* int prop */
/*4 - 22905*/   {MDMMRDVR_TESTCASE_005, {API_MDM_METADATA_CHANNEL_NUMBER            },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_CHANNEL_NUMBER,            1},
/*5 - 22906*/   {MDMMRDVR_TESTCASE_006, {API_MDM_METADATA_RECORDED_DURATION         },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORDED_DURATION,         1},
/*6 - 22907*/   {MDMMRDVR_TESTCASE_007, {API_MDM_METADATA_RECORD_EXCEPTION_CODE     },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORD_EXCEPTION_CODE,     1},
/*7 - 22908*/   {MDMMRDVR_TESTCASE_008, {API_MDM_METADATA_DISK_ESTIMATED_SIZE       },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_DISK_ESTIMATED_SIZE,       1},

/* string prop */
/*8 - 22909*/   {MDMMRDVR_TESTCASE_009, {API_MDM_METADATA_OBJECT_ID                 },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_OBJECT_ID,                 1},
/*9 - 22910*/   {MDMMRDVR_TESTCASE_010, {API_MDM_METADATA_CHANNEL_NAME              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_CHANNEL_NAME,              1},
/*10 - 22911*/  {MDMMRDVR_TESTCASE_011, {API_MDM_METADATA_DISK_QUOTA_NAME           },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_DISK_QUOTA_NAME,           1},
/*11 - 22912*/  {MDMMRDVR_TESTCASE_012, {API_MDM_METADATA_SIGNUP_CRID_INFO          },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_SIGNUP_CRID_INFO,          1},
/*12 - 22913*/  {MDMMRDVR_TESTCASE_013, {API_MDM_METADATA_OPPV_OPCODE               },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_OPPV_OPCODE,               1},

/* bool prop */
/*13 - 22914*/  {MDMMRDVR_TESTCASE_014, {API_MDM_METADATA_RESTRICTED_FLAG           },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RESTRICTED_FLAG,           1},
/*14 - 22915*/  {MDMMRDVR_TESTCASE_015, {API_MDM_METADATA_PLAYING_FLAG              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PLAYING_FLAG,              1},
/*15 - 22916*/  {MDMMRDVR_TESTCASE_016, {API_MDM_METADATA_KEEP_FLAG                 },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_KEEP_FLAG,                 1},
/*16 - 22917*/  {MDMMRDVR_TESTCASE_017, {API_MDM_METADATA_LOCKED_FLAG               },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_LOCKED_FLAG,               1},
/*17 - 22918*/  {MDMMRDVR_TESTCASE_018, {API_MDM_METADATA_VIEWED_FLAG               },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_VIEWED_FLAG,               1},
/*18 - 22919*/  {MDMMRDVR_TESTCASE_019, {API_MDM_METADATA_IS_FULLY_VIEWED           },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_IS_FULLY_VIEWED,           1},

/* date_time prop */
/*19 - 22920*/  {MDMMRDVR_TESTCASE_020, {API_MDM_METADATA_RECORDED_START_DATE_TIME  },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORDED_START_DATE_TIME,  1},
/*20 - 22921*/  {MDMMRDVR_TESTCASE_021, {API_MDM_METADATA_BOOKING_TIME              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BOOKING_TIME,              1},

/* enum prop */
/*21 - 22922*/  {MDMMRDVR_TESTCASE_022, {API_MDM_METADATA_RECORD_STATUS             },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORD_STATUS,             1},
/*22 - 22923*/  {MDMMRDVR_TESTCASE_023, {API_MDM_METADATA_CONTENT_STATUS            },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_CONTENT_STATUS,            1},
/*23 - 22924*/  {MDMMRDVR_TESTCASE_024, {API_MDM_METADATA_REMINDER_STATUS           },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_REMINDER_STATUS,           1},
/*24 - 22925*/  {MDMMRDVR_TESTCASE_025, {API_MDM_METADATA_SERVICE_TYPE              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_SERVICE_TYPE,              1},
/*25 - 22926*/  {MDMMRDVR_TESTCASE_026, {API_MDM_METADATA_DOWNLOAD_STATUS           },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_DOWNLOAD_STATUS,           1},

/* 64-bit prop*/
/*26 - 22927*/  {MDMMRDVR_TESTCASE_027, {API_MDM_METADATA_RECORD_SIZE               },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORD_SIZE,               1},
/*27 - 22928*/  {MDMMRDVR_TESTCASE_028, {API_MDM_METADATA_LAST_PLAYBACK_POSITION    },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_LAST_PLAYBACK_POSITION,    1},

/* genre list */
/*28 - 22929*/  {MDMMRDVR_TESTCASE_029, {API_MDM_METADATA_GENRE_LIST                },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_GENRE_LIST,                1},

/* purchase info */
/*29 - 22930*/  {MDMMRDVR_TESTCASE_030, {API_MDM_METADATA_PURCHASE_INFO             },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PURCHASE_INFO,             1},

/* content instance delivery */
/*30 - 22931*/  {MDMMRDVR_TESTCASE_031, {API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DELIVERY,API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY, 1},

/* booking type */
/*31 - 22932*/  {MDMMRDVR_TESTCASE_032, {API_MDM_METADATA_BOOKING_TYPE              },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_BOOKING_TYPE,              1},

/* record details */
/*32 - 22933*/  {MDMMRDVR_TESTCASE_033, {API_MDM_METADATA_RECORD_STATUS             },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_RECORD_STATUS,             1},

/* content drm */
/*33 - 22934*/  {MDMMRDVR_TESTCASE_034, {API_MDM_METADATA_DRM_FLAGS                 },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_DRM_FLAGS,                 1},

/* content uri */
/*34 - 22935*/  {MDMMRDVR_TESTCASE_035, {API_MDM_METADATA_CONTENT_URI               },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_CONTENT_URI,               1},

/* pdl content type */
/*35 - 22936*/  {MDMMRDVR_TESTCASE_036, {API_MDM_METADATA_PDL_CONTENT_TYPE          },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_PDL_CONTENT_TYPE,          1},

/* synopsis */
/*36 - 22937*/  {MDMMRDVR_TESTCASE_037, {API_MDM_METADATA_SYNOPSIS                  },  {API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER,        API_MDM_FILTER_TYPE_LANGUAGE},  API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,  API_MDM_METADATA_SYNOPSIS,                  1},

};

/* function declaration */
/* response callback */
void Test_MDMMRDVR_ResponseCallback(API_MDM_NOTIFY_RESPONSE *response);

/* browsing callback */
NAV_API_STATUS Test_MDMMRDVR_BrowsingCallBack(
                            NAV_OPERATION_HANDLE browse_session_handle,
                            void *browse_response,
                            NAV_BROWSE_NOTIFY_TYPE ntfy_type,
                            NAV_API_TYPE api_type,
                            NAV_INT32 upnp_error_code,
                            NAV_USER_COOKIE user_ctx );
/* session properties callback */
NAV_API_STATUS Test_MDMMRDVR_PropertiesCallBack(
                            NAV_SESSION_TYPE  session_type,
                            NAV_OPERATION_HANDLE session_handle,
                            NAV_SESSION_PROPERTY *properties,
                            NAV_USHORT num_properties_requested);
/* device discovery callback */
NAV_API_STATUS Test_MDMMRDVR_DiscoveryCallBack(
                            NAV_OPERATION_HANDLE  discovery_session_handle,
                            NAV_ULONG  device_number,
                            NAV_DEVICE_NOTIFY_TYPE  ntfy_type,
                            NAV_API_TYPE  api_type,
                            NAV_USHORT  upnp_error_code);

/* STATIC FUNCTION DECLERATIONS */
static STATUS Test_MDMMRDVR_SetParambagForDeviceDiscovery(
                            PARAMBAG_PARAMETER_BAG  *param_bag);
static STATUS Test_MDMMRDVR_DeviceDiscovery(
                            NAV_OPERATION_HANDLE *discovery_handle);
static STATUS Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo(
                            NAV_OPERATION_HANDLE *discovery_handle,
                            NAV_USHORT  *friendly_name, 
                            NAV_PARTIAL_DEVICE_INFO *partial_device_info);    
static STATUS Test_MDMMRDVR_BrowDestroyHandles(PARAMBAG_PARAMETER_BAG param_bag,
                            NAV_OPERATION_HANDLE browse_handle,
                            NAV_ULONG resp_handle);
static PARAMBAG_API_STATUS Test_MDMMRDVR_BrowSetParambagForDefValues(
                            PARAMBAG_PARAMETER_BAG *param_bag);
static NAV_API_STATUS Test_MDMMRDVR_BrowseAndGetRespHandle(
                            NAV_OPERATION_HANDLE     *browse_handle,
                            PARAMBAG_PARAMETER_BAG    param_bag,
                            UBYTE                     *obj_id,
                            NAV_USHORT                start_indx);
static STATUS Test_MDMMRDVR_BrowGetObjectId(void);
static STATUS Test_MDMMRDVR_BrowGetValue(NAV_ULONG resp_handle, NAV_UBYTE *obj_id);
static STATUS Test_MDMMRDVR_CreateSysLocatorAndSetProp(
                            SYSTEMLOCATOR_Protocol sys_loc_protocol,
                            SYSTEMLOCATOR_Type sys_loc_type,
                            SYSTEMLOCATOR_Handle *sys_loc_handle,
                            SYSTEMLOCATOR_Propid sys_loc_prop_id,
                            uint8_t *property_value);
static STATUS Test_MDMMRDVR_CreateMetadataSetAndRequest(USHORT indx,
                            API_MDM_MetadataSet_Handle *metadata_handle,
                            API_MDM_Request_Handle *request_handle);
static STATUS Test_MDMMRDVR_CfgRequestAndFilterParams(USHORT indx,
                            API_MDM_MetadataSet_Handle metadata_handle,
                            API_MDM_Request_Handle request_handle,
                            SYSTEMLOCATOR_Handle *content_id);
static STATUS Test_MDMMRDVR_GetNumDataSetAndHandles(USHORT indx,
                            uint32_t *num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR_RetrieveMetaData(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR_GetBaseContentData(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR_PrintBaseContentData(API_MDM_DATA *p_data,
                            uint32_t num_contents);
static STATUS Test_MDMMRDVR_GetMetadataForPropSysLoc(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR_GetMetadataForPropInt(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR_GetMetadataForPropString(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR_GetMetadataForPropBool(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR_GetMetadataForPropDateTime(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR_GetMetadataForPropEnum(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR_GetMetadataForProp64bitData(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR_DestroyAndFreeHandles(uint32_t testcase_id,
                            API_MDM_MetadataSet_Handle metadata_handle,
                            API_MDM_Request_Handle request_handle,
                            SYSTEMLOCATOR_Handle *content_handle);
static STATUS Test_MDMMRDVR_BrowGetItemId(PARAMBAG_PARAMETER_BAG param_bag, 
                            NAV_UBYTE *obj_id);
static STATUS Test_MDMMRDVR_GetMetadataForPropGenre(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR_GetMetadataForPropPurchaseInfo(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);                                    
static STATUS Test_MDMMRDVR_GetMetadataForPropContentInstance(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR_GetMetadataForPropBookingDetails(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR_GetMetadataForPropRecordDetails(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR_GetMetadataForPropDrmFlags(USHORT indx,
                            uint32_t num_contents,
                            API_MDM_Object_Handle *metadata_sub_handle);
static STATUS Test_MDMMRDVR_DeviceDiscoveryWithUdnAndHandle(USHORT indx);


/* STATIC FUNCTION IMPLEMENTATIONS */
/******************************************************************************
 * Function Name : Test_MDMMRDVR_CreateSysLocatorAndSetProp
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
static STATUS Test_MDMMRDVR_CreateSysLocatorAndSetProp(
                                    SYSTEMLOCATOR_Protocol sys_loc_protocol,
                                    SYSTEMLOCATOR_Type sys_loc_type,
                                    SYSTEMLOCATOR_Handle *sys_loc_handle,
                                    SYSTEMLOCATOR_Propid sys_loc_prop_id,
                                    uint8_t *property_value)
{
    SYSTEM_STATUS   sys_status = SYSTEMLOCATOR_STATUS_OK;
    STATUS          status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_MDMMRDVR_CreateSysLocatorAndSetProp",
        "sys_loc_protocol:[%d], sys_loc_type:[%d],\nsys_loc_prop_id:[0x%x], property_value:[%s] ------ Entry", 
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
                "Test_MDMMRDVR_CreateSysLocatorAndSetProp",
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
                "Test_MDMMRDVR_CreateSysLocatorAndSetProp",
                "SYSTEMLOCATOR_SetStringProperty failed sys_status:[0x%x]", 
                sys_status));

            status = NOT_OK;
            break;
        }
    }
    while(0);


    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_MDMMRDVR_CreateSysLocatorAndSetProp",
        "status:[%d]------ Exit", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_MDMMRDVR_ResponseCallback
*
*  Description     : Callback function for server response 
*
*  Parameters      : [in/out]API_MDM_NOTIFY_RESPONSE *response
*
*  Returns         : none
*
*******************************************************************************/
void Test_MDMMRDVR_ResponseCallback(API_MDM_NOTIFY_RESPONSE *response)
{
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_MDMMRDVR_ResponseCallback",
        "response:[0x%x]------ Entry", response));
    
    if(response != NULL)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_MDMMRDVR_ResponseCallback",
            "\n->request_handle:[0x%x],\n->response_handle:[0x%x],\n->error_response:[0x%x],\n->[API_MDM_STATUS_OK][status]:[0x%x][0x%x],\n->user_tag:[%d]\n", 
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
            g_test_mdmmrdvr_response_error_flag = true;
            
            g_test_mdmmrdvr_callbk_request_handle = response->request_handle;
            g_test_mdmmrdvr_callbk_response_handle = response->response_handle;
        }
        else
        {
            /* error case */
            g_test_mdmmrdvr_response_error_flag = false;

            if(response->error_response != NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_MDMMRDVR_ResponseCallback",
                    "!!!!! error in response, error_id:[%d]", 
                    response->error_response->error_id));
            }

            if(response->status != NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_MDMMRDVR_ResponseCallback",
                    "!!!!! wrong response status:[0x%x]", 
                    response->status));
            }
        }

        /* post semaphore */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_ResponseCallback", "CoreDroidSemPost - called"));      
        CoreDroidSemPost();
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_MDMMRDVR_ResponseCallback",
            "!!!!! error - response == NULL"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_MDMMRDVR_ResponseCallback",
        "------ Exit"));
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_CreateMetadataSetAndRequest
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
static STATUS Test_MDMMRDVR_CreateMetadataSetAndRequest(USHORT indx,
                                    API_MDM_MetadataSet_Handle *metadata_handle,
                                    API_MDM_Request_Handle *request_handle)
{
    API_MDM_METADATA_PROPERTIES     metadata_list[TEST_MDMMRDVR_NUM_OF_PROP]; 
    API_MDM_STATUS                  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t                        num_strings;
    uint32_t                        num_metadata_items = 0;
    uint32_t                        metadata_prop_ct = 0;
    STATUS                          status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "Test_MDMMRDVR_CreateMetadataSetAndRequest",
        "[indx][testcase_id]:[%u][%d] ------ Entry", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;         /* at present, it is always one. going forward if required it can be a global variable*/

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT,  INS_FILE_LINE,
        "Test_MDMMRDVR_CreateMetadataSetAndRequest",
        "\n->[num_metadata_items]:[%d]", num_metadata_items));

    for(metadata_prop_ct = 0; 
        metadata_prop_ct < num_metadata_items; 
        metadata_prop_ct++)
    {
        metadata_list[metadata_prop_ct] = 
            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_list[metadata_prop_ct];

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT,  INS_FILE_LINE,
            "Test_MDMMRDVR_CreateMetadataSetAndRequest",
            "\n->[metadata_prop_ct][metadata_list][g metadata_prop_list]:[%d][%d][%d]", 
            metadata_prop_ct,
            metadata_list[metadata_prop_ct],
            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_list[metadata_prop_ct]));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_MDMMRDVR_CreateMetadataSetAndRequest", 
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
            "Test_MDMMRDVR_CreateMetadataSetAndRequest",
            "!!!!! APIMdmCreateMetaDataSet Failed, mdm_status:[0x%x]",
            mdm_status));
        
        status = NOT_OK;
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_MDMMRDVR_CreateMetadataSetAndRequest", 
        "APIMdmCreateMetaDataSet,\n->metadata_handle:[0x%x]",
        *metadata_handle));

    /* api to create request */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_MDMMRDVR_CreateMetadataSetAndRequest", 
        "APIMdmCreateRequest - called"));
    mdm_status  = APIMdmCreateRequest(request_handle);
    if(mdm_status != API_MDM_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_CreateMetadataSetAndRequest",
            "!!!!! APIMdmCreateRequest Failed, mdm_status:[0x%x]",
            mdm_status));
        
        status = NOT_OK;
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_MDMMRDVR_CreateMetadataSetAndRequest", 
        "APIMdmCreateRequest,\n->request_handle:[0x%x]",
        *request_handle));


    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMMRDVR_CreateMetadataSetAndRequest",
        "[indx][testcase_id][status]:[%u][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_CfgContentIdentifier()
 *
 * Description   : Configure content Identifier
 *
 * Param         : [out]uint8_t *buffer,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR_CfgContentIdentifier(uint8_t *buffer)
{
    TEST_MDMMRDVR_CONTENT_DATA content_data;
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "Test_MDMMRDVR_CfgContentIdentifier",
        "------ Entry"));

    do
    {
        if(buffer == NULL)
        {   
            status = NOT_OK;
            break;
        }

        /* memory allocation */
        content_data.udn = (UBYTE *)APIMalloc(sizeof(UBYTE *));
        if(content_data.udn == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_CfgContentIdentifier",
                "!!!!! APIMalloc Failed for udn"));
        
            status = NOT_OK;
            break;      
        }                   
        memset(content_data.udn, 
                0x00, 
                (sizeof(UBYTE *)));
        
        content_data.group_content_id = (UBYTE *)APIMalloc(sizeof(UBYTE *));
        if(content_data.group_content_id == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_CfgContentIdentifier",
                "!!!!! APIMalloc Failed for group_content_id"));
        
            status = NOT_OK;
            break;      
        }                   
        memset(content_data.group_content_id, 
                0x00, 
                (sizeof(UBYTE *)));

        /* assign udn and object_id */
        content_data.udn = (UBYTE *)&f_test_mdmmrdvr_partial_devc_info.udn;
        content_data.group_content_id = (UBYTE *)&f_test_mdmmrdvr_item_obj_id;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_CfgContentIdentifier",
            "\n->source:[%d], \n->type:[%d], \n->udn:[%s], \n->object_id:[%s]",
            CU_CONTENT_SOURCE_MRDVR, 
            CU_CONTENT_TYPE_PVR, 
            content_data.udn,
            content_data.group_content_id));
        
        /* CU API to create content identifier */   
        status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_MRDVR, 
                                        CU_CONTENT_TYPE_PVR,
                                        (void *)&content_data, 
                                        buffer,
                                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_CfgContentIdentifier", 
                "!!!!! CU_CreateIdentifier Failed, status:[%d]",
                status));            
                
            status = NOT_OK;
        }               
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_CfgContentIdentifier", 
            "\n->buffer:[%s], \n->MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN:[%d]",
            buffer, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN));   
        
    }while(0);

    if(content_data.udn != NULL)
    {
        APIFree(content_data.udn);
    }
    
    if(content_data.group_content_id != NULL)
    {
        APIFree(content_data.group_content_id);
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMMRDVR_CfgContentIdentifier",
        "[status]: [%d] ------ Exit", 
        status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_CfgRequestAndFilterParams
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
static STATUS Test_MDMMRDVR_CfgRequestAndFilterParams(USHORT indx,
                                    API_MDM_MetadataSet_Handle metadata_handle,
                                    API_MDM_Request_Handle request_handle,
                                    SYSTEMLOCATOR_Handle *content_handle)
{
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t                            num_filters = 0;
    STATUS                              status = OK;
    SYSTEMLANG_ISO639                   language;
    SYSTEM_STATUS                       sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    uint8_t                             *iso639 = (uint8_t*)TEST_MDMMRDVR_SYSTEM_LANG_ISO639;
    uint8_t                             *buffer = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "Test_MDMMRDVR_CfgRequestAndFilterParams",
        "[indx][testcase_id]:[%u][%d] ------ Entry", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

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
                Test_MDMMRDVR_ResponseCallback;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_CfgRequestAndFilterParams", 
            "config_type:[%d], retrieval_type:[%d], retrieval_source:[%d]",
            config_param.config_type,
            config_param.config_details.config_params.retrieval_type,
            config_param.config_details.config_params.retrieval_source));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_CfgRequestAndFilterParams", 
            "APIMdmConfigureRequest - called request_handle:[0x%x], metadata_handle:[0x%x]",
            request_handle, metadata_handle));  

        /* api to configure request */
        mdm_status = APIMdmConfigureRequest(request_handle, 
                                            &config_param);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_CfgRequestAndFilterParams",
                "!!!!! APIMdmConfigureRequest Failed, mdm_status:[0x%x]",
                mdm_status));
            
            status = NOT_OK;
        }

        /* Configure Filter */
        num_filters = 2;    /* at present, it is always 2. going forward if required it can be a global variable*/

        /* allocate memory */   
        buffer = (uint8_t*)APIMalloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        if(buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_CfgRequestAndFilterParams", 
                "!!!!! APIMalloc Failed for buffer"));
        
            status = NOT_OK;
            break; 
        }       
        memset(buffer, 
                0x0, 
                sizeof(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN));

        /* content_identifier */
        status = Test_MDMMRDVR_CfgContentIdentifier(buffer);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_CfgRequestAndFilterParams", 
                "!!!!! Test_MDMMRDVR_CfgContentIdentifier Failed, status:[%d]",
                status));            
                
            status = NOT_OK;
            break;
        }        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_CfgRequestAndFilterParams", 
            "buffer:[%s]", buffer));

        filter_params[0].filter_type = 
                g_test_mdmmrdvr_tc_input_params[indx].filter_type[0];
        filter_params[0].config_info.type = API_MDM_SET_TYPE_SET;
        filter_params[0].config_info.num_of_values = 1;
        filter_params[0].config_info.p_config_value = (void *)buffer;

        /* language filter */
        sys_status = SYSTEMLANG_MapIso639(iso639, &language);
        if(sys_status != SYSTEMLANG_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_CfgRequestAndFilterParams", 
                "!!!!! SYSTEMLANG_MapIso639 Failed, sys_status:[0x%x]", 
                sys_status));

            status = NOT_OK;
        }
        filter_params[1].filter_type = 
                            g_test_mdmmrdvr_tc_input_params[indx].filter_type[1];
        filter_params[1].config_info.type = API_MDM_SET_TYPE_SET;
        filter_params[1].config_info.num_of_values = 1;
        filter_params[1].config_info.p_config_value = (void *)&language;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_CfgRequestAndFilterParams", 
            "APIMdmConfigureFilterParams - called, request_handle:[0x%x], num_filters:[%d]",
            request_handle, num_filters));
    
        /* api to configure filter params */
        mdm_status = APIMdmConfigureFilterParams(request_handle, 
                                                num_filters, 
                                                &filter_params[0]);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_CfgRequestAndFilterParams",
                "!!!!! APIMdmConfigureFilterParams Failed, mdm_status:[0x%x]",
                mdm_status));
            
            status = NOT_OK;
        }
    }while(0);

    if(buffer != NULL)
    {
        APIFree(buffer);
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMMRDVR_CfgRequestAndFilterParams",
        "[indx][testcase_id][status]:[%u][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id, status));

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
static STATUS Test_MDMMRDVR_GetNumDataSetAndHandles(USHORT indx,
                                    uint32_t *num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        start_index = 0; 
    uint32_t        obj_count = 0;
    STATUS          status = OK;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "Test_MDMMRDVR_GetNumDataSetAndHandles",
        "[indx][testcase_id]:[%u][%d] ------ Entry", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));
    do
    {       
        /* Get Number of DataSet */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_GetNumDataSetAndHandles", 
            "APIMdmGetNumDataSet - called with metadata_prop_list[0]:[%d], retrieval_type:[%d], g_test_mdmmrdvr_callbk_response_handle:[0x%x]",
            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_list[0],
            g_test_mdmmrdvr_tc_input_params[indx].retrieval_type,
            g_test_mdmmrdvr_callbk_response_handle));

        mdm_status = APIMdmGetNumDataSet(
                g_test_mdmmrdvr_callbk_response_handle,
                g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_list[0],                
                g_test_mdmmrdvr_tc_input_params[indx].retrieval_type,
                num_contents);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetNumDataSetAndHandles",
                "!!!!! APIMdmGetNumDataSet Failed, mdm_status:[0x%x]",
                mdm_status));
            
            status = NOT_OK;
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_GetNumDataSetAndHandles", 
            "APIMdmGetNumDataSet,\n->num_contents:[%d]", 
            *num_contents));

        if(*num_contents > 0)
        {
            /* Get Data Set Handles */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetNumDataSetAndHandles", 
                "APIMdmGetDataSetHandles - called with metadata_prop_list[0]:[0x%x], retrieval_type:[%d], g_test_mdmmrdvr_callbk_response_handle:[0x%x]",
                g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_list[0],
                g_test_mdmmrdvr_tc_input_params[indx].retrieval_type,
                g_test_mdmmrdvr_callbk_response_handle));

            mdm_status = APIMdmGetDataSetHandles(
                            g_test_mdmmrdvr_callbk_response_handle, 
                            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_list[0], 
                            g_test_mdmmrdvr_tc_input_params[indx].retrieval_type,
                            start_index, 
                            num_contents, 
                            metadata_sub_handle);

            if(mdm_status != API_MDM_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetNumDataSetAndHandles",
                    "!!!!! APIMdmGetDataSetHandles Failed, mdm_status:[0x%x]",
                    mdm_status));
                
                status = NOT_OK;
                break;
            }
#if 1 /* enable for debugging */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetNumDataSetAndHandles", 
                "APIMdmGetDataSetHandles - metadata sub handles are:"));

            for(obj_count = 0; obj_count < *num_contents; obj_count++)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetNumDataSetAndHandles", 
                    "->obj_count:[%d] => &metadata_sub_handle:[0x%x] metadata_sub_handle:[0x%x]\n", 
                    obj_count, &metadata_sub_handle[obj_count],metadata_sub_handle[obj_count]));
            }
#endif
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetNumDataSetAndHandles", 
                "!!!!! number of objects is zero *num_contents:[%d]",
                *num_contents));

            status = NOT_OK;
        }
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMMRDVR_GetNumDataSetAndHandles",
        "[indx][testcase_id][status]:[%u][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_RetrieveMetaData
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
static STATUS Test_MDMMRDVR_RetrieveMetaData(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    STATUS status = OK;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR_RetrieveMetaData",
        "[indx][testcase_id]:[%u][%d] ------ Entry", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

    switch(g_test_mdmmrdvr_tc_input_params[indx].testcase_id)
    {
        case MDMMRDVR_TESTCASE_001:/* base content data */
        {
            status = Test_MDMMRDVR_GetBaseContentData(indx,
                                                    num_contents,
                                                    metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR_GetBaseContentData Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;

        case MDMMRDVR_TESTCASE_002: /* pdl asset id */
        case MDMMRDVR_TESTCASE_003: /* pdl group id */
        case MDMMRDVR_TESTCASE_004: /* program id */
        {
            status = Test_MDMMRDVR_GetMetadataForPropSysLoc(indx,
                                                        num_contents,
                                                        metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR_GetMetadataForPropSysLoc Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;

        case MDMMRDVR_TESTCASE_005: /* channel number */
        case MDMMRDVR_TESTCASE_006: /* recorded duration */
        case MDMMRDVR_TESTCASE_007: /* recorded exception code */
        case MDMMRDVR_TESTCASE_008: /* disk estimated size */
        {
            status = Test_MDMMRDVR_GetMetadataForPropInt(indx,
                                                        num_contents,
                                                        metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR_GetMetadataForPropInt Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;

        case MDMMRDVR_TESTCASE_009: /* object_id */
        case MDMMRDVR_TESTCASE_010: /* channel_name */
        case MDMMRDVR_TESTCASE_011: /* disk_quota_name */
        case MDMMRDVR_TESTCASE_012: /* signup_crid_info */
        case MDMMRDVR_TESTCASE_013: /* oppv_opcode */
        case MDMMRDVR_TESTCASE_035: /* content_uri */
        case MDMMRDVR_TESTCASE_037: /* synopsis */
        {
            status = Test_MDMMRDVR_GetMetadataForPropString(indx,
                                                        num_contents,
                                                        metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR_GetMetadataForPropString Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;

        case MDMMRDVR_TESTCASE_014: /* restricted_flag */
        case MDMMRDVR_TESTCASE_015: /* playing_flag */
        case MDMMRDVR_TESTCASE_016: /* keep_flag */
        case MDMMRDVR_TESTCASE_017: /* locked_flag */
        case MDMMRDVR_TESTCASE_018: /* viewed_flag */
        case MDMMRDVR_TESTCASE_019: /* fully_viewed */  
        {
            status = Test_MDMMRDVR_GetMetadataForPropBool(indx,
                                                        num_contents,
                                                        metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR_GetMetadataForPropBool Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;

        case MDMMRDVR_TESTCASE_020: /* booking_time */ 
        case MDMMRDVR_TESTCASE_021: /* recorded_start_date_time */
        {
            status = Test_MDMMRDVR_GetMetadataForPropDateTime(indx,
                                                        num_contents,
                                                        metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR_GetMetadataForPropDateTime Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;


        case MDMMRDVR_TESTCASE_022: /* record_status */
        case MDMMRDVR_TESTCASE_023: /* content_status */
        case MDMMRDVR_TESTCASE_024: /* reminder_status */
        case MDMMRDVR_TESTCASE_025: /* service_type */
        case MDMMRDVR_TESTCASE_026: /* download_status */
        case MDMMRDVR_TESTCASE_036: /* pdl content type */
        {
            status = Test_MDMMRDVR_GetMetadataForPropEnum(indx,
                                                        num_contents,
                                                        metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR_GetMetadataForPropEnum Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;
    
        case MDMMRDVR_TESTCASE_027: /* record_size */
        case MDMMRDVR_TESTCASE_028: /* last_playback_position */
        {
            status = Test_MDMMRDVR_GetMetadataForProp64bitData(indx,
                                                        num_contents,
                                                        metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR_GetMetadataForProp64bitData Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;

        case MDMMRDVR_TESTCASE_029: /* genre */
        {
            status = Test_MDMMRDVR_GetMetadataForPropGenre(indx,
                                                        num_contents,
                                                        metadata_sub_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR_GetMetadataForPropGenre Failed, status:[0x%x]", 
                    status));
            }           
        }
        break;

        case MDMMRDVR_TESTCASE_030: /* purchase_info */
        {

            status = Test_MDMMRDVR_GetMetadataForPropPurchaseInfo(indx,
                                                        num_contents,
                                                        metadata_sub_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR_GetMetadataForPropPurchaseInfo Failed, status:[0x%x]", 
                    status));
            }           
        }           
        break;
        
        case MDMMRDVR_TESTCASE_031: /* content_instance */
        {
            status = Test_MDMMRDVR_GetMetadataForPropContentInstance(indx,
                                                        num_contents,
                                                        metadata_sub_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR_GetMetadataForPropContentInstance Failed, status:[0x%x]", 
                    status));
            }           
        }           
        break;
        
        case MDMMRDVR_TESTCASE_032: /* booking type */
        {

            status = Test_MDMMRDVR_GetMetadataForPropBookingDetails(indx,
                                                        num_contents,
                                                        metadata_sub_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR_GetMetadataForPropBookingDetails Failed, status:[0x%x]", 
                    status));
            }           
        }           
        break;
        
        case MDMMRDVR_TESTCASE_033: /* record details */
        {

            status = Test_MDMMRDVR_GetMetadataForPropRecordDetails(indx,
                                                        num_contents,
                                                        metadata_sub_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR_GetMetadataForPropRecordDetails Failed, status:[0x%x]", 
                    status));
            }           
        }           
        break;

        case MDMMRDVR_TESTCASE_034: /* content drm flags */
        {

            status = Test_MDMMRDVR_GetMetadataForPropDrmFlags(indx,
                                                        num_contents,
                                                        metadata_sub_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_RetrieveMetaData",
                    "!!!!!Test_MDMMRDVR_GetMetadataForPropDrmFlags Failed, status:[0x%x]", 
                    status));
            }           
        }           
        break;
        
        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT,  INS_FILE_LINE,
                "Test_MDMMRDVR_RetrieveMetaData",
                "!!!!! default case [indx][testcase_id]:[%u][%d]", 
                indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

            status = NOT_OK;
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR_RetrieveMetaData",
        "[indx][testcase_id][status]:[%u][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_DestroyAndFreeHandles
 *
 * Description   : Destroy and free the handles
 *
 * Param         : [in]uint32_t testcase_id,
 *                 [in]API_MDM_MetadataSet_Handle metadata_handle,
 *                 [in]API_MDM_Request_Handle request_handle,
 *                 [in]SYSTEMSTRING_Handle *content_handle,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR_DestroyAndFreeHandles(uint32_t testcase_id,
                                    API_MDM_MetadataSet_Handle metadata_handle,
                                    API_MDM_Request_Handle request_handle,
                                    SYSTEMLOCATOR_Handle *content_handle)
{
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    STATUS          status = OK; 
    SYSTEM_STATUS   sys_status;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "Test_MDMMRDVR_DestroyAndFreeHandles",
        "[testcase_id]:[%d]------ Entry", testcase_id));

    /* Free Response */
    if(g_test_mdmmrdvr_callbk_response_handle != TEST_MDMMRDVR_INVALID_HANDLE)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_DestroyAndFreeHandles", 
            "APIMdmFreeResponse - called with [g_test_mdmmrdvr_callbk_response_handle]:[0x%x]",
            g_test_mdmmrdvr_callbk_response_handle)); 
        mdm_status = APIMdmFreeResponse(g_test_mdmmrdvr_callbk_response_handle);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_MDMMRDVR_DestroyAndFreeHandles",
                "!!!!! APIMdmFreeResponse Failed, mdm_status:[%d]",
                mdm_status));
            
            status = NOT_OK;        
        }
    }

    /* destroy request */
    if(request_handle != TEST_MDMMRDVR_INVALID_HANDLE)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_DestroyAndFreeHandles", 
            "APIMdmDestroyRequest - called with [request_handle]:[0x%x]",
            request_handle));
        mdm_status = APIMdmDestroyRequest(request_handle);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_DestroyAndFreeHandles",
                "!!!!! APIMdmDestroyRequest Failed, mdm_status:[0x%x]",
                mdm_status));
            
            status = NOT_OK;
        }
    }

    /* destroy metadataset */
    if(metadata_handle != TEST_MDMMRDVR_INVALID_HANDLE)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_MDMMRDVR_DestroyAndFreeHandles",
            "APIMdmDestroyMetaDataSet called with [metadata_handle]:[0x%x]",
            metadata_handle));
        mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_MDMMRDVR_DestroyAndFreeHandles",
                "!!!!!!APIMdmDestroyMetaDataSet Failed, mdm_status:[0x%x]",
                mdm_status));

            status = NOT_OK;
        }
    }

    /* destroy sys locator for content handle */
    if(content_handle != NULL)
    {
        if(content_handle[0] != SYSTEMLOCATOR_NULL_HANDLE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_RichUI_DestroyAndFreeHandles", 
                "SYSTEMLOCATOR_Delete - called with [content_handle[0]]:[0x%x]",
                content_handle[0])); 
        
            sys_status = SYSTEMLOCATOR_Delete(content_handle[0]);
            if(sys_status != SYSTEMLOCATOR_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_RichUI_DestroyAndFreeHandles", 
                    "SYSTEMLOCATOR_Delete failed for content_handle[0], sys_status:[0x%x]", 
                    sys_status));
            }
        }   
        if(content_handle[1] != SYSTEMLOCATOR_NULL_HANDLE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_RichUI_DestroyAndFreeHandles", 
                "SYSTEMLOCATOR_Delete - called with [content_handle[1]]:[0x%x]",
                content_handle[1])); 

            sys_status = SYSTEMLOCATOR_Delete(content_handle[1]);
            if(sys_status != SYSTEMLOCATOR_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_RichUI_DestroyAndFreeHandles", 
                    "SYSTEMLOCATOR_Delete failed for content_handle[1], sys_status:[0x%x]", 
                    sys_status));
            }
        }
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMMRDVR_DestroyAndFreeHandles",
        "[testcase_id]:[%d], status:[%d] ------ Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_GetBaseContentData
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
static STATUS Test_MDMMRDVR_GetBaseContentData(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    API_MDM_DATA    *p_data = NULL;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        start_index = 0; 
    uint32_t        content_count = 0;
    STATUS          status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR_GetBaseContentData",
        "[indx]:[%u],[testcase_id]:[%d] ------ Entry", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

    do
    {
        /* Retrieve Metadata Set */        
        p_data = 
            (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetBaseContentData",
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
                    "Test_MDMMRDVR_GetBaseContentData",
                    "!!!!! APIMalloc Failed for p_base_content_data, p_base_content_data is NULL"));

                status = NOT_OK;
                break;      
            }
            memset(p_data[content_count].request_data_ptr.p_base_content_data, 
                    0x00, 
                    sizeof(API_MDM_BASE_CONTENT_DATA));                     
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_GetBaseContentData", 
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
                "Test_MDMMRDVR_GetBaseContentData",
                "!!!!! APIMdmRetrieveMetaData Failed, mdm_status:[%d]",
                mdm_status));

            status = NOT_OK;
            break;
        }

        status = Test_MDMMRDVR_PrintBaseContentData(p_data,num_contents);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetBaseContentData", 
                "!!!!! Test_MDMMRDVR_PrintBaseContentData Failed for content_count:[%d]-metadata_sub_handle:[0x%x], status:[%d]",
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
        "Test_MDMMRDVR_GetBaseContentData",
        "[testcase_id][status]:[%d][%d] ------ Exit", 
        g_test_mdmmrdvr_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_PrintBaseContentData
 *
 * Description   : Print base content data
 *
 * Param         : [in]API_MDM_DATA *p_data,
 *                 [in]uint32_t num_contents,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMMRDVR_PrintBaseContentData(API_MDM_DATA *p_data,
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
        "Test_MDMMRDVR_PrintBaseContentData",
        "[num_contents]:[%d] ------ Entry", num_contents));

    do
    {
        buffer = (uint8_t*)APIMalloc(TEST_MDMMRDVR_BUFFER_SIZE);
        if(buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_PrintBaseContentData",
                "!!!!! APIMalloc Failed for buffer"));

            status = NOT_OK;
            break;
        }           

        for(content_count = 0; content_count < num_contents; content_count++)
        {
            /* content_id*/
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_PrintBaseContentData", 
                "\n->BASE_CONTENT_DATA \n->content_id:[%s], \n->channel_identifier:[%s]", 
                p_data->request_data_ptr.p_base_content_data->content_identifier,
                p_data->request_data_ptr.p_base_content_data->channel_identifier));

            /* title */
            memset(buffer, 0x00, TEST_MDMMRDVR_BUFFER_SIZE);
            sys_status = SYSTEMSTRING_GetBytes(
                            p_data[content_count].request_data_ptr.p_base_content_data->title,
                            SYSTEMSTRING_ENCODING_UTF8,
                            TEST_MDMMRDVR_BUFFER_SIZE, 
                            &actual_length,
                            buffer);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_PrintBaseContentData", 
                    "!!!!! SYSTEMSTRING_GetBytes Failed for title, with sys_str_handle:[0x%x], sys_status:[0x%x]",
                    (SYSTEMSTRING_Handle*)p_data[content_count].request_data_ptr.p_base_content_data->title,
                    sys_status));

                status = NOT_OK;
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_PrintBaseContentData", 
                "\n->actual_length:[%d], title:[%s]",
                actual_length, buffer));

            /* parental rating info, broadcast_date_time, duration, video_format, end_availability */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_PrintBaseContentData",
                "\n->parental_rating:[%d],\n->broadcast_date_time:[%u],\n->duration:[%u],\n->video_format:[%d],\n->end_availability:[%u]",
                p_data[content_count].request_data_ptr.p_base_content_data->parental_rating_info.parental_rating,
                p_data[content_count].request_data_ptr.p_base_content_data->broadcast_date_time,
                p_data[content_count].request_data_ptr.p_base_content_data->duration,
                p_data[content_count].request_data_ptr.p_base_content_data->video_format,
                p_data[content_count].request_data_ptr.p_base_content_data->end_availability));

            /* series_id, event_id, content_source, content_type, group_type */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_PrintBaseContentData",
                "\n->series_id:[0x%x],\n->event_id:[0x%x],\n->content_source:[0x%x],\n->content_type:[0x%x], ,\n->group_type:[0x%x]",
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
        "Test_MDMMRDVR_PrintBaseContentData", "status:[%d] ------ Exit", 
        status));

    return(status);
}


/******************************************************************************
 * Function Name : Test_MDMMRDVR_GetMetadataForPropSysLoc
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
static STATUS Test_MDMMRDVR_GetMetadataForPropSysLoc(USHORT indx,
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
        "Test_MDMMRDVR_GetMetadataForPropSysLoc",
        "num_contents:[%d], [indx][testcase_id]:[%u][%d] ------ Entry", 
        num_contents, 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

    do
    {
        /* allocate memory */
        p_data = 
            (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropSysLoc",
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
                    g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type;

            p_data[obj_count].request_data_ptr.p_extended_content_data = 
                    (uint32_t *)APIMalloc(sizeof(uint32_t));            
            if(p_data[obj_count].request_data_ptr.p_extended_content_data == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForPropSysLoc",
                    "!!!!! APIMalloc Failed for p_extended_content_data, p_extended_content_data:[0x%x] is NULL"));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_extended_content_data, 
                    0x00, 
                    sizeof(uint32_t));                      
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_GetMetadataForPropSysLoc", 
            "APIMdmRetrieveMetaData - called with \n->metadata_prop_type:[%d],\n->start_index:[%d],\n->num_contents:[%d]\n->metadata_sub_handle:[0x%x]",
            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type,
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
                "Test_MDMMRDVR_GetMetadataForPropSysLoc",
                "!!!!! APIMdmRetrieveMetaData Failed, mdm_status:[0x%x]",
                mdm_status));
            
            status = NOT_OK;
            break;
        }

        buffer = (uint8_t*)APIMalloc(TEST_MDMMRDVR_BUFFER_SIZE);
        if(buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropSysLoc",
                "!!!!! APIMalloc Failed for buffer"));

            status = NOT_OK;
            break;
        }           


        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* print metadata */
            switch(g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type)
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
                            "Test_MDMMRDVR_GetMetadataForPropSysLoc",
                            "SYSTEMLOCATOR_GetIntegerProperty Failed sys_status:[0x%x]", 
                            sys_status));
                    
                        status = NOT_OK;
                    }

                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropSysLoc", 
                        "\n->PDL_ASSET_ID for obj_count:[%d]\n->PDL_ASSET_ID:[%d]", 
                        obj_count, loc_data[0]));
                }
                break;

                /* pdl catalogue id */
                case API_MDM_METADATA_PDL_CATALOGUE_ID:
                {
                    memset(buffer, 0x00, TEST_MDMMRDVR_BUFFER_SIZE);
                    sys_status = SYSTEMLOCATOR_GetStringProperty(
                                    p_data[obj_count].request_data_ptr.p_extended_content_data,
                                    SYSTEMLOCATOR_PROPID_S_URI,
                                    TEST_MDMMRDVR_BUFFER_SIZE, 
                                    buffer);
                    if(sys_status != SYSTEMLOCATOR_STATUS_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_MDMMRDVR_GetMetadataForPropSysLoc",
                            "!!!!! SYSTEMLOCATOR_GetStringProperty Failed for PDL_CATALOGUE_ID, sys_status:[0x%x]",
                            (SYSTEMLOCATOR_Handle*)p_data[obj_count].request_data_ptr.p_extended_content_data,
                            sys_status));
                    
                        status = NOT_OK;
                    }                                       
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropSysLoc", 
                        "\n->PDL_CATALOGUE_ID for obj_count:[%d]\n->PDL_CATALOGUE_ID:[%s]", 
                        obj_count, buffer));
                }
                break;

                /* pdl group id */
                case API_MDM_METADATA_PDL_GROUP_ID:
                {
                    memset(buffer, 0x00, TEST_MDMMRDVR_BUFFER_SIZE);
                    sys_status = SYSTEMLOCATOR_GetStringProperty(
                                    p_data[obj_count].request_data_ptr.p_extended_content_data,
                                    SYSTEMLOCATOR_PROPID_S_URI,
                                    TEST_MDMMRDVR_BUFFER_SIZE, 
                                    buffer);
                    if(sys_status != SYSTEMLOCATOR_STATUS_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_MDMMRDVR_GetMetadataForPropSysLoc",
                            "!!!!! SYSTEMLOCATOR_GetStringProperty Failed for PDL_GROUP_ID, sys_status:[0x%x]",
                            (SYSTEMLOCATOR_Handle*)p_data[obj_count].request_data_ptr.p_extended_content_data,
                            sys_status));
                    
                        status = NOT_OK;
                    }                                       
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropSysLoc", 
                        "\n->PDL_GROUP_ID for obj_count:[%d]\n->PDL_GROUP_ID:[%s]", 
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
                            "Test_MDMMRDVR_GetMetadataForPropSysLoc",
                            "SYSTEMLOCATOR_GetType Failed sys_status:[0x%x]", 
                            sys_status));
                    
                        status = NOT_OK;
                    }
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                        "Test_MDMMRDVR_GetMetadataForPropSysLoc",
                        "SYSTEMLOCATOR_GetType sys_status:[0x%x], locator_type:[%d]", 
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
                                "Test_MDMMRDVR_GetMetadataForPropSysLoc",
                                "SYSTEMLOCATOR_GetIntegerProperty Failed sys_status:[0x%x]", 
                                sys_status));
                    
                            status = NOT_OK;
                        }
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                            "Test_MDMMRDVR_GetMetadataForPropSysLoc",
                            "!!!!! sys_status and locator_type condition check failed"));
                    }
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropSysLoc", 
                        "\n->PROGRAM_ID for obj_count:[%d]\n->PROGRAM_ID:[%d]", 
                        obj_count, loc_data[0]));
                }
                break;

                default:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropSysLoc",
                        "\n->!!!!! default case metadata_prop_type:[%d]\n",
                        g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type));
                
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
        "Test_MDMMRDVR_GetMetadataForPropSysLoc",
        "[indx][testcase_id][status]:[%u][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_GetMetadataForPropInt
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
static STATUS Test_MDMMRDVR_GetMetadataForPropInt(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    API_MDM_DATA    *p_data = NULL;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        start_index = 0;
    uint32_t        obj_count = 0;
    STATUS          status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR_GetMetadataForPropInt",
        "num_contents:[%d], [indx][testcase_id]:[%u][%d] ------ Entry", 
        num_contents, 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

    do
    {
        /* allocate memory */
        p_data = 
            (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropInt",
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
                    g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type;

            p_data[obj_count].request_data_ptr.p_extended_content_data = 
                    (uint32_t *)APIMalloc(sizeof(uint32_t));
            if(p_data[obj_count].request_data_ptr.p_extended_content_data == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForPropInt",
                    "!!!!! APIMalloc Failed for p_extended_content_data, p_extended_content_data:[0x%x] is NULL"));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_extended_content_data, 
                    0x00, 
                    sizeof(uint32_t));                      
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_GetMetadataForPropInt", 
            "APIMdmRetrieveMetaData - called with \n->metadata_prop_type:[%d],\n->start_index:[%d],\n->num_contents:[%d]\n->metadata_sub_handle:[0x%x]",
            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type,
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
                "Test_MDMMRDVR_GetMetadataForPropInt",
                "!!!!! APIMdmRetrieveMetaData Failed, mdm_status:[0x%x]",
                mdm_status));
            
            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* print metadata */
            switch(g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type)
            {
                /* channel number */
                case API_MDM_METADATA_CHANNEL_NUMBER:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropInt",
                        "\n->CHANNEL_NUMBER - for obj_count:[%d]\n->CHANNEL_NUMBER:[%d]",
                        obj_count,
                        *(uint32_t *)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* recorded duration */
                case API_MDM_METADATA_RECORDED_DURATION:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropInt",
                        "\n->RECORDED_DURATION - for obj_count:[%d]\n->RECORDED_DURATION:[%d]",
                        obj_count,
                        *(uint32_t *)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* recorded exception code */
                case API_MDM_METADATA_RECORD_EXCEPTION_CODE:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropInt",
                        "\n->RECORD_EXCEPTION_CODE - for obj_count:[%d]\n->RECORD_EXCEPTION_CODE:[%d]",
                        obj_count,
                        *(uint32_t *)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* disk estimated code */
                case API_MDM_METADATA_DISK_ESTIMATED_SIZE:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropInt",
                        "\n->DISK_ESTIMATED_SIZE - for obj_count:[%d]\n->DISK_ESTIMATED_SIZE:[%d]",
                        obj_count,
                        *(uint32_t *)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* download exception code */
                case API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropInt",
                        "\n->DOWNLOAD_EXCEPTION_CODE - for obj_count:[%d]\n->DOWNLOAD_EXCEPTION_CODE:[%d]",
                        obj_count,
                        *(uint32_t *)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* pdl content type */
                case API_MDM_METADATA_PDL_CONTENT_TYPE:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropInt",
                        "\n->PDL_CONTENT_TYPE - for obj_count:[%d]\n->PDL_CONTENT_TYPE:[%d]",
                        obj_count,
                        *(uint32_t *)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                default:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropInt",
                        "\n->!!!!! default case metadata_prop_type:[%d]\n",
                        g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type));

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
        "Test_MDMMRDVR_GetMetadataForPropInt",
        "[indx][testcase_id][status]:[%d][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_GetMetadataForPropString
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
static STATUS Test_MDMMRDVR_GetMetadataForPropString(USHORT indx,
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
        "Test_MDMMRDVR_GetMetadataForPropString",
        "num_contents:[%d], [indx][testcase_id]:[%d][%d] ------ Entry", 
        num_contents, indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

    do
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_GetMetadataForPropString", 
            "\n->num_contents:[%d] - for content_count:[%d] with metadata_sub_handle:[0x%x] & metadata_prop_type:[%d]",
            num_contents, content_count, metadata_sub_handle[content_count],
            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type));
        
        /* allocate memory */
        p_data = 
            (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropString",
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
                        g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type;

            p_data[obj_count].request_data_ptr.p_extended_content_data = 
                (SYSTEMSTRING_Handle *)APIMalloc(sizeof(SYSTEMSTRING_Handle));
            if(p_data[obj_count].request_data_ptr.p_extended_content_data == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForPropString",
                    "!!!!! APIMalloc Failed for p_extended_content_data, p_extended_content_data is NULL"));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_extended_content_data, 
                    0x00, 
                    sizeof(SYSTEMSTRING_Handle));                       
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_GetMetadataForPropString", 
            "APIMdmRetrieveMetaData - called with \n->metadata_prop_type:[%d],\n->start_index:[%d],\n->num_contents:[%d]\n->metadata_sub_handle:[0x%x]",
            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type,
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
                "Test_MDMMRDVR_GetMetadataForPropString",
                "!!!!! APIMdmRetrieveMetaData Failed, mdm_status:[0x%x]",
                mdm_status));
            
            status = NOT_OK;
            break;
        }

        /* allocate memory */
        buffer = (uint8_t*)APIMalloc(TEST_MDMMRDVR_BUFFER_SIZE);
        if(buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropString",
                "!!!!! APIMalloc Failed for buffer"));
            
            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            memset(buffer, 0x00, TEST_MDMMRDVR_BUFFER_SIZE);

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropString",
                "SYSTEMSTRING_GetBytes called with sys str handle:[0x%x]",
                (SYSTEMSTRING_Handle*)p_data[obj_count].request_data_ptr.p_extended_content_data));
            sys_status = SYSTEMSTRING_GetBytes(
                            *(SYSTEMSTRING_Handle*)(p_data[obj_count].request_data_ptr.p_extended_content_data),
                            SYSTEMSTRING_ENCODING_UTF8,
                            TEST_MDMMRDVR_BUFFER_SIZE,
                            &actual_length,
                            buffer);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForPropString", 
                    "!!!!! SYSTEMSTRING_GetBytes Failed, sys_status:[0x%x]",
                    sys_status));
                
                status = NOT_OK;
            }

            /* print meta data */
            switch(g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type)
            {
                /* object_id */
                case API_MDM_METADATA_OBJECT_ID:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropString",
                        "\n->OBJECT_ID - for obj_count:[%d]\n->actual_length:[%d] ->OBJECT_ID:[%s]",
                        obj_count, actual_length, buffer)); 
                }
                break;

                /* channel_name */
                case API_MDM_METADATA_CHANNEL_NAME:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropString",
                        "\n->CHANNEL_NAME - for obj_count:[%d]\n->actual_length:[%d] ->CHANNEL_NAME:[%s]",
                        obj_count, actual_length, buffer)); 
                }
                break;

                /* disk_quota_name */
                case API_MDM_METADATA_DISK_QUOTA_NAME:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropString",
                        "\n->DISK_QUOTA_NAME - for obj_count:[%d]\n->actual_length:[%d] ->DISK_QUOTA_NAME:[%s]",
                        obj_count, actual_length, buffer)); 
                }
                break;

                /* signup_crid_info */
                case API_MDM_METADATA_SIGNUP_CRID_INFO:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropString",
                        "\n->SIGNUP_CRID_INFO - for obj_count:[%d]\n->actual_length:[%d] ->SIGNUP_CRID_INFO:[%s]",
                        obj_count, actual_length, buffer)); 
                }
                break;

                /* oppv_opcode */
                case API_MDM_METADATA_OPPV_OPCODE:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropString",
                        "\n->OPPV_OPCODE - for obj_count:[%d]\n->actual_length:[%d] ->OPPV_OPCODE:[%s]",
                        obj_count, actual_length, buffer)); 
                }
                break;

                /* content_uri */
                case API_MDM_METADATA_CONTENT_URI:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropString",
                        "\n->CONTENT_URI - for obj_count:[%d]\n->actual_length:[%d] ->CONTENT_URI:[%s]",
                        obj_count, actual_length, buffer)); 
                }
                break;

                /* synopsis */
                case API_MDM_METADATA_SYNOPSIS:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropString",
                        "\n->SYNOPSIS - for obj_count:[%d]\n->actual_length:[%d] ->SYNOPSIS:[%s]",
                        obj_count, actual_length, buffer)); 
                }
                break;

                /* long synopsis */
                case API_MDM_METADATA_LONG_SYNOPSIS:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropString",
                        "\n->LONG_SYNOPSIS - for obj_count:[%d]\n->actual_length:[%d] ->LONG_SYNOPSIS:[%s]",
                        obj_count, actual_length, buffer)); 
                }
                break;

                default:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropString",
                        "!!!!! default case metadata_prop_type:[%d]\n",
                        g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type)); 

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
        "Test_MDMMRDVR_GetMetadataForPropString",
        "[indx][testcase_id][status]:[%d][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_GetMetadataForPropBool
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
static STATUS Test_MDMMRDVR_GetMetadataForPropBool(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    API_MDM_DATA    *p_data = NULL;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        start_index = 0;
    uint32_t        obj_count = 0;
    STATUS          status = OK;

    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR_GetMetadataForPropBool",
        "num_contents:[%d], [indx][testcase_id]:[%d][%d] ------ Entry", 
        num_contents,
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

    do
    {
        /* allocate memory */
        p_data = 
            (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropBool",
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
                        g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type;

            p_data[obj_count].request_data_ptr.p_extended_content_data = 
                (CMDC_API_Boolean_Type_t *)APIMalloc(sizeof(CMDC_API_Boolean_Type_t));
            if(p_data[obj_count].request_data_ptr.p_extended_content_data == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForPropBool",
                    "!!!!! APIMalloc Failed for p_extended_content_data, p_extended_content_data is NULL"));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_extended_content_data, 
                    0x00, 
                    sizeof(CMDC_API_Boolean_Type_t));                       
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_GetMetadataForPropBool", 
            "APIMdmRetrieveMetaData - called with \n->metadata_prop_type:[%d],\n->start_index:[%d],\n->num_contents:[%d]\n->metadata_sub_handle:[0x%x]",
            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type,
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
                "Test_MDMMRDVR_GetMetadataForPropBool",
                "!!!!! APIMdmRetrieveMetaData Failed, mdm_status:[0x%x]",
                mdm_status));

            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* print metadata */
            switch(g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type)
            {
                /* restricted_flag */
                case API_MDM_METADATA_RESTRICTED_FLAG:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropBool",
                        "\n->RESTRICTED_FLAG - for obj_count:[%d]\n->RESTRICTED_FLAG:[%d]",
                        obj_count,
                        *(CMDC_API_Boolean_Type_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* playing_flag */
                case API_MDM_METADATA_PLAYING_FLAG:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropBool",
                        "\n->PLAYING_FLAG - for obj_count:[%d]\n->PLAYING_FLAG:[%d]",
                        obj_count,
                        *(CMDC_API_Boolean_Type_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* keep_flag */
                case API_MDM_METADATA_KEEP_FLAG:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropBool",
                        "\n->KEEP_FLAG - for obj_count:[%d]\n->KEEP_FLAG:[%d]",
                        obj_count,
                        *(CMDC_API_Boolean_Type_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* locked_flag */
                case API_MDM_METADATA_LOCKED_FLAG:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropBool",
                        "\n->LOCKED_FLAG - for obj_count:[%d]\n->LOCKED_FLAG:[%d]",
                        obj_count,
                        *(CMDC_API_Boolean_Type_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* viewed_flag */
                case API_MDM_METADATA_VIEWED_FLAG:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropBool",
                        "\n->VIEWED_FLAG - for obj_count:[%d]\n->VIEWED_FLAG:[%d]",
                        obj_count,
                        *(CMDC_API_Boolean_Type_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* fully_viewed */
                case API_MDM_METADATA_IS_FULLY_VIEWED:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropBool",
                        "\n->IS_FULLY_VIEWED - for obj_count:[%d]\n->IS_FULLY_VIEWED:[%d]",
                        obj_count,
                        *(CMDC_API_Boolean_Type_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* playback_available_status */
                case API_MDM_METADATA_PLAYBACK_AVAILABLE_STATUS:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropBool",
                        "\n->PLAYBACK_AVAILABLE_STATUS - for obj_count:[%d]\n->PLAYBACK_AVAILABLE_STATUS:[%d]",
                        obj_count,
                        *(CMDC_API_Boolean_Type_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                default:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropBool",
                        "\n->!!!!! default case metadata_prop_type:[%d]\n",
                        g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type)); 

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
        "Test_MDMMRDVR_GetMetadataForPropBool",
        "[indx][testcase_id][status]:[%d][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_GetMetadataForPropDateTime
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
static STATUS Test_MDMMRDVR_GetMetadataForPropDateTime(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    API_MDM_DATA    *p_data = NULL;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        start_index = 0;
    uint32_t        obj_count = 0;
    STATUS          status = OK;

    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR_GetMetadataForPropDateTime",
        "num_contents:[%d], [indx][testcase_id]:[%d][%d] ------ Entry", 
        num_contents,
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

    do
    {
        /* allocate memory */
        p_data = 
            (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropDateTime",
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
                        g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type;

            p_data[obj_count].request_data_ptr.p_extended_content_data = 
                (SYSTEMTIME_TIMEDATE *)APIMalloc(sizeof(SYSTEMTIME_TIMEDATE));
            if(p_data[obj_count].request_data_ptr.p_extended_content_data == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForPropDateTime",
                    "!!!!! APIMalloc Failed for p_extended_content_data, p_extended_content_data is NULL"));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_extended_content_data, 
                    0x00, 
                    sizeof(SYSTEMTIME_TIMEDATE));                       
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_GetMetadataForPropDateTime", 
            "APIMdmRetrieveMetaData - called with \n->metadata_prop_type:[%d],\n->start_index:[%d],\n->num_contents:[%d]\n->metadata_sub_handle:[0x%x]",
            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type,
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
                "Test_MDMMRDVR_GetMetadataForPropDateTime",
                "!!!!! APIMdmRetrieveMetaData Failed, mdm_status:[0x%x]",
                mdm_status));

            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* print metadata */
            switch(g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type)
            {
                /* booking_time */
                case API_MDM_METADATA_BOOKING_TIME:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropDateTime",
                        "\n->BOOKING_TIME - for obj_count:[%d]\n->BOOKING_TIME:[%d]",
                        obj_count,
                        *(SYSTEMTIME_TIMEDATE*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* recorded_start_date_time */
                case API_MDM_METADATA_RECORDED_START_DATE_TIME:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropDateTime",
                        "\n->RECORDED_START_DATE_TIME - for obj_count:[%d]\n->RECORDED_START_DATE_TIME:[%d]",
                        obj_count,
                        *(SYSTEMTIME_TIMEDATE*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                default:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropDateTime",
                        "\n->!!!!! default case metadata_prop_type:[%d]\n",
                        g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type)); 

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
        "Test_MDMMRDVR_GetMetadataForPropDateTime",
        "[indx][testcase_id][status]:[%d][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_GetMetadataForPropEnum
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
static STATUS Test_MDMMRDVR_GetMetadataForPropEnum(USHORT indx,
                                    uint32_t num_contents,
                                    API_MDM_Object_Handle *metadata_sub_handle)
{
    API_MDM_DATA    *p_data = NULL;
    API_MDM_STATUS  mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        start_index = 0;
    uint32_t        obj_count = 0;
    STATUS          status = OK;

    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR_GetMetadataForPropEnum",
        "num_contents:[%d], [indx][testcase_id]:[%d][%d] ------ Entry", 
        num_contents,
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

    do
    {
        /* allocate memory */
        p_data = 
            (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropEnum",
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
                        g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type;

            p_data[obj_count].request_data_ptr.p_extended_content_data = 
                (uint32_t *)APIMalloc(sizeof(uint32_t));
            if(p_data[obj_count].request_data_ptr.p_extended_content_data == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForPropEnum",
                    "!!!!! APIMalloc Failed for p_extended_content_data, p_extended_content_data is NULL"));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_extended_content_data, 
                    0x00, 
                    sizeof(uint32_t));                      
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_GetMetadataForPropEnum", 
            "APIMdmRetrieveMetaData - called with \n->metadata_prop_type:[%d],\n->start_index:[%d],\n->num_contents:[%d]\n->metadata_sub_handle:[0x%x]",
            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type,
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
                "Test_MDMMRDVR_GetMetadataForPropEnum",
                "!!!!! APIMdmRetrieveMetaData Failed, mdm_status:[0x%x]",
                mdm_status));

            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* print metadata */
            switch(g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type)
            {
                /* record_status */
                case API_MDM_METADATA_RECORD_STATUS:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropEnum",
                        "\n->RECORD_STATUS - for obj_count:[%d]\n->RECORD_STATUS:[%d]",
                        obj_count,
                        *(uint32_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* content_status */
                case API_MDM_METADATA_CONTENT_STATUS:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropEnum",
                        "\n->CONTENT_STATUS - for obj_count:[%d]\n->CONTENT_STATUS:[%d]",
                        obj_count,
                        *(uint32_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* reminder_status */
                case API_MDM_METADATA_REMINDER_STATUS:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropEnum",
                        "\n->REMINDER_STATUS - for obj_count:[%d]\n->REMINDER_STATUS:[%d]",
                        obj_count,
                        *(uint32_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* service_type */
                case API_MDM_METADATA_SERVICE_TYPE:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropEnum",
                        "\n->SERVICE_TYPE - for obj_count:[%d]\n->SERVICE_TYPE:[%d]",
                        obj_count,
                        *(uint32_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* download_status */
                case API_MDM_METADATA_DOWNLOAD_STATUS:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropEnum",
                        "\n->DOWNLOAD_STATUS - for obj_count:[%d]\n->DOWNLOAD_STATUS:[%d]",
                        obj_count,
                        *(uint32_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                /* pdl_content_type */
                case API_MDM_METADATA_PDL_CONTENT_TYPE:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropEnum",
                        "\n->PDL_CONTENT_TYPE - for obj_count:[%d]\n->PDL_CONTENT_TYPE:[%d]",
                        obj_count,
                        *(uint32_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data)));
                }
                break;

                default:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropEnum",
                        "\n->!!!!! default case metadata_prop_type:[%d]\n",
                        g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type)); 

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
        "Test_MDMMRDVR_GetMetadataForPropEnum",
        "[indx][testcase_id][status]:[%d][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_GetMetadataForProp64bitData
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
static STATUS Test_MDMMRDVR_GetMetadataForProp64bitData(USHORT indx,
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
        "Test_MDMMRDVR_GetMetadataForProp64bitData",
        "num_contents:[%d], [indx][testcase_id]:[%d][%d] ------ Entry", 
        num_contents,
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

    do
    {
        /* allocate memory */
        p_data = 
            (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForProp64bitData",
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
                        g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type;

            p_data[obj_count].request_data_ptr.p_extended_content_data = 
                (xuint64_t *)APIMalloc(sizeof(xuint64_t));
            if(p_data[obj_count].request_data_ptr.p_extended_content_data == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForProp64bitData",
                    "!!!!! APIMalloc Failed for p_extended_content_data, p_extended_content_data is NULL"));

                status = NOT_OK;
                break;      
            }
            memset(p_data[obj_count].request_data_ptr.p_extended_content_data, 
                    0x00, 
                    sizeof(xuint64_t));                     
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_GetMetadataForProp64bitData", 
            "APIMdmRetrieveMetaData - called with \n->metadata_prop_type:[%d],\n->start_index:[%d],\n->num_contents:[%d]\n->metadata_sub_handle:[0x%x]",
            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type,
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
                "Test_MDMMRDVR_GetMetadataForProp64bitData",
                "!!!!! APIMdmRetrieveMetaData Failed, mdm_status:[0x%x]",
                mdm_status));

            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* print meta data */
            switch(g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type)
            {
                /* record size */
                case API_MDM_METADATA_RECORD_SIZE:
                {
                    msb = 0; lsb = 0;
                    msb = xuint64_t_high((xuint64_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data));
                    lsb = xuint64_t_low((xuint64_t*)(p_data[obj_count].request_data_ptr.p_extended_content_data));
                    
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForProp64bitData", 
                        "\n->RECORD_SIZE - for obj_count:[%d]\n->RECORD_SIZE-[msb][lsb]:[0x%x][0x%x]",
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
                        "Test_MDMMRDVR_GetMetadataForProp64bitData", 
                        "\n->LAST_PLAYBACK_POSITION - for obj_count:[%d]\n->LAST_PLAYBACK_POSITION-[msb][lsb]:[0x%x][0x%x]",
                        obj_count, msb, lsb));
                }
                break;

                default:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForProp64bitData",
                        "!!!!! default case metadata_prop_type:[%d]\n",
                        g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type));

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
        "Test_MDMMRDVR_GetMetadataForProp64bitData",
        "[indx][testcase_id][status]:[%d][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_GetMetadataForPropGenre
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
static STATUS Test_MDMMRDVR_GetMetadataForPropGenre(USHORT indx,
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
        "Test_MDMMRDVR_GetMetadataForPropGenre",
        "num_contents:[%d], [indx][testcase_id]:[%d][%d] ------ Entry", 
        num_contents,indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

    do
    {           
        /* allocate memory */
        p_data = (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropGenre",
                "!!!!! APIMalloc FAILED for content_count:[%d] p_data is NULL"));

            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type;
            
            p_data[obj_count].request_data_ptr.p_content_genre = 
                (API_MDM_CONTENT_GENRE_DETAILS*)APIMalloc(sizeof(API_MDM_CONTENT_GENRE_DETAILS));
            if(p_data[obj_count].request_data_ptr.p_content_genre == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForPropGenre",
                    "!!!!! APIMalloc FAILED for obj_count:[%d] p_content_genre is NULL",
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
            "Test_MDMMRDVR_GetMetadataForPropGenre", 
            "APIMdmRetrieveMetaData - called for content_count:[%d] with \n->metadata_sub_handle:[0x%x],\n->start_index:[%d],\n->num_contents:[%d]",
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
                "Test_MDMMRDVR_GetMetadataForPropGenre",
                "!!!!! APIMdmRetrieveMetaData Failed for content_count:[%d], mdm_status:[0x%x]",
                content_count, mdm_status));

            status = NOT_OK;
            break;
        }

        buffer = (uint8_t*)APIMalloc(TEST_MDMMRDVR_BUFFER_SIZE);
        if(buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropGenre ",
                "!!!!! APIMalloc Failed for content_count:[%d] for buffer",
                content_count));
            
            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* genre name */
            if(p_data[obj_count].request_data_ptr.p_content_genre->genre_name != NULL)
            {
                memset(buffer, 0x00, TEST_MDMMRDVR_BUFFER_SIZE);
                sys_status = SYSTEMSTRING_GetBytes(
                                    p_data[obj_count].request_data_ptr.p_content_genre->genre_name,
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    TEST_MDMMRDVR_BUFFER_SIZE,
                                    &actual_length,
                                    buffer);
                if(sys_status != SYSTEMSTRING_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMMRDVR_GetMetadataForPropGenre", 
                        "!!!!! SYSTEMSTRING_GetBytes Failed for genre_name, with sys_str_handle:[0x%x], sys_status:[0x%x]",
                        (SYSTEMSTRING_Handle*)p_data[obj_count].request_data_ptr.p_content_genre->genre_name,
                        sys_status));
                    
                    status = NOT_OK;
                }
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForPropGenre",
                    "\n->GENRE_LIST - for content_count:[%d] for obj_count:[%d]\n-> actual_length:[%d], genre_name:[%s]",
                    content_count, obj_count, actual_length, buffer));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForPropGenre",
                    "\n->GENRE_LIST - sys_str handle is NULL genre_name currently not supported by MDM"));
            }

            /* genre & sub-genre */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropGenre",
                "\n->genre:[%d],\n->sub_genre[%d]",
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
        "Test_MDMMRDVR_GetMetadataForPropGenre",
        "[indx][testcase_id][status]:[%d][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id,status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_GetMetadataForPropPurchaseInfo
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
static STATUS Test_MDMMRDVR_GetMetadataForPropPurchaseInfo(USHORT indx,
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
        "Test_MDMMRDVR_GetMetadataForPropPurchaseInfo",
        "num_contents:[%d], [indx][testcase_id]:[%d][%d] ------ Entry", 
        num_contents,indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

    do
    {           
        /* allocate memory */
        p_data = (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropPurchaseInfo",
                "!!!!! APIMalloc FAILED for content_count:[%d] p_data is NULL"));

            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type;
            
            p_data[obj_count].request_data_ptr.p_purchase_info = 
                (API_MDM_PURCHASE_INFO_DETAILS*)APIMalloc(sizeof(API_MDM_PURCHASE_INFO_DETAILS));
            if(p_data[obj_count].request_data_ptr.p_purchase_info == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForPropPurchaseInfo",
                    "!!!!! APIMalloc FAILED for obj_count:[%d] p_purchase_info is NULL",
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
            "Test_MDMMRDVR_GetMetadataForPropPurchaseInfo", 
            "APIMdmRetrieveMetaData - called for content_count:[%d] with \n->metadata_sub_handle:[0x%x],\n->start_index:[%d],\n->num_contents:[%d]",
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
                "Test_MDMMRDVR_GetMetadataForPropPurchaseInfo",
                "!!!!! APIMdmRetrieveMetaData Failed for content_count:[%d], mdm_status:[0x%x]",
                content_count, mdm_status));

            status = NOT_OK;
            break;
        }

        buffer = (uint8_t*)APIMalloc(TEST_MDMMRDVR_BUFFER_SIZE);
        if(buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropPurchaseInfo ",
                "!!!!! APIMalloc Failed for content_count:[%d] for buffer",
                content_count));
            
            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* purchase_packet */
            memset(buffer, 0x00, TEST_MDMMRDVR_BUFFER_SIZE);
            sys_status = SYSTEMSTRING_GetBytes(
                                p_data[obj_count].request_data_ptr.p_purchase_info->purchase_packet,
                                SYSTEMSTRING_ENCODING_UTF8,
                                TEST_MDMMRDVR_BUFFER_SIZE,
                                &actual_length,
                                buffer);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForPropPurchaseInfo", 
                    "!!!!! SYSTEMSTRING_GetBytes Failed for purchase_packet, with sys_str_handle:[0x%x], sys_status:[0x%x]",
                    (SYSTEMSTRING_Handle*)p_data[obj_count].request_data_ptr.p_purchase_info->purchase_packet,
                    sys_status));
                
                status = NOT_OK;
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropPurchaseInfo",
                "\n->PURCHASE_INFO - for obj_count:[%d]\n-> actual_length:[%d], purchase_packet:[%s]",
                obj_count, actual_length, buffer));
            
            /* is_purchase_packet_valid */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropPurchaseInfo",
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
        "Test_MDMMRDVR_GetMetadataForPropPurchaseInfo",
        "[indx][testcase_id][status]:[%d][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id,status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_GetMetadataForPropContentInstance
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
static STATUS Test_MDMMRDVR_GetMetadataForPropContentInstance(USHORT indx,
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
        "Test_MDMMRDVR_GetMetadataForPropContentInstance",
        "num_contents:[%d], [indx][testcase_id]:[%d][%d] ------ Entry", 
        num_contents,indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

    do
    {           
        /* allocate memory */
        p_data = (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropContentInstance",
                "!!!!! APIMalloc FAILED for content_count:[%d] p_data is NULL"));

            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type;
            
            p_data[obj_count].request_data_ptr.p_content_instance = 
                (API_MDM_CONTENT_INSTANCE_DELIVERY*)APIMalloc(sizeof(API_MDM_CONTENT_INSTANCE_DELIVERY));
            if(p_data[obj_count].request_data_ptr.p_content_instance == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForPropContentInstance",
                    "!!!!! APIMalloc FAILED for obj_count:[%d] p_content_instance is NULL",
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
            "Test_MDMMRDVR_GetMetadataForPropContentInstance", 
            "APIMdmRetrieveMetaData - called for content_count:[%d] with \n->metadata_sub_handle:[0x%x],\n->start_index:[%d],\n->num_contents:[%d]",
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
                "Test_MDMMRDVR_GetMetadataForPropContentInstance",
                "!!!!! APIMdmRetrieveMetaData Failed for content_count:[%d], mdm_status:[0x%x]",
                content_count, mdm_status));

            status = NOT_OK;
            break;
        }

        buffer = (uint8_t*)APIMalloc(TEST_MDMMRDVR_BUFFER_SIZE);
        if(buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropContentInstance ",
                "!!!!! APIMalloc Failed for content_count:[%d] for buffer",
                content_count));
            
            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            /* uri */
            memset(buffer, 0x00, TEST_MDMMRDVR_BUFFER_SIZE);
            sys_status = SYSTEMSTRING_GetBytes(
                                p_data[obj_count].request_data_ptr.p_content_instance->uri,
                                SYSTEMSTRING_ENCODING_UTF8,
                                TEST_MDMMRDVR_BUFFER_SIZE,
                                &actual_length,
                                buffer);
            if(sys_status != SYSTEMSTRING_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForPropContentInstance", 
                    "!!!!! SYSTEMSTRING_GetBytes Failed for uri, with sys_str_handle:[0x%x], sys_status:[0x%x]",
                    (SYSTEMSTRING_Handle*)p_data[obj_count].request_data_ptr.p_content_instance->uri,
                    sys_status));
                
                status = NOT_OK;
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropContentInstance",
                "\n->CONTENT_INSTANCE_DELIVERY - for obj_count:[%d]\n-> actual_length:[%d], uri:[%s]",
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
        "Test_MDMMRDVR_GetMetadataForPropContentInstance",
        "[indx][testcase_id][status]:[%d][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id,status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_GetMetadataForPropBookingDetails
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
static STATUS Test_MDMMRDVR_GetMetadataForPropBookingDetails(USHORT indx,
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
        "Test_MDMMRDVR_GetMetadataForPropBookingDetails",
        "num_contents:[%d], [indx][testcase_id]:[%d][%d] ------ Entry", 
        num_contents,indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

    do
    {           
        /* allocate memory */
        p_data = (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropBookingDetails",
                "!!!!! APIMalloc FAILED for content_count:[%d] p_data is NULL"));

            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type;
            
            p_data[obj_count].request_data_ptr.p_booking_details = 
                (API_MDM_BOOKING_DETAILS*)APIMalloc(sizeof(API_MDM_BOOKING_DETAILS));
            if(p_data[obj_count].request_data_ptr.p_booking_details == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForPropBookingDetails",
                    "!!!!! APIMalloc FAILED for obj_count:[%d] p_booking_details is NULL",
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
            "Test_MDMMRDVR_GetMetadataForPropBookingDetails", 
            "APIMdmRetrieveMetaData - called for content_count:[%d] with \n->metadata_sub_handle:[0x%x],\n->start_index:[%d],\n->num_contents:[%d]",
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
                "Test_MDMMRDVR_GetMetadataForPropBookingDetails",
               "!!!!! APIMdmRetrieveMetaData Failed for content_count:[%d], mdm_status:[0x%x]",
                content_count, mdm_status));

            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {           
            /* booking_type,  base_type, booking_source */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropBookingDetails",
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
        "Test_MDMMRDVR_GetMetadataForPropBookingDetails",
        "[indx][testcase_id][status]:[%d][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id,status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_GetMetadataForPropRecordDetails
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
static STATUS Test_MDMMRDVR_GetMetadataForPropRecordDetails(USHORT indx,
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
        "Test_MDMMRDVR_GetMetadataForPropRecordDetails",
        "num_contents:[%d], [indx][testcase_id]:[%d][%d] ------ Entry", 
        num_contents,indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

    do
    {           
        /* allocate memory */
        p_data = (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropRecordDetails",
                "!!!!! APIMalloc FAILED for content_count:[%d] p_data is NULL"));

            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type;
            
            p_data[obj_count].request_data_ptr.p_record_details = 
                (API_MDM_RECORD_DETAILS*)APIMalloc(sizeof(API_MDM_RECORD_DETAILS));
            if(p_data[obj_count].request_data_ptr.p_record_details == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForPropRecordDetails",
                    "!!!!! APIMalloc FAILED for obj_count:[%d] p_record_details is NULL",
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
            "Test_MDMMRDVR_GetMetadataForPropRecordDetails", 
            "APIMdmRetrieveMetaData - called for content_count:[%d] with \n->metadata_sub_handle:[0x%x],\n->start_index:[%d],\n->num_contents:[%d]",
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
                "Test_MDMMRDVR_GetMetadataForPropRecordDetails",
                "!!!!! APIMdmRetrieveMetaData Failed for content_count:[%d], mdm_status:[0x%x]",
                content_count, mdm_status));

            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {           
            /* record_status,  content_status */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropRecordDetails",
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
        "Test_MDMMRDVR_GetMetadataForPropRecordDetails",
        "[indx][testcase_id][status]:[%d][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id,status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMMRDVR_GetMetadataForPropDrmFlags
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
static STATUS Test_MDMMRDVR_GetMetadataForPropDrmFlags(USHORT indx,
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
        "Test_MDMMRDVR_GetMetadataForPropDrmFlags",
        "num_contents:[%d], [indx][testcase_id]:[%d][%d] ------ Entry", 
        num_contents,indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));

    do
    {           
        /* allocate memory */
        p_data = (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_contents);
        if(p_data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropDrmFlags",
                "!!!!! APIMalloc FAILED for content_count:[%d] p_data is NULL"));

            status = NOT_OK;
            break;      
        }                   
        memset(p_data, 
                0x00, 
                (sizeof(API_MDM_DATA) * num_contents));                      

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {
            p_data[obj_count].metadata_property_type = 
            g_test_mdmmrdvr_tc_input_params[indx].metadata_prop_type;
            
            p_data[obj_count].request_data_ptr.p_content_drm_flags = 
                (API_MDM_CONTENT_DRM_FLAGS*)APIMalloc(sizeof(API_MDM_CONTENT_DRM_FLAGS));
            if(p_data[obj_count].request_data_ptr.p_content_drm_flags == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_GetMetadataForPropDrmFlags",
                    "!!!!! APIMalloc FAILED for obj_count:[%d] p_content_drm_flags is NULL",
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
            "Test_MDMMRDVR_GetMetadataForPropDrmFlags", 
            "APIMdmRetrieveMetaData - called for content_count:[%d] with \n->metadata_sub_handle:[0x%x],\n->start_index:[%d],\n->num_contents:[%d]",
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
                "Test_MDMMRDVR_GetMetadataForPropDrmFlags",
                "!!!!! APIMdmRetrieveMetaData Failed for content_count:[%d], mdm_status:[0x%x]",
                content_count, mdm_status));

            status = NOT_OK;
            break;
        }

        for(obj_count = 0; obj_count < num_contents; obj_count++)
        {           
            /* is_ippv, is_oppv */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_GetMetadataForPropDrmFlags",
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
        "Test_MDMMRDVR_GetMetadataForPropDrmFlags",
        "[indx][testcase_id][status]:[%d][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id,status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_MDMMRDVR_PropertiesCallBack
*
*  Description     : session properties callback
*
*  Parameters      : [in]NAV_SESSION_TYPE session_type
*                  : [in]NAV_OPERATION_HANDLE session_handle
*                  : [out]NAV_SESSION_PROPERTY *properties
*                  : [out]NAV_USHORT num_properties_requested
*
*  Returns         : NAV_API_STATUS - NAV_API_STATUS_OK - On Success
*                  :                - NAV_API_STATUS_NOT_OK - On Failure
*
*******************************************************************************/
NAV_API_STATUS Test_MDMMRDVR_PropertiesCallBack(
                            NAV_SESSION_TYPE        session_type,
                            NAV_OPERATION_HANDLE    session_handle,
                            NAV_SESSION_PROPERTY    *properties,
                            NAV_USHORT              num_properties_requested)
{

    f_test_mdmmrdvr_properties_list = num_properties_requested;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
        "Test_MDMMRDVR_PropertiesCallBack",
        "<<<<<<<<<<<<<<<<< PROPERTIES CALL BACK FUNC >>>>>>>>>>>>>>>>>>>>> [\n]num_properties_requested:[%u], query_status:[%u]", 
        num_properties_requested, properties->status));

    CoreDroidSemPost();
} 

/*******************************************************************************
*
*  Function Name   : Test_MDMMRDVR_DiscoveryCallBack
*
*  Description     : Callback for discovery
*
*  Parameters      : [out]NAV_OPERATION_HANDLE      discovery_session_handle
*                  : [out]NAV_ULONG                 device_number
*                  : [out]NAV_DEVICE_NOTIFY_TYPE    ntfy_type
*                  : [out]NAV_API_TYPE              api_type
*                  : [out]NAV_USHORT                upnp_error_code
*
*  Returns         : NAV_API_STATUS - NAV_STATUS_OK      - on SUCCESS
*                                     NAV_STATUS_NOT_OK  - on FAILURE
*
*******************************************************************************/
NAV_API_STATUS Test_MDMMRDVR_DiscoveryCallBack(
                            NAV_OPERATION_HANDLE      discovery_session_handle,
                            NAV_ULONG                 device_number,
                            NAV_DEVICE_NOTIFY_TYPE    ntfy_type,
                            NAV_API_TYPE              api_type,
                            NAV_USHORT                upnp_error_code)
{
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
        "Test_MDMMRDVR_DiscoveryCallBack",
        "<<<<<<<<<<<<<<<<< DISCOVERY CALL BACK FUNC >>>>>>>>>>>>>>>>>>>>>\n device_number:[%u], api_type:[%u], ntfy_type:[%u], upnp_error_code:[%u], discovery_session_handle:[%u]",
        device_number, 
        api_type, 
        ntfy_type, 
        upnp_error_code, 
        discovery_session_handle));
    
    if(device_number != 0)
    {
        f_test_mdmmrdvr_device_count++;
    }

    /* CoreDroidSemPost(); */ /* Instead of SemPend using OSTimeDly in the API
    						   * Because, This callback is returned multiple times for each device discovered
    						   */
    
    return (NAV_STATUS_OK);  /* pc lint 533 */
}

/*******************************************************************************
*
*  Function Name   : Test_MDMMRDVR_BrowsingCallBack
*
*  Description     : Callback funtion for browse
*
*  Parameters      : [out]NAV_OPERATION_HANDLE browse_session_handle,
*                  : [out]void *browse_response,
*                  : [out]NAV_BROWSE_NOTIFY_TYPE ntfy_type,
*                  : [out]NAV_API_TYPE api_type,
*                  : [out]NAV_INT32 upnp_error_code,
*                  : [out]NAV_USER_COOKIE user_ctx 
*
*  Returns         : NAV_API_STATUS - NAV_API_STATUS_OK      - on SUCCESS
*                                     NAV_API_STATUS_NOT_OK  - on FAILURE
*
*******************************************************************************/
NAV_API_STATUS Test_MDMMRDVR_BrowsingCallBack(
                                    NAV_OPERATION_HANDLE browse_session_handle,
                                    void *browse_response,
                                    NAV_BROWSE_NOTIFY_TYPE ntfy_type,
                                    NAV_API_TYPE api_type,
                                    NAV_INT32 upnp_error_code,
                                    NAV_USER_COOKIE user_ctx )
{

    memcpy(&g_test_mdmmrdvr_browse_response, 
           (NAV_BROWSE_RESPONSE *)browse_response, sizeof(NAV_BROWSE_RESPONSE));

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_MDMMRDVR_BrowsingCallBack",
        "\n->api_type:[%u], \n->ntfy_type:[%u], \n->upnp_error_code:[%u], \n->Resp_handle:[%u], \n->browse_session_handle:[%u]",
        api_type, 
        ntfy_type, 
        upnp_error_code, 
        g_test_mdmmrdvr_browse_response.mrdvr_resp_handle,
        browse_session_handle));

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_MDMMRDVR_BrowsingCallBack",
        "\n->BrowseResponseType:[%u], \n->Total_count:[%u], \n->Display_count:[%u], \n->containers:[%u], \n->items:[%u]",
        g_test_mdmmrdvr_browse_response.type, 
        g_test_mdmmrdvr_browse_response.total_count, 
        g_test_mdmmrdvr_browse_response.number_returned, 
        g_test_mdmmrdvr_browse_response.containers_returned,
        g_test_mdmmrdvr_browse_response.items_returned));

    f_test_mdmmrdvr_browsing_cl_bk_st = TRUE;

    CoreDroidSemPost();
}

/*******************************************************************************
*
*  Function Name   : Test_MDMMRDVR_BrowDestroyHandles
*
*  Description     : Destroy Browse handles
*
*  Parameters      : [in]PARAMBAG_PARAMETER_BAG param_bag,
*                  : [in]NAV_OPERATION_HANDLE  browse_handle,
*                  : [in]NAV_ULONG resp_handle
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_MDMMRDVR_BrowDestroyHandles(
                                        PARAMBAG_PARAMETER_BAG param_bag,
                                        NAV_OPERATION_HANDLE   browse_handle,
                                        NAV_ULONG              resp_handle)
{
    STATUS              status = OK;
    PARAMBAG_API_STATUS parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS      navigator_status = NAV_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR_BrowDestroyHandles", "Entry"));


    if(PARAMBAG_INVALID_HANDLE != param_bag)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_MDMMRDVR_BrowDestroyHandles", 
        "Destroying parambag handle"));

        /* API to destroy the created parambag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowDestroyHandles",
                "!!!!! PARAMBAG_API_ParameterBagDestroy FAILED, parambag_status:[%u]",
                parambag_status));

            status = NOT_OK;
        }
    }

    if(NAV_INVALID_HANDLE != browse_handle)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_MDMMRDVR_BrowDestroyHandles", 
        "Destroying Browse Session"));

        /* Destroy Browse session */
        navigator_status = NAVIGATOR_API_BrowseDestroySession(browse_handle);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowDestroyHandles",
                "!!!!! NAVIGATOR_API_BrowseDestroySession FAILED, navigator_status:[%u]",
                navigator_status));

            status = NOT_OK;
        }
    }

    if(NAVT_INVALID_NUM != resp_handle)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_BrowDestroyHandles", 
            "Destroying Resp Handle"));

        /* Destroy response handle */
        navigator_status = NAVTOOLS_API_DestroyRespHandle(resp_handle);
        if(NAVT_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowDestroyHandles",
                "!!!!! NAVTOOLS_API_DestroyRespHandle FAILED, navigator_status:[%u]",
                navigator_status));

            status = NOT_OK;
        }
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR_BrowDestroyHandles", 
        "Exit, status:[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_MDMMRDVR_BrowseAndGetRespHandle
*
*  Description     : Browse and get response handle
*
*  Parameters      : NAV_OPERATION_HANDLE     *browse_handle,
*                  : PARAMBAG_PARAMETER_BAG    param_bag,
*                  : UBYTE                     *obj_id
*
*  Returns         : NAV_API_STATUS - NAV_STATUS_NOT_OK - on SUCCESS
*                                     NAV_STATUS_OK  - on FAILURE
*
*******************************************************************************/
static NAV_API_STATUS Test_MDMMRDVR_BrowseAndGetRespHandle(
                                        NAV_OPERATION_HANDLE     *browse_handle,
                                        PARAMBAG_PARAMETER_BAG    param_bag,
                                        UBYTE                     *obj_id,
                                        NAV_USHORT                start_indx)
{
    NAV_API_STATUS       navigator_status    =   NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST   browse_request;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR_BrowseAndGetRespHandle", "Entry"));
    do
    {
        if(NULL == browse_handle) 
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowseAndGetRespHandle", "!!!!!NULL params"));
            
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_BrowseAndGetRespHandle",
            "NAVIGATOR_API_BrowseCreateSession() Called"));
        
        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(
                                                browse_handle,
                                                param_bag, 
                                                Test_MDMMRDVR_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowseAndGetRespHandle",
                "!!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status:[%u]",
                navigator_status));
            break;
        }

        browse_request.object_id = (char *)APIMalloc(sizeof(obj_id));
        if(NULL == browse_request.object_id)
        {           
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowseAndGetRespHandle",
                "!!!!!! APIMalloc() failed for browse_request.object_id"));
            break;
        }

        browse_request.property_filters.filter_type = 
            (NAV_PARAM_FILTER_TYPE *) APIMalloc(sizeof(NAV_PARAM_FILTER_TYPE));
        
        if(NULL == browse_request.property_filters.filter_type)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowseAndGetRespHandle",
                "!!!!!! APIMalloc() failed for browse_request.property_filters.filter_type"));
            break;
        }

        /* set browse request */
        strcpy(browse_request.object_id, obj_id);
        browse_request.starting_index                   = 0;
        browse_request.requested_count                  = 0;
        browse_request.browse_flag                      = NAV_BROWSE_DIRETCHILDREN;
        browse_request.property_filters.no_of_values    = 1;
        browse_request.property_filters.filter_type[0]  = NAV_FILTER_OBJECT_ID;
        browse_request.browse_filter.number_of_filters  = 1;
        browse_request.browse_filter.filter             = NULL;
        browse_request.application_mem.allocated_memory = NULL;
        browse_request.application_mem.allocate_size    = 0;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_BrowseAndGetRespHandle", 
            "NAVIGATOR_API_Browse() Called"));

        /* API to browse and to get the resp handle from Cb func */
        navigator_status = NAVIGATOR_API_Browse(*browse_handle, 
                                                param_bag, 
                                                &browse_request, 
                                                0);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowseAndGetRespHandle",
                "!!!!!! NAVIGATOR_API_Browse(), navigator_status:[%u]",
                navigator_status));
            
            break;
        }

        CoreDroidSemPend(TEST_MDMMRDVR_BROWSE_TIMEOUT);

        if(TRUE != f_test_mdmmrdvr_browsing_cl_bk_st)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowseAndGetRespHandle",
                "!!!!! Callback status has failed, cb_status=:[%u]",
                f_test_mdmmrdvr_browsing_cl_bk_st));
            
            navigator_status = NAV_STATUS_NOT_OK;
            break;
        }
        navigator_status = NAV_STATUS_OK;

    }while(0);

    if(browse_request.object_id != NULL)
    {
        APIFree(browse_request.object_id);
    }
    
    if(browse_request.property_filters.filter_type != NULL)
    {
        APIFree(browse_request.property_filters.filter_type);
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR_BrowseAndGetRespHandle",
        "Exit, navigator_status:[%u]", navigator_status));

    return(navigator_status);
}

/*******************************************************************************
*
*  Function Name   : Test_MDMMRDVR_BrowSetParambagForDefValues
*
*  Description     : set browsing parameters for parambag
*
*  Parameters      : [IN]PARAMBAG_PARAMETER_BAG *param_bag
*
*  Returns         : PARAMBAG_API_STATUS - PARAMBAG_STATUS_OK      - on SUCCESS
*                                          PARAMBAG_STATUS_NOT_OK  - on FAILURE
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_MDMMRDVR_BrowSetParambagForDefValues(
                                            PARAMBAG_PARAMETER_BAG *param_bag)
{
    PARAMBAG_API_STATUS     parambag_status    = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  browsing_params[4] = {{0}};
    NAV_PARAM_SORT_CRITERIA sort_criteria      = {0};
    USHORT                  indx               = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR_BrowSetParambagForDefValues", "ENTRY"));

    do
    {
        if(NULL == param_bag)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowSetParambagForDefValues", 
                "!!!!!Recieved Null param_bag"));
            break;
        }

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowSetParambagForDefValues",
                "!!!!! PARAMBAG_API_Create FAILED, parambag_status:[%u]",
                parambag_status));
            
            break;
        }

        /* Update Device Information */
        browsing_params[indx].type  = 
                                    NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO;
        browsing_params[indx].data_type  = 
                                    PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        browsing_params[indx].data.aggr_data.data = 
                                    &f_test_mdmmrdvr_partial_devc_info;
        browsing_params[indx].data.aggr_data.data_len = 
                                    sizeof(NAV_PARTIAL_DEVICE_INFO);
        indx++;

         /* Update Accept Language */
        browsing_params[indx].type   = 
                                    NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        browsing_params[indx].data_type = 
                                    PARAMBAG_PARAM_DATATYPE_STRING;
        browsing_params[indx].data.string_data.string  = 
                                    (PARAMBAG_UBYTE *)TEST_MDMMRDVR_LANG_ENG;
        browsing_params[indx].data.string_data.string_len = 
                                    sizeof(TEST_MDMMRDVR_LANG_ENG);
        indx++;

        /* Update Device Type */
        browsing_params[indx].type   = 
                                    NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        browsing_params[indx].data_type = 
                                    PARAMBAG_PARAM_DATATYPE_INT;
        browsing_params[indx].data.int_value = 
                                    (PARAMBAG_ULONG)DLNA_DMP;
        indx++;

        /* Set sort criteria */
        sort_criteria.sort_order   = NAV_SORT_ASCENDING;
        sort_criteria.type_of_sort = NAV_SORT_NONE;
        
        browsing_params[indx].type = 
                                    NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        browsing_params[indx].data_type  = 
                                    PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        browsing_params[indx].data.aggr_data.data = 
                                    (void *) &sort_criteria;
        browsing_params[indx].data.aggr_data.data_len  = 
                                    sizeof(NAV_PARAM_SORT_CRITERIA);
        indx++;

        /* Api to set parameter for param_bag */
        parambag_status = PARAMBAG_API_SetParameter(*param_bag, 
                                                    browsing_params, indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowSetParambagForDefValues",
                "!!!!! PARAMBAG_API_SetParameter - Failed, parambag_status:[%u]",
                parambag_status));
            break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR_BrowSetParambagForDefValues", 
        "EXIT, parambag_status:[%u]", parambag_status));

    return(parambag_status);
}

/*******************************************************************************
*
*  Function Name   : Test_MDMMRDVR_BrowGetItemId
*
*  Description     : get the object id for assets
*
*  Parameters      : [in]PARAMBAG_PARAMETER_BAG param_bag,
*                  : [in]NAV_UBYTE *obj_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_MDMMRDVR_BrowGetItemId(PARAMBAG_PARAMETER_BAG param_bag, 
                                        NAV_UBYTE *obj_id)
{
    STATUS                    status            = NOT_OK;
    STATUS                    des_status        = NOT_OK;
    NAV_API_STATUS            navigator_status  = NAV_STATUS_NOT_OK;
    NAV_USHORT                lp_cnt            = 0;
    NAV_USHORT                start_indx        = 0;
    NAV_ULONG                 resp_handle       = NAVT_INVALID_NUM;
    NAV_OPERATION_HANDLE      browse_handle     = NAV_INVALID_HANDLE;    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR_BrowGetItemId", "ENTRY"));

    /* get the browse response handle */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_MDMMRDVR_BrowGetItemId", 
        "Test_MDMMRDVR_BrowseAndGetRespHandle called"));

    do
    {   
        navigator_status = Test_MDMMRDVR_BrowseAndGetRespHandle(&browse_handle, 
                                                                param_bag,
                                                                obj_id, 
                                                                start_indx);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        resp_handle = g_test_mdmmrdvr_browse_response.mrdvr_resp_handle;

        status = Test_MDMMRDVR_BrowGetValue(resp_handle, obj_id);
        if(OK == status)
        {
            break;
        }

        start_indx += g_test_mdmmrdvr_browse_response.number_returned;
        
    }while(start_indx < g_test_mdmmrdvr_browse_response.total_count);


    /* destroy browse handles */
    des_status = Test_MDMMRDVR_BrowDestroyHandles(PARAMBAG_INVALID_HANDLE, 
                                                browse_handle, 
                                                resp_handle);
    if(OK != des_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_BrowGetItemId", 
            "!!!!!!Test_MDMMRDVR_BrowDestroyHandles Failed, status:[%d]", 
            des_status));
    }

    if(status == OK && des_status == OK)
    {       
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "Test_MDMMRDVR_BrowGetItemId", 
            "PASSED, status:[%u]", status));
    }
    else
    {       
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "Test_MDMMRDVR_BrowGetItemId", 
            "!!!!!FAILED, status:[%u]", status));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR_BrowGetItemId", 
        "------- EXIT, status:[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_MDMMRDVR_BrowGetValue
*
*  Description     : get the object id for assets
*
*  Parameters      : [in]NAV_ULONG resp_handle
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_MDMMRDVR_BrowGetValue(NAV_ULONG resp_handle, NAV_UBYTE *obj_id)
{
    STATUS                      status            = NOT_OK;
    USHORT                      indx              = 0;
    NAVT_STATUS                 navigator_status  = NAVT_STATUS_NOT_OK;
    NAVT_REQUESTED_DATA_TYPES   data;
    SYSTEM_STATUS               sys_status        = SYSTEMSTRING_STATUS_FAILED;
    uint32_t                    title_Length      = 0;
    uint8_t                     title_buffer[TEST_MDMMRDVR_STR_LEN] = {0};
    uint32_t                    objId_Length      = 0;
    uint8_t                     objId_buffer[TEST_MDMMRDVR_STR_LEN] = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR_BrowGetValue", "ENTRY"));

    for(indx = 0; indx < g_test_mdmmrdvr_browse_response.number_returned; indx++)
    {
        /* get the property value of the title requested */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_BrowGetValue",
            "NAVIGATOR_API_GetParameter_AtIndex Called for indx:[%u], number_returned:[%u]",
        indx, g_test_mdmmrdvr_browse_response.number_returned));
    
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(resp_handle,
                                                    indx, 
                                                    1,
                                                    PARAM_TYPE_TITLE,
                                                    DATATYPE_SYSTEM_STRING, 
                                                    &data);         
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowGetValue", 
                "!!!!!NAVTOOLS_API_GetParameter_AtIndex with PARAM_TYPE_TITLE failed "));

            status = NOT_OK;
            break;
        }

        sys_status = SYSTEMSTRING_GetBytes(data.sys_string,
                                            SYSTEMSTRING_ENCODING_UNCHANGED,
                                            TEST_MDMMRDVR_STR_LEN,
                                            &title_Length,
                                            title_buffer);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowGetValue",
                "!!!!!SYSTEMSTRING_GetBytes() Failed for title_buffer, sys_status:[%u]",
                sys_status));
            
            status = NOT_OK;
        }

        /* get the property value of the object_id for the title requested */
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(resp_handle,
                                                    indx, 
                                                    1,
                                                    PARAM_TYPE_OBJECT_ID,
                                                    DATATYPE_SYSTEM_STRING, 
                                                    &data);         
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowGetValue", 
                "!!!!!NAVTOOLS_API_GetParameter_AtIndex with PARAM_TYPE_OBJECT_ID failed "));

            status = NOT_OK;
            break;
        }

        sys_status = SYSTEMSTRING_GetBytes( data.sys_string,
                                            SYSTEMSTRING_ENCODING_UNCHANGED,
                                            TEST_MDMMRDVR_STR_LEN,
                                            &objId_Length,
                                            &objId_buffer[0]);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowGetValue",
                "!!!!!SYSTEMSTRING_GetBytes() Failed for objId_buffer,  sys_status:[%u]", 
                sys_status));
            
            status = NOT_OK;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_BrowGetValue",
            "title_buffer:[%s], objId_buffer:[%u]", 
            title_buffer, objId_buffer));

        /* compare the title requested and recieved for assets */
        if(!strcmp((char *)obj_id, (char *)f_test_mdmmrdvr_pvr_obj_id))
        {
            /* copy the object_id for the title requested for assets */
            strcpy((char *)f_test_mdmmrdvr_item_obj_id, (char *)objId_buffer);
            
            status = OK;
            break;
        }
        else
        if(!strcmp((char *)obj_id, (char *)NAV_UPNP_ROOT_CONTAINER_ID))
        {
            /* compare the title requested and recieved for root container */
            if(!strcmp((char *)title_buffer, (char *)TEST_MDMMRDVR_PVR_CONTAINER))
            {
                /* copy the object_id for the title requested for root container */
                strcpy((char *)f_test_mdmmrdvr_pvr_obj_id, (char *)objId_buffer);
                
                status = OK;
                break;
            }
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR_BrowGetValue", 
        "------- EXIT, status:[%u]", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Test_MDMMRDVR_BrowGetObjectId
*
*  Description     : get the object id for PVR
*
*  Parameters      : [IN] none
*
*  Returns         :STATUS - OK      - on SUCCESS
*                            NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_MDMMRDVR_BrowGetObjectId()
{
    STATUS                    status           = NOT_OK;
    STATUS                    des_status       = NOT_OK;
    NAV_API_STATUS            navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_API_STATUS       parambag_status  = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG    param_bag        = PARAMBAG_INVALID_HANDLE;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR_BrowGetObjectId", "ENTRY"));
    do
    {
        /* set parambag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_BrowGetObjectId", 
            "Test_MDMMRDVR_BrowSetParambagForDefValues called"));
        
        parambag_status = Test_MDMMRDVR_BrowSetParambagForDefValues(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowGetObjectId", 
                "!!!!!!Test_MDMMRDVR_BrowSetParambagForDefValues Failed, status:[%d]", 
                status));
            
            break;
        }


        /* get the root container id  */
        navigator_status = Test_MDMMRDVR_BrowGetItemId(param_bag, 
                                                    NAV_UPNP_ROOT_CONTAINER_ID);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowGetObjectId", 
                "!!!!!!Test_MDMMRDVR_BrowSetParambagForDefValues Failed for NAV_UPNP_ROOT_CONTAINER_ID, status:[%d]", 
                status));

            break;
        }


        /* get the object id for assets */
        navigator_status = Test_MDMMRDVR_BrowGetItemId(param_bag, 
                                                    f_test_mdmmrdvr_pvr_obj_id);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_BrowGetObjectId", 
                "!!!!!!Test_MDMMRDVR_BrowSetParambagForDefValues Failed for f_test_mdmmrdvr_pvr_obj_id, status:[%d]", 
                status));
            
            break;
        }
        
        status = OK;
    }while(0);


    /* destroy browse handles */
    des_status = Test_MDMMRDVR_BrowDestroyHandles(param_bag, 
                                                NAV_INVALID_HANDLE, 
                                                NAVT_INVALID_NUM);
    if(OK != des_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_BrowGetObjectId", 
            "!!!!!!Test_MDMMRDVR_BrowDestroyHandles Failed, status:[%d]", 
            des_status));
    }

    if(status == OK && des_status == OK)
    {       
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "Test_MDMMRDVR_BrowGetObjectId", 
            "PASSED, status:[%u]", status));
    }
    else
    {       
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "Test_MDMMRDVR_BrowGetObjectId", 
            "!!!!!FAILED, status:[%u]", status));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR_BrowGetObjectId", 
        "------- EXIT, status:[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_MDMMRDVR_SetParambagForDeviceDiscovery
*
*  Description     : Set parambag for device discovery
*
*  Parameters      : [in]PARAMBAG_PARAMETER_BAG * param_bag
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_MDMMRDVR_SetParambagForDeviceDiscovery(
                                            PARAMBAG_PARAMETER_BAG * param_bag)
{
    STATUS                   ret_status      = NOT_OK;
    PARAMBAG_API_STATUS      parambag_status = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER   discovery_params[4];
    NAV_DEVICE_FILTER        device_filter;
    USHORT                   indx            = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR_SetParambagForDeviceDiscovery", "ENTRY"));

    do
    {
        if(NULL == param_bag)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_MDMMRDVR_SetParambagForDeviceDiscovery", 
                "!!!!!PASSING NULL param_bag"));
            break;
        }

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_MDMMRDVR_SetParambagForDeviceDiscovery", 
                "!!!!!PARAMBAG_API_Create--FAILED, parambag_status:[%u]", 
                parambag_status));
            
            break;
        }
        
        device_filter.number_of_device_filters  = 1;
        
        memcpy(device_filter.device_filters[0].string, 
                TEST_MDMMRDVR_FILTER_STRING, 
                sizeof(TEST_MDMMRDVR_FILTER_STRING));
        
        device_filter.device_filters[0].string_len = 
                    sizeof(TEST_MDMMRDVR_FILTER_STRING);
        discovery_params[indx].type = 
                    (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
        discovery_params[indx].data_type      = 
                    PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value = 
                    (PARAMBAG_ULONG)DLNA_DISCOVER_DMS;
        indx++;

        /* add the device type */
        discovery_params[indx].type  = 
                    (PARAMBAG_ULONG)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        discovery_params[indx].data_type  = 
                    PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value = 
                    (PARAMBAG_ULONG)DLNA_DMP;
        indx++;

        /* add the timeout value */
        discovery_params[indx].type = 
                    (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
        discovery_params[indx].data_type  = 
                    PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value = 
                    TEST_MDMMRDVR_TIMEOUT_VALUE;
        indx++;

        /* add the timeout value */
        discovery_params[indx].type = 
                    (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER;
        discovery_params[indx].data_type = 
                    PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        discovery_params[indx].data.aggr_data.data  = 
                    (void *)&device_filter;
        discovery_params[indx].data.aggr_data.data_len = 
                    sizeof(NAV_DEVICE_FILTER);
        indx++;

        /* Set the parambag with device discovery params */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "Test_MDMMRDVR_SetParambagForDeviceDiscovery", 
            "PARAMBAG_API_SetParameter - called")); 
        parambag_status = PARAMBAG_API_SetParameter(*param_bag, 
                                                    discovery_params, indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_MDMMRDVR_SetParambagForDeviceDiscovery",
                "!!!!!PARAMBAG_API_SetParameter--FAILED, parambag_status:[%u]", 
                parambag_status));

                break;
        }

        ret_status = OK;

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR_SetParambagForDeviceDiscovery", 
        "EXIT, ret_status:[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : Test_MDMMRDVR_DeviceDiscovery
*
*  Description     : Device Discovery
*
*  Parameters      : [out]NAV_OPERATION_HANDLE *discovery_handle
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*
*******************************************************************************/
static STATUS Test_MDMMRDVR_DeviceDiscovery(
                                        NAV_OPERATION_HANDLE *discovery_handle)
{
    STATUS                 status            = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR_DeviceDiscovery", "ENTRY"));

    do
    {
        if(NULL == discovery_handle)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_MDMMRDVR_DeviceDiscovery", "!!!!!PASSING NULL discovery_handle"));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_DeviceDiscovery", 
            "Test_MDMMRDVR_SetParambagForDeviceDiscovery called"));         

        /* Create a parameter bag & set the necessary values for discovery */
        parambag_status = Test_MDMMRDVR_SetParambagForDeviceDiscovery(
                                                                    &param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_DeviceDiscovery", 
                "!!!!!!Test_MDMMRDVR_SetParambagForDeviceDiscovery Failed, status:[%d]", 
                status));

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "Test_MDMMRDVR_DeviceDiscovery", 
            "<<<<<<<DEVICE DISCOVERY STARTED>>>>>>> --- NAVIGATOR_API_DeviceDiscoveryStart()"));
        
        /* API to discover the devices */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                             discovery_handle,
                                             param_bag, 
                                             Test_MDMMRDVR_DiscoveryCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_MDMMRDVR_DeviceDiscovery",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart--FAILED, navigator_status:[%u]",
                navigator_status));
            
            break;
        }
        
        OSTimeDly(TEST_MDMMRDVR_DD_DELAY_IN_TICKS);

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "Test_MDMMRDVR_DeviceDiscovery", 
            "NAVIGATOR_API_DeviceDiscoveryStart, discovery_handle:[%u]", 
            discovery_handle));

        if(f_test_mdmmrdvr_device_count == 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_MDMMRDVR_DeviceDiscovery",
                "!!!!!NO DEVICES DISCOVERED, f_test_mdmmrdvr_device_count:[%u]",
                f_test_mdmmrdvr_device_count));
            
            break;
        }

        status = OK;
        
    }while(0);

    if(param_bag != PARAMBAG_INVALID_HANDLE)
    {
        /* Destroy the created PARAMBAG */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_MDMMRDVR_DeviceDiscovery",
                "!!!!!PARAMBAG_API_ParameterBagDestroy() Failed, parambag_status:[%u]",
                parambag_status));
        }
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR_DeviceDiscovery", "EXIT, status:[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo
*
*  Description     : Get Partial Device Info for Device Discovery
*
*  Parameters      : NAV_OPERATION_HANDLE *discovery_handle,
*                  : NAV_USHORT *friendly_name, 
*                  : NAV_PARTIAL_DEVICE_INFO *partial_device_info
*
*  Returns         : STATUS - OK      - on SUCCESS
*                            NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo(
                                    NAV_OPERATION_HANDLE *discovery_handle,
                                    NAV_USHORT  *friendly_name, 
                                    NAV_PARTIAL_DEVICE_INFO *partial_device_info)     
{
    STATUS                  status              = NOT_OK;
    NAV_API_STATUS          navigator_status    = NAV_STATUS_NOT_OK;
    NAV_DEVICE_LIST_REQUEST device_info         = {0};
    NAV_DEVICE_LIST_REQUEST *tmp_dev_info       = NULL;
    NAV_SESSION_PROPERTY    session_properties  = {0};
    NAV_PARTIAL_DEVICE_INFO *tmp_ptr            = NULL;
    NAV_PARTIAL_DEVICE_INFO *tmp_ptr_first_dev  = NULL;
    NAV_UBYTE               count               = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo", "ENTRY"));

	status = Test_NAVMRDVR_DiscoveryGetPartialDeviceInfo(discovery_handle, partial_device_info);

/*
*  Core-droid MRDVR droid testcases are merged together. 
*  Getting partial dev info from already discoverd device using Navigator function
*/

#if 0
    do
    {
        if((NULL == friendly_name)     || 
           (NULL == discovery_handle)  ||
           (NULL == partial_device_info))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo", 
                "!!!!!NULL parameter, no_of_devices (or) discovery_handle (or) partial_info_ptr"));

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo", 
            "Test_MDMMRDVR_DeviceDiscovery called, discovery_handle:[0x%x]",
            discovery_handle));       
        
        status = Test_MDMMRDVR_DeviceDiscovery(discovery_handle);
        if(OK != status)
        {
            break;
        }


        device_info.application_mem.allocated_memory = 
            (void *)APIMalloc(sizeof(NAV_PARTIAL_DEVICE_INFO) * f_test_mdmmrdvr_device_count);
        if(NULL == device_info.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo", 
                "!!!!!MEMORY ALLOCATION FAILED---(list_req_ptr->application_mem.allocated_memory)"));

            break;
        }
        
        memset((device_info.application_mem).allocated_memory, 
                0, 
                sizeof(NAV_PARTIAL_DEVICE_INFO) * f_test_mdmmrdvr_device_count);

        device_info.starting_index  = 0;
        device_info.requested_count = f_test_mdmmrdvr_device_count;
        device_info.type_of_request = NAV_DEVICE_INFO_PARTIAL;

        session_properties.type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        session_properties.data.aggr_data.data  = (void *)&device_info;
        session_properties.data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);

            
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo", 
            "NAVIGATOR_API_GetSessionProperties() CALLED"));
        
        /* get the complete device info by passing all valid parameters */
        navigator_status = NAVIGATOR_API_GetSessionProperties(
                                            NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                            *discovery_handle, 
                                            &session_properties,
                                            1, 
                                            Test_MDMMRDVR_PropertiesCallBack);

        CoreDroidSemPend(TEST_MDMMRDVR_SP_DELAY_IN_TICKS);


        if((NAV_STATUS_ASYNC    != navigator_status) || 
           (NAV_QUERY_STATUS_OK != session_properties.status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo", 
                "NAVIGATOR_API_GetSessionProperties --- navigator_status:[%u], session_properties.status:[%u]",
                navigator_status, session_properties.status));
            status = NOT_OK;
            break;
        }

        tmp_dev_info      = (NAV_DEVICE_LIST_REQUEST *)
                                (session_properties.data.aggr_data.data);
        tmp_ptr           = (NAV_PARTIAL_DEVICE_INFO *)
                                tmp_dev_info->application_mem.allocated_memory;
        tmp_ptr_first_dev = tmp_ptr;


        for(count = 0; count < f_test_mdmmrdvr_properties_list; count++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo",
                "FRIENDLY-NAME==> Actual:[%s], Exp:[%s]", 
                tmp_ptr->friendly_name, friendly_name));

            if(!strcmp(tmp_ptr->friendly_name, (char *)friendly_name))
            {
                /* Copy partial device info of requested device */
                memcpy(partial_device_info, 
                            tmp_ptr, 
                                sizeof(NAV_PARTIAL_DEVICE_INFO));

                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo",
                    "<<<REQUIRED DEVICE FOUND>>>"));

                status = OK;
                break;
            }
            tmp_ptr++;
        }


        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo", 
                "!!!!! Required device not present. "));

            /* Copy partial device info of first discovered device if requested device is not found */
            memcpy(partial_device_info, 
                        tmp_ptr_first_dev, 
                            sizeof(NAV_PARTIAL_DEVICE_INFO));
            
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo",
                "<<< First discovered partial device info is copied as requested device is not found>>>"));
        }
    }while(0);

    if(NULL != device_info.application_mem.allocated_memory)
    {
        APIFree(device_info.application_mem.allocated_memory);
    } 
#endif

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo", 
        "EXIT, status:[%d]", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Test_MDMMRDVR_DeviceDiscoveryWithUdnAndHandle
*
*  Description     : function for Device Discovery 
*
*  Parameters      : [in]USHORT indx
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_MDMMRDVR_DeviceDiscoveryWithUdnAndHandle(USHORT indx)
{
    STATUS      status = NOT_OK;
    
    do
    {
        if(f_test_mdmmrdvr_first_dd_flag == true)
        {
             DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_DeviceDiscoveryWithUdnAndHandle", 
                "<<<<<<<<<<<<<<Initial Values are already Set>>>>>>>>>>>>>>>>>"));

             status = OK;
             break;
        }

        /* device discovery which get udn and discovery handle for num_of_server = 1 */
        if(f_test_mdmmrdvr_first_dd_flag == false)
        {           
            status = Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo(
                                            &f_test_mdmmrdvr_discovery_handle,
                                            (char *)TEST_MDMMRDVR_SERVER_ONE,
                                            &f_test_mdmmrdvr_partial_devc_info);            
            if((OK != status) || (f_test_mdmmrdvr_partial_devc_info.udn == NULL))
            {
                break;
            }
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_DeviceDiscoveryWithUdnAndHandle", 
                "Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo for server 1 called, f_test_mdmmrdvr_discovery_handle:[%u], udn:[%s]",
                f_test_mdmmrdvr_discovery_handle, 
                f_test_mdmmrdvr_partial_devc_info.udn));
            
            f_test_mdmmrdvr_first_dd_flag = true;
        }
        
        /* do the Browsing and get the obj handle for PVR container for num_of_server = 1*/
        if(f_test_mdmmrdvr_browsing_flag == false)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_DeviceDiscoveryWithUdnAndHandle", 
                "Test_MDMMRDVR_BrowGetObjectId called"));

            status = Test_MDMMRDVR_BrowGetObjectId();
            if(OK != status)
            {
                break;
            }
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMMRDVR_DeviceDiscoveryWithUdnAndHandle", 
                "Test_MDMMRDVR_BrowGetObjectId successfull. object id for PVR container:[%s]",
                f_test_mdmmrdvr_pvr_obj_id));
            
            f_test_mdmmrdvr_browsing_flag = true;
        }

        /* device discovery which get udn and discovery handle for num_of_server = 2 */
        if (g_test_mdmmrdvr_tc_input_params[indx].num_of_servers == 2)
        {
            if(f_test_mdmmrdvr_second_dd_flag == false)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_DeviceDiscoveryWithUdnAndHandle", 
                    "Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo for server 2 called, f_test_mdmmrdvr_discovery_handle:[%u]",
                    f_test_mdmmrdvr_discovery_handle));
                 
                status = Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo(
                                            &f_test_mdmmrdvr_discovery_handle,
                                            (char *)TEST_MDMMRDVR_SERVER_TWO,
                                            &f_test_mdmmrdvr_partial_devc_info);
                
                if(OK != status && f_test_mdmmrdvr_partial_devc_info.udn != NULL)
                {
                    break;
                }

                /* discovery handle and udn */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMMRDVR_DeviceDiscoveryWithUdnAndHandle", 
                    "Test_MDMMRDVR_DiscoveryGetPartialDeviceInfo for server 2 called, f_test_mdmmrdvr_discovery_handle:[%u], udn:[%s]",
                    f_test_mdmmrdvr_discovery_handle, 
                    f_test_mdmmrdvr_partial_devc_info.udn));
            
                f_test_mdmmrdvr_second_dd_flag = true;
            }   
        }
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMMRDVR_DeviceDiscoveryWithUdnAndHandle",
        "[indx][testcase_id][status]:[%d][%d][%d] ------ Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id,status));
    
    return(status);
}

/******************************************************************************
*
*  Function Name   : MDMMRDVR_001_RetrieveMetaDataForPropSet()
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
STATUS MDMMRDVR_001_RetrieveMetaDataForPropSet(USHORT indx)
{
    API_MDM_STATUS              mdm_status = API_MDM_STATUS_NOT_OK;
    STATUS                      status = OK; 
    STATUS                      des_fre_status = OK; 
    API_MDM_MetadataSet_Handle  metadata_handle = TEST_MDMMRDVR_INVALID_HANDLE; 
    API_MDM_Request_Handle      request_handle = TEST_MDMMRDVR_INVALID_HANDLE;
    uint32_t                    num_contents = 0;
    API_MDM_Object_Handle       metadata_sub_handle[10] = {0}; /* BB: array size check */
    SYSTEMLOCATOR_Handle        content_handle[2] = {SYSTEMLOCATOR_NULL_HANDLE, 
                                                SYSTEMLOCATOR_NULL_HANDLE};
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "MDMMRDVR_001_RetrieveMetaDataForPropSet",
        "[indx][testcase_id]:[%d][%d] ------ Entry", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));
    
    do
    {
        /* assigning default value to response flag before the 
         * response callback notification 
         */
        g_test_mdmmrdvr_callbk_request_handle = TEST_MDMMRDVR_INVALID_HANDLE;
        g_test_mdmmrdvr_callbk_response_handle = TEST_MDMMRDVR_INVALID_HANDLE;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMMRDVR_001_RetrieveMetaDataForPropSet", 
            "Test_MDMMRDVR_DeviceDiscoveryWithUdnAndHandle called"));
        
        /* Function for device discovery and Browse Object Id */
        status = Test_MDMMRDVR_DeviceDiscoveryWithUdnAndHandle(indx);                           
        if(status != OK)
        {
            break;
        }

        /* Create MetaDataSet and Request for Metadata Properties set */
        status = Test_MDMMRDVR_CreateMetadataSetAndRequest(indx,
                                                        &metadata_handle,
                                                        &request_handle);
        if(status != OK)
        {
            break;
        }       

        /* configure Request And Filter Parameters */
        status = Test_MDMMRDVR_CfgRequestAndFilterParams(indx,
                                                        metadata_handle,
                                                        request_handle,
                                                        &content_handle[0]);
        if(status != OK)
        {
            break;
        }       

        /* Perform Request */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMMRDVR_001_RetrieveMetaDataForPropSet", 
            "APIMdmPerformRequest - called, request_handle:[0x%x]",
            request_handle));
        mdm_status = APIMdmPerformRequest(request_handle);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMMRDVR_001_RetrieveMetaDataForPropSet",
                "!!!!! APIMdmPerformRequest Failed, mdm_status:[0x%x]",
                mdm_status));
            
            status = NOT_OK;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMMRDVR_001_RetrieveMetaDataForPropSet", 
            "CoreDroidSemPend - called"));
        CoreDroidSemPend(TEST_MDMMRDVR_RESPONSE_CALLBACK_TIMEOUT);

        /* check for the response error in callback notification */
        if(g_test_mdmmrdvr_response_error_flag == false)
        {
            /* no need to continue in case of error */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMMRDVR_001_RetrieveMetaDataForPropSet",
                "!!!!! response error in callback notification, g_test_mdmmrdvr_response_error_flag:[%d]",
                g_test_mdmmrdvr_response_error_flag));
            
            status = NOT_OK;
            break;
        }

        /* Get Number of DataSet and Data Set Handles */
        status = Test_MDMMRDVR_GetNumDataSetAndHandles(indx,
                                                    &num_contents,
                                                    &metadata_sub_handle[0]);
        if(status != OK)
        {
            break;
        }       

        /* Retrieve Meta Data for the property type */
        status = Test_MDMMRDVR_RetrieveMetaData(indx,
                                                num_contents,
                                                &metadata_sub_handle[0]);
        if(status != OK)
        {
            break;
        } 
    }while(0);

    /* destroy handles and free response */
    des_fre_status = Test_MDMMRDVR_DestroyAndFreeHandles(
                            g_test_mdmmrdvr_tc_input_params[indx].testcase_id,
                            metadata_handle,
                            request_handle,
                            &content_handle[0]);
    if(des_fre_status != OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMMRDVR_001_RetrieveMetaDataForPropSet",
            "!!!!! Test_MDMMRDVR_DestroyAndFreeHandles Failed, des_fre_status:[0x%x]", 
            des_fre_status));
    } 

    if((status == OK) && (des_fre_status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "MDMMRDVR_001_RetrieveMetaDataForPropSet",
            "[indx][testcase_id]:[%d][%d]- PASSED",
            indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "MDMMRDVR_001_RetrieveMetaDataForPropSet",
            "!!!!! [indx][testcase_id]:[%d][%d]- FAILED",
            indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id));
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMMRDVR_001_RetrieveMetaDataForPropSet",
        "[indx][testcase_id][status]:[%d][%d][%d] --------Exit", 
        indx, g_test_mdmmrdvr_tc_input_params[indx].testcase_id, status));

    return(status);
}
