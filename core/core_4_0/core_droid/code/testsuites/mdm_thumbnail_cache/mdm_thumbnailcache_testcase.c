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
*  Project Name              : Core DROID
*  Task/Module Name          : Thumbnail Cache
*  File Name                 : mdm_thumbnailcache_testcase.c
*  Author                    : Basawaraj B
*  Originated                : 17/1/2012
*
*  Description               : Thumbnail Cache test cases
*
**************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
/* none */

/* CMCF includes */
#include "systemtime.h"
#include "storage_LongLong.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemlang.h"
#include "system_common.h"
#include "dbengine_api.h"
#include "systemutil_thread.h"

/* API includes */
#include "deviceman.h"
#include "apitype.h"
#include "apixdbg.h"
#include "apimdm.h"
#include "apiofs.h"

/* Intermodule includes */
#include "coredbg.h"
#include "content_util.h" 
#include "ofs.h"
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"

/* Intramodule includes */
#include "mdm_thumbnailcache_testcase.h"


/* MACRO DECLERATIONS */
#define _in_
#define _out_
#define _in_out_

/* VIASAT Specific */
#define TEST_MDMTHUMBNAILCACHE_VIASAT_REGION_ID                     ("25280") 
#define TEST_MDMTHUMBNAILCACHE_VIASAT_CATALOGUE_ID                  ("7") 
#define TEST_MDMTHUMBNAILCACHE_VIASAT_INVALID_CATALOGUE_ID          ("100")

#define TEST_MDMTHUMBNAILCACHE_VIASAT_SIMULATOR_REGION_ID           ("ff") 
#define TEST_MDMTHUMBNAILCACHE_VIASAT_SIMULATOR_CATALOGUE_ID        ("100")
#define TEST_MDMTHUMBNAILCACHE_VIASAT_SIMULATOR_CONTENT_ID          ("programid://17080") 
#define TEST_MDMTHUMBNAILCACHE_VIASAT_SERVER_CONTENT_ID             ("programid://48180") 
#define TEST_MDMTHUMBNAILCACHE_VIASAT_SERVER_CONTENT_INSTANCE_ID    ("programid://48180")

#define TEST_MDMTHUMBNAILCACHE_REGION_ID                            (TEST_MDMTHUMBNAILCACHE_VIASAT_REGION_ID) 
#define TEST_MDMTHUMBNAILCACHE_CATALOGUE_ID                         (TEST_MDMTHUMBNAILCACHE_VIASAT_CATALOGUE_ID) 
#define TEST_MDMTHUMBNAILCACHE_INVALID_CATALOGUE_ID                 (TEST_MDMTHUMBNAILCACHE_VIASAT_INVALID_CATALOGUE_ID)
#define TEST_MDMTHUMBNAILCACHE_CONTENT_ID                           (TEST_MDMTHUMBNAILCACHE_VIASAT_SERVER_CONTENT_ID) 
#define TEST_MDMTHUMBNAILCACHE_CONTENT_INSTANCE_ID                  (TEST_MDMTHUMBNAILCACHE_VIASAT_SERVER_CONTENT_INSTANCE_ID) 

#define TEST_MDMTHUMBNAILCACHE_LANG_ISO639_ENG                      ("eng")
#define TEST_MDMTHUMBNAILCACHE_SEM_TIMEOUT                          (1000 * 100)    /* 1000 sec, OSSemPend() will take timeout value in ticks(100 ticks = 1 sec) */
#define TEST_MDMTHUMBNAILCACHE_IMAGE_URL                            ("http://10.201.76.89/01.jpg")  
#define TEST_MDMTHUMBNAILCACHE_BUFFER_SIZE                          (110)           /* same as the size for image_uri */

#define TEST_MDMTHUMBNAILCACHE_DUMMY_NOT_USED                       (0xFF)
#define TEST_MDMTHUMBNAILCACHE_INVALID_REGION_ID                    ("0")
#define TEST_MDMTHUMBNAILCACHE_INVALID_CATALOGUE_ID                 ("0")
#define TEST_MDMTHUMBNAILCACHE_INVALID_SRC_TYPE                     (-1)
#define TEST_MDMTHUMBNAILCACHE_INVALID_ASSET_TYPE                   (-1)
#define TEST_MDMTHUMBNAILCACHE_INVALID_ASSET_PROP                   (-1)
#define TEST_MDMTHUMBNAILCACHE_INVALID_ASSET_INFO_TAG               (-1)
#define TEST_MDMTHUMBNAILCACHE_INVALID_ASSET_IMAGE_MASK             (-1)
#define TEST_MDMTHUMBNAILCACHE_INVALID_LOCATOR_TYPE                 (-1)
#define TEST_MDMTHUMBNAILCACHE_INVALID_LOCATOR_HANDLE               (0)
#define TEST_MDMTHUMBNAILCACHE_VERSION                              ("0.3")
#define TEST_MDMTHUMBNAILCACHE_INVALID_HANDLE                       (API_MDM_INVALID_HANDLE)

#define TEST_MDMTHUMBNAILCACHE_MLIST_FILE_PATH                      "hdd://7//MDMTNL\\MLIST"
#define TEST_MDMTHUMBNAILCACHE_TOC_DB_FILE_PATH                     "ofs://hdd://7//MDMTNL\\tnl_toc.db"
#define TEST_MDMTHUMBNAILCACHE_CFG_DB_FILE_PATH                     "ofs://hdd://7//MDMTNL\\tnl_cfg.db"

#define TEST_MDMTHUMBNAILCACHE_MLIST_URL_DELIMITER                  '\n'
#define TEST_MDMTHUMBNAILCACHE_INVALID_OFS_TAG                       (0)

#define TEST_MDMTHUMBNAILCACHE_MLIST_READ_CHUNK_SIZE              (2048)
#define TEST_MDMTHUMBNAILCACHE_MAX_THUMBNAIL_URL_LEN               (1024)
#define TEST_MDMTHUMBNAILCACHE_MAX_QUERY_LEN                       (1024)

#define TEST_MDMTHUMBNAILCACHE_DROID_CLIENT                           "DROID"
#define TEST_MDMTHUMBNAILCACHE_DEVICEMAN_SEM_TIMEOUT                  (1*60*100)  /* 60 seconds time-out */

#define TEST_MDMTHUMBNAILCACHE_TOC_THUMBNAIL_TABLE                    "Thumbnail"
#define TEST_MDMTHUMBNAILCACHE_TOC_THUMBNAIL_URL_FIELD                "download_url"    
#define TEST_MDMTHUMBNAILCACHE_TOC_THUMBNAIL_STATUS_FIELD             "status_flags"    


/* ENUMS DECLERATIONS */
/* none */


/* STRUCTURE & UNION DECLERATIONS */
/* used for user ctx data from test case for validation in callback */
typedef struct test_mdmthumbnailcache_user_ctx_data
{
    ULONG               testcase_id;            /* test case id */
    uint32_t            exptd_event;            /* expected event */
    
}TEST_MDMTHUMBNAILCACHE_USER_CTX_DATA;


typedef struct test_mdmthumbnailcache_tc_input_params       /* input for test cases */
{
    ULONG                       testcase_id;                /* test case id */
    TEST_MDMTHUMBNAILCACHE_USER_CTX_DATA user_ctx_data;     /* user ctx data */ 
      
    uint32_t                    acq_mask;                   /* acquisition mask */
    uint32_t                    num_locators;               /* num of locators */
    uint8_t                     image_uri[30][110];         /* SB: max num of image uris - 30, size of image uri - 110 */

    char                        content_id[30][30];         /* SB: max num of image content_ids - 30, size of content id - 30*/

}TEST_MDMTHUMBNAILCACHE_TC_INPUT_PARAMS;

/* destroy data with first data pointer */
typedef struct test_mdmthumbnailcache_payload_data_acquired
{
    API_MDM_DATA_INFO *data_info;
    uint16_t           num_locators;
}TEST_MDMTHUMBNAILCACHE_PAYLOAD_DATA_ACQUIRED;

/* content data */
typedef struct test_mdmthumbnailcache_content_data
{
    UBYTE *content_id;
    UBYTE *content_instance_id;
}TEST_MDMTHUMBNAILCACHE_CONTENT_DATA;

/* MList File info */
typedef struct TEST_MDMTHUMBNAILCACHE_MLIST_FILE_INFO_
{
    OBJ_TAG f_tag;
    int chunk_ptr_beg;
    int chunk_ptr_end;
    UBYTE chunk[TEST_MDMTHUMBNAILCACHE_MLIST_READ_CHUNK_SIZE];
}TEST_MDMTHUMBNAILCACHE_MLIST_FILE_INFO;

/* Thumbnail info */
typedef struct TEST_MDMTHUMBNAILCACHE_THUMBNAIL_INFO_
{
    char url[TEST_MDMTHUMBNAILCACHE_MAX_THUMBNAIL_URL_LEN];
    int status_flags;
    BOOLEAN found;
}TEST_MDMTHUMBNAILCACHE_THUMBNAIL_INFO;

/* Thumbnail cache validation-variables */
typedef struct TEST_MDMTHUMBNAILCACHE_URL_VALIDATION_RESULTS_
{
    int num_success;         /* Num URLs present in TOC & MList files and successfully downloaded */
    int num_failure;         /* Num URLs present in TOC & MList files but failed to be downloaded */
    int num_not_downloaded;  /* Num URLs present in TOC & MList files but not yet downloaded */
    int num_not_found;       /* Num URLs present in MList file, but not found in TOC */
    int num_mlist;           /* Num URLs present in MList files */
}TEST_MDMTHUMBNAILCACHE_URL_VALIDATION_RESULTS;


/* STATIC VARIABLE DECLERATIONS */
static bool f_test_mdmthumbnailcache_exptd_evt_flag = false; 

/* File Static Variables */ 
static TEST_MDMTHUMBNAILCACHE_MLIST_FILE_INFO f_test_mdmthumbnailcache_mlist_info = 
            {TEST_MDMTHUMBNAILCACHE_INVALID_OFS_TAG, 0, 0, 0, 0, {0}};


/* GLOBAL VARIABLE DECLERATIONS */
TEST_MDMTHUMBNAILCACHE_USER_CTX_DATA g_test_mdmthumbnailcache_user_ctx = {0};
TEST_MDMTHUMBNAILCACHE_PAYLOAD_DATA_ACQUIRED g_payload_data_thumbnail = {0};

