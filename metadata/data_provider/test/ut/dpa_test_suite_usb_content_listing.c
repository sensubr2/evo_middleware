#include "db_test_internal.h"
#include "../../packer/json/src/inc/dpa_json_usb_content_listing.h"



/* 01 - API USB listing - NULL request_params_path*/
void Test_01_USB_CONTENT_LISTING_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    VWS_JSON_Context_t json_resp = {0};

    return_status = DPA_JSON_GetUSBContentList(NULL, &json_resp);

    if (!SYSTEM_STATUS_IS_OK(return_status) &&
            (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("01 - Test_01_USB_CONTENT_LISTING_DPA Failed !!!!");
    }
}

/* 02 - API content listing - All NULL paramaters */
void Test_02_USB_CONTENT_LISTING_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    VWS_JSON_Context_t json_resp = {0};

    DPA_JSON_REQUEST_PARAMS query_params;
    query_params.path = NULL;
    query_params.path_length = 14;
    query_params.query = NULL;
    query_params.query_length = 5;
    query_params.response_callback = NULL;
    memcpy(query_params.method, "GET", 3);

    return_status = DPA_JSON_GetUSBContentList(&query_params, &json_resp);

    if (!SYSTEM_STATUS_IS_OK(return_status) &&
            (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("02 - Test_02_USB_CONTENT_LISTING_DPA Failed !!!!");
    }
}

/* 03 - API content listing - NULL VWS_JSON_Context_t */
void Test_03_USB_CONTENT_LISTING_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS query_params;

    return_status = DPA_JSON_GetUSBContentList(&query_params, NULL);

    if (!SYSTEM_STATUS_IS_OK(return_status) &&
            (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("03 - Test_03_USB_CONTENT_LISTING_DPA Failed !!!!");
    }
}

/* 04 - API content listing - valid path without query invalid method "POST" */
void Test_04_USB_CONTENT_LISTING_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    VWS_JSON_Context_t json_resp = {0};

    DPA_JSON_REQUEST_PARAMS query_params;
    query_params.path = "/mnt/flash/usb";
    query_params.path_length = 14;
    query_params.query = NULL;
    query_params.query_length = 5;
    query_params.response_callback = NULL;
    memcpy(query_params.method, "POST", 4);

    return_status = DPA_JSON_GetUSBContentList(&query_params, &json_resp);

    if (!SYSTEM_STATUS_IS_OK(return_status) &&
            (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("04 - Test_04_USB_CONTENT_LISTING_DPA Failed !!!!");
    }
}

/* 05 - API content listing - valid path with valid offset & invalid limit query only */
void Test_05_USB_CONTENT_LISTING_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    VWS_JSON_Context_t json_resp = {0};

    DPA_JSON_REQUEST_PARAMS query_params;
    query_params.path = "/mnt/flash/usb";
    query_params.path_length = 14;
    query_params.query = "offset=0&limit=256";
    query_params.query_length = 5;
    query_params.response_callback = NULL;
    memcpy(query_params.method, "GET", 3);

    return_status = DPA_JSON_GetUSBContentList(&query_params, &json_resp);

    if (!SYSTEM_STATUS_IS_OK(return_status) &&
            (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("05 - Test_05_USB_CONTENT_LISTING_DPA Failed !!!!");
    }
}

/* 06 - API content listing - valid path with invalid offset & valid limit query only */
void Test_06_USB_CONTENT_LISTING_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    VWS_JSON_Context_t json_resp = {0};

    DPA_JSON_REQUEST_PARAMS query_params;
    query_params.path = "/mnt/flash/usb";
    query_params.path_length = 14;
    query_params.query = "offset=-10&limit=10";
    query_params.query_length = 5;
    query_params.response_callback = NULL;
    memcpy(query_params.method, "GET", 3);

    return_status = DPA_JSON_GetUSBContentList(&query_params, &json_resp);

    if (!SYSTEM_STATUS_IS_OK(return_status) &&
            (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("06 - Test_06_USB_CONTENT_LISTING_DPA Failed !!!!");
    }
}

/* 07 - API content listing - valid path with invalid offset & invalid limit query only */
void Test_07_USB_CONTENT_LISTING_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    VWS_JSON_Context_t json_resp = {0};

    DPA_JSON_REQUEST_PARAMS query_params;
    query_params.path = "/mnt/flash/usb";
    query_params.path_length = 14;
    query_params.query = "offset=-10&limit=256";
    query_params.query_length = 5;
    query_params.response_callback = NULL;
    memcpy(query_params.method, "GET", 3);

    return_status = DPA_JSON_GetUSBContentList(&query_params, &json_resp);

    if (!SYSTEM_STATUS_IS_OK(return_status) &&
            (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("07 - Test_07_USB_CONTENT_LISTING_DPA Failed !!!!");
    }
}

/* 08 - API content listing - valid path with valid dir query */
void Test_08_USB_CONTENT_LISTING_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    VWS_JSON_Context_t json_resp = {0};

    DPA_JSON_REQUEST_PARAMS query_params;
    query_params.path = "/mnt/flash/usb";
    query_params.path_length = 14;
    query_params.query = "dir=sairam";
    query_params.query_length = 5;
    query_params.response_callback = NULL;
    memcpy(query_params.method, "GET", 3);

    return_status = DPA_JSON_GetUSBContentList(&query_params, &json_resp);

    if (!SYSTEM_STATUS_IS_OK(return_status) &&
            (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("08 - Test_08_USB_CONTENT_LISTING_DPA Failed !!!!");
    }
}

/* 09 - API content listing - valid path with valid file query */
void Test_09_USB_CONTENT_LISTING_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    VWS_JSON_Context_t json_resp = {0};

    DPA_JSON_REQUEST_PARAMS query_params;
    query_params.path = "/mnt/flash/usb";
    query_params.path_length = 14;
    query_params.query = "file=sairam";
    query_params.query_length = 5;
    query_params.response_callback = NULL;
    memcpy(query_params.method, "GET", 3);

    return_status = DPA_JSON_GetUSBContentList(&query_params, &json_resp);

    if (!SYSTEM_STATUS_IS_OK(return_status) &&
            (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("09 - Test_09_USB_CONTENT_LISTING_DPA Failed !!!!");
    }
}

/* 10 - API content listing - valid path with invalid query name query */
void Test_10_USB_CONTENT_LISTING_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    VWS_JSON_Context_t json_resp = {0};

    DPA_JSON_REQUEST_PARAMS query_params;
    query_params.path = "/mnt/flash/usb";
    query_params.path_length = 14;
    query_params.query = "test=sairam";
    query_params.query_length = 5;
    query_params.response_callback = NULL;
    memcpy(query_params.method, "GET", 3);

    return_status = DPA_JSON_GetUSBContentList(&query_params, &json_resp);

    if (!SYSTEM_STATUS_IS_OK(return_status) &&
            (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("10 - Test_10_USB_CONTENT_LISTING_DPA Failed !!!!");
    }
}

