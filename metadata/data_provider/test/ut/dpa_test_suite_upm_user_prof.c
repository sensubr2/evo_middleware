#include "db_test_internal.h"
#define  MAX_SIZE           50


#define USER_PROF_FAV_PATH "/userProfiles/0/favoriteChannels"
#define REQUEST_PATH_UPM "/upm/households/"

static void MyCallback(void *userData, uint32_t httpCode,
                             int32_t respSize, const char* contentType,
                             bool completed, const char *respBuffer,
                             uint32_t respBufferSize)
{
    printf("%s - %d\n", __func__, __LINE__);
    //do nothing
}

static char mydata[50] = "MyData";

void Test_08_01_DPA(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    char                 householdid[MAX_SIZE] = "123";
    char                 path[MAX_QUERY_SIZE] = {0};


    sprintf(path,"%s%s%s",REQUEST_PATH_UPM,householdid,USER_PROF_FAV_PATH);

    DPA_JSON_REQUEST_PARAMS req_params = {"GET", path , strlen(path),
                                        NULL, 0, (void *)mydata, MyCallback};

    return_status = DPA_JSON_GetUPMList(&req_params);

    if(!SYSTEM_STATUS_IS_OK(return_status))
    {
        CU_FAIL("DPA_JSON_GetUPMList Failed !!!!");
    }
}

