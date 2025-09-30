#include "stdafx.h"
#include "stdbool.h"
#include "stdint.h"
#include "ma_db_api.h"
#include "ma_db_write_api.h"
#include "data_util_api.h"


//#include "detail/bmock_expect.hpp"
#include <bmock/pp_assert.hpp>


extern "C" void OSInit();
extern "C" void OSTerm();
extern "C" void Ma_Db_Write_Req_Handler(uint32_t event, void *payload);
extern DATA_UTIL_RESPONSE *GetMockDataUtil();
extern DATA_UTIL_STATUS Get_Object_Type(struct data_util_response * self,
                                DATA_UTIL_ULONG index,
                                DATA_UTIL_OBJECT_TYPE *object_type);
extern void SetUseMaxStringFlag(bool flag);

#include "ma_db_task.h"

typedef struct 
{
    char obj_id[128];
    char parent_id[128];
    char title[128];
    char upnp_class[128];
    MA_DB_OBJECT_TYPE type;
    MA_DB_ULONG child_count;
}CONT_VALIDATION_PARAMS;

struct madb_browse_tester
{
    madb_browse_tester()
    {
        OSInit();
        MA_DB_Init();
        memset(test_case_name, 0 ,sizeof(test_case_name));
        status = MA_DB_STATUS_FAILED;
    }

    ~madb_browse_tester()
    {
        printf("\n Exiting testcase %s \n",test_case_name);        
        MA_DB_Term();
    }

    void set_testcasename(char *testcasename)
    {
        strncpy(test_case_name, testcasename, sizeof(test_case_name));
        printf("\n test case name = %s\n", test_case_name);
    }
    char test_case_name[100];
    MA_DB_BROWSE_REQUEST_PARAMS request;
    MA_DB_RESPONSE response;
    MA_DB_STATUS status;
    MA_DB_OBJECT_HANDLE obj_handle;
};

MA_DB_STATUS GetObjectHandle(MA_DB_RESPONSE_HANDLE resp_handle,MA_DB_ULONG obj_indx,MA_DB_OBJECT_HANDLE *obj_handle)
{
    MA_DB_STATUS ret_status;

    ret_status = MA_DB_Get_ObjectHandles(resp_handle,obj_indx,1,obj_handle);

    return ret_status;
}

void ValidateContProps(MA_DB_OBJECT_HANDLE obj_handle, CONT_VALIDATION_PARAMS *expected_values)
{
    MA_DB_STATUS status;
    MA_DB_ULONG indx = 0;
    MA_DB_ULONG instance = 0;
    char data[512] = {0};
    MA_DB_REQUESTED_DATA resp_data = {0};

    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_OBJ_ID, &resp_data);
    printf("\n Object-Id = %s \n",data);
    BOOST_CHECK_EQUAL(0, strcmp(data, expected_values->obj_id));

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_PARENT_ID, &resp_data);
    printf("\n MA_DB_PROPERTY_PARENT_ID = %s \n",data);
    BOOST_CHECK_EQUAL(0, strcmp(data, expected_values->parent_id));

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_TITLE, &resp_data);
    printf("\n MA_DB_PROPERTY_TITLE = %s \n",data);
    BOOST_CHECK_EQUAL(0, strcmp(data, expected_values->title));

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_CLASS, &resp_data);
    printf("\n MA_DB_PROPERTY_CLASS = %s \n",data);
    BOOST_CHECK_EQUAL(0, strcmp(data, expected_values->upnp_class));

    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_CHILD_COUNT, &resp_data);
    printf("\n MA_DB_PROPERTY_CHILD_COUNT = %u \n",resp_data.ulong_value);
    BOOST_CHECK_EQUAL(resp_data.ulong_value, expected_values->child_count);

    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_OBJECT_TYPE, &resp_data);
    printf("\n MA_DB_PROPERTY_OBJECT_TYPE = %u \n",resp_data.ulong_value);
    BOOST_CHECK_EQUAL(resp_data.ulong_value, expected_values->type);
}

