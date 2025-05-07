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
*  File Name           : gsa_mrdvr_testcase.c
*  Author              : Sandesh Reddy
*  Originated          : 17/04/2012
*
*  Description         : This file contains GSA MRVDR test cases
*
*********************************************************************/ 
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"

/* HDI includes */
/* none */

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
#include "apixdbg.h"
#include "api_cmm.h"

/* Intermodule includes */
#include "gsa.h"
#include "gsa_api.h"
#include "coredbg.h"
#include "stdint.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "navitypes.h"
#include "naviapi.h"
#include "navigator_internal.h"
#include "navigator_port.h"
#include "navt_port.h"
#include "navtools.h"

/* Intramodule includes */
#include "gsa_mrdvr_testcase.h"

/* MACRO DECLERATIONS */ /* 	: follow indentation and many unused macros are defined, delete unused macros */
#define TEST_GSAMRDVR_SEM_OS_TIME_OUT_300_SEC       (100 * 300)  /* 300 sec(5min), OSSemPend() will take timeout value in ticks(100 ticks = 1 sec) */
#define TEST_GSAMRDVR_TIME_OUT_LIMIT_NO             (0)          /* used later */      /* no time out limit */
#define TEST_GSAMRDVR_TIME_OUT_LIMIT_50SEC          (1000 * 50)  /* system alarm takes in milisec */ 
#define TEST_GSAMRDVR_TIME_OUT_LIMIT_LESS           (1)          /* used later */     /* for minimum time out */

#define TEST_GSAMRDVR_SEM_OS_TIME_OUT               (TEST_GSAMRDVR_SEM_OS_TIME_OUT_300_SEC)
#define TEST_GSAMRDVR_TIME_OUT_LIMIT                (TEST_GSAMRDVR_TIME_OUT_LIMIT_NO)

#define TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE  (0)
#define TEST_GSAMRDVR_SYSTEM_LANG_ISO639_ENG        ("eng")
#define TEST_GSAMRDVR_OPERATION_INVALID_HANDLE      (-1)
#define TEST_GSAMRDVR_MAX_CONTENT_STATUSES          (8)            /* max enum content statuses for enum GSA_DVR_CONTENT_STATUS*//
#define TEST_GSAMRDVR_UNDEFINED_VALUE            	(-1)   

/* GSA MRDVR DEVICE DISCOVERY */
#define TEST_GSAMRDVR_TIMEOUT_VALUE          		(10)
#define TEST_GSAMRDVR_DD_DELAY_IN_TICKS      		(10 * 100)
#define TEST_GSAMRDVR_SP_DELAY_IN_TICKS      		(10 * 100)

#define TEST_GSAMRDVR_FILTER_STRING  				"NDS"
#define TEST_GSAMRDVR_SERVER_NAME_1 				("SERVER1")
#define TEST_GSAMRDVR_SERVER_NAME_2 				("XYZ")

#define TEST_GSAMRDVR_OBJ_HNDLE     				("1")

#define TEST_NAVMRDVR_STR_LEN         				(255)
#define TEST_NAVMRDVR_BROWSE_TIMEOUT  				(30*100)
#define TEST_NAVMRDVR_LANG_ENG        				 "en"
#define TEST_NAVMRDVR_PVR_CONTAINER   			     "PVR"

#define TEST_GSAMRDVR_COMMON_MAX_STRING_SIZE 		 (SYSTEMLOCATOR_MAX_SIZE_ANY + 2U)
#define TEST_GSAMRDVR_RESULTS_PER_PAGE 				 (6)

/* ENUMS DECLERATIONS */
/* none */

/* STRUCTURE & UNION DECLERATIONS */
typedef struct test_gsamrdvr_user_ctx_data /* used for user ctx data from test case to GSA api's for validation in callback */
{
    uint32_t            	testcase_id;            /* test case id */
    uint32_t            	exptd_status;           /* expected status for GSA api call */
    uint32_t            	received_result_count;  /* result count received from get result count GSA api */
    SYSTEMSTRING_Handle 	sys_str_handle;         /* sys str handle from sys tr create */
}TEST_GSAMRDVR_USER_CTX_DATA;

typedef struct test_gsamrdvr_booking_info 
{
    uint32_t                nb_values;                                    /*!< @brief Number of booking info values. */
    GSA_DVR_BOOKING_INFO    booking_info[3];                              /*!< @brief Reference to booking info values. */
}TEST_GSAMRDVR_BOOKING_INFO;

typedef struct test_gsamrdvr_search_tc_ip_params 
{
    uint32_t        		testcase_id; 
    uint32_t        		num_of_servers;
    uint32_t        		num_of_params;
    uint8_t         		* search_str; 

    GSA_SEARCH_STATUS                   expctd_start_callbk_st;     /* expected search start st in callback func */
    GSA_SEARCH_RESULT_RETRIEVAL_STATUS  expctd_retrieve_callbk_st;  /* expected search retrieve st in callback func */
    GSA_SEARCH_CLOSE_STATUS             expctd_close_callbk_st;     /* expected search close st in callback func */
    int16_t 							viewed_flag_status;
    int16_t 							keep_flag_status;
    GSA_CONTENT_CLASSIFICATION_TYPE 	cont_cl_type;
    TEST_GSAMRDVR_BOOKING_INFO 			booking_info;                              
}TEST_GSAMRDVR_SEARCH_TC_IP_PARAMS;

/* STATIC VARIABLE DECLERATIONS */
static NAV_USHORT               	f_test_gsamrdvr_device_count;                            /* Total num of devices discovered */
static NAV_USHORT               	f_test_gsamrdvr_properties_list;                         /* total num of devices which get session property */
static NAV_PARTIAL_DEVICE_INFO  	f_test_gsamrdvr_partial_devc_info;
static NAV_OPERATION_HANDLE     	f_test_gsamrdvr_discovery_handle  = NAV_INVALID_HANDLE;
static uint8_t                  	f_test_gsamrdvr_pvr_obj_id[NAV_MAX_STR_LEN];
static STATUS                  	 	f_test_gsamrdvr_browsing_cl_bk_st = NOT_OK;
static bool                     	f_test_gsamrdvr_content_group_id_set = false;   
static uint8_t                  	f_test_gsamrdvr_content_group_id[TEST_GSAMRDVR_COMMON_MAX_STRING_SIZE];

static bool 						f_test_gsamrdvr_search_start_flag = false;              /* used for TC validation flag for search start */
static bool 						f_test_gsamrdvr_search_retrieve_result_flag = false;    /* used for TC validation flag for search retrieve results */
static bool 						f_test_gsamrdvr_search_close_flag = false;              /* used for TC validation flag for search close */

static bool 						f_test_gsamrdvr_series_search_start_flag = false;		/* used for TC validation flag for series search start */
static bool 						f_test_gsamrdvr_series_search_retrieve_result_flag = false;/* used for TC validation flag for series search retrieve results */
static bool 						f_test_gsamrdvr_series_search_close_flag = false;  		/* used for TC validation flag for series search retrieve results */

static bool							f_test_gsamrdvr_first_dev_disc_flag = false;			
static bool 						f_test_gsamrdvr_second_dev_disc_flag = false;			
static bool 						f_test_gsamrdvr_browsing_flag = false;

static NAV_BROWSE_RESPONSE 			f_test_gsamrdvr_browse_response; 						
static TEST_GSAMRDVR_USER_CTX_DATA  f_test_gsamrdvr_tc_user_ctx = {0};

/* GLOBAL VARIABLE DECLERATIONS */


TEST_GSAMRDVR_SEARCH_TC_IP_PARAMS g_test_gsamrdvr_search_ip_params[] =
{
/* Indx = 0 */
    {
        GSAMRDVR_TESTCASE_001, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 0 }

    },

/* Indx = 1 RECORDED ON DISK */ 
    {
        GSAMRDVR_TESTCASE_002, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE, 
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0, 0, 0,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 2 RECORDING */
/* covers story board. Recorded tab and sort recording */   
    {
        GSAMRDVR_TESTCASE_003, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE, 
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_IN_PROGRESS}
                }
            }
        }
    },

/* Indx = 3 FAILED_BOOKING */   
    {
        GSAMRDVR_TESTCASE_004, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 3, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE, 
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_FAILED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0, 0, 0,
                    {GSA_PDL_DOWNLOAD_STATUS_FAILED}
                },
        /*2*/   {
                    GSA_DVR_BOOKING_TYPE_REMINDER,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_REMINDER_STATUS_FAILED}
                }           
            }
        }
    },

/* Indx = 4 RECORD */ 
    {
        GSAMRDVR_TESTCASE_005, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 3, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE, 
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_IN_PROGRESS}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE, 
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },
        /*2*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_BOOKED}
                }           
            }
        }
    },

/* Indx = 5 BOOKED */ 
    {
        GSAMRDVR_TESTCASE_006, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 3, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER, 
                    0,
                    {GSA_DVR_RECORD_STATUS_BOOKED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0, 0, 0,
                    {GSA_PDL_DOWNLOAD_STATUS_BOOKED}
                },
        /*2*/   {
                    GSA_DVR_BOOKING_TYPE_REMINDER,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_REMINDER_STATUS_BOOKED}
                }           
            }
        }
    },

/* Indx = 6 REMIND */ 
    {
        GSAMRDVR_TESTCASE_007, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_REMINDER,
                    0, 0, 0,
                    {0} 
                }       
            }
        }
    },

/* Indx = 7 REGULAR */ 
    {
        GSAMRDVR_TESTCASE_008, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_REGULAR,
        { 0 }   
    },
        
/* Indx = 8 VIEWED */ 
    {
        GSAMRDVR_TESTCASE_009, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TRUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 0 }
    },

/* Indx = 9 SERIES_LINK_FULL_AND_PARTIAL_RECORDED_VIEWED */ 
    {
        GSAMRDVR_TESTCASE_010, 1, 5, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TRUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }, 
                
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 10 SERIES_LINK_FULL_AND_PARTIAL_RECORDED_NON_VIEWED */ 
    {
        GSAMRDVR_TESTCASE_011, 1, 5, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        FALSE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }, 
                
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }

            }
        }
    },      

/* Indx = 11 SERIES_LINK_FULL_AND_PARTIAL_RECORDED */ 
    {
        GSAMRDVR_TESTCASE_012, 1, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }, 
                
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }

            }
        }
    },      
    

/* Indx = 12 SERIES_LINK_BOOKED_FOR_RECORDING*/ 
    {
        GSAMRDVR_TESTCASE_013, 1, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_BOOKED}
                } 

            }
        }
    },  

/* Indx = 13 KEEP */ 
    {
        GSAMRDVR_TESTCASE_014, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TRUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 0 }
    },
/* Indx = 14 NOT_VIEWED */ 
    {
        GSAMRDVR_TESTCASE_015, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        FALSE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 0 }
    },

/* Indx = 15 BOOKED_FOR_RECORD */ 
    {
        GSAMRDVR_TESTCASE_016, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_BOOKED}
                }, 

            }
        }
    },  
/* Indx = 16 RECORDED_FULL_PARTIAL */  
/* covers storyboard recorded tab*/
    {
        GSAMRDVR_TESTCASE_017, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }, 
                
                {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 17 CURRENT_FUTURE_RECORD */ 
/* covers storyboard Booked tab*/
    {
        GSAMRDVR_TESTCASE_018, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_IN_PROGRESS}
                }, 
                
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_BOOKED}
                }       
            }
        }
    },

/* Indx = 18 XPUSH_FULL_AND_PARTIAL_RECORDED */ 
    {
        GSAMRDVR_TESTCASE_019, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,       
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }, 
                
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }

            }
        }
    },
/* Indx = 19 XPUSH */ 
    {
        GSAMRDVR_TESTCASE_020, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    0,
                    GSA_DVR_BOOKING_SOURCE_PUSH_SIGNUP,
                    0,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 20 MANUAL_RECORD_ONCE */ 
    {
        GSAMRDVR_TESTCASE_021, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE, 
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,{0}
                } 
            }
        }
    },
/* Indx = 21 MANUAL_RECORD_ALL */ 
    {
        GSAMRDVR_TESTCASE_022, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    0,0,{0}
                } 
            }
        }
    },

/* Indx = 22 CONTENT_DOWNLOAD */ 
    {
        GSAMRDVR_TESTCASE_023, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
             		0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                }, 

        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_IN_PROGRESS}
                } 
            }
        },
    },      

/* Indx = 23 CONTENT_DOWNLOAD_ALL */ 
    {
        GSAMRDVR_TESTCASE_024, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0, 0, 0,
                    {0}
                }
            }
        }
    },

/* Indx = 24 CONTENT_DOWNLOAD_NOT_VIEWED */ 
    {
        GSAMRDVR_TESTCASE_025, 1, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        FALSE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                } 
            }
        }
    },

/* Indx = 25 CONTENT_DOWNLOAD_BOOKED */ 
    {
        GSAMRDVR_TESTCASE_026, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0, 0, 0,
                    {GSA_PDL_DOWNLOAD_STATUS_BOOKED}
                } 
            }
        }

    },



/* Indx = 26 XPUSH_VIEWED */ 
    {
        GSAMRDVR_TESTCASE_027, 1, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TRUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    0,0,
                    GSA_DVR_BOOKING_SOURCE_PUSH_SIGNUP,
                    0,{0}
                } 
            }
        }
    },      
/* Indx = 27 XPUSH_NOT_VIEWED */ 
    {
        GSAMRDVR_TESTCASE_028, 1, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        FALSE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    0,0,
                    GSA_DVR_BOOKING_SOURCE_PUSH_SIGNUP,
                    0,{0}
                }
            }
        }
    },

/* Indx = 28 CONTENT_DOWNLOAD_REGULAR_EVENTS */ 
    {
        GSAMRDVR_TESTCASE_029, 1, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_REGULAR,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {0}
                }
            }
        }
    },

/* Indx = 29 CONTENT_RECORDED_DOWNLOADED */ 
    {
        GSAMRDVR_TESTCASE_030, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 30 CONTENT_FULLY_DOWNLOADED_AND_FAILED */ 
    {
        GSAMRDVR_TESTCASE_031, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_FAILED}
                }
            }
        }
    },

/* Indx = 31 RECORDED_AND_DOWNLOADED_VIEWED */ 
    {
        GSAMRDVR_TESTCASE_032, 1, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TRUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                }
            }
        }
    },


/* Indx = 32 CONTENT_FULLY_DOWNLOADED_AND_FAILED_REGULAR_EVENTS */ 
    {
        GSAMRDVR_TESTCASE_033, 1, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_REGULAR,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_FAILED}
                }
            }
        }
    },

/* Indx = 33 RECORDED_DOWNLOADED_DOWNLOADING_AND_NONFAILED */ 
    {
        GSAMRDVR_TESTCASE_034, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 3, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                },
        /*2*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_IN_PROGRESS}
                }
            }
        }
    },
/* Indx = 34 RECORDED_DOWNLOADED_DOWNLOADING_NONFAILED_AND_VIEWED */ 
    {
        GSAMRDVR_TESTCASE_035, 1, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TRUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 3, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                },
        /*2*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_IN_PROGRESS}
                }
            }
        }
    },

/* ADDITIONAL scenarios */
/* Indx = 35 RECORDED_FULL_PARTIAL VIEWED*/ 
    {
        GSAMRDVR_TESTCASE_036, 1, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TRUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },              
                {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },  

/* Indx = 36 RECORDED_FULL_PARTIAL NOT-VIEWED*/ 
    {
        GSAMRDVR_TESTCASE_037, 1, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        FALSE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },         
                {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 37 CONTENT_DOWNLOAD_FULL_PARTIAL */ 
    {
        GSAMRDVR_TESTCASE_038, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                } 
            }
        },
    },

/* Indx = 38 RECORDED_FULL_PARTIAL_SERIES_CHILD_EVENTS*/ 
    {
        GSAMRDVR_TESTCASE_039, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE, /* To confirm event base needed for series events */
                    GSA_DVR_BOOKING_SOURCE_SERIES_SIGNUP,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },            
                {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,/* To confirm event base needed for series events */
                    GSA_DVR_BOOKING_SOURCE_SERIES_SIGNUP,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },  

/* Indx = 39 CONTENT_DOWNLOAD_FULL_PARTIAL_VIEWED */ 
    {
        GSAMRDVR_TESTCASE_040, 1, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TRUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                } 
            }
        },
    },  

/* Indx = 40 CONTENT_DOWNLOAD_FULL_PARTIAL_NON_VIEWED */ 
    {
        GSAMRDVR_TESTCASE_041, 1, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        FALSE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                } 
            }
        },
    },  

/* Record related MRDVR testcases */
/* Indx = 41 ALL_RECORD */ 
    {
        GSAMRDVR_TESTCASE_042, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    0,0,0,{0}
                } 
            }
        }
    },

/* Indx = 42  ALL RECORDED EVENT BASED*/ 
    {
        GSAMRDVR_TESTCASE_043, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                } 
            }
        }
    },

/* Indx = 43  ALL RECORDED EVENT BASED FULL CONTENT*/ 
	{ 
	    GSAMRDVR_TESTCASE_044, 1, 3, (uint8_t *)"dummy",
	    GSA_SEARCH_STATUS_COMPLETE,
	    GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
	    GSA_SEARCH_CLOSE_SUCCESS,
	    TEST_GSAMRDVR_UNDEFINED_VALUE,
	    TEST_GSAMRDVR_UNDEFINED_VALUE,
	    GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
	    { 1, 
	        {
	    /*0*/   {
	                GSA_DVR_BOOKING_TYPE_RECORDING,
	                GSA_DVR_BOOKING_MODE_EVENT_BASE,
	                GSA_DVR_BOOKING_SOURCE_USER,
	                GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
	                {GSA_DVR_RECORD_STATUS_COMPLETED}
	            } 
	        }
	    }
	},

/* Indx = 44  ALL RECORDED EVENT BASED PARTIAL CONTENT*/ 
	{
	    GSAMRDVR_TESTCASE_045, 1, 3, (uint8_t *)"dummy",
	    GSA_SEARCH_STATUS_COMPLETE,
	    GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
	    GSA_SEARCH_CLOSE_SUCCESS,
	    TEST_GSAMRDVR_UNDEFINED_VALUE,
	    TEST_GSAMRDVR_UNDEFINED_VALUE,
	    GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
	    { 1, 
	        {
	    /*0*/   {
	                GSA_DVR_BOOKING_TYPE_RECORDING,
	                GSA_DVR_BOOKING_MODE_EVENT_BASE,
	                GSA_DVR_BOOKING_SOURCE_USER,
	                GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
	                {GSA_DVR_RECORD_STATUS_COMPLETED}
	            } 
	        }
	    }
	},


/* Indx = 45  ALL RECORDED TIME BASED*/ 
    {
        GSAMRDVR_TESTCASE_046, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_TIME_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                } 
            }
        }
    },

/* Indx = 46  ALL RECORDED TIME BASED FULL CONTENT*/ 
	{
	    GSAMRDVR_TESTCASE_047, 1, 3, (uint8_t *)"dummy",
	    GSA_SEARCH_STATUS_COMPLETE,
	    GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
	    GSA_SEARCH_CLOSE_SUCCESS,
	    TEST_GSAMRDVR_UNDEFINED_VALUE,
	    TEST_GSAMRDVR_UNDEFINED_VALUE,
	    GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
	    { 1, 
	        {
	    /*0*/   {
	                GSA_DVR_BOOKING_TYPE_RECORDING,
	                GSA_DVR_BOOKING_MODE_TIME_BASE,
	                GSA_DVR_BOOKING_SOURCE_USER,
	                GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
	                {GSA_DVR_RECORD_STATUS_COMPLETED}
	            } 
	        }
	    }
	},

/* Indx = 47  ALL RECORDED TIME BASED PARTIAL CONTENT*/ 
	{
	    GSAMRDVR_TESTCASE_048, 1, 3, (uint8_t *)"dummy",
	    GSA_SEARCH_STATUS_COMPLETE,
	    GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
	    GSA_SEARCH_CLOSE_SUCCESS,
	    TEST_GSAMRDVR_UNDEFINED_VALUE,
	    TEST_GSAMRDVR_UNDEFINED_VALUE,
	    GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
	    { 1, 
	        {
	    /*0*/   {
	                GSA_DVR_BOOKING_TYPE_RECORDING,
	                GSA_DVR_BOOKING_MODE_TIME_BASE,
	                GSA_DVR_BOOKING_SOURCE_USER,
	                GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
	                {GSA_DVR_RECORD_STATUS_COMPLETED}
	            } 
	        }
	    }
	},

/* Indx = 48  ALL RECORDED EVEN and TIME BASED*/ 
    {
        GSAMRDVR_TESTCASE_049, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },             
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_TIME_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                } 
            }
        }
    },

/* Indx = 49  ALL RECORDED EVENT AND TIME BASED FULL CONTENT*/ 
	{
	    GSAMRDVR_TESTCASE_050, 1, 3, (uint8_t *)"dummy",
	    GSA_SEARCH_STATUS_COMPLETE,
	    GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
	    GSA_SEARCH_CLOSE_SUCCESS,
	    TEST_GSAMRDVR_UNDEFINED_VALUE,
	    TEST_GSAMRDVR_UNDEFINED_VALUE,
	    GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
	    { 2, 
	        {
	    /*0*/   {
	                GSA_DVR_BOOKING_TYPE_RECORDING,
	                GSA_DVR_BOOKING_MODE_EVENT_BASE,
	                GSA_DVR_BOOKING_SOURCE_USER,
	                GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
	                {GSA_DVR_RECORD_STATUS_COMPLETED}
	            }, 
	    /*1*/   {
	                GSA_DVR_BOOKING_TYPE_RECORDING,
	                GSA_DVR_BOOKING_MODE_TIME_BASE,
	                GSA_DVR_BOOKING_SOURCE_USER,
	                GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
	                {GSA_DVR_RECORD_STATUS_COMPLETED}
	            } 
	        }
	    }
	},

/* Indx = 50  ALL RECORDED EVENT AND TIME BASED PARTIAL CONTENT*/ 
	{
	    GSAMRDVR_TESTCASE_051, 1, 3, (uint8_t *)"dummy",
	    GSA_SEARCH_STATUS_COMPLETE,
	    GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
	    GSA_SEARCH_CLOSE_SUCCESS,
	    TEST_GSAMRDVR_UNDEFINED_VALUE,
	    TEST_GSAMRDVR_UNDEFINED_VALUE,
	    GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
	    { 2, 
	        {
	    /*0*/   {
	                GSA_DVR_BOOKING_TYPE_RECORDING,
	                GSA_DVR_BOOKING_MODE_EVENT_BASE,
	                GSA_DVR_BOOKING_SOURCE_USER,
	                GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
	                {GSA_DVR_RECORD_STATUS_COMPLETED}
	            }, 
	    /*1*/   {
	                GSA_DVR_BOOKING_TYPE_RECORDING,
	                GSA_DVR_BOOKING_MODE_TIME_BASE,
	                GSA_DVR_BOOKING_SOURCE_USER,
	                GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
	                {GSA_DVR_RECORD_STATUS_COMPLETED}
	            } 
	        }
	    }
	},


/* Indx = 51 ALL_EPG_RECORD_AND_NO_CONTENT */ 
    {
        GSAMRDVR_TESTCASE_052, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_NO_CONTENT,
                    {0}
                } 
            }
        }
    },


/* Indx = 52  ALL_RECORD_AND_CORRUPTED_CONTENT */ 
    {
        GSAMRDVR_TESTCASE_053, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_CORRUPTED_CONTENT,
                    {0}
                } 
            }
        }
    },

/* Indx = 53 ALL_RECORD_AND_PENDING_CONTENT */ 
    {
        GSAMRDVR_TESTCASE_054, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PENDING_CONTENT,
                    {0}
                }
            }
        }
    },

/* Indx = 54 ALL_RECORD_AND_SUSPENDED_CONTENT */ 
    {
        GSAMRDVR_TESTCASE_055, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_SUSPENDED_CONTENT,
                    {0}
                }
            }
        }
    },


/* Indx = 55 ALL_RECORD_AND_STATUS_STARTING_RECORDING */
    {
        GSAMRDVR_TESTCASE_056, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_STARTING}
                } 
            }
        }
    },


/* Indx = 56 ALL_RECORD_AND_STATUS_STOPING_RECORDING */
    {
        GSAMRDVR_TESTCASE_057, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_STOPPING}
                } 
            }
        }
    },

/* Indx = 57 ALL_RECORD_AND_STATUS_SUSPENDED_RECORDING */
    {
        GSAMRDVR_TESTCASE_058, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_SUSPENDED}
                }
            }
        }
    },

/* Indx = 58 ALL_RECORD_AND_STATUS_FAILED_RECORDING */
    {
        GSAMRDVR_TESTCASE_059, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_FAILED}
                } 
            }
        }
    },


/* download related MRDVR testcases */
/* Indx = 59 ALL_DOWNLOAD */ 
    {
        GSAMRDVR_TESTCASE_060, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,{0}
                }
            }
        }
    },

/* Indx = 60 DOWNLOADED*/ 
    {
        GSAMRDVR_TESTCASE_061, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                } 
            }
        }
    },

/* Indx = 61 DOWNLOADED PARTIAL*/ 
    {
        GSAMRDVR_TESTCASE_062, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                } 
            }
        }
    },

/* Indx = 62 DOWNLOADED FULL*/ 
    {
        GSAMRDVR_TESTCASE_063, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                } 
            }
        }
    },

/* Indx = 63 DOWNLOADED STARTING*/ 
    {
        GSAMRDVR_TESTCASE_064, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_STARTING}
                } 
            }
        }
    },

/* Indx = 64 DOWNLOADED IN PROGRESS*/ 
    {
        GSAMRDVR_TESTCASE_065, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_IN_PROGRESS}
                } 
            }
        }
    },

/* Indx = 65 DOWNLOADED STOPPING */ 
    {
        GSAMRDVR_TESTCASE_066, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_STOPPING}
                } 
            }
        }
    },

/* Indx = 66 DOWNLOADED SUSPENDED */ 
    {
        GSAMRDVR_TESTCASE_067, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_SUSPENDED}
                } 
            }
        }
    },

/* Indx = 67 DOWNLOADED FAILED */ 
    {
        GSAMRDVR_TESTCASE_068, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_FAILED}
                } 
            }
        }
    },

/* EPG STORYBOARD SCENARIOS WITH SAME UDN FOR MULTIPLE TESTCASES */

/* Indx = 68 RECORDED_FULL_PARTIAL WITH SAME UDN*/  
/* covers storyboard recorded tab*/
    {
        GSAMRDVR_TESTCASE_069, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },      
                {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 69 RECORDING WITH SAME UDN */  
/* covers storyboard recording in progress */
    {
        GSAMRDVR_TESTCASE_070, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_IN_PROGRESS}
                }
            }
        }
    },

/* Indx = 70 RECORDED_FULL_PARTIAL_SERIES_CHILD_EVENTS WITH SAME UDN */ 
    {
        GSAMRDVR_TESTCASE_071, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE, /* To confirm event base needed for series events */
                    GSA_DVR_BOOKING_SOURCE_SERIES_SIGNUP,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },                 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,/* To confirm event base needed for series events */
                    GSA_DVR_BOOKING_SOURCE_SERIES_SIGNUP,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 71 RECORDED_FULL_PARTIAL VIEWED WITH SAME UDN*/  
/* recorded viewed*/
    {
        GSAMRDVR_TESTCASE_072, 1, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TRUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },                 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 72 RECORDED_FULL_PARTIAL NON VIEWED WITH SAME UDN*/  
/* recorded not viewed*/
    {
        GSAMRDVR_TESTCASE_073, 1, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        FALSE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },               
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },


/* Indx = 73 CURRENT_FUTURE_RECORD AND REMINDERS WITH SAME UDN */ 
/* covers storyboard Booked tab*/
    {
        GSAMRDVR_TESTCASE_074, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 3, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_IN_PROGRESS}
                },                
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_BOOKED}
                },
        /*2*/   {
                    GSA_DVR_BOOKING_TYPE_REMINDER,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_REMINDER_STATUS_BOOKED}
                }
            }
        }
    },

/* Indx = 74 CONTENT_DOWNLOAD_FULL_PARTIAL WITH SAME UDN */ 
    {
        GSAMRDVR_TESTCASE_075, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                } 
            }
        },
    },

/* Indx = 75 CONTENT_DOWNLOAD_FULL_PARTIAL_VIEWED WITH SAME UDN */ 
    {
        GSAMRDVR_TESTCASE_076, 1, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TRUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                } 
            }
        },
    },  

/* Indx = 76 CONTENT_DOWNLOAD_FULL_PARTIAL_NON_VIEWED WITH SAME UDN */ 
    {
        GSAMRDVR_TESTCASE_077, 1, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        FALSE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                } 
            }
        },
    },

/* Indx = 77 CONTENT_DOWNLOAD_IN_PROGRESS WITH SAME UDN */ 
    {
        GSAMRDVR_TESTCASE_078, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_IN_PROGRESS}
                } 
            }
        },
    },

/* EPG STORYBOARD SCENARIOS WITH 2 SERVERS FOR DIFFERENT UDN */

/* Indx = 78 RECORDED_FULL_PARTIAL 2 SERVERS*/  
/* covers storyboard recorded tab*/
    {
        GSAMRDVR_TESTCASE_079, 2, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },            
                {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 79 RECORDING WITH 2 SERVERS */  
/* covers storyboard recording in progress */
    {
        GSAMRDVR_TESTCASE_080, 2, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_IN_PROGRESS}
                }
            }
        }
    },

/* Indx = 80 RECORDED_FULL_PARTIAL VIEWED WITH 2 SERVERS*/  
/* recorded viewed*/
    {
        GSAMRDVR_TESTCASE_081, 2, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TRUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },      
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 81 RECORDED_FULL_PARTIAL NON VIEWED WITH 2 SERVERS*/  
/* recorded not viewed*/
    {
        GSAMRDVR_TESTCASE_082, 2, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        FALSE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },      
                {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 82 RECORDED_FULL_PARTIAL_SERIES_CHILD_EVENTS WITH 2 SERVERS */ 
    {
        GSAMRDVR_TESTCASE_083, 2, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE, /* To confirm event base needed for series events */
                    GSA_DVR_BOOKING_SOURCE_SERIES_SIGNUP,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },            
                {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,/* To confirm event base needed for series events */
                    GSA_DVR_BOOKING_SOURCE_SERIES_SIGNUP,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 83 CURRENT_FUTURE_RECORD AND REMINDERS WITH 2 SERVERS */ 
/* covers storyboard Booked tab*/
    
    {
        GSAMRDVR_TESTCASE_084, 2, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,   
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 3, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_IN_PROGRESS}
                },    
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_RECORD_STATUS_BOOKED}
                },
        /*2*/   {
                    GSA_DVR_BOOKING_TYPE_REMINDER,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    0,
                    {GSA_DVR_REMINDER_STATUS_BOOKED}
                }
            }
        }
    },

/* Indx = 84 CONTENT_DOWNLOAD_FULL_PARTIAL WITH 2 SERVERS */ 
    {
        GSAMRDVR_TESTCASE_085, 2, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                } 
            }
        },
    },

/* Indx = 85 CONTENT_DOWNLOAD_FULL_PARTIAL_VIEWED WITH 2 SERVERS */ 
    {
        GSAMRDVR_TESTCASE_086, 2, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TRUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                } 
            }
        },
    },  

/* Indx = 86 CONTENT_DOWNLOAD_FULL_PARTIAL_NON_VIEWED WITH 2 SERVERS */ 
    {
        GSAMRDVR_TESTCASE_087, 2, 4, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        FALSE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_PDL_DOWNLOAD_STATUS_COMPLETED}
                } 
            }
        },
    },

/* Indx = 87 CONTENT_DOWNLOAD_IN_PROGRESS WITH 2 SERVERS*/ 
    {
        GSAMRDVR_TESTCASE_088, 2, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 1, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD,
                    0,0,0,
                    {GSA_PDL_DOWNLOAD_STATUS_IN_PROGRESS}
                } 
            }
        },
    },

/* Indx = 88 RECORDED_FULL_PARTIAL with max result 20 and partial threshold 5*/
    {
        GSAMRDVR_TESTCASE_089, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,       
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },               
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }

            }
        }
    },

/* Indx = 89 RECORDED_FULL_PARTIAL with max result 20 and partial threshold 10*/
    {
        GSAMRDVR_TESTCASE_090, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,       
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },         
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }

            }
        }
    },
    
/* Indx = 90 RECORDED_FULL_PARTIAL with max result 20 and partial threshold 15*/
    {
        GSAMRDVR_TESTCASE_091, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,       
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },             
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },
    
/* Indx = 91 RECORDED_FULL_PARTIAL with retrieval next page being on last page */
    {
        GSAMRDVR_TESTCASE_092, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,       
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },    
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }

            }
        }
    },
    
/* Indx = 92 RECORDED_FULL_PARTIAL with retrieval prev page being on first page */
    {
        GSAMRDVR_TESTCASE_093, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,       
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },  
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 93 RECORDED_FULL_PARTIAL with retrieval till last page and coming back to first page */
    {
        GSAMRDVR_TESTCASE_094, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,       
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },          
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 94 RECORDED_FULL_PARTIAL with retrieval count 5 */
    {
        GSAMRDVR_TESTCASE_095, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,       
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }, 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 95 RECORDED_FULL_PARTIAL with retrieval count 10 */
    {
        GSAMRDVR_TESTCASE_096, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,       
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },               
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 96 RECORDED_FULL_PARTIAL with retrieval count 15 */
    {
        GSAMRDVR_TESTCASE_097, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,       
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },                
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },

/* Indx = 97 RECORDED_FULL_PARTIAL in multiple loops*/
    {
        GSAMRDVR_TESTCASE_098, 1, 3, (uint8_t *)"dummy",
        GSA_SEARCH_STATUS_COMPLETE,
        GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS,
        GSA_SEARCH_CLOSE_SUCCESS,       
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        TEST_GSAMRDVR_UNDEFINED_VALUE,
        GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF,
        { 2, 
            {
        /*0*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                },                 
        /*1*/   {
                    GSA_DVR_BOOKING_TYPE_RECORDING,
                    GSA_DVR_BOOKING_MODE_EVENT_BASE,
                    GSA_DVR_BOOKING_SOURCE_USER,
                    GSA_DVR_CONTENT_STATUS_ALL_CONTENT,
                    {GSA_DVR_RECORD_STATUS_COMPLETED}
                }
            }
        }
    },
};

/* STATIC FUNCTION DECLERATIONS */
static NAV_API_STATUS Test_GSAMRDVR_PropertiesCallBack(
                            NAV_SESSION_TYPE        session_type,
                            NAV_OPERATION_HANDLE    session_handle,
                            NAV_SESSION_PROPERTY    *properties,
                            NAV_USHORT              num_properties_requested);
static NAV_API_STATUS Test_GSAMRDVR_DiscoveryCallBack(
                            NAV_OPERATION_HANDLE    discovery_session_handle,
                            NAV_ULONG               device_number,
                            NAV_DEVICE_NOTIFY_TYPE  ntfy_type,
                            NAV_API_TYPE            api_type,
                            NAV_USHORT              upnp_error_code);
static STATUS Test_GSAMRDVR_SetParambagForDeviceDiscovery(
                            PARAMBAG_PARAMETER_BAG  *param_bag);
static STATUS Test_GSAMRDVR_DeviceDiscovery(NAV_OPERATION_HANDLE *discovery_handle);
static STATUS Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo(
                            NAV_OPERATION_HANDLE    *discovery_handle,
                            NAV_USHORT              *friendly_name,
                            NAV_PARTIAL_DEVICE_INFO *partial_device_info);
