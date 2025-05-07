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
*  Project Name              : Core-DROID
*  Task/Module Name          : MDM Channel Logo
*  File Name                 : mdm_chlogo_testcase.c
*  Author                    : Shridevi B
*  Originated                : 08/10/2012
*
*  Description               : Channel Logo test cases
*
**************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <stdint.h>
#include <xstd.h>
#include <stdbool.h>
#include <string.h>

/* General includes */
#include "type.h"

/* HDI includes */
/* none */

/* CMCF includes */
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemlang.h"
#include "system_common.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apimdm.h"

/* Intermodule includes */
#include "coredbg.h"
#include "content_util.h"

/* Intramodule includes */
#include "mdm_chlogo_testcase.h"


/* MACRO DECLERATIONS */
/* Astro data - these defines should not be used in test code */
#define TEST_MDMCHLOGO_ASTRO_REGION_ID_1                ("24802") 
#define TEST_MDMCHLOGO_ASTRO_REGION_ID_2                ("24804") 

/* data - these defines should be used in test code */
#define TEST_MDMCHLOGO_REGION_ID_1                      (TEST_MDMCHLOGO_ASTRO_REGION_ID_1) 
#define TEST_MDMCHLOGO_REGION_ID_2                      (TEST_MDMCHLOGO_ASTRO_REGION_ID_2) /* if num_localiztion = 2 */

#define TEST_MDMCHLOGO_SEM_TIMEOUT                      (1000 * 100)  /* 4000 sec, OSSemPend() will take timeout value in ticks(100 ticks = 1 sec) */
#define TEST_MDMCHLOGO_INVALID_HANDLE                   (API_MDM_INVALID_HANDLE)
#define TEST_MDMCHLOGO_INVALID_REGION_ID                ("0")
#define TEST_MDMCHLOGO_SYSTEM_LANG_ISO639               ("eng")

/* ENUMS DECLERATIONS */
/* none */


/* STRUCTURE & UNION DECLERATIONS */
/* used for user ctx data from test case for validation in callback */
typedef struct test_mdmchlogo_user_ctx_data
{
    uint32_t            exptd_event;            /* expected event */   
}TEST_MDMCHLOGO_USER_CTX_DATA;

/* input for test cases */
typedef struct test_mdmchlogo_tc_input_params   
{
    TEST_MDMCHLOGO_USER_CTX_DATA            user_ctx_data;          /* user ctx data expected event */
    uint8_t                                 content_id[12][30];     /* content id */
    ULONG                                   testcase_id;            /* test case id */
    uint32_t                                acq_mask;               /* aquisition mask */
    uint32_t                                num_locators;           /* number of locators */
    uint8_t                                 num_localization;       /* number of localization */
     
}TEST_MDMCHLOGO_TC_INPUT_PARAMS;

/* service reference */
typedef struct test_mdmchlogo_service_ref
{
    USHORT service_id;                      /* service_id */
    USHORT trans_stream_id;                 /* transport stream id */
    USHORT original_network_id;             /* original network id */
    
}TEST_MDMCHLOGO_SERVICE_REF;


/* STATIC VARIABLE DECLERATIONS */
static bool f_test_mdmchlogo_exptd_evt_flag = false; 


/* GLOBAL VARIABLE DECLERATIONS */
TEST_MDMCHLOGO_USER_CTX_DATA g_test_mdmchlogo_user_ctx = {0};
TEST_MDMCHLOGO_TC_INPUT_PARAMS g_test_mdmchlogo_tc_input_params[] = 
{
                                                                                                                                                                                    
/* index 0 */       {   
/* exp event */         API_MDM_EVENT_DATA_AVAILABLE,

/* content_id */        {   
                            "dvb://0880.000B.012C",                     
                            "dummy"
                        },

/* testcase_id */       MDMCHLOGO_TESTCASE_001,
/* acq_mask */          API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,      
/* num_locators */      1,
/* num_localization */  1,       

                    },


/* index 1 */       {   
/* exp event */         API_MDM_EVENT_DATA_AVAILABLE,

/* content_id */        {   
                            "dvb://0880.0130.0130",                     
                            "dummy"
                        },

/* testcase_id */       MDMCHLOGO_TESTCASE_002,
/* acq_mask */          API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND,        /* on demand */
/* num_locators */      1,
/* num_localization */  1,       

                    },          


/* two valid content ids */
/* index 2 */       {   
/* exp event */         API_MDM_EVENT_DATA_AVAILABLE,
    
/* content_id */        {   
                            "dvb://0880.000B.012C",                     
                            "dvb://0880.0130.0130"
                        },
                        
/* testcase_id */       MDMCHLOGO_TESTCASE_003,
/* acq_mask */          API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,   
/* num_locators */      2,
/* num_localization */  1,       

                    },      


/* two same content id */
/* index 3 */       {   
/* exp event */         API_MDM_EVENT_DATA_AVAILABLE,

/* content_id */        {   
                            "dvb://0880.000A.0191",                     
                            "dvb://0880.000A.0191"
                        },
                        
/* testcase_id */       MDMCHLOGO_TESTCASE_004,
/* acq_mask */          API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,   
/* num_locators */      2,
/* num_localization */  1,       

                    },          


/* a valid and a invalid content id */
/* index 4 */       {   
/* exp event */         API_MDM_EVENT_DATA_AVAILABLE,

/* content_id */        {   
                            "dvb://0880.000A.0193",                     
                            "dvb://12345"
                        },

/* testcase_id */       MDMCHLOGO_TESTCASE_005,
/* acq_mask */          API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,   
/* num_locators */      2,
/* num_localization */  1,       

                    },      


/* two invalid content ids */
/* index 5 */       {   
/* exp event */         API_MDM_EVENT_DATA_UNAVAILABLE,
    
/* content_id */        {   
                            "dvb://01010",   
                            "dvb://12121"
                        },

/* testcase_id */       MDMCHLOGO_TESTCASE_006,
/* acq_mask */          API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,   
/* num_locators */      2,
/* num_localization */  1,       

                    },


/* 10 valid content ids */
/* index 6 */       {   
/* exp event */         API_MDM_EVENT_DATA_AVAILABLE,

/* content_id */        {   
                            "dvb://0880.000B.012C",  
                            "dvb://0880.0130.0130",
                            "dvb://0880.000A.0191",
                            "dvb://0880.000A.0193",
                            "dvb://0880.000A.0196",
                            "dvb://0880.000A.0197",
                            "dvb://0880.0003.01F5",
                            "dvb://0880.0004.025B",
                            "dvb://0880.0004.0259",
                            "dvb://0880.0004.025A",                             
                        },

/* testcase_id */       MDMCHLOGO_TESTCASE_007,
/* acq_mask */          API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,             /* tested also with on_demand */
/* num_locators */      10,
/* num_localization */  2,       

                    },


/* two region ids */
/* index 7 */       {   
/* exp event */         API_MDM_EVENT_DATA_AVAILABLE,

/* content_id */        {   
                            "dvb://0880.000B.012C",  
                            "dvb://0880.0130.0130",
                            "dvb://0880.000A.0191",
                            "dvb://0880.000A.0193",
                            "dvb://0880.000A.0196",
                            "dvb://0880.000A.0197",
                            "dvb://0880.0003.01F5",
                            "dvb://0880.0004.025B",
                            "dvb://0880.0004.0259",
                            "dvb://0880.0004.025A", 
                            "dvb://0880.000B.012D",
                            "dvb://0880.000B.012E",                         
                        },

/* testcase_id */       MDMCHLOGO_TESTCASE_008,
/* acq_mask */          API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,             
/* num_locators */      12,
/* num_localization */  2,                                              /* num_localization = 2 */

                    },


/* Destroy data with invalid request handle */
/* index 8 */       {   
/* exp event */         API_MDM_EVENT_DATA_AVAILABLE,

/* content_id */        {   
                            "dvb://0880.000B.012C",                     
                            "dummy"
                        },

/* testcase_id */       MDMCHLOGO_TESTCASE_009,
/* acq_mask */          API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,      
/* num_locators */      1,
/* num_localization */  1,       

                    },

/* null triplet */
/* index 9 */       {   
/* exp event */         API_MDM_EVENT_DATA_UNAVAILABLE,

/* content_id */        {   
                            "dvb://0880.000B.012C",                     
                            "dummy"
                        },

/* testcase_id */       MDMCHLOGO_TESTCASE_010,
/* acq_mask */          API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,      
/* num_locators */      1,
/* num_localization */  1,       

                    },


/* Download image in stand by mode */
/* index 10 */      {   
/* exp event */         API_MDM_EVENT_DATA_AVAILABLE,

/* content_id */        {   
                            "dvb://0880.000B.012C",                     
                            "dummy"
                        },

/* testcase_id */       MDMCHLOGO_TESTCASE_011,
/* acq_mask */          API_MDM_ACQ_MASK_TYPE_TO_BE_STORED,      
/* num_locators */      1,
/* num_localization */  1,       

                    },
};


