/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     :
*  File Name            : mdm_mock_main.c
*  Author               : Mahind PG
*  Originated           : 25/12/11
*
*  Description          : This file actually intiates the MDM Mock.
*
*******************************************************************************/
/* ANSI Includes */
#include <string.h>
#include <stdio.h>
#include <nds/xstd.h>
#include <stdlib.h>
#include <errno.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

/*General  Include */
#include "ucos.h"
#include "type.h"
#include "systemutil_xml.h"

/*API Include*/
#include "apitype.h"
#include "apixdbg.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "diag_log.h"

/* MDM API Includes */
#include "apimdm.h"
#include "apitype.h"
#include "apiofs.h"
#include "sqlite3.h"
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

/* MDM External Includes */
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "cmdc_property.h"
#include "cmdc_filter_sort.h"

/* MDM External Includes */
#include "content_util.h"
#include "xtvtypes.h"
#include "x37_ctlg.h"
#include "x37_common.h"
#include "pcdb.h"
#include "pcdbif.h"
#include "sam.h"
/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_log.h"
#include "apiofs.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_utils.h"
#include "mdm_interface.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_rmd_client.h"
#include "mdm_mda_mrdvr.h"
#include "mdm_mda_pcdb.h"
#include "mdm_mda_http.h"
#include "mdm_storage.h"
#include "mdm_chl_cm_client.h"
#include "mdm_tnl_cm_client.h"
#include "mdm_mock_cmdc.h"


void listener(
                uint32_t           user_context,
                API_MDM_HANDLE     req_handle,
                API_MDM_EVENT      event,
                void *             payload );

#define SYSTEMLOCATOR_PROTOCOL_TVA    7U


static int is_cuint_done = 0;
extern uint32_t    watchdog_count;
OS_EVENT* g_mdm_cunit_sem;
OS_EVENT* g_mdm_debug_sem;
OS_EVENT* g_mdm_memory_sem;

/******************* Static Functions ******************/
static void MDM_MOCK_Initiaize(void);

void MDM_MOCK_CUnitTestCompleted(void);

int Read_IP_Address(void);

char * Get_IP_Address(void);

char * IP_Address = NULL;


/*****************************************************************************
 *  Function Name : main
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 *****************************************************************************/
int main(int argc, char *argv[])
{
    API_MDM_STATUS  api_mdm_status = API_MDM_STATUS_OK;
    uint32_t        suite_from  = 0;
    uint32_t        suite_to    = 0;

    /* CQ: 898656 */
    /* Semaphore created to resolve hang issue while execuiting
     C-unit test in PC MOCK */
    g_mdm_cunit_sem = OSSemCreate(1);
    g_mdm_debug_sem = OSSemCreate(1);
    g_mdm_memory_sem = OSSemCreate(1);

    Read_IP_Address();
    MDM_MOCK_Initiaize();

    api_mdm_status = API_MDM_Init();

    MDM_CHL_StorageCallback(MDM_STORAGE_TYPE_HDD, MDM_STORAGE_STATE_PVR , MDM_STORAGE_EVENT_UNDEF);
    MDM_CM_GetSourceStatus(API_MDM_RETRIEVAL_SOURCE_HTTP, MDM_INT_SOURCE_STATUS_ACTIVE);

    api_mdm_status = APIMdmInitialize();
    //PCDB_Status_Notify_callback(PCDB_DB_STATUS_POPULATED_PVR_DB);

    usleep(3000000); /* To Initialize MDM */

#ifdef MDM_MRDVR_ENALED

    MDM_CUNIT_Init();

    /*
     * 001 - 100 --> BASIC
     * 101 - 200 --> MRDVR
     * 201 - 300 --> PCDB
     * 301 - 400 --> CMDC
     * 401 - 500 --> CHANNEL LOGO
     * 501 - 600 --> CACHING
     */
     if(3 == argc)
     {
        suite_from = atol(argv[1]);
        suite_to = atol(argv[2]);
     }
     else
     {
        suite_from  = 101;
        suite_to    = 600;
     }

    MDM_CUNIT_Trigger(suite_from, suite_to);

    while (!is_cuint_done)
    {
        usleep(1000000); /* Check for every (1*10)second */
    }

#endif /* #if 0 */

    return (0);
}



/*****************************************************************************
 *  Function Name : MDM_MOCK_CUnitTestCompleted
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         None.
 *
 *****************************************************************************/
void MDM_MOCK_CUnitTestCompleted(void)
{
    is_cuint_done = 1;
}


/*****************************************************************************
 *  Function Name : Read_IP_Address
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 *****************************************************************************/
int Read_IP_Address(void)
{
        char hostbuf[256];
        char * ipbuf;
        struct hostent *hostentry;
        int ret;

        ret = gethostname(hostbuf,sizeof(hostbuf));

        if(-1 == ret)
        {
                perror("gethostname");
                exit(1);
        }

        hostentry = gethostbyname((char *)hostbuf);

        if(NULL == hostentry)
        {
                perror("gethostbyname");
                exit(1);
        }

        ipbuf = inet_ntoa(*(struct in_addr *)(hostentry->h_addr_list[0]));

        if(NULL == ipbuf)
        {
                perror("inet_ntoa");
                exit(1);
        }

        IP_Address = ipbuf;

        printf("Hostname: %s Host IP: %s\n", hostbuf, ipbuf);

        return 0;
}

/*****************************************************************************
 *  Function Name : Get_IP_Address
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return         IP_Address
 *
 *****************************************************************************/
char * Get_IP_Address(void)
{
    return IP_Address;
}



/*****************************************************************************
 *  Function Name : MDM_MOCK_Initiaize
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 *****************************************************************************/
void MDM_MOCK_Initiaize(void)
{
    MDM_MOCK_Ofs_Init();
}

#if defined (MDM_MOCK_ENABLED) && !defined (MDM_MRDVR_ENALED)
/******************************************************************************
 *    Function Name : Test_MDM_Scenario_Listener
 *****************************************************************************/
 /*!
 *    \brief        Common listener for all the testcase
 *
 *    \param[in]
 *
 *    \return
 *****************************************************************************/
void Test_MDM_Scenario_Listener(uint32_t event)
{

}
#endif


