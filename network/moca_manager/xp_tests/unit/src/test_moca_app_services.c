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
#include "mock_moca_app_services.h"

#define MAX_MOCA_EVENT_HANDLERS 2
typedef struct sys_event_handler
{
    uint32_t event;
    MOCA_STATUS (*Handler)(void *payload);
}APP_EVENT_HANDLER;

typedef struct _MOCA_EV_CLBK_PARAMS_
{
    MOCAEventHandler handler;
    ULONG mask;
    MOCA_HANDLE handlerID;
}MOCA_EV_CLBK_PARAMS;


/*******************************************************************************
 *  Function Name : test_MOCA_AppEventHandler_positive
 *  Description   : positive test cases for MOCA_AppEventHandler
 ******************************************************************************/

static void test_MOCA_AppEventHandler_positive(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS  return_value;
    np_mock_by_name("MOCA_ReadFIFO", &NPM_MOCA_ReadFIFO);
    APP_EVENT_HANDLER handler;
    MOCA_EV_PAYLOAD moca_pld;
    handler.event=MOCA_EV_ACTIVATE;


    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_ReadFIFO",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    moca_pld.event=MOCA_EV_ACTIVATE;
    moca_pld.payload =NULL;

    npf_status = NPF_API_setParamAlways(
                        "MOCA_ReadFIFO",
                        1,
                        &moca_pld,
                        sizeof(XMoCAStatus));

    MOCA_AppEventHandler();
    NP_ASSERT_EQUAL(moca_pld.event,MOCA_EV_ACTIVATE);
    NP_ASSERT_EQUAL(moca_pld.payload,NULL);
    NP_ASSERT_EQUAL(handler.event,MOCA_EV_ACTIVATE);
    np_unmock_by_name("MOCA_ReadFIFO");
}


/*******************************************************************************
 *  Function Name : test_MOCA_DeRegisterMoCAEventHandler_null
 *  Description   : null test cases for MOCA_DeRegisterMoCAEventHandler
 ******************************************************************************/

static void test_MOCA_DeRegisterMoCAEventHandler_null(void)
{
    MOCA_STATUS status;
    status=MOCA_DeRegisterMoCAEventHandler(MOCA_HANDLE_INVALID);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_NOT_OK);
}
/*******************************************************************************
 *  Function Name : test_MOCA_DeRegisterMoCAEventHandler_positive
 *  Description   : positive test cases for MOCA_DeRegisterMoCAEventHandler
 ******************************************************************************/

static void test_MOCA_DeRegisterMoCAEventHandler_positive(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;
    MOCA_STATUS status;
    MOCA_HANDLE handlerID;
    ULONG mask;
    MOCAEventHandler handler;
    MOCA_AppServicesInit();
    np_mock_by_name("IsHandlerAlreadyRegistered", &NPM_IsHandlerAlreadyRegistered);

    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "IsHandlerAlreadyRegistered",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    MOCA_RegisterEventHandler(handler,mask);

    return_value=MOCA_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "IsHandlerAlreadyRegistered",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));
    
    status=MOCA_DeRegisterMoCAEventHandler(0);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
    np_unmock_by_name("IsHandlerAlreadyRegistered");

}

/*******************************************************************************
 *  Function Name : test_MOCA_DeRegisterMoCAEventHandler_negative
 *  Description   : negative test cases for MOCA_DeRegisterMoCAEventHandler
 ******************************************************************************/

static void test_MOCA_DeRegisterMoCAEventHandler_negative(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;
    MOCA_STATUS status;
    MOCA_AppServicesInit();
    MOCA_HANDLE handlerID;
    np_mock_by_name("IsHandlerAlreadyRegistered", &NPM_IsHandlerAlreadyRegistered);

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "IsHandlerAlreadyRegistered",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));
    status=MOCA_DeRegisterMoCAEventHandler(handlerID);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_NOT_OK);
    np_unmock_by_name("IsHandlerAlreadyRegistered");
}

/*******************************************************************************
 *  Function Name : test_MOCA_RegisterEventHandler_null
 *  Description   : null test cases for MOCA_RegisterEventHandler
 ******************************************************************************/

static void test_MOCA_RegisterEventHandler_null(void)
{
    MOCA_HANDLE status;
    ULONG mask;
    MOCAEventHandler handler;
    MOCA_AppServicesInit();
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    status=MOCA_RegisterEventHandler(NULL,mask);
    NP_ASSERT_EQUAL(status,MOCA_HANDLE_INVALID);
}

/*******************************************************************************
 *  Function Name : test_MOCA_RegisterEventHandler_negative
 *  Description   : negative test cases for MOCA_RegisterEventHandler
 ******************************************************************************/

static void test_MOCA_RegisterEventHandler_negative(void)
{
    MOCA_STATUS status;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCAEventHandler handler;
    SYSTEM_STATUS  return_value;
    ULONG mask;
    MOCA_AppServicesInit();

    np_mock_by_name("IsHandlerAlreadyRegistered", &NPM_IsHandlerAlreadyRegistered);
    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "IsHandlerAlreadyRegistered",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    
    status=MOCA_RegisterEventHandler(handler,mask);
    NP_ASSERT_EQUAL(status,MOCA_HANDLE_INVALID);
    np_unmock_by_name("IsHandlerAlreadyRegistered");
}

/*******************************************************************************
 *  Function Name : test_MOCA_UpdateEventHandlerMask_positive
 *  Description   : positive test cases for MOCA_UpdateEventHandlerMask
 ******************************************************************************/

static void test_MOCA_UpdateEventHandlerMask_positive(void)
{
    MOCA_STATUS status;
    ULONG mask;
    MOCA_HANDLE handlerId;
    MOCA_AppServicesInit();
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    status=MOCA_UpdateEventHandlerMask(MOCA_INVALID_HANDLE,mask);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_UpdateEventHandlerMask_negative
 *  Description   : negative test cases for MOCA_UpdateEventHandlerMask
 ******************************************************************************/

static void test_MOCA_UpdateEventHandlerMask_negative(void)
{
    MOCA_STATUS status;
    ULONG mask;
    MOCA_HANDLE handlerId;
    MOCA_AppServicesInit();
    status=MOCA_UpdateEventHandlerMask(handlerId,mask);
    NP_ASSERT_EQUAL(status,MOCA_STATUS_NOT_OK);
}