/* STATIC FUNCTION DECLERATIONS */
static STATUS Test_MDMCHLOGO_SysStrCreate(uint8_t *search_str,
                                    SYSTEMSTRING_Handle *sys_str_handle);
static STATUS Test_MDMCHLOGO_CfgMediaParamsAndLocInfo(USHORT indx,
                                    API_MDM_MEDIA_CONFIG_PARAMS *media_cfg_data, 
                                    API_MDM_LOCALIZATION_INFO *loc_cfg,
                                    SYSTEMSTRING_Handle reg_id_handle1,
                                    SYSTEMSTRING_Handle reg_id_handle2);
static STATUS Test_MDMCHLOGO_CfgContentIdentifier(USHORT indx, 
                                    uint8_t loc_ct,
                                    uint8_t *content_id);
static STATUS Test_MDMCHLOGO_ParseContentId(uint8_t *content_id,
                                    USHORT *on_id,
                                    USHORT *ts_id,
                                    USHORT *serv_id);
static STATUS Test_MDMCHLOGO_CfgAssetParamsAndImageDataInfo(USHORT indx,
                                    API_MDM_IMAGE_DATA_INFO *image_data_info,
                                    API_MDM_ASSET_CONFIG_PARAMS *asset_cfg_data);
static STATUS Test_MDMCHLOGO_DestroyAndFreeHandles(ULONG testcase_id,
                                    API_MDM_HANDLE request_handle,
                                    SYSTEMSTRING_Handle reg_id_handle1,
                                    SYSTEMSTRING_Handle reg_id_handle2);


void Test_MDMCHLOGO_Listener(uint32_t user_context,
                                    API_MDM_HANDLE request_handle,
                                    API_MDM_EVENT event,
                                    void *payload);


/* STATIC FUNCTION IMPLEMENTATIONS */
/******************************************************************************
 * Function Name : Test_MDMCHLOGO_SysStrCreate
 *
 * Description   : system string create
 *
 * Param         : [in]uint8_t *search_str,
 *                 [in]SYSTEMSTRING_Handle *sys_str_handle
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMCHLOGO_SysStrCreate(uint8_t *search_str,
                                        SYSTEMSTRING_Handle *sys_str_handle)
{
    SYSTEM_STATUS   sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    uint32_t str_actual_length = 0;
    uint8_t  buff[70] = {0};
    uint16_t i = 0;
    STATUS status = OK; 
    uint8_t *iso639 = (uint8_t*)TEST_MDMCHLOGO_SYSTEM_LANG_ISO639;
    SYSTEMLANG_ISO639 language;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMCHLOGO_SysStrCreate", "--Entry"));

    /* map the language to be used in system string create */
    sys_status = SYSTEMLANG_MapIso639(iso639, &language);
    if(SYSTEMLANG_STATUS_OK != sys_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMCHLOGO_SysStrCreate", 
            "!!!!! SYSTEMLANG_MapIso639 Failed, sys_status:[0x%x]", 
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
    if(SYSTEMSTRING_STATUS_OK != sys_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMCHLOGO_SysStrCreate", 
            "!!!!! SYSTEMSTRING_Create Failed, sys_str_handle:[0x%x], *sys_str_handle:[0x%x], sys_status:[0x%x]", 
            *sys_str_handle, sys_str_handle, sys_status));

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
            "Test_RichUI_SysStrCreate", 
            "!!!!! SYSTEMSTRING_GetBytes Failed, *sys_str_handle:[0x%x], sys_status:[0x%x]",
            *sys_str_handle, sys_status));
        
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "Test_RichUI_SysStrCreate", 
        "SYSTEMSTRING_GetBytes for I/P str, sys_status:[0x%x], str len:[%d], str_actual_length:[%d], buff:[",
        sys_status, strlen((const int8_t *)search_str), str_actual_length));
    for(i = 0; i < 70; i++)
    {
        printf("%c", buff[i]);
    }
    printf("]\n");
#endif

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMCHLOGO_SysStrCreate", 
        "sys_str_handle:[0x%x], sys_status:[0x%x], *sys_str_handle:[0x%x],status:[%d] --Exit",       
        *sys_str_handle, sys_str_handle, sys_status, status));
    
    return(status);
}