TEST_MDMTHUMBNAILCACHE_TC_INPUT_PARAMS g_test_mdmthumbnailcache_tc_input_params[] = 
{
/* index - 0 */  			
/* testcase_id */     		{MDMTHUMBNAILCACHE_TESTCASE_017,
/* user ctx data */         {MDMTHUMBNAILCACHE_TESTCASE_017,    API_MDM_EVENT_DATA_AVAILABLE},                                            
/* acq_mask */              API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,         
/* num_locators */      	1,
/* image_uri */             {	"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120138-201208161238030000.jpg", 
								"dummy"}, 							
/* content_id */            {	"programid://111",    "dummy"	}},     
							
							
/* index - 1 */     				
/* testcase_id */			{MDMTHUMBNAILCACHE_TESTCASE_018,    
/* user ctx data */ 		{MDMTHUMBNAILCACHE_TESTCASE_018,    API_MDM_EVENT_DATA_UNAVAILABLE},    
/* acq_mask */				API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,         
/* num_locators */			1,              
/* image_uri */				{	"http://10.0.0.0/1.jpg", "dummy"},  							
/* content_id */ 			{	"programid://203067",   "dummy"	}},

							
/* index - 2 */   
/* testcase_id */			{MDMTHUMBNAILCACHE_TESTCASE_019,    
/* user ctx data */ 		{MDMTHUMBNAILCACHE_TESTCASE_019,    API_MDM_EVENT_DATA_AVAILABLE},      
/* acq_mask */				API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,         
/* num_locators */			2,              
/* image_uri */				{	"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120142-201208170612000000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120142-201208170612000000.jpg"},           	
/* content_id */			{	"programid://206017",   "programid://206017"	}},


/* index - 3 */  
/* testcase_id */			{MDMTHUMBNAILCACHE_TESTCASE_020,    
/* user ctx data */ 		{MDMTHUMBNAILCACHE_TESTCASE_020,    API_MDM_EVENT_DATA_AVAILABLE},      
/* acq_mask */				API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,         
/* num_locators */			2,              
/* image_uri */				{	"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120149-201208171045070000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126150102-201208170957180000.jpg"},           	
/* content_id */			{	"programid://207103",   "programid://207057"	}},


/* index - 4 */  
/* testcase_id */			{MDMTHUMBNAILCACHE_TESTCASE_021,    
/* user ctx data */			{MDMTHUMBNAILCACHE_TESTCASE_021,    API_MDM_EVENT_DATA_AVAILABLE},      
/* acq_mask */				API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,
/* num_locators */			2,
/* image_uri */				{	"http://10.0.0.0/1.jpg",   
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120202-201208161236270000.jpg"},
/* content_id */			{	"programid://333",     "programid://203065"	}},


/* index - 5 */    
/* testcase_id */			{MDMTHUMBNAILCACHE_TESTCASE_022,    
/* user ctx data */			{MDMTHUMBNAILCACHE_TESTCASE_022,    API_MDM_EVENT_DATA_UNAVAILABLE},    
/* acq_mask */				API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,
/* num_locators */			2,
/* image_uri */				{	"http://10.0.0.0/1.jpg","http://10.0.0.0/2.jpg"},
/* content_id */			{	"programid://203063",   "programid://203061"	}},


/* index - 6 */  
/* testcase_id */			{MDMTHUMBNAILCACHE_TESTCASE_023,    
/* user ctx data */			{MDMTHUMBNAILCACHE_TESTCASE_023,    API_MDM_EVENT_DATA_AVAILABLE},      
/* acq_mask */				API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND,
/* num_locators */			1,
/* image_uri */				{	"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120243-201208161227150000.jpg",
								"dummy"},
/* content_id */			{	"programid://203059",   "dummy"	}},


/* null image url */
/* index - 7 */     
/* testcase_id */			{MDMTHUMBNAILCACHE_TESTCASE_024,    
/* user ctx data */			{MDMTHUMBNAILCACHE_TESTCASE_024,    API_MDM_EVENT_DATA_UNAVAILABLE},    
/* acq_mask */				API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND,
/* num_locators */			1,
/* image_uri */				{	"",    "dummy"},
/* content_id */			{	"programid://203057",   "dummy"	}},


/* image with size greater than 50KB */
/* index - 8 */    
/* testcase_id */			{MDMTHUMBNAILCACHE_TESTCASE_025,    
/* user ctx data */			{MDMTHUMBNAILCACHE_TESTCASE_025,    API_MDM_EVENT_DATA_AVAILABLE},      
/* acq_mask */				API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND,    
/* num_locators */			1,              
/* image_uri */				{	"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/952.png",  "dummy"},
/* content_id */			{	"programid://17179",   "dummy"	}},


/* all invalid uri */
/* index - 9 */    
/* testcase_id */			{MDMTHUMBNAILCACHE_TESTCASE_026,
/* uri count data */    	{MDMTHUMBNAILCACHE_TESTCASE_026, API_MDM_EVENT_DATA_UNAVAILABLE},    
/* acq_mask */          	API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND,
/* num_locators */      	10,   
/* image_uri */         	{   "http://10.0.0.0/1.jpg", 
                            	"http://10.0.0.1/2.jpg",                    
	                            "http://10.0.0.2/3.jpg", 
	                            "http://10.0.0.0/4.jpg",                         
	                            "http://10.0.0.0/5.jpg", 
	                            "http://10.0.0.0/6.jpg",                                                 
	                            "http://10.0.0.0/7.jpg", 
	                            "http://abc/8.jpg",                  
	                            "http://10.0.0.110/9.jpg",                         
	                            "http://10.0.0./10.jpg" },                                           

/* content_id */        	{   "programid://203067",    "programid://206017",
	                            "programid://207103",    "programid://207057",
	                            "programid://203065",    "programid://203063",
	                            "programid://203061",    "programid://203059",    
	                            "programid://203057",    "programid://207083" }},

/* download from 20 url */
/* index - 10 */    
/* testcase_id */			{MDMTHUMBNAILCACHE_TESTCASE_027,    
/* uri count data */    	{MDMTHUMBNAILCACHE_TESTCASE_027, API_MDM_EVENT_DATA_AVAILABLE},    
/* acq_mask */          	API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,         
/* num_locators */      	20,             
/* image_uri */         	{   "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120138-201208161238030000.jpg", 
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120142-201208170612000000.jpg",                   
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120149-201208171045070000.jpg", 
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126150102-201208170957180000.jpg",                        
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120202-201208161236270000.jpg", 
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120213-201208161232570000.jpg",                                                
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120226-201208161230560000.jpg", 
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120243-201208161227150000.jpg",                                                                                                                                                                                                                                                                                                           
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120258-201208161225290000.jpg",                         
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226130221-201208171024390000.jpg",
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326120309-201208161220570000.jpg", 
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326120322-201208161217510000.jpg",                        
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326120341-201208161201540000.jpg", 
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326120354-201208161200010000.jpg",                        
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326160345-201208170949260000.jpg", 
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326160350-201208170453590000.jpg",                        
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326200329-201208170629430000.jpg", 
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120426120416-201208161151580000.jpg",                    
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120426150418-201208170501030000.jpg", 
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120426190437-201208170856240000.jpg"},


/* content_id */        	{   "programid://203067",    "programid://206017",
	                            "programid://207103",    "programid://207057",
	                            "programid://203065",    "programid://203063",
	                            "programid://203061",    "programid://203059",    
	                            "programid://203057",    "programid://207083",
	                            "programid://203055",    "programid://203053",                    
	                            "programid://203051",    "programid://203049",
	                            "programid://207049",    "programid://205043",
	                            "programid://206031",    "programid://203047",
	                            "programid://205049",    "programid://207001"}},
	                            
/* download from 30 url */
/* index - 11 */   
/* testcase_id */			{MDMTHUMBNAILCACHE_TESTCASE_028,    
/* uri count data */    	{MDMTHUMBNAILCACHE_TESTCASE_028, API_MDM_EVENT_DATA_AVAILABLE},    
/* acq_mask */          	API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND,         
/* num_locators */      	30,             
/* image_uri */         	{   "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120138-201208161238030000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120142-201208170612000000.jpg",				   
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120149-201208171045070000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126150102-201208170957180000.jpg",						
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120202-201208161236270000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120213-201208161232570000.jpg",												
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120226-201208161230560000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120243-201208161227150000.jpg",																																																																										   
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120258-201208161225290000.jpg",						 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226130221-201208171024390000.jpg",
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326120309-201208161220570000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326120322-201208161217510000.jpg",						
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326120341-201208161201540000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326120354-201208161200010000.jpg",						
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326160345-201208170949260000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326160350-201208170453590000.jpg",						
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326200329-201208170629430000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120426120416-201208161151580000.jpg",					
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120426150418-201208170501030000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120426190437-201208170856240000.jpg",
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120526190520-201208170341550000.jpg",
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120626120606-201208170604250000.jpg",
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120626130604-201208170539020000.jpg",
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120626170605-201208170928010000.jpg",
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120626200621-201208170626240000.jpg",
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120626200651-201208170716420000.jpg",
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120726120723-201208171043530000.jpg",
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120726130757-201208171022460000.jpg",
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120826190856-201208170340420000.jpg",
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120926130943-201208170535210000.jpg"},                       


/* content_id */        	{   "programid://203067",    "programid://206017",
	                            "programid://207103",    "programid://207057",
	                            "programid://203065",    "programid://203063",
	                            "programid://203061",    "programid://203059",    
	                            "programid://203057",    "programid://207083",
	                            "programid://203055",    "programid://203053",                    
	                            "programid://203051",    "programid://203049",
	                            "programid://207049",    "programid://205043",
	                            "programid://206031",    "programid://203047",
	                            "programid://205049",    "programid://207001",
	                            "programid://204135",    "programid://206015",
	                            "programid://205077",    "programid://207029",
	                            "programid://206029",    "programid://206060",
	                            "programid://207101",    "programid://207081",
	                            "programid://204133",    "programid://205075"}},                   

/* A null url */
/* index - 12 */   
/* testcase_id */			{MDMTHUMBNAILCACHE_TESTCASE_029,
/* uri count data */    	{MDMTHUMBNAILCACHE_TESTCASE_029, API_MDM_EVENT_DATA_AVAILABLE},    
/* acq_mask */          	API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND,
/* num_locators */      	10,   
/* image_uri */         	{   "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120138-201208161238030000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120142-201208170612000000.jpg",				   
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120149-201208171045070000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126150102-201208170957180000.jpg",						
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120202-201208161236270000.jpg", 
								"",												
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120226-201208161230560000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120243-201208161227150000.jpg",																																																																										   
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120258-201208161225290000.jpg",						 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226130221-201208171024390000.jpg",},                                           

/* content_id */        	{   "programid://203067",    "programid://206017",
	                            "programid://207103",    "programid://207057",
	                            "programid://203065",    "programid://203063",
	                            "programid://203061",    "programid://203059",    
	                            "programid://203057",    "programid://207083" }},
                        

/* all invalid content id */
/* index - 13 */ 
/* testcase_id */			{MDMTHUMBNAILCACHE_TESTCASE_030,
/* uri count data */    	{MDMTHUMBNAILCACHE_TESTCASE_030, API_MDM_EVENT_DATA_UNAVAILABLE},    
/* acq_mask */          	API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,
/* num_locators */      	10,   
/* image_uri */         	{   "http://10.0.0.0/1.jpg", 
	                            "http://10.0.0.0/2.jpg",                    
	                            "http://10.0.0.0/3.jpg", 
	                            "http://10.0.0.0/4.jpg",                         
	                            "http://10.0.0.0/5.jpg", 
	                            "http://10.0.0.0/6.jpg",                                                 
	                            "http://10.0.0.0/7.jpg", 
	                            "http://10.0.0.0/8.jpg",                     
	                            "http://10.0.0.0/9.jpg",                           
	                            "http://10.0.0.0/10.jpg"    },                                           

/* content_id */        	{   "programid://170",  "programid://171",
	                            "programid://172",  "programid://173",
	                            "programid://174",  "programid://175",
	                            "programid://176",  "programid://177",  
	                            "programid://178",  "programid://179"   }},

/* INVALID CATALOGUE ID */
/* index - 14 */      
/* testcase_id */			{MDMTHUMBNAILCACHE_TESTCASE_031,
/* uri count data */    	{MDMTHUMBNAILCACHE_TESTCASE_031, API_MDM_EVENT_DATA_UNAVAILABLE}, 
/* acq_mask */          	API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,
/* num_locators */      	4,   
/* image_uri */         	{   "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120138-201208161238030000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120142-201208170612000000.jpg",				   
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120149-201208171045070000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126150102-201208170957180000.jpg" },                                          

/* content_id */        	{   "programid://203067",    "programid://206017",
	                            "programid://207103",    "programid://207057"}},


/* index - 15 */    
/* testcase_id */			{MDMTHUMBNAILCACHE_TESTCASE_032,    
/* uri count data */    	{MDMTHUMBNAILCACHE_TESTCASE_032, API_MDM_EVENT_DATA_AVAILABLE},    
/* acq_mask */          	API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND,         
/* num_locators */      	25,             
/* image_uri */         	{   "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120138-201208161238030000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120142-201208170612000000.jpg",				   
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126120149-201208171045070000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120126150102-201208170957180000.jpg",						
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120202-201208161236270000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120213-201208161232570000.jpg",												
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120226-201208161230560000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120243-201208161227150000.jpg",																																																																										   
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226120258-201208161225290000.jpg",						 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120226130221-201208171024390000.jpg",
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326120309-201208161220570000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326120322-201208161217510000.jpg",						
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326120341-201208161201540000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326120354-201208161200010000.jpg",						
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326160345-201208170949260000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326160350-201208170453590000.jpg",						
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120326200329-201208170629430000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120426120416-201208161151580000.jpg",					
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120426150418-201208170501030000.jpg", 
								"http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120426190437-201208170856240000.jpg",
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120526190520-201208170341550000.jpg",
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120626120606-201208170604250000.jpg",
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120626130604-201208170539020000.jpg",
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120626170605-201208170928010000.jpg",
	                            "http://10.201.251.1/pdl1/pdl1/dbsvod.com/BOX_COVER/dbsvod.com-BOXC4020120626200621-201208170626240000.jpg" },


/* content_id */        	{   "programid://203067",    "programid://206017",
	                            "programid://207103",    "programid://207057",
	                            "programid://203065",    "programid://203063",
	                            "programid://203061",    "programid://203059",    
	                            "programid://203057",    "programid://207083",
	                            "programid://203055",    "programid://203053",                    
	                            "programid://203051",    "programid://203049",
	                            "programid://207049",    "programid://205043",
	                            "programid://206031",    "programid://203047",
	                            "programid://205049",    "programid://207001",
	                            "programid://204135",    "programid://206015",
	                            "programid://205077",    "programid://207029",
	                            "programid://204135" }},
};

/* STATIC FUNCTION DECLERATIONS */
static STATUS Test_MDMTHUMBNAILCACHE_SysStrCreate(
									uint8_t *search_str,
                                    SYSTEMSTRING_Handle *sys_str_handle);
static STATUS Test_MDMTHUMBNAILCACHE_SysLocCreate(
                                    SYSTEMLOCATOR_Protocol sys_loc_protocol,
                                    SYSTEMLOCATOR_Type sys_loc_type,
                                    SYSTEMLOCATOR_Handle *sys_loc_handle,
                                    SYSTEMLOCATOR_Propid sys_loc_prop_id,
                                    uint8_t *property_value);
static STATUS Test_MDMTHUMBNAILCACHE_CfgMediaParams(USHORT indx,
                                    API_MDM_MEDIA_CONFIG_PARAMS *media_cfg_data);
static STATUS Test_MDMTHUMBNAILCACHE_CfgLocInfo(ULONG testcase_id, 
                                    uint8_t * search_str_reg,
                                    uint8_t * search_str_ver,
                                    uint8_t * search_str_cat,
                                    API_MDM_LOCALIZATION_INFO * loc_cfg);
static STATUS Test_MDMTHUMBNAILCACHE_CfgAssetParamsAndImageDataInfo(USHORT indx,
                                    API_MDM_IMAGE_DATA_INFO *image_data_info,
                                    API_MDM_ASSET_CONFIG_PARAMS *asset_cfg_data);
void Test_MDMTHUMBNAILCACHE_Listener(uint32_t user_context,
                                    API_MDM_HANDLE req_handle,
                                    API_MDM_EVENT event,
                                    void *payload);
static STATUS Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles(uint32_t testcase_id,
                                    API_MDM_HANDLE request_handle,
                                    SYSTEMSTRING_Handle *sys_str_handle,
									API_MDM_LOCALIZATION_INFO *loc_cfg);
static STATUS Test_MDMTHUMBNAILCACHE_CfgContentIdentifier(USHORT indx,
                                    uint8_t cont_count,
                                    uint8_t *content_id);
static STATUS Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid(ULONG testcase_id,
                                    API_MDM_IMAGE_DATA_INFO *image_data_info);

/* Device-Manager Utilities for Disk */
static STATUS Test_MDMTHUMBNAILCACHE_RegisterHDDClient (void **p_deviceman_handle);
static STATUS Test_MDMTHUMBNAILCACHE_DeregisterHDDClient (void* p_client_handle);

/* MList File Helpers */
static STATUS Test_MDMTHUMBNAILCACHE_InitMListFile (_in_ char *p_name, _out_ void **p_tag);
static STATUS Test_MDMTHUMBNAILCACHE_GetNextUrlFromMList (_in_ void *p_tag, _in_out_ char *url, _in_ int url_len);
static STATUS Test_MDMTHUMBNAILCACHE_UpdateChunk (TEST_MDMTHUMBNAILCACHE_MLIST_FILE_INFO *p_mlist, int *p_chunk_size);
static STATUS Test_MDMTHUMBNAILCACHE_CloseMListFile (_in_ void *p_tag);

/* Test Helpers */
static void Test_MDMTHUMBNAILCACHE_UpdateTestResult (_in_ TEST_MDMTHUMBNAILCACHE_THUMBNAIL_INFO *p_thumbnail_info,
                                                     _in_out_ TEST_MDMTHUMBNAILCACHE_URL_VALIDATION_RESULTS *p_url_test_res);


/* Callbacks */
#ifndef ENABLE_USB_XTVLITE_SUPPORT
static void Test_MDMTHUMBNAILCACHE_DeviceManCallback(void * client_data,
                                                     XLONG  event_data_1,
                                                     XLONG  event_data_2);

#endif


/* STATIC FUNCTION IMPLEMENTATIONS */
/******************************************************************************
 * Function Name : Test_MDMTHUMBNAILCACHE_SysLocCreate
 *
 * Description   : system locator create
 *
 * Param         : [in]SYSTEMLOCATOR_Protocol sys_loc_protocol,
 *                 [in]SYSTEMLOCATOR_Type sys_loc_type,
 *                 [in]SYSTEMLOCATOR_Handle *sys_loc_handle,
 *                 [in]SYSTEMLOCATOR_Propid sys_loc_prop_id,
 *                 [in]uint8_t *property_value
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMTHUMBNAILCACHE_SysLocCreate(
                                    SYSTEMLOCATOR_Protocol sys_loc_protocol,
                                    SYSTEMLOCATOR_Type sys_loc_type,
                                    SYSTEMLOCATOR_Handle *sys_loc_handle,
                                    SYSTEMLOCATOR_Propid sys_loc_prop_id,
                                    uint8_t *property_value)
{
    SYSTEM_STATUS sys_status = SYSTEMLOCATOR_STATUS_OK;
    STATUS status = OK;
    
    DROID_CORE_DEBUG((MDM_SEVERITY_NONE, INS_FILE_LINE, 
        "Test_MDMTHUMBNAILCACHE_SysLocCreate",
        "sys_loc_protocol:[%d], sys_loc_type:[%d],\nsys_loc_prop_id:[0x%x], property_value:[%s] ------ Entry", 
        sys_loc_protocol, sys_loc_type, sys_loc_prop_id, property_value));

    do
    {
        sys_status = SYSTEMLOCATOR_CreateEmpty(sys_loc_protocol, 
                                                sys_loc_type, 
                                                sys_loc_handle);
        if(sys_status != SYSTEMLOCATOR_STATUS_OK)
        {
            DROID_CORE_DEBUG((MDM_SEVERITY_NONE, INS_FILE_LINE, 
                "Test_MDMTHUMBNAILCACHE_SysLocCreate",
                "SYSTEMLOCATOR_CreateEmpty failed sys_status:[0x%x]", 
                sys_status));

            status = NOT_OK;

            break;
        }

        sys_status = SYSTEMLOCATOR_SetStringProperty(*sys_loc_handle, 
                                                    sys_loc_prop_id, 
                                                    property_value);
        if(sys_status != SYSTEMLOCATOR_STATUS_OK)
        {
            DROID_CORE_DEBUG((MDM_SEVERITY_NONE, INS_FILE_LINE, 
                "Test_MDMTHUMBNAILCACHE_SysLocCreate",
                "SYSTEMLOCATOR_SetStringProperty failed sys_status:[0x%x]", 
                sys_status));

            status = NOT_OK;

            break;
        }
    }while(0);

    DROID_CORE_DEBUG((MDM_SEVERITY_NONE, INS_FILE_LINE, 
        "Test_MDMTHUMBNAILCACHE_SysLocCreate",
        "status:[%d]------ Exit", status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMTHUMBNAILCACHE_SysStrCreate
 *
 * Description   : system string create
 *
 * Param         : [in]uint8_t *search_str,
 *                 [in]SYSTEMSTRING_Handle *sys_str_handle
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMTHUMBNAILCACHE_SysStrCreate(
                                            uint8_t *search_str,
                                            SYSTEMSTRING_Handle *sys_str_handle)
{
    SYSTEM_STATUS  sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    uint32_t str_actual_length = 0;
    SYSTEMLANG_ISO639 language = 0;
    uint16_t  i = 0;
    STATUS  status = OK; 
    uint8_t  buff[TEST_MDMTHUMBNAILCACHE_BUFFER_SIZE] = {0}; 
    uint8_t *iso639 = (uint8_t*)TEST_MDMTHUMBNAILCACHE_LANG_ISO639_ENG;    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_SysStrCreate", "--Entry")); 

    /* map the language to be used in system string create */
    sys_status = SYSTEMLANG_MapIso639(iso639, &language);
    if(sys_status != SYSTEMLANG_STATUS_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMTHUMBNAILCACHE_SysStrCreate", 
            "!!!!! SYSTEMLANG_MapIso639 FAILED, sys_status:[0x%x]", 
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
            "Test_MDMTHUMBNAILCACHE_SysStrCreate", 
            "!!!!! SYSTEMSTRING_Create FAILED, *sys_str_handle:[0x%x], sys_status:[0x%x]", 
            *sys_str_handle, sys_status));

        status = NOT_OK;
    }

#if 0 /* enable it for debug purpose only */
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
            "Test_MDMTHUMBNAILCACHE_SysStrCreate", 
            "!!!!! SYSTEMSTRING_GetBytes FAILED, *sys_str_handle:[0x%x], sys_status:[0x%x]",
            *sys_str_handle, sys_status));
        
        status = NOT_OK;
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_SysStrCreate", 
        "SYSTEMSTRING_GetBytes for I/P str, sys_status:[0x%x], str len:[%d], str_actual_length:[%d], buff:[",
        sys_status, strlen((const int8_t *)search_str), str_actual_length));
    for(i = 0; i < TEST_MDMTHUMBNAILCACHE_BUFFER_SIZE; i++) 
    {
        printf("%c", buff[i]);
    }
    printf("]\n");
#endif

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_SysStrCreate", 
        "*sys_str_handle:[%s], sys_str_handle:[0x%x], sys_status:[0x%x], status:[%d] --Exit", 
        *sys_str_handle, sys_str_handle, sys_status, status));
    
    return (status);
}

/*******************************************************************************************
 * Function Name : Test_MDMTHUMBNAILCACHE_CfgContentIdentifier
 *
 * Description   : Configure content identifier
 *
 * Param         : [in]USHORT indx,
 *                 [in]uint8_t loc_ct,
 *				   [in]uint8_t *content_id
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *******************************************************************************************/
static STATUS Test_MDMTHUMBNAILCACHE_CfgContentIdentifier(USHORT indx,
														uint8_t cont_count,
                                    					uint8_t *content_id)
{
    TEST_MDMTHUMBNAILCACHE_CONTENT_DATA content_data = {0};
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_CfgContentIdentifier", 
        "[indx][TC_id]:[%u][%u] ----- Entry",
        indx, g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id));
    
    do
    {
        if(content_id == NULL)
        {
        	status = NOT_OK;
            break; 
        }
        
        content_data.content_id = (UBYTE *)APIMalloc(sizeof(UBYTE *));
        if(content_data.content_id == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_CfgContentIdentifier",
                "!!!!! APIMalloc Failed for content_id, content_id is NULL"));

            status = NOT_OK;
            break; 
        }                   

        memset(content_data.content_id, 
                0x00, 
                (sizeof(UBYTE *)));

        content_data.content_instance_id = (UBYTE *)APIMalloc(sizeof(UBYTE *));
        if(content_data.content_instance_id == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_CfgContentIdentifier",
                "!!!!! APIMalloc Failed for content_instance_id, content_instance_id is NULL"));

            status = NOT_OK;
            break; 
        }                   

        memset(content_data.content_instance_id, 
                0x00, 
                (sizeof(UBYTE *)));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMTHUMBNAILCACHE_CfgContentIdentifier",
            "\n->source:[%d], \n->type:[%d] \n->content_id:[%s] \n->content_instance_id:[%s]",
            CU_CONTENT_SOURCE_CMDC,
            CU_CONTENT_TYPE_VOD,
            &g_test_mdmthumbnailcache_tc_input_params[indx].content_id[cont_count], 
            &g_test_mdmthumbnailcache_tc_input_params[indx].content_id[cont_count]));

            /* content_data */
            content_data.content_id = 
            		&g_test_mdmthumbnailcache_tc_input_params[indx].content_id[cont_count];
            content_data.content_instance_id = 
					&g_test_mdmthumbnailcache_tc_input_params[indx].content_id[cont_count];


            /* CU API to create content identifier */   
            status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC, 
                                                CU_CONTENT_TYPE_VOD,
                                                (void *)&content_data, 
                                                content_id,
                                                MDM_MAX_IDENTIFIER_LENGTH);
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMTHUMBNAILCACHE_CfgContentIdentifier",
                    "!!!!! CU_CreateIdentifier Failed, status:[0x%x]",
                    status));
                
                status = NOT_OK;
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_CfgContentIdentifier",
                "\n->MDM_MAX_IDENTIFIER_LENGTH:[%d], content_identifier:[%s]",
                MDM_MAX_IDENTIFIER_LENGTH,
                content_id));
    }while(0);

    /* free the memory */
    if(content_data.content_id != NULL)
    {
        APIFree(content_data.content_id);	
		content_data.content_id = NULL;
    }
    if(content_data.content_instance_id!= NULL)
    {
        APIFree(content_data.content_instance_id);
		content_data.content_instance_id = NULL;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_CfgContentIdentifier", 
        "[indx][TC_id]:[%u][%u], status:[%d] --Exit", 
        indx, g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id, status));

    return(status);
}

