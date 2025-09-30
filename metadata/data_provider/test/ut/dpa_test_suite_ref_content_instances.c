#include "db_test_internal.h"

#include "dpa_json_ref.h"

#undef THREAD_POOL_ENABLE

/* HTTP Server Callback function */
static void MyCallback(void *userData, uint32_t httpCode, int32_t respSize,
        const char* contentType,
        bool completed, const char *respBuffer, uint32_t respBufferSize)
{
    /* Print a log and continue */
    printf("%s - %d\n", __func__, __LINE__);
}

#define CI_VALID_PATH                       "/contentInstances/dvb://172.1.1;9864"
#define CI_IN_VALID_PRE_CI_PATH             "/contentInstances/_dvb://172.1.1;9864"
#define CI_IN_VALID_POST_CI_PATH            "/contentInstances/dvb://172.1.1;9864_"
#define CI_INVALID_CI_PATH_XYZ              "/contentInstances/dvb://xyz"
#define CI_INVALID_CI_PATH                  "/contentInstances/xyz"
#define CI_PLANNER_VALID_PATH               "/contentInstances/PEL:PVR://1"
#define CI_PLANNER_INVALID_PRE_CI_PATH      "/contentInstances/_PEL:PVR://1"
#define CI_PLANNER_INVALID_POST_CI_PATH     "/contentInstances/PEL:PVR://1_"
#define CI_PLANNER_INVALID_CI_PATH_XYZ      "/contentInstances/PEL:xyz"
#define CI_INVALID_DVB_ID                   "/contentInstances/dvb://172.1.1.9864"

static char mydata[50] = "MyData";

/* 01 - Ref API content instances valid content instances */
void Test_01_REF_CI_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            CI_VALID_PATH,
            strlen(CI_VALID_PATH),
            NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    return_status = DPA_JSON_REF_GetContentInstances(&req_params);

    if (!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("01 - DPA_JSON_REF_GetContentInstances Failed !!!!");
    }
}

/* 02 - Ref API invalid content instances path */
void Test_02_REF_CI_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            CI_IN_VALID_PRE_CI_PATH,
            strlen(CI_IN_VALID_PRE_CI_PATH),
            NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    return_status = DPA_JSON_REF_GetContentInstances(&req_params);

    if (!SYSTEM_STATUS_IS_OK(return_status) &&
            (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("02 - DPA_JSON_REF_GetContentInstances Failed !!!!");
    }
}

/* 03 - Ref API invalid content instances path */
void Test_03_REF_CI_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            CI_IN_VALID_POST_CI_PATH,
            strlen(CI_IN_VALID_POST_CI_PATH),
            NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    return_status = DPA_JSON_REF_GetContentInstances(&req_params);

    if (!SYSTEM_STATUS_IS_OK(return_status) &&
            (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("03 - DPA_JSON_REF_GetContentInstances Failed !!!!");
    }
}

/* 04 - Ref API invalid content instances path */
void Test_04_REF_CI_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "GET", CI_INVALID_CI_PATH_XYZ,
            strlen(CI_INVALID_CI_PATH_XYZ), NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    return_status = DPA_JSON_REF_GetContentInstances(&req_params);

    if (!SYSTEM_STATUS_IS_OK(return_status) &&
            (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("04 - DPA_JSON_REF_GetContentInstances Failed !!!!");
    }
}

/* 05 - Ref API invalid content instances method */
void Test_05_REF_CI_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "POST",
            CI_VALID_PATH,
            strlen(CI_VALID_PATH),
            NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    return_status = DPA_JSON_REF_GetContentInstances(&req_params);

    if (SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("05 - DPA_JSON_REF_GetContentInstances Failed !!!!");
    }
}

/* 06 - Ref API invalid content instances method */
void Test_06_REF_CI_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "PUT",
            CI_VALID_PATH,
            strlen(CI_VALID_PATH),
            NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    return_status = DPA_JSON_REF_GetContentInstances(&req_params);

    if (SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("06 - DPA_JSON_REF_GetContentInstances Failed !!!!");
    }
}

/* 07 - Ref API invalid content instances path */
void Test_07_REF_CI_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "GET", CI_INVALID_CI_PATH,
            strlen(CI_INVALID_CI_PATH), NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    return_status = DPA_JSON_REF_GetContentInstances(&req_params);

    if (!SYSTEM_STATUS_IS_OK(return_status) &&
            (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("07 - DPA_JSON_REF_GetContentInstances Failed !!!!");
    }
}

/* 08 - Ref API valid content instances path */
void Test_08_REF_CI_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "GET", CI_PLANNER_VALID_PATH,
            strlen(CI_PLANNER_VALID_PATH), NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    return_status = DPA_JSON_REF_GetContentInstances(&req_params);

    if (!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("08 - DPA_JSON_REF_GetContentInstances Failed !!!!");
    }
}