/******************************************************************************
 * Function Name : Test_MDMCHLOGO_CfgMediaParamsAndLocInfo
 *
 * Description   : Configure media params and Localization info
 *
 * Param         : [in]USHORT indx,
 *                 [in]API_MDM_MEDIA_CONFIG_PARAMS *media_cfg_data,
 *                 [in]API_MDM_LOCALIZATION_INFO *loc_cfg,
 *                 [in]SYSTEMSTRING_Handle reg_id_handle1,
 *                 [in]SYSTEMSTRING_Handle reg_id_handle2
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMCHLOGO_CfgMediaParamsAndLocInfo(USHORT indx,
                                    API_MDM_MEDIA_CONFIG_PARAMS *media_cfg_data, 
                                    API_MDM_LOCALIZATION_INFO *loc_cfg,
                                    SYSTEMSTRING_Handle reg_id_handle1,
                                    SYSTEMSTRING_Handle reg_id_handle2)
{
    STATUS status = OK;

    do
    {
        /* cfg media config param */
        if(NULL == media_cfg_data)
        {
            status = NOT_OK;
            break;
        }
        
        media_cfg_data->src_type = 
                API_MDM_RETRIEVAL_SOURCE_HTTP;      
        media_cfg_data->asset_config.asset_type = 
                API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data->asset_config.asset_property = 
                API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;       
        media_cfg_data->minor_type.tag = 
                API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data->minor_type.asset_details.image_sub_type.image_type = 
                API_MDM_ASSET_IMAGE_MASK_1;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMCHLOGO_CfgMediaParamsAndLocInfo", 
                "\n===media cfg params is===\n\n->src_type:[%u]\n->asset_type:[%u]\n->asset_property:[%u]\n->tag:[%u]\n->image_type:[%u]\n", 
                media_cfg_data->src_type, 
                media_cfg_data->asset_config.asset_type,
                media_cfg_data->asset_config.asset_property,
                media_cfg_data->minor_type.tag,
                media_cfg_data->minor_type.asset_details.image_sub_type.image_type));       
    
        /* Cfg localization info */
        if(g_test_mdmchlogo_tc_input_params[indx].num_localization == 1)
        {
            loc_cfg[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
            loc_cfg[0].instance = API_MDM_INSTANCE_1;

            /* region_id */
            status = Test_MDMCHLOGO_SysStrCreate(TEST_MDMCHLOGO_REGION_ID_1, 
                                                &reg_id_handle1);
            if(OK == status)
            {
                loc_cfg[0].info.region_info.region_id = reg_id_handle1;
            }
            else
            {
                status = NOT_OK;
            }       
        }
    
        if(g_test_mdmchlogo_tc_input_params[indx].num_localization == 2)
        {
            loc_cfg[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
            loc_cfg[0].instance = API_MDM_INSTANCE_1;

            /* region_id */
            status = Test_MDMCHLOGO_SysStrCreate(TEST_MDMCHLOGO_REGION_ID_1, 
                                                &reg_id_handle1);
            if(OK == status)
            {
                loc_cfg[0].info.region_info.region_id = reg_id_handle1;
            }
            else
            {
                status = NOT_OK;
            }

            loc_cfg[1].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
            loc_cfg[1].instance = API_MDM_INSTANCE_2;

            /* region_id */
            status = Test_MDMCHLOGO_SysStrCreate(TEST_MDMCHLOGO_REGION_ID_2, 
                                                &reg_id_handle2);
            if(OK == status)
            {
                loc_cfg[1].info.region_info.region_id = reg_id_handle2;
            }
            else
            {
                status = NOT_OK;
            }       
        }       
        
    }while(0);
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMCHLOGO_CfgMediaParamsAndLocInfo", 
        "region_id:[0x%x], status:[%d] --Exit", 
        loc_cfg->info.region_info.region_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMCHLOGO_ParseContentId
 *
 * Description   : Parse the content_id
 *
 * Param         : [in]uint8_t *content_id,
 *                 [out]USHORT *on_id,
 *                 [out]USHORT *ts_id,
 *                 [out]USHORT *serv_id
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMCHLOGO_ParseContentId(uint8_t *content_id,
                                            USHORT *on_id,
                                            USHORT *ts_id,
                                            USHORT *serv_id)
{
    STATUS status = OK;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMCHLOGO_ParseContentId", 
        "[content_id]:[%s] ----- Entry", content_id));

    /* parse the content id string to on_id, ts_id, serv_id */
    sscanf((const char *)content_id,"dvb://%4[^.].%4[^.].%4[^.]", on_id, ts_id, serv_id);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMCHLOGO_ParseContentId", 
        "\n->DVB triplet: \n->on_id:[%s], \n->ts_id:[%s], \n->serv_id:[%s]",
        on_id, ts_id, serv_id));        

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMCHLOGO_ParseContentId", 
        "status:[%d] --Exit", status));

    return(status);
}