/*******************************************************************************************
 * Function Name : Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid
 *
 * Description   : Configure content identifier for test cases with invalid scenarios
 *
 * Param         : [in]ULONG testcase_id,
 *                 [in]API_MDM_IMAGE_DATA_INFO *image_data_info,
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *******************************************************************************************/
static STATUS Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid(ULONG testcase_id,
                                    API_MDM_IMAGE_DATA_INFO *image_data_info) 
{
    TEST_MDMTHUMBNAILCACHE_CONTENT_DATA content_data = {0};
    STATUS status = OK;
    uint32_t content_count = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid", 
        "[TC_id]:[%u] ----- Entry", testcase_id));
    
    do
	{
        content_data.content_id = (UBYTE *)APIMalloc(sizeof(UBYTE *));
        if(content_data.content_id== NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid",
                "!!!!! APIMalloc Failed for content_id, content_id is NULL"));

            status = NOT_OK;
            break; 
        }                   

        memset(content_data.content_id, 
                0x00, 
                (sizeof(UBYTE *)));

        content_data.content_instance_id = (UBYTE *)APIMalloc(sizeof(UBYTE *));
        if(content_data.content_instance_id== NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid",
                "!!!!! APIMalloc Failed for content_instance_id, content_instance_id is NULL"));

            status = NOT_OK;
            break; 
        }                   

        memset(content_data.content_instance_id, 
                0x00, 
                (sizeof(UBYTE *)));

        /* content_data */
        content_data.content_id = TEST_MDMTHUMBNAILCACHE_CONTENT_ID;
        content_data.content_instance_id = TEST_MDMTHUMBNAILCACHE_CONTENT_INSTANCE_ID;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid",
            "\n->source:[%d], \n->type:[%d], \n->content_id:[%s], \n->content_instance_id:[%s]",
            CU_CONTENT_SOURCE_CMDC,
            CU_CONTENT_TYPE_VOD,
            content_data.content_id, 
            content_data.content_instance_id));

        /* CU API to create content identifier */   
        status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC, 
                                            CU_CONTENT_TYPE_VOD,
                                            (void *)&content_data, 
                                            image_data_info->locator_details->locator.type.content.content_id,
                                            MDM_MAX_IDENTIFIER_LENGTH);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid",
                "!!!!! CU_CreateIdentifier Failed, status:[0x%x]",
                status));
            
            status = NOT_OK;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid",
            "\n->MDM_MAX_IDENTIFIER_LENGTH:[%d], content_identifier:[%s]",
            MDM_MAX_IDENTIFIER_LENGTH,
            image_data_info->locator_details->locator.type.content.content_id));
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid", 
        "[TC_id]:[%u], status:[%d] --Exit", 
        testcase_id, status));

    return(status);
}


/******************************************************************************
 * Function Name : Test_MDMTHUMBNAILCACHE_CfgMediaParams
 *
 * Description   : Configure media params
 *
 * Param         : [in]USHORT indx,
 *                 [in]API_MDM_MEDIA_CONFIG_PARAMS *media_cfg_data,
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMTHUMBNAILCACHE_CfgMediaParams(USHORT indx,
                                    API_MDM_MEDIA_CONFIG_PARAMS *media_cfg_data)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_CfgMediaParams", 
        "[indx][TC_id]:[%u][%u] ----- Entry",
        indx, g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id));

    if(media_cfg_data != NULL)
    {
        /* cfg media config param */
        media_cfg_data->src_type = 
        		API_MDM_RETRIEVAL_SOURCE_HTTP;      
        media_cfg_data->asset_config.asset_type = 
				API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data->asset_config.asset_property = 
				API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
        media_cfg_data->minor_type.tag = 
				API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data->minor_type.asset_details.image_sub_type.image_type = 
				API_MDM_ASSET_IMAGE_MASK_1;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMTHUMBNAILCACHE_CfgMediaParams", 
            "\n===media cfg params is===\n\n->src_type:[%d]\n->asset_type:[%d]\n->asset_property:[%d]\n->tag:[%d]\n->image_type:[%d]\n", 
            media_cfg_data->src_type, 
            media_cfg_data->asset_config.asset_type,
            media_cfg_data->asset_config.asset_property,
            media_cfg_data->minor_type.tag,
            media_cfg_data->minor_type.asset_details.image_sub_type.image_type));       
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMTHUMBNAILCACHE_CfgMediaParams", 
            "!!!!!media_cfg_data is NULL"));

        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_CfgMediaParams", 
        "[indx][TC_id]:[%u][%u], status:[%d] --Exit", 
        indx, g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMTHUMBNAILCACHE_CfgLocInfo
 *
 * Description   : Configure localization info
 *
 * Param         : [in]ULONG testcase_id,
 *                 [in]uint8_t * search_str,
 *                 [in]API_MDM_LOCALIZATION_INFO * loc_cfg
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMTHUMBNAILCACHE_CfgLocInfo(ULONG testcase_id, 
                                        uint8_t * search_str_reg,
                                        uint8_t * search_str_ver,
                                        uint8_t * search_str_cat,
                                        API_MDM_LOCALIZATION_INFO * loc_cfg)
{
    STATUS status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_CfgLocInfo", "[TC_id]:[%u] ----- Entry",
        testcase_id));

    loc_cfg->type = API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG;

    /* region_id */
    status = Test_MDMTHUMBNAILCACHE_SysStrCreate(search_str_reg,
	                                	&(loc_cfg->info.config_info.region_id));
    if(status != OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMTHUMBNAILCACHE_CfgLocInfo", 
            "!!!!! Test_MDMTHUMBNAILCACHE_SysStrCreate FAILED for region_id, status:[%d]", 
            status));

        status = NOT_OK;
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_CfgLocInfo", "region_id:[%s]", 
        loc_cfg->info.config_info.region_id));

    /* version */
    status = Test_MDMTHUMBNAILCACHE_SysStrCreate(search_str_ver,
                                		&(loc_cfg->info.config_info.version));
    if(status != OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMTHUMBNAILCACHE_CfgLocInfo", 
            "!!!!! Test_MDMTHUMBNAILCACHE_SysStrCreate FAILED for version, status:[%d]", 
            status));

        status = NOT_OK;
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_CfgLocInfo", "version:[%s]", 
        loc_cfg->info.config_info.version));

    /* catalogue_id */
    status = Test_MDMTHUMBNAILCACHE_SysStrCreate(search_str_cat,
                                		&(loc_cfg->info.config_info.catalogue_id));
    if(status != OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMTHUMBNAILCACHE_CfgLocInfo", 
            "!!!!! Test_MDMTHUMBNAILCACHE_SysStrCreate FAILED for catalogue_id, status:[%d]", 
            status));

        status = NOT_OK;
    }   
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_CfgLocInfo", "catalogue_id:[%s]", 
        loc_cfg->info.config_info.catalogue_id));

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_CfgLocInfo", "[TC_id]:[%u], status:[%u] --Exit", 
        testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMTHUMBNAILCACHE_CfgAssetParamsAndImageDataInfo
 *
 * Description   : Configure image data info
 *
 * Param         : [in]USHORT indx,
 *                 [in]API_MDM_IMAGE_DATA_INFO *image_data_info,
 *                 [in]API_MDM_ASSET_CONFIG_PARAMS *asset_cfg_data
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMTHUMBNAILCACHE_CfgAssetParamsAndImageDataInfo(USHORT indx,
                                    API_MDM_IMAGE_DATA_INFO *image_data_info,
                                    API_MDM_ASSET_CONFIG_PARAMS *asset_cfg_data)
{
    SYSTEMLOCATOR_Handle hdl;
    uint32_t cont_count = 0;
    STATUS status = OK;
    SYSTEMSTRING_Handle sys_str_handle = NULL;
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_CfgAssetParamsAndImageDataInfo", 
        "[indx][TC_id]:[%u][%u] ----- Entry",
        indx, g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id));

	do
	{
	    if((image_data_info == NULL) || (asset_cfg_data == NULL))
	    {
	        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	            "Test_MDMTHUMBNAILCACHE_CfgAssetParamsAndImageDataInfo", 
	            "NULL input, image_data_info:[0x%x], asset_cfg_data:[0x%x]",
	            image_data_info, asset_cfg_data));
		
			status = NOT_OK;
			break;
		}
		
        /* user ctx data */
        g_test_mdmthumbnailcache_user_ctx.testcase_id = 
            g_test_mdmthumbnailcache_tc_input_params[indx].user_ctx_data.testcase_id;
        g_test_mdmthumbnailcache_user_ctx.exptd_event = 
            g_test_mdmthumbnailcache_tc_input_params[indx].user_ctx_data.exptd_event;

		/* cfg image data info */			
        image_data_info->image_mask = 
                    API_MDM_ASSET_IMAGE_MASK_1;      
        
        image_data_info->acqusition_mask = 
                    g_test_mdmthumbnailcache_tc_input_params[indx].acq_mask;

        image_data_info->num_locator = 
                    g_test_mdmthumbnailcache_tc_input_params[indx].num_locators;

        image_data_info->user_context = 
                    (uint32_t)&g_test_mdmthumbnailcache_user_ctx;

        image_data_info->locator_details = (API_MDM_ASSET_LOCATOR *)APIMalloc(sizeof(API_MDM_ASSET_LOCATOR) 
                                            * g_test_mdmthumbnailcache_tc_input_params[indx].num_locators);
        if(image_data_info->locator_details == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_CfgAssetParamsAndImageDataInfo", 
                "!!!!! APIMalloc failed for locator_details"));
            
            status = NOT_OK;
            break;
        }
        memset(image_data_info->locator_details, 
                0x00, 
                sizeof(API_MDM_ASSET_LOCATOR));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMTHUMBNAILCACHE_CfgAssetParamsAndImageDataInfo", 
            "\n===image data info is===\n->image_mask:[%d],\n->acqusition_mask:[%d],\n->num_locator:[%d]\n", 
            image_data_info->image_mask,
            image_data_info->acqusition_mask,
            image_data_info->num_locator));  

		/* cfg image_data_info - content identifier */
        for(cont_count=0; 
			cont_count < image_data_info->num_locator; 
			cont_count++)
        {		
			image_data_info->locator_details[cont_count].locator.locator_type = 
											API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;
			status = Test_MDMTHUMBNAILCACHE_CfgContentIdentifier(indx,
						cont_count,
						image_data_info->locator_details[cont_count].locator.type.content.content_id);
			if(status != OK)
			{				
				break;
			}
        }

		/* cfg image_data_info - image uri */
        for(cont_count=0; 
			cont_count < image_data_info->num_locator;  
			cont_count++)
        {			
			image_data_info->locator_details[cont_count].image_uri = SYSTEMSTRING_NULL_HANDLE;
		}

		for(cont_count=0; 
			cont_count < image_data_info->num_locator;	
			cont_count++)
		{	
			/* create sys str handle for image_uri */
			sys_str_handle = NULL;
            status = Test_MDMTHUMBNAILCACHE_SysStrCreate(
							g_test_mdmthumbnailcache_tc_input_params[indx].image_uri[cont_count],
                    		&sys_str_handle);
            if(status != OK)
            {
                status = NOT_OK;
            }       

            image_data_info->locator_details[cont_count].image_uri = sys_str_handle;

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMTHUMBNAILCACHE_CfgAssetParamsAndImageDataInfo", 
            "\n===image data info is=== for content_count:[%d] \n->locator_type:[%d] \n->content_id:[%s] \n->image_uri:[%s]\n",
                cont_count,
                image_data_info->locator_details[cont_count].locator.locator_type,
                image_data_info->locator_details[cont_count].locator.type.content.content_id,
                image_data_info->locator_details[cont_count].image_uri));            
    	}

		/* cfg asset param info */
		asset_cfg_data->asset_property =  API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
		asset_cfg_data->asset_type = API_MDM_ASSET_TYPE_IMAGE;
		
		DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
			"Test_MDMTHUMBNAILCACHE_CfgAssetParamsAndImageDataInfo", 
			"\n===asset cfg params is===\n\n->asset_type:[%d]\n->asset_property:[%d]\n", 
			asset_cfg_data->asset_type,
			asset_cfg_data->asset_property));
		
	}while(0);
	
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_CfgAssetParamsAndImageDataInfo", 
        "[indx][TC_id]:[%u][%u], status:[%d] --Exit", 
        indx, g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles
 *
 * Description   : Destroy and free the handles
 *
 * Param         : [in]uint32_t testcase_id,
 *                 [in]API_MDM_HANDLE request_handle,
 *                 [in]SYSTEMSTRING_Handle *sys_str_handle,
 *                 [in]SYSTEMSTRING_Handle *loc_cfg
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles(uint32_t testcase_id,
                                    API_MDM_HANDLE request_handle,
                                    SYSTEMSTRING_Handle *sys_str_handle,                                    
                                    API_MDM_LOCALIZATION_INFO *loc_cfg)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    STATUS status = OK;
    SYSTEM_STATUS sys_status;
    uint16_t loc_ct = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles",
        "[testcase_id]:[%d], [request_handle]:[0x%x]------ Entry", 
        testcase_id, request_handle));

    /* destroy request handle */
    if(request_handle != TEST_MDMTHUMBNAILCACHE_INVALID_HANDLE)
    {
        if(testcase_id == MDMTHUMBNAILCACHE_TESTCASE_032)
        {
            for(loc_ct=0; loc_ct < g_payload_data_thumbnail.num_locators; loc_ct++) 
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandlesForDestroyDataptr", 
                    "data BEFORE APIMdmDestroyData, loc_ct:[%d], data:[0x%x]", 
                    loc_ct, g_payload_data_thumbnail.data_info[loc_ct].data));

                /* destroy data pointers one by one */
                mdm_status = APIMdmDestroyData(request_handle,
                			g_payload_data_thumbnail.data_info[loc_ct].data);    
                if(mdm_status != API_MDM_STATUS_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandlesForDestroyDataptr", 
                        "!!!!! APIMdmDestroyData FAILED, mdm_status:[0x%x]", 
                        mdm_status));
                }

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandlesForDestroyDataptr", 
                    "data AFTER APIMdmDestroyData, loc_ct:[%d], data:[0x%x]", 
                    loc_ct, g_payload_data_thumbnail.data_info[loc_ct].data));
            }
            request_handle = API_MDM_INVALID_HANDLE;
        }
        else
        {
            mdm_status = APIMdmDestroyData(request_handle, NULL);
            if(mdm_status != API_MDM_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles", 
                    "!!!!! APIMdmDestroyData FAILED, mdm_status:[0x%x]", 
                    mdm_status));
            }
            request_handle = TEST_MDMTHUMBNAILCACHE_INVALID_HANDLE; 
        }            
    }

    /* destroy region_id */
    if(loc_cfg->info.config_info.region_id != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(loc_cfg->info.config_info.region_id);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles", 
                "!!!!! SYSTEMSTRING_Destroy failed for region_id, sys_status:[0x%x]",
                sys_status));
        }
    }
    loc_cfg->info.config_info.region_id = SYSTEMSTRING_NULL_HANDLE;
    
    /* destroy version */
    if(loc_cfg->info.config_info.version != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(loc_cfg->info.config_info.version);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles", 
                "!!!!! SYSTEMSTRING_Destroy failed for version, sys_status:[0x%x]",
                sys_status));
        }
    }
    loc_cfg->info.config_info.version= SYSTEMSTRING_NULL_HANDLE;
    
    /* destroy catalogue_id */
    if(loc_cfg->info.config_info.catalogue_id != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(loc_cfg->info.config_info.catalogue_id);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles", 
                "!!!!! SYSTEMSTRING_Destroy failed for catalogue_id, sys_status:[0x%x]",
                sys_status));
        }
    }
    loc_cfg->info.config_info.catalogue_id = SYSTEMSTRING_NULL_HANDLE;

    /* destroy sys string handle */ 
    if(sys_str_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(sys_str_handle);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles", 
                "!!!!! SYSTEMSTRING_Destroy failed, sys_status:[0x%x]",
                sys_status));
        }
        sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    }      

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles",
        "[testcase_id]:[%d], status:[%d] ------ Exit", testcase_id, status));

    return(status);
}


/******************************************************************************
 * Function Name : Test_MDMTHUMBNAILCACHE_RegisterHDDClient
 *
 * Description   : Register core-droid as a client to Device manager to receive
 *                 HDD Spin-up/Spin-down notifications
 *
 * Param         : void **p_deviceman_handle
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
 #ifndef ENABLE_USB_XTVLITE_SUPPORT
static STATUS Test_MDMTHUMBNAILCACHE_RegisterHDDClient (void **p_deviceman_handle)
{
    DEVICEMAN_CLIENT_HANDLE client_handle = DEVICEMAN_CLIENT_HANDLE_INVALID;
    XSTATUS xstatus = X_ERROR;
    STATUS status = NOT_OK;
    bool is_hdd_power_on = true;
    
    do
    {
        /*Devman register to get the HDD spin up and Spin down notification*/
        xstatus = DEVICEMAN_RegisterClient ((XCHAR*)TEST_MDMTHUMBNAILCACHE_DROID_CLIENT,
                                            CLIENT_GetHDDSpinDownDeviceID(),
                                            Test_MDMTHUMBNAILCACHE_DeviceManCallback,
                                            (void*)&is_hdd_power_on, 
                                            &client_handle);
        if (X_OK != xstatus)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_RegisterHDDClient", 
                "DEVICEMAN_RegisterClient failed, xstatus:[0x%x]",
                xstatus));
            status = NOT_OK;
            break;
        }

        xstatus = DEVICEMAN_SetClientPowerNeed(client_handle,
                                               CLIENT_GetHDDSpinDownDeviceID(),
                                               XTRUE);
        if(X_OK != xstatus)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_RegisterHDDClient", 
                "DEVICEMAN_SetClientPowerNeed failed, xstatus:[0x%x]",
                xstatus));
            status = NOT_OK;
            break;
        }

        xstatus = DEVICEMAN_SetClientPowerSave(client_handle,
                                               CLIENT_GetHDDSpinDownDeviceID(),
                                               XTRUE);
        if (X_OK != xstatus)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_RegisterHDDClient", 
                "DEVICEMAN_SetClientPowerSave failed, xstatus:[0x%x]",
                xstatus));
            status = NOT_OK;
            break;
        }

        CoreDroidSemPend(TEST_MDMTHUMBNAILCACHE_DEVICEMAN_SEM_TIMEOUT);
        if (is_hdd_power_on != true)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_RegisterHDDClient", 
                "HDD is not powered-up. ERROR!!!"));
            status = NOT_OK;
            break;
        }

        (*p_deviceman_handle) = (void*)client_handle;
        status = OK;
    }while (0);

    /* Unregister the client if anything failed */
    if ((status != OK) && (client_handle != DEVICEMAN_CLIENT_HANDLE_INVALID))
    {
        (void) DEVICEMAN_UnregisterClient(client_handle);
        (*p_deviceman_handle) = NULL;
    }
    
    return status;
}
#endif

