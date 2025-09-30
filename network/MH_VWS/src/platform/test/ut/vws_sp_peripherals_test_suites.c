#include "vws_test_internal.h"
#include <fcntl.h>
#include "vws_test_util.h"

#define PERIPHERALS_PATH        "/devices/123/peripherals"
#define PERIPHERAL_USB_PATH     "/devices/123/peripherals/pUsb"
#define PERIPHERAL_SC_PATH      "/devices/123/peripherals/pSC"
#define PERIPHERAL_USB_DEVICES_PATH      "/devices/123/peripherals/pUsb/usbDevices"
#define PERIPHERAL_USB_DEVICE_ID_PATH      "/devices/123/peripherals/pUsb/usbDevices/0"
#define PERIPHERAL_USB_DEVICE_ID_PATH_INVALID      "/devices/123/peripherals/pUsb/usbDevicesa/abc"
#define PERIPHERAL_USB_PARTITIONS_PATH    "/devices/123/peripherals/pUsb/usbDevices/0/partitions/0"
#define PERIPHERAL_USB_PARTITIONS_INVALID_PATH    "/devices/123/peripherals/pUsb/usbDevices/0/partitions/ss0"
#define PERIPHERAL_USB_PARTITIONS_ROOT_PATH      "/devices/123/peripherals/pUsb/usbDevices/0/partitions/0/root"

CU_TestInfo sp_peripherals_test_suites[] = {
        {"01 - Peripherals - Request Process retrieving peripheral devices", Test_01_01_SP_PERIPHERALS},
        CU_TEST_INFO_NULL
};

static bool isCallbackCalled = false;
static int *user_test_data;
static int http_status_code;
static char mydata[50] = "MyData";

static void SPCallback( void *userData,
                        uint32_t httpCode,
                        int32_t respSize,
                        const char* contentType,
                        bool completed,
                        const char *additionalHeader,
                        const char *respBuffer,
                        uint32_t respBufferSize,
                        bool redirect)
{
    isCallbackCalled = true;
    user_test_data = (int *)userData;
    http_status_code = httpCode;
}

static int init_sp_peripherals_test_suite()
{
    return 0;
}

static int clean_sp_peripherals_test_suite()
{
    return 0;
}

CU_SuiteInfo * get_sp_peripherals_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[Peripherals : Basic]", init_sp_peripherals_test_suite, clean_sp_peripherals_test_suite, sp_peripherals_test_suites};
    return &this_suit_info;
}

static void resetCallbackDefaults(){
    isCallbackCalled = false;
    user_test_data = NULL;
    http_status_code = 0;
}