static STATUS Test_GSAMRDVR_BrowDestroyHandles(
                            PARAMBAG_PARAMETER_BAG 	param_bag,
                            NAV_OPERATION_HANDLE   	browse_handle,
                            NAV_ULONG              	resp_handle);
static NAV_API_STATUS Test_GSAMRDVR_BrowsingCallBack(
                            NAV_OPERATION_HANDLE 	browse_session_handle,
                            void 					*browse_response,
                            NAV_BROWSE_NOTIFY_TYPE 	ntfy_type,
                            NAV_API_TYPE 			api_type,
                            NAV_INT32 				upnp_error_code,
                            NAV_USER_COOKIE 		user_ctx);

// void STATUS Test_GSAMRDVR_GetParam(); 

static PARAMBAG_API_STATUS Test_GSAMRDVR_BrowSetParambagForDefValues(
                            PARAMBAG_PARAMETER_BAG 	*param_bag);

static NAV_API_STATUS Test_GSAMRDVR_BrowseAndGetRespHandle(
                            NAV_OPERATION_HANDLE     *browse_handle,
                            PARAMBAG_PARAMETER_BAG   param_bag);

static STATUS Test_GSAMRDVR_BrowGetObjectId();

static STATUS Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle(
                            uint16_t indx,                  
                            SYSTEMSTRING_Handle 	*udn_handle_1,
                            SYSTEMSTRING_Handle 	*udn_handle_2,
                            SYSTEMSTRING_Handle 	*obj_handle);
static STATUS Test_GSAMRDVR_SysStrCreate(uint8_t 	*search_str,
                            SYSTEMSTRING_Handle 	*sys_str_handle); 

static void Test_GSAMRDVR_AnalyseSearchNodeData(
                            GSA_RESULT_ELEM 		* node_data, 
                            GSA_USER_COOKIE 		user_ctx);

static void Test_GSAMRDVR_SysStringCompAndGetBytes(GSA_STRING_TYPE string_type,
							GSA_SYSTEM_STRING 		system_string,
							GSA_USER_COOKIE     	user_ctx);

static void Test_GSAMRDVR_SysStringGetBytes(GSA_SYSTEM_STRING system_string);

static void Test_GSAMRDVR_GetChannelLocatorHandleValues(GSA_LOCATOR channel_locator); 
static void Test_GSAMRDVR_GetLocatorHandleValues(GSA_LOCATOR locator);
static void Test_GSAMRDVR_GetExtendedParamValues(GSA_RESULT_EXT_FIELD_PARAMETER_BAG extended_param_handle);

static STATUS Test_GSAMRDVR_CloseAndDestroyHandles(
                            uint16_t indx,
                            SYSTEMSTRING_Handle sys_str_handle,
                            SYSTEMSTRING_Handle udn_handle_1,
                            SYSTEMSTRING_Handle udn_handle_2,
                            GSA_OPERATION_HANDLE search_handle,
                            GSA_PARAMETER_BAG param_bag_handle,
                            SYSTEMSTRING_Handle obj_handle);
static STATUS Test_GSAMRDVR_SeriesCloseAndDestroyHandles(uint16_t indx,
                            SYSTEMSTRING_Handle sys_str_handle,
                            SYSTEMSTRING_Handle udn_handle_1,
                            SYSTEMSTRING_Handle udn_handle_2,
                            GSA_OPERATION_HANDLE search_handle,
                            GSA_PARAMETER_BAG param_bag_handle,
                            SYSTEMSTRING_Handle obj_handle);
static STATUS Test_GSAMRDVR_SetSearchParamsForDiffFilters(
	                        uint16_t indx,
	                        SYSTEMSTRING_Handle sys_str_handle,
	                        GSA_SEARCH_CONFIGURATIONS *search_cfg,
	                        GSA_PARAMETER_BAG_PARAMETER *param_bag,
	                        GSA_SERVER_INFO_LIST *device_info,
	                        GSA_DVR_BOOKING_INFO_LIST *booking_list,
	                        GSA_CONTENT_CLASSIFICATION_TYPE_LIST *classification_list,
	                        SYSTEMSTRING_Handle udn_handle_1,
	                        SYSTEMSTRING_Handle udn_handle_2,
	                        SYSTEMSTRING_Handle obj_handle);
static STATUS Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres5(
                            uint16_t indx,
                            SYSTEMSTRING_Handle sys_str_handle,
                            GSA_SEARCH_CONFIGURATIONS *search_cfg,
                            GSA_PARAMETER_BAG_PARAMETER *param_bag,
                            GSA_SERVER_INFO_LIST *device_info,
                            GSA_DVR_BOOKING_INFO_LIST *booking_list,
                            SYSTEMSTRING_Handle udn_handle_1,
                            SYSTEMSTRING_Handle udn_handle_2,
                            SYSTEMSTRING_Handle obj_handle);
static STATUS Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres10(
                            uint16_t indx,
                            SYSTEMSTRING_Handle sys_str_handle,
                            GSA_SEARCH_CONFIGURATIONS *search_cfg,
                            GSA_PARAMETER_BAG_PARAMETER *param_bag,
                            GSA_SERVER_INFO_LIST *device_info,
                            GSA_DVR_BOOKING_INFO_LIST *booking_list,
                            SYSTEMSTRING_Handle udn_handle_1,
                            SYSTEMSTRING_Handle udn_handle_2,
                            SYSTEMSTRING_Handle obj_handle);
static STATUS Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres15(
                            uint16_t indx,
                            SYSTEMSTRING_Handle sys_str_handle,
                            GSA_SEARCH_CONFIGURATIONS *search_cfg,
                            GSA_PARAMETER_BAG_PARAMETER *param_bag,
                            GSA_SERVER_INFO_LIST *device_info,
                            GSA_DVR_BOOKING_INFO_LIST *booking_list,
                            SYSTEMSTRING_Handle udn_handle_1,
                            SYSTEMSTRING_Handle udn_handle_2,
                            SYSTEMSTRING_Handle obj_handle);                                
static STATUS Test_GSAMRDVR_SetSearchParamsForSeriesGrpID(
                            uint16_t indx,
                            SYSTEMSTRING_Handle sys_str_handle,
                            GSA_SEARCH_CONFIGURATIONS *search_cfg,
                            GSA_PARAMETER_BAG_PARAMETER *param_bag,
                            GSA_SERVER_INFO_LIST *device_info,
                            GSA_DVR_BOOKING_INFO_LIST *booking_list,
                            SYSTEMSTRING_Handle udn_handle_1,
                            SYSTEMSTRING_Handle udn_handle_2,
                            SYSTEMSTRING_Handle obj_handle);
static STATUS Test_GSAMRDVR_SetSearchParamsForXpushGrpID(
                            uint16_t indx,
                            SYSTEMSTRING_Handle sys_str_handle,
                            GSA_SEARCH_CONFIGURATIONS *search_cfg,
                            GSA_PARAMETER_BAG_PARAMETER *param_bag,
                            GSA_SERVER_INFO_LIST *device_info,
                            GSA_DVR_BOOKING_INFO_LIST *booking_list,
                            SYSTEMSTRING_Handle udn_handle_1,
                            SYSTEMSTRING_Handle udn_handle_2,
                            SYSTEMSTRING_Handle obj_handle);
static STATUS Test_GSAMRDVR_SetSearchParams(
                            uint16_t indx,
                            SYSTEMSTRING_Handle sys_str_handle,
                            GSA_SEARCH_CONFIGURATIONS *search_cfg,
                            GSA_PARAMETER_BAG_PARAMETER *param_bag,
                            GSA_SERVER_INFO_LIST *device_info,
                            GSA_DVR_BOOKING_INFO_LIST *booking_list,
                            GSA_CONTENT_CLASSIFICATION_TYPE_LIST *classification_list,
                            SYSTEMSTRING_Handle udn_handle_1,
                            SYSTEMSTRING_Handle udn_handle_2,
                            SYSTEMSTRING_Handle obj_handle);
static STATUS Test_GSAMRDVR_CreateSysLocatorAndSetProp(
                            SYSTEMLOCATOR_Protocol sys_loc_protocol,
                            SYSTEMLOCATOR_Type sys_loc_type,
                            SYSTEMLOCATOR_Handle *sys_loc_handle,
                            SYSTEMLOCATOR_Propid sys_loc_prop_id,
                            uint8_t *property_value);
static STATUS Test_GSAMRDVR_CreateAndSetParams(uint16_t indx,
								GSA_PARAMETER_BAG			*param_bag_handle,
								GSA_PARAMETER_BAG_PARAMETER	*param_bag,
								GSA_SEARCH_CONFIGURATIONS 	*search_cfg,
								GSA_SERVER_INFO_LIST      	*device_info, 
    							GSA_DVR_BOOKING_INFO_LIST 	*booking_list,
    							GSA_CONTENT_CLASSIFICATION_TYPE_LIST *classification_list,
    							SYSTEMSTRING_Handle			sys_str_handle,
    							SYSTEMSTRING_Handle			udn_handle_1,
								SYSTEMSTRING_Handle			udn_handle_2,
								SYSTEMSTRING_Handle			obj_handle);

static STATUS Test_GSAMRDVR_SetSearchParamsForGrpChildEvents(
	                        uint16_t indx,
	                        GSA_SEARCH_CONFIGURATIONS *group_search_cfg,
	                        GSA_PARAMETER_BAG_PARAMETER *group_param_bag,
	                        GSA_SERVER_INFO_LIST *group_device_info,
	                        GSA_DVR_BOOKING_INFO_LIST *group_booking_list,
	                        SYSTEMSTRING_Handle udn_handle_1,
	                        SYSTEMSTRING_Handle udn_handle_2,
	                        SYSTEMSTRING_Handle obj_handle,
	                        SYSTEMLOCATOR_Handle group_handle);
STATUS Test_GSAMRDVR_GroupContentSearch(
                            uint16_t indx,
                            SYSTEMSTRING_Handle udn_handle_1,
                            SYSTEMSTRING_Handle udn_handle_2,
                            SYSTEMSTRING_Handle obj_handle);




/* STATIC FUNCTION IMPLEMENTATIONS */

/* device discovery */

/*******************************************************************************
*
*  Function Name   : Test_GSAMRDVR_PropertiesCallBack
*
*  Description     : Get the session properties of the discovered device
*
*  Parameters      : [OUT]NAV_SESSION_TYPE        session_type,
*					 [OUT]NAV_OPERATION_HANDLE	session_handle,
* 					 [OUT]NAV_SESSION_PROPERTY	*properties,
* 					 [OUT]NAV_USHORT				num_properties_requested
*
*  Returns         : NAV_API_STATUS
*
*******************************************************************************/
static NAV_API_STATUS Test_GSAMRDVR_PropertiesCallBack(
                            NAV_SESSION_TYPE        session_type,
                            NAV_OPERATION_HANDLE    session_handle,
                            NAV_SESSION_PROPERTY    *properties,
                            NAV_USHORT              num_properties_requested)
{

    f_test_gsamrdvr_properties_list = num_properties_requested;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Test_GSAMRDVR_PropertiesCallBack",
        "<<<<<<<<<<<<<<<<< PROPERTIES CALL BACK FUNC >>>>>>>>>>>>>>>>>>>>> [\n]num_properties_requested=[%u], query_status=[%u]", 
        num_properties_requested, properties->status));

	/* post semaphore */
	DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	    "Test_GSAMRDVR_PropertiesCallBack", 
	    "CoreDroidSemPost called on PropertiesCallBack"));
	CoreDroidSemPost();

	return (NAV_STATUS_OK);  /* pc lint 533 */
} 

/*******************************************************************************
*
*  Function Name   : Test_GSAMRDVR_DiscoveryCallBack
*
*  Description     : callback function for device discovery. 
*
*  Parameters      :[OUT]	NAV_OPERATION_HANDLE	  discovery_session_handle,
*					[OUT]	NAV_ULONG				  device_number,
*					[OUT]	NAV_DEVICE_NOTIFY_TYPE	  ntfy_type,
*					[OUT]	NAV_API_TYPE			  api_type,
*					[OUT]	NAV_USHORT				  upnp_error_code
*
*  Returns         :STATUS
*
*******************************************************************************/
static NAV_API_STATUS Test_GSAMRDVR_DiscoveryCallBack( 
                            NAV_OPERATION_HANDLE      discovery_session_handle,
                            NAV_ULONG                 device_number,
                            NAV_DEVICE_NOTIFY_TYPE    ntfy_type,
                            NAV_API_TYPE              api_type,
                            NAV_USHORT                upnp_error_code)
{
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
        "Test_GSAMRDVR_DiscoveryCallBack",
        "<<<<<<<<<<<<<<<<< DISCOVERY CALL BACK FUNC >>>>>>>>>>>>>>>>>>>>>\n device_number=[%u], api_type=[%u], ntfy_type=[%u], upnp_error_code:[%u], discovery_session_handle:[%u]",
        device_number, api_type, ntfy_type, upnp_error_code, discovery_session_handle));
    
    if(device_number != 0)
    {
        f_test_gsamrdvr_device_count++;
    }
    
    return (NAV_STATUS_OK);  /* pc lint 533 */
}


/*******************************************************************************
*
*  Function Name   : Test_GSAMRDVR_SetParambagForDeviceDiscovery
*
*  Description     : set param bag values for device discovery
*
*  Parameters      : [IN]PARAMBAG_PARAMETER_BAG * param_bag
*
*  Returns         : STATUS
*
*******************************************************************************/
static STATUS Test_GSAMRDVR_SetParambagForDeviceDiscovery(PARAMBAG_PARAMETER_BAG * param_bag)
{
    STATUS                   ret_status      = NOT_OK;
    PARAMBAG_API_STATUS      parambag_status = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER   discovery_params[4];
    NAV_DEVICE_FILTER        device_filter;
    UBYTE                    indx            = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SetParambagForDeviceDiscovery", "ENTRY"));

    do
    {
        if(NULL == param_bag)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_GSAMRDVR_SetParambagForDeviceDiscovery", 
                "!!!!!PASSING NULL param_bag"));
            break;
        }

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_GSAMRDVR_SetParambagForDeviceDiscovery", 
                "!!!!!PARAMBAG_API_Create--FAILED, parambag_status:[%u]", 
                parambag_status));
            break;
        }

        device_filter.number_of_device_filters        = 1;
        memcpy(device_filter.device_filters[0].string, TEST_GSAMRDVR_FILTER_STRING, sizeof(TEST_GSAMRDVR_FILTER_STRING));
        device_filter.device_filters[0].string_len    = sizeof(TEST_GSAMRDVR_FILTER_STRING);

        discovery_params[indx].type           = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
        discovery_params[indx].data_type      = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value = (PARAMBAG_ULONG)DLNA_DISCOVER_DMS;
        indx++;

        /* add the device type */
        discovery_params[indx].type           = (PARAMBAG_ULONG)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        discovery_params[indx].data_type      = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value = (PARAMBAG_ULONG)DLNA_DMP;
        indx++;

        /* add the timeout value */
        discovery_params[indx].type           = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
        discovery_params[indx].data_type      = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value = TEST_GSAMRDVR_TIMEOUT_VALUE;
        indx++;

        /* add the timeout value */
        discovery_params[indx].type           = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER;
        discovery_params[indx].data_type      = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        discovery_params[indx].data.aggr_data.data     = (void *)&device_filter;
        discovery_params[indx].data.aggr_data.data_len = sizeof(NAV_DEVICE_FILTER);
        indx++;

        /* Set the parambag with device discovery params */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "Test_GSAMRDVR_SetParambagForDeviceDiscovery", 
            "PARAMBAG_API_SetParameter - called"));
    
        parambag_status = PARAMBAG_API_SetParameter(*param_bag, 
                                                    discovery_params, indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_GSAMRDVR_SetParambagForDeviceDiscovery",
                "!!!!!PARAMBAG_API_SetParameter--FAILED, parambag_status:[%u]", 
                parambag_status));
                break;
        }

        ret_status = OK;

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMRDVR_SetParambagForDeviceDiscovery", 
        "EXIT, ret_status=[%u]", ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : Test_GSAMRDVR_DeviceDiscovery
*
*  Description     : Set parambag , do the device discovery and destroy the param bag
*
*  Parameters      : [OUT]NAV_OPERATION_HANDLE *discovery_handle
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_GSAMRDVR_DeviceDiscovery(NAV_OPERATION_HANDLE *discovery_handle)
{
    STATUS                 status            = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_DeviceDiscovery", "ENTRY"));

    do
    {
        if(NULL == discovery_handle)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_GSAMRDVR_DeviceDiscovery", "!!!!!PASSING NULL discovery_handle"));
            break;
        }
        
        /* Create a parameter bag & set the necessary values for discovery */
        parambag_status = Test_GSAMRDVR_SetParambagForDeviceDiscovery(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "Test_GSAMRDVR_DeviceDiscovery", 
            "<<<<<<<DEVICE DISCOVERY STARTED>>>>>>> --- NAVIGATOR_API_DeviceDiscoveryStart()"));
        
        /* API to discover the devices */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                 discovery_handle,
                                                 param_bag, 
                                                 Test_GSAMRDVR_DiscoveryCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_GSAMRDVR_DeviceDiscovery",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart--FAILED, navigator_status:[%u]",
                navigator_status));
            break;
        }
        
        OSTimeDly(TEST_GSAMRDVR_DD_DELAY_IN_TICKS);

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "Test_GSAMRDVR_DeviceDiscovery", 
            "NAVIGATOR_API_DeviceDiscoveryStart, discovery_handle:[%u]", 
            discovery_handle));

        if(f_test_gsamrdvr_device_count == 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_GSAMRDVR_DeviceDiscovery",
                "!!!!!NO DEVICES DISCOVERED, f_test_device_count=[%u]",
                f_test_gsamrdvr_device_count));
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
                "Test_GSAMRDVR_DeviceDiscovery",
                "!!!!!PARAMBAG_API_ParameterBagDestroy() Failed, parambag_status=[%u]",
                parambag_status));
        }
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMRDVR_DeviceDiscovery", "EXIT, status=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo
*
*  Description     : Get partial device info the discovered devices
*
*  Parameters      : [IN]NAV_OPERATION_HANDLE *discovery_handle,
*	                 [IN]NAV_USHORT                  *friendly_name, 
*	                 [OUT]NAV_PARTIAL_DEVICE_INFO     *partial_device_info
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
static STATUS Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo(NAV_OPERATION_HANDLE *discovery_handle,
                                              NAV_USHORT                  *friendly_name, 
                                              NAV_PARTIAL_DEVICE_INFO     *partial_device_info) 
{
    STATUS                  status            = NOT_OK;
    STATUS                  ret_status        = NOT_OK;
    NAV_API_STATUS          navigator_status  = NAV_STATUS_NOT_OK;
    NAV_DEVICE_LIST_REQUEST device_info         = {0};
    NAV_DEVICE_LIST_REQUEST *tmp_dev_info       = NULL;
    NAV_SESSION_PROPERTY    session_properties  = {0};
    NAV_PARTIAL_DEVICE_INFO *tmp_ptr = NULL;
    NAV_PARTIAL_DEVICE_INFO *tmp_ptr_first_dev = NULL;
    NAV_UBYTE               count = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo", "ENTRY"));

	ret_status = Test_NAVMRDVR_DiscoveryGetPartialDeviceInfo(discovery_handle, partial_device_info);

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
                "Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo", 
                "!!!!!NULL parameter, no_of_devices (or) discovery_handle (or) partial_info_ptr"));
            break;
        }
        
        status = Test_GSAMRDVR_DeviceDiscovery(discovery_handle);
        if(OK != status)
        {
            break;
        }
		
        device_info.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO) * f_test_gsamrdvr_device_count);
        if(NULL == device_info.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAV_AllocateMemoryForSessionPropetries", 
                "!!!!!MEMORY ALLOCATION FAILED---(list_req_ptr->application_mem.allocated_memory)"));
            break;
        }
        memset((device_info.application_mem).allocated_memory, 0, sizeof(NAV_PARTIAL_DEVICE_INFO) * f_test_gsamrdvr_device_count);

        device_info.starting_index  = 0;
        device_info.requested_count = f_test_gsamrdvr_device_count;
        device_info.type_of_request = NAV_DEVICE_INFO_PARTIAL;

        session_properties.type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        session_properties.data.aggr_data.data     = (void *)&device_info;
        session_properties.data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);
            
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAV_GetDeviceInfoReqt", "NAVIGATOR_API_GetSessionProperties() CALLED"));
        
        /* get the complete device info by passing all valid parameters */
        navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                              *discovery_handle, 
                                                              &session_properties,
                                                              1, 
                                                              Test_GSAMRDVR_PropertiesCallBack);
#if 0
        OSTimeDly(TEST_GSAMRDVR_SP_DELAY_IN_TICKS);
#endif   

        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo",
            "CoreDroidSemPend for get session properties")); 
        CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

        if((NAV_STATUS_ASYNC    != navigator_status) || 
           (NAV_QUERY_STATUS_OK != session_properties.status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo", 
                "$$$$$ NAVIGATOR_API_GetSessionProperties --- navigator_status=[%u], session_properties.status=[%u]",
                navigator_status, session_properties.status));
            break;
        }

        tmp_dev_info = (NAV_DEVICE_LIST_REQUEST *)(session_properties.data.aggr_data.data);
        tmp_ptr  = (NAV_PARTIAL_DEVICE_INFO *)tmp_dev_info->application_mem.allocated_memory;
        tmp_ptr_first_dev = (NAV_PARTIAL_DEVICE_INFO *)tmp_dev_info->application_mem.allocated_memory;

        for(count = 0; count < f_test_gsamrdvr_properties_list; count++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo",
                "FRIENDLY-NAME==> Actual=[%s], Exp=[%s]", 
                tmp_ptr->friendly_name, friendly_name));

            if(!strcmp(tmp_ptr->friendly_name, (char *)friendly_name))
            {
                memcpy(partial_device_info, tmp_ptr, sizeof(NAV_PARTIAL_DEVICE_INFO));
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo",
                    "<<<REQUIRED DEVICE FOUND>>>"));

                ret_status = OK;
                break;
            }
            tmp_ptr++;
        }

        if(OK != ret_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowGetDeviceInfo", "!!!!! Required device not present. "));

            /* Copy partial device info of first discovered device if requested device is not found */
            memcpy(partial_device_info, tmp_ptr_first_dev, sizeof(NAV_PARTIAL_DEVICE_INFO));
            
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowGetDeviceInfo",
                "<<< First discovered partial device info is copied as requested device is not found>>>"));

            ret_status = OK;
        }

    }while(0);

    if(NULL != device_info.application_mem.allocated_memory)
    {
        NAV_PORT_free(device_info.application_mem.allocated_memory);
    } 
#endif

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo", 
        "EXIT, ret_status=[%u]", ret_status));

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   :Test_GSAMRDVR_BrowDestroyHandles
*
*  Description     : destroy param bag handles of the device discovery
*
*  Parameters      : [IN]PARAMBAG_PARAMETER_BAG param_bag,
*                	 [IN]NAV_OPERATION_HANDLE   browse_handle,
*                	 [IN]NAV_ULONG              resp_handle
*
*  Returns         : STATUS
*
*******************************************************************************/
static STATUS Test_GSAMRDVR_BrowDestroyHandles(
                PARAMBAG_PARAMETER_BAG param_bag,
                NAV_OPERATION_HANDLE   browse_handle,
                NAV_ULONG              resp_handle)
{
    STATUS status = OK;
    PARAMBAG_API_STATUS parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS      navigator_status = NAV_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "Test_GSAMRDVR_BrowDestroyHandles",
    "Entry")); 

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_BrowseAndGetRespHandle", "[param_bag]= [%u], [browse_handle]= [%u],[resp_handle]= [%u],",
        param_bag,browse_handle,resp_handle));


    if(PARAMBAG_INVALID_HANDLE != param_bag)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_GSAMRDVR_BrowDestroyHandles", "Destroying parambag handle"));

        /* API to destroy the created parambag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_BrowDestroyHandles",
                "!!!!! PARAMBAG_API_ParameterBagDestroy FAILED, parambag_status:[%u]",
                parambag_status));
           status = NOT_OK;
        }
    }

    if(NAV_INVALID_HANDLE != browse_handle)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "Test_GSAMRDVR_BrowDestroyHandles", "Destroying Browse Session"));

        /* Destroy Browse session */
        navigator_status = NAVIGATOR_API_BrowseDestroySession(browse_handle);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_BrowDestroyHandles",
                "!!!!! NAVIGATOR_API_BrowseDestroySession FAILED, navigator_status:[%u]",
                navigator_status));
            status = OK; 
        }
    }

    if(NAVT_INVALID_NUM != resp_handle)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_BrowDestroyHandles", "Destroying Resp Handle"));

        /* Destroy response handle */
        navigator_status = NAVTOOLS_API_DestroyRespHandle(resp_handle);
        if(NAVT_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_BrowDestroyHandles",
                "!!!!! NAVTOOLS_API_DestroyRespHandle FAILED, navigator_status:[%u]",
                navigator_status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMRDVR_BrowDestroyHandles", "Exit, status=[%u]", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Test_GSAMRDVR_BrowsingCallBack
*
*  Description     : callback function for browsing.
*
*  Parameters      : [IN]NAV_OPERATION_HANDLE browse_session_handle,
*                    [OUT]void *browse_response,
*                    [OUT]NAV_BROWSE_NOTIFY_TYPE ntfy_type,
*                    [OUT]NAV_API_TYPE api_type,
*                    [OUT]NAV_INT32 upnp_error_code,
*                    [OUT]NAV_USER_COOKIE user_ctx 
*
*  Returns         : NAV_API_STATUS
*
*******************************************************************************/


static NAV_API_STATUS Test_GSAMRDVR_BrowsingCallBack(
                  NAV_OPERATION_HANDLE browse_session_handle,
                                void *browse_response,
                                NAV_BROWSE_NOTIFY_TYPE ntfy_type,
                                NAV_API_TYPE api_type,
                                NAV_INT32 upnp_error_code,
                                NAV_USER_COOKIE user_ctx )
{
    memcpy(&f_test_gsamrdvr_browse_response, 
           (NAV_BROWSE_RESPONSE *)browse_response, sizeof(NAV_BROWSE_RESPONSE));


    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
    "Test_GSAMRDVR_BrowsingCallBack",
      "\n api_type=%u, ntfy_type=%u, upnp_error_code=%u, Resp_handle=[%u]",
        api_type, 
        ntfy_type, 
        upnp_error_code, 
        f_test_gsamrdvr_browse_response.mrdvr_resp_handle));

    
    printf("\n<<<<<<<<<<<<<<<<<<<<<<<<<< BROWSING CALLBACK <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n");
    printf("browse_session_handle = [%u] \n", browse_session_handle);
    printf("ntfy_type = [%u] \n", ntfy_type);
    printf("api_type = [%u] \n", api_type);
    printf("upnp_error_code = [%u] \n", upnp_error_code);
    printf("\n");
    printf("Resp_handle = [%u] \n", f_test_gsamrdvr_browse_response.mrdvr_resp_handle);
    printf("BrowseResponseType = [%u] \n", f_test_gsamrdvr_browse_response.type);
    printf("Total_count = [%lu]\n", f_test_gsamrdvr_browse_response.total_count);
    printf("Display_count = [%lu]\n", f_test_gsamrdvr_browse_response.number_returned);
    printf("containers = [%u] \n", f_test_gsamrdvr_browse_response.containers_returned);
    printf("items = [%u] \n", f_test_gsamrdvr_browse_response.items_returned);

    f_test_gsamrdvr_browsing_cl_bk_st = TRUE;

    CoreDroidSemPost();
	return (NAV_STATUS_OK);  /* pc lint 533 */
}
                                 
/*******************************************************************************
*
*  Function Name   :Test_GSAMRDVR_BrowSetParambagForDefValues
*
*  Description     :Set param bag valus for browsing
*
*  Parameters      :[IN]PARAMBAG_PARAMETER_BAG *param_bag
*
*  Returns         :PARAMBAG_API_STATUS
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_GSAMRDVR_BrowSetParambagForDefValues(PARAMBAG_PARAMETER_BAG *param_bag)
{
    PARAMBAG_API_STATUS     parambag_status    = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  browsing_params[4] = {{0}};
    NAV_PARAM_SORT_CRITERIA sort_criteria      = {0};
    NAV_USHORT              indx               = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_BrowSetParambagForDefValues", "ENTRY"));

    do
    {
        if(NULL == param_bag)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_BrowSetParambagForDefValues", 
                "!!!!!Recieved Null param_bag"));
            break;
        }

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_BrowSetParambagForDefValues",
                "!!!!! PARAMBAG_API_Create FAILED, parambag_status:[%u]",
                parambag_status));
            break;
        }

        sort_criteria.sort_order   = NAV_SORT_ASCENDING;
        sort_criteria.type_of_sort = NAV_SORT_NONE;

        /* Update Device Information */
        browsing_params[indx].type                        = NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        browsing_params[indx].data.aggr_data.data         = &f_test_gsamrdvr_partial_devc_info;
        browsing_params[indx].data.aggr_data.data_len     = sizeof(NAV_PARTIAL_DEVICE_INFO);
        indx++;

         /* Update Accept Language */
        browsing_params[indx].type                        = NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_STRING;
        browsing_params[indx].data.string_data.string     = (PARAMBAG_UBYTE *)TEST_NAVMRDVR_LANG_ENG;
        browsing_params[indx].data.string_data.string_len = sizeof(TEST_NAVMRDVR_LANG_ENG);
        indx++;

        /* Update Device Type */
        browsing_params[indx].type                        = NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_INT;
        browsing_params[indx].data.int_value              = (PARAMBAG_ULONG)DLNA_DMP;
        indx++;

        /* Set sort criteria */
        browsing_params[indx].type                        = NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        browsing_params[indx].data.aggr_data.data         = (void *) &sort_criteria;
        browsing_params[indx].data.aggr_data.data_len     = sizeof(NAV_PARAM_SORT_CRITERIA);
        indx++;

        parambag_status = PARAMBAG_API_SetParameter(*param_bag, 
                                                    browsing_params, indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_BrowSetParambagForDefValues",
                "!!!!! PARAMBAG_API_SetParameter - Failed, parambag_status:[%u]",
                parambag_status));
            break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMRDVR_BrowSetParambagForDefValues", 
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}

/*******************************************************************************
*
*  Function Name   :Test_GSAMRDVR_BrowseAndGetRespHandle
*
*  Description     :Browse and get responce handles
*
*  Parameters      :[OUT]NAV_OPERATION_HANDLE      *browse_handle,
*                   [IN]PARAMBAG_PARAMETER_BAG    param_bag
*
*  Returns         : NAV_API_STATUS
*
*******************************************************************************/
static NAV_API_STATUS Test_GSAMRDVR_BrowseAndGetRespHandle(
                                        NAV_OPERATION_HANDLE      *browse_handle,
                                        PARAMBAG_PARAMETER_BAG    param_bag)
{
    NAV_API_STATUS       navigator_status    =   NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST   browse_request;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_BrowseAndGetRespHandle", "Entry"));
    do
    {
        if(NULL == browse_handle) 
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_BrowseAndGetRespHandle", "!!!!!NULL params"));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_BrowseAndGetRespHandle",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(browse_handle,
                                    param_bag, Test_GSAMRDVR_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_BrowseAndGetRespHandle",
                "$$$$$$$ NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }
        browse_request.object_id = (char *)NAV_PORT_malloc(sizeof(NAV_UPNP_ROOT_CONTAINER_ID));
        if(NULL == browse_request.object_id)
        {
            break;
        }
        browse_request.property_filters.filter_type = (NAV_PARAM_FILTER_TYPE *)NAV_PORT_malloc(sizeof(NAV_PARAM_FILTER_TYPE));
        if(NULL == browse_request.property_filters.filter_type)
        {
            break;
        }

        strcpy(browse_request.object_id, NAV_UPNP_ROOT_CONTAINER_ID);
        browse_request.starting_index                   = 0;
        browse_request.requested_count                  = 5;
        browse_request.browse_flag                      = NAV_BROWSE_DIRETCHILDREN;
        browse_request.property_filters.no_of_values    = 1;
        browse_request.property_filters.filter_type[0]  = NAV_FILTER_OBJECT_ID;
        browse_request.browse_filter.number_of_filters  = 1;
        browse_request.browse_filter.filter             = NULL;
        browse_request.application_mem.allocated_memory = NULL;
        browse_request.application_mem.allocate_size    = 0;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_BrowseAndGetRespHandle", "NAVIGATOR_API_Browse() Called"));

        /* API to browse and to get the resp handle from Cb func */
        navigator_status = NAVIGATOR_API_Browse(*browse_handle, 
                                                param_bag, 
                                                &browse_request, 
                                                0);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_BrowseAndGetRespHandle",
                "$$$$$$$ NAVIGATOR_API_Browse(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        CoreDroidSemPend(TEST_NAVMRDVR_BROWSE_TIMEOUT);

        if(TRUE != f_test_gsamrdvr_browsing_cl_bk_st)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_BrowseAndGetRespHandle",
                "!!!!! Callback status has failed, cb_status=[%u]",
                f_test_gsamrdvr_browsing_cl_bk_st));
            navigator_status = NAV_STATUS_NOT_OK;
            break;
        }
        navigator_status = NAV_STATUS_OK;

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMRDVR_BrowseAndGetRespHandle",
        "Exit, navigator_status=[%u]", navigator_status));

    return(navigator_status);
}

/*******************************************************************************
*
*  Function Name   :Test_GSAMRDVR_BrowGetObjectId
*
*  Description     :Browse and get object id of the PVR container
*
*  Parameters      :[NONE]
*
*  Returns         :STATUS
*
*******************************************************************************/
static STATUS Test_GSAMRDVR_BrowGetObjectId()
{
    STATUS                    ret_status       = NOT_OK;
    NAV_API_STATUS            navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_API_STATUS       parambag_status  = PARAMBAG_STATUS_NOT_OK;
    SYSTEM_STATUS             sys_status       = SYSTEMSTRING_STATUS_FAILED;
    NAV_ULONG                 resp_handle      = NAV_INVALID_HANDLE;
    NAV_OPERATION_HANDLE      browse_handle    = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG    param_bag        = PARAMBAG_INVALID_HANDLE;
    UBYTE                     indx             = 0;
    uint32_t                  title_Length     = 0;
    uint8_t                   title_buffer[NAV_MAX_STR_LEN] = {0};
    uint32_t                  objId_Length     = 0;
    uint8_t                   objId_buffer[NAV_MAX_STR_LEN] = {0};
    NAVT_REQUESTED_DATA_TYPES data;
    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowGetDeviceInfo", "ENTRY"));

    do
    {
        parambag_status = Test_GSAMRDVR_BrowSetParambagForDefValues(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
        navigator_status = Test_GSAMRDVR_BrowseAndGetRespHandle(&browse_handle, 
                                                                param_bag);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        resp_handle = f_test_gsamrdvr_browse_response.mrdvr_resp_handle;

        for(indx = 0; indx < f_test_gsamrdvr_browse_response.total_count; indx++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_BrowGetObjectId",
                "NAVIGATOR_API_GetParameter_AtIndex() Called for indx=[%u], total_count=[%u]",
                indx, f_test_gsamrdvr_browse_response.total_count));

            navigator_status = NAVTOOLS_API_GetParameter_AtIndex(resp_handle,
                                                indx, 1,
                                                PARAM_TYPE_TITLE,
                                                DATATYPE_SYSTEM_STRING, &data);
            
            if(NAV_STATUS_OK != navigator_status)
            {
                ret_status = NOT_OK;
                break;
            }

            sys_status = SYSTEMSTRING_GetBytes(data.sys_string,
                                               SYSTEMSTRING_ENCODING_UNCHANGED,
                                               TEST_NAVMRDVR_STR_LEN,
                                                &title_Length,
                                                title_buffer);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_GSAMRDVR_BrowGetObjectId",
                    "!!!!!SYSTEMSTRING_GetBytes() Failed,  sys_status=[%u]", 
                    sys_status));
                ret_status = NOT_OK;
            }

            navigator_status = NAVTOOLS_API_GetParameter_AtIndex(resp_handle,
                                                indx, 1,
                                                PARAM_TYPE_OBJECT_ID,
                                                DATATYPE_SYSTEM_STRING, &data);
            
            if(NAV_STATUS_OK != navigator_status)
            {
                ret_status = NOT_OK;
                break;
            }

            sys_status = SYSTEMSTRING_GetBytes( data.sys_string,
                                                SYSTEMSTRING_ENCODING_UNCHANGED,
                                                TEST_NAVMRDVR_STR_LEN,
                                                &objId_Length,
                                                &objId_buffer[0]);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_GSAMRDVR_BrowGetObjectId",
                    "!!!!!SYSTEMSTRING_GetBytes() Failed,  sys_status=[%u]", 
                    sys_status));
                ret_status = NOT_OK;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_BrowGetObjectId",
                "title_buffer=[%s], objId_buffer[%s]", title_buffer, objId_buffer));

            if(!strcmp((char *)title_buffer, (char *)TEST_NAVMRDVR_PVR_CONTAINER))
            {
                strcpy((char *)f_test_gsamrdvr_pvr_obj_id, (char *)objId_buffer);
                ret_status = OK;
            }
        }   
    }while(0);

    if(OK != Test_GSAMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMRDVR_BrowGetObjectId", "EXIT, ret_status=[%u]", ret_status));

    return(ret_status); 
}

