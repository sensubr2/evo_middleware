#include "db_test_internal.h"
#include "storage_api.h"

/* HTTP Server Callback function */
static void MyCallback(void *userData, uint32_t httpCode, int32_t respSize,
        const char* contentType,
        bool completed, const char *respBuffer, uint32_t respBufferSize)
{
    /* Print a log and continue */
    printf("%s - %d\n", __func__, __LINE__);
}

static char mydata[50] = "MyData";

typedef struct
{
    BOOLEAN isValid;
    UBYTE   query[MAX_QUERY_SIZE];
    BOOLEAN result;
} COMBINATION_TEST;

static void CheckReminderStateFilterCombination(COMBINATION_TEST *combination_test);

/* 01 - Ref API Library Planner List - Null Query (Full Planner List) */
void Test_01_01_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            NULL, 0, NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 02 - Ref API Library Planner List - Invalid HTTP Method */
void Test_01_02_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "DUMMY",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            NULL, 0, NULL, 0, (void *) mydata, MyCallback, HTTP_UNDEF };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed - Invalid HTTP Method!!!!");
    }
}

/* 03 - Ref API Library Planner List - Invalid URL */
void Test_01_03_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    const char * invalid_url = "/agg/libraryxxx/planner";
    DPA_JSON_REQUEST_PARAMS req_params = { "GET", invalid_url, strlen(
            invalid_url),
    NULL, 0, NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed - Invalid URL!!!!");
    }
}

/* 04 - Ref API Library Planner List - Use filter bookingType = event */
void Test_01_04_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=event";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 05 - Ref API Library Planner List - Use filter bookingType = manual  */
void Test_01_05_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=manual";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 06 - Ref API Library Planner List - Use filter bookingType with multiple values (all valid) */
void Test_01_06_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=event,manual";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}


/* 07 - Ref API Library Planner List - Use filter bookingType with invalid values */
void Test_01_07_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    /* "man" instead of "manual" */
    char query[MAX_QUERY_SIZE] = "bookingType=event,man";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 08 - Ref API Library Planner List - Use filter bookingType with invalid values */
void Test_01_08_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    /* "evet" instead of "event" */
    char query[MAX_QUERY_SIZE] = "bookingType=evet,manual";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 09 - Ref API Library Planner List - Sort the result by title in ascending order  */
void Test_01_09_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=title";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 10 - Ref API Library Planner List - Sort the result by title in descending order  */
void Test_01_10_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=-title";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 11 - Ref API Library Planner List - Sort the result by date in ascending order  */
void Test_01_11_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=date";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 12 - Ref API Library Planner List - Sort the result by date in descending order  */
void Test_01_12_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=-date";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 13 - Ref API Library Planner List - Sort the result by type in descending order  */
void Test_01_13_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=type";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 14 - Ref API Library Planner List - Sort the result by type in descending order  */
void Test_01_14_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=-type";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 15 - Ref API Library Planner List - Filter the result by recordingState (multiple)  */
void Test_01_15_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "recordingState=notStarted,inProgress";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 16 - Ref API Library Planner List - Filter the result by recordingState (multiple)  */
void Test_01_16_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "recordingState=ended,failed";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 17 - Ref API Library Planner List - Filter the result by recordingState (multiple) incorrect values */
void Test_01_17_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    /* "notStart" instead of "notStarted" */
    char query[MAX_QUERY_SIZE] = "recordingState=notStart,failed";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 18 - Ref API Library Planner List - Filter the result by recordingState (multiple) incorrect values */
void Test_01_18_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    /* "progressing" instead of "inProgress", "end" instead of "ended" */
    char query[MAX_QUERY_SIZE] = "recordingState=progressing,end";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 19 - Ref API Library Planner List - Filter the result by recordingState (single) with incorrect filter name */
void Test_01_19_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    /* filter name is incorrectly set to "recordingStates" instead of "recordingState" */
    char query[MAX_QUERY_SIZE] = "recordingStates=notStarted";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 20 - Ref API Library Planner List - Filter the result by recordingContentState (single) with incorrect value */