/* 09 - Ref API invalid content instances path */
void Test_09_REF_CI_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "GET", CI_PLANNER_INVALID_PRE_CI_PATH,
            strlen(CI_PLANNER_INVALID_PRE_CI_PATH), NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    return_status = DPA_JSON_REF_GetContentInstances(&req_params);

    if (!SYSTEM_STATUS_IS_OK(return_status) &&
            (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("09 - DPA_JSON_REF_GetContentInstances Failed !!!!");
    }
}

/* 10 - Ref API invalid content instances path */
void Test_10_REF_CI_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "GET", CI_PLANNER_INVALID_POST_CI_PATH,
            strlen(CI_PLANNER_INVALID_POST_CI_PATH), NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    return_status = DPA_JSON_REF_GetContentInstances(&req_params);

    if (!SYSTEM_STATUS_IS_OK(return_status) &&
            (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("10 - DPA_JSON_REF_GetContentInstances Failed !!!!");
    }
}

/* 11 - Ref API invalid content instances path */
void Test_11_REF_CI_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "GET", CI_PLANNER_INVALID_CI_PATH_XYZ,
            strlen(CI_PLANNER_INVALID_CI_PATH_XYZ), NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    return_status = DPA_JSON_REF_GetContentInstances(&req_params);

    if (!SYSTEM_STATUS_IS_OK(return_status) &&
            (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("11 - DPA_JSON_REF_GetContentInstances Failed !!!!");
    }
}

/* 12 - DPA_JSON_REF_GetContentInstancesEx :Content Instance Util
 function NULL validation for path, path_length and CI pointer */
void Test_12_REF_CI_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    VWS_JSON_Context_t json_resp = {{0}};
    REF_CONTENT_INSTANCE_REQ_PARAMS ci_req_params = {{0}};
    UBYTE *ci_identifier = "dvb://172.1.1;9864";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            CI_VALID_PATH,
            strlen(CI_VALID_PATH),
            NULL, 0, NULL, 0, (void *) mydata, MyCallback };

    ci_req_params.json_resp = &json_resp;

/* Setting -> PATH[0] PATH_LENGTH[0] CI[0] --> ERROR */
    ci_req_params.path = NULL;
    ci_req_params.path_length = 0;
    ci_req_params.content_instance_identifier = NULL;
    return_status = DPA_JSON_REF_GetContentInstancesEx(&ci_req_params);
    if (!SYSTEM_STATUS_IS_OK(return_status) &&
        (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("01 - DPA_JSON_REF_GetContentInstancesEx Failed !!!!");
    }

/* Setting -> PATH[1] PATH_LENGTH[0] CI[0] --> ERROR */
    ci_req_params.path = req_params.path;
    ci_req_params.path_length = 0;
    ci_req_params.content_instance_identifier = NULL;
    return_status = DPA_JSON_REF_GetContentInstancesEx(&ci_req_params);
    if (!SYSTEM_STATUS_IS_OK(return_status) &&
        (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("01 - DPA_JSON_REF_GetContentInstancesEx Failed !!!!");
    }

/* Setting -> PATH[0] PATH_LENGTH[1] CI[0] --> ERROR */
    ci_req_params.path = NULL;
    ci_req_params.path_length = req_params.path_length;
    ci_req_params.content_instance_identifier = NULL;
    return_status = DPA_JSON_REF_GetContentInstancesEx(&ci_req_params);
    if (!SYSTEM_STATUS_IS_OK(return_status) &&
        (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("01 - DPA_JSON_REF_GetContentInstancesEx Failed !!!!");
    }

/* Setting -> PATH[1] PATH_LENGTH[0] CI[1] --> ERROR */
    ci_req_params.path = req_params.path;
    ci_req_params.path_length = 0;
    ci_req_params.content_instance_identifier = ci_identifier;
    return_status = DPA_JSON_REF_GetContentInstancesEx(&ci_req_params);
    if (!SYSTEM_STATUS_IS_OK(return_status) &&
        (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("01 - DPA_JSON_REF_GetContentInstancesEx Failed !!!!");
    }

/* Setting -> PATH[0] PATH_LENGTH[1] CI[1] --> ERROR */
    ci_req_params.path = NULL;
    ci_req_params.path_length = req_params.path;
    ci_req_params.content_instance_identifier = ci_identifier;
    return_status = DPA_JSON_REF_GetContentInstancesEx(&ci_req_params);
    if (!SYSTEM_STATUS_IS_OK(return_status) &&
        (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("01 - DPA_JSON_REF_GetContentInstancesEx Failed !!!!");
    }

/* Setting -> PATH[1] PATH_LENGTH[1] CI[1] --> ERROR */
    ci_req_params.path = req_params.path;
    ci_req_params.path_length = req_params.path_length;
    ci_req_params.content_instance_identifier = ci_identifier;
    return_status = DPA_JSON_REF_GetContentInstancesEx(&ci_req_params);
    if (!SYSTEM_STATUS_IS_OK(return_status) &&
        (DP_API_STATUS_INVALID_PARAMETER != return_status))
    {
        CU_FAIL("01 - DPA_JSON_REF_GetContentInstancesEx Failed !!!!");
    }

}