/******************************************************************************
 * Function Name : Test_MDMTHUMBNAILCACHE_DeregisterHDDClient
 *
 * Description   : De-Register core-droid as a client to Device manager to receive
 *
 * Param         : void* p_client_handle
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
#ifndef ENABLE_USB_XTVLITE_SUPPORT
static STATUS Test_MDMTHUMBNAILCACHE_DeregisterHDDClient (void* p_client_handle)
{
    DEVICEMAN_CLIENT_HANDLE client_handle = (DEVICEMAN_CLIENT_HANDLE) p_client_handle;

    (void) DEVICEMAN_UnregisterClient(client_handle);
    return OK;
}
#endif

/******************************************************************************
 * Function Name : Test_MDMTHUMBNAILCACHE_InitMListFile
 *
 * Description   : Initilaizes requested MList file (p_name) and prepares for parsing.
 *                 Returns a handle
 *
 * Param         : [in]char* p_name Path of the MList file to open,
 *                 [out]void* p_tag Handle to the Mlist file,
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMTHUMBNAILCACHE_InitMListFile (_in_ char *p_name, _out_ void **p_tag)
{
    STATUS status = ERROR;
    TEST_MDMTHUMBNAILCACHE_MLIST_FILE_INFO *p_mlist = NULL;
    
    if (f_test_mdmthumbnailcache_mlist_info.f_tag == TEST_MDMTHUMBNAILCACHE_INVALID_OFS_TAG)
    {
        p_mlist = &f_test_mdmthumbnailcache_mlist_info;
        p_mlist->chunk_ptr_beg = -1;
        p_mlist->chunk_ptr_end = -1;

        /* Opening file in read-mode */
        status = OFSOpen((UBYTE*)TEST_MDMTHUMBNAILCACHE_MLIST_FILE_PATH, (UBYTE*) "r", 0, 
                         &p_mlist->f_tag, NULL);
        if (status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "Test_MDMTHUMBNAILCACHE_InitMListFile",
                              "Failed to Open Object:%s with OFS, Status: 0x%X",
                              TEST_MDMTHUMBNAILCACHE_MLIST_FILE_PATH, status));
            status = ERROR;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "Test_MDMTHUMBNAILCACHE_InitMListFile",
                              "Opened MList File: %s; OFS Tag: %u",
                              p_name, p_mlist->f_tag));
            (*p_tag) = p_mlist;
            status = OK;
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                          "Test_MDMTHUMBNAILCACHE_InitMListFile",
                          "Aleardy opened mlist file. Returning error."));
        status = ERROR;
    }

    return status;
}


/******************************************************************************
 * Function Name : Test_MDMTHUMBNAILCACHE_CloseMListFile
 *
 * Description   : Closes a previously opened MList file
 *                 Returns a handle
 *
 * Param         : [in]void* p_tag,
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMTHUMBNAILCACHE_CloseMListFile (_in_ void *p_tag)
{
    TEST_MDMTHUMBNAILCACHE_MLIST_FILE_INFO *p_mlist = (TEST_MDMTHUMBNAILCACHE_MLIST_FILE_INFO*) p_tag;
    STATUS status = ERROR;
        
    if (p_mlist != NULL)
    {
        if (p_mlist->f_tag != TEST_MDMTHUMBNAILCACHE_INVALID_OFS_TAG)
        {
            status = OFSClose(p_mlist->f_tag);
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "Test_MDMTHUMBNAILCACHE_CloseMListFile",
                              "OFSClose status: %d", status));
        }
    }

    return status;
}

/******************************************************************************
 * Function Name : Test_MDMTHUMBNAILCACHE_UpdateChunk
 *
 * Description   : Updates the current chunk if the size is 'less'.
 *                 Chunk is a circular buffer with start and end index. Returns chunk-size
 *
 * Param         : [in]TEST_MDMTHUMBNAILCACHE_MLIST_FILE_INFO* p_mlist,
 *                 [out]int* p_chunk_size,
 *
 * Return        : STATUS,  OK - on success
 *                          ERROR - on failure
 *****************************************************************************/
static STATUS Test_MDMTHUMBNAILCACHE_UpdateChunk (TEST_MDMTHUMBNAILCACHE_MLIST_FILE_INFO *p_mlist, int *p_chunk_size)
{
    STATUS status = ERROR;
    ULONG bytes_to_read = 0;
    ULONG bytes_read = 0;
    int write_index = 0;
    int curr_chunk_size = 0;
    int diff = 0;

    diff = p_mlist->chunk_ptr_end - p_mlist->chunk_ptr_beg;
    if (diff > 0)
    {
        curr_chunk_size = diff;
    }
    else if (diff == 0)
    {
        curr_chunk_size = 0;
        p_mlist->chunk_ptr_end = 0;
        p_mlist->chunk_ptr_beg = 0;
    }
    else
    {
        curr_chunk_size = TEST_MDMTHUMBNAILCACHE_MLIST_READ_CHUNK_SIZE - abs(diff);
    }

    /* Read chunk if current chunk-size less than (2*TEST_MDMTHUMBNAILCACHE_MAX_THUMBNAIL_URL_LEN) */
    if (curr_chunk_size < (2*TEST_MDMTHUMBNAILCACHE_MAX_THUMBNAIL_URL_LEN))
    {
        if (diff <= 0)
        {
            write_index = p_mlist->chunk_ptr_end;
            bytes_to_read = (TEST_MDMTHUMBNAILCACHE_MLIST_READ_CHUNK_SIZE - curr_chunk_size) - 1;
            status = OFSReadObject(p_mlist->f_tag, &p_mlist->chunk[write_index], bytes_to_read, &bytes_read, TRUE);
            if (status == OK)
            {
                p_mlist->chunk_ptr_end += (int)bytes_read;
                curr_chunk_size += bytes_read;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "Test_MDMTHUMBNAILCACHE_UpdateChunk",
                                  "Ofs Read status:%d, bytes_read: %d, OFS File tag: %u", 
                                  status, bytes_read, p_mlist->f_tag));
            }
        }
        else
        {
            write_index = p_mlist->chunk_ptr_end;
            bytes_to_read = (TEST_MDMTHUMBNAILCACHE_MLIST_READ_CHUNK_SIZE - p_mlist->chunk_ptr_end);
            status = OFSReadObject(p_mlist->f_tag, &p_mlist->chunk[write_index], bytes_to_read, &bytes_read, TRUE);
            if ((status == OK) || (status == ERR_OFS_END_OF_FILE))
            {
                curr_chunk_size += bytes_read;
                p_mlist->chunk_ptr_end += bytes_read;
                if (bytes_to_read == bytes_read)
                {
                    p_mlist->chunk_ptr_end = 0;
                    write_index = 0;
                    bytes_to_read = p_mlist->chunk_ptr_beg;
                    status = OFSReadObject(p_mlist->f_tag, &p_mlist->chunk[write_index], bytes_to_read, &bytes_read, TRUE);
                    if (status == OK)
                    {
                        curr_chunk_size += bytes_read;
                        p_mlist->chunk_ptr_end += bytes_read;
                    }
                }
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "Test_MDMTHUMBNAILCACHE_UpdateChunk",
                                  "Ofs Read status:%d, bytes_read: %d, OFS File tag: %u", 
                                  status, bytes_read, p_mlist->f_tag));
            }
        }
        if ((status == OK) && (bytes_read != 0) && (bytes_read != bytes_to_read))
        {
            p_mlist->chunk[p_mlist->chunk_ptr_end] = TEST_MDMTHUMBNAILCACHE_MLIST_URL_DELIMITER;
            curr_chunk_size++;
            p_mlist->chunk_ptr_end++;
            p_mlist->chunk_ptr_end = (p_mlist->chunk_ptr_end % TEST_MDMTHUMBNAILCACHE_MLIST_READ_CHUNK_SIZE);
        }
    }
    else
    {
        status = OK;
    }

    (*p_chunk_size) = curr_chunk_size;

    return status;
}


/******************************************************************************
 * Function Name : Test_MDMTHUMBNAILCACHE_GetNextUrlFromMList
 *
 * Description   : Parses MList file and returns the next available URL
 *                 Returns a handle (p_tag)
 *
 * Param         : [in]char* p_name,
 *                 [out]void* p_tag,
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMTHUMBNAILCACHE_GetNextUrlFromMList (_in_ void *tag, _in_out_ char *url, _in_ int max_url_len)
{
    TEST_MDMTHUMBNAILCACHE_MLIST_FILE_INFO *p_mlist = (TEST_MDMTHUMBNAILCACHE_MLIST_FILE_INFO*)tag;
    STATUS status = ERROR;
    int url_len = 0;
    int read_index = 0;
    int chunk_size = 0;
    
    if (p_mlist != NULL)
    {
        /* Update chunk if required */
        status = Test_MDMTHUMBNAILCACHE_UpdateChunk(p_mlist, &chunk_size);

        if (status == OK)
        {
            read_index = p_mlist->chunk_ptr_beg;
            while (p_mlist->chunk[read_index] != TEST_MDMTHUMBNAILCACHE_MLIST_URL_DELIMITER)
            {
                if ((url_len < max_url_len) &&
                    (url_len < chunk_size))
                {
                    url[url_len] = p_mlist->chunk[read_index];
                    read_index++;
                    url_len++;

                    read_index = (read_index % TEST_MDMTHUMBNAILCACHE_MLIST_READ_CHUNK_SIZE);
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                      "Test_MDMTHUMBNAILCACHE_GetNextUrlFromMList",
                                      "URL buffer filled: %d", url_len));

                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                      "Test_MDMTHUMBNAILCACHE_GetNextUrlFromMList",
                                      "URL buffer provided not enough: %d OR something wrong; not found url in entire chunk of size: %d",
                                      max_url_len, chunk_size));
                    status = ERROR;
                    break;
                }
            }

            if (status == OK)
            {
                /* Skip the delimiter and mark the chunk-begining */
                read_index++;
                read_index = (read_index % TEST_MDMTHUMBNAILCACHE_MLIST_READ_CHUNK_SIZE);

                p_mlist->chunk_ptr_beg = read_index;
                url[url_len] = '\0';
            }
        }
    }

    return status;
}


/******************************************************************************
 * Function Name : Test_MDMTHUMBNAILCACHE_UpdateTestResult
 *
 * Description   : Updates the Test-Results based on the thumbnail info provided
 *
 * Param         : [in]char* thumbnail_url,
 *                 [out]TEST_MDMTHUMBNAILCACHE_THUMBNAIL_INFO* p_thumbnail_info,
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static void Test_MDMTHUMBNAILCACHE_UpdateTestResult (_in_ TEST_MDMTHUMBNAILCACHE_THUMBNAIL_INFO *p_thumbnail_info,
                                                     _in_out_ TEST_MDMTHUMBNAILCACHE_URL_VALIDATION_RESULTS *p_url_test_res)
{
    if ((p_thumbnail_info != NULL) && (p_url_test_res != NULL))
    {
        /* Check if valid URL from mlist */
        if (strlen(p_thumbnail_info->url) != 0)
        {
            p_url_test_res->num_mlist++;

            if (p_thumbnail_info->found == TRUE)
            {
                if (p_thumbnail_info->status_flags & MDM_IMAGE_STATUS_DOWNLOADED)
                {
                    p_url_test_res->num_success++;
                    /*DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                      "Test_MDMTHUMBNAILCACHE_UpdateTestResult",
                                      "URL successfully downloaded: %s", p_thumbnail_info->url));*/
                }
                else if (p_thumbnail_info->status_flags & MDM_IMAGE_STATUS_DOWNLOAD_FAILED)
                {
                    p_url_test_res->num_failure++;
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                      "Test_MDMTHUMBNAILCACHE_UpdateTestResult",
                                      "URL failed to be downloaded: %s", p_thumbnail_info->url));
                }
                else if (p_thumbnail_info->status_flags & MDM_IMAGE_STATUS_NOT_DOWNLOADED)
                {
                    p_url_test_res->num_not_downloaded++;
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                      "Test_MDMTHUMBNAILCACHE_UpdateTestResult",
                                      "URL not yet downloaded: %s", p_thumbnail_info->url));
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                      "Test_MDMTHUMBNAILCACHE_UpdateTestResult",
                                      "Unhandled download status: %u for url: %s", 
                                      p_thumbnail_info->status_flags, p_thumbnail_info->url));
                }
            }
            else
            {
                p_url_test_res->num_not_found++;
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "Test_MDMTHUMBNAILCACHE_UpdateTestResult",
                                  "URL not found in TOC: %s", p_thumbnail_info->url));
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "Test_MDMTHUMBNAILCACHE_UpdateTestResult",
                              "URL from MList is invalid: %s", p_thumbnail_info->url));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                          "Test_MDMTHUMBNAILCACHE_UpdateTestResult","Invalid param"));
    }
}

/* GLOBAL FUNCTION IMPLEMENTATIONS */
/******************************************************************************
 * Function Name : Test_MDMTHUMBNAILCACHE_Listener  
 *
 * Description   : return callback reponse
 *
 * Param         : [in]uint32_t user_context,
                   [in]API_MDM_HANDLE req_handle,
                   [out]API_MDM_EVENT event,
                   [out]void *payload
 *                 
 * 
 * Return        :  Event - Available - image available
 *                          Unavailable - image unavailable
 *                  
 *****************************************************************************/
void Test_MDMTHUMBNAILCACHE_Listener(uint32_t user_context,
                                API_MDM_HANDLE req_handle,
                                API_MDM_EVENT event,
                                void *payload)
{
    API_MDM_PL_DATA_ACQUIRED *payload_data = NULL;
    TEST_MDMTHUMBNAILCACHE_USER_CTX_DATA *user_ctx = NULL;
    uint16_t loc_ct = 0;
    bool image_size_flag = false;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_Listener", 
        "----- Entry"));


    user_ctx = (TEST_MDMTHUMBNAILCACHE_USER_CTX_DATA *)user_context;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_Listener", 
        "user ctx data, testcase_id:[%d] [exptd_event][event received]:[0x%x][0x%x]",
        user_ctx->testcase_id, user_ctx->exptd_event, event));

    switch(event)
    {
        case API_MDM_EVENT_DATA_AVAILABLE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_Listener", 
                "API_MDM_EVENT_DATA_AVAILABLE"));
        }
        break;

        case API_MDM_EVENT_DATA_UNAVAILABLE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_Listener", 
                "API_MDM_EVENT_DATA_UNAVAILABLE"));
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMTHUMBNAILCACHE_Listener", 
                "!!!!! default case, event:[%d]", event));
        }
        break;      
    }

    if(payload != NULL)
    {
        if(user_ctx->testcase_id == MDMTHUMBNAILCACHE_TESTCASE_032)
        {
            payload_data = (API_MDM_PL_DATA_ACQUIRED *)payload;

            /* copy the payload data, which will be used to destroy in Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandlesForDestroyDataptr   */
            memcpy(&g_payload_data_thumbnail, payload_data, sizeof(API_MDM_PL_DATA_ACQUIRED));

            for(loc_ct = 0; loc_ct < payload_data->num_locators; loc_ct++)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMTHUMBNAILCACHE_Listener", 
                    "image size, loc_ct:[%d], size:[%d], data:[0x%x]", 
                    loc_ct, payload_data->data_info[loc_ct].size,payload_data->data_info[loc_ct].data));

                if(payload_data->data_info->size > 0)
                {
                    image_size_flag = true;
                }
                else
                {
                    if(event == user_ctx->exptd_event)      /* Condition check in case of invalid image URL */
                    {
                        image_size_flag = true;
                    }
                    else
                    {
                        image_size_flag = false;
                    }
                }
            }
        }
        else
        {
            payload_data = payload;

            for(loc_ct = 0; loc_ct < payload_data->num_locators; loc_ct++)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMTHUMBNAILCACHE_Listener", 
                    "image size, loc_ct:[%d], size:[%d]", 
                    loc_ct, payload_data->data_info[loc_ct].size));

                if(payload_data->data_info->size > 0)
                {
                    image_size_flag = true;
                }
                else
                {
                    if(event == user_ctx->exptd_event)      /* Condition check in case of invalid image URL */
                    {
                        image_size_flag = true;
                    }
                    else
                    {
                        image_size_flag = false;
                    }
                }
            }
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMTHUMBNAILCACHE_Listener", 
            "!!!!! payload is NULL"));
    }
	
    if((event == user_ctx->exptd_event) && (true == image_size_flag))
    {
        f_test_mdmthumbnailcache_exptd_evt_flag = true;

        /* release sem */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMTHUMBNAILCACHE_Listener", "CoreDroidSemPost called"));

        CoreDroidSemPost();
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMTHUMBNAILCACHE_Listener", 
            "!!!!! expected event not received or data info size is zero, event:[0x%x], image_size_flag:[%d]",
            event, image_size_flag));
        
        CoreDroidSemPost();
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_Listener", "----- Exit"));
}


/*****************************************************************************
 *  Function Name : Test_MDMTHUMBNAILCACHE_DeviceManCallback
 *****************************************************************************/
 /*!
 *  \brief       The deviceman calbback notifying the power state and the disk suspend.
 *
 * \param[in]
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifndef ENABLE_USB_XTVLITE_SUPPORT
static void Test_MDMTHUMBNAILCACHE_DeviceManCallback(void * client_data,
                                                     XLONG  event_data_1,
                                                     XLONG  event_data_2)
{
    XNOTIFY_PAYLOAD         payload     = {0};
    DEVICEMAN_NOTIFY        notify_type = E_DEVICEMAN_NOTIFY_UNDEF;
    XINIT_MODE_BITMASK      mode  = 0;
    XSTATUS                 status = XSTATUS_OK;
    bool *p_is_hdd_power_on = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_DeviceManCallback", 
        "----- Entry"));


    /* To remove PCLINT warning */
    p_is_hdd_power_on = (bool*)client_data;

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_DeviceManCallback", 
        "Notify type = %d", notify_type));

    if (notify_type == E_DEVICEMAN_NOTIFY_POWER_STATE)
    {
        /*lint -save -e704 */
        payload.result.unsigned_short_val [0] =
                (XUSHORT)DEVICEMAN_NOTIFY_POWER_STATE (event_data_1,event_data_2);
        payload.result.unsigned_short_val [1] =
                (XUSHORT)DEVICEMAN_NOTIFY_DEVICE (event_data_1, event_data_2);
        /*lint -restore */

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMTHUMBNAILCACHE_DeviceManCallback", 
            "Device Man power state: %d", payload.result.unsigned_short_val [0]));

        /*These events says the disk is going for a spin up or down*/
        switch (payload.result.unsigned_short_val [0])
        {
            case E_DEVICEMAN_POWER_STATE_OFF:
                (*p_is_hdd_power_on) = false;
                CoreDroidSemPost();
            break;

            case E_DEVICEMAN_POWER_STATE_ON:
                (*p_is_hdd_power_on) = true;
                CoreDroidSemPost();
            break;

            default: break;
        }
    }
    else 
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMTHUMBNAILCACHE_DeviceManCallback", 
            "Unhandled notification: %d", notify_type));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMTHUMBNAILCACHE_DeviceManCallback", 
        "----- Exit"));
}
#endif