/*******************************************************************************************
 * Function Name : Test_MDMCHLOGO_CfgContentIdentifier
 *
 * Description   : Configure content identifier
 *
 * Param         : [in]USHORT indx,
 *                 [in]uint8_t loc_ct,
 *                 [out]uint8_t *content_identifier
 *
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *******************************************************************************************/
static STATUS Test_MDMCHLOGO_CfgContentIdentifier(USHORT indx, 
                                                uint8_t loc_ct,
                                                uint8_t *content_identifier)
{
    TEST_MDMCHLOGO_SERVICE_REF service_ref = {0};
    STATUS status = OK;
    USHORT on_id[4] = {0};
    USHORT ts_id[4] = {0};
    USHORT serv_id[4] = {0};
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMCHLOGO_CfgContentIdentifier", 
        "[indx][loc_ct][content_id][TC_id] : [%u][%u][%s][%u] ----- Entry",
        indx, loc_ct, 
        &g_test_mdmchlogo_tc_input_params[indx].content_id[loc_ct],
        g_test_mdmchlogo_tc_input_params[indx].testcase_id));
    
    do
    {
        if(content_identifier == NULL)
        {
            status = NOT_OK;
            break;
        }

        /* function to parse content_id (dvb triplet) */
        status = Test_MDMCHLOGO_ParseContentId(
                                    &g_test_mdmchlogo_tc_input_params[indx].content_id[loc_ct], 
                                    &on_id[0], 
                                    &ts_id[0], 
                                    &serv_id[0]);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMCHLOGO_CfgContentIdentifier",
                "!!!!! Test_MDMCHLOGO_ParseContentId Failed, status:[%d]",
                status));

            status = NOT_OK;
            break;
        }
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMCHLOGO_CfgContentIdentifier",
            "\n->DVB triplets: \n->on_id:[%s], \n->ts_id:[%s], \n->serv_id:[%s]\n",
            &on_id, &ts_id, &serv_id));

        /* convert hex to dec and assign to service_ref */
        service_ref.original_network_id = strtol(&on_id[0],NULL,16);
        service_ref.trans_stream_id =  strtol(&ts_id[0],NULL,16);
        service_ref.service_id =  strtol(&serv_id[0],NULL,16);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMCHLOGO_CfgContentIdentifier",
            "\n->source:[%d], \n->type:[%d], \n->on_id:[0x%x], \n->ts_id:[0x%x], \n->serv_id:[0x%x]",
            CU_CONTENT_SOURCE_LOCAL,
            CU_CONTENT_TYPE_SERVICE,
            service_ref.original_network_id, 
            service_ref.trans_stream_id,
            service_ref.service_id)); 
        
        /* CU API to create content identifier */   
        status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL, 
                                            CU_CONTENT_TYPE_SERVICE,
                                            (void *)&service_ref, 
                                            content_identifier,
                                            MDM_MAX_IDENTIFIER_LENGTH);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMCHLOGO_CfgContentIdentifier",
                "!!!!! CU_CreateIdentifier Failed, status:[%d]",
                status));

            status = NOT_OK;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMCHLOGO_CfgContentIdentifier",
            "\n->MDM_MAX_IDENTIFIER_LENGTH:[%u], content_identifier:[%s]",
            MDM_MAX_IDENTIFIER_LENGTH,
            content_identifier));
        
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMCHLOGO_CfgContentIdentifier", 
        "[indx][TC_id]:[%u][%u], status:[%d] --Exit", 
        indx, g_test_mdmchlogo_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMCHLOGO_CfgAssetParamsAndImageDataInfo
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
static STATUS Test_MDMCHLOGO_CfgAssetParamsAndImageDataInfo(USHORT indx,
                                    API_MDM_IMAGE_DATA_INFO *image_data_info,
                                    API_MDM_ASSET_CONFIG_PARAMS *asset_cfg_data)
{
    STATUS status = OK;
    SYSTEMSTRING_Handle sys_str_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLOCATOR_Handle hdl;
    uint8_t loc_ct = 0;
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMCHLOGO_CfgAssetParamsAndImageDataInfo", 
        "[indx][TC_id]:[%u][%u] ----- Entry",
        indx, g_test_mdmchlogo_tc_input_params[indx].testcase_id));

    do
    {
        if((NULL == image_data_info) || (NULL == asset_cfg_data))
        {
            status = NOT_OK;
            break;
        }

        /* user ctx data */
        g_test_mdmchlogo_user_ctx.exptd_event = 
                    g_test_mdmchlogo_tc_input_params[indx].user_ctx_data.exptd_event;

        /* cfg image_data_info */
        image_data_info->image_mask = 
                    API_MDM_ASSET_IMAGE_MASK_1;       
        image_data_info->acqusition_mask = 
                    g_test_mdmchlogo_tc_input_params[indx].acq_mask;
        image_data_info->num_locator = 
                    g_test_mdmchlogo_tc_input_params[indx].num_locators;
        image_data_info->user_context = 
                    (uint32_t)&g_test_mdmchlogo_user_ctx.exptd_event;

        image_data_info->locator_details = (API_MDM_ASSET_LOCATOR *)APIMalloc(sizeof(API_MDM_ASSET_LOCATOR) 
                                            * g_test_mdmchlogo_tc_input_params[indx].num_locators);
        if(NULL == image_data_info->locator_details)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMCHLOGO_CfgAssetParamsAndImageDataInfo", 
                "!!!!! APIMalloc failed for locator_details"));
            
            status = NOT_OK;
            break;
        }
        memset(image_data_info->locator_details, 
                0x00, 
                sizeof(API_MDM_ASSET_LOCATOR) * g_test_mdmchlogo_tc_input_params[indx].num_locators); 

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMCHLOGO_CfgAssetParamsAndImageDataInfo", 
            "\n===image data info is===\n->image_mask:[%u],\n->acqusition_mask:[%u],\n->num_locator:[%u]\n", 
            image_data_info->image_mask,
            image_data_info->acqusition_mask,
            image_data_info->num_locator));
        
        /* cfg image_data_info - content identifier */
        for(loc_ct = 0;
            loc_ct < image_data_info->num_locator;
            loc_ct++)
        {
            image_data_info->locator_details[loc_ct].locator.locator_type = 
                                        API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

            status = Test_MDMCHLOGO_CfgContentIdentifier(
                        indx,
                        loc_ct,
                        image_data_info->locator_details[loc_ct].locator.type.content.content_id);
            
            if(status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_MDMCHLOGO_CfgAssetParamsAndImageDataInfo", 
                    "!!!!! Test_MDMCHLOGO_CfgContentIdentifier failed for loc_ct:[%u], status:[%d]", 
                    loc_ct, status));
                
                break;
            }
        }

        for(loc_ct=0; 
            loc_ct < g_test_mdmchlogo_tc_input_params[indx].num_locators; 
            loc_ct++)
        {           
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMCHLOGO_CfgAssetParamsAndImageDataInfo", 
            "\n===image data info is=== for loc_ct:[%u] \n->locator_type:[%u] \n->content_id:[%s]\n",
                loc_ct,
                image_data_info->locator_details[loc_ct].locator.locator_type,
                image_data_info->locator_details[loc_ct].locator.type.content.content_id));            
        }


        /* cfg asset_cfg_data */            
        asset_cfg_data->asset_type = API_MDM_ASSET_TYPE_IMAGE;
        asset_cfg_data->asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMCHLOGO_CfgAssetParamsAndImageDataInfo", 
            "\n===asset cfg params is===\n\n->asset_type:[%u]\n->asset_property:[%u]\n", 
            asset_cfg_data->asset_type,
            asset_cfg_data->asset_property));

    }while(0);
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_MDMCHLOGO_CfgAssetParamsAndImageDataInfo", 
        "[indx][TC_id]:[%u][%u], status:[%d] --Exit", 
        indx, g_test_mdmchlogo_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
 * Function Name : Test_MDMCHLOGO_DestroyAndFreeHandles
 *
 * Description   : Destroy and free the handles
 *
 * Param         : [in]ULONG testcase_id,
 *                 [in]API_MDM_HANDLE request_handle,
 *                 [in]SYSTEMSTRING_Handle reg_id_handle1,
 *                 [in]SYSTEMSTRING_Handle reg_id_handle2
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
static STATUS Test_MDMCHLOGO_DestroyAndFreeHandles(ULONG testcase_id,
                                    API_MDM_HANDLE request_handle,
                                    SYSTEMSTRING_Handle reg_id_handle1,
                                    SYSTEMSTRING_Handle reg_id_handle2)
{
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    STATUS status = OK;
    SYSTEM_STATUS sys_status;
    uint16_t loc_ct = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "Test_MDMCHLOGO_DestroyAndFreeHandles",
        "[testcase_id]:[%u], [request_handle]:[0x%x]------ Entry", 
        testcase_id, request_handle));

    /* destroy request handle */
    if(TEST_MDMCHLOGO_INVALID_HANDLE != request_handle)/* also tested with invalid handle*/
    {
        mdm_status = APIMdmDestroyData(request_handle, NULL);
        if(API_MDM_STATUS_OK != mdm_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMCHLOGO_DestroyAndFreeHandles", 
                "!!!!! APIMdmDestroyData FAILED, mdm_status:[0x%x]", 
                mdm_status));
            
            status = NOT_OK;
        }
        request_handle = TEST_MDMCHLOGO_INVALID_HANDLE;  
    }
    
    /* destroy region_id */
    if(SYSTEMSTRING_NULL_HANDLE != reg_id_handle1)
    {
        sys_status = SYSTEMSTRING_Destroy(reg_id_handle1);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMCHLOGO_DestroyAndFreeHandles", 
                "!!!!! SYSTEMSTRING_Destroy failed, sys_status:[0x%x]",
                sys_status));
            
            status = NOT_OK;
        }
        reg_id_handle1 = SYSTEMSTRING_NULL_HANDLE;
    }    

    /* in case num_localization = 2 */
    if(SYSTEMSTRING_NULL_HANDLE != reg_id_handle2)
    {
        sys_status = SYSTEMSTRING_Destroy(reg_id_handle2);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMCHLOGO_DestroyAndFreeHandles", 
                "!!!!! SYSTEMSTRING_Destroy failed, sys_status:[0x%x]",
                sys_status));
            
            status = NOT_OK;
        }
        reg_id_handle2 = SYSTEMSTRING_NULL_HANDLE;
    }    
   
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "Test_MDMCHLOGO_DestroyAndFreeHandles",
        "[testcase_id]:[%u], status:[%d] ------ Exit", testcase_id, status));

    return(status);
}

