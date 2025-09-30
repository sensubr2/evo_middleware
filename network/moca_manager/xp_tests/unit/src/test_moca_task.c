/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : MOCA Task
*  File Name         : test_moca_task.c
*  Author            : karthik puttegowda
*  Originated        :
*
*  Description       :Novaprova test cases for moca_task.c
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#include <poll.h>
#include <string.h>
#include <errno.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

/* HDI Headers */
#include "type.h"

/*CDI Include */
#include "xmoca.h"

/*ucos headers*/
#include "ucos.h"

/* Intermodule includes */
#include "moca_api.h"
#include "moca_common.h"
#include "moca_cfg.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

#include <np.h>
#include "np_mock_framework.h"
#include "mock_moca_task.h"

/*******************************************************************************
 *  Function Name : test_MOCA_TaskInit_positive
 *  Description   : positive test cases for MOCA_TaskInit
 ******************************************************************************/

static void test_MOCA_TaskInit_positive(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;
    OS_STATUS os_error = OS_NO_ERR;

    np_mock_by_name("MOCA_GetMocaThreadParams", &NPM_MOCA_GetMocaThreadParams);
    np_mock_by_name("OSAddTask", &NPM_OSAddTask);

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetMocaThreadParams",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value=OS_NO_ERR;
    npf_status = NPF_API_returnAlways(
                                      "OSAddTask",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_TaskInit();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_TASK_INIT_SUCCESS);
    np_unmock_by_name("MOCA_GetMocaThreadParams");
    np_unmock_by_name("OSAddTask");

}

/*******************************************************************************
 *  Function Name : test_MOCA_TaskInit_TaskInitfail
 *  Description   : negative test cases for MOCA_TaskInit
 ******************************************************************************/

static void test_MOCA_TaskInit_TaskInitfail(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;
    OS_STATUS OS_ERR;

    np_mock_by_name("MOCA_GetMocaThreadParams", &NPM_MOCA_GetMocaThreadParams);
    np_mock_by_name("OSAddTask", &NPM_OSAddTask);

    
    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetMocaThreadParams",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_TaskInit();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_TASK_INIT_FAILED);


    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_GetMocaThreadParams",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    return_value=OS_ERR;
    npf_status = NPF_API_returnAlways(
                                      "OSAddTask",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    status=MOCA_TaskInit();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_TASK_INIT_FAILED);
    np_unmock_by_name("MOCA_GetMocaThreadParams");
    np_unmock_by_name("OSAddTask");

}