/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_001_CfgDataAcqWithInvalidRegId()
* 
*
*  Description     : Test to check for configure data acquistion with invalid
*                    region Id
*                    [steps]:
*                    1)Configure Data Acquisition params
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_001_CfgDataAcqWithInvalidRegId(ULONG testcase_id) 
{
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg = {0};
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    STATUS status = OK;
	uint32_t num_localization = 3;
	
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_001_CfgDataAcqWithInvalidRegId", 
        "[TC_id]:[%u] ----- Entry", testcase_id));

    do
    {   
        /* cfg media params */
        media_cfg_data.src_type = 
        		API_MDM_RETRIEVAL_SOURCE_HTTP;
        media_cfg_data.asset_config.asset_type = 
				API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data.asset_config.asset_property = 
				API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
        media_cfg_data.minor_type.tag = 
				API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
				API_MDM_ASSET_IMAGE_MASK_1;

        /* cfg localization info params */
        status = Test_MDMTHUMBNAILCACHE_CfgLocInfo(testcase_id, 
                                    TEST_MDMTHUMBNAILCACHE_INVALID_REGION_ID,
                                    TEST_MDMTHUMBNAILCACHE_VERSION,
                                    TEST_MDMTHUMBNAILCACHE_CATALOGUE_ID,
                                    &loc_cfg);
        if(status != OK)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_001_CfgDataAcqWithInvalidRegId", 
            "APIMdmConfigureDataAcquisitionParam called"));
		mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,
														&loc_cfg,
														&media_cfg_data); /* BB: not required if url given */
        if(mdm_status == API_MDM_STATUS_INVALID_PARAMETER)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_001_CfgDataAcqWithInvalidRegId", 
                "returned INVALID_PARAMETER which is expected behaviour, mdm_status:[0x%x]", 
                mdm_status));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_001_CfgDataAcqWithInvalidRegId", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;
            break;
        }
    }while(0);
    
    /* test case validation */
    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_001_CfgDataAcqWithInvalidRegId", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_001_CfgDataAcqWithInvalidRegId", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_001_CfgDataAcqWithInvalidRegId", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));
    
    return(status);
}

/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_002_CfgDataAcqWithNULLDataCfg()
* 
*
*  Description     : Test to check for configure data acquistion with null 
*                    image data config
*                    [steps]:
*                    1)Configure Data Acquisition params
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_002_CfgDataAcqWithNULLDataCfg(ULONG testcase_id)
{
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg = {0};
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS sys_status = OK;
    STATUS status = OK;
	uint32_t num_localization = 3;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_002_CfgDataAcqWithNULLDataCfg", 
        "[TC_id]:[%u] ----- Entry", testcase_id));

    do
    {
        /* cfg localization info params */
        status = Test_MDMTHUMBNAILCACHE_CfgLocInfo(testcase_id, 
                                            TEST_MDMTHUMBNAILCACHE_REGION_ID, 
                                            TEST_MDMTHUMBNAILCACHE_VERSION,
                                            TEST_MDMTHUMBNAILCACHE_CATALOGUE_ID,
                                            &loc_cfg);
        if(status != OK)
        {
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_002_CfgDataAcqWithNULLDataCfg", 
            "APIMdmConfigureDataAcquisitionParam called"));
		mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,
														&loc_cfg,
														NULL); /* BB: not required if url given */
        if(mdm_status == API_MDM_STATUS_INVALID_PARAMETER)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_002_CfgDataAcqWithNULLDataCfg", 
                "returned INVALID_PARAMETER which is expected behaviour, mdm_status:[0x%x]", 
                mdm_status));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_002_CfgDataAcqWithNULLDataCfg", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;
            break;
        }
    }while(0);

	status = Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles(testcase_id,
										TEST_MDMTHUMBNAILCACHE_INVALID_HANDLE, 
										SYSTEMSTRING_NULL_HANDLE,
										&loc_cfg);
	if(status != OK)
	{
    	/* do nothing */
	}		

    /* test case validation */
    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_002_CfgDataAcqWithNULLDataCfg", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_002_CfgDataAcqWithNULLDataCfg", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_002_CfgDataAcqWithNULLDataCfg", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_003_CfgDataAcqWithNULLLocInfo()
* 
*
*  Description     : Test to check for configure data acquistion with null 
*                    localisation info 
*                    [steps]:
*                    1)Configure Data Acquisition params
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_003_CfgDataAcqWithNULLLocInfo(ULONG testcase_id)
{
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    STATUS status = OK;
	uint32_t num_localization = 3;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_003_CfgDataAcqWithNULLLocInfo", 
        "[TC_id]:[%u] ----- Entry", testcase_id));

    media_cfg_data.src_type = 
			API_MDM_RETRIEVAL_SOURCE_HTTP;
    media_cfg_data.asset_config.asset_type = 
			API_MDM_ASSET_TYPE_IMAGE;
    media_cfg_data.asset_config.asset_property = 
            API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
    media_cfg_data.minor_type.tag = 
			API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
    media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
            API_MDM_ASSET_IMAGE_MASK_1;

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_003_CfgDataAcqWithNULLLocInfo", 
        "APIMdmConfigureDataAcquisitionParam called"));
	mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,
													NULL,
													&media_cfg_data); /* BB: not required if url given */
    if(mdm_status == API_MDM_STATUS_INVALID_PARAMETER)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_003_CfgDataAcqWithNULLLocInfo", 
            "returned INVALID_PARAMETER which is expected behaviour, mdm_status:[0x%x]", 
            mdm_status));
        status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_003_CfgDataAcqWithNULLLocInfo", 
            "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
            mdm_status));
        status = NOT_OK;
    }
    
    /* test case validation */
    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_003_CfgDataAcqWithNULLLocInfo", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_003_CfgDataAcqWithNULLLocInfo", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_003_CfgDataAcqWithNULLLocInfo", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_004_CfgDataAcqWithInvalidSrc()
* 
*
*  Description     : Test to check for configure data acquistion with invalid 
*                    source
*                    [steps]:
*                    1)Configure Data Acquisition params
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_004_CfgDataAcqWithInvalidSrc(ULONG testcase_id)
{
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg = {0};
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS sys_status = OK;
    STATUS status = OK;
	uint32_t num_localization = 3;
    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_004_CfgDataAcqWithInvalidSrc", 
        "[TC_id]:[%u] ----- Entry", testcase_id));

    do
    {
        /* cfg media params */
        media_cfg_data.src_type = 
        		TEST_MDMTHUMBNAILCACHE_INVALID_SRC_TYPE;
        media_cfg_data.asset_config.asset_type = 
				API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data.asset_config.asset_property = 
                API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
        media_cfg_data.minor_type.tag = 
				API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
               	API_MDM_ASSET_IMAGE_MASK_1;

        /* cfg localization info params */
        status = Test_MDMTHUMBNAILCACHE_CfgLocInfo(testcase_id, 
                                            TEST_MDMTHUMBNAILCACHE_REGION_ID,
                                            TEST_MDMTHUMBNAILCACHE_VERSION,
                                            TEST_MDMTHUMBNAILCACHE_CATALOGUE_ID,
                                            &loc_cfg);
        if(status != OK)
        {
           break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_004_CfgDataAcqWithInvalidSrc", 
            "APIMdmConfigureDataAcquisitionParam called"));
		mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,
														&loc_cfg,
														&media_cfg_data); /* BB: not required if url given */
        if(mdm_status == API_MDM_STATUS_INVALID_PARAMETER)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_004_CfgDataAcqWithInvalidSrc", 
                "returned INVALID_PARAMETER which is expected behaviour, mdm_status:[0x%x]", 
                mdm_status));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_004_CfgDataAcqWithInvalidSrc", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;
            break;
        }
    }while(0);

	status = Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles(testcase_id,
										TEST_MDMTHUMBNAILCACHE_INVALID_HANDLE, 
										SYSTEMSTRING_NULL_HANDLE,
										&loc_cfg);
	if(status != OK)
	{
    	/* do nothing */
	}		
    
    /* test case validation */
    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_004_CfgDataAcqWithInvalidSrc", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_004_CfgDataAcqWithInvalidSrc", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_004_CfgDataAcqWithInvalidSrc", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_005_CfgDataAcqWithInvalidAssetType()
* 
*
*  Description     : Test to check for configure data acquistion with invalid 
*                    asset type
*                    [steps]:
*                    1)Configure Data Acquisition params
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_005_CfgDataAcqWithInvalidAssetType(ULONG testcase_id)
{
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg = {0};
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS sys_status = OK;
    STATUS status = OK;
	uint32_t num_localization = 3;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_005_CfgDataAcqWithInvalidAssetType", 
        "[TC_id]:[%u] ----- Entry", testcase_id));

    do
    {   
        /* cfg media params */
        media_cfg_data.src_type = 
        		API_MDM_RETRIEVAL_SOURCE_HTTP;
        media_cfg_data.asset_config.asset_type = 
               	TEST_MDMTHUMBNAILCACHE_INVALID_ASSET_TYPE;
        media_cfg_data.asset_config.asset_property = 
                API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
        media_cfg_data.minor_type.tag = 
				API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
                API_MDM_ASSET_IMAGE_MASK_1;

        /* cfg localization info params */
        status = Test_MDMTHUMBNAILCACHE_CfgLocInfo(testcase_id, 
                                            TEST_MDMTHUMBNAILCACHE_REGION_ID,
                                            TEST_MDMTHUMBNAILCACHE_VERSION,
                                            TEST_MDMTHUMBNAILCACHE_CATALOGUE_ID,
                                            &loc_cfg);
        if(status != OK)
        {
            break;
        }
    
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_005_CfgDataAcqWithInvalidAssetType", 
            "APIMdmConfigureDataAcquisitionParam called"));
		mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,
														&loc_cfg,
														&media_cfg_data); /* BB: not required if url given */
        if(mdm_status == API_MDM_STATUS_INVALID_PARAMETER)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_005_CfgDataAcqWithInvalidAssetType", 
                "returned INVALID_PARAMETER which is expected behaviour, mdm_status:[0x%x]", 
                mdm_status));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_005_CfgDataAcqWithInvalidAssetType", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;
            break;
        }
    }while(0);

	status = Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles(testcase_id,
										TEST_MDMTHUMBNAILCACHE_INVALID_HANDLE, 
										SYSTEMSTRING_NULL_HANDLE,
										&loc_cfg);
	if(status != OK)
	{
    	/* do nothing */
	}		

    /* test case validation */
    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_005_CfgDataAcqWithInvalidAssetType", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_005_CfgDataAcqWithInvalidAssetType", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_005_CfgDataAcqWithInvalidAssetType", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_006_CfgDataAcqWithInvalidAssetProp()
* 
*
*  Description     : Test to check for configure data acquistion with invalid 
*                    asset property
*                    [steps]:
*                    1)Configure Data Acquisition params
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_006_CfgDataAcqWithInvalidAssetProp(ULONG testcase_id)
{
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg = {0};
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS sys_status = OK;
    STATUS status = OK;
	uint32_t num_localization = 3;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_006_CfgDataAcqWithInvalidAssetProp", 
        "[TC_id]:[%u] ----- Entry", testcase_id));

    do
    {

        /* cfg media params */
        media_cfg_data.src_type = 
        		API_MDM_RETRIEVAL_SOURCE_HTTP;
        media_cfg_data.asset_config.asset_type = 
				API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data.asset_config.asset_property = 
                TEST_MDMTHUMBNAILCACHE_INVALID_ASSET_PROP;
        media_cfg_data.minor_type.tag = 
				API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
                API_MDM_ASSET_IMAGE_MASK_1;

        /* cfg localization info params */
        status = Test_MDMTHUMBNAILCACHE_CfgLocInfo(testcase_id, 
                                            TEST_MDMTHUMBNAILCACHE_REGION_ID, 
                                            TEST_MDMTHUMBNAILCACHE_VERSION,
                                            TEST_MDMTHUMBNAILCACHE_CATALOGUE_ID,
                                            &loc_cfg);
        if(status != OK)
        {
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_006_CfgDataAcqWithInvalidAssetProp", 
            "APIMdmConfigureDataAcquisitionParam called"));
		mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,
														&loc_cfg,
														&media_cfg_data); /* BB: not required if url given */
        if(mdm_status == API_MDM_STATUS_INVALID_PARAMETER)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_006_CfgDataAcqWithInvalidAssetProp", 
                "returned INVALID_PARAMETER which is expected behaviour, mdm_status:[0x%x]", 
                mdm_status));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_006_CfgDataAcqWithInvalidAssetProp", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;
            break;
        }
    }while(0);

	/* destroy data */
	status = Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles(testcase_id,
										TEST_MDMTHUMBNAILCACHE_INVALID_HANDLE, 
										SYSTEMSTRING_NULL_HANDLE,
										&loc_cfg);
	if(status != OK)
	{
    	/* do nothing */
	}		
    
    /* test case validation */
    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_006_CfgDataAcqWithInvalidAssetProp", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_006_CfgDataAcqWithInvalidAssetProp", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_006_CfgDataAcqWithInvalidAssetProp", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));

    return(status);
}

#if 0 /* SB: as of now, not valid for thumbnail caching */
/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_007_CfgDataAcqWithInvalidAssetInfoTag()
* 
*
*  Description     : Test to check for configure data acquistion with invalid 
*                    asset info tag
*                    [steps]:
*                    1)Configure Data Acquisition params
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_007_CfgDataAcqWithInvalidAssetInfoTag(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg = {0};
    SYSTEM_STATUS sys_status;
    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_007_CfgDataAcqWithInvalidAssetInfoTag", 
        "[TC_id]:[%u] ----- Entry", testcase_id));

    do
    {

        /* cfg media params */
        media_cfg_data.src_type = 
        		API_MDM_RETRIEVAL_SOURCE_HTTP;
        media_cfg_data.asset_config.asset_type = 
				API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data.asset_config.asset_property = 
                API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
        media_cfg_data.minor_type.tag = 
               	TEST_MDMTHUMBNAILCACHE_INVALID_ASSET_INFO_TAG;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
                API_MDM_ASSET_IMAGE_MASK_1;

        /* cfg localization info params */
        status = Test_MDMTHUMBNAILCACHE_CfgLocInfo(testcase_id, 
                                                TEST_MDMTHUMBNAILCACHE_REGION_ID, 
                                                &loc_cfg);
        if(status != OK)
        {
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_007_CfgDataAcqWithInvalidAssetInfoTag", 
            "APIMdmConfigureDataAcquisitionParam called"));
        mdm_status = APIMdmConfigureDataAcquisitionParam(&media_cfg_data,
                                                        &loc_cfg);
        if(mdm_status == API_MDM_STATUS_INVALID_PARAMETER)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_007_CfgDataAcqWithInvalidAssetInfoTag", 
                "returned INVALID_PARAMETER which is expected behaviour, mdm_status:[0x%x]", 
                mdm_status));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_007_CfgDataAcqWithInvalidAssetInfoTag", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;
            break;
        }

        /* destroy sys string handle */
        sys_status = SYSTEMSTRING_Destroy(loc_cfg.info.config_info.region_id);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_007_CfgDataAcqWithInvalidAssetInfoTag", 
                "!!!!! SYSTEMSTRING_Destroy failed, sys_status:[0x%x]",
                sys_status));

            status = NOT_OK;
            break;
        }
        loc_cfg.info.region_id = SYSTEMSTRING_NULL_HANDLE;

    }while(0);

    /* destroy handles if not done before */
    if(loc_cfg.info.region_id != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(loc_cfg.info.region_id);
    }
    
    /* test case validation */
    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_007_CfgDataAcqWithInvalidAssetInfoTag", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_007_CfgDataAcqWithInvalidAssetInfoTag", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_007_CfgDataAcqWithInvalidAssetInfoTag", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_008_CfgDataAcqWithInvalidAssetImageMask()
* 
*
*  Description     : Test to check for configure data acquistion with invalid 
*                    asset image mask
*                    [steps]:
*                    1)Configure Data Acquisition params
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_008_CfgDataAcqWithInvalidAssetImageMask(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg = {0};
    SYSTEM_STATUS sys_status;
    

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_008_CfgDataAcqWithInvalidAssetImageMask", 
        "[TC_id]:[%u] ----- Entry", testcase_id));

    do
    {

        /* cfg media params */
        media_cfg_data.src_type = 
        		API_MDM_RETRIEVAL_SOURCE_HTTP;
        media_cfg_data.asset_config.asset_type = 
				API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data.asset_config.asset_property = 
                API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
        media_cfg_data.minor_type.tag = 
				API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
                TEST_MDMTHUMBNAILCACHE_INVALID_ASSET_IMAGE_MASK;

        /* cfg localization info params */
        status = Test_MDMTHUMBNAILCACHE_CfgLocInfo(testcase_id, 
                                                TEST_MDMTHUMBNAILCACHE_REGION_ID, 
                                                &loc_cfg);
        if(status != OK)
        {
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_008_CfgDataAcqWithInvalidAssetImageMask", 
            "APIMdmConfigureDataAcquisitionParam called"));
        mdm_status = APIMdmConfigureDataAcquisitionParam(&media_cfg_data,
                                                        &loc_cfg);
        if(mdm_status == API_MDM_STATUS_INVALID_PARAMETER)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_008_CfgDataAcqWithInvalidAssetImageMask", 
                "returned INVALID_PARAMETER which is expected behaviour, mdm_status:[0x%x]", 
                mdm_status));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_008_CfgDataAcqWithInvalidAssetImageMask", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;
            break;
        }

        /* destroy sys string handle */
        sys_status = SYSTEMSTRING_Destroy(loc_cfg.info.region_id);
        if(sys_status != SYSTEMSTRING_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_008_CfgDataAcqWithInvalidAssetImageMask", 
                "!!!!! SYSTEMSTRING_Destroy failed, sys_status:[0x%x]",
                sys_status));

            status = NOT_OK;
            break;
        }
        loc_cfg.info.region_id = SYSTEMSTRING_NULL_HANDLE;
        
    }while(0);

    /* destroy handles if not done before */
    if(loc_cfg.info.region_id != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(loc_cfg.info.region_id);
    }

    /* test case validation */
    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_008_CfgDataAcqWithInvalidAssetImageMask", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_008_CfgDataAcqWithInvalidAssetImageMask", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_008_CfgDataAcqWithInvalidAssetImageMask", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));

    return(status);
}
#endif