/* GLOBAL FUNCTION IMPLEMENTATIONS */
/******************************************************************************
 * Function Name : Test_MDMCHLOGO_Listener  
 *
 * Description   : return callback reponse
 *
 * Param         : [in]uint32_t user_context,
                   [in]API_MDM_HANDLE request_handle,
                   [out]API_MDM_EVENT event,
                   [out]void *payload
 *                 
 * 
 * Return        :  Event - Available - image available
 *                          Unavailable - image unavailable
 *                  
 *****************************************************************************/
void Test_MDMCHLOGO_Listener(uint32_t user_context,
                            API_MDM_HANDLE request_handle,
                            API_MDM_EVENT event,
                            void *payload)
{
    API_MDM_PL_DATA_ACQUIRED *payload_data = NULL;
    TEST_MDMCHLOGO_USER_CTX_DATA *user_ctx = NULL;
    uint8_t loc_ct = 0;
    bool image_size_flag = false;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMCHLOGO_Listener", 
        "----- Entry"));

    user_ctx = (TEST_MDMCHLOGO_USER_CTX_DATA *)user_context;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMCHLOGO_Listener", 
        "user ctx data [exptd_event][event received]:[0x%x][0x%x]",
        user_ctx->exptd_event, event));

    switch(event)
    {
        case API_MDM_EVENT_DATA_AVAILABLE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMCHLOGO_Listener", 
                "API_MDM_EVENT_DATA_AVAILABLE"));
        }
        break;

        case API_MDM_EVENT_DATA_UNAVAILABLE:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMCHLOGO_Listener", 
                "API_MDM_EVENT_DATA_UNAVAILABLE"));
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMCHLOGO_Listener", 
                "!!!!! default case, event:[%u]", event));
        }
        break;      
    }

    if(NULL != payload)
    {       
        payload_data = payload;

        for(loc_ct = 0; loc_ct < payload_data->num_locators; loc_ct++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_MDMCHLOGO_Listener", 
                "image size, loc_ct:[%u], size:[%u]", 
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
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMCHLOGO_Listener", 
            "!!!!! payload is NULL"));
    }
    
    if((event == user_ctx->exptd_event) && (true == image_size_flag))
    {
        f_test_mdmchlogo_exptd_evt_flag = true;

        /* release sem */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMCHLOGO_Listener", "CoreDroidSemPost called"));

        CoreDroidSemPost();
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_MDMCHLOGO_Listener", 
            "!!!!! expected event not received or data info size is zero, event:[0x%x], image_size_flag:[%d]",
            event, image_size_flag));
        
        CoreDroidSemPost();
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_MDMCHLOGO_Listener", "----- Exit"));
}