void Test_01_20_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    /* "partially" instead of "partial" */
    char query[MAX_QUERY_SIZE] = "recordingContentState=partially";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 21 - Ref API Library Planner List - Filter the result by recordingContentState (multiple) with valid values */
void Test_01_21_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "recordingContentState=complete,partial";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 22 - Ref API Library Planner List - Filter the result by recordingContentState (multiple) with incorrect filter name */
void Test_01_22_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    /* filter name is incorrectly set to "recordingContentSites" instead of "recordingContentState" */
    char query[MAX_QUERY_SIZE] = "recordingContentSites=partial,complete";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 23 - Ref API Library Planner List - Use the filter 'embed' with valid value */
void Test_01_23_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "embed=eventBooking";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 24 - Ref API Library Planner List - Use the filter 'embed' with invalid value */
void Test_01_24_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    /* filter value is "eventBookings" instead of "eventBooking" */
    char query[MAX_QUERY_SIZE] = "embed=eventBookings";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 25 - Ref API Library Planner List - Use the embed filter with incorrect name */
void Test_01_25_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    /* filter name is "embeds" instead of "embed" */
    char query[MAX_QUERY_SIZE] = "embeds=eventBookings";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 26 - Ref API Library Planner List - Use multiple filters with valid values */
void Test_01_26_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=manual&recordingContentState=partial";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 27 - Ref API Library Planner List - Use multiple filters with valid values */
void Test_01_27_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "recordingContentState=partial,complete&embed=eventBooking&bookingType=event&sort=-title";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 28 - Ref API Library Planner List - Use multiple filters with valid values */
void Test_01_28_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=event&embed=eventBooking&recordingState=ended&recordingContentState=complete&sort=date";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 29 - Ref API Library Planner List - Use multiple filters with valid values */
void Test_01_29_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=event&recordingState=notStarted,inProgress,ended&recordingContentState=partial";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 30 - Ref API Library Planner List - Use multiple filters with invalid values */
void Test_01_30_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    /* "events" instead of "event" & "titles" instead of "title" */
    char query[MAX_QUERY_SIZE] = "bookingType=manual,events&recordingState=notStarted,&recordingContentState=partial,complete&sort=titles";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!! ");
    }

}

/* 31 - Ref API Library Planner List - Use multiple filters with invalid values */
void Test_01_31_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    /* "recordingStates" instead of "recordingState & "seasons" instead of "eventbooking"*/
    char query[MAX_QUERY_SIZE] = "bookingType=event&recordingStates=inProgress&recordingContentState=partial,complete&sort=-date,embed=seasons";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 32 - Pagination request with default params */
void Test_01_32_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            NULL, 0, NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 33- Pagination request with valid offset */
void Test_01_33_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "offset=10";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 34 - Pagination request with valid offset (negative) */
void Test_01_34_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "offset=-5";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 35 - Pagination request with invalid offset */
void Test_01_35_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "offset=256";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 36 - Pagination request with valid limit */
void Test_01_36_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "limit=10";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 37 - Pagination request with invalid limit */
void Test_01_37_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "limit=256";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 38 - Pagination request with invalid limit (negative) */
void Test_01_38_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "limit=-1";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 39 - Pagination request with valid locator */
void Test_01_39_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "locator=5";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 40 - Pagination request with invalid locator */
void Test_01_40_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "locator=-1";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 41 - Pagination request with valid combination */
void Test_01_41_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "locator=10&offset=5&limit=8";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 42 - Pagination request with invalid combination */
void Test_01_42_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "locator=-1&limit=5&offset=7";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 43 - Pagination request with invalid combination (negative limit) */
void Test_01_43_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "offset=100&locator=10&limit=-5";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

#ifdef ENABLE_SYNC_AND_GO
/* 44 - Ref API Library Planner List - Use the filter 'embed' with valid value for transcode bookings */
void Test_01_44_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "embed=transcodeBooking";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 45 - Ref API Library Planner List - Use the embed filter with incorrect name */
void Test_01_45_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    /* filter name is "embeds" instead of "embed" */
    char query[MAX_QUERY_SIZE] = "embeds=transcodeBookings";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) 4, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 46 - Ref API Library Planner List - Use multiple filters along with transcodeBooking values */