/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_009_ReqMetaWithAssetCfgParamAsNULL()
* 
*
*  Description     : Test to check for Request Metadata with asset config param 
*                    as null
*                    [steps]:
*                    1)Configure Data Acquisition params
*                    2)Request Metadata with asset config param as null
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_009_ReqMetaWithAssetCfgParamAsNULL(ULONG testcase_id)
{
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_IMAGE_DATA_INFO image_data_info = {0};
    API_MDM_ASSET_CONFIG_PARAMS asset_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg = {0};
    API_MDM_HANDLE req_handle = TEST_MDMTHUMBNAILCACHE_INVALID_HANDLE;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS sys_status = OK;
    STATUS status = OK;
    SYSTEMSTRING_Handle sys_str_handle = NULL;
	uint32_t num_localization = 3;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_009_ReqMetaWithAssetCfgParamAsNULL", 
        "[TC_id]:[%u] ----- Entry", testcase_id));

    do
    {

        /* cfg media params */
        media_cfg_data.src_type = 
        		API_MDM_RETRIEVAL_SOURCE_HTTP;
        media_cfg_data.asset_config.asset_type = 
				API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data.asset_config.asset_property = 
                API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
        media_cfg_data.minor_type.tag = 
				API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
                API_MDM_ASSET_IMAGE_MASK_1;

        /* cfg localization info params */
        status = Test_MDMTHUMBNAILCACHE_CfgLocInfo(testcase_id, 
                                            TEST_MDMTHUMBNAILCACHE_REGION_ID,
                                            TEST_MDMTHUMBNAILCACHE_VERSION,
                                            TEST_MDMTHUMBNAILCACHE_CATALOGUE_ID,
                                            &loc_cfg);
        if(status != OK)
        {
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_009_ReqMetaWithAssetCfgParamAsNULL", 
            "APIMdmConfigureDataAcquisitionParam called"));
		mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,
														&loc_cfg,
														&media_cfg_data); /* BB: not required if url given */
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_009_ReqMetaWithAssetCfgParamAsNULL", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;
        
            break;
        }

        /* create sys str handle for image_uri */
        status = Test_MDMTHUMBNAILCACHE_SysStrCreate(TEST_MDMTHUMBNAILCACHE_IMAGE_URL,
                                					&sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_009_ReqMetaWithAssetCfgParamAsNULL", 
                "!!!!! Test_MDMTHUMBNAILCACHE_SysStrCreate FAILED, status:[%d]", 
                status));

            status = NOT_OK;
        }       
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_009_ReqMetaWithAssetCfgParamAsNULL", 
            "Test_MDMTHUMBNAILCACHE_SysStrCreate, sys_str_handle:[0x%x]", 
            sys_str_handle));

        image_data_info.locator_details = (API_MDM_ASSET_LOCATOR *)APIMalloc
                                                (sizeof(API_MDM_ASSET_LOCATOR));
        if(NULL == image_data_info.locator_details)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_009_ReqMetaWithAssetCfgParamAsNULL", 
                "!!!!! APIMalloc failed for locator_details"));
            status = NOT_OK;
            break;
        }
        memset(image_data_info.locator_details, 
                0x00, 
                sizeof(API_MDM_ASSET_LOCATOR));

        /* content_identifier */
        status = Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid(
        													testcase_id,
                                                            &image_data_info);
        if(status != OK)
        {               
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_009_ReqMetaWithAssetCfgParamAsNULL",
                "!!!!! Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid Failed, status:[0x%x]",                
                status));   
            
            status = NOT_OK;
            break;
        }

        /* retrieve metadata */
        image_data_info.image_mask = 
        		API_MDM_ASSET_IMAGE_MASK_1;
        image_data_info.acqusition_mask = 
                API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND;
        image_data_info.num_locator = 1;
        image_data_info.locator_details->locator.locator_type = 
               	API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;
        image_data_info.locator_details->image_uri = 
				sys_str_handle;
        image_data_info.user_context = 999;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_009_ReqMetaWithAssetCfgParamAsNULL", 
            "APIMdmRequestMetaData called"));
        mdm_status = APIMdmRequestMetaData(NULL, 
                                            &image_data_info, 
                                            Test_MDMTHUMBNAILCACHE_Listener, 
                                            &req_handle);
        if(mdm_status == API_MDM_STATUS_INVALID_PARAMETER)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_009_ReqMetaWithAssetCfgParamAsNULL", 
                "returned INVALID_PARAMETER which is expected behaviour, mdm_status:[0x%x]", 
                mdm_status));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_009_ReqMetaWithAssetCfgParamAsNULL", 
                "!!!!! APIMdmRequestMetaData FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;

            break;
        }
    }while(0);

	/* destroy data */
	status = Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles(testcase_id,
														req_handle, 
														sys_str_handle,
														&loc_cfg);
	if(status != OK)
	{
    	/* do nothing */
	}		

	/* memory free for locator details */
    if(image_data_info.locator_details != NULL)
    {
        APIFree(image_data_info.locator_details);
    }

    /* test case validation */
    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_009_ReqMetaWithAssetCfgParamAsNULL", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_009_ReqMetaWithAssetCfgParamAsNULL", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_009_ReqMetaWithAssetCfgParamAsNULL", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_010_ReqMetaWithImageDataInfoAsNULL()
* 
*
*  Description     : Test to check for Request Metadata with image data info as 
*                    null
*                    [steps]:
*                    1)Configure Data Acquisition params
*                    2)Request Metadata with image data info as null
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_010_ReqMetaWithImageDataInfoAsNULL(ULONG testcase_id)
{
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_ASSET_CONFIG_PARAMS asset_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg = {0};
    API_MDM_HANDLE req_handle = TEST_MDMTHUMBNAILCACHE_INVALID_HANDLE;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS sys_status = OK;
    STATUS status = OK;
	uint32_t num_localization = 3;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_010_ReqMetaWithImageDataInfoAsNULL", 
        "[TC_id]:[%u] ----- Entry", testcase_id));

    do
    {
        /* config data */
        media_cfg_data.src_type = 
        		API_MDM_RETRIEVAL_SOURCE_HTTP;
        media_cfg_data.asset_config.asset_type = 
				API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data.asset_config.asset_property = 
                API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
        media_cfg_data.minor_type.tag = 
				API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
                API_MDM_ASSET_IMAGE_MASK_1;

        /* cfg localization info params */
        status = Test_MDMTHUMBNAILCACHE_CfgLocInfo(testcase_id, 
                                            TEST_MDMTHUMBNAILCACHE_REGION_ID, 
                                            TEST_MDMTHUMBNAILCACHE_VERSION,
                                            TEST_MDMTHUMBNAILCACHE_CATALOGUE_ID,
                                            &loc_cfg);
        if(status != OK)
        {
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_010_ReqMetaWithImageDataInfoAsNULL", 
            "APIMdmConfigureDataAcquisitionParam called"));
		mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,
														&loc_cfg,
														&media_cfg_data); /* BB: not required if url given */
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_010_ReqMetaWithImageDataInfoAsNULL", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;
        
            break;
        }
    
#if 1 /* BB: not compulsory */
        asset_cfg_data.asset_type = API_MDM_ASSET_TYPE_IMAGE;
        asset_cfg_data.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
#endif

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_010_ReqMetaWithImageDataInfoAsNULL", 
            "APIMdmRequestMetaData called"));
        mdm_status = APIMdmRequestMetaData(&asset_cfg_data, 
                                            NULL, 
                                            Test_MDMTHUMBNAILCACHE_Listener, 
                                            &req_handle);
        if(mdm_status == API_MDM_STATUS_INVALID_PARAMETER)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_010_ReqMetaWithImageDataInfoAsNULL", 
                "returned INVALID_PARAMETER which is expected behaviour, mdm_status:[0x%x]", 
                mdm_status));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_010_ReqMetaWithImageDataInfoAsNULL", 
                "!!!!! APIMdmRequestMetaData FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;
            
            break;
        }
    }while(0);

	/* destroy data */
	status = Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles(testcase_id,
														req_handle, 
														SYSTEMSTRING_NULL_HANDLE,
														&loc_cfg);
	if(status != OK)
	{
    	/* do nothing */
	}		

    /* test case validation */
    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_010_ReqMetaWithImageDataInfoAsNULL", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_010_ReqMetaWithImageDataInfoAsNULL", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_010_ReqMetaWithImageDataInfoAsNULL", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_011_ReqMetaWithListenerAsNULL()
* 
*
*  Description     : Test to check for Request Metadata with listener as Null
*                    [steps]:
*                    1)Configure Data Acquisition params
*                    2)Request Metadata with listener as null
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_011_ReqMetaWithListenerAsNULL(ULONG testcase_id) 
{
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_IMAGE_DATA_INFO image_data_info = {0};
    API_MDM_ASSET_CONFIG_PARAMS asset_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg = {0};
    API_MDM_HANDLE req_handle = TEST_MDMTHUMBNAILCACHE_INVALID_HANDLE;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS sys_status = OK;
    STATUS status = OK;
    SYSTEMSTRING_Handle sys_str_handle = NULL;
    SYSTEMLOCATOR_Handle content_id[1] = {SYSTEMLOCATOR_NULL_HANDLE};
	uint32_t num_localization = 3;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_011_ReqMetaWithListenerAsNULL", 
        "[TC_id]:[%u] ----- Entry", testcase_id));

    do
    {
        /* config data */
        media_cfg_data.src_type = 
        		API_MDM_RETRIEVAL_SOURCE_HTTP;
        media_cfg_data.asset_config.asset_type = 
				API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data.asset_config.asset_property = 
                API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
        media_cfg_data.minor_type.tag = 
				API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
                API_MDM_ASSET_IMAGE_MASK_1;

        /* cfg localization info params */
        status = Test_MDMTHUMBNAILCACHE_CfgLocInfo(testcase_id, 
                                            TEST_MDMTHUMBNAILCACHE_REGION_ID, 
                                            TEST_MDMTHUMBNAILCACHE_VERSION,
                                            TEST_MDMTHUMBNAILCACHE_CATALOGUE_ID,
                                            &loc_cfg);
        if(status != OK)
        {
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_011_ReqMetaWithListenerAsNULL", 
            "APIMdmConfigureDataAcquisitionParam called"));
		mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,
														&loc_cfg,
														&media_cfg_data); /* BB: not required if url given */
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_011_ReqMetaWithListenerAsNULL", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;
        
            break;
        }

        /* create sys str handle for image_uri */
        status = Test_MDMTHUMBNAILCACHE_SysStrCreate(TEST_MDMTHUMBNAILCACHE_IMAGE_URL, 
                                					&sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_011_ReqMetaWithListenerAsNULL", 
                "!!!!! Test_MDMTHUMBNAILCACHE_SysStrCreate FAILED, status:[%d]", 
                status));

            status = NOT_OK;
        }       
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_011_ReqMetaWithListenerAsNULL", 
            "Test_MDMTHUMBNAILCACHE_SysStrCreate, sys_str_handle:[0x%x]", 
            sys_str_handle));

        image_data_info.locator_details = (API_MDM_ASSET_LOCATOR *)APIMalloc
                                                (sizeof(API_MDM_ASSET_LOCATOR));

        if(NULL == image_data_info.locator_details)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_011_ReqMetaWithListenerAsNULL", 
                "!!!!! APIMalloc failed for locator_details"));
            status = NOT_OK;
            break;
        }
        memset(image_data_info.locator_details, 
                0x00, 
                sizeof(API_MDM_ASSET_LOCATOR));

        /* content_identifier */
        status = Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid(
        													testcase_id,
                                                            &image_data_info);
        if(status != OK)
        {               
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_011_ReqMetaWithListenerAsNULL",
                "!!!!! Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid Failed, status:[0x%x]",                
                status));   
            
            status = NOT_OK;
            break;
        }

        /* retrieve metadata */
        image_data_info.image_mask = 
        		API_MDM_ASSET_IMAGE_MASK_1;
        image_data_info.acqusition_mask = 
                API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND;
        image_data_info.num_locator = 
				1;
        image_data_info.locator_details->locator.locator_type = 
                API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;
        image_data_info.locator_details->image_uri = 
				sys_str_handle;
        image_data_info.user_context = 999;

        asset_cfg_data.asset_type = API_MDM_ASSET_TYPE_IMAGE;
        asset_cfg_data.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_011_ReqMetaWithListenerAsNULL", 
            "APIMdmRequestMetaData called"));
        mdm_status = APIMdmRequestMetaData(&asset_cfg_data, 
                                            &image_data_info, 
                                            NULL, 
                                            &req_handle);
        if(mdm_status == API_MDM_STATUS_INVALID_PARAMETER)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_011_ReqMetaWithListenerAsNULL", 
                "returned INVALID_PARAMETER which is expected behaviour, mdm_status:[0x%x]", 
                mdm_status));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_011_ReqMetaWithListenerAsNULL", 
                "!!!!! APIMdmRequestMetaData FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;

            break;
        }

    }while(0);  

	/* destroy data */
	status = Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles(testcase_id,
														req_handle, 
														sys_str_handle,
														&loc_cfg);
	if(status != OK)
	{
    	/* do nothing */
	}		

	/* memory free for locator details */
    if(image_data_info.locator_details != NULL)
    {
        APIFree(image_data_info.locator_details);
    }

    /* test case validation */
    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_011_ReqMetaWithListenerAsNULL", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_011_ReqMetaWithListenerAsNULL", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_011_ReqMetaWithListenerAsNULL", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_012_ReqMetaWithReqHandleAsNULL()
* 
*
*  Description     : Test to check for Request Metadata with request handle as 
*                    Null
*                    [steps]:
*                    1)Configure Data Acquisition params
*                    2)Request Metadata with request handle as null
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_012_ReqMetaWithReqHandleAsNULL(ULONG testcase_id) 
{
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_IMAGE_DATA_INFO image_data_info = {0};
    API_MDM_ASSET_CONFIG_PARAMS asset_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg = {0};
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    API_MDM_HANDLE req_handle = TEST_MDMTHUMBNAILCACHE_INVALID_HANDLE;
    SYSTEM_STATUS sys_status = OK;
    STATUS status = OK;
    SYSTEMSTRING_Handle sys_str_handle = NULL;
    SYSTEMLOCATOR_Handle content_id[1] = {SYSTEMLOCATOR_NULL_HANDLE};
	uint32_t num_localization = 3;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_012_ReqMetaWithReqHandleAsNULL", 
        "[TC_id]:[%u] ----- Entry", testcase_id));

    do
    {
        /* config data */
        media_cfg_data.src_type = 
        		API_MDM_RETRIEVAL_SOURCE_HTTP;
        media_cfg_data.asset_config.asset_type = 
				API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data.asset_config.asset_property = 
               	API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
        media_cfg_data.minor_type.tag = 
				API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
                API_MDM_ASSET_IMAGE_MASK_1;

        /* cfg localization info params */
        status = Test_MDMTHUMBNAILCACHE_CfgLocInfo(testcase_id, 
                                            TEST_MDMTHUMBNAILCACHE_REGION_ID, 
                                            TEST_MDMTHUMBNAILCACHE_VERSION,
                                            TEST_MDMTHUMBNAILCACHE_CATALOGUE_ID,
                                            &loc_cfg);
        if(status != OK)
        {
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_012_ReqMetaWithReqHandleAsNULL", 
            "APIMdmConfigureDataAcquisitionParam called"));
		mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,
														&loc_cfg,
														&media_cfg_data); /* BB: not required if url given */
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_012_ReqMetaWithReqHandleAsNULL", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;
        
            break;
        }

        /* create sys str handle for image_uri */
        status = Test_MDMTHUMBNAILCACHE_SysStrCreate(TEST_MDMTHUMBNAILCACHE_IMAGE_URL, 
                            						&sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_012_ReqMetaWithReqHandleAsNULL", 
                "!!!!! Test_MDMTHUMBNAILCACHE_SysStrCreate FAILED, status:[%d]", 
                status));

            status = NOT_OK;
        }       
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_012_ReqMetaWithReqHandleAsNULL", 
            "Test_MDMTHUMBNAILCACHE_SysStrCreate, sys_str_handle:[0x%x]", 
            sys_str_handle));

        image_data_info.locator_details = (API_MDM_ASSET_LOCATOR *)APIMalloc
                                                (sizeof(API_MDM_ASSET_LOCATOR));

        if(NULL == image_data_info.locator_details)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_012_ReqMetaWithReqHandleAsNULL", 
                "!!!!! APIMalloc failed for locator_details"));
            status = NOT_OK;
            break;
        }
        memset(image_data_info.locator_details, 
                0x00, 
                sizeof(API_MDM_ASSET_LOCATOR));

        /* content_identifier */
        status = Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid(
        													testcase_id,
                                                            &image_data_info);
        if(status != OK)
        {               
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_012_ReqMetaWithReqHandleAsNULL",
                "!!!!! Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid Failed, status:[0x%x]",                
                status));   
            
            status = NOT_OK;
            break;
        }

        /* retrieve metadata */
        image_data_info.image_mask = 
        		API_MDM_ASSET_IMAGE_MASK_1;
        image_data_info.acqusition_mask = 
                API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND;
        image_data_info.num_locator = 1;
        image_data_info.locator_details->locator.locator_type = 
                API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;
        image_data_info.locator_details->image_uri = 
				sys_str_handle;
        image_data_info.user_context = 999;

        asset_cfg_data.asset_type = API_MDM_ASSET_TYPE_IMAGE;
        asset_cfg_data.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_012_ReqMetaWithReqHandleAsNULL", 
            "APIMdmRequestMetaData called"));
        mdm_status = APIMdmRequestMetaData(&asset_cfg_data, 
                                            &image_data_info, 
                                            Test_MDMTHUMBNAILCACHE_Listener, 
                                            NULL);
        if(mdm_status == API_MDM_STATUS_INVALID_PARAMETER)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_012_ReqMetaWithReqHandleAsNULL", 
                "returned INVALID_PARAMETER which is expected behaviour, mdm_status:[0x%x]", 
                mdm_status));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_012_ReqMetaWithReqHandleAsNULL", 
                "!!!!! APIMdmRequestMetaData FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;

            break;
        }        
    }while(0);  

	/* destroy data */
	status = Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles(testcase_id,
														req_handle, 
														sys_str_handle,
														&loc_cfg);
	if(status != OK)
	{
    	/* do nothing */
	}		

	/* memory free for locator details */
    if(image_data_info.locator_details != NULL)
    {
        APIFree(image_data_info.locator_details);
    }

    /* test case validation */
    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_012_ReqMetaWithReqHandleAsNULL", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_012_ReqMetaWithReqHandleAsNULL", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_012_ReqMetaWithReqHandleAsNULL", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_013_ReqMetaWithInvalidAssetType()