/******************************************************************************
*
*  Function Name   : MDMCHLOGO_001_GetMetadata()
* 
*
*  Description     : Test to get metadata
*                    [steps]:
*                    1)Configure Data Acquisition params
*                    2)Configure image data info
*                    3)Request metadata
*                    4)Destroy metadata
*
*  Parameters      : [IN] USHORT indx
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
* 

This test case will cover :
1)STB supports the following image formats of channel logos:
    PNG
    JPEG
2)The size of channel logo image shall be less than 128 KB
3)The STB shall acquire channel logos from the following sources
    Logos stored in the STB firmware 
    Logos stored on a server
4)The STB shall use the CMDC server to download the channel logos
5)The STB shall acquire the channel logos and store them in the STB hard disk
6)The channel logos shall be mapped to the DVB service triplet
7)If a DVB service triplet does not have any associated channel logo, 
    the STB shall display a default logo image
8)If a DVB service triplet has associated channel logo, 
    the STB shall use the currently downloaded channel logos for the service by default
9)The STB shall cache Channel logo for all services in the STB
    On HDD in PVR boxes 
    On a USB Disk in DVRLite boxes
10)In the absence of a cache (e.g., on first installation, or after an HDD/USB format) 
    the entire collection of logos shall be downloaded to the cache
11)If there is a request to present a logo that is not locally cached, 
    that logo shall be downloaded immediately from the CDN
12)The STB shall support multiple channel logo types per service
13)The STB shall only download channel logos that are updated
14)The Channel Logo shall support for a maximum of [[500]] services
15)The STB shall cache [500] logos
16)The STB shall acquire the channel logos and store them in the non-volatile memory
17)The STB shall acquire the channel logos and store them in the STB hard disk
******************************************************************************/
STATUS MDMCHLOGO_001_GetMetadata(USHORT indx)
{
    STATUS status = OK;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg[2] = {0};
    API_MDM_IMAGE_DATA_INFO image_data_info = {0};
    API_MDM_ASSET_CONFIG_PARAMS asset_cfg_data = {0};
    API_MDM_HANDLE request_handle = TEST_MDMCHLOGO_INVALID_HANDLE;
    SYSTEMSTRING_Handle reg_id_handle1 = NULL; 
    SYSTEMSTRING_Handle reg_id_handle2 = NULL; 
    SYSTEMSTRING_Handle location = SYSTEMSTRING_NULL_HANDLE;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMCHLOGO_001_GetMetadata", 
        "[indx][TC_id]:[%u][%u] ----- Entry",
        indx, g_test_mdmchlogo_tc_input_params[indx].testcase_id));

    do
    {
        /* Initialize the TC validation flags to default value */
        f_test_mdmchlogo_exptd_evt_flag = false;

        /* cfg media params and localization info params */
        status = Test_MDMCHLOGO_CfgMediaParamsAndLocInfo(indx,
                                                        &media_cfg_data, 
                                                        &loc_cfg,
                                                        reg_id_handle1,
                                                        reg_id_handle2);
        if(OK != status)
        {       
            break;
        }       

        /* config data */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_001_GetMetadata", 
            "APIMdmConfigureDataAcquisitionParam called"));
    
        /* redirecting to astro cmdc server */
        CMDC_API_PB_SetServerLocation(location);            


        /* API to configure data params */
        mdm_status = APIMdmConfigureDataAcquisitionParam(
                            g_test_mdmchlogo_tc_input_params[indx].num_localization,
                            &loc_cfg,
                            &media_cfg_data);
        
        if(API_MDM_STATUS_OK != mdm_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMCHLOGO_001_GetMetadata", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            
            status = NOT_OK;        
            break;
        }

        /* configure asset params and image data info */
        status = Test_MDMCHLOGO_CfgAssetParamsAndImageDataInfo(indx, 
                                                            &image_data_info, 
                                                            &asset_cfg_data);
        if(status != OK)
        {
            break;
        }

        OSTimeDly(4 * 1000);    /* delay required to configure asset params by MDM */ 

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_001_GetMetadata", 
            "APIMdmRequestMetaData called"));       

        /* API to request metadata */
        mdm_status = APIMdmRequestMetaData(&asset_cfg_data, 
                                            &image_data_info, 
                                            Test_MDMCHLOGO_Listener, 
                                            &request_handle);
        if(API_MDM_STATUS_OK != mdm_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMCHLOGO_001_GetMetadata", 
                "!!!!! APIMdmRequestMetaData FAILED, mdm_status:[0x%x]", 
                mdm_status));
            
            status = NOT_OK;        
            break;
        }

        /* pend for callback */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_001_GetMetadata", 
            "CoreDroidSemPend called "));
        CoreDroidSemPend(TEST_MDMCHLOGO_SEM_TIMEOUT);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_001_GetMetadata", 
            "APIMdmRequestMetaData, request_handle:[0x%x]", 
            request_handle));

    }while(0);

    /* destroy data */
    status = Test_MDMCHLOGO_DestroyAndFreeHandles(
                                g_test_mdmchlogo_tc_input_params[indx].testcase_id, 
                                request_handle,
                                reg_id_handle1,
                                reg_id_handle2);
    if(OK != status)
    {
        /* do nothing */
    }

    /* free locator details */
    if(image_data_info.locator_details != NULL)
    {
        APIFree(image_data_info.locator_details);
        image_data_info.locator_details = NULL;
    }
    
    /* test case validation */
    if((OK == status) && (true == f_test_mdmchlogo_exptd_evt_flag))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_001_GetMetadata", "[indx][TC_id]:[%u][%u] - PASSED",
            indx, g_test_mdmchlogo_tc_input_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_001_GetMetadata", 
            "!!!!! [indx][TC_id]:[%u][%u] flag:[%d] status:[%d] - FAILED", 
            indx, g_test_mdmchlogo_tc_input_params[indx].testcase_id,
            f_test_mdmchlogo_exptd_evt_flag, status));
        
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMCHLOGO_001_GetMetadata", 
        "[indx][TC_id]:[%u][%u], status:[%d] --Exit", 
        indx, g_test_mdmchlogo_tc_input_params[indx].testcase_id, status));

    return(status);
}