/******************************************************************************
 * Function Name : Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle
 *
 * Description   : Create the system string for the search string provided 
 *                 and return the system string handle.
 *
 * Param         : [IN]uint16_t indx,                  
                   [OUT]SYSTEMSTRING_Handle *udn_handle_1,
                   [OUT]SYSTEMSTRING_Handle *udn_handle_2,
                   [OUT]SYSTEMSTRING_Handle *obj_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle( 
                                    uint16_t indx,                  
                                    SYSTEMSTRING_Handle *udn_handle_1,
                                    SYSTEMSTRING_Handle *udn_handle_2,
                                    SYSTEMSTRING_Handle *obj_handle)
{
    STATUS status = NOT_OK;
    do
    {
        /* do the device discovery and get the udn of server 1. Only one time */
        if(f_test_gsamrdvr_first_dev_disc_flag == false)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle", 
                "Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo for server 1 called"));
             
            status = Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo(
                                            (NAV_OPERATION_HANDLE *)&f_test_gsamrdvr_discovery_handle,
                                            (char *)TEST_GSAMRDVR_SERVER_NAME_1,
                                            &f_test_gsamrdvr_partial_devc_info);
            
            if((OK != status) || (f_test_gsamrdvr_partial_devc_info.udn == NULL))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_GSAMRDVR_GetChildEvents", "Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo for server 1 failed "));
                break;
            }
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle", 
                "Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo for server 1 called, f_test_gsamrdvr_discovery_handle:[%u], udn:[%s]",
                f_test_gsamrdvr_discovery_handle, f_test_gsamrdvr_partial_devc_info.udn));

            
            f_test_gsamrdvr_first_dev_disc_flag = true;
        }
        /* do the Browsing and get the obj handle for PVR container. Only one time */
        if(f_test_gsamrdvr_browsing_flag == false)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle", 
                "Test_GSAMRDVR_BrowGetObjectId called"));

            status = Test_GSAMRDVR_BrowGetObjectId();

            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_GSAMRDVR_GetChildEvents", "Test_GSAMRDVR_BrowGetObjectId failed "));
                break;
            }

            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle", 
                    "Test_GSAMRDVR_BrowGetObjectId successfull. object id for PVR container:[%s]",
                    f_test_gsamrdvr_pvr_obj_id));
            
            f_test_gsamrdvr_browsing_flag = true;
        }
        /* create system string for udn url STB1  */
        status = Test_GSAMRDVR_SysStrCreate(f_test_gsamrdvr_partial_devc_info.udn, udn_handle_1);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle", 
                "<<<<< Test sys str create FAILED for udn_handle_1>>>>>, status:[%d]", 
                status));

            break;
        }
        /* Create system string udn_handle_2 only when number of servers is equal to 2 */ 
        if (g_test_gsamrdvr_search_ip_params[indx].num_of_servers == 2)
        {
            /* do the device discovery and get the udn of server 2. Only one time */
            if(f_test_gsamrdvr_second_dev_disc_flag == false)
            {
                 DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle", 
                "Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo for server 2 called, f_test_gsamrdvr_discovery_handle:[%u]",
                f_test_gsamrdvr_discovery_handle));

                 
                status = Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo(&f_test_gsamrdvr_discovery_handle,
                                        (char *)TEST_GSAMRDVR_SERVER_NAME_2,
                                        &f_test_gsamrdvr_partial_devc_info);
                
                if(OK != status && f_test_gsamrdvr_partial_devc_info.udn != NULL)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_GSAMRDVR_GetChildEvents", "Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo for server 2 failed "));
                    break;
                }
                
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle", 
                "Test_GSAMRDVR_DiscoveryGetPartialDeviceInfo for server 2 called, f_test_gsamrdvr_discovery_handle:[%u], udn:[%s]",
                f_test_gsamrdvr_discovery_handle, f_test_gsamrdvr_partial_devc_info.udn));

                
                f_test_gsamrdvr_second_dev_disc_flag = true;
            }   

            /* create system string for udn url STB2 */     
            status = Test_GSAMRDVR_SysStrCreate(f_test_gsamrdvr_partial_devc_info.udn, udn_handle_2);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle", 
                    "<<<<< Test sys str create FAILED for udn_handle_2>>>>>, status:[%d]", 
                    status));

                break;
            }       
        }

        /* create system string for object handle */
        status = Test_GSAMRDVR_SysStrCreate(/*TEST_GSAMRDVR_OBJ_HNDLE*/&f_test_gsamrdvr_pvr_obj_id[0], obj_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle", 
                "<<<<< Test sys str create FAILED for obj_handle>>>>>, status:[%d]", 
                status));

            break;
        }

		status = OK;
    }while(0);
	
	DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle", 
        "status:[%d] --Exit",
        status));
	
    return(status);
}


/*lint -e778*/ /*Constant expression evaluates to 0 in operation '&'*/
/*lint -e717*/ /* This comment is to eliminate the 'do-while(0)' PCLint warning */
/******************************************************************************
 * Function Name : Test_GSAMRDVR_SysStrCreate
 *
 * Description   : Create the system string for the search string provided 
 *                 and return the system string handle.
 *
 * Param         : [in]uint8_t *search_str,
 *                 [out]SYSTEMSTRING_Handle *sys_str_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMRDVR_SysStrCreate(uint8_t *search_str,
                                    SYSTEMSTRING_Handle *sys_str_handle)
{
    SYSTEM_STATUS   sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    uint32_t        str_actual_length = 0;
    uint8_t         buff[70] = {0}; 
    uint16_t        i = 0;
    STATUS          status = OK;
    SYSTEMLANG_ISO639 language;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SysStrCreate", "--Entry"));

    /* map the language to be used in system string create */
    sys_status = SYSTEMLANG_MapIso639((uint8_t*)TEST_GSAMRDVR_SYSTEM_LANG_ISO639_ENG,
                                        &language);
    if(sys_status != SYSTEMLANG_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_SysStrCreate", 
            "<<<<< SYSTEMLANG_MapIso639 FAILED >>>>>, sys_status:[0x%x]", 
            sys_status));

        status = NOT_OK;
    }

    /* get system string handle from system string create */
    sys_status = SYSTEMSTRING_Create(search_str,
                                    (uint8_t)strlen((const int8_t *)search_str),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    language,
                                    true, 
                                    sys_str_handle);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_SysStrCreate", 
            "<<<<< SYSTEMSTRING_Create FAILED >>>>>, *sys_str_handle:[0x%x], sys_status:[0x%x]", 
            *sys_str_handle, sys_status));

        status = NOT_OK;
    }

#if 1 /* enable it for debug purpose only */
    /* Get a byte representation of the string in a given encoding,
     * without null terminator 
     */
    sys_status = SYSTEMSTRING_GetBytes(*sys_str_handle, 
                                        SYSTEMSTRING_ENCODING_UNCHANGED, 
                                        strlen((const int8_t *)search_str),
                                        &str_actual_length, 
                                        buff);
    if(sys_status != SYSTEMSTRING_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_SysStrCreate", 
            "<<<<< SYSTEMSTRING_GetBytes FAILED >>>>>, *sys_str_handle:[0x%x], sys_status:[0x%x]",
            *sys_str_handle, sys_status));
        
        status = NOT_OK;
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMRDVR_SysStrCreate", 
        "SYSTEMSTRING_GetBytes for I/P str, sys_status:[0x%x], str len:[%d], str_actual_length:[%d], buff:[",
        sys_status, strlen((const int8_t *)search_str), str_actual_length));
    for(i = 0; i < 70; i++)
    {
        printf("%c", buff[i]);
    }
    printf("]\n");
#endif

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SysStrCreate", 
        "*sys_str_handle:[0x%x], sys_status:[0x%x], status:[%u] --Exit", 
        *sys_str_handle, sys_status, status));
    
    return (status);
}


/******************************************************************************
 * Function Name : Test_GSAMRDVR_AnalyseSearchNodeData  
 *
 * Description   : Analyse the node_data for search operation
 *
 * Param         : [in] GSA_RESULT_ELEM * node_data
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
static void Test_GSAMRDVR_AnalyseSearchNodeData(
                                GSA_RESULT_ELEM * node_data, 
                                GSA_USER_COOKIE user_ctx)
{
    TEST_GSAMRDVR_USER_CTX_DATA * testcase_user_ctx; 
    testcase_user_ctx = (TEST_GSAMRDVR_USER_CTX_DATA *)user_ctx;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_AnalyseSearchNodeData", 
        "TC_id:[%u], node_data:[0x%x], node_data->type:[%d]--Entry",
        testcase_user_ctx->testcase_id, 
        node_data, node_data->type));


    if(node_data->type == GSA_RESULT_ELEM_TYPE_DVR_EVENT)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_AnalyseSearchNodeData", "from DVR EVENT"));


		/* system string get bytes for result name */ 
		DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
			   "Test_GSAMRDVR_AnalyseSearchNodeData", 
			   "Test_GSAMRDVR_SysStringCompAndGetBytes for result name called"));	
		Test_GSAMRDVR_SysStringCompAndGetBytes(node_data->elem.dvr_info.result_name.string_type,
									node_data->elem.dvr_info.result_name.string.system_string,
									user_ctx);
		
		/* system string get bytes for sort name */ 
		DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
			   "Test_GSAMRDVR_AnalyseSearchNodeData", 
			   "Test_GSAMRDVR_SysStringCompAndGetBytes for sort name called"));
		Test_GSAMRDVR_SysStringCompAndGetBytes(node_data->elem.dvr_info.sort_name.string_type,
									node_data->elem.dvr_info.sort_name.string.system_string,
									user_ctx);
		
		/* system string get bytes for Thumbnail URL */ 
		DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
			   "Test_GSAMRDVR_AnalyseSearchNodeData", 
			   "Test_GSAMRDVR_SysStringCompAndGetBytes for Thumbnail url called"));
		Test_GSAMRDVR_SysStringGetBytes(node_data->elem.dvr_info.thumbnail_url);

		/* debugs for recorded time, dvr_flag, dvr_flag, duration, price */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_AnalyseSearchNodeData from DVR", 
            "\nrecorded_time:[%u] \ndvr_flag:[0x%x] \nseries_id:[%u] \nduration:[%u] \nprice:[%u]",
            node_data->elem.dvr_info.recorded_time,
            node_data->elem.dvr_info.dvr_flag,
            node_data->elem.dvr_info.series_id,
            node_data->elem.dvr_info.duration,
            node_data->elem.dvr_info.price));
		
 		/* debugs for epg_info_bits, year_of_release, episode_num, date, recording_state */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_AnalyseSearchNodeData from DVR", 
            "\nepg_info_bits:[%u] \ngenre:[%u] \nsub_genre:[%u] \ncontent:[%u] \nparental_rating:[%u]",
            node_data->elem.dvr_info.epg_info_bits,
            node_data->elem.dvr_info.genre,
            node_data->elem.dvr_info.sub_genre,
            node_data->elem.dvr_info.content,
            node_data->elem.dvr_info.parental_rating));
		
        /* debugs for recorded time, dvr_flag, dvr_flag, duration, price */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_AnalyseSearchNodeData from DVR", 
            "\nstar_rating:[%u] \nyear_of_release:[%u] \nepisode_num:[%u] \ndate:[%u] \nrecording_state:[%u]",
            node_data->elem.dvr_info.star_rating,
            node_data->elem.dvr_info.year_of_release,
            node_data->elem.dvr_info.episode_num,
            node_data->elem.dvr_info.date,
            node_data->elem.dvr_info.recording_state));

		/* debugs for num_audio_streams, actual_duration, record_status, content_status, is_failed */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_AnalyseSearchNodeData from DVR", 
            "\nnum_audio_streams:[%u] \n actual_duration:[%u] \nrecord_status:[%u] \ncontent_status:[%u] \nis_failed:[%u]",
            node_data->elem.dvr_info.num_audio_streams,
            node_data->elem.dvr_info.actual_duration,
            node_data->elem.dvr_info.record_status,
            node_data->elem.dvr_info.content_status,
            node_data->elem.dvr_info.is_failed));

		/* debugs for is_collapsed, is_collapsed, relevancy_score, origin_type */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_AnalyseSearchNodeData from DVR", 
            "\nis_collapsed:[%u],\n gsa result type:[%u], \n relevancy_score:[%u]",
            node_data->is_collapsed,
            node_data->type,
            node_data->relevancy_score));
		
		/* debugs for locator handle values */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_AnalyseSearchNodeData from DVR", 
            "Test_GSAMRDVR_GetLocatorHandleValues Called. locator_handle=[%u]",
            node_data->elem.dvr_info.locator)); 
        Test_GSAMRDVR_GetLocatorHandleValues(node_data->elem.dvr_info.locator);

		/* debugs for channel locator handle values */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_AnalyseSearchNodeData from DVR", 
            "Test_GSAMRDVR_GetLocatorHandleValues Called. channel_locator_handle=[%u]",
            node_data->elem.dvr_info.channel_locator));         
        Test_GSAMRDVR_GetChannelLocatorHandleValues(node_data->elem.dvr_info.channel_locator);

		/* debugs for extended param bag info values */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_AnalyseSearchNodeData from DVR", 
            "Test_GSAMRDVR_GetExtendedParamValues Called. extended_info handle=[%u",
            node_data->elem.dvr_info.extended_info));           
        Test_GSAMRDVR_GetExtendedParamValues(node_data->elem.dvr_info.extended_info);
		
		 /* print collapse_title Only for group events like servies and Xpush */
		if(f_test_gsamrdvr_content_group_id_set == true)
		{
			/* system string get bytes for collapse title */ 
			DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
			   "Test_GSAMRDVR_AnalyseSearchNodeData", 
			   "Test_GSAMRDVR_SysStringGetBytes for collapse title called"));
			Test_GSAMRDVR_SysStringGetBytes(node_data->collapsed_info.collapse_title);	
		}	

        /* content id */
        /* content instance id */
    }
    else    
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_AnalyseSearchNodeData", 
            "<<<<< analyse node data for GSA_RESULT_ELEM_TYPE_DVR_EVENT not performed >>>>>, node_data->type:[%d]",
            node_data->type));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMRDVR_AnalyseSearchNodeData", "TC_id:[%u]--Exit", 
        testcase_user_ctx->testcase_id));

}

/******************************************************************************
 * Function Name : Test_GSAMRDVR_SysStringCompAndGetBytes
 *
 * Description   : system string get bytes for system string handle
 *
 * Param         : [in]GSA_STRING_TYPE string_type,
 *				   [in]GSA_SYSTEM_STRING system_string
 *
 * Return        :  NONE
 *****************************************************************************/
static void Test_GSAMRDVR_SysStringCompAndGetBytes(GSA_STRING_TYPE string_type,
											GSA_SYSTEM_STRING system_string,
											GSA_USER_COOKIE user_ctx)
{
    SYSTEM_STATUS               sys_status;
    SYSTEMSTRING_CompareResult  sys_str_compare_rslt;
	uint32_t                    actual_length = 0;
    uint8_t                     buffer[20] = {0}; 
	SYSTEMLANG_ISO639 			language;
	TEST_GSAMRDVR_USER_CTX_DATA * testcase_user_ctx; 
    testcase_user_ctx = (TEST_GSAMRDVR_USER_CTX_DATA *)user_ctx;
	

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SysStringCompAndGetBytes", 
        "string_type = [%u], system_string = [%u] =  --Entry",
        string_type,system_string));

    if(string_type == GSA_STRING_TYPE_SYSTEM_STRING)
    {
        /* compare strings */
        sys_status = SYSTEMSTRING_Compare(
                    testcase_user_ctx->sys_str_handle, 
                    system_string, 
                    language, 
                    &sys_str_compare_rslt);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_SysStringCompAndGetBytes from DVR", 
                "<<<<< SYSTEMSTRING_Compare failed  >>>>>, sys_status:[0x%x]",
                sys_status));
        }

        /* get bytes */
        actual_length = 0;
        memset(buffer, 0x00, 20);
        sys_status = SYSTEMSTRING_GetBytes( 
                    system_string, 
                    SYSTEMSTRING_ENCODING_UNCHANGED, 
                    sizeof(buffer), 
                    &actual_length, 
                    buffer);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_SysStringCompAndGetBytes from DVR", 
                "<<<<< SYSTEMSTRING_GetBytes >>>>>, sys_status:[0x%x]",
                sys_status));
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_SysStringCompAndGetBytes from DVR", 
            "SYSTEMSTRING_GetBytes for O/P str, sys_status:[0x%x], actual_length:[%d], string_name:[%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c]",
            sys_status,
            actual_length,
            buffer[0], buffer[1], buffer[2], buffer[3], buffer[4],
            buffer[5], buffer[6], buffer[7], buffer[8], buffer[9],
            buffer[10], buffer[11], buffer[12], buffer[13], buffer[14],
            buffer[15], buffer[16], buffer[17], buffer[18], buffer[19]));         
    }
}

/******************************************************************************
 * Function Name : Test_GSAMRDVR_SysStringGetBytes
 *
 * Description   : system string get bytes for system string handle
 *
 * Param         : [in]GSA_SYSTEM_STRING system_string
 *
 * Return        :  NONE
 *****************************************************************************/
static void Test_GSAMRDVR_SysStringGetBytes(GSA_SYSTEM_STRING system_string)
{
    SYSTEM_STATUS               sys_status;
	uint32_t                    actual_length = 0;
    uint8_t                     buffer[20] = {0};   
	
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SysStringGetBytes", 
        "system_string = [%u] =  --Entry",
        system_string));


        /* get bytes */
        actual_length = 0;
        memset(buffer, 0x00, 20);
        sys_status = SYSTEMSTRING_GetBytes( /* BB: here for printing collapse_title SYSTEMSTRING_Compare is not called */
                    system_string, 			/* SR: collapse_title and thumbnail url are of type system string. no need to compare  */
                    SYSTEMSTRING_ENCODING_UNCHANGED, 
                    sizeof(buffer), 
                    &actual_length, 
                    buffer);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_SysStringGetBytes from DVR", 
                "<<<<< SYSTEMSTRING_GetBytes for collapse_title >>>>>, sys_status:[0x%x]",
                sys_status));
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_SysStringGetBytes from DVR", 
            "SYSTEMSTRING_GetBytes for O/P str for collapse_title, sys_status:[0x%x], actual_length:[%d], collapse_title:[%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c]",
            sys_status,
            actual_length,
            buffer[0], buffer[1], buffer[2], buffer[3], buffer[4],
            buffer[5], buffer[6], buffer[7], buffer[8], buffer[9],
            buffer[10], buffer[11], buffer[12], buffer[13], buffer[14],
            buffer[15], buffer[16], buffer[17], buffer[18], buffer[19]));
}

/******************************************************************************
 * Function Name : Test_GSAMRDVR_GetLocatorHandleValues
 *
 * Description   : Get result properties using loctor handle
 *
 * Param         : [in]GSA_LOCATOR locator
 *
 * Return        :  NONE
 *****************************************************************************/
static void Test_GSAMRDVR_GetLocatorHandleValues(GSA_LOCATOR locator)
{

    SYSTEM_STATUS sys_status;
    uint32_t event_id;

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	    "Test_GSAMRDVR_GetLocatorHandleValues", 
	    "Entry"));

    if(locator.type == GSA_LOCATOR_TYPE_SYSTEM_LOCATOR)
    {
		/* get from system locator */
        sys_status = SYSTEMLOCATOR_GetStringProperty(locator.locator.locator_handle,                                
                                        SYSTEMLOCATOR_PROPID_S_URI,
                                        TEST_GSAMRDVR_COMMON_MAX_STRING_SIZE,
                                        &f_test_gsamrdvr_content_group_id[0]);              
        if(sys_status == SYSTEMLOCATOR_STATUS_OK)
        {
            /* print system locator property group ID*/
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_GetLocatorHandleValues", 
                "f_test_gsamrdvr_content_group_id = [%s]",
                &f_test_gsamrdvr_content_group_id[0])); 

            f_test_gsamrdvr_content_group_id_set = true;                
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_GetLocatorHandleValues", 
                "SYSTEMLOCATOR_GetStringProperty for content group ID FAILED. sys_status = [%u]",
                sys_status));                       
        }
        
/* get event_id value from system locator */
        sys_status = SYSTEMLOCATOR_GetIntegerProperty(locator.locator.locator_handle,
                                        SYSTEMLOCATOR_PROPID_I_EVENT_ID,
                                        &event_id);             
        if(sys_status == SYSTEMLOCATOR_STATUS_OK)
        {
            /* print system locator property group ID*/
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_GetLocatorHandleValues", 
                "event_id = [%u]",
                event_id));                 
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_GetLocatorHandleValues", 
                "SYSTEMLOCATOR_GetStringProperty for event_id FAILED. sys_status = [%u]",
                sys_status));                       
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_GetLocatorHandleValues", 
            "locator type is other than SYSTEM_LOCATOR, locator.type = [%d]",
            locator.type));
    }
}



/******************************************************************************
 * Function Name : Test_GSAMRDVR_GetChannelLocatorHandleValues
 *
 * Description   : Get result properties using loctor handle
 *
 * Param         : [in]GSA_LOCATOR channel_locator
 *
 * Return        :  NONE
 *****************************************************************************/
static void Test_GSAMRDVR_GetChannelLocatorHandleValues(GSA_LOCATOR channel_locator)
{
    SYSTEM_STATUS sys_status;
    uint32_t service_id;
    uint32_t transport_stream_id;
    uint32_t network_id;

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMRDVR_GetChannelLocatorHandleValues", 
        "Entry"));

    if(channel_locator.type == GSA_LOCATOR_TYPE_SYSTEM_LOCATOR)
    {
/* get content service_id value from system locator */
        sys_status = SYSTEMLOCATOR_GetIntegerProperty(channel_locator.locator.locator_handle,
                                        SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                        &service_id);               
        if(sys_status == SYSTEMLOCATOR_STATUS_OK)
        {
            /* print system locator property service ID*/
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_GetChannelLocatorHandleValues", 
                "service_id = [%u]",
                service_id));           
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_GetChannelLocatorHandleValues", 
                "SYSTEMLOCATOR_GetStringProperty for service_id FAILED. sys_status = [%u]",
                sys_status));                       
        }

        
/* get  transport_stream_id value from system locator */
        sys_status = SYSTEMLOCATOR_GetIntegerProperty(channel_locator.locator.locator_handle,
                                        SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                        &transport_stream_id);              
        if(sys_status == SYSTEMLOCATOR_STATUS_OK)
        {
            /* print system locator property transport_id*/
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_GetChannelLocatorHandleValues", 
                "transport_stream_id = [%u]",
                transport_stream_id));          
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_GetChannelLocatorHandleValues", 
                "SYSTEMLOCATOR_GetStringProperty for transport_id FAILED. sys_status = [%u]",
                sys_status));                       
        }   
    
/* get  network_id value from system locator */
        sys_status = SYSTEMLOCATOR_GetIntegerProperty(channel_locator.locator.locator_handle,
                                        SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                        &network_id);               
        if(sys_status == SYSTEMLOCATOR_STATUS_OK)
        {
            /* print system locator property transport_id*/
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_GetChannelLocatorHandleValues", 
                "network_id = [%u]",
                network_id));           
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_GetChannelLocatorHandleValues", 
                "SYSTEMLOCATOR_GetStringProperty for network_id FAILED. sys_status = [%u]",
                sys_status));                       
        }       
    }
    else
    {       
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_GetChannelLocatorHandleValues", 
            "channel_locator.type is other thanSYSTEM_LOCATOR, channel_locator.type = [%d]",
            channel_locator.type));
    }
}

/******************************************************************************
 * Function Name : Test_GSAMRDVR_GetExtendedParamValues
 *
 * Description   : Get result properties using extended parambag handle
 *
 * Param         : [in]GSA_RESULT_EXT_FIELD_PARAMETER_BAG extended_param_handle
 *
 * Return        :  NONE
 *****************************************************************************/
static void Test_GSAMRDVR_GetExtendedParamValues(GSA_RESULT_EXT_FIELD_PARAMETER_BAG extended_param_handle)
{
    GSA_BASIC_STATUS gsa_status = GSA_STATUS_NOT_OK;
    uint32_t    num_param_types = 0;
    GSA_PARAM_TYPE_AND_SOURCE *list_param_types = NULL;
    uint32_t    num_param_types_filled = 0;
    uint16_t    param_count = 0;
    GSA_PARAMETER_BAG_PARAMETER param_bag;
    uint8_t     buffer[20] = {0}; 
    SYSTEM_STATUS sys_status;
    uint32_t    actual_length = 0;

    

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMRDVR_GetExtendedParamValues", 
        "Entry. extended_param_handle = [%u]",
        extended_param_handle));

    do
    {
        /* get the number of param types available */
        gsa_status = GSA_PARAMMGR_GetCriteriaCount(extended_param_handle,
                                                    GSA_SEARCH_SOURCE_DVR,
                                                    &num_param_types);

        if(gsa_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_GetExtendedParamValues", 
                "gsa_status for GSA_PARAMMGR_GetCriteriaCount is not OK = [%d]",
                gsa_status));
            break;
        }
        if(num_param_types == 0)
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_GetExtendedParamValues", 
                "no param types available.  num_param_types = [%u]",
                num_param_types));
            break;

        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_GetExtendedParamValues", 
            " num_param_types = [%d]",
            num_param_types));

        
        /* Allocate memory for the number of param types available */
        list_param_types = (GSA_PARAM_TYPE_AND_SOURCE *)APIMalloc(num_param_types * sizeof(GSA_PARAM_TYPE_AND_SOURCE));
        if(list_param_types == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_GetExtendedParamValues", 
                "<<<<< APIMalloc for list_param_types is NULL, FAILED >>>>>"));
            break;  
        }
        memset(list_param_types, 0x00, (num_param_types * sizeof(GSA_PARAM_TYPE_AND_SOURCE)));

        /* num_param_types_filled is used as both input and ouput param */
        num_param_types_filled = num_param_types;

        /* Get the list of param types */
        gsa_status = GSA_PARAMMGR_GetCriteriaTypesSourcesSet(extended_param_handle,
                                                            GSA_SEARCH_SOURCE_DVR,
                                                            list_param_types,
                                                            &num_param_types_filled);

        if(gsa_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	            "Test_GSAMRDVR_GetExtendedParamValues", 
	            "gsa_status for GSA_PARAMMGR_GetCriteriaTypesSourcesSet is not OK = [%d]",
	            gsa_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_GetExtendedParamValues", 
            "GSA_PARAMMGR_ParameterBagGetParameter called. num_param_types_filled = [%u]",
            num_param_types_filled));

        for(param_count = 0; param_count < num_param_types_filled; param_count++)
        {
            param_bag.sources = list_param_types[param_count].source_mask;
            param_bag.operator = list_param_types[param_count].operator;
            param_bag.validity = GSA_PARAMETER_VALIDITY_UNDEF;
            
            switch(list_param_types[param_count].type)
            {
                case GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER:
                {   
                    param_bag.type = GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER;
                    
                    gsa_status = GSA_PARAMMGR_ParameterBagGetParameter(extended_param_handle,
                                                                        &param_bag,
                                                                        1U);
                    if(gsa_status != OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "gsa_status for channel number param type is not OK = [%d]",
                            gsa_status));
                    }
                    else if(param_bag.validity == GSA_PARAMETER_VALID)                                      
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "extended param value: channel number = [%u]",
                            param_bag.data.int_value));     
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "param bag is not valid for channel number. param_bag.validity = [%d]]",
                            param_bag.validity));

                    }   
                }   
                break;

                case GSA_PARAM_TYPE_CHANNEL_NAME:
                {
                    param_bag.type = GSA_PARAM_TYPE_CHANNEL_NAME;
                    gsa_status = GSA_PARAMMGR_ParameterBagGetParameter(extended_param_handle,
                                                                        &param_bag,
                                                                        1U);
                    if(gsa_status != OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "gsa_status for channel name param type is not OK = [%d]",
                            gsa_status));
                    }
                    else if(param_bag.validity == GSA_PARAMETER_VALID)                                      
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "extended param value: channel name. system string type = [%d]. system string = [%u] ",
                            param_bag.data.string_data.string_type,
                            param_bag.data.string_data.string.system_string));  

                        /* channel name */
                        if(param_bag.data.string_data.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
                        {
                            /* get bytes */
                            memset(buffer, 0x00, 20);
                            sys_status = SYSTEMSTRING_GetBytes( 
                                        param_bag.data.string_data.string.system_string, 
                                        SYSTEMSTRING_ENCODING_UNCHANGED, 
                                        sizeof(buffer), 
                                        &actual_length, 
                                        buffer);
                            if(sys_status != SYSTEMSTRING_STATUS_OK)
                            {
                                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                    "Test_GSAMRDVR_GetExtendedParamValues from DVR", 
                                    "<<<<< SYSTEMSTRING_GetBytes for channel name >>>>>, sys_status:[0x%x]",
                                    sys_status));
                            }
                            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                "Test_GSAMRDVR_GetExtendedParamValues from DVR", 
                                "SYSTEMSTRING_GetBytes for O/P str for channel name, sys_status:[0x%x], actual_length:[%d], channel name:[%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c]",
                                sys_status,
                                actual_length,
                                buffer[0], buffer[1], buffer[2], buffer[3], buffer[4],
                                buffer[5], buffer[6], buffer[7], buffer[8], buffer[9],
                                buffer[10], buffer[11], buffer[12], buffer[13], buffer[14],
                                buffer[15], buffer[16], buffer[17], buffer[18], buffer[19]));       
                        }
                        else
                        {
                            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                "Test_GSAMRDVR_GetExtendedParamValues", 
                                "from channel name extended parambag value - string type other then SYSTEM_STRING string_type:[%d]",
                                param_bag.data.string_data.string_type));
                        }
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "param bag is not valid for channel name . param_bag.validity = [%d]]",
                            param_bag.validity));
                    }
                }   
                break;

                case GSA_PARAM_TYPE_SERVICE_TYPE:
                {
                    param_bag.type = GSA_PARAM_TYPE_SERVICE_TYPE;
                    gsa_status = GSA_PARAMMGR_ParameterBagGetParameter(extended_param_handle,
                                                                        &param_bag,
                                                                        1U);
                    if(gsa_status != OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "gsa_status for service type param is not OK = [%d]",
                            gsa_status));
                    }
                    else if(param_bag.validity == GSA_PARAMETER_VALID)                                      
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "extended param value: service type = [%u]",
                            param_bag.data.int_value));     
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "param bag is not valid for service type. param_bag.validity = [%d]]",
                            param_bag.validity));
                    }
                }   
                break;  

                case GSA_PARAM_TYPE_DVR_BOOKING_MODE:
                {
                    param_bag.type = GSA_PARAM_TYPE_DVR_BOOKING_MODE;
                    gsa_status = GSA_PARAMMGR_ParameterBagGetParameter(extended_param_handle,
                                                                        &param_bag,
                                                                        1U);
                    if(gsa_status != OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "gsa_status for booking mode param is not OK = [%d]",
                            gsa_status));
                    }
                    else if(param_bag.validity == GSA_PARAMETER_VALID)                                      
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "extended param value: booking mode = [%u]",
                            param_bag.data.int_value));     
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "param bag is not valid for booking mode. param_bag.validity = [%d]]",
                            param_bag.validity));
                    }
                }   
                break;

                case GSA_PARAM_TYPE_DVR_BOOKING_TYPE:
                {
                    param_bag.type = GSA_PARAM_TYPE_DVR_BOOKING_TYPE;
                    gsa_status = GSA_PARAMMGR_ParameterBagGetParameter(extended_param_handle,
                                                                        &param_bag,
                                                                        1U);
                    if(gsa_status != OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "gsa_status for booking type param is not OK = [%d]",
                            gsa_status));
                    }
                    else if(param_bag.validity == GSA_PARAMETER_VALID)                                      
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "extended param value: booking type = [%u]",
                            param_bag.data.int_value));     
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "param bag is not valid for booking type. param_bag.validity = [%d]]",
                            param_bag.validity));
                    }   
                }   
                break;

                case GSA_PARAM_TYPE_DVR_KEEP_FLAG:
                {
                    param_bag.type = GSA_PARAM_TYPE_DVR_KEEP_FLAG;
                    gsa_status = GSA_PARAMMGR_ParameterBagGetParameter(extended_param_handle,
                                                                        &param_bag,
                                                                        1U);
                    if(gsa_status != OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "gsa_status for keep flag param is not OK = [%d]",
                            gsa_status));
                    }
                    else if(param_bag.validity == GSA_PARAMETER_VALID)                                      
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "extended param value: keep flag = [%u]",
                            param_bag.data.int_value));     
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "param bag is not valid for keep flag. param_bag.validity = [%d]]",
                            param_bag.validity));
                    }
                }   
                break;

                case GSA_PARAM_TYPE_DVR_REMINDER_STATUS:
                {
                    param_bag.type = GSA_PARAM_TYPE_DVR_REMINDER_STATUS;
                    gsa_status = GSA_PARAMMGR_ParameterBagGetParameter(extended_param_handle,
                                                                        &param_bag,
                                                                        1U);
                    if(gsa_status != OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "gsa_status for reminder status param is not OK = [%d]",
                            gsa_status));
                    }
                    else if(param_bag.validity == GSA_PARAMETER_VALID)                                      
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "extended param value: reminder status = [%u]",
                            param_bag.data.int_value));     
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "param bag is not valid for reminder status. param_bag.validity = [%d]]",
                            param_bag.validity));
                    }   
                }   
                break;

                case GSA_PARAM_TYPE_DVR_BOOKING_SOURCE:
                {
                    param_bag.type = GSA_PARAM_TYPE_DVR_BOOKING_SOURCE;
                    gsa_status = GSA_PARAMMGR_ParameterBagGetParameter(extended_param_handle,
                                                                        &param_bag,
                                                                        1U);
                    if(gsa_status != OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "gsa_status for booking source param is not OK = [%d]",
                            gsa_status));
                    }
                    else if(param_bag.validity == GSA_PARAMETER_VALID)                                      
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "extended param value: booking source = [%u]",
                            param_bag.data.int_value));     
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "param bag is not valid for booking source. param_bag.validity = [%d]]",
                            param_bag.validity));
                    }   
                }   
                break;

                case GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG:
                {
                    param_bag.type = GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG;
                    gsa_status = GSA_PARAMMGR_ParameterBagGetParameter(extended_param_handle,
                                                                        &param_bag,
                                                                        1U);
                    if(gsa_status != OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "gsa_status for content viewed flag param is not OK = [%d]",
                            gsa_status));
                    }
                    else if(param_bag.validity == GSA_PARAMETER_VALID)                                      
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "extended param value: content viewed flag = [%u]",
                            param_bag.data.int_value));     
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "param bag is not valid for content viewed flag. param_bag.validity = [%d]]",
                            param_bag.validity));
                    }
                }   
                break;

                case GSA_PARAM_TYPE_PDL_DOWNLOAD_STATUS:
                {
                    param_bag.type = GSA_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
                    gsa_status = GSA_PARAMMGR_ParameterBagGetParameter(extended_param_handle,
                                                                        &param_bag,
                                                                        1U);
                    if(gsa_status != OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "gsa_status for PDL download status param is not OK = [%d]",
                            gsa_status));
                    }
                    else if(param_bag.validity == GSA_PARAMETER_VALID)                                      
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "extended param value: PDL download status = [%u]",
                            param_bag.data.int_value));     
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "param bag is not valid for PDL download status. param_bag.validity = [%d]]",
                            param_bag.validity));
                    }   
                }   
                break;
                
                case GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE:
                {
                    param_bag.type = GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE;
                    gsa_status = GSA_PARAMMGR_ParameterBagGetParameter(extended_param_handle,
                                                                        &param_bag,
                                                                        1U);
                    if(gsa_status != OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "gsa_status for classification type param is not OK = [%d]",
                            gsa_status));
                    }
                    else if(param_bag.validity == GSA_PARAMETER_VALID)                                      
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "extended param value: classification type = [%u]",
                            param_bag.data.int_value));     
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "param bag is not valid for classification type. param_bag.validity = [%d]]",
                            param_bag.validity));
                    }   
                }   
                break;

                case GSA_PARAM_TYPE_DISK_ESTIMATED_SIZE:
                {
                    param_bag.type = GSA_PARAM_TYPE_DISK_ESTIMATED_SIZE;
                    gsa_status = GSA_PARAMMGR_ParameterBagGetParameter(extended_param_handle,
                                                                        &param_bag,
                                                                        1U);
                    if(gsa_status != OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "gsa_status for disk estimated size is not OK = [%d]",
                            gsa_status));
                    }
                    else if(param_bag.validity == GSA_PARAMETER_VALID)                                      
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "extended param value: disk estimated size  = [%u]",
                            param_bag.data.int_value));     
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_GSAMRDVR_GetExtendedParamValues", 
                            "param bag is not valid for disk estimated size . param_bag.validity = [%d]]",
                            param_bag.validity));
                    }   
                }   
                break;
                
                default:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_GSAMRDVR_GetExtendedParamValues", 
                        "param type not added yet. param type = [%d]",
                        list_param_types[param_count].type));
                }
                break;          
            }   

            param_bag.type = GSA_PARAM_TYPE_UNDEF;
            param_bag.sources = GSA_SEARCH_SOURCE_INVALID;
            param_bag.operator = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag.validity = GSA_PARAMETER_VALIDITY_UNDEF;
        }       
    }while(0);
    /* free allocated memory */
    if(list_param_types != NULL)
    {
        APIFree(list_param_types);
        list_param_types = NULL;
    }
}

