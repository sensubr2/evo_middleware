/*
    Copyright (c) NDS Limited 2008

    P R O P R I E T A R Y & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file containes the test common code

    Change History

    Date        Author      Description
    27/04/06    Y. Pasquali Created

*/

#ifndef __SSM_UPNP_TEST_COMMON_H_
#define __SSM_UPNP_TEST_COMMON_H_

#include <CUnit.h>
#include "systemalarm.h"
#include "memman_api.h"

#include "ssm_upnp_client.h"
#include "ssm_upnp_test_debug.h"

typedef enum
{
  SSM_UPNP_TEST_DEVICE_ACTION_POWER_ON,
  SSM_UPNP_TEST_DEVICE_ACTION_POWER_OFF,
  SSM_UPNP_TEST_DEVICE_ACTION_LONG_NAME,
  SSM_UPNP_TEST_DEVICE_ACTION_BIG,
  SSM_UPNP_TEST_DEVICE_ACTION_BIG_REPLY
} SSM_UPNP_TEST_DEVICE_ACTION;

typedef enum
{
    SSM_UPNP_TEST_CLIENT_UNDEF,
    SSM_UPNP_TEST_CLIENT_SHUTDOWN,
} SSM_UPNP_TEST_CLIENT_CONTROL_ENUM;

typedef enum
{
    SSM_UPNP_TEST_SECOND_CLIENT_UNDEF,
    SSM_UPNP_TEST_SECOND_CLIENT_STOP_SSM,
    SSM_UPNP_TEST_SECOND_CLIENT_SHUTDOWN,
} SSM_UPNP_TEST_SECOND_CLIENT_CONTROL_ENUM;


typedef struct
{
    SSM_UPNP_TEST_CLIENT_CONTROL_ENUM control;
    uint32_t flags;                  /* use this with appropriate macros when no handshake needed */
    uint32_t msearch_count;          /* number of responses to send this will usually be 1,
                                        2 if the enable is done after monitor calls
                                        or many in the limits test */
    uint32_t async_time;             /* time in millisecs to set alarm to commence an async download 
                                        0 will mean existing behaviour ie cb before func return */
    uint32_t async_steps;            /* downloads will be fired in groups as they unpended by various mechanisms
                                        0 timed wait hopefully do all
                                        1 stop before first (device)
                                        2 stop before second (first/second service)
                                        3 stop before third (third service)
                                     */
                                        

    volatile SSM_UPNP_TEST_SECOND_CLIENT_CONTROL_ENUM second_client_control;  /* Set this enum to control the actions
                                                                            of the second client thread  */
    sem_t    second_client_control_sem;                                  /* Semaphore to notify of action */

    SSM_UPNP_TEST_DEVICE_ACTION upnp_device_action;                      /**/

    char     ssm_upnp_cfg[40];            /* name of config file (default ssm_upnp.cfg)
                                        modified to do stress tests      */      

} SSM_UPNP_TEST_SYNC;

extern SSM_UPNP_TEST_SYNC *g_sync_ssm_upnp_ptr;  /* defined in main test func */
extern char*        g_test_ssm_upnp_cfg;  /* defined in main test func */

#define SSM_UPNP_TEST_FLAG_SET(x)           (g_sync_ssm_upnp_ptr->flags |= (uint32_t)(x))
#define SSM_UPNP_TEST_FLAG_CLEAR(x)         (g_sync_ssm_upnp_ptr->flags &= (uint32_t)(~(uint32_t)(x)))
#define SSM_UPNP_TEST_FLAG_IS_SET(x)        (g_sync_ssm_upnp_ptr->flags & (uint32_t)(x))
#define SSM_UPNP_TEST_FLAG_IS_CLEAR(x)      (!(g_sync_ssm_upnp_ptr->flags & (uint32_t)(x)))

#define SSM_UPNP_TEST_FLAG_UPNP_SEARCHASYNC_OVERSLEEP    2U
#define SSM_UPNP_TEST_FLAG_UPNP_SEARCHASYNC_FAILTEST     4U
#define SSM_UPNP_TEST_FLAG_UPNP_SEARCH_NOODLE            8U  /* this noodles the device type and version
                                                           in responses according to a particular
                                                           pattern to test limits */

#define SSM_UPNP_TEST_FLAG_UPNP_SERVICE_DOWNLOAD_FAIL_CB 0x10U /* used in MOCK_UpnpDownloadUrlItemAsync to */
#define SSM_UPNP_TEST_FLAG_UPNP_DEVICE_DOWNLOAD_FAIL_CB  0x20U /* return failure in a callback             */
#define SSM_UPNP_TEST_FLAG_UPNP_DOWNLOAD_FAIL            0x40U /* return failure from func itself          */
#define SSM_UPNP_TEST_FLAG_UPNP_DONT_UNREG_CLIENT        0x80U /* to allow posts after upnp_disable        */