/******************************************************************************
*
*  Function Name   : MDMCHLOGO_011_DowlInStandByMode
* 
*
*  Description     : Test download image in standby mode
*
*  Parameters      : [in]USHORT indx
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
******************************************************************************/
STATUS MDMCHLOGO_011_DowlInStandByMode(USHORT indx)
{
    STATUS status = OK;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg[2] = {0};
    API_MDM_IMAGE_DATA_INFO image_data_info = {0};
    API_MDM_ASSET_CONFIG_PARAMS asset_cfg_data = {0};
    API_MDM_HANDLE request_handle = TEST_MDMCHLOGO_INVALID_HANDLE;
    SYSTEMSTRING_Handle reg_id_handle1 = NULL; 
    SYSTEMSTRING_Handle reg_id_handle2 = NULL; 
    SYSTEMSTRING_Handle location = SYSTEMSTRING_NULL_HANDLE;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMCHLOGO_011_DowlInStandByMode", 
        "[indx][TC_id]:[%u][%u] ----- Entry",
        indx, g_test_mdmchlogo_tc_input_params[indx].testcase_id));

    do
    {
        /* Initialize the TC validation flags to default value */
        f_test_mdmchlogo_exptd_evt_flag = false;

        /* cfg media params and localization info params */
        status = Test_MDMCHLOGO_CfgMediaParamsAndLocInfo(indx,
                                                        &media_cfg_data, 
                                                        &loc_cfg,
                                                        reg_id_handle1,
                                                        reg_id_handle2);
        if(OK != status)
        {       
            break;
        }       

        /* redirecting to astro cmdc server */
        CMDC_API_PB_SetServerLocation(location);            

        /* go to stand by */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_011_DowlInStandByMode", 
            "APISetStandby(STANDBY_MODE) called"));       
        status = APISetStandby(STANDBY_MODE);
        if(OK != status)
        {       
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMCHLOGO_011_DowlInStandByMode", 
                "!!!!! APISetStandby(STANDBY_MODE) FAILED, status:[%d]", 
                status));

            break;
        }       

        /* config data */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_011_DowlInStandByMode", 
            "APIMdmConfigureDataAcquisitionParam called"));
        
        /* API to configure data params */
        mdm_status = APIMdmConfigureDataAcquisitionParam(
                            g_test_mdmchlogo_tc_input_params[indx].num_localization,
                            &loc_cfg,
                            &media_cfg_data);
        
        if(API_MDM_STATUS_OK != mdm_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMCHLOGO_011_DowlInStandByMode", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            
            status = NOT_OK;        
            break;
        }

        /* configure asset params and image data info */
        status = Test_MDMCHLOGO_CfgAssetParamsAndImageDataInfo(indx, 
                                                            &image_data_info, 
                                                            &asset_cfg_data);
        if(status != OK)
        {
            break;
        }

        OSTimeDly(1000);    /* delay required to configure asset params by MDM */ 

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_011_DowlInStandByMode", 
            "APIMdmRequestMetaData called"));       

        /* API to request metadata */
        mdm_status = APIMdmRequestMetaData(&asset_cfg_data, 
                                            &image_data_info, 
                                            Test_MDMCHLOGO_Listener, 
                                            &request_handle);
        if(API_MDM_STATUS_OK != mdm_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMCHLOGO_011_DowlInStandByMode", 
                "!!!!! APIMdmRequestMetaData FAILED, mdm_status:[0x%x]", 
                mdm_status));
            
            status = NOT_OK;        
            break;
        }
        
        /* pend for callback */
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_011_DowlInStandByMode", 
            "CoreDroidSemPend called "));
        CoreDroidSemPend(TEST_MDMCHLOGO_SEM_TIMEOUT);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_011_DowlInStandByMode", 
            "APIMdmRequestMetaData, request_handle:[0x%x]", 
            request_handle));

    }while(0);

    /* go to normal mode */
    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "MDMCHLOGO_011_DowlInStandByMode", 
        "APISetStandby(NORMAL_MODE) called"));    
    status = APISetStandby(NORMAL_MODE);
    if(OK != status)
    {       
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_011_DowlInStandByMode", 
            "!!!!! APISetStandby(NORMAL_MODE) FAILED, status:[%d]", 
            status));
    }       

    /* destroy data */
    status = Test_MDMCHLOGO_DestroyAndFreeHandles(
                                g_test_mdmchlogo_tc_input_params[indx].testcase_id, 
                                request_handle,
                                reg_id_handle1,
                                reg_id_handle2);
    if(OK != status)
    {
        /* do nothing */
    }

    /* free locator details */
    if(image_data_info.locator_details != NULL)
    {
        APIFree(image_data_info.locator_details);
        image_data_info.locator_details = NULL;
    }
    
    /* test case validation */
    if((OK == status) && (true == f_test_mdmchlogo_exptd_evt_flag))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_011_DowlInStandByMode", 
            "[indx][TC_id]:[%u][%u] - PASSED",
            indx, g_test_mdmchlogo_tc_input_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_011_DowlInStandByMode", 
            "!!!!! [indx][TC_id]:[%u][%u] flag:[%d] status:[%d] - FAILED", 
            indx, g_test_mdmchlogo_tc_input_params[indx].testcase_id,
            f_test_mdmchlogo_exptd_evt_flag, status));
        
        status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMCHLOGO_011_DowlInStandByMode", 
        "[indx][TC_id]:[%u][%u], status:[%d] --Exit", 
        indx, g_test_mdmchlogo_tc_input_params[indx].testcase_id, status));

    return(status);
}
/******************************************************************************
*
*  Function Name   : MDMCHLOGO_012_CfgInvalidRgnId
* 
*  Description     : Test Configure with invalid region id
*
*  Parameters      : [in]ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
******************************************************************************/
STATUS MDMCHLOGO_012_CfgInvalidRgnId(ULONG testcase_id)
{
    STATUS status = OK;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg[1] = {0};
    SYSTEMSTRING_Handle reg_id_handle1 = NULL; 
    uint32_t num_locators = 1;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMCHLOGO_012_CfgInvalidRgnId", 
        "[TC_id]:[%u] ----- Entry",
        testcase_id));
    do
    {
        media_cfg_data.src_type = 
                API_MDM_RETRIEVAL_SOURCE_HTTP;      
        media_cfg_data.asset_config.asset_type = 
                API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data.asset_config.asset_property = 
                API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;       
        media_cfg_data.minor_type.tag = 
                API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
                API_MDM_ASSET_IMAGE_MASK_1;

        loc_cfg[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
        loc_cfg[0].instance = API_MDM_INSTANCE_1;

        /* region_id */
        status = Test_MDMCHLOGO_SysStrCreate(TEST_MDMCHLOGO_INVALID_REGION_ID,  /* invalid region id */
                                            &reg_id_handle1);
        if(OK == status)
        {
            loc_cfg[0].info.region_info.region_id = reg_id_handle1;
        }
        else
        {
            status = NOT_OK;
            break;
        }       

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_012_CfgInvalidRgnId", 
            "APIMdmConfigureDataAcquisitionParam called"));

        /* API to configure data params */
        mdm_status = APIMdmConfigureDataAcquisitionParam(num_locators,
                                                        &loc_cfg,
                                                        &media_cfg_data);
        if(API_MDM_STATUS_INVALID_PARAMETER == mdm_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMCHLOGO_012_CfgInvalidRgnId", 
                "returned INVALID_PARAMETER which is expected behaviour, mdm_status:[0x%x]", 
                mdm_status));       
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMCHLOGO_012_CfgInvalidRgnId", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));       
            status = NOT_OK;
            break;
        }
    }while(0);

    /* test case validation */
    if(OK == status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_012_CfgInvalidRgnId", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_012_CfgInvalidRgnId", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMCHLOGO_012_CfgInvalidRgnId", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));

    return(status);
}

/******************************************************************************
*
*  Function Name   : MDMCHLOGO_013_CfgInvalidCfgType
* 
*  Description     : Test configure with invalid localization config type
*
*  Parameters      : [in]ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
******************************************************************************/
STATUS MDMCHLOGO_013_CfgInvalidCfgType(ULONG testcase_id)
{
    STATUS status = OK;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg[1] = {0};
    SYSTEMSTRING_Handle reg_id_handle1 = NULL; 
    uint32_t num_locators = 1;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMCHLOGO_013_CfgInvalidCfgType", 
        "[TC_id]:[%u] ----- Entry",
        testcase_id));
    do
    {
        media_cfg_data.src_type = 
                API_MDM_RETRIEVAL_SOURCE_HTTP;      
        media_cfg_data.asset_config.asset_type = 
                API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data.asset_config.asset_property = 
                API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;       
        media_cfg_data.minor_type.tag = 
                API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
                API_MDM_ASSET_IMAGE_MASK_1;

        loc_cfg[0].type = API_MDM_LOCALIZATION_INFO_CATALOGUE_ID;       /* cfg_type else than region_id */
        loc_cfg[0].instance = API_MDM_INSTANCE_1;

        /* region_id */
        status = Test_MDMCHLOGO_SysStrCreate(TEST_MDMCHLOGO_REGION_ID_1, 
                                            &reg_id_handle1);
        if(OK == status)
        {
            loc_cfg[0].info.region_info.region_id = reg_id_handle1;
        }
        else
        {
            status = NOT_OK;
            break;
        }       

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_013_CfgInvalidCfgType", 
            "APIMdmConfigureDataAcquisitionParam called"));
    
        /* API to configure data params */
        mdm_status = APIMdmConfigureDataAcquisitionParam(num_locators,
                                                        &loc_cfg,
                                                        &media_cfg_data);
        if(API_MDM_STATUS_INVALID_PARAMETER == mdm_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMCHLOGO_013_CfgInvalidCfgType", 
                "returned INVALID_PARAMETER which is expected behaviour"));     
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMCHLOGO_013_CfgInvalidCfgType", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));       
            status = NOT_OK;
            break;
        }
    }while(0);
        
    /* test case validation */
    if(OK == status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_013_CfgInvalidCfgType", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_013_CfgInvalidCfgType", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMCHLOGO_013_CfgInvalidCfgType", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));
    
    return(status);
}