/******************************************************************************
 * Function Name : Test_GSAMRDVR_SetSearchParams
 *
 * Description   : configure the search  paramters to perfrom 
 *                 search operation with indx.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 * 
 * Return        :  STATUS, OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMRDVR_SetSearchParams(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                GSA_SERVER_INFO_LIST *device_info,
                                GSA_DVR_BOOKING_INFO_LIST *booking_list,
                                GSA_CONTENT_CLASSIFICATION_TYPE_LIST *classification_list,
                                SYSTEMSTRING_Handle udn_handle_1,
                                SYSTEMSTRING_Handle udn_handle_2,
                                SYSTEMSTRING_Handle obj_handle)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SetSearchParams", 
        "[indx][TC_id]::[%u][%u], sys_str_handle:[0x%x],--Entry",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        sys_str_handle));

    switch(g_test_gsamrdvr_search_ip_params[indx].testcase_id)
    {
        case GSAMRDVR_TESTCASE_001:
        case GSAMRDVR_TESTCASE_002: 
        case GSAMRDVR_TESTCASE_003:
        case GSAMRDVR_TESTCASE_004:
        case GSAMRDVR_TESTCASE_005:
        case GSAMRDVR_TESTCASE_006:
        case GSAMRDVR_TESTCASE_007:
        case GSAMRDVR_TESTCASE_008:
        case GSAMRDVR_TESTCASE_009:
        case GSAMRDVR_TESTCASE_014:
        case GSAMRDVR_TESTCASE_015:
        case GSAMRDVR_TESTCASE_016:
        case GSAMRDVR_TESTCASE_017:
        case GSAMRDVR_TESTCASE_018: 
        case GSAMRDVR_TESTCASE_020:
        case GSAMRDVR_TESTCASE_021:
        case GSAMRDVR_TESTCASE_022:
        case GSAMRDVR_TESTCASE_023:
        case GSAMRDVR_TESTCASE_024:
        case GSAMRDVR_TESTCASE_025:
        case GSAMRDVR_TESTCASE_026:
        case GSAMRDVR_TESTCASE_027:
        case GSAMRDVR_TESTCASE_028:
        case GSAMRDVR_TESTCASE_029:
        case GSAMRDVR_TESTCASE_030:
        case GSAMRDVR_TESTCASE_031:
        case GSAMRDVR_TESTCASE_032:
        case GSAMRDVR_TESTCASE_033:
        case GSAMRDVR_TESTCASE_034:
        case GSAMRDVR_TESTCASE_035:
        case GSAMRDVR_TESTCASE_036:
        case GSAMRDVR_TESTCASE_037:
        case GSAMRDVR_TESTCASE_038:
        case GSAMRDVR_TESTCASE_039:
        case GSAMRDVR_TESTCASE_040:
        case GSAMRDVR_TESTCASE_041:
        case GSAMRDVR_TESTCASE_042:
        case GSAMRDVR_TESTCASE_043:
        case GSAMRDVR_TESTCASE_044:
        case GSAMRDVR_TESTCASE_045:
        case GSAMRDVR_TESTCASE_046:
        case GSAMRDVR_TESTCASE_047:
        case GSAMRDVR_TESTCASE_048: 
        case GSAMRDVR_TESTCASE_049:
        case GSAMRDVR_TESTCASE_050:
        case GSAMRDVR_TESTCASE_051:
        case GSAMRDVR_TESTCASE_052:
        case GSAMRDVR_TESTCASE_053:
        case GSAMRDVR_TESTCASE_054:
        case GSAMRDVR_TESTCASE_055:
        case GSAMRDVR_TESTCASE_056:
        case GSAMRDVR_TESTCASE_057:
        case GSAMRDVR_TESTCASE_058: 
        case GSAMRDVR_TESTCASE_059:
        case GSAMRDVR_TESTCASE_060:
        case GSAMRDVR_TESTCASE_061:
        case GSAMRDVR_TESTCASE_062:
        case GSAMRDVR_TESTCASE_063:
        case GSAMRDVR_TESTCASE_064:
        case GSAMRDVR_TESTCASE_065:
        case GSAMRDVR_TESTCASE_066:
        case GSAMRDVR_TESTCASE_067:
        case GSAMRDVR_TESTCASE_068: 
        case GSAMRDVR_TESTCASE_069:
        case GSAMRDVR_TESTCASE_070:
        case GSAMRDVR_TESTCASE_071:
        case GSAMRDVR_TESTCASE_072:
        case GSAMRDVR_TESTCASE_073:
        case GSAMRDVR_TESTCASE_074:
        case GSAMRDVR_TESTCASE_075:
        case GSAMRDVR_TESTCASE_076:
        case GSAMRDVR_TESTCASE_077:
        case GSAMRDVR_TESTCASE_078: 
        case GSAMRDVR_TESTCASE_079:
        case GSAMRDVR_TESTCASE_080:
        case GSAMRDVR_TESTCASE_081:
        case GSAMRDVR_TESTCASE_082:
        case GSAMRDVR_TESTCASE_083:
        case GSAMRDVR_TESTCASE_084:
        case GSAMRDVR_TESTCASE_085: 
        case GSAMRDVR_TESTCASE_086:
        case GSAMRDVR_TESTCASE_087:
        case GSAMRDVR_TESTCASE_088:
        {
            status = Test_GSAMRDVR_SetSearchParamsForDiffFilters(indx, 
                                                            sys_str_handle,
                                                            search_cfg,
                                                            param_bag,
                                                            device_info,
                                                            booking_list,
                                                            classification_list,
                                                            udn_handle_1,
                                                            udn_handle_2,
                                                            obj_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_GSAMRDVR_SetSearchParams", 
                    "Test_GSAMRDVR_SetSearchParamsForDiffFilters Failed. status:[%u]",
                    status));
            }
            
        }
        break;

        case GSAMRDVR_TESTCASE_010: 
        case GSAMRDVR_TESTCASE_011:
        case GSAMRDVR_TESTCASE_012:
        case GSAMRDVR_TESTCASE_013: 
        {       
            status = Test_GSAMRDVR_SetSearchParamsForSeriesGrpID(indx, 
                                                            sys_str_handle,
                                                            search_cfg,
                                                            param_bag,
                                                            device_info,
                                                            booking_list,
                                                            udn_handle_1,
                                                            udn_handle_2,
                                                            obj_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_GSAMRDVR_SetSearchParams", 
                    "Test_GSAMRDVR_SetSearchParamsForGrpContFilters Failed. status:[%u]",
                    status));
            }       
        }
        break;

        case GSAMRDVR_TESTCASE_019:
        {       
            status = Test_GSAMRDVR_SetSearchParamsForXpushGrpID(indx, 
                                                            sys_str_handle,
                                                            search_cfg,
                                                            param_bag,
                                                            device_info,
                                                            booking_list,
                                                            udn_handle_1,
                                                            udn_handle_2,
                                                            obj_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_GSAMRDVR_SetSearchParams", 
                    "Test_GSAMRDVR_SetSearchParamsForGrpContFilters Failed. status:[%u]",
                    status));
            }       
        }
        break;  

        case GSAMRDVR_TESTCASE_089:
        {       
            status = Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres5(indx, 
                                                            sys_str_handle,
                                                            search_cfg,
                                                            param_bag,
                                                            device_info,
                                                            booking_list,
                                                            udn_handle_1,
                                                            udn_handle_2,
                                                            obj_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_GSAMRDVR_SetSearchParams", 
                    "Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres5 Failed. status:[%u]",
                    status));
            }       
        }
        break;

        case GSAMRDVR_TESTCASE_090:
        {       
            status = Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres10(indx, 
                                                            sys_str_handle,
                                                            search_cfg,
                                                            param_bag,
                                                            device_info,
                                                            booking_list,
                                                            udn_handle_1,
                                                            udn_handle_2,
                                                            obj_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_GSAMRDVR_SetSearchParams", 
                    "Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres10 Failed. status:[%u]",
                    status));
            }       
        }
        break;
            
        case GSAMRDVR_TESTCASE_091:
        {       
            status = Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres15(indx, 
                                                            sys_str_handle,
                                                            search_cfg,
                                                            param_bag,
                                                            device_info,
                                                            booking_list,
                                                            udn_handle_1,
                                                            udn_handle_2,
                                                            obj_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_GSAMRDVR_SetSearchParams", 
                    "Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres15 Failed. status:[%u]",
                    status));
            }       
        }
        break;

        /* For different page wise retrievals */
        case GSAMRDVR_TESTCASE_092:
        case GSAMRDVR_TESTCASE_093:
        case GSAMRDVR_TESTCASE_094:
        {
            status = Test_GSAMRDVR_SetSearchParamsForDiffFilters(indx, 
                                                            sys_str_handle,
                                                            search_cfg,
                                                            param_bag,
                                                            device_info,
                                                            booking_list,
                                                            classification_list,
                                                            udn_handle_1,
                                                            udn_handle_2,
                                                            obj_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_GSAMRDVR_SetSearchParams", 
                    "Test_GSAMRDVR_SetSearchParamsForDiffFilters Failed. status:[%u]",
                    status));
            }
            
        }
        break;

        /* For different page wise retrievals */
        case GSAMRDVR_TESTCASE_095:
        case GSAMRDVR_TESTCASE_096:
        case GSAMRDVR_TESTCASE_097: 
        {
            status = Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres5(indx, 
                                                            sys_str_handle,
                                                            search_cfg,
                                                            param_bag,
                                                            device_info,
                                                            booking_list,
                                                            udn_handle_1,
                                                            udn_handle_2,
                                                            obj_handle);

            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_GSAMRDVR_SetSearchParams", 
                    "Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres5 Failed. status:[%u]",
                    status));
            }
            
        }
        break;

        case GSAMRDVR_TESTCASE_098:
        {
            status = Test_GSAMRDVR_SetSearchParamsForDiffFilters(indx, 
                                                            sys_str_handle,
                                                            search_cfg,
                                                            param_bag,
                                                            device_info,
                                                            booking_list,
                                                            classification_list,
                                                            udn_handle_1,
                                                            udn_handle_2,
                                                            obj_handle);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_GSAMRDVR_SetSearchParams", 
                    "Test_GSAMRDVR_SetSearchParamsForDiffFilters Failed. status:[%u]",
                    status));
            }
            
        }   

        
        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_GSAMRDVR_SetSearchParams", 
                    "Testcase ID not found. status:[%u]",
                    status));
        }
        break;
    }   
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SetSearchParams", 
        "[indx][TC_id][status]::[%u][%u][%u]--Exit",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSAMRDVR_SetSearchParamsForDiffFilters
 *
 * Description   : GSA MRDVR search param configuration for basic search to list 
 *                 all shared recorded contents from the planner.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMRDVR_SetSearchParamsForDiffFilters(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                GSA_SERVER_INFO_LIST *device_info,
                                GSA_DVR_BOOKING_INFO_LIST *booking_list,
                                GSA_CONTENT_CLASSIFICATION_TYPE_LIST *classification_list,
                                SYSTEMSTRING_Handle udn_handle_1,
                                SYSTEMSTRING_Handle udn_handle_2,
                                SYSTEMSTRING_Handle obj_handle)
{
    STATUS status = OK;
    uint8_t booking_info_ct = 0;
    uint8_t param_ct = 1; /* 2 params(param_ct 0 and 1) are mandatory, rest are incremented */ 

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SetSearchParamsForDiffFilters", 
        "[indx][TC_id]::[%d][%d]--Entry",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL) && (booking_list != NULL) && (device_info != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->source_list.num_sources             = 1;
        search_cfg->max_results_req                     = 25;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSAMRDVR_TIME_OUT_LIMIT;
        search_cfg->search_lang                         = GSA_SEARCH_ISO639_ENGLISH;      
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        if((strcmp((uint8_t *)g_test_gsamrdvr_search_ip_params[indx].search_str,(uint8_t *)"dummy" ) == 0))
        {
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
        }
        else
        {
            search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        }
        search_cfg->is_collapse_disabled                = true;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        search_cfg->search_type                           = GSA_SEARCH_TYPE_NORMAL_SEARCH; 

        /* Mandatory param GSA_PARAM_TYPE_SEARCH_CONFIGURATION */
        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = GSA_SEARCH_SOURCE_DVR;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        /* Mandatory param GSA_PARAM_TYPE_SERVER_URI_LIST */
        param_bag[1].type           = GSA_PARAM_TYPE_SERVER_URI_LIST;
        param_bag[1].sources        = GSA_SEARCH_SOURCE_DVR;
        param_bag[1].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity       = GSA_PARAMETER_VALID;
        
        device_info->num_of_servers = g_test_gsamrdvr_search_ip_params[indx].num_of_servers;
                
        /* device info of first STB server */ 
        if(udn_handle_1 != SYSTEMSTRING_NULL_HANDLE)
        {
            device_info->server_info_list[0].search_source = GSA_SEARCH_SOURCE_DVR;
            /* udn configuration */
            device_info->server_info_list[0].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[0].server_udnurl.string.system_string = udn_handle_1; 
            /* object id configuration */
            device_info->server_info_list[0].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[0].object_id.string.system_string = obj_handle;
        }

        /* device info of second STB server */
        /*if((g_test_gsamrdvr_search_ip_params[indx].num_of_servers == 2) && 
            (udn_handle_2 != SYSTEMSTRING_NULL_HANDLE))*/
        if(udn_handle_2 != SYSTEMSTRING_NULL_HANDLE)
        {
            device_info->server_info_list[1].search_source = GSA_SEARCH_SOURCE_DVR;
            /* udn configuration */
            device_info->server_info_list[1].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING; 
            device_info->server_info_list[1].server_udnurl.string.system_string = udn_handle_2; 
            /* object id configuration */
            device_info->server_info_list[1].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[1].object_id.string.system_string = obj_handle; 
        }
        
        param_bag[1].data.aggr_data.pData       = device_info;
        param_bag[1].data.aggr_data.data_len    = sizeof(GSA_SERVER_INFO_LIST);

        if((g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values) > 0)
        {
            param_ct++;
            /* booking info list param */
            param_bag[param_ct].type           = GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST;
            param_bag[param_ct].sources        = GSA_SEARCH_SOURCE_DVR;
            param_bag[param_ct].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[param_ct].validity       = GSA_PARAMETER_VALID;
        
            /* copy booking info */
            booking_list->nb_values = g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values;

            for(booking_info_ct = 0; 
                booking_info_ct < (booking_list->nb_values); 
                booking_info_ct++)
            {
                booking_list->booking_info_list[booking_info_ct].booking_type = 
                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].booking_type;
                booking_list->booking_info_list[booking_info_ct].booking_mode = 
                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].booking_mode;
                booking_list->booking_info_list[booking_info_ct].booking_source = 
                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].booking_source;
                booking_list->booking_info_list[booking_info_ct].content_status = 
                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].content_status;
                
                if((booking_list->booking_info_list[booking_info_ct].booking_type == GSA_DVR_BOOKING_TYPE_RECORDING) &&
                    (g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.record_status != GSA_DVR_RECORD_STATUS_UNDEF))
                    
                {
                    booking_list->booking_info_list[booking_info_ct].status.record_status = 
                        g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.record_status;
                }
                if((booking_list->booking_info_list[booking_info_ct].booking_type == GSA_DVR_BOOKING_TYPE_REMINDER) &&
                    (g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.reminder_status != GSA_DVR_REMINDER_STATUS_UNDEF))
                {
                    booking_list->booking_info_list[booking_info_ct].status.reminder_status = 
                        g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.reminder_status;
                }
                if((booking_list->booking_info_list[booking_info_ct].booking_type == GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD)&&
                (g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.download_status != GSA_PDL_DOWNLOAD_STATUS_UNDEF))    
                {
                    booking_list->booking_info_list[booking_info_ct].status.download_status = 
                        g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.download_status;
                }                       
            }
            param_bag[param_ct].data.aggr_data.pData      = booking_list;
            param_bag[param_ct].data.aggr_data.data_len   = ((booking_list->nb_values * sizeof(GSA_DVR_BOOKING_INFO)) + 
                                                        (sizeof(booking_list->nb_values))); 
        }   

        if((g_test_gsamrdvr_search_ip_params[indx].viewed_flag_status) != TEST_GSAMRDVR_UNDEFINED_VALUE)
        {
            param_ct++;

            /* viewed flag status param */
            param_bag[param_ct].type           = GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG;
            param_bag[param_ct].sources        = GSA_SEARCH_SOURCE_DVR;
            param_bag[param_ct].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[param_ct].validity       = GSA_PARAMETER_VALID;
            param_bag[param_ct].data.int_value = g_test_gsamrdvr_search_ip_params[indx].viewed_flag_status;
        }

        if((g_test_gsamrdvr_search_ip_params[indx].keep_flag_status) != TEST_GSAMRDVR_UNDEFINED_VALUE)
        {
            param_ct++;

            /* keep flag status param */
            param_bag[param_ct].type           = GSA_PARAM_TYPE_DVR_KEEP_FLAG;
            param_bag[param_ct].sources        = GSA_SEARCH_SOURCE_DVR;
            param_bag[param_ct].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[param_ct].validity       = GSA_PARAMETER_VALID;
            param_bag[param_ct].data.int_value = g_test_gsamrdvr_search_ip_params[indx].keep_flag_status;
        }

        if((g_test_gsamrdvr_search_ip_params[indx].cont_cl_type) != GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF)
        {   
            if(classification_list != NULL)
            {
                param_ct++;

                classification_list->nb_values = 1;
                classification_list->content_classfication_list[0] = g_test_gsamrdvr_search_ip_params[indx].cont_cl_type;

                /* content classification param type */
                param_bag[param_ct].type           = GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST;
                param_bag[param_ct].sources        = GSA_SEARCH_SOURCE_DVR;
                param_bag[param_ct].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
                param_bag[param_ct].validity       = GSA_PARAMETER_VALID;
                param_bag[param_ct].data.aggr_data.pData = classification_list;
				
                param_bag[param_ct].data.aggr_data.data_len = sizeof(GSA_CONTENT_CLASSIFICATION_TYPE_LIST); 
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "Test_GSAMRDVR_SetSearchParamsForDiffFilters", 
                    "<<<<< classification_list is NULL >>>>>"));

                status = NOT_OK;
            }
        }   
    }   
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSAMRDVR_SetSearchParamsForDiffFilters", 
            "<<<<< invalid params for search_cfg, param_bag & booking_list >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SetSearchParamsForDiffFilters", 
        "[indx][TC_id][status]::[%d][%d][%d]--Exit",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}