void Test_01_46_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "recordingContentState=partial,complete&embed=transcodeBooking&bookingType=event&sort=-title";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}
/* 47 - Ref API Library Planner List - Use both event and transcode booking embed values */
void Test_01_47_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "embed=transcodeBooking&embed=eventBooking";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}
#endif

/* 48 - Ref API Library Planner List - Use VOD related filters
like Booking Type, DownloadState and DownloadedContentState */
void Test_01_48_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    /* Success Cases START */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE, "bookingType=vod")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
            "downloadState=notStarted,inProgress,suspended,ended,failed")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "downloadedContentState=empty,partial,complete")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=vod&downloadState=notStarted,inProgress,ended,failed"
            "&downloadedContentState=partial,complete")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=event,vod&downloadState=suspended,inProgress,ended"
            "&recordingContentState=partial,complete")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=event,vod&recordingState=notStarted,inProgress,ended"
            "&downloadedContentState=empty,complete")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

/* Success Cases END */

/* Error Test Cases which includes invalid parameter and combinations */

    /* Invalid download content state value as "INVALID_STATE" */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=vod&downloadedContentState=partial,complete,INVALID_STATE")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    /* Invalid download state value as "INVALID_STATE" */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=vod&downloadState=inProgress,INVALID_STATE")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    /* Recording State and Content doesnt come under VOD booking Type */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=vod&recordingState=notStarted"
            "&recordingContentState=partial,complete")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    /* Recording State doesnt come under VOD booking Type */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=vod&recordingState=notStarted")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    /* Recording Content doesnt come under VOD booking Type */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=vod&recordingContentState=partial,complete")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    /* Downloading State and Content doesnt come under EVENT booking Type */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=event&downloadState=notStarted,inProgress"
        "&downloadedContentState=complete")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    /* Downloading State doesnt come under EVENT booking Type */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=event&downloadState=inProgress")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    /* Downloading Content State doesnt come under EVENT booking Type */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=event&downloadedContentState=empty")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    /* Downloading Content State doesnt come under EVENT/MANUAL booking Type */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=event,manual&downloadededContentState=partial")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    /* Recording State doesnt come under VOD booking Type */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=vod&recordingState=notStarted&downloadedContentState=empty")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    /* Downloading Content State doesnt come under EVENT booking Type */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=event&recordingState=inProgress&downloadedContentState=partial")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }
}

/* 49 - Ref API Library Planner List - Use the filter 'embed' with valid reminder value */
void Test_01_49_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "embed=reminderBooking";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 50 - Ref API Library Planner List - Use the filter 'embed' with invalid reminder value */
void Test_01_50_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "embed=reminderBookings";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 51 - Ref API Library Planner List - Use the filter 'embed' with valid reminder value but invalid method */
void Test_01_51_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "embed=reminderBooking";

    DPA_JSON_REQUEST_PARAMS req_params = { "PUT",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_PUT };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 52 - Ref API Library Planner List - Use filter season with valid values */
void Test_01_52_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    /* "evet" instead of "event" */
    char query[MAX_QUERY_SIZE] = "seasonId=302";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 53 - Ref API Library Planner List - Use filter season with multiple valid values */
void Test_01_53_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    /* "evet" instead of "event" */
    char query[MAX_QUERY_SIZE] = "seasonId=302,303";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 54 - Ref API Library Planner List - Use filter season with invalid values */
void Test_01_54_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    /* "evet" instead of "event" */
    char query[MAX_QUERY_SIZE] = "seasonId=";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 55 - Ref API Library Planner List - Use filter season with invalid values */
void Test_01_55_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    /* "evet" instead of "event" */
    char query[MAX_QUERY_SIZE] = "seasonId=,";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 56 - Ref API Library Planner List - Use filter season with valid values and embed option */
void Test_01_56_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    /* "evet" instead of "event" */
    char query[MAX_QUERY_SIZE] = "seasonId=302,303&embed=seasonBooking";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }

}