/******************************************************************************
*
*  Function Name   : MDMCHLOGO_014_GetDownloadStatus
* 
*  Description     : Get Image Download Status
*
*  Parameters      : [in]ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
******************************************************************************/
STATUS MDMCHLOGO_014_GetDownloadStatus(ULONG testcase_id)
{
    STATUS status = OK;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS asset_cfg_data = {0};
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg[1] = {0};
    SYSTEMSTRING_Handle reg_id_handle1 = NULL; 
    uint32_t num_locators = 1;
    bool dowl_status = false;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMCHLOGO_014_GetDownloadStatus", 
        "[TC_id]:[%u] ----- Entry",
        testcase_id));
    do
    {
        media_cfg_data.src_type = 
                API_MDM_RETRIEVAL_SOURCE_HTTP;      
        media_cfg_data.asset_config.asset_type = 
                API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data.asset_config.asset_property = 
                API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;       
        media_cfg_data.minor_type.tag = 
                API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
                API_MDM_ASSET_IMAGE_MASK_1;
    
        loc_cfg[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;      
        loc_cfg[0].instance = API_MDM_INSTANCE_1;
        
        /* region_id */
        status = Test_MDMCHLOGO_SysStrCreate(TEST_MDMCHLOGO_REGION_ID_1, 
                                            &reg_id_handle1);
        if(OK == status)
        {
            loc_cfg[0].info.region_info.region_id = reg_id_handle1;
        }
        else
        {
            status = NOT_OK;
            break;
        }       
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_014_GetDownloadStatus", 
            "APIMdmConfigureDataAcquisitionParam called"));
        
        /* API to configure data params */
        mdm_status = APIMdmConfigureDataAcquisitionParam(num_locators,
                                                        &loc_cfg,
                                                        &media_cfg_data);
        if(API_MDM_STATUS_OK != mdm_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMCHLOGO_014_GetDownloadStatus", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            
            status = NOT_OK;        
        }

        OSTimeDly(4 * 1000);    /* delay required to configure asset params by MDM */ 

        /* get download status */
        dowl_status = MDM_MDXCIM_CHL_IsDataCollected();
        if(true == dowl_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMCHLOGO_014_GetDownloadStatus", 
                "Download is successful"));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMCHLOGO_014_GetDownloadStatus", 
                "Download is failed, dowl_status:[0x%x]", dowl_status));
            status = NOT_OK;
        }

    }while(0);
    
    /* test case validation */
    if(OK == status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_014_GetDownloadStatus", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_014_GetDownloadStatus", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMCHLOGO_014_GetDownloadStatus", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));
    
    return(status); 
}

/******************************************************************************
*
*  Function Name   : MDMCHLOGO_015_SuspendAndResumeDownloading
* 
*  Description     : Suspend image downloading and resume after time out 
*
*  Parameters      : [in]ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
******************************************************************************/
STATUS MDMCHLOGO_015_SuspendAndResumeDownloading(ULONG testcase_id)
{
    STATUS status = OK;
    API_MDM_STATUS mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS asset_cfg_data = {0};
    API_MDM_MEDIA_CONFIG_PARAMS media_cfg_data = {0};
    API_MDM_LOCALIZATION_INFO loc_cfg[1] = {0};
    SYSTEMSTRING_Handle reg_id_handle1 = NULL; 
    uint32_t num_locators = 1;
    bool dowl_status = false;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "MDMCHLOGO_015_SuspendAndResumeDownloading", 
        "[TC_id]:[%u] ----- Entry",
        testcase_id));
    do
    {
        media_cfg_data.src_type = 
                API_MDM_RETRIEVAL_SOURCE_HTTP;      
        media_cfg_data.asset_config.asset_type = 
                API_MDM_ASSET_TYPE_IMAGE;
        media_cfg_data.asset_config.asset_property = 
                API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;       
        media_cfg_data.minor_type.tag = 
                API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
        media_cfg_data.minor_type.asset_details.image_sub_type.image_type = 
                API_MDM_ASSET_IMAGE_MASK_1;
    
        loc_cfg[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;      
        loc_cfg[0].instance = API_MDM_INSTANCE_1;
        
        /* region_id */
        status = Test_MDMCHLOGO_SysStrCreate(TEST_MDMCHLOGO_REGION_ID_1, 
                                            &reg_id_handle1);
        if(OK == status)
        {
            loc_cfg[0].info.region_info.region_id = reg_id_handle1;
        }
        else
        {
            status = NOT_OK;
            break;
        }       
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_015_SuspendAndResumeDownloading", 
            "APIMdmConfigureDataAcquisitionParam called"));
        
        /* API to configure data params */
        mdm_status = APIMdmConfigureDataAcquisitionParam(num_locators,
                                                        &loc_cfg,
                                                        &media_cfg_data);
        if(API_MDM_STATUS_OK != mdm_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMCHLOGO_015_SuspendAndResumeDownloading", 
                "!!!!! APIMdmConfigureDataAcquisitionParam FAILED, mdm_status:[0x%x]", 
                mdm_status));
            
            status = NOT_OK;        
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_015_SuspendAndResumeDownloading", 
            "\n\n\n*************Unplug Ethernet*************\n\n\n"));    

        sleep(60);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_015_SuspendAndResumeDownloading", 
            "\n\n\n*************Plug Ethernet*************\n\n\n"));    

        OSTimeDly(4 * 1000);    /* delay required to configure asset params by MDM */ 

        /* get download status */
        dowl_status = MDM_MDXCIM_CHL_IsDataCollected();
        if(true == dowl_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMCHLOGO_015_SuspendAndResumeDownloading", 
                "Download is successful"));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "MDMCHLOGO_015_SuspendAndResumeDownloading", 
                "Download is failed, dowl_status:[0x%x]", dowl_status));
            status = NOT_OK;
        }

    }while(0);
    
    /* test case validation */
    if(OK == status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_015_SuspendAndResumeDownloading", 
            "[TC_id]:[%u] - PASSED", testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "MDMCHLOGO_015_SuspendAndResumeDownloading", 
            "[TC_id]:[%u] - FAILED", testcase_id));
    }
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "MDMCHLOGO_015_SuspendAndResumeDownloading", 
        "[TC_id]:[%u], status:[%d] --Exit", testcase_id, status));
    
    return(status); 
}