/******************************************************************************
 * Function Name : Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres5
 *
 * Description   : GSA MRDVR search param configuration for basic search to list 
 *                 all shared recorded contents from the planner.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres5(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                GSA_SERVER_INFO_LIST *device_info,
                                GSA_DVR_BOOKING_INFO_LIST *booking_list,
                                SYSTEMSTRING_Handle udn_handle_1,
                                SYSTEMSTRING_Handle udn_handle_2,
                                SYSTEMSTRING_Handle obj_handle)
{
    STATUS status = OK;
    uint8_t booking_info_ct = 0;
    uint8_t param_ct = 1;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres5", 
        "[indx][TC_id]::[%d][%d]--Entry",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL) && (booking_list != NULL) && (device_info != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->source_list.num_sources             = 1;
        search_cfg->max_results_req                     = 20;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSAMRDVR_TIME_OUT_LIMIT;
        search_cfg->search_lang                         = GSA_SEARCH_ISO639_ENGLISH;  
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        if((strcmp((uint8_t *)g_test_gsamrdvr_search_ip_params[indx].search_str,(uint8_t *)"dummy" ) == 0))
        {
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
        }
        else
        {
            search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        }
        search_cfg->is_collapse_disabled                = true;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        search_cfg->search_type                           = GSA_SEARCH_TYPE_NORMAL_SEARCH;

        /* Mandatory param GSA_PARAM_TYPE_SEARCH_CONFIGURATION */
        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = GSA_SEARCH_SOURCE_DVR;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        /* Mandatory param GSA_PARAM_TYPE_SERVER_URI_LIST */
        param_bag[1].type           = GSA_PARAM_TYPE_SERVER_URI_LIST;
        param_bag[1].sources        = GSA_SEARCH_SOURCE_DVR;
        param_bag[1].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity       = GSA_PARAMETER_VALID;
        
        device_info->num_of_servers = g_test_gsamrdvr_search_ip_params[indx].num_of_servers;;
                
        /* device info of first STB server */ 
        if(udn_handle_1 != SYSTEMSTRING_NULL_HANDLE)
        {
            device_info->server_info_list[0].search_source = GSA_SEARCH_SOURCE_DVR;
            /* udn configuration */
            device_info->server_info_list[0].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[0].server_udnurl.string.system_string = udn_handle_1; 
            /* object id configuration */
            device_info->server_info_list[0].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[0].object_id.string.system_string = obj_handle;
        }

        /* device info of second STB server */
        /*if((g_test_gsamrdvr_search_ip_params[indx].num_of_servers == 2) && 
            (udn_handle_2 != SYSTEMSTRING_NULL_HANDLE))*/
        if(udn_handle_2 != SYSTEMSTRING_NULL_HANDLE)
        {
            device_info->server_info_list[1].search_source = GSA_SEARCH_SOURCE_DVR;
            /* udn configuration */
            device_info->server_info_list[1].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING; 
            device_info->server_info_list[1].server_udnurl.string.system_string = udn_handle_2; 
            /* object id configuration */
            device_info->server_info_list[1].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[1].object_id.string.system_string = obj_handle; 
        }
        
        param_bag[1].data.aggr_data.pData       = device_info;
        param_bag[1].data.aggr_data.data_len    = sizeof(GSA_SERVER_INFO_LIST);

        if((g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values) > 0)
        {
            param_ct++;
            /* booking info list param */
            param_bag[param_ct].type           = GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST;
            param_bag[param_ct].sources        = GSA_SEARCH_SOURCE_DVR;
            param_bag[param_ct].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[param_ct].validity       = GSA_PARAMETER_VALID;
        
            /* copy booking info */
            booking_list->nb_values = g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values;

            for(booking_info_ct = 0; 
                booking_info_ct < (booking_list->nb_values); 
                booking_info_ct++)
            {
                booking_list->booking_info_list[booking_info_ct].booking_type = 
                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].booking_type;
                booking_list->booking_info_list[booking_info_ct].booking_mode = 
                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].booking_mode;
                booking_list->booking_info_list[booking_info_ct].booking_source = 
                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].booking_source;
                booking_list->booking_info_list[booking_info_ct].content_status = 
                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].content_status;
                
                if((booking_list->booking_info_list[booking_info_ct].booking_type == GSA_DVR_BOOKING_TYPE_RECORDING) &&
                    (g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.record_status != GSA_DVR_RECORD_STATUS_UNDEF))
                    
                {
                    booking_list->booking_info_list[booking_info_ct].status.record_status = 
                        g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.record_status;
                }
                if((booking_list->booking_info_list[booking_info_ct].booking_type == GSA_DVR_BOOKING_TYPE_REMINDER) &&
                    (g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.reminder_status != GSA_DVR_REMINDER_STATUS_UNDEF))
                {
                    booking_list->booking_info_list[booking_info_ct].status.reminder_status = 
                        g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.reminder_status;
                }
                if((booking_list->booking_info_list[booking_info_ct].booking_type == GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD)&&
                (g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.download_status != GSA_PDL_DOWNLOAD_STATUS_UNDEF))    
                {
                    booking_list->booking_info_list[booking_info_ct].status.download_status = 
                        g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.download_status;             
                }                       
            }
            param_bag[param_ct].data.aggr_data.pData      = booking_list;
            param_bag[param_ct].data.aggr_data.data_len   = ((booking_list->nb_values * sizeof(GSA_DVR_BOOKING_INFO)) + 
                                                        (sizeof(booking_list->nb_values)));         
        }       
    }   
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres5", 
            "<<<<< invalid params for search_cfg, param_bag & booking_list >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres5", 
        "[indx][TC_id][status]::[%d][%d][%d]--Exit",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres10
 *
 * Description   : GSA MRDVR search param configuration for basic search to list 
 *                 all shared recorded contents from the planner.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres10(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                GSA_SERVER_INFO_LIST *device_info,
                                GSA_DVR_BOOKING_INFO_LIST *booking_list,
                                SYSTEMSTRING_Handle udn_handle_1,
                                SYSTEMSTRING_Handle udn_handle_2,
                                SYSTEMSTRING_Handle obj_handle)
{
    STATUS status = OK;
    uint8_t booking_info_ct = 0;
    uint8_t param_ct = 1;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres10", 
        "[indx][TC_id]::[%d][%d]--Entry",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL) && (booking_list != NULL) && (device_info != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->source_list.num_sources             = 1;
        search_cfg->max_results_req                     = 20;
        search_cfg->partial_threshold                   = 10;
        search_cfg->time_out_limit                      = TEST_GSAMRDVR_TIME_OUT_LIMIT;
        search_cfg->search_lang                         = GSA_SEARCH_ISO639_ENGLISH;     
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        if((strcmp((uint8_t *)g_test_gsamrdvr_search_ip_params[indx].search_str,(uint8_t *)"dummy" ) == 0))
        {
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
        }
        else
        {
            search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        }
        search_cfg->is_collapse_disabled                = true;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        search_cfg->search_type                           = GSA_SEARCH_TYPE_NORMAL_SEARCH; 

        /* Mandatory param GSA_PARAM_TYPE_SEARCH_CONFIGURATION */
        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = GSA_SEARCH_SOURCE_DVR;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        /* Mandatory param GSA_PARAM_TYPE_SERVER_URI_LIST */
        param_bag[1].type           = GSA_PARAM_TYPE_SERVER_URI_LIST;
        param_bag[1].sources        = GSA_SEARCH_SOURCE_DVR;
        param_bag[1].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity       = GSA_PARAMETER_VALID;
        
        device_info->num_of_servers = g_test_gsamrdvr_search_ip_params[indx].num_of_servers;;
                
        /* device info of first STB server */ 
        if(udn_handle_1 != SYSTEMSTRING_NULL_HANDLE)
        {
            device_info->server_info_list[0].search_source = GSA_SEARCH_SOURCE_DVR;
            /* udn configuration */
            device_info->server_info_list[0].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[0].server_udnurl.string.system_string = udn_handle_1; 
            /* object id configuration */
            device_info->server_info_list[0].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[0].object_id.string.system_string = obj_handle;
        }

        /* device info of second STB server */
        /*if((g_test_gsamrdvr_search_ip_params[indx].num_of_servers == 2) && 
            (udn_handle_2 != SYSTEMSTRING_NULL_HANDLE))*/
        if(udn_handle_2 != SYSTEMSTRING_NULL_HANDLE)
        {
            device_info->server_info_list[1].search_source = GSA_SEARCH_SOURCE_DVR;
            /* udn configuration */
            device_info->server_info_list[1].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING; 
            device_info->server_info_list[1].server_udnurl.string.system_string = udn_handle_2; 
            /* object id configuration */
            device_info->server_info_list[1].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[1].object_id.string.system_string = obj_handle; 
        }
        
        param_bag[1].data.aggr_data.pData       = device_info;
        param_bag[1].data.aggr_data.data_len    = sizeof(GSA_SERVER_INFO_LIST);

        if((g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values) > 0)
        {
            param_ct++;
            /* booking info list param */
            param_bag[param_ct].type           = GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST;
            param_bag[param_ct].sources        = GSA_SEARCH_SOURCE_DVR;
            param_bag[param_ct].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[param_ct].validity       = GSA_PARAMETER_VALID;
        
            /* copy booking info */
            booking_list->nb_values = g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values;

            for(booking_info_ct = 0; 
                booking_info_ct < (booking_list->nb_values); 
                booking_info_ct++)
            {
                booking_list->booking_info_list[booking_info_ct].booking_type = 
                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].booking_type;
                booking_list->booking_info_list[booking_info_ct].booking_mode = 
                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].booking_mode;
                booking_list->booking_info_list[booking_info_ct].booking_source = 
                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].booking_source;
                booking_list->booking_info_list[booking_info_ct].content_status = 
                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].content_status;
                
                if((booking_list->booking_info_list[booking_info_ct].booking_type == GSA_DVR_BOOKING_TYPE_RECORDING) &&
                    (g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.record_status != GSA_DVR_RECORD_STATUS_UNDEF))
                    
                {
                    booking_list->booking_info_list[booking_info_ct].status.record_status = 
                        g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.record_status;
                }
                if((booking_list->booking_info_list[booking_info_ct].booking_type == GSA_DVR_BOOKING_TYPE_REMINDER) &&
                    (g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.reminder_status != GSA_DVR_REMINDER_STATUS_UNDEF))
                {
                    booking_list->booking_info_list[booking_info_ct].status.reminder_status = 
                        g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.reminder_status;
                }
                if((booking_list->booking_info_list[booking_info_ct].booking_type == GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD)&&
                (g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.download_status != GSA_PDL_DOWNLOAD_STATUS_UNDEF))    
                {
                    booking_list->booking_info_list[booking_info_ct].status.download_status = 
                        g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.download_status;
                }                       
            }
            param_bag[param_ct].data.aggr_data.pData      = booking_list;
            param_bag[param_ct].data.aggr_data.data_len   = ((booking_list->nb_values * sizeof(GSA_DVR_BOOKING_INFO)) + 
                                                        (sizeof(booking_list->nb_values)));           
        }       
    }   
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres10", 
            "<<<<< invalid params for search_cfg, param_bag & booking_list >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres10", 
        "[indx][TC_id][status]::[%d][%d][%d]--Exit",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres15
 *
 * Description   : GSA MRDVR search param configuration for basic search to list 
 *                 all shared recorded contents from the planner.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres15(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                GSA_SERVER_INFO_LIST *device_info,
                                GSA_DVR_BOOKING_INFO_LIST *booking_list,
                                SYSTEMSTRING_Handle udn_handle_1,
                                SYSTEMSTRING_Handle udn_handle_2,
                                SYSTEMSTRING_Handle obj_handle)
{
    STATUS status = OK;
    uint8_t booking_info_ct = 0;
    uint8_t param_ct = 1;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres15", 
        "[indx][TC_id]::[%d][%d]--Entry",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL) && (booking_list != NULL) && (device_info != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_DVR;
        search_cfg->source_list.num_sources             = 1;
        search_cfg->max_results_req                     = 20;
        search_cfg->partial_threshold                   = 15;
        search_cfg->time_out_limit                      = TEST_GSAMRDVR_TIME_OUT_LIMIT;
        search_cfg->search_lang                         = GSA_SEARCH_ISO639_ENGLISH;    
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        if((strcmp((uint8_t *)g_test_gsamrdvr_search_ip_params[indx].search_str,(uint8_t *)"dummy" ) == 0))
        {
            search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
        }
        else
        {
            search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
        }
        search_cfg->is_collapse_disabled                = true;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        search_cfg->search_type                           = GSA_SEARCH_TYPE_NORMAL_SEARCH;

        /* Mandatory param GSA_PARAM_TYPE_SEARCH_CONFIGURATION */
        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = GSA_SEARCH_SOURCE_DVR;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        /* Mandatory param GSA_PARAM_TYPE_SERVER_URI_LIST */
        param_bag[1].type           = GSA_PARAM_TYPE_SERVER_URI_LIST;
        param_bag[1].sources        = GSA_SEARCH_SOURCE_DVR;
        param_bag[1].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity       = GSA_PARAMETER_VALID;
        
        device_info->num_of_servers = g_test_gsamrdvr_search_ip_params[indx].num_of_servers;;
                
        /* device info of first STB server */ 
        if(udn_handle_1 != SYSTEMSTRING_NULL_HANDLE)
        {
            device_info->server_info_list[0].search_source = GSA_SEARCH_SOURCE_DVR;
            /* udn configuration */
            device_info->server_info_list[0].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[0].server_udnurl.string.system_string = udn_handle_1; 
            /* object id configuration */
            device_info->server_info_list[0].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[0].object_id.string.system_string = obj_handle;
        }

        /* device info of second STB server */
        /*if((g_test_gsamrdvr_search_ip_params[indx].num_of_servers == 2) && 
            (udn_handle_2 != SYSTEMSTRING_NULL_HANDLE))*/
        if(udn_handle_2 != SYSTEMSTRING_NULL_HANDLE)
        {
            device_info->server_info_list[1].search_source = GSA_SEARCH_SOURCE_DVR;
            /* udn configuration */
            device_info->server_info_list[1].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING; 
            device_info->server_info_list[1].server_udnurl.string.system_string = udn_handle_2; 
            /* object id configuration */
            device_info->server_info_list[1].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[1].object_id.string.system_string = obj_handle; 
        }
        
        param_bag[1].data.aggr_data.pData       = device_info;
        param_bag[1].data.aggr_data.data_len    = sizeof(GSA_SERVER_INFO_LIST);

        if((g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values) > 0)
        {
            param_ct++;
            /* booking info list param */
            param_bag[param_ct].type           = GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST;
            param_bag[param_ct].sources        = GSA_SEARCH_SOURCE_DVR;
            param_bag[param_ct].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[param_ct].validity       = GSA_PARAMETER_VALID;
        
            /* copy booking info */
            booking_list->nb_values = g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values;

            for(booking_info_ct = 0; 
                booking_info_ct < (booking_list->nb_values); 
                booking_info_ct++)
            {
                booking_list->booking_info_list[booking_info_ct].booking_type = 
                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].booking_type;
                booking_list->booking_info_list[booking_info_ct].booking_mode = 
                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].booking_mode;
                booking_list->booking_info_list[booking_info_ct].booking_source = 
                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].booking_source;
                booking_list->booking_info_list[booking_info_ct].content_status = 
                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].content_status;
                
                if((booking_list->booking_info_list[booking_info_ct].booking_type == GSA_DVR_BOOKING_TYPE_RECORDING) &&
                    (g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.record_status != GSA_DVR_RECORD_STATUS_UNDEF))
                    
                {
                    booking_list->booking_info_list[booking_info_ct].status.record_status = 
                        g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.record_status;
                }
                if((booking_list->booking_info_list[booking_info_ct].booking_type == GSA_DVR_BOOKING_TYPE_REMINDER) &&
                    (g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.reminder_status != GSA_DVR_REMINDER_STATUS_UNDEF))
                {
                    booking_list->booking_info_list[booking_info_ct].status.reminder_status = 
                        g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.reminder_status;
                }
                if((booking_list->booking_info_list[booking_info_ct].booking_type == GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD)&&
                (g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.download_status != GSA_PDL_DOWNLOAD_STATUS_UNDEF))    
                {
                    booking_list->booking_info_list[booking_info_ct].status.download_status = 
                        g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.download_status;
                }                       
            }
            param_bag[param_ct].data.aggr_data.pData      = booking_list;
            param_bag[param_ct].data.aggr_data.data_len   = ((booking_list->nb_values * sizeof(GSA_DVR_BOOKING_INFO)) + 
                                                        (sizeof(booking_list->nb_values))); 		           
        }       
    }   
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres15", 
            "<<<<< invalid params for search_cfg, param_bag & booking_list >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SetSearchParamsForMaxRes20ParThres15", 
        "[indx][TC_id][status]::[%d][%d][%d]--Exit",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : Test_GSAMRDVR_SetSearchParamsForSeriesGrpID
 *
 * Description   : GSA MRDVR search param configuration for basic search to list 
 *                 all shared recorded contents from the planner.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMRDVR_SetSearchParamsForSeriesGrpID(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                GSA_SERVER_INFO_LIST *device_info,
                                GSA_DVR_BOOKING_INFO_LIST *booking_list,
                                SYSTEMSTRING_Handle udn_handle_1,
                                SYSTEMSTRING_Handle udn_handle_2,
                                SYSTEMSTRING_Handle obj_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SetSearchParamsForSeriesGrpID", 
        "[indx][TC_id]::[%d][%d]--Entry",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL) && 
        (booking_list != NULL) && (device_info != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_GROUP; /* SR: check group source should also be given */
        search_cfg->source_list.num_sources             = 1;
        search_cfg->max_results_req                     = 25;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSAMRDVR_TIME_OUT_LIMIT;
        search_cfg->search_lang                         = GSA_SEARCH_ISO639_ENGLISH;        
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
        
        search_cfg->is_collapse_disabled                = false;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        search_cfg->search_type                         = GSA_SEARCH_TYPE_NORMAL_SEARCH;

        /* Mandatory param GSA_PARAM_TYPE_SEARCH_CONFIGURATION */
        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = GSA_SEARCH_SOURCE_GROUP;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        /* Mandatory param GSA_PARAM_TYPE_SERVER_URI_LIST */
        param_bag[1].type           = GSA_PARAM_TYPE_SERVER_URI_LIST;
        param_bag[1].sources        = GSA_SEARCH_SOURCE_GROUP;
        param_bag[1].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity       = GSA_PARAMETER_VALID;
        
        device_info->num_of_servers = g_test_gsamrdvr_search_ip_params[indx].num_of_servers;;
                
        /* device info of first STB server */ 
        if(udn_handle_1 != SYSTEMSTRING_NULL_HANDLE)
        {
            device_info->server_info_list[0].search_source = GSA_SEARCH_SOURCE_GROUP;
            /* udn configuration */
            device_info->server_info_list[0].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[0].server_udnurl.string.system_string = udn_handle_1; 
            /* object id configuration */
            device_info->server_info_list[0].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[0].object_id.string.system_string = obj_handle;
        }

        /* device info of second STB server */
        /*if((g_test_gsamrdvr_search_ip_params[indx].num_of_servers == 2) && 
            (udn_handle_2 != SYSTEMSTRING_NULL_HANDLE))*/
        if(udn_handle_2 != SYSTEMSTRING_NULL_HANDLE)
        {
            device_info->server_info_list[1].search_source = GSA_SEARCH_SOURCE_GROUP;
            /* udn configuration */
            device_info->server_info_list[1].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING; 
            device_info->server_info_list[1].server_udnurl.string.system_string = udn_handle_2; 
            /* object id configuration */
            device_info->server_info_list[1].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[1].object_id.string.system_string = obj_handle; 
        }
        
        param_bag[1].data.aggr_data.pData       = device_info;
        param_bag[1].data.aggr_data.data_len    = sizeof(GSA_SERVER_INFO_LIST);

        if((g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values) > 0)
        {
            /* booking info list param */
            param_bag[2].type           = GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST;
            param_bag[2].sources        = GSA_SEARCH_SOURCE_GROUP;
            param_bag[2].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[2].validity       = GSA_PARAMETER_VALID;
        
            /* copy booking info */
            booking_list->nb_values = 1;

            booking_list->booking_info_list[0].booking_type = GSA_DVR_BOOKING_TYPE_UNDEF;
            booking_list->booking_info_list[0].booking_mode = GSA_DVR_BOOKING_MODE_UNDEF;
            booking_list->booking_info_list[0].booking_source = GSA_DVR_BOOKING_SOURCE_SERIES_SIGNUP;
            booking_list->booking_info_list[0].content_status = GSA_DVR_CONTENT_STATUS_UNDEF;

            param_bag[2].data.aggr_data.pData     = booking_list;
            param_bag[2].data.aggr_data.data_len   = ((booking_list->nb_values * sizeof(GSA_DVR_BOOKING_INFO)) + 
                                                            sizeof(booking_list->nb_values));
        }   
    }   
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSAMRDVR_SetSearchParamsForSeriesGrpID", 
            "<<<<< invalid params for search_cfg, param_bag & booking_list >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SetSearchParamsForSeriesGrpID", 
        "[indx][TC_id][status]::[%d][%d][%d]--Exit",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSAMRDVR_SetSearchParamsForXpushGrpID
 *
 * Description   : GSA MRDVR search param configuration for basic search to list 
 *                 all shared recorded contents from the planner.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMRDVR_SetSearchParamsForXpushGrpID(
                                uint16_t indx,
                                SYSTEMSTRING_Handle sys_str_handle,
                                GSA_SEARCH_CONFIGURATIONS *search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *param_bag,
                                GSA_SERVER_INFO_LIST *device_info,
                                GSA_DVR_BOOKING_INFO_LIST *booking_list,
                                SYSTEMSTRING_Handle udn_handle_1,
                                SYSTEMSTRING_Handle udn_handle_2,
                                SYSTEMSTRING_Handle obj_handle)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SetSearchParamsForXpushGrpID", 
        "[indx][TC_id]::[%d][%d]--Entry",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));

    if((search_cfg != NULL) && (param_bag != NULL) && 
        (booking_list != NULL) && (device_info != NULL))
    {
        /* set the parameters to param bag */
        search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
        search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        search_cfg->sort_criteria.num_sort_criterion    = 1;
        search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_GROUP; /* SR: check group source should also be given */
        search_cfg->source_list.num_sources             = 1;
        search_cfg->max_results_req                     = 25;
        search_cfg->partial_threshold                   = 5;
        search_cfg->time_out_limit                      = TEST_GSAMRDVR_TIME_OUT_LIMIT;
        search_cfg->search_lang                         = GSA_SEARCH_ISO639_ENGLISH;        
        search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
        search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
        search_cfg->search_string_info.search_string.string.system_string   = sys_str_handle;
        search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
        search_cfg->is_collapse_disabled                = false;
        search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
        search_cfg->search_type                         = GSA_SEARCH_TYPE_NORMAL_SEARCH;

        /* Mandatory param GSA_PARAM_TYPE_SEARCH_CONFIGURATION */
        param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
        param_bag[0].sources                  = GSA_SEARCH_SOURCE_GROUP;
        param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[0].validity                 = GSA_PARAMETER_VALID;
        param_bag[0].data.aggr_data.pData     = search_cfg;
        param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

        /* Mandatory param GSA_PARAM_TYPE_SERVER_URI_LIST */
        param_bag[1].type           = GSA_PARAM_TYPE_SERVER_URI_LIST;
        param_bag[1].sources        = GSA_SEARCH_SOURCE_GROUP;
        param_bag[1].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
        param_bag[1].validity       = GSA_PARAMETER_VALID;
        
        device_info->num_of_servers = g_test_gsamrdvr_search_ip_params[indx].num_of_servers;;
                
        /* device info of first STB server */ 
        if(udn_handle_1 != SYSTEMSTRING_NULL_HANDLE)
        {
            device_info->server_info_list[0].search_source = GSA_SEARCH_SOURCE_GROUP;
            /* udn configuration */
            device_info->server_info_list[0].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[0].server_udnurl.string.system_string = udn_handle_1; 
            /* object id configuration */
            device_info->server_info_list[0].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[0].object_id.string.system_string = obj_handle;
        }

        /* device info of second STB server */
        /*if((g_test_gsamrdvr_search_ip_params[indx].num_of_servers == 2) && 
            (udn_handle_2 != SYSTEMSTRING_NULL_HANDLE))*/
        if(udn_handle_2 != SYSTEMSTRING_NULL_HANDLE)
        {
            device_info->server_info_list[1].search_source = GSA_SEARCH_SOURCE_GROUP;
            /* udn configuration */
            device_info->server_info_list[1].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING; 
            device_info->server_info_list[1].server_udnurl.string.system_string = udn_handle_2; 
            /* object id configuration */
            device_info->server_info_list[1].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            device_info->server_info_list[1].object_id.string.system_string = obj_handle; 
        }
        
        param_bag[1].data.aggr_data.pData       = device_info;
        param_bag[1].data.aggr_data.data_len    = sizeof(GSA_SERVER_INFO_LIST);

        if((g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values) > 0)
        {
            /* booking info list param */
            param_bag[2].type           = GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST;
            param_bag[2].sources        = GSA_SEARCH_SOURCE_GROUP;
            param_bag[2].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
            param_bag[2].validity       = GSA_PARAMETER_VALID;
        
            /* copy booking info */
            booking_list->nb_values = 1;

            booking_list->booking_info_list[0].booking_type = GSA_DVR_BOOKING_TYPE_UNDEF;
            booking_list->booking_info_list[0].booking_mode = GSA_DVR_BOOKING_MODE_UNDEF;
            booking_list->booking_info_list[0].booking_source = GSA_DVR_BOOKING_SOURCE_PUSH_SIGNUP;
            booking_list->booking_info_list[0].content_status = GSA_DVR_CONTENT_STATUS_UNDEF;

            param_bag[2].data.aggr_data.pData     = booking_list;
            param_bag[2].data.aggr_data.data_len   = ((booking_list->nb_values * sizeof(GSA_DVR_BOOKING_INFO)) + 
                                                            sizeof(booking_list->nb_values)); 
        }   
    }   
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "Test_GSAMRDVR_SetSearchParamsForXpushGrpID", 
            "<<<<< invalid params for search_cfg, param_bag & booking_list >>>>>"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SetSearchParamsForXpushGrpID", 
        "[indx][TC_id][status]::[%d][%d][%d]--Exit",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSAMRDVR_SetSearchParamsForGrpChildEvents
 *
 * Description   : GSA MRDVR search param configuration for basic search to list 
 *                 all shared recorded contents from the planner.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *group_search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *group_param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMRDVR_SetSearchParamsForGrpChildEvents(
                                uint16_t indx,
                                GSA_SEARCH_CONFIGURATIONS *group_search_cfg,
                                GSA_PARAMETER_BAG_PARAMETER *group_param_bag,
                                GSA_SERVER_INFO_LIST *group_device_info,
                                GSA_DVR_BOOKING_INFO_LIST *group_booking_list,
                                SYSTEMSTRING_Handle udn_handle_1,
                                SYSTEMSTRING_Handle udn_handle_2,
                                SYSTEMSTRING_Handle obj_handle,
                                SYSTEMLOCATOR_Handle group_handle)
{
    STATUS status = OK;
    uint8_t booking_info_ct = 0;
    uint8_t param_ct = 2;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SetSearchParamsForGrpChildEvents", 
        "[indx][TC_id]::[%d][%d]--Entry",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
	do
	{
		/* configure the search params */
	    group_search_cfg  = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
	    group_param_bag   = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsamrdvr_search_ip_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
	    if((group_search_cfg == NULL) || (group_param_bag == NULL))
	    {
	        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	            "GSAMRDVR_001", "<<<<< APIMalloc for search_cfg/param_cfg is NULL, FAILED >>>>>, [search_cfg][param_bag] - sizeof[%d][%d]", 
	            sizeof(GSA_SEARCH_CONFIGURATIONS),
	            sizeof(GSA_PARAMETER_BAG_PARAMETER)));
			break;
	    } 
	    memset(group_search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
	    memset(group_param_bag, 0x00, (g_test_gsamrdvr_search_ip_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER)));

	    if((group_search_cfg != NULL) && (group_param_bag != NULL) && (group_booking_list != NULL) && (group_device_info != NULL))
	    {
	        /* set the parameters to param bag */
	        group_search_cfg->sort_criteria.criteria[0].field_type = GSA_RESULT_SORT_FIELD_RESULT_NAME;
	        group_search_cfg->sort_criteria.criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
	        group_search_cfg->sort_criteria.num_sort_criterion    = 1;
	        group_search_cfg->source_list.source[0]               = GSA_SEARCH_SOURCE_DVR;
	        group_search_cfg->source_list.num_sources             = 1;
	        group_search_cfg->max_results_req                     = 25;
	        group_search_cfg->partial_threshold                   = 5;
	        group_search_cfg->time_out_limit                      = TEST_GSAMRDVR_TIME_OUT_LIMIT;
	        group_search_cfg->search_lang                     	  = GSA_SEARCH_ISO639_ENGLISH;    
	        group_search_cfg->char_encoding                       = GSA_ENCODING_UTF8;
	        group_search_cfg->string_type                         = GSA_STRING_TYPE_SYSTEM_STRING;
	        group_search_cfg->search_string_info.search_string.string_type            = GSA_STRING_TYPE_SYSTEM_STRING;
	        if((strcmp((uint8_t *)g_test_gsamrdvr_search_ip_params[indx].search_str,(uint8_t *)"dummy" ) == 0))
	        {
	            group_search_cfg->search_string_info.string_fields    = 0; /* zero as search string not set */
	        }
	        else
	        {
	            group_search_cfg->search_string_info.string_fields    = GSA_SEARCH_STRING_FIELD_RESULT_NAME;
	        }
	        group_search_cfg->is_collapse_disabled                = true;
	        group_search_cfg->lang_handle = *(SYSTEMLANG_ISO639_ENGLISH);
	        group_search_cfg->search_type                         =  GSA_SEARCH_TYPE_NORMAL_SEARCH;

	        /* Mandatory param GSA_PARAM_TYPE_SEARCH_CONFIGURATION */
	        group_param_bag[0].type                     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
	        group_param_bag[0].sources                  = GSA_SEARCH_SOURCE_DVR;
	        group_param_bag[0].operator                 = GSA_PARAMETER_OPERATOR_UNDEF;
	        group_param_bag[0].validity                 = GSA_PARAMETER_VALID;
	        group_param_bag[0].data.aggr_data.pData     = group_search_cfg;
	        group_param_bag[0].data.aggr_data.data_len  = sizeof(GSA_SEARCH_CONFIGURATIONS);

	        /* Mandatory param GSA_PARAM_TYPE_SERVER_URI_LIST */
	        group_param_bag[1].type           = GSA_PARAM_TYPE_SERVER_URI_LIST;
	        group_param_bag[1].sources        = GSA_SEARCH_SOURCE_DVR;
	        group_param_bag[1].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
	        group_param_bag[1].validity       = GSA_PARAMETER_VALID;
	        
	        group_device_info->num_of_servers = g_test_gsamrdvr_search_ip_params[indx].num_of_servers;;
	                
	        /* device info of first STB server */ 
	        if(udn_handle_1 != SYSTEMSTRING_NULL_HANDLE)
	        {
	            group_device_info->server_info_list[0].search_source = GSA_SEARCH_SOURCE_DVR;
	            /* udn configuration */
	            group_device_info->server_info_list[0].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
	            group_device_info->server_info_list[0].server_udnurl.string.system_string = udn_handle_1; 
	            /* object id configuration */
	            group_device_info->server_info_list[0].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
	            group_device_info->server_info_list[0].object_id.string.system_string = obj_handle;
	        }

	        /* device info of second STB server */
	        /*if((g_test_gsamrdvr_search_ip_params[indx].num_of_servers == 2) && 
	            (udn_handle_2 != SYSTEMSTRING_NULL_HANDLE))*/
	        if(udn_handle_2 != SYSTEMSTRING_NULL_HANDLE)
	        {
	            group_device_info->server_info_list[1].search_source = GSA_SEARCH_SOURCE_DVR;
	            /* udn configuration */
	            group_device_info->server_info_list[1].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING;   
	            group_device_info->server_info_list[1].server_udnurl.string.system_string = udn_handle_2; 
	            /* object id configuration */
	            group_device_info->server_info_list[1].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
	            group_device_info->server_info_list[1].object_id.string.system_string = obj_handle; 
	        }
	        
	        group_param_bag[1].data.aggr_data.pData     = group_device_info;
	        group_param_bag[1].data.aggr_data.data_len  = sizeof(GSA_SERVER_INFO_LIST);

	        group_param_bag[2].type           = GSA_PARAM_TYPE_CONTENT_GROUP_ID;
	        group_param_bag[2].sources        = GSA_SEARCH_SOURCE_DVR;
	        group_param_bag[2].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
	        group_param_bag[2].validity       = GSA_PARAMETER_VALID;
	        group_param_bag[2].data.aggr_data.data_len = sizeof(SYSTEMLOCATOR_Handle);
	        group_param_bag[2].data.aggr_data.pData = &group_handle;

	        if((g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values) > 0)
	        {
	            param_ct++;
	            /* booking info list param */
	            group_param_bag[param_ct].type           = GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST;
	            group_param_bag[param_ct].sources        = GSA_SEARCH_SOURCE_DVR;
	            group_param_bag[param_ct].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
	            group_param_bag[param_ct].validity       = GSA_PARAMETER_VALID;
	        
	            /* copy booking info */
	            group_booking_list->nb_values = g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values;

	            for(booking_info_ct = 0; 
	                booking_info_ct < (group_booking_list->nb_values); 
	                booking_info_ct++)
	            {
	                group_booking_list->booking_info_list[booking_info_ct].booking_type = 
	                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].booking_type;
	                group_booking_list->booking_info_list[booking_info_ct].booking_mode = 
	                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].booking_mode;
	                group_booking_list->booking_info_list[booking_info_ct].booking_source = 
	                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].booking_source;
	                group_booking_list->booking_info_list[booking_info_ct].content_status = 
	                    g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].content_status;
	                
	                if((group_booking_list->booking_info_list[booking_info_ct].booking_type == GSA_DVR_BOOKING_TYPE_RECORDING) &&
	                    (g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.record_status != GSA_DVR_RECORD_STATUS_UNDEF))
	                    
	                {
	                    group_booking_list->booking_info_list[booking_info_ct].status.record_status = 
	                        g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.record_status;
	                }
	                if((group_booking_list->booking_info_list[booking_info_ct].booking_type == GSA_DVR_BOOKING_TYPE_REMINDER) &&
	                    (g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.reminder_status != GSA_DVR_REMINDER_STATUS_UNDEF))
	                {
	                    group_booking_list->booking_info_list[booking_info_ct].status.reminder_status = 
	                        g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.reminder_status;
	                }
	                if((group_booking_list->booking_info_list[booking_info_ct].booking_type == GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD)&&
	                (g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.download_status != GSA_PDL_DOWNLOAD_STATUS_UNDEF))    
	                {
	                    group_booking_list->booking_info_list[booking_info_ct].status.download_status = 
	                        g_test_gsamrdvr_search_ip_params[indx].booking_info.booking_info[booking_info_ct].status.download_status;
	                }                       
	            }
	            group_param_bag[param_ct].data.aggr_data.pData    = group_booking_list;
	            group_param_bag[param_ct].data.aggr_data.data_len   = ((g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values * sizeof(GSA_DVR_BOOKING_INFO)) + 
	                                                                    sizeof(group_booking_list->nb_values));
	        }   

	        if((g_test_gsamrdvr_search_ip_params[indx].viewed_flag_status) != TEST_GSAMRDVR_UNDEFINED_VALUE)
	        {
	            param_ct++;

	            /* viewed flag status param */
	            group_param_bag[param_ct].type           = GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG;
	            group_param_bag[param_ct].sources        = GSA_SEARCH_SOURCE_DVR;
	            group_param_bag[param_ct].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
	            group_param_bag[param_ct].validity       = GSA_PARAMETER_VALID;
	            group_param_bag[param_ct].data.int_value = g_test_gsamrdvr_search_ip_params[indx].viewed_flag_status;
	        }

	        if((g_test_gsamrdvr_search_ip_params[indx].keep_flag_status) != TEST_GSAMRDVR_UNDEFINED_VALUE)
	        {
	            param_ct++;

	            /* keep flag status param */
	            group_param_bag[param_ct].type           = GSA_PARAM_TYPE_DVR_KEEP_FLAG;
	            group_param_bag[param_ct].sources        = GSA_SEARCH_SOURCE_DVR;
	            group_param_bag[param_ct].operator       = GSA_PARAMETER_OPERATOR_UNDEF;
	            group_param_bag[param_ct].validity       = GSA_PARAMETER_VALID;
	            group_param_bag[param_ct].data.int_value = g_test_gsamrdvr_search_ip_params[indx].keep_flag_status;        }

	    }   
	    else
	    {
	        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
	            "Test_GSAMRDVR_SetSearchParamsForGrpChildEvents", 
	            "<<<<< invalid params for group_search_cfg, group_param_bag & group_booking_list >>>>>"));

	        status = NOT_OK;
	    }
	}while(0);	

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SetSearchParamsForGrpChildEvents", 
        "[indx][TC_id][status]::[%d][%d][%d]--Exit",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : Test_GSAMRDVR_CloseAndDestroyHandles
 *
 * Description   : GSA MRDVR close and destroy handles for system string, udn url's
 *                 search handle and parambag handle    
 *                 
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]SYSTEMSTRING_Handle udn_handle_1,
 *                 [in]SYSTEMSTRING_Handle udn_handle_2,
 *                 [in]GSA_OPERATION_HANDLE search_handle,
 *                 [in]GSA_PARAMETER_BAG param_bag_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/

static STATUS Test_GSAMRDVR_CloseAndDestroyHandles(uint16_t indx,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        SYSTEMSTRING_Handle udn_handle_1,
                                        SYSTEMSTRING_Handle udn_handle_2,
                                        GSA_OPERATION_HANDLE search_handle,
                                        GSA_PARAMETER_BAG param_bag_handle,
                                        SYSTEMSTRING_Handle obj_handle)
{
    STATUS                  status = OK;
    GSA_API_STATUS          gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    SYSTEM_STATUS           sys_status;
    GSA_USER_COOKIE         user_ctx;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_CloseAndDestroyHandles", 
        "[indx][TC_id]::[%u][%u]--Entry\nsys_str_handle:[0x%x] udn_handle_1:[0x%x] \n udn_handle_2:[0x%x] nsearch_handle:[0x%x] nparam_bag_handle:[0x%x]",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        sys_str_handle, udn_handle_1, udn_handle_2, search_handle, 
        param_bag_handle));

    /* destroy system string for sys_str_handle */
    if(sys_str_handle != SYSTEMSTRING_NULL_HANDLE)
    {            
        sys_status = SYSTEMSTRING_Destroy(sys_str_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_CloseAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, sys_str_handle:[0x%x], sys_status:[0x%x]",
                sys_str_handle, sys_status));
            status = NOT_OK;
        }
    }

    /* close search */
    if(search_handle != TEST_GSAMRDVR_OPERATION_INVALID_HANDLE)
    {
        /* user ctx for search close */
        f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                g_test_gsamrdvr_search_ip_params[indx].testcase_id;
        f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_close_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_CloseAndDestroyHandles", "GSA_API_SearchClose called"));
        gsa_status = GSA_API_SearchClose(
                        search_handle, 
                        (GSA_SEARCH_CLOSE_CALLBACK_FN)Test_GSAMRDVR_SearchCloseCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_CloseAndDestroyHandles", 
                "<<<<< search close FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                search_handle,
                gsa_status));
            status = NOT_OK;
        }
        
        /* pend till close callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_CloseAndDestroyHandles",
            "CoreDroidSemPend for search close called"));
        CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

        if(f_test_gsamrdvr_search_close_flag == FALSE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_CloseAndDestroyHandles", 
                "<<<<< search close callback status: GSA_SEARCH_CLOSE_FAILED >>>>>"));
            status = NOT_OK;
        }       
    }

    /* destroy param bag */
    if(param_bag_handle != TEST_GSAMRDVR_OPERATION_INVALID_HANDLE)
    {        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_CloseAndDestroyHandles", 
            "GSA_PARAMMGR_API_ParameterBagDestroy called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_CloseAndDestroyHandles", 
                "<<<<< param bag destroy FAILED >>>>>, param_bag_handle:[0x%x], gsa_status:[0x%x]", 
                param_bag_handle,
                gsa_status));
            status = NOT_OK;
        }
    }

    /* destroy system string for urn_handle_1 */
    if(udn_handle_1 != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(udn_handle_1);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_CloseAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, udn_handle_1:[0x%x], sys_status:[0x%x]",
                udn_handle_1, sys_status));
            status = NOT_OK;
        }
    }

    /* destroy system string for urn_handle_2 */
    if(udn_handle_2 != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(udn_handle_2);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_CloseAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, udn_handle_2:[0x%x], sys_status:[0x%x]",
                udn_handle_2, sys_status));
            status = NOT_OK;
        }
    }

    /* destroy system string for object handle */
    if(obj_handle!= SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(obj_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_CloseAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed for obj_handle>>>>>, obj_handle:[0x%x], sys_status:[0x%x]",
                obj_handle, sys_status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMRDVR_CloseAndDestroyHandles", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return(status);
}


/******************************************************************************
 * Function Name : Test_GSAMRDVR_SeriesCloseAndDestroyHandles
 *
 * Description   : GSA MRDVR close and destroy handles for system string, udn url's
 *                 search handle and parambag handle    
 *                 
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]SYSTEMSTRING_Handle udn_handle_1,
 *                 [in]SYSTEMSTRING_Handle udn_handle_2,
 *                 [in]GSA_OPERATION_HANDLE group_sarch_handle,
 *                 [in]GSA_PARAMETER_BAG group_param_bag_handle
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMRDVR_SeriesCloseAndDestroyHandles(uint16_t indx,
                                        SYSTEMSTRING_Handle sys_str_handle,
                                        SYSTEMSTRING_Handle udn_handle_1,
                                        SYSTEMSTRING_Handle udn_handle_2,
                                        GSA_OPERATION_HANDLE group_sarch_handle,
                                        GSA_PARAMETER_BAG group_param_bag_handle,
                                        SYSTEMSTRING_Handle obj_handle)
{
    STATUS                  status = OK;
    GSA_API_STATUS          gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK; 
    SYSTEM_STATUS           sys_status;
    GSA_USER_COOKIE         user_ctx;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SeriesCloseAndDestroyHandles", 
        "[indx][TC_id]::[%u][%u]--Entry\nsys_str_handle:[0x%x] udn_handle_1:[0x%x] \n udn_handle_2:[0x%x] ngroup_sarch_handle:[0x%x] ngroup_param_bag_handle:[0x%x]",
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        sys_str_handle, udn_handle_1, udn_handle_2, group_sarch_handle, 
        group_param_bag_handle));

    /* destroy system string for sys_str_handle */
    if(sys_str_handle != SYSTEMSTRING_NULL_HANDLE)
    {            
        sys_status = SYSTEMSTRING_Destroy(sys_str_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_SeriesCloseAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, sys_str_handle:[0x%x], sys_status:[0x%x]",
                sys_str_handle, sys_status));
            status = NOT_OK;
        }
    }

    /* close search */
    if(group_sarch_handle != TEST_GSAMRDVR_OPERATION_INVALID_HANDLE)
    {
        /* user ctx for search close */
        f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                g_test_gsamrdvr_search_ip_params[indx].testcase_id;
        f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_close_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_SeriesCloseAndDestroyHandles", "GSA_API_SearchClose called"));
        gsa_status = GSA_API_SearchClose(
                        group_sarch_handle, 
                        (GSA_SEARCH_CLOSE_CALLBACK_FN)Test_GSAMRDVR_SeriesSearchCloseCallbck, 
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_SeriesCloseAndDestroyHandles", 
                "<<<<< search close FAILED >>>>>, group_sarch_handle:[0x%x], gsa_status:[0x%x]", 
                group_sarch_handle,
                gsa_status));
            status = NOT_OK;
        }
        
        /* pend till close callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_SeriesCloseAndDestroyHandles",
            "CoreDroidSemPend for search close called"));
        CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

        if(f_test_gsamrdvr_series_search_close_flag == FALSE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_CloseAndDestroyHandles", 
                "<<<<< search close callback status: GSA_SEARCH_CLOSE_FAILED >>>>>"));
            status = NOT_OK;
        }
    }

    /* destroy param bag */
    if(group_param_bag_handle != TEST_GSAMRDVR_OPERATION_INVALID_HANDLE)
    {        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_SeriesCloseAndDestroyHandles", 
            "GSA_PARAMMGR_API_ParameterBagDestroy called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagDestroy(group_param_bag_handle);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_SeriesCloseAndDestroyHandles", 
                "<<<<< param bag destroy FAILED >>>>>, group_param_bag_handle:[0x%x], gsa_status:[0x%x]", 
                group_param_bag_handle,
                gsa_status));
            status = NOT_OK;
        }
    }

    /* destroy system string for urn_handle_1 */
    if(udn_handle_1 != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(udn_handle_1);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_SeriesCloseAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, udn_handle_1:[0x%x], sys_status:[0x%x]",
                udn_handle_1, sys_status));
            status = NOT_OK;
        }
    }

    /* destroy system string for urn_handle_2 */
    if(udn_handle_2 != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(udn_handle_2);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_SeriesCloseAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed >>>>>, udn_handle_2:[0x%x], sys_status:[0x%x]",
                udn_handle_2, sys_status));
            status = NOT_OK;
        }
    }

    /* destroy system string for object handle */
    if(obj_handle!= SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(obj_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_SeriesCloseAndDestroyHandles", 
                "<<<<< SYSTEMSTRING_Destroy failed for obj_handle>>>>>, obj_handle:[0x%x], sys_status:[0x%x]",
                obj_handle, sys_status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMRDVR_SeriesCloseAndDestroyHandles", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return(status);
}


/* GLOBAL FUNCTION IMPLEMENTATIONS */

/******************************************************************************
 * Function Name : Test_GSAMRDVR_SearchStartCallbck  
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
void Test_GSAMRDVR_SearchStartCallbck(GSA_OPERATION_HANDLE op_handle,
                                GSA_SEARCH_STATUS search_status, 
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx)
{
    TEST_GSAMRDVR_USER_CTX_DATA * testcase_user_ctx;

    param_bag = param_bag; /* PC Lint 715 */
    testcase_user_ctx = (TEST_GSAMRDVR_USER_CTX_DATA *)user_ctx;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SearchStartCallbck", 
        "[tc_id][expted_st][actual_st]::[%u][%u][%d], op_handle:[0x%x] --Entry",
        testcase_user_ctx->testcase_id, 
        testcase_user_ctx->exptd_status,
        search_status, op_handle));

    switch(search_status)
    {
        case GSA_SEARCH_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "GSA_SEARCH_STATUS_UNDEF"));
        }
        break;

        case GSA_SEARCH_STATUS_INITIATED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "GSA_SEARCH_STATUS_INITIATED"));
        }
        break;

        case GSA_SEARCH_STATUS_IN_PROGRESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "GSA_SEARCH_STATUS_IN_PROGRESS"));
        }
        break;

        case GSA_SEARCH_STATUS_COMPLETE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "GSA_SEARCH_STATUS_COMPLETE"));         
        }
        break;

        case GSA_SEARCH_STATUS_INTERRUPTED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "GSA_SEARCH_STATUS_INTERRUPTED"));
        }
        break;

        case GSA_SEARCH_STATUS_TIMEOUT_STOPPED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "GSA_SEARCH_STATUS_TIMEOUT_STOPPED"));
        }
        break;

        case GSA_SEARCH_STATUS_TIMEOUT_STOP_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", 
                "GSA_SEARCH_STATUS_TIMEOUT_STOP_FAILED"));
        }
        break;

        case GSA_SEARCH_STATUS_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "GSA_SEARCH_STATUS_FAILED"));
        }
        break;

        case GSA_SEARCH_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "GSA_SEARCH_STATUS_LAST_VALUE"));
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search start Callbck", "<<<<< default case >>>>>"));
        }
        break;
    }


    if(search_status == (GSA_SEARCH_STATUS)testcase_user_ctx->exptd_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "search start Callbck", 
            "<<<<< tc_id:[%d] search start SUCCESSFUL >>>>>",
            testcase_user_ctx->testcase_id));

        f_test_gsamrdvr_search_start_flag = true;
        
        /* post semaphore */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_SearchStartCallbck", 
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
                "search start Callbck", 
                "<<<<< tc_id:[%d] search start FAILED >>>>>",
                testcase_user_ctx->testcase_id));

            /* post semaphore */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_SearchStartCallbck", 
                "CoreDroidSemPost called on searchstart"));
            CoreDroidSemPost();
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMRDVR_SearchStartCallbck", "tc_id:[%u] --Exit",
        testcase_user_ctx->testcase_id));   
}