/* 52 - Ref API Library Planner List - Use season related filters like Booking Type, and Embed */
void Test_01_57_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    /* Ref API Library Planner List - Use filter bookingType with valid values */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=season")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
           CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    /* Ref API Library Planner List - Use the filter bookingType with embed' with valid value */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=season&embed=seasonBooking")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
           CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    /* Ref API Library Planner List - Use the filter 'embed' with invalid value */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=season&seasonId=302")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
           CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    /* Ref API Library Planner List - Use the filter 'embed' with invalid value */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=season&seasonId=302&embed=seasonBooking")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
           CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }

    /* Ref API Library Planner List - Use the filter 'booking type' with invalid value */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=Booking_INVALID")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
           CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
        }
    }
}

#ifdef ENABLE_SYNC_AND_GO
/* 58 - Ref API Library Planner List - Use the filter 'transcodeState' with valid value for transcodeState */
void Test_01_58_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "transcodeState=completed";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("Test_01_58_REF_LIB_DPA Failed !!!!");
    }
}

/* 59 - Ref API Library Planner List - Use the filter 'transcodeState' with multiple valid value for transcodeState */
void Test_01_59_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "transcodeState=booked,transcoding,suspended,completed,failed";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("Test_01_59_REF_LIB_DPA Failed !!!!");
    }
}

/* 60 - Ref API Library Planner List - Use the filter 'transcodeState' with invalid value for transcodeState */
void Test_01_60_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "transcodeState=abc";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("Test_01_60_REF_LIB_DPA Failed !!!!");
    }
}

/* 61 - Ref API Library Planner List - Use the filter 'transcodeState' with valid value for transcodeState & valid booking type as event*/
void Test_01_61_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=event&transcodeState=completed";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("Test_01_61_REF_LIB_DPA Failed !!!!");
    }
}

/* 62 - Ref API Library Planner List - Use the filter 'transcodeState' with valid value for transcodeState & valid booking type as vod*/
void Test_01_62_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=vod&transcodeState=completed";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("Test_01_62_REF_LIB_DPA Failed !!!!");
    }
}

/* 63 - Ref API Library Planner List - Use the filter 'transcodeState' with valid value for transcodeState & invalid booking type.*/
void Test_01_63_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=abc&transcodeState=completed";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("Test_01_63_REF_LIB_DPA Failed !!!!");
    }
}

/* 64 - Ref API Library Planner List - Use the filter 'transcodeState' with valid value for transcodeState & valid booking type.as event & vod*/
void Test_01_64_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=event,vod&transcodeState=completed";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("Test_01_64_REF_LIB_DPA Failed !!!!");
    }
}

/* 65 - Ref API Library Planner List - Use the filter 'transcodeState' with invalid name.*/
void Test_01_65_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "transcodeStatess=completed";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("Test_01_65_REF_LIB_DPA Failed !!!!");
    }
}

/* 66 - Ref API Library Planner List - Use the filter 'transcodeState' with valid value for transcodeState & embed filter as transcodeBooking*/
void Test_01_66_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "transcodeState=completed&embed=transcodeBooking";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("Test_01_66_REF_LIB_DPA Failed !!!!");
    }
}

/* 67 - Ref API Library Planner List - Use the filter 'transcodeState' with valid value for transcodeState & embed filter as transcodeBooking
           & booking type as event & vod */
void Test_01_67_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=event,vod&transcodeState=completed&embed=transcodeBooking";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("Test_01_67_REF_LIB_DPA Failed !!!!");
    }
}
#endif

/* 68 - Invalid test scenrio w.r.t Collapse */
void Test_01_68_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    /* Planner List - Using collapse with invalid value */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "collapse=INVALID")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed \
                for collapse with invalid value !!!!");
        }
    }

    /* Planner List - Invalid combination of Season with collapse TRUE */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "collapse=true&bookingType=season")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed \
                for collapse with SEASON booking !!!!");
        }
    }

    /* Planner List - Invalid combination of Season id with VOD */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=vod&seasonId=400")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed \
                for VOD with seasonId !!!!");
        }
    }

    /* Planner List - Invalid combination of Season id with VOD and collapse TRUE */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=vod&seasonId=400&collapse=true")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed \
                for VOD with seasonId and collapse TRUE !!!!");
        }
    }

    /* Planner List - Invalid combination of Season id with VOD and collapse FALSE */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "bookingType=vod&seasonId=400&collapse=false")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (return_status != DP_API_STATUS_INVALID_PARAMETER)
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed \
                for VOD with seasonId and collapse FALSE !!!!");
        }
    }

}

