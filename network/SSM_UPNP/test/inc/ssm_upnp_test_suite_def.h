/*****************************************************************************
 *	File name : ssm_upnp_test_suite_def.h
 *	Purpose	  : This file contains suite definitions.
 *
 *
 *****************************************************************************/
#ifndef _SSM_UPNP_TEST_SUITE_DEF_H_
#define _SSM_UPNP_TEST_SUITE_DEF_H_

#include "ssm_upnp_test_common.h"
#include "ssm_upnp_test_suite_upnp.h"


#define SSM_UPNP_TESTS { \
        { "0 SSM UPNP Init test", (TEST_FUNCPTR)SSM_UPNP_TEST_Init }, \
        { "1 SSM UPNP Term test", (TEST_FUNCPTR)SSM_UPNP_TEST_Term }, \
        { "2 SSM UPNP Start and Stop test", (TEST_FUNCPTR)SSM_UPNP_TEST_Start_Stop }, \
        { "3 SSM UPNP Enable and Disable test", (TEST_FUNCPTR)SSM_UPNP_TEST_Enable_Disable }, \
        { "4.1 SSM UPNP Device: Sync action test", (TEST_FUNCPTR)SSM_UPNP_TEST_Device_SyncAction }, \
        { "4.2 SSM UPNP Device: Async action test", (TEST_FUNCPTR)SSM_UPNP_TEST_Device_AsyncAction }, \
        { "4.3 SSM UPNP Device: device not ready test", (TEST_FUNCPTR)SSM_UPNP_TEST_Device_NotReady }, \
        { "4.4 SSM UPNP Device: network loss test", (TEST_FUNCPTR)SSM_UPNP_TEST_Device_NetworkLoss }, \
        { "4.5 SSM UPNP Device: multi-service test", (TEST_FUNCPTR)SSM_UPNP_TEST_Device_MultiServices }, \
        { "4.6 SSM UPNP Device: device sharing test", (TEST_FUNCPTR)SSM_UPNP_TEST_Device_Sharing }, \
        { "4.7 SSM UPNP Device: multi upnp root device test", (TEST_FUNCPTR)SSM_UPNP_TEST_Device_MultiRootDevice }, \
        { "5 SSM_UPNP_TEST_Client_Interface", (TEST_FUNCPTR)SSM_UPNP_TEST_Client_Interface }, \
        { "6 SSM_UPNP_TEST_Client_Sharing", (TEST_FUNCPTR)SSM_UPNP_TEST_Client_Sharing }, \
        { "6.1 SSM_UPNP_TEST_Client_SubscribeExFailure", (TEST_FUNCPTR)SSM_UPNP_TEST_Client_SubscribeExFailure }, \
        { "6.2 SSM_UPNP_TEST_Client_Subscribe2ndFailure", (TEST_FUNCPTR)SSM_UPNP_TEST_Client_Subscribe2ndFailure }, \
        { "6.3 SSM_UPNP_TEST_Client_SubscribeAutorenewFailure", (TEST_FUNCPTR)SSM_UPNP_TEST_Client_SubscribeAutorenewFailure }, \
        { "7 SSM_UPNP_TEST_Device_Client_Interface", (TEST_FUNCPTR)SSM_UPNP_TEST_Device_Client_Interface }, \
        { "8 SSM_UPNP_TEST_Client_EmbeddedDevice", (TEST_FUNCPTR)SSM_UPNP_TEST_Client_EmbeddedDevice }, \
        { "9 SSM_UPNP_TEST_Client_VendorDevice", (TEST_FUNCPTR)SSM_UPNP_TEST_Client_VendorDevice }, \
        { "10 SSM_UPNP_TEST_StressAsyncDownload", (TEST_FUNCPTR)SSM_UPNP_TEST_StressAsyncDownload}, \
        { "11 SSM_UPNP_TEST_DM_Interface", (TEST_FUNCPTR)SSM_UPNP_TEST_DM_Interface}, \
        { "12 SSM_UPNP_TEST_X_Config_Manifest_Element", (TEST_FUNCPTR)SSM_UPNP_TEST_X_Config_Manifest_Element}, \
        { "13 SSM_UPNP_TEST_FusionGateway_Only", (TEST_FUNCPTR)SSM_UPNP_TEST_FusionGateway_Only}, \
        { "14 SSM_UPNP_TEST_Stop_Mid_Async_Action", (TEST_FUNCPTR)SSM_UPNP_TEST_Stop_Mid_Async_Action }, \
        { "15 SSM_UPNP_TEST_Alive_Tests", (TEST_FUNCPTR)SSM_UPNP_TEST_Alive_Tests}, \
        { "16 SSM_UPNP_TEST_Coverage", (TEST_FUNCPTR)SSM_UPNP_TEST_Coverage}, \
        { "17 SSM_UPNP_TEST_Client_Stop_Mid_Async_action", (TEST_FUNCPTR)SSM_UPNP_TEST_Client_Stop_Mid_Async_action} \
};

#define SSM_UPNP_TESTS_SUITE_2 { \
        { "1 SSM_UPNP_TEST_Big", (TEST_FUNCPTR)SSM_UPNP_TEST_Big},    \
};

#define SSM_UPNP_TESTS_SUITE_3 { \
        { "1 SSM_UPNP_TEST_MonitorServiceEx", (TEST_FUNCPTR)SSM_UPNP_TEST_MonitorServiceEx},  \
};


#endif /* _SSM_UPNP_TEST_SUITE_DEF_H_ */