/******************************************************************************
 * Function Name : Test_GSAMRDVR_SearchRetrieveResults  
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
 void Test_GSAMRDVR_SearchRetrieveResultsCallbck(
                                GSA_OPERATION_HANDLE search_handle,
                                GSA_RESULT_SYSTEM_DLIST result_list,
                                GSA_SEARCH_RESULT_RETRIEVAL_STATUS status,
                                uint32_t start_indx,
                                uint32_t nb_elem,
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx)
{
    SYSTEM_STATUS               sys_status = NOT_OK;
    uint32_t                    num_of_nodes = 0;
    uint32_t                    node_count = 0;
    SYSTEMUTIL_DLIST_ListNode_t node;
    GSA_RESULT_ELEM             * node_data = NULL;
    TEST_GSAMRDVR_USER_CTX_DATA * testcase_user_ctx;

    testcase_user_ctx = (TEST_GSAMRDVR_USER_CTX_DATA *)user_ctx;
    start_indx = start_indx; /* PC Lint 715 */
    param_bag = param_bag; /* PC Lint 715 */
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SearchRetrieveResults", 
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
                "search retrieve rslt", 
                "GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF"));
        }
        break;
        
        case GSA_SEARCH_RESULT_RETRIEVAL_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", 
                "GSA_SEARCH_RESULT_RETRIEVAL_FAILED"));
        }
        break;

        case GSA_SEARCH_RESULT_RETRIEVAL_INSUFFICIENT_RESULTS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", 
                "GSA_SEARCH_RESULT_RETRIEVAL_INSUFFICIENT_RESULTS"));
        }
        break;

        case GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt for", 
                "GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS"));
        }
        break;

        case GSA_SEARCH_RESULT_RETRIEVAL_INCOMPLETE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", 
                "GSA_SEARCH_RESULT_RETRIEVAL_INCOMPLETE"));
        }
        break;
        
        case GSA_SEARCH_RESULT_RETRIEVAL_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", 
                "GSA_SEARCH_RESULT_RETRIEVAL_STATUS_LAST_VALUE"));
        }
        break;

        default :
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", 
                "<<<<< default case >>>>>"));
        }
        break;  
    }

    if(testcase_user_ctx->exptd_status == (uint32_t)status)
    {
        do
        {
            /* get the number of nodes from SYSTEM DLIST */
            sys_status = SYSTEMUTIL_DLIST_Count(result_list, &num_of_nodes);

            printf("\n============================ RESULT LIST DATA START ============================\n");
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", 
                "SYSTEMUTIL_DLIST_Count, result_list:[0x%x], num_of_nodes:[%d], sys_status:[0x%x]", 
                result_list, num_of_nodes, sys_status));

            for(node_count = 0; node_count < num_of_nodes; node_count++)
            {
                /* get the node */
                node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                
                sys_status = SYSTEMUTIL_DLIST_RemoveFirst(result_list, &node);
                if(sys_status != SYSTEMUTIL_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "search retrieve rslt", 
                        "<<<<< SYSTEMUTIL_DLIST_RemoveFirst FAILED >>>>>, sys_status:[0x%x]",
                        sys_status));
                }

                printf("\n---------------------------- NODE DATA START ----------------------------\n");
            
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "search retrieve rslt", 
                    "SYSTEMUTIL_DLIST_RemoveFirst, num_of_nodes:[%d], node_count:[%d], node:[0x%x]",
                    num_of_nodes, node_count, node));               

                /* get the data items associated with node */
                node_data = (GSA_RESULT_ELEM *)SYSTEMUTIL_DLIST_NodeGet(node);
                if(node_data != NULL)
                {
                    Test_GSAMRDVR_AnalyseSearchNodeData(node_data, user_ctx);

                    /* free memory allocated for result element */
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "search retrieve rslt", "GSA_API_DestroyResultElement, node_data:[0x%x]",
                        node_data));
                    GSA_API_DestroyResultElement(
                                            (void *)node_data,
                                            GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "search retrieve rslt Callbck", 
                        "<<<<< SYSTEMUTIL_DLIST_NodeGet is NULL >>>>>, node_data:[0x%x]",
                        node_data));
                }
                printf("\n---------------------------- NODE DATA END ----------------------------\n");
                /* destroy node */
                sys_status = SYSTEMUTIL_DLIST_NodeDestroy(node);
                if(sys_status != SYSTEMUTIL_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "search retrieve rslt", 
                        "<<<<< SYSTEMUTIL_DLIST_NodeDestroy FAILED >>>>>, sys_status:[0x%x]",
                        sys_status));
                }               
            }

            /* check number of nodes */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", 
                "\n[received_result_count - num_of_nodes]::[%u - %u]\n[num_of_nodes - node_count]::[%u - %u]\n[exptd_status - status]::[%u - %d]\n",
                        testcase_user_ctx->received_result_count,
                        num_of_nodes,
                        num_of_nodes,
                        node_count,
                        testcase_user_ctx->exptd_status, 
                        status));

            if( (testcase_user_ctx->received_result_count == num_of_nodes) &&
                (num_of_nodes == node_count) &&
                (testcase_user_ctx->exptd_status == (int32_t)status))                
            {
                f_test_gsamrdvr_search_retrieve_result_flag = true;
            }

            #if 0 /* BB: why this code is commented ...? */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", "GSA_INT_DestroyDListResultsAndDList, result_list:[0x%x]",
                result_list));
            destroy_dlist_status = GSA_INT_DestroyDListResultsAndDList(
                                                result_list,
                                                GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
            
            if(destroy_dlist_status != GSA_STATUS_OK )
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "search retrieve rslt", 
                    "<<<<< GSA_INT_DestroyDListResultsAndDList FAILED>>>>>, destroy_dlist_status:[0x%x]",
                    destroy_dlist_status));
            }

            #endif /* SR:  Not required. This is GSA internal function */

            /* destroy the result list */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "search retrieve rslt", "SYSTEMUTIL_DLIST_Destroy, result_list:[0x%x]",
                result_list));
            sys_status = SYSTEMUTIL_DLIST_Destroy(result_list);
            if(sys_status != SYSTEMUTIL_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "search retrieve rslt", 
                    "<<<<< SYSTEMUTIL_DLIST_Destroy FAILED >>>>>, sys_status:[0x%x]",
                    sys_status));
            }
            printf("\n============================ RESULT LIST DATA END ============================\n");

            /* post semaphore */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_SearchRetrieveResults", 
                "CoreDroidSemPost called"));
            CoreDroidSemPost();
            
        }while(0);
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "search retrieve rslt", 
            "<<<<< recieved unwanted status >>>>>, TC_id:[%u], [exptd_st-status]::[%u-%d]",
            testcase_user_ctx->testcase_id,
            testcase_user_ctx->exptd_status,
            status));

        /* post semaphore */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_SearchRetrieveResults", "CoreDroidSemPost called"));
        CoreDroidSemPost();
    }
#if 0 /* disables BB: image crashes if enabled */
    /* destroy the result list */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "search retrieve rslt", 
        "SYSTEMUTIL_DLIST_Destroy, result_list:[0x%x]",
        result_list));
    sys_status = SYSTEMUTIL_DLIST_Destroy(result_list);
    if(sys_status != SYSTEMUTIL_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "search retrieve rslt", 
            "<<<<< SYSTEMUTIL_DLIST_Destroy FAILED >>>>>, sys_status:[0x%x]",
            sys_status));
    }
#endif
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMRDVR_SearchRetrieveResults", "TC_id:[%u], --Exit",
        testcase_user_ctx->testcase_id));
}




/******************************************************************************
 * Function Name : Test_GSAMRDVR_SearchCloseCallbck  
 *
 * Description   : Callback function to search close api, test case validation 
 *                 flag is made true if configured status and callback status
 *                 are same.  
 *
 * Param         : [in] GSA_OPERATION_HANDLE op_handle
 *                 [in] GSA_SEARCH_CLOSE_STATUS status  
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
void Test_GSAMRDVR_SearchCloseCallbck(GSA_OPERATION_HANDLE search_handle,
                                GSA_SEARCH_CLOSE_STATUS status,
                                GSA_USER_COOKIE user_ctx)
{
    TEST_GSAMRDVR_USER_CTX_DATA * testcase_user_ctx;

    testcase_user_ctx = (TEST_GSAMRDVR_USER_CTX_DATA *)user_ctx;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMRDVR_SearchCloseCallbck", 
        "[TC_id][expted_st-actual_st]::[%d][%d-%d], search_handle:[0x%x] --Entry", 
        testcase_user_ctx->testcase_id, 
        testcase_user_ctx->exptd_status, status, 
        search_handle));

    switch(status)
    {
        case GSA_SEARCH_CLOSE_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "close Callbck", "GSA_SEARCH_CLOSE_STATUS_UNDEF"));
        }
        break;

        case GSA_SEARCH_CLOSE_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "close Callbck", "GSA_SEARCH_CLOSE_FAILED"));
        }
        break;

        case GSA_SEARCH_CLOSE_SUCCESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "close Callbck", "GSA_SEARCH_CLOSE_SUCCESS"));
        }
        break;

        case GSA_SEARCH_CLOSE_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "close Callbck", "GSA_SEARCH_CLOSE_STATUS_LAST_VALUE"));
        }
        break;

        default :
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "close Callbck", "<<<<< default case >>>>>"));
        }
        break;  
    }

    if(status == (GSA_SEARCH_CLOSE_STATUS)testcase_user_ctx->exptd_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "search close Callbck", 
            "<<<<< tc_id:[%d] search close SUCCESSFUL >>>>>",
            testcase_user_ctx->testcase_id));

        f_test_gsamrdvr_search_close_flag = true;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "search close Callbck", 
            "<<<<< tc_id:[%d] search close FAILED >>>>>",
            testcase_user_ctx->testcase_id));
    }

    /* post semaphore */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMRDVR_SearchCloseCallbck", "CoreDroidSemPost called"));
    CoreDroidSemPost();

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMRDVR_SearchCloseCallbck", "TC_id:[%d], --Exit",
        testcase_user_ctx->testcase_id));
}




/* GLOBAL FUNCTION IMPLEMENTATIONS */

/******************************************************************************
 * Function Name : Test_GSAMRDVR_SeriesSearchStartCallbck  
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
void Test_GSAMRDVR_SeriesSearchStartCallbck(GSA_OPERATION_HANDLE op_handle,
                                GSA_SEARCH_STATUS search_status, 
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx)
{
    TEST_GSAMRDVR_USER_CTX_DATA * testcase_user_ctx;

    param_bag = param_bag; /* PC Lint 715 */
    testcase_user_ctx = (TEST_GSAMRDVR_USER_CTX_DATA *)user_ctx;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SeriesSearchStartCallbck", 
        "[expted_st][actual_st]::[%u][%d], op_handle:[0x%x] --Entry", 
        testcase_user_ctx->exptd_status,
        search_status, op_handle));

    switch(search_status)
    {
        case GSA_SEARCH_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search start Callbck", "GSA_SEARCH_STATUS_UNDEF"));
        }
        break;

        case GSA_SEARCH_STATUS_INITIATED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search start Callbck", "GSA_SEARCH_STATUS_INITIATED"));
        }
        break;

        case GSA_SEARCH_STATUS_IN_PROGRESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search start Callbck", "GSA_SEARCH_STATUS_IN_PROGRESS"));
        }
        break;

        case GSA_SEARCH_STATUS_COMPLETE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search start Callbck", "GSA_SEARCH_STATUS_COMPLETE"));         
        }
        break;

        case GSA_SEARCH_STATUS_INTERRUPTED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search start Callbck", "GSA_SEARCH_STATUS_INTERRUPTED"));
        }
        break;

        case GSA_SEARCH_STATUS_TIMEOUT_STOPPED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search start Callbck", "GSA_SEARCH_STATUS_TIMEOUT_STOPPED"));
        }
        break;

        case GSA_SEARCH_STATUS_TIMEOUT_STOP_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search start Callbck", 
                "GSA_SEARCH_STATUS_TIMEOUT_STOP_FAILED"));
        }
        break;

        case GSA_SEARCH_STATUS_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search start Callbck", "GSA_SEARCH_STATUS_FAILED"));
        }
        break;

        case GSA_SEARCH_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search start Callbck", "GSA_SEARCH_STATUS_LAST_VALUE"));
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search start Callbck", "<<<<< default case >>>>>"));
        }
        break;
    }


    if(search_status == (GSA_SEARCH_STATUS)testcase_user_ctx->exptd_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Series search start Callbck", 
            "<<<<<  search start SUCCESSFUL >>>>>"));

        f_test_gsamrdvr_series_search_start_flag = true;
        
        /* post semaphore */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_SeriesSearchStartCallbck", "CoreDroidSemPost called on search start"));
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
                "Series search start Callbck", 
                "<<<<< search start FAILED >>>>>"));

            /* post semaphore */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_SeriesSearchStartCallbck", "CoreDroidSemPost called on search start"));
            CoreDroidSemPost();
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMRDVR_SeriesSearchStartCallbck", " Exit"));   
}

/******************************************************************************
 * Function Name : Test_GSAMRDVR_SeriesSearchRetrieveResultsCallbck  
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
 void Test_GSAMRDVR_SeriesSearchRetrieveResultsCallbck(
                                GSA_OPERATION_HANDLE search_handle,
                                GSA_RESULT_SYSTEM_DLIST result_list,
                                GSA_SEARCH_RESULT_RETRIEVAL_STATUS status,
                                uint32_t start_indx,
                                uint32_t nb_elem,
                                GSA_PARAMETER_BAG param_bag,
                                GSA_USER_COOKIE user_ctx)
{
    SYSTEM_STATUS               sys_status = NOT_OK;
    uint32_t                    num_of_nodes = 0;
    uint32_t                    node_count = 0;
    SYSTEMUTIL_DLIST_ListNode_t node;
    GSA_RESULT_ELEM             * node_data = NULL;
    TEST_GSAMRDVR_USER_CTX_DATA * testcase_user_ctx;

    testcase_user_ctx = (TEST_GSAMRDVR_USER_CTX_DATA *)user_ctx;
    start_indx = start_indx; /* PC Lint 715 */
    param_bag = param_bag; /* PC Lint 715 */
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_SeriesSearchRetrieveResultsCallbck", 
        "[expted_st][actual_st]::[%u][%u][%d], [user_ctx_rslt_ct - nb_elem]::[%u-%u], search_handle:[0x%x]--Entry", 
        testcase_user_ctx->exptd_status, status, 
        testcase_user_ctx->received_result_count, nb_elem,
        search_handle));

    switch(status)
    {
        case GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search retrieve rslt", 
                "GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF"));
        }
        break;
        
        case GSA_SEARCH_RESULT_RETRIEVAL_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search retrieve rslt", 
                "GSA_SEARCH_RESULT_RETRIEVAL_FAILED"));
        }
        break;

        case GSA_SEARCH_RESULT_RETRIEVAL_INSUFFICIENT_RESULTS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search retrieve rslt", 
                "GSA_SEARCH_RESULT_RETRIEVAL_INSUFFICIENT_RESULTS"));
        }
        break;

        case GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search retrieve rslt for", 
                "GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS"));
        }
        break;

        case GSA_SEARCH_RESULT_RETRIEVAL_INCOMPLETE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search retrieve rslt", 
                "GSA_SEARCH_RESULT_RETRIEVAL_INCOMPLETE"));
        }
        break;
        
        case GSA_SEARCH_RESULT_RETRIEVAL_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search retrieve rslt", 
                "GSA_SEARCH_RESULT_RETRIEVAL_STATUS_LAST_VALUE"));
        }
        break;

        default :
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search retrieve rslt", 
                "<<<<< default case >>>>>"));
        }
        break;  
    }

    if(testcase_user_ctx->exptd_status == (uint32_t)status)
    {
        do
        {
            /* get the number of nodes from SYSTEM DLIST */
            sys_status = SYSTEMUTIL_DLIST_Count(result_list, &num_of_nodes);
            if(sys_status != SYSTEMUTIL_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Series search retrieve rslt", 
                    "<<<<< SYSTEMUTIL_DLIST_Count FAILED >>>>>, sys_status:[0x%x]",
                    sys_status));

                break;
            }

            printf("\n============================ RESULT LIST DATA START FOR SERIES ============================\n");
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search retrieve rslt", 
                "SYSTEMUTIL_DLIST_Count, result_list:[0x%x], num_of_nodes:[%d], sys_status:[0x%x]", 
                result_list, num_of_nodes, sys_status));

            for(node_count = 0; node_count < num_of_nodes; node_count++)
            {
                /* get the node */
                node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                
                sys_status = SYSTEMUTIL_DLIST_RemoveFirst(result_list, &node);
                if(sys_status != SYSTEMUTIL_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Series search retrieve rslt", 
                        "<<<<< SYSTEMUTIL_DLIST_RemoveFirst FAILED >>>>>, sys_status:[0x%x]",
                        sys_status));
                }

                printf("\n---------------------------- NODE DATA START FOR SERIES ----------------------------\n");
            
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Series search retrieve rslt", 
                    "SYSTEMUTIL_DLIST_RemoveFirst, num_of_nodes:[%d], node_count:[%d], node:[0x%x]",
                    num_of_nodes, node_count, node));               

                /* get the data items associated with node */
                node_data = (GSA_RESULT_ELEM *)SYSTEMUTIL_DLIST_NodeGet(node);
                if(node_data != NULL)
                {
                    Test_GSAMRDVR_AnalyseSearchNodeData(node_data, user_ctx);

                    /* free memory allocated for result element */
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Series search retrieve rslt", "GSA_API_DestroyResultElement, node_data:[0x%x]",
                        node_data));
                    GSA_API_DestroyResultElement(
                                            (void *)node_data,
                                            GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Series search retrieve rslt Callbck", 
                        "<<<<< SYSTEMUTIL_DLIST_NodeGet is NULL >>>>>, node_data:[0x%x]",
                        node_data));
                }
                printf("\n---------------------------- NODE DATA END FOR SERIES ----------------------------\n");
                /* destroy node */
                sys_status = SYSTEMUTIL_DLIST_NodeDestroy(node);
                if(sys_status != SYSTEMUTIL_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Series search retrieve rslt", 
                        "<<<<< SYSTEMUTIL_DLIST_NodeDestroy FAILED >>>>>, sys_status:[0x%x]",
                        sys_status));
                }       
            }   

            /* check number of nodes */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search retrieve rslt", 
                "\n[received_result_count - num_of_nodes]::[%u - %u]\n[num_of_nodes - node_count]::[%u - %u]\n[exptd_status - status]::[%u - %d]\n",
                        testcase_user_ctx->received_result_count,
                        num_of_nodes,
                        num_of_nodes,
                        node_count,
                        testcase_user_ctx->exptd_status, 
                        status));

            if((testcase_user_ctx->received_result_count == num_of_nodes) &&
                (num_of_nodes == node_count) &&
                (testcase_user_ctx->exptd_status == (int32_t)status))                
            {
                f_test_gsamrdvr_series_search_retrieve_result_flag = true;
            }
/* BB: GSA_INT_DestroyDListResultsAndDList is not called ...? */
            /* destroy the result list */
/* SR: Not needed. GSA_INT_DestroyDListResultsAndDList is GSA internal function call */

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series search retrieve rslt", "SYSTEMUTIL_DLIST_Destroy, result_list:[0x%x]",
                result_list));
            sys_status = SYSTEMUTIL_DLIST_Destroy(result_list);
            if(sys_status != SYSTEMUTIL_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "search retrieve rslt", 
                    "<<<<< SYSTEMUTIL_DLIST_Destroy FAILED >>>>>, sys_status:[0x%x]",
                    sys_status));
            }
            printf("\n============================ RESULT LIST DATA END FOR SERIES ============================\n");

            /* post semaphore */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_SearchRetrieveResults", 
                "CoreDroidSemPost called"));
            CoreDroidSemPost();
            
        }while(0);
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Series search retrieve rslt", 
            "<<<<< recieved unwanted status >>>>>, [exptd_st-status]::[%u-%d]",
            testcase_user_ctx->exptd_status,
            status));

        /* post semaphore */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_GSAMRDVR_SeriesSearchRetrieveResultsCallbck", "CoreDroidSemPost called"));
        CoreDroidSemPost();
    }
#if 0 /* disables BB: image crashes if enabled */
    /* destroy the result list */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "search retrieve rslt", 
        "SYSTEMUTIL_DLIST_Destroy, result_list:[0x%x]",
        result_list));
    sys_status = SYSTEMUTIL_DLIST_Destroy(result_list);
    if(sys_status != SYSTEMUTIL_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "search retrieve rslt", 
            "<<<<< SYSTEMUTIL_DLIST_Destroy FAILED >>>>>, sys_status:[0x%x]",
            sys_status));
    }
#endif
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMRDVR_SeriesSearchRetrieveResultsCallbck", 
        "Exit"));
}




/******************************************************************************
 * Function Name : Test_GSAMRDVR_SeriesSearchCloseCallbck  
 *
 * Description   : Callback function to search close api, test case validation 
 *                 flag is made true if configured status and callback status
 *                 are same.  
 *
 * Param         : [in] GSA_OPERATION_HANDLE op_handle
 *                 [in] GSA_SEARCH_CLOSE_STATUS status  
 *                 [in] GSA_USER_COOKIE user_ctx
 * 
 * Return        : none 
 *                  
 *****************************************************************************/
void Test_GSAMRDVR_SeriesSearchCloseCallbck(GSA_OPERATION_HANDLE search_handle,
                                GSA_SEARCH_CLOSE_STATUS status,
                                GSA_USER_COOKIE user_ctx)
{
    TEST_GSAMRDVR_USER_CTX_DATA * testcase_user_ctx;

    testcase_user_ctx = (TEST_GSAMRDVR_USER_CTX_DATA *)user_ctx;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMRDVR_SeriesSearchCloseCallbck", 
        "[expted_st-actual_st]::[%d-%d], search_handle:[0x%x] --Entry",
        testcase_user_ctx->exptd_status, status, 
        search_handle));

    switch(status)
    {
        case GSA_SEARCH_CLOSE_STATUS_UNDEF:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series close Callbck", "GSA_SEARCH_CLOSE_STATUS_UNDEF"));
        }
        break;

        case GSA_SEARCH_CLOSE_FAILED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series close Callbck", "GSA_SEARCH_CLOSE_FAILED"));
        }
        break;

        case GSA_SEARCH_CLOSE_SUCCESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series close Callbck", "GSA_SEARCH_CLOSE_SUCCESS"));
        }
        break;

        case GSA_SEARCH_CLOSE_STATUS_LAST_VALUE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series close Callbck", "GSA_SEARCH_CLOSE_STATUS_LAST_VALUE"));
        }
        break;

        default :
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Series close Callbck", "<<<<< default case >>>>>"));
        }
        break;  
    }

    if(status == (GSA_SEARCH_CLOSE_STATUS)testcase_user_ctx->exptd_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Series search close Callbck", 
            "<<<<<   search close SUCCESSFUL >>>>>"));

        f_test_gsamrdvr_search_close_flag = true;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Series search close Callbck", 
            "<<<<<  search close FAILED >>>>>" ));
    }

    /* post semaphore */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_GSAMRDVR_SeriesSearchCloseCallbck", "CoreDroidSemPost called"));
    CoreDroidSemPost();

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_GSAMRDVR_SeriesSearchCloseCallbck",
        " Exit " ));
}

/******************************************************************************
 * Function Name : Test_GSAMRDVR_CreateSysLocatorAndSetProp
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
static STATUS Test_GSAMRDVR_CreateSysLocatorAndSetProp( 
                                    SYSTEMLOCATOR_Protocol sys_loc_protocol,
                                    SYSTEMLOCATOR_Type sys_loc_type,
                                    SYSTEMLOCATOR_Handle *sys_loc_handle,
                                    SYSTEMLOCATOR_Propid sys_loc_prop_id,
                                    uint8_t *property_value)
{
    STATUS status = OK;
    SYSTEM_STATUS sys_status = SYSTEMLOCATOR_STATUS_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_GSAMRDVR_CreateSysLocatorAndSetProp",
        "sys_loc_protocol:[%d], sys_loc_type:[%d],\nsys_loc_prop_id:[0x%x], property_value:[%s] ------ Entry", 
        sys_loc_protocol, sys_loc_type, sys_loc_prop_id, &f_test_gsamrdvr_content_group_id[0]));

    do
    {
        sys_status = SYSTEMLOCATOR_CreateEmpty(sys_loc_protocol, 
                                                sys_loc_type, 
                                                sys_loc_handle);
        if(sys_status != SYSTEMLOCATOR_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_GSAMRDVR_CreateSysLocatorAndSetProp",
                "SYSTEMLOCATOR_CreateEmpty failed with sys_loc_handle:[0x%x], sys_status:[0x%x]", 
                *sys_loc_handle, sys_status));

            status = NOT_OK;
            break;
        }

        sys_status = SYSTEMLOCATOR_SetStringProperty(*sys_loc_handle, 
                                                    sys_loc_prop_id,
                                                    property_value);
        if(sys_status != SYSTEMLOCATOR_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_GSAMRDVR_CreateSysLocatorAndSetProp",
                "SYSTEMLOCATOR_SetStringProperty failed sys_status:[0x%x]", 
                sys_status));

            status = NOT_OK;
            break;
        }
    }
    while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_GSAMRDVR_CreateSysLocatorAndSetProp",
        "status:[%d]------ Exit", status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_GSAMRDVR_CreateAndSetParams
 *
 * Description   : Create parambag, configure the search  paramters and set paramater 
 to perfrom 
 *                 search operation with indx.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 * 
 * Return        :  STATUS, OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_GSAMRDVR_CreateAndSetParams(uint16_t indx,
								GSA_PARAMETER_BAG			*param_bag_handle,
								GSA_PARAMETER_BAG_PARAMETER	*param_bag,
								GSA_SEARCH_CONFIGURATIONS 	*search_cfg,
								GSA_SERVER_INFO_LIST      	*device_info, 
    							GSA_DVR_BOOKING_INFO_LIST 	*booking_list,
    							GSA_CONTENT_CLASSIFICATION_TYPE_LIST *classification_list,
    							SYSTEMSTRING_Handle			sys_str_handle,
    							SYSTEMSTRING_Handle			udn_handle_1,
								SYSTEMSTRING_Handle			udn_handle_2,
								SYSTEMSTRING_Handle			obj_handle)
{
	STATUS						status = NOT_OK;
	GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
	
	DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
		   "Test_GSAMRDVR_CreateAndSetParams",
		   "Entry--"));

	do
	{
		/* create param bag */
	    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	        "Test_GSAMRDVR_CreateAndSetParams", "GSA_PARAMMGR_API_ParameterBagCreate called"));
	    gsa_status = GSA_PARAMMGR_API_ParameterBagCreateEx(param_bag_handle, 
	                                                GSA_PARAMBAG_TYPE_REQUEST);
	    if(gsa_status != GSA_API_STATUS_OK)
	    {
	        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	            "Test_GSAMRDVR_CreateAndSetParams", 
	            "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
	            gsa_status));
	        
	        break;  
	    }       
	    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	        "Test_GSAMRDVR_CreateAndSetParams", 
	        "GSA_PARAMMGR_API_ParameterBagCreate, param_bag_handle:[0x%x]",
	        *param_bag_handle));  

#if 0 /* SR: not used so commented */       
        /* create system string */
        status = Test_GSAMRDVR_SysStrCreate(
                    g_test_gsamrdvr_search_ip_params[indx].search_str, 
                    &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_010", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%u]", 
                status));

            break;
        }
#endif 
	    
	    /* configure the search params */
	    search_cfg  = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
	    param_bag   = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsamrdvr_search_ip_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
	    if((search_cfg == NULL) || (param_bag == NULL))
	    {
	        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	            "GSAMRDVR_001", "<<<<< APIMalloc for search_cfg/param_cfg is NULL, FAILED >>>>>, [search_cfg][param_bag] - sizeof[%d][%d]", 
	            sizeof(GSA_SEARCH_CONFIGURATIONS),
	            sizeof(GSA_PARAMETER_BAG_PARAMETER))); 
	        break;
	    } 
	    memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
	    memset(param_bag, 0x00, (g_test_gsamrdvr_search_ip_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER)));

	    if (g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values > 0)
	    {
	        booking_list->booking_info_list = (GSA_DVR_BOOKING_INFO *)APIMalloc(g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values * sizeof(GSA_DVR_BOOKING_INFO));

	        if(booking_list->booking_info_list == NULL)
	        {
	            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	                "Test_GSAMRDVR_CreateAndSetParams", "<<<<< APIMalloc for booking_list.booking_info_list is NULL, FAILED >>>>>"));
	            break;  
	        }
	        memset(booking_list->booking_info_list, 0x00, (g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values * sizeof(GSA_DVR_BOOKING_INFO)));
	    }

	    if (g_test_gsamrdvr_search_ip_params[indx].cont_cl_type != GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF)
	    {
	        classification_list->content_classfication_list  = (GSA_CONTENT_CLASSIFICATION_TYPE_LIST *)APIMalloc(1 * sizeof(GSA_CONTENT_CLASSIFICATION_TYPE_LIST));

	        if(classification_list->content_classfication_list == NULL)
	        {
	            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	                "Test_GSAMRDVR_CreateAndSetParams", "<<<<< APIMalloc for classification_list.content_classfication_list is NULL, FAILED >>>>>"));
	            break;  
	        }
	        memset(classification_list->content_classfication_list, 0x00, (1 * sizeof(GSA_CONTENT_CLASSIFICATION_TYPE_LIST)));
	    }

	    /* set param bag */
	    status = Test_GSAMRDVR_SetSearchParams(indx, 
	                                        sys_str_handle,
	                                        search_cfg,
	                                        param_bag,
	                                        device_info,
	                                        booking_list,
	                                        classification_list,
	                                        udn_handle_1,
	                                        udn_handle_2,
	                                        obj_handle);        
	    if(status != OK)
	    {
	        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	            "Test_GSAMRDVR_CreateAndSetParams", 
	            "<<<<< Test parameter bag set param FAILED >>>>>, status:[%d]", 
	            status));

	        break;
	    }

	    /* set param value to search configuration */
	    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	        "Test_GSAMRDVR_CreateAndSetParams", 
	        "GSA_PARAMMGR_API_ParameterBagSetParameter called with param_bag_handle:[0x%x]", 
	        *param_bag_handle));
	    gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
	                    *param_bag_handle,
	                    param_bag,
	                    g_test_gsamrdvr_search_ip_params[indx].num_of_params);
	    
	    if(gsa_status != GSA_API_STATUS_OK)
	    {
	        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	            "Test_GSAMRDVR_CreateAndSetParams", 
	            "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
	            gsa_status));
	        status = NOT_OK;

	        break;
	    }
		status = OK;	
	}while(0);

	DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
			   "Test_GSAMRDVR_CreateAndSetParams",
			   "status = [%u] --Exit--",
			   status));
	return(status);
}

/******************************************************************************
 * Function Name : Test_GSAMRDVR_GroupContentSearch
 *
 * Description   : configure the search  paramters to perfrom 
 *                 search operation with indx.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER  *param_bag,
 * 
 * Return        :  STATUS, OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS Test_GSAMRDVR_GroupContentSearch(uint16_t indx,
                                SYSTEMSTRING_Handle udn_handle_1,
                                SYSTEMSTRING_Handle udn_handle_2,
                                SYSTEMSTRING_Handle obj_handle)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           group_param_bag_handle;
    GSA_PARAMETER_BAG_PARAMETER *group_param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *group_search_cfg = NULL;
    GSA_SERVER_INFO_LIST        group_device_info;
    GSA_DVR_BOOKING_INFO_LIST   group_booking_list;
    GSA_OPERATION_HANDLE        group_search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEM_STATUS               sys_status;
    GSA_USER_COOKIE             user_ctx;
    SYSTEMLOCATOR_Handle        group_handle = 0U;
    
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_GroupContentSearch", "--Entry"));

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_GSAMRDVR_GroupContentSearch", 
        "I/P params [indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id));

    //testcase_user_ctx = testcase_user_ctx; /* PC Lint 550 */
    /* Initialize the TC validation flags to default values */
    f_test_gsamrdvr_series_search_start_flag = false;
    f_test_gsamrdvr_series_search_retrieve_result_flag = false;
    f_test_gsamrdvr_series_search_close_flag = false;

    //f_test_gsamrdvr_series_signup = false;

    do
    {        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_001", 
            "Udn,ObjandDiscHndle udn_handle_1:[0x%x], udn_handle_2:[0x%x], \nobj_handle:[0x%x], f_test_gsamrdvr_discovery_handle:[%u]",
            udn_handle_1, udn_handle_2, obj_handle, f_test_gsamrdvr_discovery_handle));
    
    
        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "group content search",
            "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreateEx(
                                                    &group_param_bag_handle, 
                                                    GSA_PARAMBAG_TYPE_REQUEST);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "group content search", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            
            break;  
        }       
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "group_param_bag_handle", 
            "GSA_PARAMMGR_API_ParameterBagCreate, group_param_bag_handle:[0x%x]",
            group_param_bag_handle)); 

        status = Test_GSAMRDVR_CreateSysLocatorAndSetProp(
                                        SYSTEMLOCATOR_PROTOCOL_TVA,
                                        SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION,
                                        &group_handle, /* SR: need to destroy */
                                        SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID,
                                        &f_test_gsamrdvr_content_group_id[0]);
        if(status != OK)
        {
			break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "group_param_bag_handle", 
            "Test_GSAMRDVR_CreateSysLocatorAndSetProp, group_handle:[0x%x]",
            group_handle));

