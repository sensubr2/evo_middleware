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
#include "mock_moca_event_handler.h"

/*******************************************************************************
 *  Function Name : test_MOCA_XmocaEventHandler_node_joined_event
 *  Description   : positive test cases for MOCA_XmocaEventHandler_node_joined_event
 ******************************************************************************/


static void test_MOCA_XmocaEventHandler_node_joined_event(void)
{
    np_mock_by_name("xmoca_get_event", &NPM_xmoca_get_event);
    int32_t fd;
    XMoCAEvent xmoca_event;
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_event",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    xmoca_event.event=XMOCA_EVENT_NODE_JOINED;

    npf_status = NPF_API_setParamAlways(
                        "xmoca_event",
                        2,
                        &xmoca_event,
                        sizeof(XMoCAStatus));
    
    MOCA_XmocaEventHandler(fd);
    NP_ASSERT_EQUAL(xmoca_event.event,XMOCA_EVENT_NODE_JOINED);
    np_unmock_by_name("xmoca_get_event");

}


/*******************************************************************************
 *  Function Name : test_MOCA_XmocaEventHandler_node_dropped_event
 *  Description   : positive test cases for MOCA_XmocaEventHandler_node_dropped_event
 ******************************************************************************/

static void test_MOCA_XmocaEventHandler_node_dropped_event(void)
{
    int32_t fd;
    XMoCAEvent xmoca_event;
    np_mock_by_name("xmoca_get_event", &NPM_xmoca_get_event);
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_event",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    xmoca_event.event=XMOCA_EVENT_NODE_DROPPED;

    npf_status = NPF_API_setParamAlways(
                        "xmoca_event",
                        2,
                        &xmoca_event,
                        sizeof(XMoCAStatus));
    
    MOCA_XmocaEventHandler(fd);
    NP_ASSERT_EQUAL(xmoca_event.event,XMOCA_EVENT_NODE_DROPPED);
    np_unmock_by_name("xmoca_get_event");

}

/*******************************************************************************
 *  Function Name : test_MOCA_XmocaEventHandler_reset_event
 *  Description   : positive test cases for MOCA_XmocaEventHandler_reset_event
 ******************************************************************************/

static void test_MOCA_XmocaEventHandler_reset_event(void)
{
    int32_t fd;
    XMoCAEvent xmoca_event;
    np_mock_by_name("xmoca_get_event", &NPM_xmoca_get_event);
    NPF_STATUS  npf_status = NPF_STATUS_OK; 
    SYSTEM_STATUS  return_value;

    return_value=MOCA_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                                                        "xmoca_get_event",
                                                                        &return_value,
                                                                        sizeof(MOCA_STATUS));

    xmoca_event.event=XMOCA_EVENT_NETWORK_RESET;

    npf_status = NPF_API_setParamAlways(
                        "xmoca_event",
                        2,
                        &xmoca_event,
                        sizeof(XMoCAStatus));
    
    MOCA_XmocaEventHandler(fd);
    NP_ASSERT_EQUAL(xmoca_event.event,XMOCA_EVENT_NETWORK_RESET);
    np_unmock_by_name("xmoca_get_event");

}