/* 69 - Success Test Cases with Collapse 'TRUE' */
void Test_01_69_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    /* Planner List - Using collapse with TRUE value */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "collapse=true")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed \
                for collapse with TRUE value !!!!");
        }
    }

    /* Planner List - Using collapse with TRUE and SeasonId value */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "collapse=true&seasonId=400")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed \
                for collapse with true and SeasonId !!!!");
        }
    }

    /* Planner List - Using collapse with TRUE and Booking Type EVENT value */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "collapse=true&bookingType=event")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed \
                for collapse with true with EVENT !!!!");
        }
    }

    /* Planner List - Using collapse with TRUE,Booking Type[EVENT] and SeasonId value */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "collapse=true&bookingType=event&seasonId=400")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed \
                for collapse[true]BT[event]SeasonId !!!!");
        }
    }

}

/* 70 - Success Test Cases with Collapse 'FALSE' */
void Test_01_70_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = {0};

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    /* Planner List - Using collapse with FALSE value */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "collapse=false")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed \
                for collapse with FALSE value !!!!");
        }
    }

/* Planner List - Using collapse with FALSE and SeasonId value */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "collapse=false&seasonId=400")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed \
                for collapse with true and SeasonId !!!!");
        }
    }

/* Planner List - Using collapse with FALSE and Booking Type EVENT value */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "collapse=false&bookingType=event")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed \
                for collapse with FALSE with EVENT !!!!");
        }
    }

/* Planner List - Using collapse with FALSE,Booking Type[EVENT] and SeasonId value */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "collapse=false&bookingType=event&seasonId=400")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed \
                for collapse[FALSE]BT[event]SeasonId !!!!");
        }
    }

/* Planner List - Using collapse with FALSE and Booking Type SEASON value */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "collapse=false&bookingType=season")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed \
                for collapse with false BT[SEASON] !!!!");
        }
    }

/* Planner List - Using collapse with FALSE,Booking Type[SEASON] and SeasonId value */
    if(ERR_IS_OK(strcpy_s(query,MAX_QUERY_SIZE,
        "collapse=false&bookingType=season&seasonId=400")))
    {
        req_params.query_length = strlen(query);
        return_status = DPA_JSON_GetRefPlannerList(&req_params);
        if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
        {
            CU_FAIL("DPA_JSON_GetRefPlannerList Failed \
                for collapse[false]BT[SEASON]SeasonId !!!!");
        }
    }

}

/* 71 - Ref API Library Planner List - Invalid test scenario with incorrect reminderState */
void Test_01_71_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=event,vod&reminderState=unknown";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("Test_01_71_REF_LIB_DPA Failed !!!!");
    }
}

/* 72 - Ref API Library Planner List - Valid test scenario with correct reminderState */
void Test_01_72_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=event,vod&reminderState=reminded";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("Test_01_72_REF_LIB_DPA Failed !!!!");
    }
}