/* test case to get peripherals  */
void Test_01_01_SP_PERIPHERALS(void)
{
    VWSS_SP_REQUEST_PARAMS request_params_peripherals = {   "GET", PERIPHERALS_PATH,
                                                            strlen(PERIPHERALS_PATH) + 1,
                                                            NULL, 0, NULL, 0,
                                                            (void *)mydata,
                                                            SPCallback};
    VWSS_SP_REQUEST_PARAMS request_params_peripheral_usb = {   "GET", PERIPHERAL_USB_PATH,
                                                                strlen(PERIPHERAL_USB_PATH) + 1,
                                                                NULL, 0, NULL, 0,
                                                                (void *)mydata,
                                                                SPCallback};
    VWSS_SP_REQUEST_PARAMS request_params_peripheral_sc = { "GET", PERIPHERAL_SC_PATH,
                                                            strlen(PERIPHERAL_SC_PATH) + 1,
                                                            NULL, 0, NULL, 0,
                                                            (void *)mydata,
                                                            SPCallback};

    VWSS_SP_REQUEST_PARAMS request_params_peripheral_usb_list = { "GET", PERIPHERAL_USB_DEVICES_PATH,
                                                            strlen(PERIPHERAL_USB_DEVICES_PATH) + 1,
                                                            NULL, 0, NULL, 0,
                                                            (void *)mydata,
                                                            SPCallback};

    VWSS_SP_REQUEST_PARAMS request_params_peripheral_usb_device_id = { "GET", PERIPHERAL_USB_DEVICE_ID_PATH,
                                                            strlen(PERIPHERAL_USB_DEVICE_ID_PATH)+1,
                                                            NULL, 0, NULL, 0,
                                                            (void *)mydata,
                                                            SPCallback};

    VWSS_SP_REQUEST_PARAMS request_params_peripheral_invalid_usb_device_id = { "GET", PERIPHERAL_USB_DEVICE_ID_PATH_INVALID,
                                                            strlen(PERIPHERAL_USB_DEVICE_ID_PATH_INVALID)+1,
                                                            NULL, 0, NULL, 0,
                                                            (void *)mydata,
                                                            SPCallback};

    VWSS_SP_REQUEST_PARAMS request_params_peripheral_partition_list = { "GET", PERIPHERAL_USB_PARTITIONS_PATH,
                                                            strlen(PERIPHERAL_USB_PARTITIONS_PATH)+1,
                                                            NULL, 0, NULL, 0,
                                                            (void *)mydata,
                                                            SPCallback};

    VWSS_SP_REQUEST_PARAMS request_params_peripheral_partition_list_invalid_path = { "GET", PERIPHERAL_USB_PARTITIONS_INVALID_PATH,
                                                            strlen(PERIPHERAL_USB_PARTITIONS_INVALID_PATH)+1,
                                                            NULL, 0, NULL, 0,
                                                            (void *)mydata,
                                                            SPCallback};

    VWSS_SP_REQUEST_PARAMS request_params_peripheral_usb_root = { "GET", PERIPHERAL_USB_PARTITIONS_ROOT_PATH,
                                                            strlen(PERIPHERAL_USB_PARTITIONS_ROOT_PATH),
                                                            NULL, 0, NULL, 0,
                                                            (void *)mydata,
                                                            SPCallback};

    /* Passing Invalid request params */
    if(SYSTEM_STATUS_IS_OK(VWSS_SP_Peripherals_ProcessRequest(NULL)))
    {
        CU_FAIL("VWSS_SP_Peripherals_ProcessRequest UT Failed !!!! Reason: Input param validation is not taken care");
    }
    resetCallbackDefaults();

    /* passing with valid params  - /peripherals*/
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Peripherals_ProcessRequest(&request_params_peripherals)))
    {
        CU_FAIL("VWSS_SP_Peripherals_ProcessRequest UT Failed !!!! Reason: valid params failed");
    }
    resetCallbackDefaults();

    /* passing with valid params  - /peripherals/pUsb*/
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Peripherals_ProcessRequest(&request_params_peripheral_usb)))
    {
        CU_FAIL("VWSS_SP_Peripherals_ProcessRequest UT Failed !!!! Reason: valid params failed");
    }
    resetCallbackDefaults();

    /* passing with valid params  - /peripherals/pSC*/
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Peripherals_ProcessRequest(&request_params_peripheral_sc)))
    {
        CU_FAIL("VWSS_SP_Peripherals_ProcessRequest UT Failed !!!! Reason: valid params failed");
    }
    resetCallbackDefaults();

    /* passing with valid params  - /peripherals/pUsb/usbDevices*/
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Peripherals_ProcessRequest(&request_params_peripheral_usb_list)))
    {
        CU_FAIL("VWSS_SP_Peripherals_ProcessRequest UT Failed !!!! Reason: valid params failed");
    }
      resetCallbackDefaults();

    /* passing with valid params  - /peripherals/pUsb/usbDevices/0*/
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Peripherals_ProcessRequest(&request_params_peripheral_usb_device_id)))
    {
        CU_FAIL("VWSS_SP_Peripherals_ProcessRequest UT Failed !!!! Reason: valid params failed");
    }
      resetCallbackDefaults();

    /* passing with invalid params  - /peripherals/pUsb/usbDevices/abc*/
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Peripherals_ProcessRequest(&request_params_peripheral_invalid_usb_device_id)))
    {
        CU_FAIL("VWSS_SP_Peripherals_ProcessRequest UT Failed !!!! Reason: invalid params failed");
    }
    resetCallbackDefaults();

    /* passing with valid params  - /devices/123/peripherals/pUsb/usbDevices/0/partitions/0*/
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Peripherals_ProcessRequest(&request_params_peripheral_partition_list)))
    {
        CU_FAIL("VWSS_SP_Peripherals_ProcessRequest partitions list UT Failed !!!! Reason: valid params failed");
    }
    resetCallbackDefaults();

    /* passing with in valid params  - /devices/123/peripherals/pUsb/usbDevices/0/partitions/ss0*/
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Peripherals_ProcessRequest(&request_params_peripheral_partition_list_invalid_path)))
    {
        CU_FAIL("VWSS_SP_Peripherals_ProcessRequest invalid path partitions list UT Failed !!!! Reason: valid params failed");
    }
    resetCallbackDefaults();

    /* passing with valid params  - /devices/123/peripherals/pSC/usbDevices/0/partitions/0/root */
    request_params_peripheral_usb_root.path = malloc(strlen(PERIPHERAL_USB_PARTITIONS_ROOT_PATH)+1);
    strcpy(request_params_peripheral_usb_root.path, PERIPHERAL_USB_PARTITIONS_ROOT_PATH);
    if(!SYSTEM_STATUS_IS_OK(VWSS_SP_Peripherals_ProcessRequest(&request_params_peripheral_usb_root)))
    {
        CU_FAIL("VWSS_SP_Peripherals_ProcessRequest UT Failed !!!! Reason: valid params failed");
    }
    resetCallbackDefaults();
}