#if 0        /* configure the search params */
        group_search_cfg  = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        group_param_bag   = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(g_test_gsamrdvr_search_ip_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((group_search_cfg == NULL) || (group_param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_001", "<<<<< APIMalloc for search_cfg/param_cfg is NULL, FAILED >>>>>, [search_cfg][param_bag] - sizeof[%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER))); 
            break;
        } 
        memset(group_search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(group_param_bag, 0x00, (g_test_gsamrdvr_search_ip_params[indx].num_of_params * sizeof(GSA_PARAMETER_BAG_PARAMETER)));
#endif
        if (g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values > 0)
        {
            group_booking_list.booking_info_list = (GSA_DVR_BOOKING_INFO *)APIMalloc(g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values * sizeof(GSA_DVR_BOOKING_INFO));

            if(group_booking_list.booking_info_list == NULL)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMRDVR_001", "<<<<< APIMalloc for booking_list.booking_info_list is NULL, FAILED >>>>>"));
                break;  
            }
            memset(group_booking_list.booking_info_list, 0x00, (g_test_gsamrdvr_search_ip_params[indx].booking_info.nb_values * sizeof(GSA_DVR_BOOKING_INFO)));
        }

        status = Test_GSAMRDVR_SetSearchParamsForGrpChildEvents(indx,
                                                        group_search_cfg,
                                                        group_param_bag,
                                                        &group_device_info,
                                                        &group_booking_list,
                                                        udn_handle_1,
                                                        udn_handle_2,
                                                        obj_handle,
                                                        group_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSA_088", 
                "<<<<< Test_GSAMRDVR_SetSearchParamsForGrpChildEvents FAILED >>>>>, status:[%d]", 
                status));

            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "group_param_bag_handle", 
            "GSA_PARAMMGR_API_ParameterBagSetParameter called with param_bag_handle:[0x%x]", 
            group_param_bag_handle));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        group_param_bag_handle,
                        group_param_bag,
                        g_test_gsamrdvr_search_ip_params[indx].num_of_params);      
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "group_param_bag_handle", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                g_test_gsamrdvr_search_ip_params[indx].testcase_id;
        f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "group_param_bag_handle", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        group_param_bag_handle,
                        &group_search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSAMRDVR_SeriesSearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "group_param_bag_handle", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "group_param_bag_handle", "CoreDroidSemPend called on search start"));
        CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

        if( f_test_gsamrdvr_series_search_start_flag == false)
        {
            status = NOT_OK;
            /* exit from the main loop */
            break;

        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "group_param_bag_handle", "GSA_API_SearchStart, search_handle:[0x%x]", 
            group_search_handle));        

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "group_param_bag_handle", 
            "GSA_API_SearchGetResultCount called, search_handle:[0x%x]", 
            group_search_handle));
        gsa_status = GSA_API_SearchGetResultCount(group_search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "group_param_bag_handle", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "group_param_bag_handle", "series search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {     
            if(result_count >= TEST_GSAMRDVR_RESULTS_PER_PAGE)
            {
                result_count = TEST_GSAMRDVR_RESULTS_PER_PAGE;
            }

            /* user ctx for search retrieve result */
            f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                    g_test_gsamrdvr_search_ip_params[indx].testcase_id;
            f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_retrieve_callbk_st;
            f_test_gsamrdvr_tc_user_ctx.received_result_count = result_count; 
           
            user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "group_param_bag_handle", 
                "GSA_API_SearchRetrieveResults called, group_search_handle:[0x%x]", 
                group_search_handle));      
            gsa_status = GSA_API_SearchRetrieveResults(
                            group_search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMRDVR_SeriesSearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "group_param_bag_handle", 
                    "<<<<< search retrieve result FAILED >>>>>, group_search_handle:[0x%x], gsa_status:[0x%x]", 
                    group_search_handle,
                    gsa_status));
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "group_param_bag_handle", "CoreDroidSemPend dor search restrieval called"));   
            CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT); 

            if(f_test_gsamrdvr_series_search_retrieve_result_flag == false)
            {   
                status = NOT_OK;
                break;
            }   
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "group_param_bag_handle", "search get result count is ZERO"));
            f_test_gsamrdvr_series_search_retrieve_result_flag = true;
        }

        /* delete sys locator */
        sys_status = SYSTEMLOCATOR_Delete(group_handle);
        if(sys_status != SYSTEMLOCATOR_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "group content search", 
                "SYSTEMLOCATOR_Delete failed, sys_status:[0x%x]", sys_status));
        }
        else
        {
            group_handle= SYSTEMLOCATOR_NULL_HANDLE;
        }
        
         /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "group content search", "Test_GSAMRDVR_CloseAndDestroyHandles called"));        
        status = Test_GSAMRDVR_SeriesCloseAndDestroyHandles(indx,
                                                    SYSTEMSTRING_NULL_HANDLE,
                                                    SYSTEMSTRING_NULL_HANDLE,
                                                    SYSTEMSTRING_NULL_HANDLE,
                                                    group_search_handle,
                                                    group_param_bag_handle,
                                                    SYSTEMSTRING_NULL_HANDLE);
        if(status != OK)
        {
            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
            obj_handle = SYSTEMSTRING_NULL_HANDLE;
            group_search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
            group_param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy param bag if any system string api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "group content search", "Test_GSAMRDVR_SeriesCloseAndDestroyHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSAMRDVR_SeriesCloseAndDestroyHandles(indx,
                                                    SYSTEMSTRING_NULL_HANDLE,
                                                    SYSTEMSTRING_NULL_HANDLE,
                                                    SYSTEMSTRING_NULL_HANDLE,
                                                    group_search_handle,
                                                    group_param_bag_handle,
                                                    SYSTEMSTRING_NULL_HANDLE);

        if(group_handle != SYSTEMLOCATOR_NULL_HANDLE)
        {
            SYSTEMLOCATOR_Delete(group_handle);
        }
    }

    /* free allocated memory */
    if(group_search_cfg != NULL)
    {
        APIFree(group_search_cfg);
    }
    if(group_param_bag != NULL)
    {
        APIFree(group_param_bag);
    }
    if(group_booking_list.booking_info_list != NULL) 
    {
        APIFree(group_booking_list.booking_info_list);
    }

    /* test case validation */ 
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "group content search", 
            "[start-retrieve-close]flags:[%d-%d-%d], status:[%u]", 
            f_test_gsamrdvr_series_search_start_flag,
            f_test_gsamrdvr_series_search_retrieve_result_flag,
            f_test_gsamrdvr_series_search_close_flag,
            status));
    
        if( (f_test_gsamrdvr_series_search_start_flag == true) &&
            (f_test_gsamrdvr_series_search_retrieve_result_flag == true) &&
            (f_test_gsamrdvr_series_search_close_flag == true) &&
            (status == OK))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_GroupContentSearch", " <<<<< PASSED >>>>>"));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_GSAMRDVR_GroupContentSearch", "<<<<< FAILED >>>>>" ));
            status = NOT_OK;
        }
    
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "Test_GSAMRDVR_GroupContentSearch", 
            "status:[%u] --Exit" , status));
    
    return (status);
}


/******************************************************************************
 * Function Name : GSAMRDVR_001_SearchWithDiffFilters  
 *
 * Description   : This test case to provide search operation for different filter configurations
 *                 from TEST_GSAMRDVR_SEARCH_INPUT_PARAM_VALUES structure based on different indx
 *                 values.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsamrdvr_search_ip_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSAMRDVR_001_SearchWithDiffFilters(uint16_t indx)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    GSA_SERVER_INFO_LIST        device_info; 
    GSA_DVR_BOOKING_INFO_LIST   booking_list;
    SYSTEMSTRING_Handle         udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         obj_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_CONTENT_CLASSIFICATION_TYPE_LIST classification_list;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_001_SearchWithDiffFilters", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_001", "I/P params [indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        g_test_gsamrdvr_search_ip_params[indx].search_str));
    
    /* Initialize the TC validation flags to default values */
    f_test_gsamrdvr_search_start_flag = false;
    f_test_gsamrdvr_search_retrieve_result_flag = false;
    f_test_gsamrdvr_search_close_flag = false;
 
    do
    {   
        /* device discovery(get discovery handle) & browse(get object_id) */
        status = Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle(indx,
                                                        &udn_handle_1,
                                                        &udn_handle_2,
                                                        &obj_handle);                           
        if(status != OK)
        {
            break;
        }        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_001", 
            "Udn,ObjandDiscHndle udn_handle_1:[0x%x], udn_handle_2:[0x%x], \nobj_handle:[0x%x], f_test_gsamrdvr_discovery_handle:[%u]",
            udn_handle_1, udn_handle_2, obj_handle, f_test_gsamrdvr_discovery_handle));

	
		 /* Create parambag handle, configure search params and set parambag for search */
		 DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_001", 
                "<<<<< Test_GSAMRDVR_CreateAndSetParams called>>>>>, status:[%u]", 
                status));
		 status = Test_GSAMRDVR_CreateAndSetParams(indx,
											&param_bag_handle,
											param_bag,
											search_cfg,
											&device_info,
											&booking_list,
											&classification_list,
											sys_str_handle,
											udn_handle_1,
											udn_handle_2,
											obj_handle);

		if(status != OK)
        {
            break;
        }

        /* user ctx for search start */
        f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                g_test_gsamrdvr_search_ip_params[indx].testcase_id;
        f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_001", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSAMRDVR_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_001", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_001", "CoreDroidSemPend for search start called")); 
        CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

        /* If search has failed, no need to proceed further */
        if(f_test_gsamrdvr_search_start_flag == false)
        {   
            status = NOT_OK;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_001", "GSA_API_SearchStart, search_handle:[0x%x]", 
            search_handle));        

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_001", 
            "GSA_API_SearchGetResultCount called, search_handle:[0x%x]", 
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_001", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_001", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* on retrieve results server is giviing only 10 results. Server limitation */  
            if(result_count >= TEST_GSAMRDVR_RESULTS_PER_PAGE)
            {
                result_count = TEST_GSAMRDVR_RESULTS_PER_PAGE;
            }

            /* user ctx for search retrieve result */
            f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                    g_test_gsamrdvr_search_ip_params[indx].testcase_id;
            f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_retrieve_callbk_st;
            f_test_gsamrdvr_tc_user_ctx.received_result_count = result_count; 
            f_test_gsamrdvr_tc_user_ctx.sys_str_handle = sys_str_handle;
            
            user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
            
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_001", 
                "GSA_API_SearchRetrieveResults called, search_handle:[0x%x]", 
                search_handle));      
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMRDVR_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMRDVR_001", 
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
                "GSAMRDVR_001", "CoreDroidSemPend dor search restrieval called"));   
            CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);    

            /* If retrieve has failed, no need to proceed further */    
            if(f_test_gsamrdvr_search_retrieve_result_flag == false)
            {   
                status = NOT_OK;
                break;
            }
        }     
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_001", "search get result count is ZERO"));
            f_test_gsamrdvr_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_001", "Test_GSAMRDVR_CloseAndDestroyHandles called"));        
        status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle);
        if(status != OK)
        {
            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
            obj_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_001", "Test_GSAMRDVR_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle);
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
    if(classification_list.content_classfication_list != NULL)
    {
        APIFree(classification_list.content_classfication_list);
    }

    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMRDVR_001", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        f_test_gsamrdvr_search_start_flag,
        f_test_gsamrdvr_search_retrieve_result_flag,
        f_test_gsamrdvr_search_close_flag,
        status));

    if( (f_test_gsamrdvr_search_start_flag == true) &&
        (f_test_gsamrdvr_search_retrieve_result_flag == true) &&
        (f_test_gsamrdvr_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_001", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_001", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSAMRDVR_001_SearchWithDiffFilters", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : GSAMRDVR_010_SearchWithSeriesFilters  
 *
 * Description   : This test case to provide search operation for different filter configurations
 *                 from TEST_GSAMRDVR_SEARCH_INPUT_PARAM_VALUES structure based on different indx
 *                 values.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsamrdvr_search_ip_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSAMRDVR_010_SearchWithSeriesFilters(uint16_t indx)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    STATUS                      series_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    GSA_SERVER_INFO_LIST        device_info; 
    GSA_DVR_BOOKING_INFO_LIST   booking_list;
    SYSTEMSTRING_Handle         udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         obj_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_CONTENT_CLASSIFICATION_TYPE_LIST classification_list;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_010_SearchWithSeriesFilters", "--Entry"));
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_010", "I/P params [indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        g_test_gsamrdvr_search_ip_params[indx].search_str));
    
    /* Initialize the TC validation flags to default values */
    f_test_gsamrdvr_search_start_flag = false;
    f_test_gsamrdvr_search_retrieve_result_flag = false;
    f_test_gsamrdvr_search_close_flag = false;

    //f_test_gsamrdvr_series_signup = false;
    f_test_gsamrdvr_content_group_id_set = false;
    
    do
    {   
        /* device discovery(get discovery handle) & browse(get object_id) */
        status = Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle(indx,
                                                        &udn_handle_1,
                                                        &udn_handle_2,
                                                        &obj_handle);                           
        if(status != OK)
        {
            break;
        }        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_010", 
            "Udn,ObjandDiscHndle udn_handle_1:[0x%x], udn_handle_2:[0x%x], \nobj_handle:[0x%x], f_test_gsamrdvr_discovery_handle:[%u]",
            udn_handle_1, udn_handle_2, obj_handle, f_test_gsamrdvr_discovery_handle));


        /* create param bag */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_010", "GSA_PARAMMGR_API_ParameterBagCreate called"));
        gsa_status = GSA_PARAMMGR_API_ParameterBagCreateEx(&param_bag_handle, 
                                                    GSA_PARAMBAG_TYPE_REQUEST);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_010", 
                "<<<<< param bag create FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
			
			status = NOT_OK;
            break;  
        }       
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_010", 
            "GSA_PARAMMGR_API_ParameterBagCreate, param_bag_handle:[0x%x]",
            param_bag_handle));
#if 0 /* SR: not used so commented */       
        /* create system string */
        status = Test_GSAMRDVR_SysStrCreate(
                    g_test_gsamrdvr_search_ip_params[indx].search_str, 
                    &sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_010", 
                "<<<<< Test sys str create FAILED for sys_str_handle>>>>>, status:[%u]", 
                status));

            break;
        }