#ifdef ENABLE_SYNC_AND_GO
/* 73 - Ref API Library Planner List - Test the combination of filters */
void Test_01_73_REF_LIB_DPA(void)
{
    int i = 0;
    char failed_cases[MAX_QUERY_SIZE] = "", temp[5] = "";
    BOOLEAN test_failed = FALSE;
    COMBINATION_TEST filter_combination[] = {
            /* 01 */ {TRUE,  "reminderState=reminded"},
            /* 02 */ {TRUE,  "downloadState=inProgress&reminderState=reminded"},
            /* 03 */ {FALSE, "recordingState=inProgress&reminderState=reminded"},
            /* 04 */ {FALSE, "recordingState=inProgress&downloadState=inProgress&reminderState=reminded"},
            /* 05 */ {FALSE, "transcodeState=transcoding&reminderState=reminded"},
            /* 06 */ {TRUE,  "transcodeState=transcoding&downloadState=inProgress&reminderState=reminded"},
            /* 07 */ {FALSE, "transcodeState=transcoding&recordingState=inProgress&reminderState=reminded"},
            /* 08 */ {FALSE, "transcodeState=transcoding&recordingState=inProgress&downloadState=inProgress&reminderState=reminded"},
            /* 09 */ {FALSE, "bookingType=vod&reminderState=reminded"},
            /* 10 */ {FALSE, "bookingType=vod&downloadState=inProgress&reminderState=reminded"},
            /* 11 */ {FALSE, "bookingType=vod&recordingState=inProgress&reminderState=reminded"},
            /* 12 */ {FALSE, "bookingType=vod&recordingState=inProgress&downloadState=inProgress&reminderState=reminded"},
            /* 13 */ {FALSE, "bookingType=vod&transcodeState=transcoding&reminderState=reminded"},
            /* 14 */ {FALSE, "bookingType=vod&transcodeState=transcoding&downloadState=inProgress&reminderState=reminded"},
            /* 15 */ {FALSE, "bookingType=vod&transcodeState=transcoding&recordingState=inProgress&reminderState=reminded"},
            /* 16 */ {FALSE, "bookingType=vod&transcodeState=transcoding&recordingState=inProgress&downloadState=inProgress&reminderState=reminded"},
            /* 17 */ {TRUE,  "bookingType=event&reminderState=reminded"},
            /* 18 */ {FALSE, "bookingType=event&downloadState=inProgress&reminderState=reminded"},
            /* 19 */ {FALSE, "bookingType=event&recordingState=inProgress&reminderState=reminded"},
            /* 20 */ {FALSE, "bookingType=event&recordingState=inProgress&downloadState=inProgress&reminderState=reminded"},
            /* 21 */ {FALSE, "bookingType=event&transcodeState=transcoding&reminderState=reminded"},
            /* 22 */ {FALSE, "bookingType=event&transcodeState=transcoding&downloadState=inProgress&reminderState=reminded"},
            /* 23 */ {FALSE, "bookingType=event&transcodeState=transcoding&recordingState=inProgress&reminderState=reminded"},
            /* 24 */ {FALSE, "bookingType=event&transcodeState=transcoding&recordingState=inProgress&downloadState=inProgress&reminderState=reminded"},
            /* 25 */ {TRUE,  "bookingType=event,vod&reminderState=reminded"},
            /* 26 */ {TRUE,  "bookingType=event,vod&downloadState=inProgress&reminderState=reminded"},
            /* 27 */ {FALSE, "bookingType=event,vod&recordingState=inProgress&reminderState=reminded"},
            /* 28 */ {FALSE, "bookingType=event,vod&recordingState=inProgress&downloadState=inProgress&reminderState=reminded"},
            /* 29 */ {FALSE, "bookingType=event,vod&transcodeState=transcoding&reminderState=reminded"},
            /* 30 */ {TRUE,  "bookingType=event,vod&transcodeState=transcoding&downloadState=inProgress&reminderState=reminded"},
            /* 31 */ {FALSE, "bookingType=event,vod&transcodeState=transcoding&recordingState=inProgress&reminderState=reminded"},
            /* 32 */ {FALSE, "bookingType=event,vod&transcodeState=transcoding&recordingState=inProgress&downloadState=inProgress&reminderState=reminded"},
    };

    for (i = 0; i < NELEMENTS(filter_combination); i++)
    {
        CheckReminderStateFilterCombination(&filter_combination[i]);
        if (!filter_combination[i].result)
        {
            test_failed = TRUE;
            sprintf(temp, "%d, ", (i + 1));
            strcat(failed_cases, temp);
        }
    }

    if (test_failed)
    {
        /* Search in the console log for the below string to identify failed cases */
        printf("Failed test case numbers: %s\n", failed_cases);
        CU_FAIL(("Test_01_73_REF_LIB_DPA Failed !!!! Test Cases: %s", failed_cases));
    }
}
#endif