static void PrintObjectProperties(MA_DB_ULONG obj_handle, uint32_t indx)
{
    char data[512] = {0};
    MA_DB_REQUESTED_DATA resp_data = {0};
    MA_DB_STATUS status;

    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_OBJ_ID, &resp_data);
    printf("\n Object-Id = %s \n",data);
    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_PARENT_ID, &resp_data);
    printf("\n MA_DB_PROPERTY_PARENT_ID = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_TITLE, &resp_data);
    printf("\n MA_DB_PROPERTY_TITLE = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_CLASS, &resp_data);
    printf("\n MA_DB_PROPERTY_CLASS = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_DESCRIPTION, &resp_data);
    printf("\n MA_DB_PROPERTY_DESCRIPTION = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_LONG_DESCRIPTION, &resp_data);
    printf("\n MA_DB_PROPERTY_LONG_DESCRIPTION = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_RES, &resp_data);
    printf("\n MA_DB_PROPERTY_RES = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_UPNP_GENRE, &resp_data);
    printf("\n MA_DB_PROPERTY_UPNP_GENRE = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_RIGHTS, &resp_data);
    printf("\n MA_DB_PROPERTY_PRODUCER = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_ACTOR, &resp_data);
    printf("\n MA_DB_PROPERTY_ACTOR = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_RES_PROTOCOL_INFO, &resp_data);
    printf("\n MA_DB_PROPERTY_RES_PROTOCOL_INFO = %s \n",data);


    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_RES_DURATION, &resp_data);
    printf("\n MA_DB_PROPERTY_RES_DURATION = %u \n",resp_data.ulong_value);

    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_RES_BITRATE, &resp_data);
    printf("\n MA_DB_PROPERTY_RES_BITRATE = %u \n",resp_data.ulong_value);

    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(obj_handle, indx, 1, MA_DB_PROPERTY_CHILD_COUNT, &resp_data);
    printf("\n MA_DB_PROPERTY_CHILD_COUNT = %u \n",resp_data.ulong_value);
    
}
void WriteObjects(MA_DB_ULONG no_of_rows)
{
    MA_DB_STATUS status;

    status = MA_DB_Write(GetMockDataUtil(),no_of_rows);
}

void WriteObjectsSync(MA_DB_ULONG no_of_rows)
{
    MA_DB_WRITE_REQ_PAYLOAD payload;
    payload.count = no_of_rows;
    payload.self = GetMockDataUtil();

    Ma_Db_Write_Req_Handler(1, &payload);
}

BMOCK_TEST(madb_browse_tester,test_browse_root_success)
{
    set_testcasename("test_browse_root_success");
    
    CONT_VALIDATION_PARAMS expected_values = {MA_DB_CONTAINER_ID_HN,MA_DB_ROOT_CONT_ID,MA_DB_CONTAINER_NAME_HN,
                                              "object.container",MA_DB_CDS_CONTAINER,2};

    /* Browse Root */
    strcpy(request.id.data,MA_DB_ROOT_CONT_ID);
    request.id.len = strlen(request.id.data);
    request.resp_type = MA_DB_RESP_TYPE_BOTH;
    request.starting_index = 0;
    request.num_requested_items = 10;

    status = MA_DB_Browse(&request,&response);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BOOST_CHECK_EQUAL(response.count, 1);
    BOOST_CHECK_EQUAL(response.total_count, 1);

    status  = GetObjectHandle(response.resp_handle, 0, &obj_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    ValidateContProps(obj_handle,&expected_values);
    
    status = MA_DB_Destroy_Response(response.resp_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);
}

BMOCK_TEST(madb_browse_tester,test_browse_hn_success)
{	
    
    CONT_VALIDATION_PARAMS audio_expected_values = {MA_DB_CONTAINER_ID_AUDIO,MA_DB_CONTAINER_ID_HN,MA_DB_CONTAINER_NAME_AUDIO,
                                              "object.container",MA_DB_CDS_CONTAINER,2};

    CONT_VALIDATION_PARAMS video_expected_values = {MA_DB_CONTAINER_ID_VIDEO,MA_DB_CONTAINER_ID_HN,MA_DB_CONTAINER_NAME_VIDEO,
                                              "object.container",MA_DB_CDS_CONTAINER,2};

    set_testcasename("test_browse_hn_success");
    /* Browse HN */
    strcpy(request.id.data,MA_DB_CONTAINER_ID_HN);
    request.id.len = strlen(request.id.data);
    request.resp_type = MA_DB_RESP_TYPE_BOTH;
    request.starting_index = 0;
    request.num_requested_items = 10;

    status = MA_DB_Browse(&request,&response);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BOOST_CHECK_EQUAL(response.count, 2);
    BOOST_CHECK_EQUAL(response.total_count, 2);

    status  = GetObjectHandle(response.resp_handle, 0, &obj_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    ValidateContProps(obj_handle,&audio_expected_values);
    
    status  = GetObjectHandle(response.resp_handle, 1, &obj_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    ValidateContProps(obj_handle,&video_expected_values);

    status = MA_DB_Destroy_Response(response.resp_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);
}

BMOCK_TEST(madb_browse_tester,test_browse_audio_cont_success)
{
    CONT_VALIDATION_PARAMS audio_title_expected_values = {MA_DB_CONTAINER_ID_AUDIO_TITLE,MA_DB_CONTAINER_ID_AUDIO,MA_DB_CONTAINER_NAME_AUDIO_TITLE,
                                              "object.container",MA_DB_CDS_CONTAINER,0};

    CONT_VALIDATION_PARAMS audio_genre_expected_values = {MA_DB_CONTAINER_ID_AUDIO_GENRE,MA_DB_CONTAINER_ID_AUDIO,MA_DB_CONTAINER_NAME_AUDIO_GENRE,
                                              "object.container",MA_DB_CDS_CONTAINER,0};

    set_testcasename("test_browse_audio_cont_success");
    /* Browse AUDIO container */
    strcpy(request.id.data,MA_DB_CONTAINER_ID_AUDIO);
    request.id.len = strlen(request.id.data);
    request.resp_type = MA_DB_RESP_TYPE_BOTH;
    request.starting_index = 0;
    request.num_requested_items = 10;

    status = MA_DB_Browse(&request,&response);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BOOST_CHECK_EQUAL(response.count, 2);
    BOOST_CHECK_EQUAL(response.total_count, 2);

    status  = GetObjectHandle(response.resp_handle, 0, &obj_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    ValidateContProps(obj_handle,&audio_title_expected_values);
    
    status  = GetObjectHandle(response.resp_handle, 1, &obj_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    ValidateContProps(obj_handle,&audio_genre_expected_values);

    status = MA_DB_Destroy_Response(response.resp_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);
}

BMOCK_TEST(madb_browse_tester,test_browse_video_cont_success)
{
    CONT_VALIDATION_PARAMS video_title_expected_values = {MA_DB_CONTAINER_ID_VIDEO_TITLE,MA_DB_CONTAINER_ID_VIDEO,MA_DB_CONTAINER_NAME_VIDEO_TITLE,
                                              "object.container",MA_DB_CDS_CONTAINER,0};

    CONT_VALIDATION_PARAMS video_genre_expected_values = {MA_DB_CONTAINER_ID_VIDEO_GENRE,MA_DB_CONTAINER_ID_VIDEO,MA_DB_CONTAINER_NAME_VIDEO_GENRE,
                                              "object.container",MA_DB_CDS_CONTAINER,0};

    set_testcasename("test_browse_video_cont_success");
    /* Browse VIDEO container */
    strcpy(request.id.data,MA_DB_CONTAINER_ID_VIDEO);
    request.id.len = strlen(request.id.data);
    request.resp_type = MA_DB_RESP_TYPE_BOTH;
    request.starting_index = 0;
    request.num_requested_items = 10;

    status = MA_DB_Browse(&request,&response);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BOOST_CHECK_EQUAL(response.count, 2);
    BOOST_CHECK_EQUAL(response.total_count, 2);

    status  = GetObjectHandle(response.resp_handle, 0, &obj_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    ValidateContProps(obj_handle,&video_title_expected_values);
    
    status  = GetObjectHandle(response.resp_handle, 1, &obj_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    ValidateContProps(obj_handle,&video_genre_expected_values);

    status = MA_DB_Destroy_Response(response.resp_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);
}

BMOCK_TEST(madb_browse_tester,test_browse_audio_title_success)
{
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_AUDIO;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;

    set_testcasename("test_browse_audio_title_success");

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");
    
    BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(GetMockDataUtil(), 0, &object_type));

    BMOCK_REPLAY;
    
    WriteObjects(1);

    /* Browse Audio Title  container */
    strcpy(request.id.data,MA_DB_CONTAINER_ID_AUDIO_TITLE);
    request.id.len = strlen(request.id.data);
    request.resp_type = MA_DB_RESP_TYPE_BOTH;
    request.starting_index = 0;
    request.num_requested_items = 10;

    status = MA_DB_Browse(&request,&response);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BOOST_CHECK_EQUAL(response.count, 1);
    BOOST_CHECK_EQUAL(response.total_count, 1);

    status  = GetObjectHandle(response.resp_handle, 0, &obj_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle, 0);

	status = MA_DB_Destroy_Response(response.resp_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(madb_browse_tester,test_browse_video_title_success)
{
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;

    set_testcasename("test_browse_video_title_success");

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");    
    BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(GetMockDataUtil(), 0, &object_type));

    BMOCK_REPLAY;
    
    WriteObjects(1);

    /* Browse VIDEO Title container */
    strcpy(request.id.data,MA_DB_CONTAINER_ID_VIDEO_TITLE);
    request.id.len = strlen(request.id.data);
    request.resp_type = MA_DB_RESP_TYPE_BOTH;
    request.starting_index = 0;
    request.num_requested_items = 10;

    status = MA_DB_Browse(&request,&response);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BOOST_CHECK_EQUAL(response.count, 1);
    BOOST_CHECK_EQUAL(response.total_count, 1);

    status  = GetObjectHandle(response.resp_handle, 0, &obj_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle, 0);
	
	status = MA_DB_Destroy_Response(response.resp_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(madb_browse_tester,test_browse_audio_genre_success)
{
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_AUDIO;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;

    set_testcasename("test_browse_audio_genre_success");

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");    
    BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(GetMockDataUtil(), 0, &object_type));

    BMOCK_REPLAY;
    
    WriteObjects(1);

    /* Browse Audio Genre container */
    strcpy(request.id.data,MA_DB_CONTAINER_ID_AUDIO_GENRE);
    request.id.len = strlen(request.id.data);
    request.resp_type = MA_DB_RESP_TYPE_BOTH;
    request.starting_index = 0;
    request.num_requested_items = 10;

    status = MA_DB_Browse(&request,&response);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BOOST_CHECK_EQUAL(response.count, 1);
    BOOST_CHECK_EQUAL(response.total_count, 1);

    status  = GetObjectHandle(response.resp_handle, 0, &obj_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle, 0);

	status = MA_DB_Destroy_Response(response.resp_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BMOCK_VERIFY;
}


BMOCK_TEST(madb_browse_tester,test_browse_video_genre_success)
{
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;

    set_testcasename("test_browse_video_genre_success");

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");    
    BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(GetMockDataUtil(), 0, &object_type));

    BMOCK_REPLAY;
    
    WriteObjects(1);

    /* Browse VIDEO Genre container */
    strcpy(request.id.data,MA_DB_CONTAINER_ID_VIDEO_GENRE);
    request.id.len = strlen(request.id.data);
    request.resp_type = MA_DB_RESP_TYPE_BOTH;
    request.starting_index = 0;
    request.num_requested_items = 10;

    status = MA_DB_Browse(&request,&response);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BOOST_CHECK_EQUAL(response.count, 1);
    BOOST_CHECK_EQUAL(response.total_count, 1);

    status  = GetObjectHandle(response.resp_handle, 0, &obj_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle, 0);

	status = MA_DB_Destroy_Response(response.resp_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(madb_browse_tester,test_browse_video_title_dynamic_success)
{
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;

    set_testcasename("test_browse_video_title_dynamic_success");

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");    
    BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(GetMockDataUtil(), 0, &object_type));

    BMOCK_REPLAY;
    
    WriteObjects(1);

    /* Browse Dynamic container below video title container */
    strcpy(request.id.data,"/hn/Video/Title/default_str");
    request.id.len = strlen(request.id.data);
    request.resp_type = MA_DB_RESP_TYPE_BOTH;
    request.starting_index = 0;
    request.num_requested_items = 10;

    status = MA_DB_Browse(&request,&response);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BOOST_CHECK_EQUAL(response.count, 1);
    BOOST_CHECK_EQUAL(response.total_count, 1);

    status  = GetObjectHandle(response.resp_handle, 0, &obj_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle, 0);

	status = MA_DB_Destroy_Response(response.resp_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(madb_browse_tester,test_browse_audio_title_dynamic_success)
{
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_AUDIO;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;

    set_testcasename("test_browse_audio_title_dynamic_success");

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");    
    BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(GetMockDataUtil(), 0, &object_type));

    BMOCK_REPLAY;
    
    WriteObjects(1);

    /* Browse Dynamic container below audio title container */
    strcpy(request.id.data,"/hn/Audio/Title/default_str");
    request.id.len = strlen(request.id.data);
    request.resp_type = MA_DB_RESP_TYPE_BOTH;
    request.starting_index = 0;
    request.num_requested_items = 10;

    status = MA_DB_Browse(&request,&response);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BOOST_CHECK_EQUAL(response.count, 1);
    BOOST_CHECK_EQUAL(response.total_count, 1);

    status  = GetObjectHandle(response.resp_handle, 0, &obj_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle, 0);

	status = MA_DB_Destroy_Response(response.resp_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(madb_browse_tester,test_browse_video_genre_dynamic_success)
{
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;

    set_testcasename("test_browse_video_genre_dynamic_success");

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");    
    BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(GetMockDataUtil(), 0, &object_type));

    BMOCK_REPLAY;
    
    WriteObjects(1);

    /* Browse Dynamic container below video genre container */
    strcpy(request.id.data,"/hn/Video/Genre/default_str");
    request.id.len = strlen(request.id.data);
    request.resp_type = MA_DB_RESP_TYPE_BOTH;
    request.starting_index = 0;
    request.num_requested_items = 10;

    status = MA_DB_Browse(&request,&response);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BOOST_CHECK_EQUAL(response.count, 1);
    BOOST_CHECK_EQUAL(response.total_count, 1);

    status  = GetObjectHandle(response.resp_handle, 0, &obj_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle, 0);

	status = MA_DB_Destroy_Response(response.resp_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BMOCK_VERIFY;
}


BMOCK_TEST(madb_browse_tester,test_browse_audio_genre_dynamic_success)
{
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_AUDIO;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;

    set_testcasename("test_browse_audio_genre_dynamic_success");

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");    
    BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(GetMockDataUtil(), 0, &object_type));

    BMOCK_REPLAY;
    
    WriteObjects(1);

    /* Browse Dynamic container below audio genre container */
    strcpy(request.id.data,"/hn/Audio/Genre/default_str");
    request.id.len = strlen(request.id.data);
    request.resp_type = MA_DB_RESP_TYPE_BOTH;
    request.starting_index = 0;
    request.num_requested_items = 10;

    status = MA_DB_Browse(&request,&response);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BOOST_CHECK_EQUAL(response.count, 1);
    BOOST_CHECK_EQUAL(response.total_count, 1);

    status  = GetObjectHandle(response.resp_handle, 0, &obj_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle, 0);

	status = MA_DB_Destroy_Response(response.resp_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BMOCK_VERIFY;
}

struct ma_db_retreive_metadata_tester
{
    ma_db_retreive_metadata_tester()
    {
        OSInit();
        MA_DB_Init();
        memset(test_case_name, 0 ,sizeof(test_case_name));
        status = MA_DB_STATUS_FAILED;
    }

    ~ma_db_retreive_metadata_tester()
    {
        printf("\n Exiting testcase %s \n",test_case_name);        
        MA_DB_Term();
    }

    void set_testcasename(char *testcasename)
    {
        strncpy(test_case_name, testcasename, sizeof(test_case_name));
        printf("\n test case name = %s\n", test_case_name);
    }
    char test_case_name[100];
    char object_id[128];
    MA_DB_RESPONSE_HANDLE response_handle;
    MA_DB_STATUS status;
    MA_DB_OBJECT_HANDLE obj_handle;
};

BMOCK_TEST(ma_db_retreive_metadata_tester,test_retreive_root_md_success)
{
    CONT_VALIDATION_PARAMS expected_values = {MA_DB_ROOT_CONT_ID,"-1",MA_DB_CONTAINER_NAME_ROOT,
                                              "object.container",MA_DB_CDS_CONTAINER,1};

    set_testcasename("test_retreive_root_md_success");

    memset(object_id, 0 , sizeof(object_id));
    strcpy(object_id, MA_DB_ROOT_CONT_ID);
    
    status = MA_DB_Retrieve_Metadata(object_id, &response_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = GetObjectHandle(response_handle , 0, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    ValidateContProps(obj_handle,&expected_values);

	status = MA_DB_Destroy_Response(response_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);
}

BMOCK_TEST(ma_db_retreive_metadata_tester,test_retreive_hn_md_success)
{
    CONT_VALIDATION_PARAMS expected_values = {MA_DB_CONTAINER_ID_HN,MA_DB_ROOT_CONT_ID,MA_DB_CONTAINER_NAME_HN,
                                              "object.container",MA_DB_CDS_CONTAINER,2};

    set_testcasename("test_retreive_hn_md_success");

    memset(object_id, 0 , sizeof(object_id));
    strcpy(object_id, MA_DB_CONTAINER_ID_HN);
    
    status = MA_DB_Retrieve_Metadata(object_id, &response_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = GetObjectHandle(response_handle , 0, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    ValidateContProps(obj_handle,&expected_values);

	status = MA_DB_Destroy_Response(response_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);
}

BMOCK_TEST(ma_db_retreive_metadata_tester,test_retreive_audio_md_success)
{
    CONT_VALIDATION_PARAMS expected_values = {MA_DB_CONTAINER_ID_AUDIO,MA_DB_CONTAINER_ID_HN,MA_DB_CONTAINER_NAME_AUDIO,
                                              "object.container",MA_DB_CDS_CONTAINER,2};

    set_testcasename("test_retreive_audio_md_success");

    memset(object_id, 0 , sizeof(object_id));
    strcpy(object_id, MA_DB_CONTAINER_ID_AUDIO);
    
    status = MA_DB_Retrieve_Metadata(object_id, &response_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = GetObjectHandle(response_handle , 0, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    ValidateContProps(obj_handle,&expected_values);
	
	status = MA_DB_Destroy_Response(response_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);
}


BMOCK_TEST(ma_db_retreive_metadata_tester,test_retreive_video_md_success)
{
    CONT_VALIDATION_PARAMS expected_values = {MA_DB_CONTAINER_ID_VIDEO,MA_DB_CONTAINER_ID_HN,MA_DB_CONTAINER_NAME_VIDEO,
                                              "object.container",MA_DB_CDS_CONTAINER,2};

    set_testcasename("test_retreive_video_md_success");

    memset(object_id, 0 , sizeof(object_id));
    strcpy(object_id, MA_DB_CONTAINER_ID_VIDEO);
    
    status = MA_DB_Retrieve_Metadata(object_id, &response_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = GetObjectHandle(response_handle , 0, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    ValidateContProps(obj_handle,&expected_values);

	status = MA_DB_Destroy_Response(response_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);
}


BMOCK_TEST(ma_db_retreive_metadata_tester,test_retreive_audio_title_md_success)
{
    CONT_VALIDATION_PARAMS expected_values = {MA_DB_CONTAINER_ID_AUDIO_TITLE,MA_DB_CONTAINER_ID_AUDIO,MA_DB_CONTAINER_NAME_AUDIO_TITLE,
                                              "object.container",MA_DB_CDS_CONTAINER,0};

    set_testcasename("test_retreive_audio_title_md_success");

    memset(object_id, 0 , sizeof(object_id));
    strcpy(object_id, MA_DB_CONTAINER_ID_AUDIO_TITLE);
    
    status = MA_DB_Retrieve_Metadata(object_id, &response_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = GetObjectHandle(response_handle , 0, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    ValidateContProps(obj_handle,&expected_values);

	status = MA_DB_Destroy_Response(response_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);
}

BMOCK_TEST(ma_db_retreive_metadata_tester,test_retreive_audio_genre_md_success)
{
    CONT_VALIDATION_PARAMS expected_values = {MA_DB_CONTAINER_ID_AUDIO_GENRE,MA_DB_CONTAINER_ID_AUDIO,MA_DB_CONTAINER_NAME_AUDIO_GENRE,
                                              "object.container",MA_DB_CDS_CONTAINER,0};

    set_testcasename("test_retreive_audio_genre_md_success");

    memset(object_id, 0 , sizeof(object_id));
    strcpy(object_id, MA_DB_CONTAINER_ID_AUDIO_GENRE);
    
    status = MA_DB_Retrieve_Metadata(object_id, &response_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = GetObjectHandle(response_handle , 0, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    ValidateContProps(obj_handle,&expected_values);

	status = MA_DB_Destroy_Response(response_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);
}

BMOCK_TEST(ma_db_retreive_metadata_tester,test_retreive_video_title_md_success)
{
    CONT_VALIDATION_PARAMS expected_values = {MA_DB_CONTAINER_ID_VIDEO_TITLE,MA_DB_CONTAINER_ID_VIDEO,MA_DB_CONTAINER_NAME_VIDEO_TITLE,
                                              "object.container",MA_DB_CDS_CONTAINER,0};

    set_testcasename("test_retreive_video_title_md_success");

    memset(object_id, 0 , sizeof(object_id));
    strcpy(object_id, MA_DB_CONTAINER_ID_VIDEO_TITLE);
    
    status = MA_DB_Retrieve_Metadata(object_id, &response_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = GetObjectHandle(response_handle , 0, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    ValidateContProps(obj_handle,&expected_values);

	status = MA_DB_Destroy_Response(response_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);
}

BMOCK_TEST(ma_db_retreive_metadata_tester,test_retreive_video_genre_md_success)
{
    CONT_VALIDATION_PARAMS expected_values = {MA_DB_CONTAINER_ID_VIDEO_GENRE,MA_DB_CONTAINER_ID_VIDEO,MA_DB_CONTAINER_NAME_VIDEO_GENRE,
                                              "object.container",MA_DB_CDS_CONTAINER,0};

    set_testcasename("test_retreive_video_genre_md_success");

    memset(object_id, 0 , sizeof(object_id));
    strcpy(object_id, MA_DB_CONTAINER_ID_VIDEO_GENRE);
    
    status = MA_DB_Retrieve_Metadata(object_id, &response_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = GetObjectHandle(response_handle , 0, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    ValidateContProps(obj_handle,&expected_values);

	status = MA_DB_Destroy_Response(response_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);
}

BMOCK_TEST(ma_db_retreive_metadata_tester,test_browse_video_title_dynamic_md_success)
{
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;

    set_testcasename("test_browse_video_title_dynamic_md_success");

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");    
    BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(GetMockDataUtil(), 0, &object_type));

    BMOCK_REPLAY;
    
    WriteObjectsSync(1);

    memset(object_id, 0 , sizeof(object_id));
    strcpy(object_id, "/hn/Video/Title/default_str");
    
    status = MA_DB_Retrieve_Metadata(object_id, &response_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = GetObjectHandle(response_handle , 0, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle,0);

	status = MA_DB_Destroy_Response(response_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(ma_db_retreive_metadata_tester,test_browse_video_genre_dynamic_md_success)
{
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;

    set_testcasename("test_browse_video_genre_dynamic_md_success");

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");    
    BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(GetMockDataUtil(), 0, &object_type));

    BMOCK_REPLAY;
    
    WriteObjectsSync(1);

    memset(object_id, 0 , sizeof(object_id));
    strcpy(object_id, "/hn/Video/Genre/default_str");
    
    status = MA_DB_Retrieve_Metadata(object_id, &response_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = GetObjectHandle(response_handle , 0, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle,0);

	status = MA_DB_Destroy_Response(response_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(ma_db_retreive_metadata_tester,test_browse_audio_title_dynamic_md_success)
{
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_AUDIO;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;

    set_testcasename("test_browse_audio_title_dynamic_md_success");

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");    
    BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(GetMockDataUtil(), 0, &object_type));

    BMOCK_REPLAY;
    
    WriteObjectsSync(1);

    memset(object_id, 0 , sizeof(object_id));
    strcpy(object_id, "/hn/Audio/Title/default_str");
    
    status = MA_DB_Retrieve_Metadata(object_id, &response_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = GetObjectHandle(response_handle , 0, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle,0);

	status = MA_DB_Destroy_Response(response_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(ma_db_retreive_metadata_tester,test_browse_audio_genre_dynamic_md_success)
{
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_AUDIO;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;

    set_testcasename("test_browse_audio_genre_dynamic_md_success");

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");    
    BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(GetMockDataUtil(), 0, &object_type));

    BMOCK_REPLAY;
    
    WriteObjectsSync(1);

    memset(object_id, 0 , sizeof(object_id));
    strcpy(object_id, "/hn/Audio/Genre/default_str");
    
    status = MA_DB_Retrieve_Metadata(object_id, &response_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = GetObjectHandle(response_handle , 0, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle,0);

	status = MA_DB_Destroy_Response(response_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(ma_db_retreive_metadata_tester,test_browse_video_title_dynamic_item_md_success)
{
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;

    set_testcasename("test_browse_video_title_dynamic_item_md_success");

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");    
    BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(GetMockDataUtil(), 0, &object_type));

    BMOCK_REPLAY;
    
    WriteObjectsSync(1);

    memset(object_id, 0 , sizeof(object_id));
    strcpy(object_id, "/hn/Video/Title/default_str/default_str_1");
    
    status = MA_DB_Retrieve_Metadata(object_id, &response_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = GetObjectHandle(response_handle , 0, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle,0);

	status = MA_DB_Destroy_Response(response_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(ma_db_retreive_metadata_tester,test_browse_video_genre_dynamic_item_md_success)
{
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;

    set_testcasename("test_browse_video_genre_dynamic_item_md_success");

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");    
    BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(GetMockDataUtil(), 0, &object_type));

    BMOCK_REPLAY;
    
    WriteObjectsSync(1);

    memset(object_id, 0 , sizeof(object_id));
    strcpy(object_id, "/hn/Video/Genre/default_str/default_str_1");
    
    status = MA_DB_Retrieve_Metadata(object_id, &response_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = GetObjectHandle(response_handle , 0, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle,0);

	status = MA_DB_Destroy_Response(response_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(ma_db_retreive_metadata_tester,test_browse_audio_title_dynamic_item_md_success)
{
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_AUDIO;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;

    set_testcasename("test_browse_audio_title_dynamic_item_md_success");

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");    
    BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(GetMockDataUtil(), 0, &object_type));

    BMOCK_REPLAY;
    
    WriteObjectsSync(1);

    memset(object_id, 0 , sizeof(object_id));
    strcpy(object_id, "/hn/Audio/Title/default_str/default_str_1");
    
    status = MA_DB_Retrieve_Metadata(object_id, &response_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = GetObjectHandle(response_handle , 0, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle,0);

	status = MA_DB_Destroy_Response(response_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BMOCK_VERIFY;
}

BMOCK_TEST(ma_db_retreive_metadata_tester,test_browse_audio_genre_dynamic_item_md_success)
{
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_AUDIO;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;

    set_testcasename("test_browse_audio_genre_dynamic_item_md_success");

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");    
    BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(GetMockDataUtil(), 0, &object_type));

    BMOCK_REPLAY;
    
    WriteObjectsSync(1);

    memset(object_id, 0 , sizeof(object_id));
    strcpy(object_id, "/hn/Audio/Genre/default_str/default_str_1");
    
    status = MA_DB_Retrieve_Metadata(object_id, &response_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = GetObjectHandle(response_handle , 0, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle,0);

	status = MA_DB_Destroy_Response(response_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);
    
	BMOCK_VERIFY;

}

#ifdef ENABLE_MEMORY_ANALYSIS_TEST
struct ma_db_memory_analysis
{
    ma_db_memory_analysis()
    {
        OSInit();
        MA_DB_Init();
        memset(test_case_name, 0 ,sizeof(test_case_name));
        status = MA_DB_STATUS_FAILED;
    }

    ~ma_db_memory_analysis()
    {
        printf("\n Exiting testcase %s \n",test_case_name);        
        MA_DB_Term();
    }

    void set_testcasename(char *testcasename)
    {
        strncpy(test_case_name, testcasename, sizeof(test_case_name));
        printf("\n test case name = %s\n", test_case_name);
    }
    char test_case_name[100];
    char object_id[128];
    MA_DB_RESPONSE_HANDLE response_handle;
    MA_DB_STATUS status;
    MA_DB_OBJECT_HANDLE obj_handle;
	MA_DB_BROWSE_REQUEST_PARAMS request;
    MA_DB_RESPONSE response;
};

BMOCK_TEST(ma_db_memory_analysis, test_get_memory_statistics)
{
	DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
	uint32_t no_of_rows = 5000;
	uint32_t indx = 0;
	uint32_t no_of_rows_at_once = 10;
	uint32_t no_of_loops = (no_of_rows/no_of_rows_at_once);

    set_testcasename("test_get_memory_statistics");
	  
	SetUseMaxStringFlag(true);

	for(indx = 0; indx <no_of_rows;(indx+=no_of_rows_at_once))
	{
		WriteObjectsSync(no_of_rows_at_once);
	}

    
    strcpy(request.id.data,"/hn/Video/Title/http-get:*:audio/mpeg:DLNA.ORG_PN=MP3;DLNA.ORG_OP=01;DLNA.ORG_CI=0;DLNA.ORG_CI=0;DLNA.ORG_CI=0;DLNA.ORG_CI=0;DLNA.ORG_CI=0;DLNA.ORG_CI=0;DLNA.ORG_CI=0;DLNA.ORG_CI=0");
    request.id.len = strlen(request.id.data);
    request.resp_type = MA_DB_RESP_TYPE_BOTH;
    request.starting_index = 0;
    request.num_requested_items = 10;

    status = MA_DB_Browse(&request,&response);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    BOOST_CHECK_EQUAL(response.count, 10);
    BOOST_CHECK_EQUAL(response.total_count, no_of_rows);

	for(indx = 0 ;indx <response.count; indx++)
	{
		status  = GetObjectHandle(response.resp_handle, indx, &obj_handle);
		BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);
		
		PrintObjectProperties(obj_handle, indx);
	}    

	status = MA_DB_Destroy_Response(response_handle);
    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);
    
	SetUseMaxStringFlag(false);
}
#endif