#endif      
        /* configure the search params */
        search_cfg  = (GSA_SEARCH_CONFIGURATIONS *)APIMalloc(sizeof(GSA_SEARCH_CONFIGURATIONS));
        param_bag   = (GSA_PARAMETER_BAG_PARAMETER *)APIMalloc(3 * sizeof(GSA_PARAMETER_BAG_PARAMETER));
        if((search_cfg == NULL) || (param_bag == NULL))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_010", "<<<<< APIMalloc for search_cfg/param_cfg is NULL, FAILED >>>>>, [search_cfg][param_bag] - sizeof[%d][%d]", 
                sizeof(GSA_SEARCH_CONFIGURATIONS),
                sizeof(GSA_PARAMETER_BAG_PARAMETER)));
            break; 
        } 
        memset(search_cfg, 0x00, sizeof(GSA_SEARCH_CONFIGURATIONS));
        memset(param_bag, 0x00, (3 * sizeof(GSA_PARAMETER_BAG_PARAMETER)));

        booking_list.booking_info_list = (GSA_DVR_BOOKING_INFO *)APIMalloc(1 * sizeof(GSA_DVR_BOOKING_INFO));

        if(booking_list.booking_info_list == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_010", "<<<<< APIMalloc for booking_list.booking_info_list is NULL, FAILED >>>>>"));
            break;  
        }
        memset(booking_list.booking_info_list, 0x00, (1 * sizeof(GSA_DVR_BOOKING_INFO)));

        /* set param bag */
        status = Test_GSAMRDVR_SetSearchParams(indx, 
                                            sys_str_handle,
                                            search_cfg,
                                            param_bag,
                                            &device_info,
                                            &booking_list,
                                            &classification_list,
                                            udn_handle_1,
                                            udn_handle_2,
                                            obj_handle);        
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_010", 
                "<<<<< Test parameter bag set param FAILED >>>>>, status:[%u]", 
                status));
			
			status = NOT_OK;
            break;
        }

        /* set param value to search configuration */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_010", 
            "GSA_PARAMMGR_API_ParameterBagSetParameter called with param_bag_handle:[0x%x]", 
            param_bag_handle));
        gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(
                        param_bag_handle,
                        param_bag,
                        g_test_gsamrdvr_search_ip_params[indx].num_of_params);
        
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_010", 
                "<<<<< search cfg param bag set FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }
    
        /* user ctx for search start */
        f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                g_test_gsamrdvr_search_ip_params[indx].testcase_id;
        f_test_gsamrdvr_tc_user_ctx.exptd_status = GSA_SEARCH_STATUS_COMPLETE;

        user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_010", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSAMRDVR_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_010", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_010", "CoreDroidSemPend called on SearchStart"));
        CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

        if(f_test_gsamrdvr_search_start_flag == false)
        {   
            status = NOT_OK;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_010", "GSA_API_SearchStart, search_handle:[0x%x]", 
            search_handle));        

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_010", 
            "GSA_API_SearchGetResultCount called, search_handle:[0x%x]", 
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_010", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_010", "search get result count, result_count:[%u]", 
            result_count));

        if(result_count > 0)
        {
            /* on retrieve results server is giviing only 10 results. Server limitation */  
            if(result_count >= TEST_GSAMRDVR_RESULTS_PER_PAGE)
            {
                result_count = TEST_GSAMRDVR_RESULTS_PER_PAGE;
            }

            /* user ctx for search retrieve result */
            f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                    g_test_gsamrdvr_search_ip_params[indx].testcase_id;
            f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_retrieve_callbk_st;
            f_test_gsamrdvr_tc_user_ctx.received_result_count = result_count; 
            f_test_gsamrdvr_tc_user_ctx.sys_str_handle = sys_str_handle;
            
            user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
            
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_010", 
                "GSA_API_SearchRetrieveResults called, search_handle:[0x%x]", 
                search_handle));      
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMRDVR_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMRDVR_010", 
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
                "GSAMRDVR_010", "CoreDroidSemPend dor search restrieval called"));   
            CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);    

            /* If retrieve has failed, no need to proceed further */    
            if(f_test_gsamrdvr_search_retrieve_result_flag == false)
            {   
                status = NOT_OK;
                break;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_010", "search get result count is ZERO"));
            
            f_test_gsamrdvr_search_retrieve_result_flag = true;
            series_status = OK;
        }

        if(f_test_gsamrdvr_content_group_id_set == true)
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_010", "Test_GSAMRDVR_GroupContentSearch called"));
             
            series_status = Test_GSAMRDVR_GroupContentSearch(indx,
                                                            udn_handle_1,
                                                            udn_handle_2,
                                                            obj_handle);
            if(series_status != OK)
            {

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMRDVR_010",
                    "Test_GSAMRDVR_GroupContentSearch FAILED. series_status = [%u]",
                    series_status));
                status = NOT_OK;
                break;
            }
        }
        else 
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMRDVR_010",
                    "f_test_gsamrdvr_content_group_id_set is not set"));
            series_status = NOT_OK;
            break;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_010", "Test_GSAMRDVR_CloseAndDestroyHandles called"));        
        status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle);
        if(status != OK)
        {
            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    //f_test_gsamrdvr_series_signup = false;
    
    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_010", "Test_GSAMRDVR_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle);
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
        "GSAMRDVR_010", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d],series_status:[%u], status:[%u]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        f_test_gsamrdvr_search_start_flag,
        f_test_gsamrdvr_search_retrieve_result_flag,
        f_test_gsamrdvr_search_close_flag,
        series_status,
        status));

    if( (f_test_gsamrdvr_search_start_flag == true) &&
        (f_test_gsamrdvr_search_retrieve_result_flag == true) &&
        (f_test_gsamrdvr_search_close_flag == true) &&
        (series_status == OK) &&
        (status == OK)
        )
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_010", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_010", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSAMRDVR_010_SearchWithSeriesFilters", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : GSAMRDVR_069_SearchWithSameUDN 
 *
 * Description   : This test case to provide search operation for different filter configurations
 *                 from TEST_GSAMRDVR_SEARCH_INPUT_PARAM_VALUES structure based on different indx
 *                 values.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsamrdvr_search_ip_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSAMRDVR_069_SearchWithSameUDN(uint16_t indx)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    GSA_SERVER_INFO_LIST        device_info; 
    GSA_DVR_BOOKING_INFO_LIST   booking_list;
    static SYSTEMSTRING_Handle  udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    static SYSTEMSTRING_Handle  udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
    static SYSTEMSTRING_Handle  obj_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_CONTENT_CLASSIFICATION_TYPE_LIST classification_list;   
    static uint8_t                  udn_count = 1;  


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_069_SearchWithSameUDN", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_069", "I/P params [indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        g_test_gsamrdvr_search_ip_params[indx].search_str));
    
    /* Initialize the TC validation flags to default values */
    f_test_gsamrdvr_search_start_flag = false;
    f_test_gsamrdvr_search_retrieve_result_flag = false;
    f_test_gsamrdvr_search_close_flag = false;

    do
    {   
    	/* device discovery and browsing to be done for first UDN */
        if( udn_count == 1)
        {
            /* device discovery(get discovery handle) & browse(get object_id) */
            status = Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle(indx,
                                                            &udn_handle_1,
                                                            &udn_handle_2,
                                                            &obj_handle);                           
            if(status != OK)
            {
                break;
            }        
        }   

         DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_069", 
                "Udn,ObjandDiscHndle udn_handle_1:[0x%x], udn_handle_2:[0x%x], \nobj_handle:[0x%x], f_test_gsamrdvr_discovery_handle:[%u]",
                udn_handle_1, udn_handle_2, obj_handle, f_test_gsamrdvr_discovery_handle));

		/* Create parambag handle, configure search params and set parambag for search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_069", 
                "<<<<< Test_GSAMRDVR_CreateAndSetParams called>>>>>, status:[%u]", 
                status));
		 status = Test_GSAMRDVR_CreateAndSetParams(indx,
											&param_bag_handle,
											param_bag,
											search_cfg,
											&device_info,
											&booking_list,
											&classification_list,
											sys_str_handle,
											udn_handle_1,
											udn_handle_2,
											obj_handle);

		if(status != OK)
        {
            break;
        }
    
        /* user ctx for search start */
        f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                g_test_gsamrdvr_search_ip_params[indx].testcase_id;
        f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_069", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSAMRDVR_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_069", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_069", "CoreDroidSemPend for search start called"));
        CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

        if(f_test_gsamrdvr_search_start_flag == false)
        {   
            status = NOT_OK;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_069", "GSA_API_SearchStart, search_handle:[0x%x]", 
            search_handle));        

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_069", 
            "GSA_API_SearchGetResultCount called, search_handle:[0x%x]", 
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_069", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_069", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* on retrieve results server is giviing only 10 results. Server limitation */  
            if(result_count >= TEST_GSAMRDVR_RESULTS_PER_PAGE)
            {
                result_count = TEST_GSAMRDVR_RESULTS_PER_PAGE;
            }

            /* user ctx for search retrieve result */
            f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                    g_test_gsamrdvr_search_ip_params[indx].testcase_id;
            f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_retrieve_callbk_st;
            f_test_gsamrdvr_tc_user_ctx.received_result_count = result_count; 
            f_test_gsamrdvr_tc_user_ctx.sys_str_handle = sys_str_handle;
            
            user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
            
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_069", 
                "GSA_API_SearchRetrieveResults called, search_handle:[0x%x]", 
                search_handle));      
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMRDVR_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMRDVR_069", 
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
                "GSAMRDVR_069", "CoreDroidSemPend dor search restrieval called"));   
            CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);    

            /* If retrieve has failed, no need to proceed further */    
            if(f_test_gsamrdvr_search_retrieve_result_flag == false)
            {   
                status = NOT_OK;
                break;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_069", "search get result count is ZERO"));
            f_test_gsamrdvr_search_retrieve_result_flag = true;
        }

            /* If udn_count is less than 10 then DON'T destroy udn and object handles */
        if(udn_count < 10)
        {
            /* destroy and close all handles */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_069", "Test_GSAMRDVR_CloseAndDestroyHandles called"));        
            status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                        sys_str_handle,
                                                        SYSTEMSTRING_NULL_HANDLE,
                                                        SYSTEMSTRING_NULL_HANDLE,
                                                        search_handle,
                                                        param_bag_handle,
                                                        SYSTEMSTRING_NULL_HANDLE);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMRDVR_069", 
                    "<<<<< Test_GSAMRDVR_CloseAndDestroyHandles FAILED >>>>>, status:[%u]", 
                    status));

                break;
            }
            else
            {
                /* making sys str handle to NULL after destroy */
                sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
                search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
                param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
            }
        }   

        /* If udn_count is equal to 10 then destroy udn and object handles */
        if(udn_count == 10)
        {
            
            /* destroy and close all handles */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_069", "Test_GSAMRDVR_CloseAndDestroyHandles called"));        
            status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                        sys_str_handle,
                                                        udn_handle_1,
                                                        udn_handle_2,
                                                        search_handle,
                                                        param_bag_handle,
                                                        obj_handle);
            
            if(status != OK)
            {
                break;
            }
            else
            {
                /* making sys str handle to NULL after destroy */
                sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
                udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
                udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
                obj_handle = SYSTEMSTRING_NULL_HANDLE;
                search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
                param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
            }
        }   

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_069", "Test_GSAMRDVR_CloseAndDestroyHandles called - becoz of incorrect behaviour"));

        /* If udn_count is less than 10 then DON'T destroy udn and object handles */
        if(udn_count < 10)
        {
            destroy_status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                        sys_str_handle,
                                                        SYSTEMSTRING_NULL_HANDLE,
                                                        SYSTEMSTRING_NULL_HANDLE,
                                                        search_handle,
                                                        param_bag_handle,
                                                        SYSTEMSTRING_NULL_HANDLE);
        }

        /* If udn_count is equal to 10 then destroy udn and object handles */
        if(udn_count == 10)
        {
            
            destroy_status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                        sys_str_handle,
                                                        udn_handle_1,
                                                        udn_handle_2,
                                                        search_handle,
                                                        param_bag_handle,
                                                        obj_handle);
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
    if(classification_list.content_classfication_list != NULL)
    {
        APIFree(classification_list.content_classfication_list);
    }

    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMRDVR_069", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        f_test_gsamrdvr_search_start_flag,
        f_test_gsamrdvr_search_retrieve_result_flag,
        f_test_gsamrdvr_search_close_flag,
        status));

    if( (f_test_gsamrdvr_search_start_flag == true) &&
        (f_test_gsamrdvr_search_retrieve_result_flag == true) &&
        (f_test_gsamrdvr_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_069", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_069", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
        status = NOT_OK;
    }

    udn_count++;

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSAMRDVR_069_SearchWithSameUDN", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSAMRDVR_092_SearchTillLastPgPlusExtraNextPg 
 *
 * Description   : This test case to provide search operation for different filter configurations
 *                 from TEST_GSAMRDVR_SEARCH_INPUT_PARAM_VALUES structure based on different indx
 *                 values.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsamrdvr_search_ip_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSAMRDVR_092_SearchTillLastPgPlusExtraNextPg(uint16_t indx)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    GSA_SERVER_INFO_LIST        device_info; 
    GSA_DVR_BOOKING_INFO_LIST   booking_list;
    SYSTEMSTRING_Handle         udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         obj_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_CONTENT_CLASSIFICATION_TYPE_LIST classification_list;
    int16_t                     count = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_092_SearchTillLastPgPlusExtraNextPg", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_092", "I/P params [indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        g_test_gsamrdvr_search_ip_params[indx].search_str));
    
    /* Initialize the TC validation flags to default values */
    f_test_gsamrdvr_search_start_flag = false;
    f_test_gsamrdvr_search_retrieve_result_flag = false;
    f_test_gsamrdvr_search_close_flag = false;

    
    do
    {   
        /* device discovery(get discovery handle) & browse(get object_id) */
        status = Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle(indx,
                                                        &udn_handle_1,
                                                        &udn_handle_2,
                                                        &obj_handle);                           
        if(status != OK)
        {
            break;
        }    
		
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_092", 
            "Udn,ObjandDiscHndle udn_handle_1:[0x%x], udn_handle_2:[0x%x], \nobj_handle:[0x%x], f_test_gsamrdvr_discovery_handle:[%u]",
            udn_handle_1, udn_handle_2, obj_handle, f_test_gsamrdvr_discovery_handle));

		/* Create parambag handle, configure search params and set parambag for search */
	    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	                "GSAMRDVR_092", 
	                "<<<<< Test_GSAMRDVR_CreateAndSetParams called>>>>>, status:[%u]", 
	                status));
		status = Test_GSAMRDVR_CreateAndSetParams(indx,
											&param_bag_handle,
											param_bag,
											search_cfg,
											&device_info,
											&booking_list,
											&classification_list,
											sys_str_handle,
											udn_handle_1,
											udn_handle_2,
											obj_handle);

		if(status != OK)
        {
            break;
        }
    
        /* user ctx for search start */
        f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                g_test_gsamrdvr_search_ip_params[indx].testcase_id;
        f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_092", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSAMRDVR_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_092", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_092", "CoreDroidSemPend for search start called"));
        CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

        if(f_test_gsamrdvr_search_start_flag == false)
        {   
            status = NOT_OK;
            /* exit from the main loop */
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_092", "GSA_API_SearchStart, search_handle:[0x%x]", 
            search_handle));        

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_092", 
            "GSA_API_SearchGetResultCount called, search_handle:[0x%x]", 
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_092", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_092", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            count = result_count;       
            if ( count >= TEST_GSAMRDVR_RESULTS_PER_PAGE)
            {
                /* here go for NEXT Pg till end page is retrieved */
                do
                {
                     /* user ctx for search retrieve result */
                    f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                            g_test_gsamrdvr_search_ip_params[indx].testcase_id;
                    f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                            (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_retrieve_callbk_st;
                    f_test_gsamrdvr_tc_user_ctx.received_result_count = TEST_GSAMRDVR_RESULTS_PER_PAGE; 
                    f_test_gsamrdvr_tc_user_ctx.sys_str_handle = sys_str_handle;
                   
                    user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;

                     /* reset the flag to false on every new retrieval */
                    f_test_gsamrdvr_search_retrieve_result_flag = false;
                
                    /* search retrieve results */
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSAMRDVR_092", 
                        "GSA_API_SearchRetrieveResults called, search_handle:[0x%x]", 
                        search_handle));      
                    gsa_status = GSA_API_SearchRetrieveResults(
                                    search_handle, 
                                    TEST_GSAMRDVR_RESULTS_PER_PAGE, 
                                    GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                    (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMRDVR_SearchRetrieveResultsCallbck, 
                                    user_ctx);
                    if(gsa_status != GSA_API_STATUS_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "GSAMRDVR_092", 
                            "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                            search_handle,
                            gsa_status));
                        
                        status = NOT_OK;
                        /* exit from the main loop */
                        break;
                    }

                    /* pend till search retrieve result callback is called OR 
                     * till set timeout value 
                     */
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSAMRDVR_092", "CoreDroidSemPend called"));   
                    CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

                    if (f_test_gsamrdvr_search_retrieve_result_flag == false)
                    {
                        /* exit from the retrieval loop */
                        break;
                    }
                    
                }while((count = count-TEST_GSAMRDVR_RESULTS_PER_PAGE) >= TEST_GSAMRDVR_RESULTS_PER_PAGE);

                if(f_test_gsamrdvr_search_retrieve_result_flag == false)
                {   
                    status = NOT_OK;
                    break;
                }
            }
            /* retrieve results for count less than TEST_GSAMRDVR_RESULTS_PER_PAGE */
            if(count > 0)
            {
                /* Here go for next page retrieval when result count is greater than zero
                 to reach the last page */
                /* user ctx for search retrieve result */
                f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                        g_test_gsamrdvr_search_ip_params[indx].testcase_id;
                f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                        (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_retrieve_callbk_st;
                f_test_gsamrdvr_tc_user_ctx.received_result_count = count; 
                f_test_gsamrdvr_tc_user_ctx.sys_str_handle = sys_str_handle;
               
                user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;

                /* reset the flag to false on every new retrieval */
                f_test_gsamrdvr_search_retrieve_result_flag = false;
            
                /* search retrieve results */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMRDVR_092", 
                    "GSA_API_SearchRetrieveResults called, search_handle:[0x%x]", 
                    search_handle));      
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                TEST_GSAMRDVR_RESULTS_PER_PAGE, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMRDVR_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSAMRDVR_092", 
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
                    "GSAMRDVR_092", "CoreDroidSemPend called"));   
                CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);
                
                if (f_test_gsamrdvr_search_retrieve_result_flag == false)
                {
                    status = NOT_OK;
                    /* exit from the main loop */
                    break;
                }
            }

            /* Here go for next page retrieval when on last page. One more extra page retrieval */
            /* user ctx for search retrieve result */
            f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                    g_test_gsamrdvr_search_ip_params[indx].testcase_id;
            f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_retrieve_callbk_st;
            f_test_gsamrdvr_tc_user_ctx.received_result_count = 0; 
            f_test_gsamrdvr_tc_user_ctx.sys_str_handle = sys_str_handle;
           
            user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;

            /* reset the flag to false on every new retrieval */
            f_test_gsamrdvr_search_retrieve_result_flag = false;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_092", 
                "GSA_API_SearchRetrieveResults called, search_handle:[0x%x]", 
                search_handle));      
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            TEST_GSAMRDVR_RESULTS_PER_PAGE, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMRDVR_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMRDVR_092", 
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
                "GSAMRDVR_092", "CoreDroidSemPend called"));   
            CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

            if(f_test_gsamrdvr_search_retrieve_result_flag == false)
            {   
                status = NOT_OK;
                /* exit from the main loop */
                break;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_092", "search get result count is ZERO"));
            f_test_gsamrdvr_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_092", "Test_GSAMRDVR_CloseAndDestroyHandles called"));        
        status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle);
        if(status != OK)
        {
            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
            obj_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_092", "Test_GSAMRDVR_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle);
  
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
    if(classification_list.content_classfication_list != NULL)
    {
        APIFree(classification_list.content_classfication_list);
    }

    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMRDVR_092", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        f_test_gsamrdvr_search_start_flag,
        f_test_gsamrdvr_search_retrieve_result_flag,
        f_test_gsamrdvr_search_close_flag,
        status));

    if( (f_test_gsamrdvr_search_start_flag == true) &&
        (f_test_gsamrdvr_search_retrieve_result_flag == true) &&
        (f_test_gsamrdvr_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_092", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_092", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSAMRDVR_092_SearchTillLastPgPlusExtraNextPg", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : GSAMRDVR_093_SearchWithPrevPageRetrvOnFirstPage  
 *
 * Description   : This test case to provide search operation for different filter configurations
 *                 from TEST_GSAMRDVR_SEARCH_INPUT_PARAM_VALUES structure based on different indx
 *                 values.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsamrdvr_search_ip_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSAMRDVR_093_SearchWithPrevPageRetrvOnFirstPage(uint16_t indx)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    GSA_SERVER_INFO_LIST        device_info; 
    GSA_DVR_BOOKING_INFO_LIST   booking_list;
    SYSTEMSTRING_Handle         udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         obj_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_CONTENT_CLASSIFICATION_TYPE_LIST classification_list;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_093_SearchWithPrevPageRetrvOnFirstPage", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_093", "I/P params [indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        g_test_gsamrdvr_search_ip_params[indx].search_str));
    
    /* Initialize the TC validation flags to default values */
    f_test_gsamrdvr_search_start_flag = false;
    f_test_gsamrdvr_search_retrieve_result_flag = false;
    f_test_gsamrdvr_search_close_flag = false;

    
    do
    {   
        /* device discovery(get discovery handle) & browse(get object_id) */
        status = Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle(indx,
                                                        &udn_handle_1,
                                                        &udn_handle_2,
                                                        &obj_handle);                           
        if(status != OK)
        {
            break;
        }        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_093", 
            "Udn,ObjandDiscHndle udn_handle_1:[0x%x], udn_handle_2:[0x%x], \nobj_handle:[0x%x], f_test_gsamrdvr_discovery_handle:[%u]",
            udn_handle_1, udn_handle_2, obj_handle, f_test_gsamrdvr_discovery_handle));

		/* Create parambag handle, configure search params and set parambag for search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_093", 
                "<<<<< Test_GSAMRDVR_CreateAndSetParams called>>>>>, status:[%u]", 
                status));
		 status = Test_GSAMRDVR_CreateAndSetParams(indx,
											&param_bag_handle,
											param_bag,
											search_cfg,
											&device_info,
											&booking_list,
											&classification_list,
											sys_str_handle,
											udn_handle_1,
											udn_handle_2,
											obj_handle);

		if(status != OK)
        {
            break;
        }
    
        /* user ctx for search start */
        f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                g_test_gsamrdvr_search_ip_params[indx].testcase_id;
        f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_093", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSAMRDVR_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_093", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_093", "CoreDroidSemPend for search start called"));
        CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

        if(f_test_gsamrdvr_search_start_flag == false)
        {   
            status = NOT_OK;
            /* exit from the main loop */
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_093", "GSA_API_SearchStart, search_handle:[0x%x]", 
            search_handle));        

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_093", 
            "GSA_API_SearchGetResultCount called, search_handle:[0x%x]", 
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_093", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_093", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* Go for PREV page retrieval when on first page */
            /* user ctx for search retrieve result */
            f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                    g_test_gsamrdvr_search_ip_params[indx].testcase_id;
            f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_retrieve_callbk_st;
            f_test_gsamrdvr_tc_user_ctx.received_result_count = 0;
            f_test_gsamrdvr_tc_user_ctx.sys_str_handle = sys_str_handle;
           
            user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_093", 
                "GSA_API_SearchRetrieveResults called, search_handle:[0x%x]", 
                search_handle));      
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            TEST_GSAMRDVR_RESULTS_PER_PAGE, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMRDVR_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMRDVR_093", 
                    "<<<<< search retrieve result FAILED >>>>>, search_handle:[0x%x], gsa_status:[0x%x]", 
                    search_handle,
                    gsa_status));
                
                f_test_gsamrdvr_search_retrieve_result_flag = false;
                status = NOT_OK;

                break;
            }

            /* pend till search retrieve result callback is called OR 
             * till set timeout value 
             */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_093", "CoreDroidSemPend called"));   
            CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);
            if (f_test_gsamrdvr_search_retrieve_result_flag == false)
            {
                status = NOT_OK;
                /* exit from the main loop */
                break;
            }       
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_093", "search get result count is ZERO"));
            f_test_gsamrdvr_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_093", "Test_GSAMRDVR_CloseAndDestroyHandles called"));        
        status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle);
        if(status != OK)
        {
            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
            obj_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_093", "Test_GSAMRDVR_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle);   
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
    if(classification_list.content_classfication_list != NULL)
    {
        APIFree(classification_list.content_classfication_list);
    }

    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMRDVR_093", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        f_test_gsamrdvr_search_start_flag,
        f_test_gsamrdvr_search_retrieve_result_flag,
        f_test_gsamrdvr_search_close_flag,
        status));

    if( (f_test_gsamrdvr_search_start_flag == true) &&
        (f_test_gsamrdvr_search_retrieve_result_flag == true) &&
        (f_test_gsamrdvr_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_093", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_093", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSAMRDVR_093_SearchWithPrevPageRetrvOnFirstPage", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}



/******************************************************************************
 * Function Name : GSAMRDVR_094_SearchTillLastPgAndBackToFirstPg 
 *
 * Description   : This test case to provide search operation for different filter configurations
 *                 from TEST_GSAMRDVR_SEARCH_INPUT_PARAM_VALUES structure based on different indx
 *                 values.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsamrdvr_search_ip_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSAMRDVR_094_SearchTillLastPgAndBackToFirstPg(uint16_t indx)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    GSA_SERVER_INFO_LIST        device_info; 
    GSA_DVR_BOOKING_INFO_LIST   booking_list;
    SYSTEMSTRING_Handle         udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         obj_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_CONTENT_CLASSIFICATION_TYPE_LIST classification_list;
    int16_t                     count = 0;
    uint32_t                    page_count = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_094_SearchTillLastPgAndBackToFirstPg", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_094", "I/P params [indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        g_test_gsamrdvr_search_ip_params[indx].search_str));
    
    /* Initialize the TC validation flags to default values */
    f_test_gsamrdvr_search_start_flag = false;
    f_test_gsamrdvr_search_retrieve_result_flag = false;
    f_test_gsamrdvr_search_close_flag = false;  
    do
    {   
        /* device discovery(get discovery handle) & browse(get object_id) */
        status = Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle(indx,
                                                        &udn_handle_1,
                                                        &udn_handle_2,
                                                        &obj_handle);                           
        if(status != OK)
        {
            break;
        }        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_094", 
            "Udn,ObjandDiscHndle udn_handle_1:[0x%x], udn_handle_2:[0x%x], \nobj_handle:[0x%x], f_test_gsamrdvr_discovery_handle:[%u]",
            udn_handle_1, udn_handle_2, obj_handle, f_test_gsamrdvr_discovery_handle));

	   /* Create parambag handle, configure search params and set parambag for search */
       DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_094", 
                "<<<<< Test_GSAMRDVR_CreateAndSetParams called>>>>>, status:[%u]", 
                status));
	   status = Test_GSAMRDVR_CreateAndSetParams(indx,
										&param_bag_handle,
										param_bag,
										search_cfg,
										&device_info,
										&booking_list,
										&classification_list,
										sys_str_handle,
										udn_handle_1,
										udn_handle_2,
										obj_handle);

		if(status != OK)
        {
            break;
        }
    
        /* user ctx for search start */
        f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                g_test_gsamrdvr_search_ip_params[indx].testcase_id;
        f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_094", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSAMRDVR_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_094", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_094", "CoreDroidSemPend for search start called"));
        CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

        if(f_test_gsamrdvr_search_start_flag == false)
        {   
            status = NOT_OK;
            /* exit from the main loop */
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_094", "GSA_API_SearchStart, search_handle:[0x%x]", 
            search_handle));        

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_094", 
            "GSA_API_SearchGetResultCount called, search_handle:[0x%x]", 
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_094", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_094", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            count = result_count;         
            if (count >= TEST_GSAMRDVR_RESULTS_PER_PAGE)
            {
                /* here go for NEXT Pg till lastpage count is less than 
                TEST_GSAMRDVR_RESULTS_PER_PAGE */
                do
                {  
                     /* user ctx for search retrieve result */
                    f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                            g_test_gsamrdvr_search_ip_params[indx].testcase_id;
                    f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                            (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_retrieve_callbk_st;
                    f_test_gsamrdvr_tc_user_ctx.received_result_count = TEST_GSAMRDVR_RESULTS_PER_PAGE;
                    f_test_gsamrdvr_tc_user_ctx.sys_str_handle = sys_str_handle;
                   
                    user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;

                    /* reset the flag to false on every new retrieval */
                    f_test_gsamrdvr_search_retrieve_result_flag = false;
                
                    /* search retrieve results */
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSAMRDVR_094", 
                        "GSA_API_SearchRetrieveResults called, search_handle:[0x%x]", 
                        search_handle));      
                    gsa_status = GSA_API_SearchRetrieveResults(
                                    search_handle, 
                                    TEST_GSAMRDVR_RESULTS_PER_PAGE, 
                                    GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                    (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMRDVR_SearchRetrieveResultsCallbck, 
                                    user_ctx);
                    if(gsa_status != GSA_API_STATUS_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "GSAMRDVR_094", 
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
                        "GSAMRDVR_094", "CoreDroidSemPend called"));   
                    CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

                    if (f_test_gsamrdvr_search_retrieve_result_flag == false)
                    {
                        /* exit from retrieval loop */
                        break;
                    }
                    page_count++;
                }while((count = count-TEST_GSAMRDVR_RESULTS_PER_PAGE) >= TEST_GSAMRDVR_RESULTS_PER_PAGE);

                if (f_test_gsamrdvr_search_retrieve_result_flag == false)
                {
                    status = NOT_OK;
                    /* exit from the main loop */
                    break;
                }           
            }
            
            if(count > 0)
            {
                /* user ctx for search retrieve result */
                f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                        g_test_gsamrdvr_search_ip_params[indx].testcase_id;
                f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                        (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_retrieve_callbk_st;
                f_test_gsamrdvr_tc_user_ctx.received_result_count = count;  
                f_test_gsamrdvr_tc_user_ctx.sys_str_handle = sys_str_handle;
               
                user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;

                /* reset the flag to false on every new retrieval */
                f_test_gsamrdvr_search_retrieve_result_flag = false;
            
                /* search retrieve results */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMRDVR_094", 
                    "GSA_API_SearchRetrieveResults called, search_handle:[0x%x]", 
                    search_handle));      
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                TEST_GSAMRDVR_RESULTS_PER_PAGE, 
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMRDVR_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSAMRDVR_094", 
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
                    "GSAMRDVR_094", "CoreDroidSemPend called"));   
                CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

                if (f_test_gsamrdvr_search_retrieve_result_flag == false)
                {
                    status = NOT_OK;
                    /* exit from the main loop */
                    break;
                }
                page_count++;
            }
            
            while( page_count > 1)
            {
                /* user ctx for search retrieve result */
                f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                        g_test_gsamrdvr_search_ip_params[indx].testcase_id;
                f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                        (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_retrieve_callbk_st;
                f_test_gsamrdvr_tc_user_ctx.received_result_count = TEST_GSAMRDVR_RESULTS_PER_PAGE; 
                f_test_gsamrdvr_tc_user_ctx.sys_str_handle = sys_str_handle;

                /* reset the flag to false on every new retrieval */
                f_test_gsamrdvr_search_retrieve_result_flag = false;
               
                user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
            
                /* search retrieve results */
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMRDVR_094", 
                    "GSA_API_SearchRetrieveResults called, search_handle:[0x%x]", 
                    search_handle));      
                gsa_status = GSA_API_SearchRetrieveResults(
                                search_handle, 
                                TEST_GSAMRDVR_RESULTS_PER_PAGE,
                                GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV,
                                (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMRDVR_SearchRetrieveResultsCallbck, 
                                user_ctx);
                if(gsa_status != GSA_API_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSAMRDVR_094", 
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
                    "GSAMRDVR_094", "CoreDroidSemPend called"));   
                CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT); 
                if (f_test_gsamrdvr_search_retrieve_result_flag == false)
                {
                    /* exit from retrieval loop */
                    break;
                }

                page_count--;
            }

            if (f_test_gsamrdvr_search_retrieve_result_flag == false)
            {
                status = NOT_OK;
                /* exit from the main loop */
                break;
            }           
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_094", "search get result count is ZERO"));
            f_test_gsamrdvr_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_094", "Test_GSAMRDVR_CloseAndDestroyHandles called"));        
        status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle);
        if(status != OK)
        {      
            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
            obj_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_094", "Test_GSAMRDVR_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle); 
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
    if(classification_list.content_classfication_list != NULL)
    {
        APIFree(classification_list.content_classfication_list);
    }

    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMRDVR_094", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        f_test_gsamrdvr_search_start_flag,
        f_test_gsamrdvr_search_retrieve_result_flag,
        f_test_gsamrdvr_search_close_flag,
        status));

    if( (f_test_gsamrdvr_search_start_flag == true) &&
        (f_test_gsamrdvr_search_retrieve_result_flag == true) &&
        (f_test_gsamrdvr_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_094", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_094", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSAMRDVR_094_SearchTillLastPgAndBackToFirstPg", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}



/******************************************************************************
 * Function Name : GSAMRDVR_095_SearchWithRetrCnt5  
 *
 * Description   : This test case to provide search operation for different filter configurations
 *                 from TEST_GSAMRDVR_SEARCH_INPUT_PARAM_VALUES structure based on different indx
 *                 values.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsamrdvr_search_ip_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSAMRDVR_095_SearchWithRetrCnt5(uint16_t indx)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    GSA_SERVER_INFO_LIST        device_info; 
    GSA_DVR_BOOKING_INFO_LIST   booking_list;
    SYSTEMSTRING_Handle         udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         obj_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_CONTENT_CLASSIFICATION_TYPE_LIST classification_list;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_095_SearchWithRetrCnt5", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_095", "I/P params [indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        g_test_gsamrdvr_search_ip_params[indx].search_str));
    
    /* Initialize the TC validation flags to default values */
    f_test_gsamrdvr_search_start_flag = false;
    f_test_gsamrdvr_search_retrieve_result_flag = false;
    f_test_gsamrdvr_search_close_flag = false;

    
    do
    {   
        /* device discovery(get discovery handle) & browse(get object_id) */
        status = Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle(indx,
                                                        &udn_handle_1,
                                                        &udn_handle_2,
                                                        &obj_handle);                           
        if(status != OK)
        {
            break;
        }        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_095", 
            "Udn,ObjandDiscHndle udn_handle_1:[0x%x], udn_handle_2:[0x%x], \nobj_handle:[0x%x], f_test_gsamrdvr_discovery_handle:[%u]",
            udn_handle_1, udn_handle_2, obj_handle, f_test_gsamrdvr_discovery_handle));

		/* Create parambag handle, configure search params and set parambag for search */
      	DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_095", 
                "<<<<< Test_GSAMRDVR_CreateAndSetParams called>>>>>, status:[%u]", 
                status));
	 	status = Test_GSAMRDVR_CreateAndSetParams(indx,
										&param_bag_handle,
										param_bag,
										search_cfg,
										&device_info,
										&booking_list,
										&classification_list,
										sys_str_handle,
										udn_handle_1,
										udn_handle_2,
										obj_handle);

		if(status != OK)
        {
            break;
        }
    
        /* user ctx for search start */
        f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                g_test_gsamrdvr_search_ip_params[indx].testcase_id;
        f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_095", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSAMRDVR_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_095", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_095", "CoreDroidSemPend for search start called"));
        CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

        if(f_test_gsamrdvr_search_start_flag == false)
        {   
            status = NOT_OK;
            /* exit from the main loop */
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_095", "GSA_API_SearchStart, search_handle:[0x%x]", 
            search_handle));        

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_095", 
            "GSA_API_SearchGetResultCount called, search_handle:[0x%x]", 
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_095", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_095", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            /* count is 5 as it is as per testcse */
            if(result_count >= 5)
            {
                result_count = 5;
            }

            /* user ctx for search retrieve result */
            f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                    g_test_gsamrdvr_search_ip_params[indx].testcase_id;
            f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_retrieve_callbk_st;
            f_test_gsamrdvr_tc_user_ctx.received_result_count = result_count; 
            f_test_gsamrdvr_tc_user_ctx.sys_str_handle = sys_str_handle;
           
            user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_095", 
                "GSA_API_SearchRetrieveResults called, search_handle:[0x%x]", 
                search_handle));      
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMRDVR_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMRDVR_095", 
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
                "GSAMRDVR_095", "CoreDroidSemPend dor search restrieval called"));   
            CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT); 

            if(f_test_gsamrdvr_search_retrieve_result_flag == false)
            {   
                status = NOT_OK;
                /* exit from the main loop */
                break;
            }   
        } 
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_095", "search get result count is ZERO"));
            f_test_gsamrdvr_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_095", "Test_GSAMRDVR_CloseAndDestroyHandles called"));        
        status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle);
        if(status != OK)
        {
            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
            obj_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_095", "Test_GSAMRDVR_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle);  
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
    if(classification_list.content_classfication_list != NULL)
    {
        APIFree(classification_list.content_classfication_list);
    }

    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMRDVR_095", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        f_test_gsamrdvr_search_start_flag,
        f_test_gsamrdvr_search_retrieve_result_flag,
        f_test_gsamrdvr_search_close_flag,
        status));

    if( (f_test_gsamrdvr_search_start_flag == true) &&
        (f_test_gsamrdvr_search_retrieve_result_flag == true) &&
        (f_test_gsamrdvr_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_095", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_095", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSAMRDVR_095_SearchWithRetrCnt5", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSAMRDVR_096_SearchWithRetrCnt10  
 *
 * Description   : This test case to provide search operation for different filter configurations
 *                 from TEST_GSAMRDVR_SEARCH_INPUT_PARAM_VALUES structure based on different indx
 *                 values.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsamrdvr_search_ip_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSAMRDVR_096_SearchWithRetrCnt10(uint16_t indx)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    GSA_SERVER_INFO_LIST        device_info; 
    GSA_DVR_BOOKING_INFO_LIST   booking_list;
    SYSTEMSTRING_Handle         udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         obj_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_CONTENT_CLASSIFICATION_TYPE_LIST classification_list;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_096_SearchWithRetrCnt10", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_096", "I/P params [indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        g_test_gsamrdvr_search_ip_params[indx].search_str));
    
    /* Initialize the TC validation flags to default values */
    f_test_gsamrdvr_search_start_flag = false;
    f_test_gsamrdvr_search_retrieve_result_flag = false;
    f_test_gsamrdvr_search_close_flag = false;

    
    do
    {   
        /* device discovery(get discovery handle) & browse(get object_id) */
        status = Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle(indx,
                                                        &udn_handle_1,
                                                        &udn_handle_2,
                                                        &obj_handle);                           
        if(status != OK)
        {
            break;
        }        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_096", 
            "Udn,ObjandDiscHndle udn_handle_1:[0x%x], udn_handle_2:[0x%x], \nobj_handle:[0x%x], f_test_gsamrdvr_discovery_handle:[%u]",
            udn_handle_1, udn_handle_2, obj_handle, f_test_gsamrdvr_discovery_handle));

		/* Create parambag handle, configure search params and set parambag for search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_096", 
                "<<<<< Test_GSAMRDVR_CreateAndSetParams called>>>>>, status:[%u]", 
                status)); 
		status = Test_GSAMRDVR_CreateAndSetParams(indx,
											&param_bag_handle,
											param_bag,
											search_cfg,
											&device_info,
											&booking_list,
											&classification_list,
											sys_str_handle,
											udn_handle_1,
											udn_handle_2,
											obj_handle);

		if(status != OK)
        {
            break;
        }
    
        /* user ctx for search start */
        f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                g_test_gsamrdvr_search_ip_params[indx].testcase_id;
        f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_096", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSAMRDVR_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_096", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_096", "CoreDroidSemPend for search start called"));
        CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

        if(f_test_gsamrdvr_search_start_flag == false)
        {   
            status = NOT_OK;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_096", "GSA_API_SearchStart, search_handle:[0x%x]", 
            search_handle));        

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_096", 
            "GSA_API_SearchGetResultCount called, search_handle:[0x%x]", 
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_096", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_096", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            if(result_count >= 10)
            {
            
                result_count = 10;
            }

             /* user ctx for search retrieve result */
            f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                    g_test_gsamrdvr_search_ip_params[indx].testcase_id;
            f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_retrieve_callbk_st;
            f_test_gsamrdvr_tc_user_ctx.received_result_count = result_count; 
            f_test_gsamrdvr_tc_user_ctx.sys_str_handle = sys_str_handle;
           
            user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_096", 
                "GSA_API_SearchRetrieveResults called, search_handle:[0x%x]", 
                search_handle));      
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            result_count, 
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMRDVR_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMRDVR_096", 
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
                "GSAMRDVR_096", "CoreDroidSemPend dor search restrieval called"));   
            CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT); 

            if(f_test_gsamrdvr_search_retrieve_result_flag == false)
            {   
                status = NOT_OK;
                /* exit from the main loop */
                break;
            }   
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_096", "search get result count is ZERO"));
            f_test_gsamrdvr_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_096", "Test_GSAMRDVR_CloseAndDestroyHandles called"));        
        status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle);
        if(status != OK)
        {
            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
            obj_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_096", "Test_GSAMRDVR_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle);  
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
    if(classification_list.content_classfication_list != NULL)
    {
        APIFree(classification_list.content_classfication_list);
    }

    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMRDVR_096", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        f_test_gsamrdvr_search_start_flag,
        f_test_gsamrdvr_search_retrieve_result_flag,
        f_test_gsamrdvr_search_close_flag,
        status));

    if( (f_test_gsamrdvr_search_start_flag == true) &&
        (f_test_gsamrdvr_search_retrieve_result_flag == true) &&
        (f_test_gsamrdvr_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_096", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_096", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSAMRDVR_096_SearchWithRetrCnt10", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}

/******************************************************************************
 * Function Name : GSAMRDVR_097_SearchWithRetrCnt15  
 *
 * Description   : This test case to provide search operation for different filter configurations
 *                 from TEST_GSAMRDVR_SEARCH_INPUT_PARAM_VALUES structure based on different indx
 *                 values.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsamrdvr_search_ip_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSAMRDVR_097_SearchWithRetrCnt15(uint16_t indx)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    GSA_SERVER_INFO_LIST        device_info; 
    GSA_DVR_BOOKING_INFO_LIST   booking_list;
    SYSTEMSTRING_Handle         udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         obj_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_CONTENT_CLASSIFICATION_TYPE_LIST classification_list;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_097_SearchWithRetrCnt15", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_097", "I/P params [indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        g_test_gsamrdvr_search_ip_params[indx].search_str));
    
    /* Initialize the TC validation flags to default values */
    f_test_gsamrdvr_search_start_flag = false;
    f_test_gsamrdvr_search_retrieve_result_flag = false;
    f_test_gsamrdvr_search_close_flag = false;

    
    do
    {   
        /* device discovery(get discovery handle) & browse(get object_id) */
        status = Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle(indx,
                                                        &udn_handle_1,
                                                        &udn_handle_2,
                                                        &obj_handle);                           
        if(status != OK)
        {
            break;
        }        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_097", 
            "Udn,ObjandDiscHndle udn_handle_1:[0x%x], udn_handle_2:[0x%x], \nobj_handle:[0x%x], f_test_gsamrdvr_discovery_handle:[%u]",
            udn_handle_1, udn_handle_2, obj_handle, f_test_gsamrdvr_discovery_handle));

		/* Create parambag handle, configure search params and set parambag for search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_097", 
                "<<<<< Test_GSAMRDVR_CreateAndSetParams called>>>>>, status:[%u]", 
                status));
		 
		status = Test_GSAMRDVR_CreateAndSetParams(indx,
											&param_bag_handle,
											param_bag,
											search_cfg,
											&device_info,
											&booking_list,
											&classification_list,
											sys_str_handle,
											udn_handle_1,
											udn_handle_2,
											obj_handle);

		if(status != OK)
        {
            break;
        }
    
        /* user ctx for search start */
        f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                g_test_gsamrdvr_search_ip_params[indx].testcase_id;
        f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_097", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSAMRDVR_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_097", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_097", "CoreDroidSemPend for search start called"));
        CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

        if(f_test_gsamrdvr_search_start_flag == false)
        {   
            status = NOT_OK;
            /* exit from the main loop */
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_097", "GSA_API_SearchStart, search_handle:[0x%x]", 
            search_handle));        

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_097", 
            "GSA_API_SearchGetResultCount called, search_handle:[0x%x]", 
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_097", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_097", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            if(result_count >= 15) 
            {
                result_count = 15;
            }
            /* user ctx for search retrieve result */
            f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                    g_test_gsamrdvr_search_ip_params[indx].testcase_id;
            f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                    (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_retrieve_callbk_st;
            f_test_gsamrdvr_tc_user_ctx.received_result_count = result_count; 
            f_test_gsamrdvr_tc_user_ctx.sys_str_handle = sys_str_handle;
           
            user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
            /* search retrieve results */
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_097", 
                "GSA_API_SearchRetrieveResults called, search_handle:[0x%x]", 
                search_handle));      
            gsa_status = GSA_API_SearchRetrieveResults(
                            search_handle, 
                            15, /* as per testcase */
                            GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                            (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMRDVR_SearchRetrieveResultsCallbck, 
                            user_ctx);
            if(gsa_status != GSA_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "GSAMRDVR_097", 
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
                "GSAMRDVR_097", "CoreDroidSemPend dor search restrieval called"));   
            CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT); 

            if(f_test_gsamrdvr_search_retrieve_result_flag == false)
            {   
                status = NOT_OK;
                /* exit from the main loop */
                break;
            }   
        }    
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_097", "search get result count is ZERO"));
            f_test_gsamrdvr_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_097", "Test_GSAMRDVR_CloseAndDestroyHandles called"));        
        status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle);
        if(status != OK)
        {
            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
            obj_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_097", "Test_GSAMRDVR_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle);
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
    if(classification_list.content_classfication_list != NULL)
    {
        APIFree(classification_list.content_classfication_list);
    }

    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMRDVR_097", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        f_test_gsamrdvr_search_start_flag,
        f_test_gsamrdvr_search_retrieve_result_flag,
        f_test_gsamrdvr_search_close_flag,
        status));

    if( (f_test_gsamrdvr_search_start_flag == true) &&
        (f_test_gsamrdvr_search_retrieve_result_flag == true) &&
        (f_test_gsamrdvr_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_097", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_097", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSAMRDVR_097_SearchWithRetrCnt15", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}


/******************************************************************************
 * Function Name : GSAMRDVR_098_SearchWithPageRetrvFwdAndRevMulLoops  
 *
 * Description   : This test case to provide search operation for different filter configurations
 *                 from TEST_GSAMRDVR_SEARCH_INPUT_PARAM_VALUES structure based on different indx
 *                 values.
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
 * Param         : [in]uint16_t indx, to read diff values from g_test_gsamrdvr_search_ip_params
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS GSAMRDVR_098_SearchWithPageRetrvFwdAndRevMulLoops(uint16_t indx)
{
    STATUS                      status = NOT_OK;
    STATUS                      destroy_status = NOT_OK;
    GSA_API_STATUS              gsa_status = (GSA_API_STATUS)GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG           param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
    GSA_PARAMETER_BAG_PARAMETER *param_bag = NULL;
    GSA_SEARCH_CONFIGURATIONS   *search_cfg = NULL;
    GSA_OPERATION_HANDLE        search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
    uint32_t                    result_count = 0;
    SYSTEMSTRING_Handle         sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_USER_COOKIE             user_ctx;
    GSA_SERVER_INFO_LIST        device_info; 
    GSA_DVR_BOOKING_INFO_LIST   booking_list;
    SYSTEMSTRING_Handle         udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle         obj_handle = SYSTEMSTRING_NULL_HANDLE;
    GSA_CONTENT_CLASSIFICATION_TYPE_LIST classification_list;
    int16_t                     count = 0;
    uint32_t                    page_count = 0;
    int16_t                     loop_count = 1;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_098_SearchWithPageRetrvFwdAndRevMulLoops", "--Entry"));
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "GSAMRDVR_098", "I/P params [indx][TC_id][search str]::[%u][%u][%s]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        g_test_gsamrdvr_search_ip_params[indx].search_str));
    
    /* Initialize the TC validation flags to default values */
    f_test_gsamrdvr_search_start_flag = false;
    f_test_gsamrdvr_search_retrieve_result_flag = false;
    f_test_gsamrdvr_search_close_flag = false;  
    do
    {   
        /* device discovery(get discovery handle) & browse(get object_id) */
        status = Test_GSAMRDVR_DevDiscCreateUdnAndObjHndle(indx,
                                                        &udn_handle_1,
                                                        &udn_handle_2,
                                                        &obj_handle);                           
        if(status != OK)
        {
            break;
        }        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_098", 
            "Udn,ObjandDiscHndle udn_handle_1:[0x%x], udn_handle_2:[0x%x], \nobj_handle:[0x%x], f_test_gsamrdvr_discovery_handle:[%u]",
            udn_handle_1, udn_handle_2, obj_handle, f_test_gsamrdvr_discovery_handle));

	   /* Create parambag handle, configure search params and set parambag for search */
       DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_098", 
                "<<<<< Test_GSAMRDVR_CreateAndSetParams called>>>>>, status:[%u]", 
                status));    
       status = Test_GSAMRDVR_CreateAndSetParams(indx,
                                            &param_bag_handle,
                                            param_bag,
                                            search_cfg,
                                            &device_info,
                                            &booking_list,
                                            &classification_list,
                                            sys_str_handle,
                                            udn_handle_1,
                                            udn_handle_2,
                                            obj_handle);

        if(status != OK)
        {
            break;
        }
    
        /* user ctx for search start */
        f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                g_test_gsamrdvr_search_ip_params[indx].testcase_id;
        f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_start_callbk_st;

        user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
        
        /* start the search */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_098", "GSA_API_SearchStart called"));
        gsa_status = GSA_API_SearchStart(
                        param_bag_handle,
                        &search_handle, 
                        (GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN)Test_GSAMRDVR_SearchStartCallbck,
                        user_ctx);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_098", 
                "<<<<< search start FAILED >>>>>, gsa_status:[0x%x]", 
                gsa_status));
            status = NOT_OK;

            break;
        }

        /* pend till search start callback is called OR till set timeout value */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_098", "CoreDroidSemPend for search start called"));
        CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

        if(f_test_gsamrdvr_search_start_flag == false)
        {   
            status = NOT_OK;
            /* exit from the main loop */
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_098", "GSA_API_SearchStart, search_handle:[0x%x]", 
            search_handle));        

        /* get the result count */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_098", 
            "GSA_API_SearchGetResultCount called, search_handle:[0x%x]", 
            search_handle));
        gsa_status = GSA_API_SearchGetResultCount(search_handle, &result_count);
        if(gsa_status != GSA_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_098", 
                "<<<<< search get result count FAILED >>>>>, gsa_status:[0x%x]",
                gsa_status));
            status = NOT_OK;

            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_098", "search get result count, result_count:[%d]", 
            result_count));

        if(result_count > 0)
        {
            while(loop_count <= 10)
            {
                printf(" \n <<<<<<<<<<<<<<<<<<<<<<<<<<<<<loop_count>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>> = %d STARTED\n",loop_count);
                if(loop_count == 1) /* FIrst loop no page is retrieved yet,
                                    so count is result count */
                {
                    count = result_count; 
                }
                else /* From second loop onwards, already first page results are available, so it 
                        can be skipped */
                {
                    count = result_count-TEST_GSAMRDVR_RESULTS_PER_PAGE; 
                    
                }
                        
                if (count >= TEST_GSAMRDVR_RESULTS_PER_PAGE) 
                {
                    /* here go for NEXT Pg till lastpage count is less than 
                    TEST_GSAMRDVR_RESULTS_PER_PAGE */
                    do
                    {  
                         /* user ctx for search retrieve result */
                        f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                                g_test_gsamrdvr_search_ip_params[indx].testcase_id;
                        f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                                (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_retrieve_callbk_st;
                        f_test_gsamrdvr_tc_user_ctx.received_result_count = TEST_GSAMRDVR_RESULTS_PER_PAGE; 
                        f_test_gsamrdvr_tc_user_ctx.sys_str_handle = sys_str_handle;
                       
                        user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;

                        /* reset the flag to false on every new retrieval */
                        f_test_gsamrdvr_search_retrieve_result_flag = false;
                    
                        /* search retrieve results */
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "GSAMRDVR_098", 
                            "GSA_API_SearchRetrieveResults called, search_handle:[0x%x]", 
                            search_handle));      
                        gsa_status = GSA_API_SearchRetrieveResults(
                                        search_handle, 
                                        TEST_GSAMRDVR_RESULTS_PER_PAGE, 
                                        GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                        (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMRDVR_SearchRetrieveResultsCallbck, 
                                        user_ctx);
                        if(gsa_status != GSA_API_STATUS_OK)
                        {
                            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                "GSAMRDVR_098", 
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
                            "GSAMRDVR_098", "CoreDroidSemPend called"));   
                        CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

                        if (f_test_gsamrdvr_search_retrieve_result_flag == false)
                        {
                            /* exit from retrieval loop */
                            break;
                        }
                        page_count++;
                    }while((count = count-TEST_GSAMRDVR_RESULTS_PER_PAGE) >= TEST_GSAMRDVR_RESULTS_PER_PAGE);

                    if (f_test_gsamrdvr_search_retrieve_result_flag == false)
                    {
                        status = NOT_OK;
                        /* exit from the retrieval loop */
                        break;
                    }           
                }
                if(count > 0) /* if count is less than TEST_GSAMRDVR_RESULTS_PER_PAGE and
                                greater than zero*/
                {
                    /* user ctx for search retrieve result */
                    f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                            g_test_gsamrdvr_search_ip_params[indx].testcase_id;
                    f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                            (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_retrieve_callbk_st;
                    f_test_gsamrdvr_tc_user_ctx.received_result_count = count;  
                    f_test_gsamrdvr_tc_user_ctx.sys_str_handle = sys_str_handle;
                   
                    user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;

                    /* reset the flag to false on every new retrieval */
                    f_test_gsamrdvr_search_retrieve_result_flag = false;
                
                    /* search retrieve results */
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSAMRDVR_098", 
                        "GSA_API_SearchRetrieveResults called, search_handle:[0x%x]", 
                        search_handle));      
                    gsa_status = GSA_API_SearchRetrieveResults(
                                    search_handle, 
                                    TEST_GSAMRDVR_RESULTS_PER_PAGE, 
                                    GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT,
                                    (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMRDVR_SearchRetrieveResultsCallbck, 
                                    user_ctx);
                    if(gsa_status != GSA_API_STATUS_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "GSAMRDVR_098", 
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
                        "GSAMRDVR_098", "CoreDroidSemPend called"));   
                    CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT);

                    if (f_test_gsamrdvr_search_retrieve_result_flag == false)
                    {
                        status = NOT_OK;
                        /* exit from the retrieval loop */
                        break;
                    }
                    page_count++;
                }       
                while( page_count > 1)
                {
                    /* user ctx for search retrieve result */
                    f_test_gsamrdvr_tc_user_ctx.testcase_id = 
                            g_test_gsamrdvr_search_ip_params[indx].testcase_id;
                    f_test_gsamrdvr_tc_user_ctx.exptd_status = 
                            (uint32_t)g_test_gsamrdvr_search_ip_params[indx].expctd_retrieve_callbk_st;
                    f_test_gsamrdvr_tc_user_ctx.received_result_count = TEST_GSAMRDVR_RESULTS_PER_PAGE; 
                    f_test_gsamrdvr_tc_user_ctx.sys_str_handle = sys_str_handle;

                    /* reset the flag to false on every new retrieval */
                    f_test_gsamrdvr_search_retrieve_result_flag = false;
                   
                    user_ctx = (GSA_USER_COOKIE)&f_test_gsamrdvr_tc_user_ctx;
                
                    /* search retrieve results */
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "GSAMRDVR_098", 
                        "GSA_API_SearchRetrieveResults called, search_handle:[0x%x]", 
                        search_handle));      
                    gsa_status = GSA_API_SearchRetrieveResults(
                                    search_handle, 
                                    TEST_GSAMRDVR_RESULTS_PER_PAGE,
                                    GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV,
                                    (GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN)Test_GSAMRDVR_SearchRetrieveResultsCallbck, 
                                    user_ctx);
                    if(gsa_status != GSA_API_STATUS_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "GSAMRDVR_098", 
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
                        "GSAMRDVR_098", "CoreDroidSemPend called"));   
                    CoreDroidSemPend(TEST_GSAMRDVR_SEM_OS_TIME_OUT); 
                    if (f_test_gsamrdvr_search_retrieve_result_flag == false)
                    {
                        /* exit from retrieval loop */
                        break;
                    }

                    page_count--;
                }

                if (f_test_gsamrdvr_search_retrieve_result_flag == false)
                {
                    status = NOT_OK;
                    /* exit from the retrieval loop */
                    break;
                }

                loop_count++;
                /* After loop retrieval, initialise the page_count to 1 as 
                already first is retirieved */
                page_count = 1;
            }
            if (f_test_gsamrdvr_search_retrieve_result_flag == false)
            {
                printf("Loop retrieval failed: loop_count = %d \n",loop_count);
                status = NOT_OK;
                /* exit from the main loop */
                break;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "GSAMRDVR_098", "search get result count is ZERO"));
            f_test_gsamrdvr_search_retrieve_result_flag = true;
        }

        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_098", "Test_GSAMRDVR_CloseAndDestroyHandles called"));        
        status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle);
        if(status != OK)
        {
            break;
        }
        else
        {
            /* making sys str handle to NULL after destroy */
            sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_1 = SYSTEMSTRING_NULL_HANDLE;
            udn_handle_2 = SYSTEMSTRING_NULL_HANDLE;
            obj_handle = SYSTEMSTRING_NULL_HANDLE;
            search_handle = TEST_GSAMRDVR_OPERATION_INVALID_HANDLE;
            param_bag_handle = TEST_GSAMRDVR_PARAMETER_BAG_INVALID_HANDLE;
        }

        /* all API's have returned OK status */
        status = OK;
        
    }while(0);

    /* need to destroy sys string & param bag if any api's fail */
    if(status == NOT_OK)
    {
        /* destroy and close all handles */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_098", "Test_GSAMRDVR_CloseAndDestroyHandles called - becoz of incorrect behaviour"));        
        destroy_status = Test_GSAMRDVR_CloseAndDestroyHandles(indx,
                                                    sys_str_handle,
                                                    udn_handle_1,
                                                    udn_handle_2,
                                                    search_handle,
                                                    param_bag_handle,
                                                    obj_handle);  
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
    if(classification_list.content_classfication_list != NULL)
    {
        APIFree(classification_list.content_classfication_list);
    }

    /* test case validation */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "GSAMRDVR_098", 
        "[indx][TC_id]:[%u][%u], [start-retrieve-close]flags:[%d-%d-%d], status:[%u]",
        indx,
        g_test_gsamrdvr_search_ip_params[indx].testcase_id,
        f_test_gsamrdvr_search_start_flag,
        f_test_gsamrdvr_search_retrieve_result_flag,
        f_test_gsamrdvr_search_close_flag,
        status));

    if( (f_test_gsamrdvr_search_start_flag == true) &&
        (f_test_gsamrdvr_search_retrieve_result_flag == true) &&
        (f_test_gsamrdvr_search_close_flag == true) &&
        (status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_098", "<<<<< [indx][TC_id]:[%u][%u] PASSED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "GSAMRDVR_098", "<<<<< [indx][TC_id]:[%u][%u] FAILED >>>>>", 
            indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "GSAMRDVR_098_SearchWithPageRetrvFwdAndRevMulLoops", 
        "[indx][TC_id]:[%u][%u], status:[%u] --Exit", 
        indx, g_test_gsamrdvr_search_ip_params[indx].testcase_id, status));

    return (status);
}