void Test_01_74_REF_LIB_DPA(void)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            0, 0,NULL, 0, 
            (void *) mydata, MyCallback, HTTP_GET };
    int i = 0;
    char failed_cases[MAX_QUERY_SIZE] = "", temp[5] = "";
    BOOLEAN test_failed = FALSE;
    SYSTEM_STATUS return_status=0;
    NVRAM_GENERAL_SETTINGS settings = {0};
    char validstr[] = "q=MOV";
    char invalidstr[] = "Q=MOV";
    char arebic[] = {'q','=',0xd8,0xb2,0xd9,0x81,0};
    char telugu[] = {'q','=',0xe0,0xb0,0x85,0xe0,0xb0,0x86,0};
    /* 256 chars */
    char *boundry_regular = "q=MOVAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA";

    /* 256 chars [255 regular chars + 1 special char] */
    char *boundry_special = "q=MOVAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA_";

    /* 255 chars [253 regular chars + 2 special chars] */
    char *boundry_special_conv_ending = "q=MOVAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA%_";

    /* 255 chars [253 regular chars + 2 special chars] */
    char *boundry_special_conv_beginning = "q=MOV_%AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"\
                                "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA";

    char *validstr_special = "q=%MOV_1";

    memset(&settings,0,sizeof(NVRAM_GENERAL_SETTINGS));

    /* valid search string */
    req_params.query = validstr;
    req_params.query_length = strlen(validstr);
    settings.box_language.lang[0]='e';
    settings.box_language.lang[1]='n';
    settings.box_language.lang[2]='g';
    MOCK_STORAGE_API_UpdateGeneralSettings(&settings);

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if(DP_API_STATUS_SUCCESS_NO_DATA != return_status && DP_API_STATUS_OK!= return_status)
    {
        CU_FAIL(("Test_01_74_REF_LIB_DPA Failed : valid search"));
    }

    /* invalid search string */
    req_params.query = invalidstr;
    req_params.query_length = strlen(invalidstr);
    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    CU_ASSERT_EQUAL(return_status,DP_API_STATUS_INVALID_PARAMETER);

    /* valid search string, arebic search */
    req_params.query = arebic;
    req_params.query_length = strlen(arebic);
    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if(DP_API_STATUS_SUCCESS_NO_DATA != return_status && DP_API_STATUS_OK!= return_status)
    {
        CU_FAIL(("Test_01_74_REF_LIB_DPA Failed : arabic search failed"));
    }

    /* valid search string, unsupported charset */
    req_params.query = telugu;
    req_params.query_length = strlen(telugu);
    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if(DP_API_STATUS_SUCCESS_NO_DATA != return_status && DP_API_STATUS_OK!= return_status)
    {
        CU_FAIL(("Test_01_74_REF_LIB_DPA Failed : telugu search failed."));
    }

    /* boundry 1 - regular chars */
    req_params.query = boundry_regular;
    req_params.query_length = strlen(boundry_regular);
    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    CU_ASSERT_EQUAL(return_status,DP_API_STATUS_INVALID_PARAMETER);

    /* boundry 2 - with special chars */
    req_params.query = boundry_special;
    req_params.query_length = strlen(boundry_special);
    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    CU_ASSERT_EQUAL(return_status,DP_API_STATUS_INVALID_PARAMETER);

    /* valid search string,with special chars */
    req_params.query = validstr_special;
    req_params.query_length = strlen(validstr_special);
    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if(DP_API_STATUS_SUCCESS_NO_DATA != return_status && DP_API_STATUS_OK!= return_status)
    {
        CU_FAIL(("Test_01_74_REF_LIB_DPA Failed : telugu search failed."));
    }

    /* boundry  - insufficient out buffer [special chars at the end] */
    req_params.query = boundry_special_conv_ending;
    req_params.query_length = strlen(boundry_special_conv_ending);
    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    CU_ASSERT_EQUAL(return_status,DP_API_STATUS_INVALID_PARAMETER);

    /* boundry  - insufficient out buffer [special chars in the beginning] */
    req_params.query = boundry_special_conv_beginning;
    req_params.query_length = strlen(boundry_special_conv_beginning);
    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    CU_ASSERT_EQUAL(return_status,DP_API_STATUS_INVALID_PARAMETER);

}

