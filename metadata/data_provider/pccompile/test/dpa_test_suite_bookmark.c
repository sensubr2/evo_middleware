#include "db_test_internal.h"
#include "bookmark_db.h"
#include "dpa_json_pps.h"

#define DEFAULT_CONTENT_ID_HEADER	"PEL:PVR://"

#define FILTER_CONTENT_ID "filter:contentId"

#define FILTER_BOOKMARK_TYPE  "filter:bookmarkType"

#define DEFAULT_PROG_ID 		(6111)

#define DEFAULT_BOOKMARK_ID 	(5)

static char bookmark[50] = "bookmark";

static void DummyCallback(void *userData,uint32_t httpCode,
					   int32_t respSize, const char* contentType,
                       bool completed, const char *respBuffer,
                       uint32_t respBufferSize)
{
    printf("%s - %d\n", __func__, __LINE__);
    //do nothing
}


void Test_04_01_bookmark(void)
{
	UBYTE path[200];

	SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
	
	sprintf(path,"%s/%d/%s%d/%s/%d",PPS_ROOT_PATH,DEFAULT_HOUSEHOLD_ID,DEFAULT_CONTENT_ID_HEADER,DEFAULT_PROG_ID,PPS_BOOKMARKS,DEFAULT_BOOKMARK_ID);

	printf("<SH> path = %s \n",path);
	
	DPA_JSON_REQUEST_PARAMS req_params = {"GET", path, strlen(path),
                                         NULL, 0, (void*)bookmark, DummyCallback};

	status = DPA_JSON_GetPPSList(&req_params);

	CU_ASSERT_EQUAL(status,DP_API_STATUS_OK);
}

void Test_04_02_bookmark(void)
{
	UBYTE path[200];

	SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
	
	sprintf(path,"%s/%d/%s",PPS_ROOT_PATH,DEFAULT_HOUSEHOLD_ID,PPS_BOOKMARKS);
		
	DPA_JSON_REQUEST_PARAMS req_params = {"GET", path, strlen(path),
                                         NULL, 0,(void*)bookmark, DummyCallback};
	
	status = DPA_JSON_GetPPSList(&req_params);

	CU_ASSERT_EQUAL(status,DP_API_STATUS_OK);

}

void Test_04_03_bookmark(void)
{
	
	UBYTE path[200];

	UBYTE query[200];
	
	SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
		
	sprintf(path,"%s/%d/%s",PPS_ROOT_PATH,DEFAULT_HOUSEHOLD_ID,PPS_BOOKMARKS);

	sprintf(query,"%s=user",FILTER_BOOKMARK_TYPE);
				
	DPA_JSON_REQUEST_PARAMS req_params = {"GET", path, strlen(path),
										 query, strlen(query), (void*)bookmark, DummyCallback};
		
	status = DPA_JSON_GetPPSList(&req_params);
	
	CU_ASSERT_EQUAL(status,DP_API_STATUS_OK);
}

void Test_04_04_bookmark(void)
{
	UBYTE path[200];

	UBYTE query[200];
	
	SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
		
	sprintf(path,"%s/%d/%s",PPS_ROOT_PATH,DEFAULT_HOUSEHOLD_ID,PPS_BOOKMARKS);

	sprintf(query,"%s=%s%d~32",FILTER_CONTENT_ID,DEFAULT_CONTENT_ID_HEADER,DEFAULT_PROG_ID);
	
			
	DPA_JSON_REQUEST_PARAMS req_params = {"GET", path, strlen(path),
										 query, strlen(query), (void*)bookmark, DummyCallback};
		
	status = DPA_JSON_GetPPSList(&req_params);
	
	CU_ASSERT_EQUAL(status,DP_API_STATUS_OK);
}

void Test_04_05_bookmark(void)
{
	UBYTE path[200];

	UBYTE query[200];
	
	SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
		
	sprintf(path,"%s/%d/%s",PPS_ROOT_PATH,DEFAULT_HOUSEHOLD_ID,PPS_BOOKMARKS);

	sprintf(query,"%s=%s%d~32&%s=user",FILTER_CONTENT_ID,DEFAULT_CONTENT_ID_HEADER,DEFAULT_PROG_ID,FILTER_BOOKMARK_TYPE);
				
	DPA_JSON_REQUEST_PARAMS req_params = {"GET", path, strlen(path),
										 query, strlen(query), (void*)bookmark, DummyCallback};
		
	status = DPA_JSON_GetPPSList(&req_params);
	
	CU_ASSERT_EQUAL(status,DP_API_STATUS_OK);

}