#define SSM_UPNP_TEST_FLAG_UPNP_MULTI_ROOTDEVICE0       0x100U /* response_send - 2 devices with    */
#define SSM_UPNP_TEST_FLAG_UPNP_MULTI_ROOTDEVICE1       0x200U /*                 different url/udn */

#define SSM_UPNP_TEST_FLAG_UPNP_EMBEDDED_DEVICE_TEST     0x1000U
#define SSM_UPNP_TEST_FLAG_UPNP_MULTI_DEVICE_TEST        0x2000U

#define SSM_UPNP_TEST_FLAG_UPNP_MONITOR_SERVICE_EX_TEST        0x4000U

#define SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_SUB_FAIL     0x08000U
#define SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_UNKNOWN      0x10000U   /* 4 different error codes  */
#define SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_SOCKET       0x20000U   /* when the mock func       */

#define SSM_UPNP_TEST_FLAG_UPNP_BIG_TEST                 0x100000U
#define SSM_UPNP_TEST_FLAG_UPNP_STOP_MID_ACTION_TEST     0x200000U

#define SSM_UPNP_TEST_DEVICE_EXPIRE_TIME  8U
#define SSM_UPNP_TEST_SERVER_EXPIRES_TIME      (int) SSM_UPNP_TEST_DEVICE_EXPIRE_TIME
#define SSM_UPNP_TEST_SERVER_EXPIRES_TIME_LONG      (SSM_UPNP_TEST_SERVER_EXPIRES_TIME + 15); /* Long expire time */


void SSM_UPNP_TEST_CU_ShmClose(void);

uint32_t SSM_UPNP_TEST_GetUpnPMemorySize(void);
void SSM_Test_MockReg(void);
void SSM_UPNP_TEST_MOCK_UpnpSendAdvertisement(void);
void SSM_UPNP_TEST_MOCK_UpnpUnRegisterRootDevice(void);
void SSM_UPNP_TEST_Client_SendEvent(void);
void SSM_UPNP_TEST_Device_Action_Invoke(SSM_UPNP_TEST_DEVICE_ACTION device_action);
void SSM_UPNP_TEST_Device_Eventing(void);
void SSM_UPNP_TEST_MSearch_Sem_Init(void);
void SSM_UPNP_TEST_Wait_MSearch(void);
void SSM_UPNP_TEST_MSearch_Sem_Destroy(void);
void SSM_UPNP_TEST_Client_MSearchAlarm_cb(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data);
void SSM_UPNP_TEST_Client_MSearchTimeoutAlarm_cb(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data);
void SSM_UPNP_TEST_Client_MSearchTimeout_send(void);
void SSM_UPNP_TEST_Client_MSearchResponse_send(void);
void SSM_UPNP_TEST_Client_send_MSearchResponse(void);
uint32_t SSM_UPNP_TEST_Client_Count_MSearchResponse(void);


void SSM_UPNP_TEST_Client_MultiMSearchResponse_send(void);
void SSM_UPNP_TEST_Client_MSearch_VendorDeviceResponse_send(void);

void SSM_UPNP_TEST_SetActionFailureTest(bool test);
void SSM_UPNP_TEST_SetDeviceDescInvalidTest(bool test);
void SSM_UPNP_TEST_SetMockUPnPFailureTest(bool test);
void SSM_UPNP_TEST_SetActionIncompleteTest(bool test);
void SSM_UPNP_TEST_SetDifferentPortTest(bool test);
void SSM_UPNP_TEST_SetDeviceDescDownloadFailureTest(bool test);
void SSM_UPNP_TEST_SetServiceDescDownloadFailureTest(bool test);
void SSM_UPNP_TEST_SetDescAsyncDownloadFailureTest(bool test);
void SSM_UPNP_TEST_SetUnsubscribeFailureTest(bool test);
void SSM_UPNP_TEST_Alive_send(void);
void SSM_UPNP_TEST_X_Config_Manifest_Element(void);
void SSM_UPNP_TEST_FusionGateway_Only(void);
void SSM_UPNP_TEST_SetTestForX_NDS(uint32_t value);
void SSM_UPNP_TEST_SetDeviceUdn(void);
void SSM_UPNP_TEST_SetUdnIndex(void);
void SSM_UPNP_TEST_wait_expected_event_count(void);

#define SSM_UPNP_TEST_STATE_VAR_MAX 2U


#define SSM_UPNP_TEST_SUBSCRIBE_FAILURE 1

/** @brief Defines the name for the configuration section in the config file */
#define SSM_UPNP_TEST_MEMORY_POOL_SECTION_NAME                    "MEMORY_CONFIGURATION"

/** @brief Defines the maximum length for the pool name */
#define SSM_UPNP_TEST_MEMORY_POOL_MAX_POOL_NAME_LENGTH            64U

#endif /*SSM_UPNP_TEST_COMMON_H_*/