static void CheckReminderStateFilterCombination(COMBINATION_TEST *combination)
{
    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            combination->query, strlen(combination->query),
            NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    SYSTEM_STATUS return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (combination->isValid)
    {
        combination->result = (return_status != DP_API_STATUS_INVALID_PARAMETER);
    }
    else
    {
        combination->result = (return_status == DP_API_STATUS_INVALID_PARAMETER);
    }
}

#if defined (ENABLE_SYNC_AND_GO) && defined (FEATURE_SERIES_TRANSCODE_SUPPORT)
/* 75 - Ref API Library Planner List - Test embed=transcodeBooking,transcodeSeasonBooking - Valid Combination*/
void Test_01_75_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "embed=transcodeBooking,transcodeSeasonBooking";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 76 - Ref API Library Planner List - Test embed=transcodeSeasonBooking - Valid Combination */
void Test_01_76_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "embed=transcodeSeasonBooking";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 77 - Ref API Library Planner List - Test embed=transcodeSeasonBooking - InValid, should fail */
void Test_01_77_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "embed=transcodeSeasonBookings";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query),NULL, 0,  (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 78 - Ref API Library Planner List - Test embed=transcodeSeasonBooking with collapse true - Valid Combination*/
void Test_01_78_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "collapse=true&embed=transcodeSeasonBooking";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 79 - Ref API Library Planner List - Test embed=transcodeSeasonBooking with collapse true - Invalid Test*/
void Test_01_79_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "collapse=true&embed=transcodeSeasonBookingsss";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 80 - Ref API Library Planner List - Test embed=transcodeSeasonBooking with bookingType=season - Valid Test*/
void Test_01_80_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=season&embed=transcodeSeasonBooking";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 81 - Ref API Library Planner List - Test embed=transcodeSeasonBooking with bookingType=season - Invalid Test*/
void Test_01_81_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=season&embed=transcodeSeasonBookingsss";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

#endif /* ENABLE_SYNC_AND_GO && FEATURE_SERIES_TRANSCODE_SUPPORT */

/* 82 - Ref API Library Planner List - Test collapse=true and seriesFilter=onlySeries - valid test */
void Test_01_82_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "collapse=true&seriesFilter=onlySeries";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 83 - Ref API Library Planner List - Test collapse=true and seriesFilter=onlySeriessss - invalid test */
void Test_01_83_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "collapse=true&seriesFilter=onlySeriess";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 84 - Ref API Library Planner List - Test "sort=-date,+title" date in descending and title in ascending if asset has same time, valid test */
void Test_01_84_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=-date,+title";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}
/* 85 - Ref API Library Planner List - Test "sort=-date,-title" date in descending and title in ascending if asset has same time, valid test */
void Test_01_85_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "sort=-date,-title";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 86 - Ref API Library Planner List - Test "bookingType=remote"  - valid test */
void Test_01_86_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=remote";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 87 - Ref API Library Planner List - Test "bookingType=remotwewew"  - invalid test */
void Test_01_87_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=remotwewew";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

#ifdef ENABLE_REMOTE_OPERATOR_BOOKING
/* 88 - Ref API Library Planner List - Test "bookingType=remoteOperator"  - valid test */
void Test_01_88_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=remoteOperator";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (!SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}

/* 89 - Ref API Library Planner List - Test "bookingType=remotwewew"  - invalid test */
void Test_01_89_REF_LIB_DPA(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;
    char query[MAX_QUERY_SIZE] = "bookingType=remotwewew";

    DPA_JSON_REQUEST_PARAMS req_params = { "GET",
            DPA_JSON_REQUEST_PATH_REF_PLANNER,
            DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN,
            query, strlen(query), NULL, 0, (void *) mydata, MyCallback, HTTP_GET };

    return_status = DPA_JSON_GetRefPlannerList(&req_params);

    if (SYSTEM_STATUS_OK_OR_NO_DATA(return_status))
    {
        CU_FAIL("DPA_JSON_GetRefPlannerList Failed !!!!");
    }
}
#endif /* ENABLE_REMOTE_OPERATOR_BOOKING */