* 
*
*  Description     : Test to check for Request Metadata with invalid asset type
*                    [steps]:
*                    1)Configure Data Acquisition params
*                    2)Request Metadata with invalid asset type
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_013_ReqMetaWithInvalidAssetType(ULONG testcase_id)
{
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_IMAGE_DATA_INFO image_data_info = {0};
    API_MDM_ASSET_CONFIG_PARAMS asset_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg = {0};
    API_MDM_HANDLE req_handle = TEST_MDMTHUMBNAILCACHE_INVALID_HANDLE;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS sys_status = OK;
    STATUS status = OK;
    SYSTEMSTRING_Handle sys_str_handle = NULL;
    SYSTEMLOCATOR_Handle content_id[1] = {SYSTEMLOCATOR_NULL_HANDLE};
	uint32_t num_localization = 3;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_013_ReqMetaWithInvalidAssetType", 
        "[TC_id]:[%u] ----- Entry", testcase_id));

    do
    {
        /* config data */
        media_cfg_data.src_type = 
        		API_MDM_RETRIEVAL_SOURCE_HTTP;
        media_cfg_data.asset_config.asset_type = 
				API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data.asset_config.asset_property = 
               	API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
        media_cfg_data.minor_type.tag = 
				API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
                API_MDM_ASSET_IMAGE_MASK_1;

        /* cfg localization info params */
        status = Test_MDMTHUMBNAILCACHE_CfgLocInfo(testcase_id, 
                                            TEST_MDMTHUMBNAILCACHE_REGION_ID, 
                                            TEST_MDMTHUMBNAILCACHE_VERSION,
                                            TEST_MDMTHUMBNAILCACHE_CATALOGUE_ID,
                                            &loc_cfg);
        if(status != OK)
        {
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_013_ReqMetaWithInvalidAssetType", 
            "APIMdmConfigureDataAcquisitionParam called"));
		mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,
														&loc_cfg,
														&media_cfg_data); /* BB: not required if url given */
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_013_ReqMetaWithInvalidAssetType", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;
        
            break;
        }

        /* create sys str handle for image_uri */
        status = Test_MDMTHUMBNAILCACHE_SysStrCreate(TEST_MDMTHUMBNAILCACHE_IMAGE_URL, 
                                					&sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_013_ReqMetaWithInvalidAssetType", 
                "!!!!! Test_MDMTHUMBNAILCACHE_SysStrCreate FAILED, status:[%d]", 
                status));

            status = NOT_OK;
        }       
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_013_ReqMetaWithInvalidAssetType", 
            "Test_MDMTHUMBNAILCACHE_SysStrCreate, sys_str_handle:[0x%x]", 
            sys_str_handle));

        image_data_info.locator_details = (API_MDM_ASSET_LOCATOR *)APIMalloc
                                                (sizeof(API_MDM_ASSET_LOCATOR));

        if(NULL == image_data_info.locator_details)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_013_ReqMetaWithInvalidAssetType", 
                "!!!!! APIMalloc failed for locator_details"));
            status = NOT_OK;
            break;
        }
        memset(image_data_info.locator_details, 
                0x00, 
                sizeof(API_MDM_ASSET_LOCATOR));

        /* content_identifier */
        status = Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid(
        													testcase_id,
                                                            &image_data_info);
        if(status != OK)
        {               
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_013_ReqMetaWithInvalidAssetType",
                "!!!!! Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid Failed, status:[0x%x]",                
                status));   
            
            status = NOT_OK;
            break;
        }

        /* retrieve metadata */
        image_data_info.image_mask = 
        		API_MDM_ASSET_IMAGE_MASK_1;
        image_data_info.acqusition_mask = 
                API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND;
        image_data_info.num_locator = 1;
        image_data_info.locator_details->locator.locator_type = 
                API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;
        image_data_info.locator_details->image_uri = 
				sys_str_handle;
        image_data_info.user_context = 999;

        asset_cfg_data.asset_type = TEST_MDMTHUMBNAILCACHE_INVALID_ASSET_TYPE;
        asset_cfg_data.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_013_ReqMetaWithInvalidAssetType", 
            "APIMdmRequestMetaData called"));
        mdm_status = APIMdmRequestMetaData(&asset_cfg_data, 
                                            &image_data_info, 
                                            Test_MDMTHUMBNAILCACHE_Listener, 
                                            &req_handle);
        if(mdm_status == API_MDM_STATUS_INVALID_PARAMETER)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_013_ReqMetaWithInvalidAssetType", 
                "returned INVALID_PARAMETER which is expected behaviour, mdm_status:[0x%x]", 
                mdm_status));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_013_ReqMetaWithInvalidAssetType", 
                "!!!!! APIMdmRequestMetaData FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;

            break;
        }

    }while(0);  

	/* destroy data */
	status = Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles(testcase_id,
														req_handle, 
														SYSTEMSTRING_NULL_HANDLE,
														&loc_cfg);
	if(status != OK)
	{
    	/* do nothing */
	}		

	/* memory free for locator details */
    if(image_data_info.locator_details != NULL)
    {
        APIFree(image_data_info.locator_details);
    }

    /* test case validation */
    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_013_ReqMetaWithInvalidAssetType", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_013_ReqMetaWithInvalidAssetType", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_013_ReqMetaWithInvalidAssetType", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_014_ReqMetaWithInvalidAssetProp()
* 
*
*  Description     : Test to check for Request Metadata with invalid asset 
*                    property
*                    [steps]:
*                    1)Configure Data Acquisition params
*                    2)Request Metadata with invalid asset property
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_014_ReqMetaWithInvalidAssetProp(ULONG testcase_id)
{
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_IMAGE_DATA_INFO image_data_info = {0};
    API_MDM_ASSET_CONFIG_PARAMS asset_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg = {0};
    API_MDM_HANDLE req_handle = TEST_MDMTHUMBNAILCACHE_INVALID_HANDLE;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS sys_status = OK;
    STATUS status = OK;
    SYSTEMSTRING_Handle sys_str_handle = NULL;
    SYSTEMLOCATOR_Handle content_id[1] = {SYSTEMLOCATOR_NULL_HANDLE};
	uint32_t num_localization = 3;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_014_ReqMetaWithInvalidAssetProp", 
        "[TC_id]:[%u] ----- Entry", testcase_id));

    do
    {
        /* config data */
        media_cfg_data.src_type = 
        		API_MDM_RETRIEVAL_SOURCE_HTTP;
        media_cfg_data.asset_config.asset_type = 
				API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data.asset_config.asset_property = 
                API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
        media_cfg_data.minor_type.tag = 
				API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
                API_MDM_ASSET_IMAGE_MASK_1;

        /* cfg localization info params */
        status = Test_MDMTHUMBNAILCACHE_CfgLocInfo(testcase_id, 
                                            TEST_MDMTHUMBNAILCACHE_REGION_ID, 
                                            TEST_MDMTHUMBNAILCACHE_VERSION,
                                            TEST_MDMTHUMBNAILCACHE_CATALOGUE_ID,
                                            &loc_cfg);
        if(status != OK)
        {
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_014_ReqMetaWithInvalidAssetProp", 
            "APIMdmConfigureDataAcquisitionParam called"));
		mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,
														&loc_cfg,
														&media_cfg_data); /* BB: not required if url given */
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_014_ReqMetaWithInvalidAssetProp", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;
        
            break;
        }

        /* create sys str handle for image_uri */
        status = Test_MDMTHUMBNAILCACHE_SysStrCreate(TEST_MDMTHUMBNAILCACHE_IMAGE_URL, 
                                					&sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_014_ReqMetaWithInvalidAssetProp", 
                "!!!!! Test_MDMTHUMBNAILCACHE_SysStrCreate FAILED, status:[%d]", 
                status));

            status = NOT_OK;
        }       
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_014_ReqMetaWithInvalidAssetProp", 
            "Test_MDMTHUMBNAILCACHE_SysStrCreate, sys_str_handle:[0x%x]", 
            sys_str_handle));

        image_data_info.locator_details = (API_MDM_ASSET_LOCATOR *)APIMalloc
                                                (sizeof(API_MDM_ASSET_LOCATOR));

        if(NULL == image_data_info.locator_details)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_014_ReqMetaWithInvalidAssetProp", 
                "!!!!! APIMalloc failed for locator_details"));
            status = NOT_OK;
            break;
        }
        memset(image_data_info.locator_details, 
                0x00, 
                sizeof(API_MDM_ASSET_LOCATOR));

        /* content_identifier */
        status = Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid(
        													testcase_id,
                                                            &image_data_info);
        if(status != OK)
        {               
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_014_ReqMetaWithInvalidAssetProp",
                "!!!!! Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid Failed, status:[0x%x]",                
                status));   
            
            status = NOT_OK;
            break;
        }

        /* retrieve metadata */
        image_data_info.image_mask = 
        		API_MDM_ASSET_IMAGE_MASK_1;
        image_data_info.acqusition_mask = 
                API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND;
        image_data_info.num_locator = 1;
        image_data_info.locator_details->locator.locator_type = 
                API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;
        image_data_info.locator_details->image_uri = 
				sys_str_handle;
        image_data_info.user_context = 999;

        asset_cfg_data.asset_type = API_MDM_ASSET_TYPE_IMAGE;
        asset_cfg_data.asset_property = 
                                    TEST_MDMTHUMBNAILCACHE_INVALID_ASSET_PROP;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_014_ReqMetaWithInvalidAssetProp", 
            "APIMdmRequestMetaData called"));
        mdm_status = APIMdmRequestMetaData(&asset_cfg_data, 
                                            &image_data_info, 
                                            Test_MDMTHUMBNAILCACHE_Listener, 
                                            &req_handle);
        if(mdm_status == API_MDM_STATUS_INVALID_PARAMETER)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_014_ReqMetaWithInvalidAssetProp", 
                "returned INVALID_PARAMETER which is expected behaviour, mdm_status:[0x%x]", 
                mdm_status));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_014_ReqMetaWithInvalidAssetProp", 
                "!!!!! APIMdmRequestMetaData FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;

            break;
        }

    }while(0);  

	/* destroy data */
	status = Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles(testcase_id,
														req_handle, 
														SYSTEMSTRING_NULL_HANDLE,
														&loc_cfg);
	if(status != OK)
	{
    	/* do nothing */
	}		

	/* memory free for locator details */
    if(image_data_info.locator_details != NULL)
    {
        APIFree(image_data_info.locator_details);
    }

    /* test case validation */
    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_014_ReqMetaWithInvalidAssetProp", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_014_ReqMetaWithInvalidAssetProp", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_014_ReqMetaWithInvalidAssetProp", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_015_ReqMetaWithInvalidLocatorType()
* 
*
*  Description     : Test to check for Request Metadata with invalid locator 
*                    type
*                    [steps]:
*                    1)Configure Data Acquisition params
*                    2)Request Metadata with invalid locator type
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_015_ReqMetaWithInvalidLocatorType(ULONG testcase_id)
{
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_IMAGE_DATA_INFO image_data_info = {0};
    API_MDM_ASSET_CONFIG_PARAMS asset_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg = {0};
    API_MDM_HANDLE req_handle = TEST_MDMTHUMBNAILCACHE_INVALID_HANDLE;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS sys_status = OK;
    STATUS status = OK;
    SYSTEMSTRING_Handle sys_str_handle = NULL;
    SYSTEMLOCATOR_Handle content_id[1] = {SYSTEMLOCATOR_NULL_HANDLE};
	uint32_t num_localization = 3;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_015_ReqMetaWithInvalidLocatorType", 
        "[TC_id]:[%u] ----- Entry", testcase_id));

    do
    {
        /* config data */
        media_cfg_data.src_type = 
        		API_MDM_RETRIEVAL_SOURCE_HTTP;
        media_cfg_data.asset_config.asset_type = 
				API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data.asset_config.asset_property = 
               	API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
        media_cfg_data.minor_type.tag = 
				API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
                API_MDM_ASSET_IMAGE_MASK_1;

        /* cfg localization info params */
        status = Test_MDMTHUMBNAILCACHE_CfgLocInfo(testcase_id, 
                                            TEST_MDMTHUMBNAILCACHE_REGION_ID, 
                                            TEST_MDMTHUMBNAILCACHE_VERSION,
                                            TEST_MDMTHUMBNAILCACHE_CATALOGUE_ID,
                                            &loc_cfg);
        if(status != OK)
        {
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_015_ReqMetaWithInvalidLocatorType", 
            "APIMdmConfigureDataAcquisitionParam called"));
		mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,
														&loc_cfg,
														&media_cfg_data); /* BB: not required if url given */
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_015_ReqMetaWithInvalidLocatorType", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;
        
            break;
        }

        /* create sys str handle for image_uri */
        status = Test_MDMTHUMBNAILCACHE_SysStrCreate(TEST_MDMTHUMBNAILCACHE_IMAGE_URL, 
                                            		&sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_015_ReqMetaWithInvalidLocatorType", 
                "!!!!! Test_MDMTHUMBNAILCACHE_SysStrCreate FAILED, status:[%d]", 
                status));

            status = NOT_OK;
        }       
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_015_ReqMetaWithInvalidLocatorType", 
            "Test_MDMTHUMBNAILCACHE_SysStrCreate, sys_str_handle:[0x%x]", 
            sys_str_handle));

        image_data_info.locator_details = (API_MDM_ASSET_LOCATOR *)APIMalloc
                                                (sizeof(API_MDM_ASSET_LOCATOR));

        if(NULL == image_data_info.locator_details)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_015_ReqMetaWithInvalidLocatorType", 
                "!!!!! APIMalloc failed for locator_details"));
            status = NOT_OK;
            break;
        }
        memset(image_data_info.locator_details, 
                0x00, 
                sizeof(API_MDM_ASSET_LOCATOR));

        /* content_identifier */
        status = Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid(
        													testcase_id,
                                                            &image_data_info);
        if(status != OK)
        {               
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_015_ReqMetaWithInvalidLocatorType",
                "!!!!! Test_MDMTHUMBNAILCACHE_CfgContentIdentifierForInvalid Failed, status:[0x%x]",                
                status));   
            
            status = NOT_OK;
            break;
        }

        /* retrieve metadata */
        image_data_info.image_mask = 
        		API_MDM_ASSET_IMAGE_MASK_1;
        image_data_info.acqusition_mask = 
                API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND;
        image_data_info.num_locator = 1;
        image_data_info.locator_details->locator.locator_type = 
                TEST_MDMTHUMBNAILCACHE_INVALID_LOCATOR_TYPE;
        image_data_info.locator_details->image_uri = 
				sys_str_handle;
        image_data_info.user_context = 999;

        asset_cfg_data.asset_type = API_MDM_ASSET_TYPE_IMAGE;
        asset_cfg_data.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_015_ReqMetaWithInvalidLocatorType", 
            "APIMdmRequestMetaData called"));
        mdm_status = APIMdmRequestMetaData(&asset_cfg_data, 
                                            &image_data_info, 
                                            Test_MDMTHUMBNAILCACHE_Listener, 
                                            &req_handle);
        if(mdm_status == API_MDM_STATUS_INVALID_PARAMETER)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_015_ReqMetaWithInvalidLocatorType", 
                "returned INVALID_PARAMETER which is expected behaviour, mdm_status:[0x%x]", 
                mdm_status));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_015_ReqMetaWithInvalidLocatorType", 
                "!!!!! APIMdmRequestMetaData FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;

            break;
        }

    }while(0);  

	/* destroy data */
	status = Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles(testcase_id,
														req_handle, 
														SYSTEMSTRING_NULL_HANDLE,
														&loc_cfg);
	if(status != OK)
	{
    	/* do nothing */
	}		

	/* memory free for locator details */
    if(image_data_info.locator_details != NULL)
    {
        APIFree(image_data_info.locator_details);
    }

    /* test case validation */
    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_015_ReqMetaWithInvalidLocatorType", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_015_ReqMetaWithInvalidLocatorType", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_015_ReqMetaWithInvalidLocatorType", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));

    return(status);
}

#if 0 /* SB: As of now this scenarios is not valid */
/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle()
* 
*
*  Description     : Test to check for Request Metadata with invalid 
*                    locator handle
*                    [steps]:
*                    1)Configure Data Acquisition params
*                    2)Request Metadata with invalid locator handle
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle(ULONG testcase_id)
{
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_IMAGE_DATA_INFO image_data_info = {0};
    API_MDM_ASSET_CONFIG_PARAMS asset_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg = {0};
    API_MDM_HANDLE req_handle = TEST_MDMTHUMBNAILCACHE_INVALID_HANDLE;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS sys_status = OK;
    STATUS status = OK;
    SYSTEMSTRING_Handle sys_str_handle = NULL;
    SYSTEMLOCATOR_Handle content_id[1] = {SYSTEMLOCATOR_NULL_HANDLE};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
        "[TC_id]:[%u] ----- Entry", testcase_id));

    do
    {
        /* config data */
        media_cfg_data.src_type = API_MDM_RETRIEVAL_SOURCE_HTTP;
        media_cfg_data.asset_config.asset_type = API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data.asset_config.asset_property = 
                                        API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
        media_cfg_data.minor_type.tag = API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
                                        API_MDM_ASSET_IMAGE_MASK_1;

        /* cfg localization info params */
        status = Test_MDMTHUMBNAILCACHE_CfgLocInfo(testcase_id, 
                                            TEST_MDMTHUMBNAILCACHE_REGION_ID, 
                                            TEST_MDMTHUMBNAILCACHE_VERSION,
                                            TEST_MDMTHUMBNAILCACHE_CATALOGUE_ID,
                                            &loc_cfg);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
                "!!!!! Test_MDMTHUMBNAILCACHE_CfgLocInfo FAILED, status:[%d]", 
                status));
            
            status = NOT_OK;
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
            "APIMdmConfigureDataAcquisitionParam called"));
        mdm_status = APIMdmConfigureDataAcquisitionParam(&media_cfg_data,
                                                        &loc_cfg);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            
            status = NOT_OK;        
            break;
        }

        /* create sys str handle for image_uri */
        status = Test_MDMTHUMBNAILCACHE_SysStrCreate(TEST_MDMTHUMBNAILCACHE_IMAGE_URL, 
                                					&sys_str_handle);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
                "!!!!! Test_MDMTHUMBNAILCACHE_SysStrCreate FAILED, status:[%d]", 
                status));

            status = NOT_OK;
        }       
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
            "Test_MDMTHUMBNAILCACHE_SysStrCreate, sys_str_handle:[0x%x]", 
            sys_str_handle));

        /* create sys loc handle */
        status = Test_MDMTHUMBNAILCACHE_SysLocCreate( 
                                            SYSTEMLOCATOR_PROTOCOL_TVA,
                                            SYSTEMLOCATOR_TYPE_VOD_ASSET,
                                            &content_id[0],
                                            SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                            TEST_MDMTHUMBNAILCACHE_CONTENT_ID);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
                "!!!!! Test_MDMTHUMBNAILCACHE_SysLocCreate Failed for content_id[0], status:[%d]", 
                status));            

            status = NOT_OK;
        }       
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
            "Test_MDMTHUMBNAILCACHE_SysLocCreate, content_id[0]:[0x%x]", 
            content_id[0]));

        image_data_info.locator_details = (API_MDM_ASSET_LOCATOR *)APIMalloc
                                                (sizeof(API_MDM_ASSET_LOCATOR));

        if(NULL == image_data_info.locator_details)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
                "!!!!! APIMalloc failed for locator_details"));
            
            status = NOT_OK;
            break;
        }
        memset(image_data_info.locator_details, 
                0x00, 
                sizeof(API_MDM_ASSET_LOCATOR));

        /* retrieve metadata */
        image_data_info.image_mask = API_MDM_ASSET_IMAGE_MASK_1;
        image_data_info.acqusition_mask = 
                                    API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND;
        image_data_info.num_locator = 1;
        image_data_info.locator_details->locator.locator_type = 
                                    API_MDM_LOC_TYPE_SYS_LOCATOR;
        image_data_info.locator_details->locator.type.handle = 
                                    TEST_MDMTHUMBNAILCACHE_INVALID_LOCATOR_HANDLE;
        image_data_info.locator_details->image_uri = sys_str_handle;
        image_data_info.user_context = 999;

        asset_cfg_data.asset_type = API_MDM_ASSET_TYPE_IMAGE;
        asset_cfg_data.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
            "APIMdmRequestMetaData called"));
        mdm_status = APIMdmRequestMetaData(&asset_cfg_data, 
                                            &image_data_info, 
                                            Test_MDMTHUMBNAILCACHE_Listener, 
                                            &req_handle);
        if(mdm_status == API_MDM_STATUS_INVALID_PARAMETER)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
                "returned INVALID_PARAMETER which is expected behaviour, mdm_status:[0x%x]", 
                mdm_status));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
                "!!!!! APIMdmRequestMetaData FAILED, mdm_status:[0x%x]", 
                mdm_status));
            status = NOT_OK;

            break;
        }

        /* destroy data */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
            "Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles called"));       
        status = Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles(
                                                    testcase_id,
                                                    &sys_str_handle, 
                                                    req_handle, 
                                                    &loc_cfg);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
                "!!!!! Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles FAILED, status:[0x%x]", 
                status));
        }

        /* destroy sys locator for content id */
        if(content_id[0] != SYSTEMLOCATOR_NULL_HANDLE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
                "SYSTEMLOCATOR_Delete - called with [content_id[0]]:[0x%x]",
                content_id[0])); 

            sys_status = SYSTEMLOCATOR_Delete(content_id[0]);
            if(sys_status != SYSTEMLOCATOR_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
                    "SYSTEMLOCATOR_Delete failed for content_id[0], sys_status:[0x%x]", 
                    sys_status));
            }
        }
                
    }while(0);  

    /* destroy handles if not done before */
    if(loc_cfg.info.config_info.region_id != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(loc_cfg.info.config_info.region_id);
    }
    if(loc_cfg.info.config_info.version!= SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(loc_cfg.info.config_info.version);
    }
    if(loc_cfg.info.config_info.catalogue_id!= SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(loc_cfg.info.config_info.catalogue_id);
    }
    if(sys_str_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        sys_status = SYSTEMSTRING_Destroy(sys_str_handle);
    }

    if(image_data_info.locator_details != NULL)
    {
        APIFree(image_data_info.locator_details);
    }

    /* test case validation */
    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_016_ReqMetaWithInvalidLocatorHandle", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));

    return(status);
}
#endif

/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_017_GetMetadata()
* 
*
*  Description     : Test to get metadata
*                    [steps]:
*                    1)Configure Data Acquisition params
*                    2)Configure image data info
*                    3)Request metadata
*                    4)Destroy metadata
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_017_GetMetadata(USHORT indx)
{
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_IMAGE_DATA_INFO image_data_info = {0};
    API_MDM_ASSET_LOCATOR asset_locator = {0};
    API_MDM_ASSET_CONFIG_PARAMS asset_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg = {0};
    API_MDM_HANDLE req_handle = TEST_MDMTHUMBNAILCACHE_INVALID_HANDLE;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS sys_status = OK;
    uint32_t content_count = 0;
    STATUS status = OK;
	uint32_t num_localization = 3;
   
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_017_GetMetadata", 
        "[indx][TC_id]:[%u][%u] ----- Entry",
        indx, g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id));

    do
    {
        /* Initialize the TC validation flags to default value */
        f_test_mdmthumbnailcache_exptd_evt_flag = false;

        /* cfg media params */
        status = Test_MDMTHUMBNAILCACHE_CfgMediaParams(indx, &media_cfg_data);
        if(status != OK)
        {
            break;
        }

        /* cfg localization info params */
        status = Test_MDMTHUMBNAILCACHE_CfgLocInfo(
                    g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id, 
                    TEST_MDMTHUMBNAILCACHE_REGION_ID, 
                    TEST_MDMTHUMBNAILCACHE_VERSION,
                    TEST_MDMTHUMBNAILCACHE_CATALOGUE_ID,
                    &loc_cfg);
        if(status != OK)
        {
            break;
        }

        /* config data */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_017_GetMetadata", 
            "APIMdmConfigureDataAcquisitionParam called"));
    
		mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,
														&loc_cfg,
														&media_cfg_data); /* BB: not required if url given */
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_017_GetMetadata", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            
            status = NOT_OK;        
            break;
        }

        /* cfg image data info */
        status = Test_MDMTHUMBNAILCACHE_CfgAssetParamsAndImageDataInfo(indx, 
                                                            &image_data_info, 
                                                            &asset_cfg_data);
        if(status != OK)
        {
            break;
        }

        OSTimeDly(1000); /* This time delay is to configure data acquisition */
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_017_GetMetadata", 
            "APIMdmRequestMetaData called"));       
        mdm_status = APIMdmRequestMetaData(&asset_cfg_data, 
                                            &image_data_info, 
                                            Test_MDMTHUMBNAILCACHE_Listener, 
                                            &req_handle);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_017_GetMetadata", 
                "!!!!! APIMdmRequestMetaData FAILED, mdm_status:[0x%x]", 
                mdm_status));
            
            status = NOT_OK;        
            break;
        }
		
        /* pend for callback */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_017_GetMetadata", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_MDMTHUMBNAILCACHE_SEM_TIMEOUT);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_017_GetMetadata", 
            "APIMdmRequestMetaData, req_handle:[0x%x]", 
            req_handle));

        if(status != OK)
        {
			break;
		}
    }while(0);

	/* destroy data */
	status = Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles(
						g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id, 
						req_handle,
						SYSTEMSTRING_NULL_HANDLE, 
						&loc_cfg);
    if(status != OK)
    {
    	/* do nothing */
    }

	/* memory free for locator details */
    if(image_data_info.locator_details != NULL)
    {
        APIFree(image_data_info.locator_details);
    }
    
    /* test case validation */
    if((status == OK) && (f_test_mdmthumbnailcache_exptd_evt_flag == true))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_017_GetMetadata", "[indx][TC_id]:[%u][%u] - PASSED",
            indx, g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_017_GetMetadata", 
            "!!!!! [indx][TC_id]:[%u][%u] flag:[%d] status:[%d] - FAILED", 
            indx, g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id,
            f_test_mdmthumbnailcache_exptd_evt_flag, status));
        
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_017_GetMetadata", 
        "[indx][TC_id]:[%u][%u], status:[%d] --Exit", 
        indx, g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_031_CfgDataAcqWithInvalidCatId()
* 
*
*  Description     : Test to download images with invalid catalogue id
*                    [steps]:
*                    1)Configure Data Acquisition params (including invalid catalogue id)
*                    2)Configure image data info
*                    3)Request metadata
*                    4)Destroy metadata
*
*  Parameters      : [IN] USHORT indx
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_031_CfgDataAcqWithInvalidCatId(USHORT indx)
{
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_IMAGE_DATA_INFO image_data_info = {0};
    API_MDM_ASSET_LOCATOR asset_locator = {0};
    API_MDM_ASSET_CONFIG_PARAMS asset_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg = {0};
    API_MDM_HANDLE req_handle = TEST_MDMTHUMBNAILCACHE_INVALID_HANDLE;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS sys_status = OK;
    uint32_t content_count = 0;
    STATUS status = OK;
    SYSTEMLOCATOR_Handle hdl;
	uint32_t num_localization = 3;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_031_CfgDataAcqWithInvalidCatId", 
        "[indx][TC_id]:[%u][%u] ----- Entry",
        indx, g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id));

    do
    {
        /* Initialize the TC validation flags to default value */
        f_test_mdmthumbnailcache_exptd_evt_flag = false;

        /* cfg media params */
        status = Test_MDMTHUMBNAILCACHE_CfgMediaParams(indx, 
                                                      &media_cfg_data);
        if(status != OK)
        {
            break;
        }

        /* cfg localization info params */
        status = Test_MDMTHUMBNAILCACHE_CfgLocInfo(
                    g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id, 
                    TEST_MDMTHUMBNAILCACHE_REGION_ID, 
                    TEST_MDMTHUMBNAILCACHE_VERSION,
                    TEST_MDMTHUMBNAILCACHE_INVALID_CATALOGUE_ID,
                    &loc_cfg);
        if(status != OK)
        {
            break;
        }

        /* config data */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_031_CfgDataAcqWithInvalidCatId", 
            "APIMdmConfigureDataAcquisitionParam called"));   
		mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,
														&loc_cfg,
														&media_cfg_data); /* BB: not required if url given */
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_031_CfgDataAcqWithInvalidCatId", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            
            status = NOT_OK;        
            break;
        }

        /* cfg image data info */
        image_data_info.locator_details = (API_MDM_ASSET_LOCATOR *)APIMalloc(sizeof(API_MDM_ASSET_LOCATOR) 
                                            * g_test_mdmthumbnailcache_tc_input_params[indx].num_locators);

        if(image_data_info.locator_details == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_031_CfgDataAcqWithInvalidCatId", 
                "!!!!! APIMalloc failed for locator_details"));
            
            status = NOT_OK;
            break;
        }
        
        memset(image_data_info.locator_details, 
                0x00, 
                sizeof(API_MDM_ASSET_LOCATOR));

        status = Test_MDMTHUMBNAILCACHE_CfgAssetParamsAndImageDataInfo(indx, 
                                                            &image_data_info, 
                                                            &asset_cfg_data);
        if(status != OK)
        {
            break;
        }

        OSTimeDly(1000); /* This time delay is to configure data acquisition */
        
        /* retrieve metadata */        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_031_CfgDataAcqWithInvalidCatId", 
            "APIMdmRequestMetaData called"));       
        mdm_status = APIMdmRequestMetaData(&asset_cfg_data, 
                                            &image_data_info, 
                                            Test_MDMTHUMBNAILCACHE_Listener, 
                                            &req_handle);
        if(mdm_status != API_MDM_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMTHUMBNAILCACHE_031_CfgDataAcqWithInvalidCatId", 
                "!!!!! APIMdmRequestMetaData FAILED, mdm_status:[0x%x]", 
                mdm_status));
            
            status = NOT_OK;        
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_031_CfgDataAcqWithInvalidCatId", 
            "APIMdmRequestMetaData, req_handle:[0x%x]", 
            req_handle));

        /* pend for callback */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_031_CfgDataAcqWithInvalidCatId", "CoreDroidSemPend called"));
        CoreDroidSemPend(TEST_MDMTHUMBNAILCACHE_SEM_TIMEOUT);

    }while(0);

	/* destroy data */
	status = Test_MDMTHUMBNAILCACHE_DestroyAndFreeHandles(
						g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id,
						req_handle, 
						SYSTEMSTRING_NULL_HANDLE,
						&loc_cfg);
	if(status != OK)
	{
    	/* do nothing */
	}		

	/* memory free for locator details */
    if(image_data_info.locator_details != NULL)
    {
        APIFree(image_data_info.locator_details);
    }
    
    /* test case validation */
    if((status == OK) && (f_test_mdmthumbnailcache_exptd_evt_flag == true))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_031_CfgDataAcqWithInvalidCatId", "[indx][TC_id]:[%u][%u] - PASSED",
            indx, g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMTHUMBNAILCACHE_031_CfgDataAcqWithInvalidCatId", 
            "!!!!! [indx][TC_id]:[%u][%u] flag:[%d] status:[%d] - FAILED", 
            indx, g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id,
            f_test_mdmthumbnailcache_exptd_evt_flag, status));
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_031_CfgDataAcqWithInvalidCatId", 
        "[indx][TC_id]:[%u][%u], status:[%d] --Exit", 
        indx, g_test_mdmthumbnailcache_tc_input_params[indx].testcase_id, status));

    return(status);
}


/******************************************************************************
*
*  Function Name   : MDMTHUMBNAILCACHE_032_ValidateMediaListUrlWithTocDB()
* 
*
*  Description     : Test to check whether every URL in Media-List file (mlist) 
                     is present in Table-Of-Contents (TOC) DB
*                    [steps]:
*                    1)Open MList file using OFS APIs and TOC DB using DBEngine APIs
*                    2)Parse next URL in MList file
*                    3)Search TOC DB for URL and get the download status if present
*                    4)Update count of URLs found and not found
*                    5)Goto step-2 if next URL is available, else break
*                    6)Count of URLs not found in TOC DB must be zero
*                    7)Count of URLs found must be equal to the total entries in TOC-DB
*
*  Parameters      : [IN] USHORT indx
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*    
******************************************************************************/
STATUS MDMTHUMBNAILCACHE_033_ValidateMediaListUrlWithTocDB (ULONG testcase_id)
{
    TEST_MDMTHUMBNAILCACHE_THUMBNAIL_INFO thumbnail_info = {{0}, 0};
    TEST_MDMTHUMBNAILCACHE_URL_VALIDATION_RESULTS url_test_res = {0,0,0,0,0};
    char db_query[TEST_MDMTHUMBNAILCACHE_MAX_QUERY_LEN];
    void *p_mlist_tag = NULL;
    void *p_deviceman_handle = NULL;
    DBENGINE_API_DbContext* p_toc_dbctx = NULL;
    DBENGINE_API_Stmt *p_stmt = NULL;
    SYSTEM_STATUS sys_status = DBENGINE_API_STATUS_ERROR;
    int stmt_len = 0;
    STATUS status = ERROR;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_032_ValidateMediaListUrlWithTocDB", 
        "[TC_id]:[%u] ----- Entry", testcase_id));

    do 
    {
        /* Initializations */
		/*HDD initialization only for boxes with Hard-disk*/
#ifndef ENABLE_USB_XTVLITE_SUPPORT

        status = Test_MDMTHUMBNAILCACHE_RegisterHDDClient(&p_deviceman_handle);
        if (OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "MDMTHUMBNAILCACHE_032_ValidateMediaListUrlWithTocDB",
                              "Test_MDMTHUMBNAILCACHE_RegisterHDDClient failed, Status: 0x%X", status));
            break;
        }
#endif
        status = Test_MDMTHUMBNAILCACHE_InitMListFile(TEST_MDMTHUMBNAILCACHE_MLIST_FILE_PATH, &p_mlist_tag);
        if (OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "MDMTHUMBNAILCACHE_032_ValidateMediaListUrlWithTocDB",
                              "Test_MDMTHUMBNAILCACHE_InitMListFile failed, Status: 0x%X", status));
            p_mlist_tag = NULL;
            status = ERROR;
            break;
        }
        
        sys_status = DBENGINE_API_Open(TEST_MDMTHUMBNAILCACHE_TOC_DB_FILE_PATH, 
                                       &p_toc_dbctx);
        if (sys_status != DBENGINE_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "MDMTHUMBNAILCACHE_032_ValidateMediaListUrlWithTocDB",
                              "Failed to open TOC DB:%s, DB Engine Status: 0x%X",
                                   TEST_MDMTHUMBNAILCACHE_TOC_DB_FILE_PATH, sys_status));
            status = ERROR;
            break;
        }

        sys_status = DBENGINE_API_Exec(p_toc_dbctx,
                                       (char*)"PRAGMA journal_mode=OFF;",
                                       NULL, NULL, NULL);
        if (sys_status != DBENGINE_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "MDMTHUMBNAILCACHE_032_ValidateMediaListUrlWithTocDB",
                              "Failed to set journal_mode, DB Engine Status: 0x%X",
                                   sys_status));
            status = ERROR;
            break;
        }

        sys_status = DBENGINE_API_Exec(p_toc_dbctx,
                                       (char*)"PRAGMA cache_size=-1;",
                                       NULL, NULL, NULL);
        if (sys_status != DBENGINE_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "MDMTHUMBNAILCACHE_032_ValidateMediaListUrlWithTocDB",
                              "Failed to set cache-size, DB Engine Status: 0x%X",
                                   sys_status));
            status = ERROR;
            break;
        }

        sprintf(db_query, "SELECT %s FROM %s WHERE %s=:A;",
                TEST_MDMTHUMBNAILCACHE_TOC_THUMBNAIL_STATUS_FIELD,
                TEST_MDMTHUMBNAILCACHE_TOC_THUMBNAIL_TABLE, 
                TEST_MDMTHUMBNAILCACHE_TOC_THUMBNAIL_URL_FIELD,
                thumbnail_info.url);

        stmt_len = strlen(db_query);
        sys_status = DBENGINE_API_Prepare(p_toc_dbctx, db_query, stmt_len, &p_stmt, NULL);
        if (sys_status != DBENGINE_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                              "MDMTHUMBNAILCACHE_032_ValidateMediaListUrlWithTocDB",
                              "Failed to prepare stmt:%s, DB Engine Status: 0x%X",
                                   db_query, sys_status));
            status = ERROR;
            break;
        }

        memset(thumbnail_info.url, 0, sizeof(TEST_MDMTHUMBNAILCACHE_MAX_THUMBNAIL_URL_LEN));

        while (status == OK)
        {
            thumbnail_info.found = FALSE;
            thumbnail_info.url[0] = '\0';
            thumbnail_info.status_flags = 0;
            
            status = Test_MDMTHUMBNAILCACHE_GetNextUrlFromMList(p_mlist_tag, thumbnail_info.url, 
                                                                TEST_MDMTHUMBNAILCACHE_MAX_THUMBNAIL_URL_LEN);
            /* Search in TOC file for the URL */
            if (status == OK)
            {
                sys_status = DBENGINE_API_BindText(p_stmt, 1, thumbnail_info.url, strlen(thumbnail_info.url));
                if (sys_status == DBENGINE_API_STATUS_OK)
                {
                    sys_status = DBENGINE_API_Step(p_stmt);
                    if (sys_status == DBENGINE_API_STATUS_ROW)
                    {
                        thumbnail_info.found = TRUE;
                        (void)DBENGINE_API_ColumnInt(p_stmt, 0, &(thumbnail_info.status_flags));
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                      "MDMTHUMBNAILCACHE_032_ValidateMediaListUrlWithTocDB",
                                      "DBENGINE_API_Step failed with status: 0x%x", sys_status));
                        
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                      "MDMTHUMBNAILCACHE_032_ValidateMediaListUrlWithTocDB",
                                      "Failed URL: %s", thumbnail_info.url));
                    }
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                      "MDMTHUMBNAILCACHE_032_ValidateMediaListUrlWithTocDB",
                                      "DBENGINE_API_BindText failed with status: 0x%x", sys_status));
                }

                (void)DBENGINE_API_Reset(p_stmt);
                Test_MDMTHUMBNAILCACHE_UpdateTestResult(&thumbnail_info, &url_test_res);
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                                  "MDMTHUMBNAILCACHE_032_ValidateMediaListUrlWithTocDB",
                                  "Failed to get next URL from mlist"));
            }
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                          "MDMTHUMBNAILCACHE_032_ValidateMediaListUrlWithTocDB",
                          "\nNum URLs in mlist: %d \n Num URLs not found in TOC: %d\n Num succes: %d\n Num failure: %d, Not downloaded yet: %d\n",
                          url_test_res.num_mlist, url_test_res.num_not_found, url_test_res.num_success, url_test_res.num_failure, url_test_res.num_not_downloaded));

        /* Test passes if the number of urls existing in mlist but not found in TOC is 0*/
        if ((url_test_res.num_mlist != 0) && (url_test_res.num_not_found == 0))
        {
            status = OK;
        }
        else
        {
            status = ERROR;
        }
    }while(0);

    /* Clean-up */
    if (p_mlist_tag != NULL)
    {
        (void) Test_MDMTHUMBNAILCACHE_CloseMListFile(p_mlist_tag);
    }

    if (p_stmt != NULL)
    {
        (void)DBENGINE_API_Finalize(p_stmt);
    }

    if (p_toc_dbctx != NULL)
    {
        (void)DBENGINE_API_Close(p_toc_dbctx);
    }

#ifndef ENABLE_USB_XTVLITE_SUPPORT
    if (p_deviceman_handle != NULL)
    {
        (void) Test_MDMTHUMBNAILCACHE_DeregisterHDDClient(p_deviceman_handle);
    }
#endif
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMTHUMBNAILCACHE_032_ValidateMediaListUrlWithTocDB", 
        "[TC_id]:[%u] ----- Exit status: %d", testcase_id, status));

    return status;
}


